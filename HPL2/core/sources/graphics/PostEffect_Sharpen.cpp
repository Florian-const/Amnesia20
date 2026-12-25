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

#include "graphics/PostEffect_Sharpen.h"
#include "graphics/PostEffectComposite.h"

#include "graphics/Graphics.h"
#include "graphics/GPUProgram.h"
#include "graphics/FrameBuffer.h"
#include "graphics/LowLevelGraphics.h"

#include "system/PreprocessParser.h"

namespace hpl {

	//////////////////////////////////////////////////////////////////////////
	// PROGRAM VARS
	//////////////////////////////////////////////////////////////////////////

	#define kVar_avLumWeights			0
	#define kVar_afLimitBright			2
	#define kVar_afSharpenStrength		3
	#define kVar_afPixelStep			4

	//////////////////////////////////////////////////////////////////////////
	// POST EFFECT BASE
	//////////////////////////////////////////////////////////////////////////

	//-----------------------------------------------------------------------

	cPostEffectType_Sharpen::cPostEffectType_Sharpen(cGraphics* apGraphics, cResources* apResources) : iPostEffectType("Sharpen", apGraphics, apResources)
	{
		///////////////////////////
		// Load programs
		cParserVarContainer vars;

		mpSharpenProgram = mpGraphics->CreateGpuProgramFromShaders(
			"Sharpen",
			"deferred_base_vtx.glsl",
			"posteffect_sharpen_frag.glsl",
			&vars);

		if (mpSharpenProgram)
		{
			mpSharpenProgram->GetVariableAsId("avLumWeights",		kVar_avLumWeights);
			mpSharpenProgram->GetVariableAsId("afLimitBright",		kVar_afLimitBright);
			mpSharpenProgram->GetVariableAsId("afSharpenStrength",	kVar_afSharpenStrength);
			mpSharpenProgram->GetVariableAsId("afPixelStep",		kVar_afPixelStep);
		}
	}

	//-----------------------------------------------------------------------

	cPostEffectType_Sharpen::~cPostEffectType_Sharpen()
	{

	}

	//-----------------------------------------------------------------------

	iPostEffect* cPostEffectType_Sharpen::CreatePostEffect(iPostEffectParams* apParams)
	{
		cPostEffect_Sharpen* pEffect = hplNew(cPostEffect_Sharpen, (mpGraphics, mpResources, this));
		cPostEffectParams_Sharpen* pSharpenParams = static_cast<cPostEffectParams_Sharpen*>(apParams);
		return pEffect;
	}

	//-----------------------------------------------------------------------

	//////////////////////////////////////////////////////////////////////////
	// POST EFFECT
	//////////////////////////////////////////////////////////////////////////

	//-----------------------------------------------------------------------

	cPostEffect_Sharpen::cPostEffect_Sharpen(cGraphics* apGraphics, cResources* apResources, iPostEffectType* apType) : iPostEffect(apGraphics, apResources, apType)
	{
		mpPostEffectType_Sharpen = static_cast<cPostEffectType_Sharpen*>(mpType);
	}

	//-----------------------------------------------------------------------

	cPostEffect_Sharpen::~cPostEffect_Sharpen()
	{

	}

	//-----------------------------------------------------------------------

	void cPostEffect_Sharpen::OnSetParams()
	{

	}

	//-----------------------------------------------------------------------

	void cPostEffect_Sharpen::SetSharpness(float afX)
	{
		mParams.mfSharpenStrength = afX;
		SetDisabled(afX <= kEpsilonf);
	}

	//-----------------------------------------------------------------------

	iTexture* cPostEffect_Sharpen::RenderEffect(iTexture* apInputTexture, iFrameBuffer* apFinalTempBuffer)
	{
		/////////////////////////
		// Init render states
		mpCurrentComposite->SetFlatProjection();
		mpCurrentComposite->SetBlendMode(eMaterialBlendMode_None);
		mpCurrentComposite->SetChannelMode(eMaterialChannelMode_RGBA);

		/////////////////////////
		// Render the to final buffer
		SetFinalFrameBuffer(apFinalTempBuffer);

		iGpuProgram* pSharpenProgram = mpPostEffectType_Sharpen->mpSharpenProgram;
		mpCurrentComposite->SetProgram(pSharpenProgram);

		if (pSharpenProgram)
		{
			pSharpenProgram->SetVec3f(kVar_avLumWeights,		mParams.mvLumWeights);
			pSharpenProgram->SetFloat(kVar_afLimitBright,		mParams.mfLimitBright);
			pSharpenProgram->SetFloat(kVar_afSharpenStrength,	mParams.mfSharpenStrength);
			pSharpenProgram->SetFloat(kVar_afPixelStep,			mpLowLevelGraphics->GetScreenSizeFloat().y/2160);
		}

		mpCurrentComposite->SetTexture(0, apInputTexture);

		DrawQuad(0, 1, apInputTexture, true);

		return apFinalTempBuffer->GetColorBuffer(0)->ToTexture();
	}

	//-----------------------------------------------------------------------

};