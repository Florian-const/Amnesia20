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

#ifndef HPL_POSTEFFECT_SRGB_ENCODE_H
#define HPL_POSTEFFECT_SRGB_ENCODE_H

#include "graphics/PostEffect.h"

namespace hpl {

	//------------------------------------------

	class cPostEffectParams_sRGBEncode : public iPostEffectParams
	{
	public:
		cPostEffectParams_sRGBEncode() : iPostEffectParams("sRGBEncode"),
			mfDefaultExposure(0.5f)
		{}
		kPostEffectParamsClassInit(cPostEffectParams_sRGBEncode)

		float mfDefaultExposure;
	};

	//------------------------------------------

	class cPostEffectType_sRGBEncode : public iPostEffectType
	{
	friend class cPostEffect_sRGBEncode;
	public:
		cPostEffectType_sRGBEncode(cGraphics* apGraphics, cResources* apResources);
		virtual ~cPostEffectType_sRGBEncode();

		iPostEffect* CreatePostEffect(iPostEffectParams* apParams);

	private:
		cPostEffectParams_sRGBEncode mParams;
		iGpuProgram* mpEncodeProgram;
	};

	//------------------------------------------

	class cPostEffect_sRGBEncode : public iPostEffect
	{
	public:
		cPostEffect_sRGBEncode(cGraphics* apGraphics, cResources* apResources, iPostEffectType* apType);
		~cPostEffect_sRGBEncode();

	private:
		
		void OnSetParams();
		iPostEffectParams* GetTypeSpecificParams() { return &mParams; }
		iTexture* RenderEffect(iTexture* apInputTexture, iFrameBuffer* apFinalTempBuffer);

		void LogEncodeTechnique(bool abFeatureExists, bool abDestinationIsSRGB, bool abManuallyEncode, bool abThisIsTheFinalPostEffect);

		cPostEffectType_sRGBEncode* mpPostEffectType_sRGBEncode;

		cPostEffectParams_sRGBEncode mParams;

		bool mbManualEncode;
		bool mbFirstRun;
	};

	//------------------------------------------

};
#endif //HPL_POSTEFFECT_SRGB_ENCODE_H