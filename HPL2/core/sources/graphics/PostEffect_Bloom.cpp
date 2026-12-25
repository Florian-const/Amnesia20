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

#include "graphics/PostEffect_Bloom.h"
#include "graphics/PostEffectComposite.h"
#include "graphics/PostEffect_Tonemap.h"

#include "graphics/RendererDeferred.h"
#include "graphics/Graphics.h"
#include "graphics/LowLevelGraphics.h"
#include "graphics/GPUProgram.h"
#include "graphics/FrameBuffer.h"
#include "graphics/Texture.h"

#include "system/PreprocessParser.h"
#include "system/String.h"
#include "math/Math.h"

namespace hpl {

	//////////////////////////////////////////////////////////////////////////
	// PROGRAM VARS
	//////////////////////////////////////////////////////////////////////////

	#define kVar_avLumWeights			0

	#define kVar_afBloomLumMin			1
	#define kVar_afBloomLumMax			2
	#define kVar_afBloomStrength		3
	#define kVar_afBloomSaturation		4
	#define kVar_afBloomBlurStrength	5

	//////////////////////////////////////////////////////////////////////////
	// POST EFFECT BASE
	//////////////////////////////////////////////////////////////////////////

	//-----------------------------------------------------------------------

	cPostEffectType_HDRBloom::cPostEffectType_HDRBloom(cGraphics* apGraphics, cResources* apResources) : iPostEffectType("HDRBloom", apGraphics, apResources)
	{
		////////////////////////////////////////////////////////////////////
		// Load bloom threshold program
		cParserVarContainer vars;
		vars.Clear();
		vars.Add("UseUv");
		mpThresholdProgram = mpGraphics->CreateGpuProgramFromShaders(
			"BloomThreshold",
			"deferred_base_vtx.glsl",
			"posteffect_bloom_threshold_frag.glsl", &vars);

		// Uniforms
		if (mpThresholdProgram)
		{
			mpThresholdProgram->GetVariableAsId("avLumWeights",		kVar_avLumWeights);
			mpThresholdProgram->GetVariableAsId("afBloomLumMin",	kVar_afBloomLumMin);
			mpThresholdProgram->GetVariableAsId("afBloomLumMax",	kVar_afBloomLumMax);
		}

		////////////////////////////////////////////////////////////////////
		// Load bloom blur program
		vars.Clear();
		vars.Add("UseUv");
		vars.Add("BloomBlur");
		for (int i = 0; i < 2; ++i)
		{
			if (i == 1) vars.Add("BlurHorizontal");
			mpBlurProgram[i] = mpGraphics->CreateGpuProgramFromShaders(
				"BloomBlur" + cString::ToString(i),
				"deferred_base_vtx.glsl",
				"posteffect_gaussian_blur_frag.glsl", &vars);

			//Uniforms
			if (mpBlurProgram[i])
			{
				mpBlurProgram[i]->GetVariableAsId("afBloomBlurStrength", kVar_afBloomBlurStrength);
			}
		}

		////////////////////////////////////////////////////////////////////
		// Load downscale program
		vars.Clear();
		vars.Add("UseUv");

		mpDownscaleProgram = mpGraphics->CreateGpuProgramFromShaders(
			"BloomDownscale",
			"deferred_base_vtx.glsl",
			"posteffect_bloom_downscale_frag.glsl", &vars);

		////////////////////////////////////////////////////////////////////
		// Load bloom composite program
		vars.Clear();
		vars.Add("UseUv");
		mpBloomProgram = mpGraphics->CreateGpuProgramFromShaders(
			"BloomComposite", 
			"deferred_base_vtx.glsl",
			"posteffect_bloom_frag.glsl", &vars);

		//Uniforms
		if (mpBloomProgram)
		{
			mpBloomProgram->GetVariableAsId("afBloomStrength",		kVar_afBloomStrength);
			mpBloomProgram->GetVariableAsId("afBloomSaturation",	kVar_afBloomSaturation);
			mpBloomProgram->GetVariableAsId("avLumWeights",			kVar_avLumWeights);
		}
	}

	//-----------------------------------------------------------------------

	cPostEffectType_HDRBloom::~cPostEffectType_HDRBloom(){}

	//-----------------------------------------------------------------------

	iPostEffect* cPostEffectType_HDRBloom::CreatePostEffect(iPostEffectParams* apParams)
	{
		cPostEffect_HDRBloom* pEffect = hplNew(cPostEffect_HDRBloom, (mpGraphics, mpResources, this));
		cPostEffectParams_HDRBloom* pBloomParams = static_cast<cPostEffectParams_HDRBloom*>(apParams);
		return pEffect;
	}

	//-----------------------------------------------------------------------

	//////////////////////////////////////////////////////////////////////////
	// POST EFFECT
	//////////////////////////////////////////////////////////////////////////

	//-----------------------------------------------------------------------

	cPostEffect_HDRBloom::cPostEffect_HDRBloom(cGraphics* apGraphics, cResources* apResources, iPostEffectType* apType) 
												: iPostEffect(apGraphics, apResources, apType)
	{
		cVector2l vSize = mpLowLevelGraphics->GetScreenSizeInt();

		mvBloomBuffers.resize(glBloomMipLevels);
		mvBloomTextures.resize(glBloomMipLevels);

		mvBloomBlurBuffers[0].resize(glBloomMipLevels);
		mvBloomBlurBuffers[1].resize(glBloomMipLevels);

		mvBloomBlurTextures[0].resize(glBloomMipLevels);
		mvBloomBlurTextures[1].resize(glBloomMipLevels);

		cVector2l vBloomSize = vSize / mParams.mlBloomTextureDivAmount;

		for (size_t lLevel = 0; lLevel < glBloomMipLevels; ++lLevel)
		{
			vBloomSize.x = cMath::Max(vBloomSize.x, 1);
			vBloomSize.y = cMath::Max(vBloomSize.y, 1);

			const int lBufferIdx = 20 + int(lLevel) * 3;

			mvBloomBuffers[lLevel] =
				mpGraphics->GetTempFrameBuffer(vBloomSize, ePixelFormat_RGBA16, lBufferIdx);

			if (mvBloomBuffers[lLevel])
			{
				mvBloomTextures[lLevel] =
					mvBloomBuffers[lLevel]->GetColorBuffer(0)->ToTexture();
			}

			for (int i = 0; i < 2; ++i)
			{
				mvBloomBlurBuffers[i][lLevel] =
					mpGraphics->GetTempFrameBuffer(vBloomSize, ePixelFormat_RGBA16, lBufferIdx + 1 + i);

				if (mvBloomBlurBuffers[i][lLevel])
				{
					mvBloomBlurTextures[i][lLevel] =
						mvBloomBlurBuffers[i][lLevel]->GetColorBuffer(0)->ToTexture();
				}
			}

			vBloomSize /= 2;
		}

		mpPostEffectType_HDRBloom = static_cast<cPostEffectType_HDRBloom*>(mpType);
	}

	//-----------------------------------------------------------------------

	cPostEffect_HDRBloom::~cPostEffect_HDRBloom(){}

	//-----------------------------------------------------------------------

	void cPostEffect_HDRBloom::OnSetParams(){}

	//-----------------------------------------------------------------------

	iTexture* cPostEffect_HDRBloom::RenderEffect(iTexture* apInputTexture, iFrameBuffer* apFinalTempBuffer)
	{
		/////////////////////////
		// Init render states
		mpCurrentComposite->SetFlatProjection();
		mpCurrentComposite->SetBlendMode(eMaterialBlendMode_None);
		mpCurrentComposite->SetChannelMode(eMaterialChannelMode_RGBA);
		mpLowLevelGraphics->SetScissorActive(false);

		/////////////////////////////////////
		// Brightpass (mip 0)
		SetFrameBuffer(mvBloomBuffers[0]);

		iGpuProgram* pThresholdProgram = mpPostEffectType_HDRBloom->mpThresholdProgram;
		mpCurrentComposite->SetProgram(pThresholdProgram);
		mpCurrentComposite->SetTexture(0, apInputTexture);

		if (pThresholdProgram)
		{
			pThresholdProgram->SetVec3f(kVar_avLumWeights, mParams.mvLumWeights);

			cPostEffectParams_Tonemap defaultTmParams;
			tFloatVec vLumMinMax(2);
			vLumMinMax[0] = mParams.mfBloomLuminanceMin;
			vLumMinMax[1] = mParams.mfBloomLuminanceMax;

			if (vLumMinMax[0] < 0) vLumMinMax[0] = 0;
			if (vLumMinMax[1] < 0) vLumMinMax[1] = defaultTmParams.mfToneMapWhitePoint;

			pThresholdProgram->SetFloat(kVar_afBloomLumMin, vLumMinMax[0]);
			pThresholdProgram->SetFloat(kVar_afBloomLumMax, vLumMinMax[1]);
		}

		DrawQuad(0, 1, apInputTexture, true);

		/////////////////////////////////////
		// Downscale bloom mip chain
		for (size_t lLevel = 1; lLevel < glBloomMipLevels; ++lLevel)
		{
			RenderDownscale(lLevel - 1, lLevel);
		}

		/////////////////////////////////////
		// Blur bloom mips
		cVector2f vScreenResolutionFloat = mpLowLevelGraphics->GetScreenSizeFloat();
		float fBaseBlurStrength = mParams.mfBloomBlurStrength * (cMath::Min(vScreenResolutionFloat.x, vScreenResolutionFloat.y) / 2160.0f);

		for (size_t lLevel = 0; lLevel < glBloomMipLevels; ++lLevel)
		{
			// First blur pass
			{
				for (int i = 0; i < 2; ++i)
				{
					if (mpPostEffectType_HDRBloom->mpBlurProgram[i])
						mpPostEffectType_HDRBloom->mpBlurProgram[i]->SetFloat(kVar_afBloomBlurStrength, fBaseBlurStrength);
				}

				RenderBlur(mvBloomTextures[lLevel], lLevel);
			}

			// Additional blur passes
			for (int lIteration = 1; lIteration < mParams.mlBloomBlurIterations; ++lIteration)
			{
				for (int i = 0; i < 2; ++i)
				{
					if (mpPostEffectType_HDRBloom->mpBlurProgram[i])
						mpPostEffectType_HDRBloom->mpBlurProgram[i]->SetFloat(kVar_afBloomBlurStrength, fBaseBlurStrength);
				}

				RenderBlur(mvBloomBlurTextures[1][lLevel], lLevel);
			}
		}

		/////////////////////////////////////
		// Final Composite
		SetFinalFrameBuffer(apFinalTempBuffer);

		mpCurrentComposite->SetBlendMode(eMaterialBlendMode_None);
		mpCurrentComposite->SetTexture(0, apInputTexture);

		for (size_t i = 0; i < glBloomMipLevels; ++i)
		{
			iTexture* pTex = mvBloomBlurTextures[1][i];
			pTex->SetFilter(eTextureFilter_Trilinear);
			mpCurrentComposite->SetTexture((int)i + 1, pTex);
		}

		iGpuProgram* pBloomCompositeProgram = mpPostEffectType_HDRBloom->mpBloomProgram;
		mpCurrentComposite->SetProgram(pBloomCompositeProgram);

		if (pBloomCompositeProgram)
		{
			pBloomCompositeProgram->SetFloat(kVar_afBloomStrength,		mParams.mfBloomStrength);
			pBloomCompositeProgram->SetFloat(kVar_afBloomSaturation,	mParams.mfBloomSaturation);
			pBloomCompositeProgram->SetVec3f(kVar_avLumWeights,			mParams.mvLumWeights);
		}

		DrawQuad(0, 1, apInputTexture, true);
		return apFinalTempBuffer->GetColorBuffer(0)->ToTexture();
	}

	//-----------------------------------------------------------------------

	void cPostEffect_HDRBloom::RenderBlur(iTexture* apInputTex, size_t alLevel)
	{
		SetFrameBuffer(mvBloomBlurBuffers[0][alLevel]);
		mpCurrentComposite->SetProgram(mpPostEffectType_HDRBloom->mpBlurProgram[0]);
		mpCurrentComposite->SetTexture(0, apInputTex);
		DrawQuad(0, 1, apInputTex, true);

		SetFrameBuffer(mvBloomBlurBuffers[1][alLevel]);
		mpCurrentComposite->SetProgram(mpPostEffectType_HDRBloom->mpBlurProgram[1]);
		mpCurrentComposite->SetTexture(0, mvBloomBlurTextures[0][alLevel]);
		DrawQuad(0, 1, mvBloomBlurTextures[0][alLevel], true);
	}

	void cPostEffect_HDRBloom::RenderDownscale(size_t alSrcLevel, size_t alDstLevel)
	{
		SetFrameBuffer(mvBloomBuffers[alDstLevel]);

		mpCurrentComposite->SetProgram(mpPostEffectType_HDRBloom->mpDownscaleProgram);
		mpCurrentComposite->SetTexture(0, mvBloomTextures[alSrcLevel]);

		DrawQuad(0, 1, mvBloomTextures[alSrcLevel], true);
	}


	//-----------------------------------------------------------------------

};