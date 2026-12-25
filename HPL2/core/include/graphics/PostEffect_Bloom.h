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

#ifndef HPL_POSTEFFECT_HDR_BLOOM_H
#define HPL_POSTEFFECT_HDR_BLOOM_H

#include "graphics/PostEffect.h"

namespace hpl {

	//------------------------------------------

	constexpr size_t glBloomMipLevels = 5;

	class cPostEffectParams_HDRBloom : public iPostEffectParams
	{
	public:
		cPostEffectParams_HDRBloom() : iPostEffectParams("HDRBloom"),
		mvScreenSize(cVector2f(0)),
		mvLumWeights(cVector3f(kLumWeightR, kLumWeightG, kLumWeightB)),

		mfBloomStrength(1.0f),
		mfBloomSaturation(2.0f),
		mfBloomBlurStrength(1.25f),

		mfBloomLuminanceMin(-1),				// Values for bright pass
		mfBloomLuminanceMax(-1),			

		mlBloomBlurIterations(4),
		mlBloomTextureDivAmount(1)
		{}

		kPostEffectParamsClassInit(cPostEffectParams_HDRBloom)

		cVector2f mvScreenSize;
		cVector3f mvLumWeights;

		float mfBloomStrength;
		float mfBloomSaturation;
		float mfBloomBlurStrength;

		float mfBloomLuminanceMin;
		float mfBloomLuminanceMax;

		int mlBloomBlurIterations;
		int mlBloomTextureDivAmount;
	};

	//------------------------------------------

	class cPostEffectType_HDRBloom : public iPostEffectType
	{
		friend class cPostEffect_HDRBloom;
	public:
		cPostEffectType_HDRBloom(cGraphics* apGraphics, cResources* apResources);
		virtual ~cPostEffectType_HDRBloom();

		iPostEffect* CreatePostEffect(iPostEffectParams* apParams);

	private:
		cPostEffectParams_HDRBloom mParams;
		
		iGpuProgram* mpThresholdProgram;
		iGpuProgram* mpBlurProgram[2];
		iGpuProgram* mpBloomProgram;
		iGpuProgram* mpDownscaleProgram;
	};

	//------------------------------------------

	class cPostEffect_HDRBloom : public iPostEffect
	{
	public:
		cPostEffect_HDRBloom(cGraphics* apGraphics, cResources* apResources, iPostEffectType* apType);
		~cPostEffect_HDRBloom();

	private:
		void OnSetParams();
		iPostEffectParams* GetTypeSpecificParams() { return &mParams; }
		iTexture* RenderEffect(iTexture* apInputTexture, iFrameBuffer* apFinalTempBuffer);
		void RenderBlur(iTexture* apInputTex, size_t alLevel);
		void RenderDownscale(size_t alSrcLevel, size_t alDstLevel);

		std::vector<iFrameBuffer*> mvBloomBuffers;
		std::vector<iTexture*> mvBloomTextures;

		std::vector<iFrameBuffer*> mvBloomBlurBuffers[2];
		std::vector<iTexture*> mvBloomBlurTextures[2];

		cPostEffectType_HDRBloom* mpPostEffectType_HDRBloom;

		cPostEffectParams_HDRBloom mParams;
	};

	//------------------------------------------

};
#endif //HPL_POSTEFFECT_HDR_BLOOM_H