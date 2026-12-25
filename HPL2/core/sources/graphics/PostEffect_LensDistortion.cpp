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

#include "graphics/PostEffect_LensDistortion.h"
#include "graphics/PostEffectComposite.h"

#include "graphics/Graphics.h"
#include "graphics/LowLevelGraphics.h"
#include "graphics/GPUProgram.h"
#include "graphics/FrameBuffer.h"

#include "resources/Resources.h"
#include "system/PreprocessParser.h"
#include "system/String.h"
#include "system/LowLevelSystem.h"

#include "math/Math.h"

namespace hpl {

	//////////////////////////////////////////////////////////////////////////
	// PROGRAM VARS
	//////////////////////////////////////////////////////////////////////////

	#define kVar_abBarrelDistortion			0
	#define kVar_afBarrelDistortion			1

	#define kVar_abChromaticAberration		2
	#define kVar_abChromaticAberrationRed	3
	#define kVar_abChromaticAberrationBlue	4
	#define kVar_afChromaticAberration		5
	#define kVar_afChromaticAberrationShape	6

	#define kVar_abVignette					7
	#define kVar_afVignette					8
	#define kVar_afVignetteShape			9


	//////////////////////////////////////////////////////////////////////////
	// POST EFFECT BASE
	//////////////////////////////////////////////////////////////////////////

	//-----------------------------------------------------------------------

	cPostEffectType_LensDistortion::cPostEffectType_LensDistortion(cGraphics* apGraphics, cResources* apResources) : iPostEffectType("LensDistortion", apGraphics, apResources)
	{
		///////////////////////////
		// Load programs
		cParserVarContainer vars;
		vars.Add("UseUv");
		vars.Add("UseUvCoord1");

		mpLensDistortionProgram = mpGraphics->CreateGpuProgramFromShaders(
			"LensDistortion",
			"deferred_base_vtx.glsl",
			"posteffect_lens_distortion_frag.glsl", 
			&vars);

		if (mpLensDistortionProgram)
		{
			mpLensDistortionProgram->GetVariableAsId("abBarrelDistortion", kVar_abBarrelDistortion);
			mpLensDistortionProgram->GetVariableAsId("afBarrelDistortion", kVar_afBarrelDistortion);

			mpLensDistortionProgram->GetVariableAsId("abChromaticAberration",		kVar_abChromaticAberration);
			mpLensDistortionProgram->GetVariableAsId("abChromaticAberrationRed",	kVar_abChromaticAberrationRed);
			mpLensDistortionProgram->GetVariableAsId("abChromaticAberrationBlue",	kVar_abChromaticAberrationBlue);
			mpLensDistortionProgram->GetVariableAsId("afChromaticAberration",		kVar_afChromaticAberration);
			mpLensDistortionProgram->GetVariableAsId("afChromaticAberrationShape",	kVar_afChromaticAberrationShape);

			mpLensDistortionProgram->GetVariableAsId("abVignette",		kVar_abVignette);
			mpLensDistortionProgram->GetVariableAsId("afVignette",		kVar_afVignette);
			mpLensDistortionProgram->GetVariableAsId("afVignetteShape",	kVar_afVignetteShape);
		}
	}

	//-----------------------------------------------------------------------

	cPostEffectType_LensDistortion::~cPostEffectType_LensDistortion(){}

	//-----------------------------------------------------------------------

	iPostEffect* cPostEffectType_LensDistortion::CreatePostEffect(iPostEffectParams* apParams)
	{
		cPostEffect_LensDistortion* pEffect = hplNew(cPostEffect_LensDistortion, (mpGraphics, mpResources, this));
		cPostEffectParams_LensDistortion* pLensDistParams = static_cast<cPostEffectParams_LensDistortion*>(apParams);
		return pEffect;
	}

	//-----------------------------------------------------------------------

	//////////////////////////////////////////////////////////////////////////
	// POST EFFECT
	//////////////////////////////////////////////////////////////////////////

	//-----------------------------------------------------------------------

	cPostEffect_LensDistortion::cPostEffect_LensDistortion(cGraphics* apGraphics, cResources* apResources, iPostEffectType* apType) : iPostEffect(apGraphics, apResources, apType)
	{
		mpPostEffectType_LensDistortion = static_cast<cPostEffectType_LensDistortion*>(mpType);
	}

	//-----------------------------------------------------------------------

	cPostEffect_LensDistortion::~cPostEffect_LensDistortion(){}

	//-----------------------------------------------------------------------

	void cPostEffect_LensDistortion::OnSetParams(){}

	//-----------------------------------------------------------------------

	iTexture* cPostEffect_LensDistortion::RenderEffect(iTexture* apInputTexture, iFrameBuffer* apFinalTempBuffer)
	{
		if (!mpLowLevelGraphics->GetCaps(eGraphicCaps_ShaderModel_4))
		{
			Error("\nSkipping Lens Distortion Post-effect. ShaderModel 4 not available!\n");
			return apInputTexture;
		}

		/////////////////////////
		// Init render states
		mpCurrentComposite->SetFlatProjection();
		mpCurrentComposite->SetBlendMode(eMaterialBlendMode_None);
		mpCurrentComposite->SetChannelMode(eMaterialChannelMode_RGBA);

		/////////////////////////
		// Render to the final buffer
		SetFinalFrameBuffer(apFinalTempBuffer);

		iGpuProgram* pLensDistProgram = mpPostEffectType_LensDistortion->mpLensDistortionProgram;
		mpCurrentComposite->SetProgram(pLensDistProgram);

		if (pLensDistProgram)
		{
			pLensDistProgram->SetInt(kVar_abBarrelDistortion,	mParams.mbBarrelDistortion ? 1 : 0);
			pLensDistProgram->SetFloat(kVar_afBarrelDistortion, mParams.mfBarrelDistortion);

			pLensDistProgram->SetInt(kVar_abChromaticAberration,		mParams.mbChromaticAberration ? 1 : 0);
			pLensDistProgram->SetInt(kVar_abChromaticAberrationRed,		mParams.mbChromaticAberrationRed ? 1 : 0);
			pLensDistProgram->SetInt(kVar_abChromaticAberrationBlue,	mParams.mbChromaticAberrationBlue ? 1 : 0);
			pLensDistProgram->SetFloat(kVar_afChromaticAberration,		mParams.mfChromaticAberration);
			pLensDistProgram->SetFloat(kVar_afChromaticAberrationShape,	mParams.mfChromaticAberrationShape);
		
			pLensDistProgram->SetInt(kVar_abVignette,			mParams.mbVignette ? 1:0);
			pLensDistProgram->SetFloat(kVar_afVignette,			mParams.mfVignette);
			pLensDistProgram->SetFloat(kVar_afVignetteShape,	mParams.mfVignetteShape);

		}

		mpCurrentComposite->SetTexture(0, apInputTexture);
		
		DrawQuad(0, 1, apInputTexture, true);
		
		return apFinalTempBuffer->GetColorBuffer(0)->ToTexture();
	}

	//-----------------------------------------------------------------------

};