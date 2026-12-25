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

#include "graphics/PostEffect_FXAA.h"
#include "graphics/PostEffectComposite.h"

#include "graphics/Graphics.h"
#include "graphics/GPUProgram.h"
#include "graphics/FrameBuffer.h"

#include "system/PreprocessParser.h"

namespace hpl {

	//////////////////////////////////////////////////////////////////////////
	// PROGRAM VARS
	//////////////////////////////////////////////////////////////////////////

	#define kVar_mfEdgeThresholdMin		0
	#define kVar_mfEdgeThreshold		1
	#define kVar_mfSubpixelQuality		2
	#define kVar_mlSearchSteps			3

	//////////////////////////////////////////////////////////////////////////
	// POST EFFECT BASE
	//////////////////////////////////////////////////////////////////////////

	//-----------------------------------------------------------------------

	cPostEffectType_FXAA::cPostEffectType_FXAA(cGraphics* apGraphics, cResources* apResources) : iPostEffectType("FXAA", apGraphics, apResources)
	{
		///////////////////////////
		// Load programs
		cParserVarContainer vars;

		mpFXAAProgram = mpGraphics->CreateGpuProgramFromShaders(
			"FXAA",
			"deferred_base_vtx.glsl",
			"posteffect_fxaa_frag.glsl",
			&vars);

		if (mpFXAAProgram)
		{
			mpFXAAProgram->GetVariableAsId("afEdgeThresholdMin",	kVar_mfEdgeThresholdMin);
			mpFXAAProgram->GetVariableAsId("afEdgeThreshold",		kVar_mfEdgeThreshold);
			mpFXAAProgram->GetVariableAsId("afSubpixelQuality",		kVar_mfSubpixelQuality);
			mpFXAAProgram->GetVariableAsId("alSearchSteps",			kVar_mlSearchSteps);
		}
	}

	//-----------------------------------------------------------------------

	cPostEffectType_FXAA::~cPostEffectType_FXAA(){}

	//-----------------------------------------------------------------------

	iPostEffect* cPostEffectType_FXAA::CreatePostEffect(iPostEffectParams* apParams)
	{
		cPostEffect_FXAA* pEffect = hplNew(cPostEffect_FXAA, (mpGraphics, mpResources, this));
		cPostEffectParams_FXAA* pFXAAParams = static_cast<cPostEffectParams_FXAA*>(apParams);
		return pEffect;
	}

	//-----------------------------------------------------------------------

	//////////////////////////////////////////////////////////////////////////
	// POST EFFECT
	//////////////////////////////////////////////////////////////////////////

	//-----------------------------------------------------------------------

	cPostEffect_FXAA::cPostEffect_FXAA(cGraphics* apGraphics, cResources* apResources, iPostEffectType* apType) : iPostEffect(apGraphics, apResources, apType)
	{
		mpPostEffectType_FXAA = static_cast<cPostEffectType_FXAA*>(mpType);
	}

	//-----------------------------------------------------------------------

	cPostEffect_FXAA::~cPostEffect_FXAA(){}

	//-----------------------------------------------------------------------

	void cPostEffect_FXAA::OnSetParams(){}

	//-----------------------------------------------------------------------

	iTexture* cPostEffect_FXAA::RenderEffect(iTexture* apInputTexture, iFrameBuffer* apFinalTempBuffer)
	{
		/////////////////////////
		// Init render states
		mpCurrentComposite->SetFlatProjection();
		mpCurrentComposite->SetBlendMode(eMaterialBlendMode_None);
		mpCurrentComposite->SetChannelMode(eMaterialChannelMode_RGBA);

		/////////////////////////
		// Render the to final buffer
		SetFinalFrameBuffer(apFinalTempBuffer);

		iGpuProgram* pFXAAProgram = mpPostEffectType_FXAA->mpFXAAProgram;
		mpCurrentComposite->SetProgram(pFXAAProgram);

		if (pFXAAProgram)
		{
			pFXAAProgram->SetFloat(	kVar_mfEdgeThresholdMin,	mParams.mfEdgeThresholdMin);
			pFXAAProgram->SetFloat(	kVar_mfEdgeThreshold,	mParams.mfEdgeThreshold);
			pFXAAProgram->SetFloat(	kVar_mfSubpixelQuality,	mParams.mfSubpixelQuality);
			pFXAAProgram->SetInt(	kVar_mlSearchSteps,		mParams.mlSearchSteps);
		}

		mpCurrentComposite->SetTexture(0, apInputTexture);

		DrawQuad(0, 1, apInputTexture, true);

		return apFinalTempBuffer->GetColorBuffer(0)->ToTexture();
	}

	//-----------------------------------------------------------------------

};