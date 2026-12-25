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

#include "graphics/PostEffect_sRGBEncode.h"
#include "graphics/PostEffectComposite.h"

#include "graphics/Graphics.h"
#include "graphics/LowLevelGraphics.h"
#include "system/LowLevelSystem.h"
#include "graphics/GPUProgram.h"
#include "graphics/FrameBuffer.h"

#include "resources/Resources.h"
#include "system/PreprocessParser.h"
#include "system/String.h"

#include "math/Math.h"

namespace hpl {

	//////////////////////////////////////////////////////////////////////////
	// PROGRAM VARS
	//////////////////////////////////////////////////////////////////////////

	#define kVar_afDefaultExposure	0
	#define kVar_abHighDynamicRange 1
	#define kVar_abManualEncode		2

	//////////////////////////////////////////////////////////////////////////
	// POST EFFECT BASE
	//////////////////////////////////////////////////////////////////////////

	//-----------------------------------------------------------------------

	cPostEffectType_sRGBEncode::cPostEffectType_sRGBEncode(cGraphics* apGraphics, cResources* apResources) : iPostEffectType("sRGBEncode", apGraphics, apResources)
	{
		///////////////////////////
		// Load programs
		cParserVarContainer vars;
		vars.Add("UseUv");

		mpEncodeProgram = mpGraphics->CreateGpuProgramFromShaders(
			"sRGBEncode",
			"deferred_base_vtx.glsl",
			"posteffect_srgb_encode_frag.glsl", 
			&vars);

		if (mpEncodeProgram)
		{
			mpEncodeProgram->GetVariableAsId("afDefaultExposure",	kVar_afDefaultExposure);
			mpEncodeProgram->GetVariableAsId("abHighDynamicRange",	kVar_abHighDynamicRange);
			mpEncodeProgram->GetVariableAsId("abManualEncode",		kVar_abManualEncode);
		}
	}

	//-----------------------------------------------------------------------

	cPostEffectType_sRGBEncode::~cPostEffectType_sRGBEncode()
	{

	}

	//-----------------------------------------------------------------------

	iPostEffect* cPostEffectType_sRGBEncode::CreatePostEffect(iPostEffectParams* apParams)
	{
		cPostEffect_sRGBEncode* pEffect = hplNew(cPostEffect_sRGBEncode, (mpGraphics, mpResources, this));
		cPostEffectParams_sRGBEncode* pEncodeParams = static_cast<cPostEffectParams_sRGBEncode*>(apParams);
		return pEffect;
	}

	//-----------------------------------------------------------------------

	//////////////////////////////////////////////////////////////////////////
	// POST EFFECT
	//////////////////////////////////////////////////////////////////////////

	//-----------------------------------------------------------------------

	cPostEffect_sRGBEncode::cPostEffect_sRGBEncode(cGraphics* apGraphics, cResources* apResources, iPostEffectType* apType) : iPostEffect(apGraphics, apResources, apType)
	{
		mpPostEffectType_sRGBEncode = static_cast<cPostEffectType_sRGBEncode*>(mpType);
		mbFirstRun = true;
	}

	//-----------------------------------------------------------------------

	cPostEffect_sRGBEncode::~cPostEffect_sRGBEncode()
	{

	}

	//-----------------------------------------------------------------------

	void cPostEffect_sRGBEncode::OnSetParams()
	{

	}

	//-----------------------------------------------------------------------


	iTexture* cPostEffect_sRGBEncode::RenderEffect(iTexture* apInputTexture, iFrameBuffer* apFinalTempBuffer)
	{
		/////////////////////////
		// Init render states
		mpCurrentComposite->SetFlatProjection();
		mpCurrentComposite->SetBlendMode(eMaterialBlendMode_None);
		mpCurrentComposite->SetChannelMode(eMaterialChannelMode_RGBA);

		/////////////////////////
		// Render the to final buffer
		SetFinalFrameBuffer(apFinalTempBuffer);

		///////////////
		// Auto/manual
		iFrameBuffer* pDestFrameBuffer = apFinalTempBuffer;
		if (mbIsLastEffect)
		{
			cRenderTarget* pRenderTarget = mpCurrentComposite->GetCurrentRenderTarget();
			pDestFrameBuffer = pRenderTarget ? pRenderTarget->mpFrameBuffer : nullptr;
		}

		const bool bSRGBFeature =
			mpGraphics->GetLowLevel()->GetCaps(eGraphicCaps_sRGBFrameBuffer) != 0;

		bool bIsSRGB = false;
		if (pDestFrameBuffer)
			bIsSRGB = (pDestFrameBuffer->GetColorEncoding(0) == eFrameBufferColorEncoding_SRGB);
		else
			bIsSRGB = (mpGraphics->GetLowLevel()->GetCaps(GraphicCaps_FrameBufferSRGBCapable) != 0);

		mbManualEncode = !(bSRGBFeature && bIsSRGB);
		mpGraphics->GetLowLevel()->SetFrameBufferStandardRGB(bSRGBFeature && bIsSRGB);

		LogEncodeTechnique(bSRGBFeature, bIsSRGB, mbManualEncode, mbFinalFrameBufferUsed);

		///////////////
		// Program
		iGpuProgram* pEncodeProgram = mpPostEffectType_sRGBEncode->mpEncodeProgram;
		mpCurrentComposite->SetProgram(pEncodeProgram);

		if (pEncodeProgram)
		{
			pEncodeProgram->SetInt(kVar_abHighDynamicRange,		mpCurrentComposite->GetCompositeTonemapped() ? 0 : 1);
			pEncodeProgram->SetFloat(kVar_afDefaultExposure,	mParams.mfDefaultExposure);
			pEncodeProgram->SetInt(kVar_abManualEncode,			mbManualEncode ? 1 : 0);
		}

		mpCurrentComposite->SetTexture(0, apInputTexture);

		DrawQuad(0, 1, apInputTexture, true);

		///////////////
		// Reset
		mbFirstRun = false;

		mpCurrentComposite->SetBlendMode(eMaterialBlendMode_None);
		mpCurrentComposite->SetProgram(NULL);
		
		mpGraphics->GetLowLevel()->SetFrameBufferStandardRGB(false);

		return apFinalTempBuffer->GetColorBuffer(0)->ToTexture();
	}

	//-----------------------------------------------------------------------

	void cPostEffect_sRGBEncode::LogEncodeTechnique(
		bool abFeatureExists, 
		bool abDestinationIsSRGB, 
		bool abManuallyEncode, 
		bool abThisIsTheFinalPostEffect)
	{
		if (!mbFirstRun) return;

		tString sEncTq = abManuallyEncode ? "a manual encode through shader" : "an automatic encode through hardware";
		tString sGCaps = abFeatureExists ?	"GL Extension exists" : "GL Extension does not exist";
		tString sFCaps = abDestinationIsSRGB ? "the framebuffer is sRGB" : "the framebuffer is not sRGB";
		tString sFinal = abThisIsTheFinalPostEffect ? "this shader is the last to run" : "this shader is not last to run";

		Log("\nsRGB Encoding\n--------------------------------------------------------\n");
		Log("Running %s, since:\n\t- %s, and\n\t- %s as %s.\n", sEncTq.c_str(), sGCaps.c_str(), sFCaps.c_str(), sFinal.c_str());
		Log("--------------------------------------------------------\n");
	}

};