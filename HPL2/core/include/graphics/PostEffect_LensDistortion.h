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

#ifndef HPL_POSTEFFECT_LENS_DISTORTION_H
#define HPL_POSTEFFECT_LENS_DISTORTION_H

#include "graphics/PostEffect.h"

namespace hpl {

	//------------------------------------------

	class cPostEffectParams_LensDistortion : public iPostEffectParams
	{
	public:
		cPostEffectParams_LensDistortion() : iPostEffectParams("LensDistortion"),
		mbBarrelDistortion(true),
		mfBarrelDistortion(1.0f),

		mbChromaticAberration(true),
		mbChromaticAberrationRed(false),
		mbChromaticAberrationBlue(true),
		mfChromaticAberration(0.7f),
		mfChromaticAberrationShape(2.0f),

		mbVignette(true),
		mfVignette(0.75f),
		mfVignetteShape(4.0f)
		{}
		kPostEffectParamsClassInit(cPostEffectParams_LensDistortion)
		bool mbBarrelDistortion;
		float mfBarrelDistortion;

		bool mbChromaticAberration;
		bool mbChromaticAberrationRed;
		bool mbChromaticAberrationBlue;
		float mfChromaticAberration;
		float mfChromaticAberrationShape;
	
		bool mbVignette;
		float mfVignette;
		float mfVignetteShape;
	};

	//------------------------------------------

	class cPostEffectType_LensDistortion : public iPostEffectType
	{
	friend class cPostEffect_LensDistortion;
	public:
		cPostEffectType_LensDistortion(cGraphics* apGraphics, cResources* apResources);
		virtual ~cPostEffectType_LensDistortion();

		iPostEffect* CreatePostEffect(iPostEffectParams* apParams);

	private:
		cPostEffectParams_LensDistortion mParams;
		iGpuProgram* mpLensDistortionProgram;
	};

	//------------------------------------------

	class cPostEffect_LensDistortion : public iPostEffect
	{
	public:
		cPostEffect_LensDistortion(cGraphics* apGraphics, cResources* apResources, iPostEffectType* apType);
		~cPostEffect_LensDistortion();

		void SetVignetteActive(bool abX) { mParams.mbVignette = abX; }
		bool GetVignetteActive() { return mParams.mbVignette; }
		void SetChromaticAberrationActive(bool abX) { mParams.mbChromaticAberration= abX; }
		bool GetChromaticAberrationActive() { return mParams.mbChromaticAberration; }
		void SetBarrelDistortionActive(bool abX) { mParams.mbBarrelDistortion= abX; }
		bool GetBarrelDistortionActive() { return mParams.mbBarrelDistortion; }
	private:
		
		void OnSetParams();
		iPostEffectParams* GetTypeSpecificParams() { return &mParams; }
		iTexture* RenderEffect(iTexture* apInputTexture, iFrameBuffer* apFinalTempBuffer);

		cPostEffectType_LensDistortion* mpPostEffectType_LensDistortion;

		cPostEffectParams_LensDistortion mParams;
	};

	//------------------------------------------

};
#endif //HPL_POSTEFFECT_LENS_DISTORTION_H