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

#ifndef HPL_POSTEFFECT_FXAA
#define HPL_POSTEFFECT_FXAA

#include "graphics/PostEffect.h"

namespace hpl {

	//------------------------------------------

	class cPostEffectParams_FXAA : public iPostEffectParams
	{
	public:
		cPostEffectParams_FXAA() : iPostEffectParams("FXAA"),
		mfEdgeThresholdMin(0.042f),
		mfEdgeThreshold(0.125f),
		mfSubpixelQuality(0.75f),
		mlSearchSteps(12)
		{}

		kPostEffectParamsClassInit(cPostEffectParams_FXAA)
		float mfEdgeThresholdMin;
		float mfEdgeThreshold;
		float mfSubpixelQuality;
		int mlSearchSteps;
	};

	//------------------------------------------

	class cPostEffectType_FXAA : public iPostEffectType
	{
		friend class cPostEffect_FXAA;
	public:
		cPostEffectType_FXAA(cGraphics* apGraphics, cResources* apResources);
		virtual ~cPostEffectType_FXAA();

		iPostEffect* CreatePostEffect(iPostEffectParams* apParams);

	private:
		cPostEffectParams_FXAA mParams;
		iGpuProgram* mpFXAAProgram;
	};

	//------------------------------------------

	class cPostEffect_FXAA : public iPostEffect
	{
	public:
		cPostEffect_FXAA(cGraphics* apGraphics, cResources* apResources, iPostEffectType* apType);
		~cPostEffect_FXAA();

	private:
		void OnSetParams();
		iPostEffectParams* GetTypeSpecificParams() { return &mParams; }
		iTexture* RenderEffect(iTexture* apInputTexture, iFrameBuffer* apFinalTempBuffer);

		cPostEffectType_FXAA* mpPostEffectType_FXAA;
		cPostEffectParams_FXAA mParams;
	};

	//------------------------------------------

};
#endif //HPL_POSTEFFECT_FXAA