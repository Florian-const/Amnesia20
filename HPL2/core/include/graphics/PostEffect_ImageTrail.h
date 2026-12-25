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

#ifndef HPL_POSTEFFECT_IMAGE_TRAIL_H
#define HPL_POSTEFFECT_IMAGE_TRAIL_H

#include "graphics/PostEffect.h"

namespace hpl {

	//------------------------------------------

	class cPostEffectParams_ImageTrail : public iPostEffectParams
	{
	public:
		cPostEffectParams_ImageTrail() : iPostEffectParams("ImageTrail"),
			mfAmount(0.3f),	
			mfCenterAmount(0.6f),
			mfCenterRadius(0.0f),
			mfCenterFeather(0.75f)
		{}

		kPostEffectParamsClassInit(cPostEffectParams_ImageTrail)

		float mfAmount;			// Strength of the effect
		float mfCenterAmount;   // 0.0 : no supression			| 1.0 : full supression at center
		float mfCenterRadius;   // 0.0 : no supressed radius	| 0.5 : half dist from center to edge is supressed
		float mfCenterFeather;  // 0.0 : hard edge				| 1.0 : smoother transition
	};

	//------------------------------------------

	class cPostEffectType_ImageTrail : public iPostEffectType
	{
		friend class cPostEffect_ImageTrail;
	public:
		cPostEffectType_ImageTrail(cGraphics* apGraphics, cResources* apResources);
		virtual ~cPostEffectType_ImageTrail();

		iPostEffect* CreatePostEffect(iPostEffectParams* apParams);

	private:
		iGpuProgram* mpProgram;
	};

	//------------------------------------------

	class cPostEffect_ImageTrail : public iPostEffect
	{
	public:
		cPostEffect_ImageTrail(cGraphics* apGraphics, cResources* apResources, iPostEffectType* apType);
		~cPostEffect_ImageTrail();

		void SetAmount(float afX) { mParams.mfAmount = afX; }
		float GetAmount() { return mParams.mfAmount; }

		void Reset();
	private:
		void OnSetActive(bool abX);
		void OnSetParams();
		iPostEffectParams* GetTypeSpecificParams() { return &mParams; }

		iTexture* RenderEffect(iTexture* apInputTexture, iFrameBuffer* apFinalTempBuffer);

		iFrameBuffer* mpAccumBuffer;
		iTexture* mpAccumTexture;

		cPostEffectType_ImageTrail* mpImageTrailType;
		cPostEffectParams_ImageTrail mParams;

		bool mbClearFrameBuffer;
	};

	//------------------------------------------

};
#endif // HPL_POSTEFFECT_IMAGE_TRAIL_H
