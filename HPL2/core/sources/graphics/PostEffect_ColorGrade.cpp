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

#include "graphics/PostEffect_ColorGrade.h"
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

	#define kVar_abGamma					1
	#define kVar_afGamma					2

	#define kVar_abVibrance					3
	#define kVar_afVibrance					4

	#define kVar_abDarknessDesat			5
	#define kVar_afDarknessDesatLumMin		6
	#define kVar_afDarknessDesatLumMax		7
	#define kVar_afDarknessDesatMaxAmount	8

	#define kVar_avLumWeights				12

	//////////////////////////////////////////////////////////////////////////
	// POST EFFECT BASE
	//////////////////////////////////////////////////////////////////////////

	//-----------------------------------------------------------------------

	cPostEffectType_ColorGrade::cPostEffectType_ColorGrade(cGraphics* apGraphics, cResources* apResources) : iPostEffectType("ColorGrade", apGraphics, apResources)
	{
		///////////////////////////
		// Load programs
		cParserVarContainer vars;

		//if (mParams.mbBrightness && 
		//	!apGraphics->GetLowLevel()->GetUseGammaCorrection()) 
		//									vars.Add("Brightness");
		//if (mParams.mbDarknessDesaturation) vars.Add("DarknessDesaturation");
		//if (mParams.mbVibrance)				vars.Add("Vibrance");

		mpColorGradeProgram = mpGraphics->CreateGpuProgramFromShaders(
			"ColorGrade",
			"deferred_base_vtx.glsl",
			"posteffect_color_grade_frag.glsl",
			&vars);

		if (mpColorGradeProgram)
		{
			mpColorGradeProgram->GetVariableAsId("abGamma",					kVar_abGamma);
			mpColorGradeProgram->GetVariableAsId("afGamma",					kVar_afGamma);
			
			mpColorGradeProgram->GetVariableAsId("abVibrance",				kVar_abVibrance);
			mpColorGradeProgram->GetVariableAsId("afVibrance",				kVar_afVibrance);

			mpColorGradeProgram->GetVariableAsId("abDarknessDesaturation",	kVar_abDarknessDesat);
			mpColorGradeProgram->GetVariableAsId("afDarknessDesatLumMin",	kVar_afDarknessDesatLumMin);
			mpColorGradeProgram->GetVariableAsId("afDarknessDesatLumMax",	kVar_afDarknessDesatLumMax);
			mpColorGradeProgram->GetVariableAsId("afDarknessDesatMaxAmount",kVar_afDarknessDesatMaxAmount);

			mpColorGradeProgram->GetVariableAsId("avLumWeights",			kVar_avLumWeights);
		}
	}

	//-----------------------------------------------------------------------

	cPostEffectType_ColorGrade::~cPostEffectType_ColorGrade()
	{

	}

	//-----------------------------------------------------------------------

	iPostEffect* cPostEffectType_ColorGrade::CreatePostEffect(iPostEffectParams* apParams)
	{
		cPostEffect_ColorGrade* pEffect = hplNew(cPostEffect_ColorGrade, (mpGraphics, mpResources, this));
		cPostEffectParams_ColorGrade* pColorGradeParams = static_cast<cPostEffectParams_ColorGrade*>(apParams);
		return pEffect;
	}

	//-----------------------------------------------------------------------

	//////////////////////////////////////////////////////////////////////////
	// POST EFFECT
	//////////////////////////////////////////////////////////////////////////

	//-----------------------------------------------------------------------

	cPostEffect_ColorGrade::cPostEffect_ColorGrade(cGraphics* apGraphics, cResources* apResources, iPostEffectType* apType) : iPostEffect(apGraphics, apResources, apType)
	{
		mpPostEffectType_ColorGrade = static_cast<cPostEffectType_ColorGrade*>(mpType);
	}

	//-----------------------------------------------------------------------

	cPostEffect_ColorGrade::~cPostEffect_ColorGrade()
	{

	}

	//-----------------------------------------------------------------------

	void cPostEffect_ColorGrade::OnSetParams()
	{

	}

	//-----------------------------------------------------------------------


	iTexture* cPostEffect_ColorGrade::RenderEffect(iTexture* apInputTexture, iFrameBuffer* apFinalTempBuffer)
	{
		/////////////////////////
		// Init render states
		mpCurrentComposite->SetFlatProjection();
		mpCurrentComposite->SetBlendMode(eMaterialBlendMode_None);
		mpCurrentComposite->SetChannelMode(eMaterialChannelMode_RGBA);

		/////////////////////////
		// Render the to final buffer
		SetFinalFrameBuffer(apFinalTempBuffer);

		iGpuProgram* pColGradeProgram = mpPostEffectType_ColorGrade->mpColorGradeProgram;
		mpCurrentComposite->SetProgram(pColGradeProgram);

		if (pColGradeProgram)
		{
			pColGradeProgram->SetFloat(kVar_abGamma,					mParams.mbGamma && !mpGraphics->GetLowLevel()->GetUseGammaCorrection());
			pColGradeProgram->SetFloat(kVar_afGamma,					mpLowLevelGraphics->GetBrightness());
			
			pColGradeProgram->SetFloat(kVar_abVibrance,					mParams.mbVibrance);
			pColGradeProgram->SetFloat(kVar_afVibrance,					mParams.mfVibrance);

			pColGradeProgram->SetFloat(kVar_abDarknessDesat,			mParams.mbDarknessDesaturation);
			pColGradeProgram->SetFloat(kVar_afDarknessDesatLumMin,		mParams.mfDarknessDesatLumMin);
			pColGradeProgram->SetFloat(kVar_afDarknessDesatLumMax,		mParams.mfDarknessDesatLumMax);
			pColGradeProgram->SetFloat(kVar_afDarknessDesatMaxAmount,	mParams.mfDarknessDesatMaxAmount);

			pColGradeProgram->SetVec3f(kVar_avLumWeights,				mParams.mvLumWeights);
		}

		mpCurrentComposite->SetTexture(0, apInputTexture);

		DrawQuad(0, 1, apInputTexture, true);

		return apFinalTempBuffer->GetColorBuffer(0)->ToTexture();
	}

	//-----------------------------------------------------------------------

};