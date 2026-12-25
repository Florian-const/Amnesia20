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

#include "graphics/PostEffect_GaussianBlur.h"
#include "graphics/PostEffectComposite.h"

#include "graphics/Graphics.h"
#include "graphics/LowLevelGraphics.h"
#include "graphics/FrameBuffer.h"

#include "system/PreprocessParser.h"
#include "system/String.h"

namespace hpl {

	//////////////////////////////////////////////////////////////////////////
	// PROGRAM VARS
	//////////////////////////////////////////////////////////////////////////

	/*#define kVar_*/

	//////////////////////////////////////////////////////////////////////////
	// POST EFFECT BASE
	//////////////////////////////////////////////////////////////////////////

	//-----------------------------------------------------------------------

	cPostEffectType_GaussianBlur::cPostEffectType_GaussianBlur(cGraphics* apGraphics, cResources* apResources) : iPostEffectType("GaussianBlur", apGraphics, apResources)
	{
		/////////////////////
		// Load blur program
		cParserVarContainer vars;
		vars.Clear();
		vars.Add("UseUv");
		for (int i = 0; i < 2; ++i)
		{
			if (i == 1) vars.Add("BlurHorizontal");
			mpBlurProgram[i] = mpGraphics->CreateGpuProgramFromShaders(
				"GaussianBlur" + cString::ToString(i),
				"deferred_base_vtx.glsl",
				"posteffect_gaussian_blur_frag.glsl", &vars);
		}
	}

	//-----------------------------------------------------------------------

	cPostEffectType_GaussianBlur::~cPostEffectType_GaussianBlur(){}

	//-----------------------------------------------------------------------

	iPostEffect* cPostEffectType_GaussianBlur::CreatePostEffect(iPostEffectParams* apParams)
	{
		cPostEffect_GaussianBlur* pEffect = hplNew(cPostEffect_GaussianBlur, (mpGraphics, mpResources, this));
		cPostEffectParams_GaussianBlur* pBlurParams = static_cast<cPostEffectParams_GaussianBlur*>(apParams);
		return pEffect;
	}

	//-----------------------------------------------------------------------

	//////////////////////////////////////////////////////////////////////////
	// POST EFFECT
	//////////////////////////////////////////////////////////////////////////

	//-----------------------------------------------------------------------

	cPostEffect_GaussianBlur::cPostEffect_GaussianBlur(cGraphics* apGraphics, cResources* apResources, iPostEffectType* apType) : iPostEffect(apGraphics, apResources, apType)
	{
		cVector2l vSize = mpLowLevelGraphics->GetScreenSizeInt();

		for (int i = 0; i < 2; ++i)
		{
			mpBlurBuffer[i] = mpGraphics->GetTempFrameBuffer(vSize / mParams.mlTextureResDiv, ePixelFormat_RGBA16, i);
			if (mpBlurBuffer[i])
				mpBlurTexture[i] = mpBlurBuffer[i]->GetColorBuffer(0)->ToTexture();
		}

		mpPostEffectType_GaussianBlur = static_cast<cPostEffectType_GaussianBlur*>(mpType);
	}

	//-----------------------------------------------------------------------

	cPostEffect_GaussianBlur::~cPostEffect_GaussianBlur(){}

	//-----------------------------------------------------------------------

	void cPostEffect_GaussianBlur::OnSetParams(){}

	//-----------------------------------------------------------------------

	iTexture* cPostEffect_GaussianBlur::RenderEffect(iTexture* apInputTexture, iFrameBuffer* apFinalTempBuffer)
	{
		/////////////////////////
		// Init render states
		mpCurrentComposite->SetFlatProjection();
		mpCurrentComposite->SetBlendMode(eMaterialBlendMode_None);
		mpCurrentComposite->SetChannelMode(eMaterialChannelMode_RGBA);
		SetFinalFrameBuffer(apFinalTempBuffer);

		// Blur
		RenderBlur(apInputTexture);
		for (int lIteration = 1; lIteration < mParams.mlIterations; ++lIteration)
			RenderBlur(mpBlurTexture[1]);

		// Output
		SetFinalFrameBuffer(apFinalTempBuffer);
		mpCurrentComposite->SetTexture(0, mpBlurTexture[1]);
		DrawQuad(0, 1, mpBlurTexture[1], true);
		return apFinalTempBuffer->GetColorBuffer(0)->ToTexture();
	}

	//-----------------------------------------------------------------------

	void cPostEffect_GaussianBlur::RenderBlur(iTexture* apInputTex)
	{
		SetFrameBuffer(mpBlurBuffer[0]);
		mpCurrentComposite->SetProgram(mpPostEffectType_GaussianBlur->mpBlurProgram[0]);
		mpCurrentComposite->SetTexture(0, apInputTex);
		DrawQuad(0, 1, apInputTex, true);

		SetFrameBuffer(mpBlurBuffer[1]);
		mpCurrentComposite->SetProgram(mpPostEffectType_GaussianBlur->mpBlurProgram[1]);
		mpCurrentComposite->SetTexture(0, mpBlurTexture[0]);
		DrawQuad(0, 1, mpBlurTexture[0], true);
	}
};