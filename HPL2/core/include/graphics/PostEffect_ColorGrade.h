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

#ifndef HPL_POSTEFFECT_COLOR_GRADE_H
#define HPL_POSTEFFECT_COLOR_GRADE_H

#include "graphics/PostEffect.h"

namespace hpl {

	//------------------------------------------

	class cPostEffectParams_ColorGrade : public iPostEffectParams
	{
	public:
		cPostEffectParams_ColorGrade() : iPostEffectParams("ColorGrade"),
		mbGamma(true),
		mbDarknessDesaturation(true),
		mbVibrance(true),

		mfVibrance(0.25f),
		
		mfDarknessDesatLumMin(0.0f),
		mfDarknessDesatLumMax(0.3f),
		mfDarknessDesatMaxAmount(0.3f),

		mvLumWeights(kLumWeightR, kLumWeightG, kLumWeightB)
		{}
		kPostEffectParamsClassInit(cPostEffectParams_ColorGrade)
		bool mbGamma;
		float mfGamma;

		bool mbVibrance;
		float mfVibrance;
		
		bool mbDarknessDesaturation;
		float mfDarknessDesatLumMin;
		float mfDarknessDesatLumMax;
		float mfDarknessDesatMaxAmount;

		cVector3f mvLumWeights;
	};

	//------------------------------------------

	class cPostEffectType_ColorGrade : public iPostEffectType
	{
		friend class cPostEffect_ColorGrade;
	public:
		cPostEffectType_ColorGrade(cGraphics* apGraphics, cResources* apResources);
		virtual ~cPostEffectType_ColorGrade();

		iPostEffect* CreatePostEffect(iPostEffectParams* apParams);

	private:
		cPostEffectParams_ColorGrade mParams;
		iGpuProgram* mpColorGradeProgram;
	};

	//------------------------------------------

	class cPostEffect_ColorGrade : public iPostEffect
	{
	public:
		cPostEffect_ColorGrade(cGraphics* apGraphics, cResources* apResources, iPostEffectType* apType);
		~cPostEffect_ColorGrade();

		void SetVibranceActive(bool abX) { mParams.mbVibrance = abX; }
		bool GetVibranceActive() { return mParams.mbVibrance; }
		void SetDarknessDesaturationActive(bool abX) { mParams.mbDarknessDesaturation = abX; }
		bool GetDarknessDesaturationActive() { return mParams.mbDarknessDesaturation; }
	private:

		void OnSetParams();
		iPostEffectParams* GetTypeSpecificParams() { return &mParams; }
		iTexture* RenderEffect(iTexture* apInputTexture, iFrameBuffer* apFinalTempBuffer);

		cPostEffectType_ColorGrade* mpPostEffectType_ColorGrade;

		cPostEffectParams_ColorGrade mParams;
	};

	//------------------------------------------

};
#endif //HPL_POSTEFFECT_COLOR_GRADE_H