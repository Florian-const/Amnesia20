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

#ifndef HPL_POSTEFFECT_TONEMAP_H
#define HPL_POSTEFFECT_TONEMAP_H

#include "graphics/PostEffect.h"

namespace hpl {

	//------------------------------------------

	class cPostEffectParams_Tonemap : public iPostEffectParams
	{
	public:
		cPostEffectParams_Tonemap() : iPostEffectParams("Tonemap"),
			mfToneMapWhitePoint(12.0f),

			mfExposureKey(0.286f),
			mfExposureMin(0.0f),
			mfExposureMax(1.0f),
			mfExposureBrightenSpeed(2.0f),
			mfExposureDarkenSpeed(2.0f),
			mlExposureLuminancePower(4),	// Higher gives smaller light sources greater power over exposure
			mfExposureHighlightBias(0.1f),	// 0.0 = Full-screen aware | 1.0 = Light-source aware

			mlLumaTextureTargetSize(64),	// Higher improves stablity but reduces performance
			mvLumWeights(cVector3f(kLumWeightR, kLumWeightG, kLumWeightB))
		{}		
		kPostEffectParamsClassInit(cPostEffectParams_Tonemap)

		float mfToneMapWhitePoint;
		float mfExposureKey;
		float mfExposureMin;
		float mfExposureMax;
		float mfExposureBrightenSpeed;
		float mfExposureDarkenSpeed;
		int mlExposureLuminancePower;
		float mfExposureHighlightBias;
		int mlLumaTextureTargetSize;
		cVector3f mvLumWeights;
	};

	//------------------------------------------

	class cPostEffectType_Tonemap : public iPostEffectType
	{
		friend class cPostEffect_Tonemap;
	public:
		cPostEffectType_Tonemap(cGraphics* apGraphics, cResources* apResources);
		virtual ~cPostEffectType_Tonemap();

		iPostEffect* CreatePostEffect(iPostEffectParams* apParams);

	private:
		cPostEffectParams_Tonemap mParams;
		iGpuProgram* mpTonemapProgram;
		iGpuProgram* mpLumaProgram;
		iGpuProgram* mpAdaptProgram;
	};

	//------------------------------------------

	class cPostEffect_Tonemap : public iPostEffect
	{
	public:
		cPostEffect_Tonemap(cGraphics* apGraphics, cResources* apResources, iPostEffectType* apType);
		~cPostEffect_Tonemap();

	private:
		void OnSetParams();
		iPostEffectParams* GetTypeSpecificParams() { return &mParams; }
		iTexture* RenderEffect(iTexture* apInputTexture, iFrameBuffer* apFinalTempBuffer);

		iFrameBuffer* mpLumaBuffer;
		iTexture* mpLumaTexture;

		iTexture* mpAdaptLumTex[2];
		iFrameBuffer* mpAdaptLumFBO[2];
		bool mbAdaptLumInit;
		int mlAdaptIndex;

		cVector3f mvLumWeights;

		cPostEffectType_Tonemap* mpPostEffectType_Tonemap;
		cPostEffectParams_Tonemap mParams;
	};

	//------------------------------------------

};
#endif //HPL_POSTEFFECT_TONEMAP_H