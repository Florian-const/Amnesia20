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

#ifndef HPL_POSTEFFECT_GAUSSIAN_BLUR_H
#define HPL_POSTEFFECT_GAUSSIAN_BLUR_H

#include "graphics/PostEffect.h"

namespace hpl {

	//------------------------------------------

	class cPostEffectParams_GaussianBlur : public iPostEffectParams
	{
	public:
		cPostEffectParams_GaussianBlur() : iPostEffectParams("GaussianBlur"),
			mlIterations(2),
			mlTextureResDiv(2)
		{}
		kPostEffectParamsClassInit(cPostEffectParams_GaussianBlur)
		int mlIterations;
		int mlTextureResDiv;
	};

	//------------------------------------------

	class cPostEffectType_GaussianBlur : public iPostEffectType
	{
	friend class cPostEffect_GaussianBlur;
	public:
		cPostEffectType_GaussianBlur(cGraphics* apGraphics, cResources* apResources);
		virtual ~cPostEffectType_GaussianBlur();

		iPostEffect* CreatePostEffect(iPostEffectParams* apParams);

	private:
		cPostEffectParams_GaussianBlur mParams;
		iGpuProgram* mpBlurProgram[2];

	};

	//------------------------------------------

	class cPostEffect_GaussianBlur : public iPostEffect
	{
	public:
		cPostEffect_GaussianBlur(cGraphics* apGraphics, cResources* apResources, iPostEffectType* apType);
		~cPostEffect_GaussianBlur();

	private:
		
		void OnSetParams();
		iPostEffectParams* GetTypeSpecificParams() { return &mParams; }
		iTexture* RenderEffect(iTexture* apInputTexture, iFrameBuffer* apFinalTempBuffer);
		void RenderBlur(iTexture* apInputTex);

		cPostEffectType_GaussianBlur* mpPostEffectType_GaussianBlur;
		cPostEffectParams_GaussianBlur mParams;

		iFrameBuffer* mpBlurBuffer[2];
		iTexture* mpBlurTexture[2];
	};

	//------------------------------------------

};
#endif //HPL_POSTEFFECT_GAUSSIAN_BLUR_H