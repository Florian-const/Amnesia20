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

#ifndef HPL_POSTEFFECT_COLOR_CONV_TEX_H
#define HPL_POSTEFFECT_COLOR_CONV_TEX_H

#include "graphics/PostEffect.h"

namespace hpl {

	//------------------------------------------

	enum ePostEffectColorConvMode
	{
		ePostEffectColorConvMode_Colored,
		ePostEffectColorConvMode_Monochromatic,
		ePostEffectColorConvMode_PreserveLuma,

		ePostEffectColorConvMode_LastEnum
	};

	//------------------------------------------
	
	class cPostEffectParams_ColorConvTex : public iPostEffectParams
	{
	public:
		cPostEffectParams_ColorConvTex() : iPostEffectParams("ColorConvTex"),
			msTextureFile(""),
			mfFadeAlpha(1),
			mMode(ePostEffectColorConvMode_Colored),
			mvLumWeights(kLumWeightR, kLumWeightG, kLumWeightB)
		{}
		
		kPostEffectParamsClassInit(cPostEffectParams_ColorConvTex)
		
		tString msTextureFile;
		float mfFadeAlpha;
		ePostEffectColorConvMode mMode;
		cVector3f mvLumWeights;
	};

	//------------------------------------------
	
	class cPostEffectType_ColorConvTex : public iPostEffectType
	{
	friend class cPostEffect_ColorConvTex;
	public:
		cPostEffectType_ColorConvTex(cGraphics *apGraphics, cResources *apResources);
		virtual ~cPostEffectType_ColorConvTex();

		iPostEffect *CreatePostEffect(iPostEffectParams *apParams);
	
	private:
		iGpuProgram* mpColorConvProgram;
	};
	
	//------------------------------------------

	class cPostEffect_ColorConvTex : public iPostEffect
	{
	public:
		cPostEffect_ColorConvTex(cGraphics *apGraphics, cResources *apResources, iPostEffectType *apType);
		~cPostEffect_ColorConvTex();

		void FadeTo(const tString& asTexture, float afDuration, float afStrength);
		void FadeOut(float afDuration);
		void SetStrength(float afStrength);

	private:
		void OnSetParams();
		iPostEffectParams *GetTypeSpecificParams() { return &mParams; }
		iTexture* RenderEffect(iTexture *apInputTexture, iFrameBuffer *apFinalTempBuffer);
		
		iTexture* LoadTexture(const tString& asTexture);
		void SetTexture();
		void ClearState();

		iTexture* mpCurrentConvTex;
		float mfCurrentStrength;
		
		iTexture* mpTargetConvTex;
		float mfTargetStrength;

		float mfTransition;
		float mfTransitionSpeed;
		bool mbTransitioning;
		bool mbClearOnTransitionComplete;

		cPostEffectType_ColorConvTex* mpColorConvType;
		cPostEffectParams_ColorConvTex mParams;
	};

	//------------------------------------------

};
#endif // HPL_POSTEFFECT_COLOR_CONV_TEX_H
