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

#include "graphics/PostEffect_ImageTrail.h"

#include "graphics/Graphics.h"

#include "graphics/LowLevelGraphics.h"
#include "graphics/PostEffectComposite.h"
#include "graphics/FrameBuffer.h"
#include "graphics/Texture.h"
#include "graphics/GPUProgram.h"
#include "graphics/GPUShader.h"

#include "system/PreprocessParser.h"
#include "system/String.h"

namespace hpl {

	//-----------------------------------------------------------------------

	//////////////////////////////////////////////////////////////////////////
	// PROGRAM VARS
	//////////////////////////////////////////////////////////////////////////
	
	//-----------------------------------------------------------------------

	#define kVar_afAlpha			0
	#define kVar_afCenterAmount		1
	#define kVar_afCenterRadius		2
	#define kVar_afCenterFeather	3

	//-----------------------------------------------------------------------

	//////////////////////////////////////////////////////////////////////////
	// POST EFFECT BASE
	//////////////////////////////////////////////////////////////////////////

	//-----------------------------------------------------------------------

	cPostEffectType_ImageTrail::cPostEffectType_ImageTrail(cGraphics* apGraphics, cResources* apResources) : iPostEffectType("ImageTrail", apGraphics, apResources)
	{
		cParserVarContainer vars;
		vars.Add("UseUv");

		mpProgram = mpGraphics->CreateGpuProgramFromShaders("ImageTrail", "deferred_base_vtx.glsl", "posteffect_image_trail_frag.glsl", &vars);
		
		if (mpProgram)
		{
			mpProgram->GetVariableAsId("afAlpha", kVar_afAlpha);
			mpProgram->GetVariableAsId("afCenterAmount", kVar_afCenterAmount);
			mpProgram->GetVariableAsId("afCenterRadius", kVar_afCenterRadius);
			mpProgram->GetVariableAsId("afCenterFeather", kVar_afCenterFeather);
		}
	}

	//-----------------------------------------------------------------------

	cPostEffectType_ImageTrail::~cPostEffectType_ImageTrail()
	{

	}

	//-----------------------------------------------------------------------

	iPostEffect* cPostEffectType_ImageTrail::CreatePostEffect(iPostEffectParams* apParams)
	{
		cPostEffect_ImageTrail* pEffect = hplNew(cPostEffect_ImageTrail, (mpGraphics, mpResources, this));
		cPostEffectParams_ImageTrail* pImageTrailParams = static_cast<cPostEffectParams_ImageTrail*>(apParams);

		return pEffect;
	}

	//-----------------------------------------------------------------------

	//////////////////////////////////////////////////////////////////////////
	// POST EFFECT
	//////////////////////////////////////////////////////////////////////////

	//-----------------------------------------------------------------------

	cPostEffect_ImageTrail::cPostEffect_ImageTrail(cGraphics* apGraphics, cResources* apResources, iPostEffectType* apType) : iPostEffect(apGraphics, apResources, apType)
	{
		cVector2l vSize = mpLowLevelGraphics->GetScreenSizeInt();

		static int lId = 0; ++lId;
		tString sTexName = "ImageTrailTexture_" + cString::ToString(lId);
		tString sBufName = "ImageTrailBuffer_" + cString::ToString(lId);

		mpAccumTexture = mpGraphics->CreateTexture(sTexName, eTextureType_Rect, eTextureUsage_RenderTarget);
		mpAccumTexture->CreateFromRawData(cVector3l(vSize.x, vSize.y, 1), ePixelFormat_RGB16, NULL);

		mpAccumBuffer = mpGraphics->CreateFrameBuffer(sBufName);
		mpAccumBuffer->SetTexture2D(0, mpAccumTexture);
		if (mpAccumBuffer->CompileAndValidate() == false)
		{
			Error("Could not compile and validate image trail frame buffer!\n");
		}

		mpImageTrailType = static_cast<cPostEffectType_ImageTrail*>(mpType);

		mbClearFrameBuffer = true;
	}

	//-----------------------------------------------------------------------

	cPostEffect_ImageTrail::~cPostEffect_ImageTrail()
	{

	}

	//-----------------------------------------------------------------------

	void cPostEffect_ImageTrail::Reset()
	{
		mbClearFrameBuffer = true;
	}

	//-----------------------------------------------------------------------

	void cPostEffect_ImageTrail::OnSetParams()
	{

	}

	//-----------------------------------------------------------------------

	void cPostEffect_ImageTrail::OnSetActive(bool abX)
	{
		if (abX == false)
		{
			Reset();
		}
	}

	//-----------------------------------------------------------------------

	iTexture* cPostEffect_ImageTrail::RenderEffect(iTexture* apInputTexture, iFrameBuffer* apFinalTempBuffer)
	{
		/////////////////////////
		// Init render states
		mpCurrentComposite->SetFlatProjection();
		mpCurrentComposite->SetBlendMode(eMaterialBlendMode_Alpha);
		mpCurrentComposite->SetChannelMode(eMaterialChannelMode_RGBA);
		mpCurrentComposite->SetTextureRange(NULL, 0);

		/////////////////////////
		// Render to accumulation buffer
		mpCurrentComposite->SetFrameBuffer(mpAccumBuffer);

		mpCurrentComposite->SetProgram(mpImageTrailType->mpProgram);

		if (mpImageTrailType->mpProgram)
		{
			mpImageTrailType->mpProgram->SetFloat(kVar_afCenterAmount, mParams.mfCenterAmount);
			mpImageTrailType->mpProgram->SetFloat(kVar_afCenterFeather, mParams.mfCenterFeather);
			mpImageTrailType->mpProgram->SetFloat(kVar_afCenterRadius, mParams.mfCenterRadius);
		}

		if (mbClearFrameBuffer)
		{
			mpCurrentComposite->ClearFrameBuffer(eClearFrameBufferFlag_Color, true);
			mbClearFrameBuffer = false;

			if (mpImageTrailType->mpProgram)
				mpImageTrailType->mpProgram->SetFloat(kVar_afAlpha, 1.0f);
		}
		else
		{
			float fFrameTime = mpCurrentComposite->GetCurrentFrameTime();
			
			float fAlpha30 = exp(-0.45f * mParams.mfAmount);
			float fRetention30 = 1.0f - fAlpha30;
			float fAmount = 1.0f - pow(fRetention30, fFrameTime * 30.0f);

			if (mpImageTrailType->mpProgram)
				mpImageTrailType->mpProgram->SetFloat(kVar_afAlpha, fAmount);
		}

		mpCurrentComposite->SetTexture(0, apInputTexture);

		DrawQuad(0, 1, apInputTexture, true);

		mpCurrentComposite->SetProgram(NULL);
		mpCurrentComposite->SetBlendMode(eMaterialBlendMode_None);

		return mpAccumTexture;
	}

	//-----------------------------------------------------------------------

}
