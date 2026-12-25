/*
 * Copyright © 2009-2020 Frictional Games
 * 
 * This file is part of Amnesia: The Dark Descent.
 * 
 * Amnesia: The Dark Descent is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version. 

 * Amnesia: The Dark Descent is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 * 
 * You should have received a copy of the GNU General Public License
 * along with Amnesia: The Dark Descent.  If not, see <https://www.gnu.org/licenses/>.
 */

#include "graphics/PostEffect_ColorConvTex.h"

#include "graphics/Graphics.h"
#include "resources/Resources.h"

#include "graphics/LowLevelGraphics.h"
#include "graphics/PostEffectComposite.h"
#include "graphics/FrameBuffer.h"
#include "graphics/Texture.h"
#include "graphics/GPUProgram.h"
#include "graphics/GPUShader.h"

#include "resources/TextureManager.h"

#include "system/PreprocessParser.h"
#include "system/String.h"

#include "math/Math.h"

namespace hpl {
	
	//////////////////////////////////////////////////////////////////////////
	// PROGRAM VARS
	//////////////////////////////////////////////////////////////////////////

	#define kVar_afTransition         0
	#define kVar_afCurrentStrength    1
	#define kVar_afTargetStrength     2
	#define kVar_alColorMode          3
	#define kVar_avLumWeights         4

	//////////////////////////////////////////////////////////////////////////
	// POST EFFECT BASE
	//////////////////////////////////////////////////////////////////////////

	//-----------------------------------------------------------------------
	
	cPostEffectType_ColorConvTex::cPostEffectType_ColorConvTex(cGraphics *apGraphics, cResources *apResources) : iPostEffectType("ColorConvTex",apGraphics,apResources)
	{
		///////////////////////////
		// Load program
		cParserVarContainer vars;
		vars.Add("UseUv");
		
		if ( (mpColorConvProgram = mpGraphics->CreateGpuProgramFromShaders("ColorConv", "deferred_base_vtx.glsl", "posteffect_color_conv_tex_frag.glsl", &vars)) )
		{
			mpColorConvProgram->GetVariableAsId("afTransition",		kVar_afTransition);
			mpColorConvProgram->GetVariableAsId("afCurrentStrength",kVar_afCurrentStrength);
			mpColorConvProgram->GetVariableAsId("afTargetStrength",	kVar_afTargetStrength);
			mpColorConvProgram->GetVariableAsId("alColorMode",		kVar_alColorMode);
			mpColorConvProgram->GetVariableAsId("avLumWeights",		kVar_avLumWeights);
		}
	}
	
	//-----------------------------------------------------------------------

	cPostEffectType_ColorConvTex::~cPostEffectType_ColorConvTex()
	{
		;
	}

	//-----------------------------------------------------------------------

	iPostEffect * cPostEffectType_ColorConvTex::CreatePostEffect(iPostEffectParams *apParams)
	{
		cPostEffect_ColorConvTex *pEffect = hplNew(cPostEffect_ColorConvTex, (mpGraphics,mpResources,this));
		cPostEffectParams_ColorConvTex *pConvParams = static_cast<cPostEffectParams_ColorConvTex*>(apParams);

		return pEffect;
	}
	
	//-----------------------------------------------------------------------

	//////////////////////////////////////////////////////////////////////////
	// POST EFFECT
	//////////////////////////////////////////////////////////////////////////

	//-----------------------------------------------------------------------

	cPostEffect_ColorConvTex::cPostEffect_ColorConvTex(cGraphics *apGraphics,cResources *apResources, iPostEffectType *apType) : iPostEffect(apGraphics,apResources,apType)
	{
		mpColorConvType = static_cast<cPostEffectType_ColorConvTex*>(mpType);

		mpCurrentConvTex = NULL;
		mfCurrentStrength = 0.0f;

		mpTargetConvTex = NULL;
		mfTargetStrength = 0.0f;

		mfTransition = 0.0f;
		mfTransitionSpeed = 0.0f;
		mbTransitioning = false;
		mbClearOnTransitionComplete = false;
	}

	//-----------------------------------------------------------------------

	cPostEffect_ColorConvTex::~cPostEffect_ColorConvTex()
	{
		ClearState();
	}

	//-----------------------------------------------------------------------

	void cPostEffect_ColorConvTex::OnSetParams()
	{
		if (mParams.msTextureFile.empty())
		{
			ClearState();
			return;
		}

		iTexture* pNewTexture = LoadTexture(mParams.msTextureFile);
		
		if (pNewTexture == NULL) return;

		ClearState();

		mpCurrentConvTex = pNewTexture;
		mpTargetConvTex  = pNewTexture;

		mfCurrentStrength = cMath::Clamp(mParams.mfFadeAlpha, 0.0f, 1.0f);
		mfTargetStrength = mfCurrentStrength;
	}

	//-----------------------------------------------------------------------
	
	void cPostEffect_ColorConvTex::FadeTo(const tString& asTexture, float afDuration, float afStrength)
	{
		iTexture* pNewTexture = LoadTexture(asTexture);
		
		if (pNewTexture == NULL) return;

		const float fNewStrength = cMath::Clamp(afStrength, 0.0f, 1.0f);

		mbClearOnTransitionComplete = false;

		if (mpCurrentConvTex == NULL)
		{
			mpCurrentConvTex = pNewTexture;
			mpTargetConvTex = pNewTexture;

			mfCurrentStrength = 0.0f;
			mfTargetStrength = fNewStrength;

			mfTransition = 0.0f;

			if (afDuration <= 0.0f)
			{
				mfCurrentStrength = fNewStrength;
				mfTargetStrength = fNewStrength;
			}
			else
			{
				mfTransitionSpeed = 1.0f / afDuration;
				mbTransitioning = true;
			}

			return;
		}

		if (mpTargetConvTex && mpTargetConvTex != mpCurrentConvTex)
		{
			mpResources->GetTextureManager()->Destroy(mpTargetConvTex);
		}

		mpTargetConvTex = pNewTexture;
		mfTargetStrength = fNewStrength;
		mfTransition = 0.0f;

		if (afDuration <= 0.0f)
		{
			SetTexture();
		}
		else
		{
			mfTransitionSpeed = 1.0f / afDuration;
			mbTransitioning = true;
		}
	}

	//-----------------------------------------------------------------------


	iTexture* cPostEffect_ColorConvTex::RenderEffect(iTexture *apInputTexture, iFrameBuffer *apFinalTempBuffer)
	{
		if (mbTransitioning)
		{
			mfTransition += mpCurrentComposite->GetCurrentFrameTime() * mfTransitionSpeed;

			if (mfTransition >= 1.0f)
			{
				SetTexture();
			}
		}

		/////////////////////////
		// Init render states
		mpCurrentComposite->SetFlatProjection();
		mpCurrentComposite->SetBlendMode(eMaterialBlendMode_None);
		mpCurrentComposite->SetChannelMode(eMaterialChannelMode_RGBA);

		/////////////////////////
		// Render the to final buffer
		// This function sets to frame buffer is post effect is last!
        SetFinalFrameBuffer(apFinalTempBuffer);

		mpCurrentComposite->SetTexture(0, apInputTexture);
		mpCurrentComposite->SetTexture(1, mpCurrentConvTex);
		mpCurrentComposite->SetTexture(2, mpTargetConvTex ? mpTargetConvTex : mpCurrentConvTex);

		mpCurrentComposite->SetProgram(mpColorConvType->mpColorConvProgram);
			
		if(mpColorConvType->mpColorConvProgram)
		{
			mpColorConvType->mpColorConvProgram->SetFloat(kVar_afTransition,		cMath::Clamp(mfTransition, 0.0f, 1.0f));
			mpColorConvType->mpColorConvProgram->SetFloat(kVar_afCurrentStrength,	cMath::Clamp(mfCurrentStrength, 0.0f, 1.0f));
			mpColorConvType->mpColorConvProgram->SetFloat(kVar_afTargetStrength,	cMath::Clamp(mfTargetStrength, 0.0f, 1.0f));
			mpColorConvType->mpColorConvProgram->SetInt(kVar_alColorMode,			static_cast<int>(mParams.mMode));
			mpColorConvType->mpColorConvProgram->SetVec3f(kVar_avLumWeights,		mParams.mvLumWeights);
		}
		
		DrawQuad(0,1,apInputTexture, true);
		
		return apFinalTempBuffer->GetColorBuffer(0)->ToTexture();
	}

	//-----------------------------------------------------------------------

	void cPostEffect_ColorConvTex::SetStrength(float afStrength)
	{
		const float fStrength = cMath::Clamp(afStrength, 0.0f, 1.0f);

		mfCurrentStrength = fStrength;
		mfTargetStrength  = fStrength;

		mfTransition = 0.0f;
		mfTransitionSpeed = 0.0f;
		mbTransitioning = false;
		mbClearOnTransitionComplete = false;
	}

	//-----------------------------------------------------------------------

	iTexture* cPostEffect_ColorConvTex::LoadTexture(const tString& asTexture)
	{
		iTexture* pTexture =mpResources->GetTextureManager()->Create1D(asTexture,false);

		if (pTexture == NULL)
		{
			Error("Could not load color conversion texture '%s'\n",asTexture.c_str());
			return NULL;
		}

		pTexture->SetWrapSTR(eTextureWrap_ClampToEdge);
		return pTexture;
	}

	void cPostEffect_ColorConvTex::SetTexture()
	{
		if (mbClearOnTransitionComplete)
		{
			ClearState();
			return;
		}

		if (mpCurrentConvTex && mpCurrentConvTex != mpTargetConvTex)
		{
			mpResources->GetTextureManager()->Destroy(mpCurrentConvTex);
		}

		mpCurrentConvTex = mpTargetConvTex;
		mfCurrentStrength = mfTargetStrength;

		mfTransition = 0.0f;
		mfTransitionSpeed = 0.0f;
		mbTransitioning = false;
		mbClearOnTransitionComplete = false;
	}

	//-----------------------------------------------------------------------

	void cPostEffect_ColorConvTex::ClearState()
	{
		if (mpTargetConvTex && mpTargetConvTex != mpCurrentConvTex)
		{
			mpResources->GetTextureManager()->Destroy(mpTargetConvTex);
		}

		if (mpCurrentConvTex)
		{
			mpResources->GetTextureManager()->Destroy(mpCurrentConvTex);
		}

		mpCurrentConvTex = NULL;
		mpTargetConvTex = NULL;

		mfCurrentStrength = 0.0f;
		mfTargetStrength = 0.0f;

		mfTransition = 0.0f;
		mfTransitionSpeed = 0.0f;
		mbTransitioning = false;
		mbClearOnTransitionComplete = false;
	}

	//-----------------------------------------------------------------------

	void cPostEffect_ColorConvTex::FadeOut(float afDuration)
	{
		if (mpCurrentConvTex == NULL)
		{
			ClearState();
			return;
		}
		
		if (mpTargetConvTex && mpTargetConvTex != mpCurrentConvTex)
		{
			mpResources->GetTextureManager()->Destroy(mpTargetConvTex);
		}
		
		mpTargetConvTex = mpCurrentConvTex;

		mfTargetStrength = 0.0f;
		mfTransition = 0.0f;
		mbClearOnTransitionComplete = true;

		if (afDuration <= 0.0f)
		{
			ClearState();
		}
		else
		{
			mfTransitionSpeed = 1.0f / afDuration;
			mbTransitioning = true;
		}
	}

	//-----------------------------------------------------------------------
}
