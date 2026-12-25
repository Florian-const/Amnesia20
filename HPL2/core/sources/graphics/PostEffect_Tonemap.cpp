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

#include "graphics/PostEffect_Tonemap.h"
#include "graphics/PostEffectComposite.h"

#include "graphics/Renderer.h"
#include "graphics/Graphics.h"
#include "graphics/LowLevelGraphics.h"
#include "graphics/GPUProgram.h"
#include "graphics/FrameBuffer.h"

#include "resources/Resources.h"
#include "resources/TextureManager.h"
#include "system/PreprocessParser.h"
#include "system/String.h"

#include "math/Math.h"

namespace hpl {

	//////////////////////////////////////////////////////////////////////////
	// PROGRAM VARS
	//////////////////////////////////////////////////////////////////////////

	#define kVar_avLumWeights			0
	#define kVar_afDelta				1

	#define kVar_afExpBrightenSpeed		2
	#define kVar_afExpDarkenSpeed		3

	#define kVar_alLuminancePower		4
	#define kVar_afHighlightBias		5

	#define kVar_afToneMapWhitePoint	6
	#define kVar_afExposureKey			7
	#define kVar_afExposureMin			8
	#define kVar_afExposureMax			9

	//////////////////////////////////////////////////////////////////////////
	// POST EFFECT BASE
	//////////////////////////////////////////////////////////////////////////

	//-----------------------------------------------------------------------

	cPostEffectType_Tonemap::cPostEffectType_Tonemap(cGraphics* apGraphics, cResources* apResources) : iPostEffectType("Tonemap", apGraphics, apResources)
	{
		////////////////////////////////////////////////////
		// Load luminance program
		cParserVarContainer vars;
		mpLumaProgram = mpGraphics->CreateGpuProgramFromShaders(
			"TonemapLuma",
			"posteffect_bloom_blur_vtx.glsl",
			"posteffect_luma_frag.glsl", &vars);

		// Uniforms
		if (mpLumaProgram)
		{
			mpLumaProgram->GetVariableAsId("avLumWeights",		kVar_avLumWeights);
			mpLumaProgram->GetVariableAsId("alLuminancePower",	kVar_alLuminancePower);
		}

		////////////////////////////////////////////////////
		// Load exposure adapt program
		mpAdaptProgram = mpGraphics->CreateGpuProgramFromShaders(
			"TonemapAdapt",
			"posteffect_bloom_blur_vtx.glsl",
			"posteffect_exposure_adapt_frag.glsl", &vars);

		// Uniforms
		if (mpAdaptProgram)
		{
			mpAdaptProgram->GetVariableAsId("afDelta",			kVar_afDelta);
			mpAdaptProgram->GetVariableAsId("afBrightenSpeed",	kVar_afExpBrightenSpeed);
			mpAdaptProgram->GetVariableAsId("afDarkenSpeed",	kVar_afExpDarkenSpeed);
			mpAdaptProgram->GetVariableAsId("alLuminancePower", kVar_alLuminancePower);
			mpAdaptProgram->GetVariableAsId("afHighlightBias",	kVar_afHighlightBias);
		}
		
		////////////////////////////////////////////////////
		// Load tonemap program
		vars.Add("UseUv");
		mpTonemapProgram = mpGraphics->CreateGpuProgramFromShaders(
			"Tonemap", 
			"deferred_base_vtx.glsl",
			"posteffect_tonemap_frag.glsl", &vars);

		// Uniforms
		if (mpTonemapProgram)
		{
			mpTonemapProgram->GetVariableAsId("afToneMapWhitePoint",	kVar_afToneMapWhitePoint);
			mpTonemapProgram->GetVariableAsId("afExposureKey",			kVar_afExposureKey);
			mpTonemapProgram->GetVariableAsId("afExposureMin",			kVar_afExposureMin);
			mpTonemapProgram->GetVariableAsId("afExposureMax",			kVar_afExposureMax);
			mpTonemapProgram->GetVariableAsId("avLumWeights",			kVar_avLumWeights);
		}

	}

	//-----------------------------------------------------------------------

	cPostEffectType_Tonemap::~cPostEffectType_Tonemap()
	{

	}

	//-----------------------------------------------------------------------

	iPostEffect* cPostEffectType_Tonemap::CreatePostEffect(iPostEffectParams* apParams)
	{
		cPostEffect_Tonemap* pEffect = hplNew(cPostEffect_Tonemap, (mpGraphics, mpResources, this));
		cPostEffectParams_Tonemap* pTonemapParams = static_cast<cPostEffectParams_Tonemap*>(apParams);
		return pEffect;
	}

	//-----------------------------------------------------------------------

	//////////////////////////////////////////////////////////////////////////
	// POST EFFECT
	//////////////////////////////////////////////////////////////////////////

	//-----------------------------------------------------------------------

	cPostEffect_Tonemap::cPostEffect_Tonemap(cGraphics* apGraphics, cResources* apResources, iPostEffectType* apType) : iPostEffect(apGraphics, apResources, apType)
	{
		cVector2l vSize = mpLowLevelGraphics->GetScreenSizeInt();

		///////////////////////
		// Luma
		const int lWidth =  cMath::Max(16, cMath::Min((int)vSize.x, mParams.mlLumaTextureTargetSize));
		const int lHeight = cMath::Max(16, cMath::Min((int)vSize.y, mParams.mlLumaTextureTargetSize));

		mpLumaTexture = mpGraphics->CreateTexture("Luma2DTex", eTextureType_2D, eTextureUsage_RenderTarget);
		mpLumaTexture->SetUseMipMaps(true);
		mpLumaTexture->CreateFromRawData(cVector3l(lWidth, lHeight, 0), ePixelFormat_RGB16, nullptr);
		mpLumaTexture->SetWrapSTR(eTextureWrap_ClampToEdge);
		mpLumaTexture->SetFilter(eTextureFilter_Trilinear);

		mpLumaBuffer = mpGraphics->CreateFrameBuffer("LumaFrameBuffer");
		mpLumaBuffer->SetTexture2D(0, mpLumaTexture);
		mpLumaBuffer->CompileAndValidate();

		///////////////////////
		// Adapt
		mbAdaptLumInit = false;
		mlAdaptIndex = 0;

		for (int i = 0; i < 2; ++i) 
		{
			mpAdaptLumTex[i] = mpGraphics->CreateTexture("AdaptLum" + std::to_string(i), eTextureType_2D, eTextureUsage_RenderTarget);
			mpAdaptLumTex[i]->CreateFromRawData(cVector3l(1, 1, 0), ePixelFormat_RGB16, nullptr);
			mpAdaptLumTex[i]->SetWrapSTR(eTextureWrap_ClampToEdge);
			mpAdaptLumTex[i]->SetFilter(eTextureFilter_Bilinear);

			mpAdaptLumFBO[i] = mpGraphics->CreateFrameBuffer("AdaptLumFBO" + cString::ToString(i));
			mpAdaptLumFBO[i]->SetTexture2D(0, mpAdaptLumTex[i]);
			mpAdaptLumFBO[i]->CompileAndValidate();
		}

		mpPostEffectType_Tonemap = static_cast<cPostEffectType_Tonemap*>(mpType);
	}

	//-----------------------------------------------------------------------

	cPostEffect_Tonemap::~cPostEffect_Tonemap()
	{

	}

	//-----------------------------------------------------------------------

	void cPostEffect_Tonemap::OnSetParams()
	{
		
	}

	//-----------------------------------------------------------------------


	iTexture* cPostEffect_Tonemap::RenderEffect(iTexture* apInputTexture, iFrameBuffer* apFinalTempBuffer)
	{
		mpCurrentComposite->SetFlatProjection();
		mpCurrentComposite->SetBlendMode(eMaterialBlendMode_None);
		mpCurrentComposite->SetChannelMode(eMaterialChannelMode_RGBA);

		/////////////////////////////////////
		// Get screen luminance
		if (!mbAdaptLumInit)
		{
			for (int i = 0; i < 2; ++i) {
				SetFrameBuffer(mpAdaptLumFBO[i]);
				mpLowLevelGraphics->SetClearColor(cColor(-1.7147984f, 0, 0, 0));
				mpCurrentComposite->ClearFrameBuffer(eClearFrameBufferFlag_Color, false);
			}

			mlAdaptIndex = 0;
			mbAdaptLumInit = true;
		}

		SetFrameBuffer(mpLumaBuffer);
		iGpuProgram* pLumaProgram = mpPostEffectType_Tonemap->mpLumaProgram;
		mpCurrentComposite->SetProgram(pLumaProgram);
		mpCurrentComposite->SetTexture(0, apInputTexture);

		if (pLumaProgram)
		{
			pLumaProgram->SetVec3f(	kVar_avLumWeights,		mParams.mvLumWeights);
			pLumaProgram->SetInt(	kVar_alLuminancePower,	mParams.mlExposureLuminancePower);
		}

		DrawQuad(0, 1, apInputTexture, true);
		mpLumaTexture->AutoGenerateMipmaps();

		int lMaxMipmap = 0;
		{
			cVector2l vLSize = mpLumaTexture->GetSizeInt2D();
			int lMaxDim = (int)cMath::Max(vLSize.x, vLSize.y);
			while ((1 << (lMaxMipmap + 1)) <= lMaxDim) ++lMaxMipmap;
		}

		mpLumaTexture->SetMipClamp(lMaxMipmap);

		/////////////////////////////////////
		// Smooth-out screen luminance
		int lSRC = mlAdaptIndex & 1;
		int lDST = (mlAdaptIndex ^ 1) & 1;

		SetFrameBuffer(mpAdaptLumFBO[lDST]);
		iGpuProgram* pAdaptProgram = mpPostEffectType_Tonemap->mpAdaptProgram;
		mpCurrentComposite->SetProgram(pAdaptProgram);
		mpCurrentComposite->SetTexture(0, mpLumaTexture);
		mpCurrentComposite->SetTexture(1, mpAdaptLumTex[lSRC]);

		if (pAdaptProgram)
		{
			pAdaptProgram->SetFloat(kVar_afDelta,				mpGraphics->GetRenderer(eRenderer_Main)->GetFrameTime());
			pAdaptProgram->SetFloat(kVar_afExpBrightenSpeed,	mParams.mfExposureBrightenSpeed);
			pAdaptProgram->SetFloat(kVar_afExpDarkenSpeed,		mParams.mfExposureDarkenSpeed);
			pAdaptProgram->SetInt(  kVar_alLuminancePower,		mParams.mlExposureLuminancePower);
			pAdaptProgram->SetFloat(kVar_afHighlightBias,		mParams.mfExposureHighlightBias);
		}

		DrawQuad(0, 1, mpAdaptLumTex[lSRC], false);
		mlAdaptIndex ^= 1;

		mpLumaTexture->ResetMipClamp();

		/////////////////////////////////////
		// Tonemap
		SetFinalFrameBuffer(apFinalTempBuffer);
		mpCurrentComposite->SetTexture(0, apInputTexture);
		mpCurrentComposite->SetTexture(1, mpAdaptLumTex[mlAdaptIndex & 1]);

		iGpuProgram* pTonemapProgram = mpPostEffectType_Tonemap->mpTonemapProgram;

		mpCurrentComposite->SetProgram(pTonemapProgram);

		if(pTonemapProgram)
		{
			pTonemapProgram->SetFloat(kVar_afToneMapWhitePoint, mParams.mfToneMapWhitePoint);
			pTonemapProgram->SetFloat(kVar_afExposureKey,		mParams.mfExposureKey);
			pTonemapProgram->SetFloat(kVar_afExposureMin,		mParams.mfExposureMin);
			pTonemapProgram->SetFloat(kVar_afExposureMax,		mParams.mfExposureMax);
			pTonemapProgram->SetVec3f(kVar_avLumWeights,		mParams.mvLumWeights);
		}

		DrawQuad(0, 1, apInputTexture, true);

		mpLumaTexture->ResetMipClamp();		
		
		mpCurrentComposite->MarkCompositeTonemapped(true);
		
		return apFinalTempBuffer->GetColorBuffer(0)->ToTexture();
	}

	//-----------------------------------------------------------------------

};