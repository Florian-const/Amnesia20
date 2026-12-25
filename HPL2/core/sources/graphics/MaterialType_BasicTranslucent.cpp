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

#include "graphics/MaterialType_BasicTranslucent.h"

#include "system/LowLevelSystem.h"
#include "system/PreprocessParser.h"
#include "system/String.h"

#include "resources/Resources.h"

#include "scene/World.h"
#include "scene/FogArea.h"
#include "scene/Light.h"
#include "scene/LightSpot.h"

#include "math/Math.h"
#include "math/Frustum.h"

#include "graphics/Graphics.h"
#include "graphics/Material.h"
#include "graphics/GPUShader.h"
#include "graphics/GPUProgram.h"
#include "graphics/LowLevelGraphics.h"
#include "graphics/ProgramComboManager.h"
#include "graphics/Renderable.h"
#include "graphics/Renderer.h"
#include "graphics/RenderList.h"

namespace hpl {

	//------------------------------
	// Variables
	//------------------------------
	#define kVar_afAlpha							0
	#define kVar_avFogStartAndLength				1
	#define kVar_avFogColor							2
	#define kVar_afFalloffExp						3
	#define kVar_a_mtxUV							4
	#define kVar_afRefractionScale					5
	#define kVar_afRefractionColorShift				6
	#define kVar_afRefractionMaxColorShift			7
	#define kVar_a_mtxInvViewRotation				8
	#define kVar_avFrenselBiasPow					9
	#define kVar_avRimLightMulPow					10
	#define kVar_avLightColor						11
	#define kVar_afFogAlpha							12
	#define kVar_afEmissionStrength					13
	#define kVar_avLumWeights						14
	#define kVar_afEnvMapStrength					15
	#define kVar_aEnvMapColor						16
	#define kVar_afContactFadeAmount				17
	#define kVar_afFarPlane							18
	#define kVar_avRenderTargetSize					19
	#define kVar_abLimitLightInfluence				20

	//------------------------------
	//Diffuse Features and data
	//------------------------------
	#define eFeature_Diffuse_Fog					eFlagBit_0
	#define eFeature_Diffuse_UvAnimation			eFlagBit_1
	#define eFeature_Diffuse_UseRefraction			eFlagBit_2
	#define eFeature_Diffuse_NormalMap				eFlagBit_3
	#define eFeature_Diffuse_EnvMap					eFlagBit_4
	#define eFeature_Diffuse_DiffuseMap				eFlagBit_5
	#define eFeature_Diffuse_CubeMapAlpha			eFlagBit_6
	#define eFeature_Diffuse_UseScreenNormal		eFlagBit_7
	#define eFeature_Diffuse_UseRefractionEdgeCheck eFlagBit_8
	#define eFeature_Diffuse_UseRgbShift            eFlagBit_9
	#define eFeature_Diffuse_UseSceneDepth			eFlagBit_10

	#define kDiffuseFeatureNum 11

	static cProgramComboFeature vDiffuseFeatureVec[] =
	{
		cProgramComboFeature("UseFog",					kPC_FragmentBit | kPC_VertexBit),
		cProgramComboFeature("UseUvAnimation",			kPC_VertexBit),	
		cProgramComboFeature("UseRefraction",			kPC_FragmentBit | kPC_VertexBit),	
		cProgramComboFeature("UseNormalMapping",		kPC_FragmentBit | kPC_VertexBit),
		cProgramComboFeature("UseEnvMap",				kPC_FragmentBit | kPC_VertexBit),
		cProgramComboFeature("UseDiffuseMap",			kPC_FragmentBit),
		cProgramComboFeature("UseCubeMapAlpha",			kPC_FragmentBit),
		cProgramComboFeature("UseScreenNormal",			kPC_FragmentBit),
		cProgramComboFeature("UseRefractionEdgeCheck",	kPC_FragmentBit),
		cProgramComboFeature("UseRgbShift",				kPC_FragmentBit),
		cProgramComboFeature("UseSceneDepth",			kPC_FragmentBit | kPC_VertexBit),
	};

	//--------------------------------------------------------------------------

	//////////////////////////////////////////////////////////////////////////
	// TRANSLUCENT
	//////////////////////////////////////////////////////////////////////////
	
	//--------------------------------------------------------------------------
	
	cMaterialType_Translucent::cMaterialType_Translucent(cGraphics *apGraphics, cResources *apResources) : iMaterialType(apGraphics, apResources)
	{
		mbIsTranslucent = true;

		AddUsedTexture(eMaterialTexture_Diffuse);
		AddUsedTexture(eMaterialTexture_NMap);
		AddUsedTexture(eMaterialTexture_CubeMap);
		AddUsedTexture(eMaterialTexture_CubeMapAlpha);

		AddVarBool("Refraction", false, "If the material has refraction (background distortion) based on normals (mesh/texture).");
		AddVarBool("RefractionEdgeCheck", true, "Avoids foreground objects bleeding. Takes extra power.");
		AddVarBool("RefractionNormals", false, "If normals should be used when refracting.");
		//AddVarBool("RefractionNormals", false, "If normals should be used when refracting. If no NMap is set this is forced true!");
		AddVarFloat("RefractionScale", 0.1f, "How much the refraction offsets the background.");
		AddVarFloat("ColorShift", 0.1f, "How much refraction separates RGB colors.");
		AddVarFloat("ColorMaxShift", 5.0f, "Maximum RGB color separation through refraction.");
		AddVarFloat("FrenselBias", 0.2f, "0.0: reflection visible at sharp angles only | 1.0: reflection visible at all angles.");
		AddVarFloat("FrenselPow", 8.0f, "Defines how extreme the viewing angles have to be for reflections to be visible.");
		AddVarFloat("RimLightMul", 0.0f, "Gives an edge (rim lighting) to the object. Values: 0.0 - 1.0.");
		AddVarFloat("RimLightPow", 8.0f, "The sharpness of the rim lighting.");
		AddVarBool("AffectedByLightLevel", false, "If the material is affected by lights in the environment.");
		AddVarBool("LimitLightInfluence", false, "Whether to limit the amount by which the material is affected by lights in the environment.");
		AddVarBool("CastsShadows",	false, "If the material should cast shadows despite being transparent.");
		AddVarFloat("EmissionStrength", 1.0f, "Scalar that multiplies the material's RGB | 1.0: default emission.");
		AddVarFloat("EnvMapStrength", 1.0f, "Scalar that multiplies the cubemap's RGB | 1.0: default.");
		AddVarColor("EnvMapColor", cColor(1, 1), "Tint for the cubemap texture.");
		AddVarFloat("ContactFadeAmount", 0.0f, "Fades out the material when in contact with other geometry | 0.0: no fade.");	

		for(int i=0; i<5; ++i)	
			mpBlendProgramManager[i] = hplNew( cProgramComboManager, ("Blend"+cString::ToString(i),mpGraphics, mpResources,eMaterialRenderMode_LastEnum) );

		mbHasTypeSpecifics[eMaterialRenderMode_Diffuse] = true;
		mbHasTypeSpecifics[eMaterialRenderMode_DiffuseFog] = true;
		mbHasTypeSpecifics[eMaterialRenderMode_Illumination] = true;
		mbHasTypeSpecifics[eMaterialRenderMode_IlluminationFog] = true;
	}

	cMaterialType_Translucent::~cMaterialType_Translucent()
	{
		for(int i=0; i<5; ++i)	
			hplDelete(mpBlendProgramManager[i]);
	}


	//--------------------------------------------------------------------------

	void cMaterialType_Translucent::DestroyProgram(cMaterial *apMaterial, eMaterialRenderMode aRenderMode, iGpuProgram* apProgram, char alSkeleton)
	{
		int lProgramNum = apMaterial->GetBlendMode()-1;

		//These render modes always use add!!
		if(aRenderMode == eMaterialRenderMode_Illumination || aRenderMode == eMaterialRenderMode_IlluminationFog)
		{
			lProgramNum = eMaterialBlendMode_Add -1;
		}

		//Log("Destroying mat '%s' program '%s' / %d manager num: %d\n", apMaterial->GetName().c_str(), apProgram->GetName().c_str(),apProgram, lProgramNum);
		mpBlendProgramManager[lProgramNum]->DestroyGeneratedProgram(eMaterialRenderMode_Diffuse, apProgram);
	}

	//--------------------------------------------------------------------------

	void cMaterialType_Translucent::LoadData()
	{
		for(int i=0; i<5; ++i)
		{
			cParserVarContainer defaultVars;
			defaultVars.Add("UseUv");
			defaultVars.Add("UseNormals");
			defaultVars.Add("UseColor");
			
			if(i==0) defaultVars.Add("BlendMode_Add");
			if(i==1) defaultVars.Add("BlendMode_Mul");
			if(i==2) defaultVars.Add("BlendMode_MulX2");
			if(i==3) defaultVars.Add("BlendMode_Alpha");
			if(i==4) defaultVars.Add("BlendMode_PremulAlpha");

			mpBlendProgramManager[i]->SetupGenerateProgramData(	eMaterialRenderMode_Diffuse,"Diffuse","deferred_base_vtx.glsl", "deferred_transparent_frag.glsl", 
														vDiffuseFeatureVec,kDiffuseFeatureNum, defaultVars);
			////////////////////////////////
			//Set up variable ids
			mpBlendProgramManager[i]->AddGenerateProgramVariableId("avLumWeights",			kVar_avLumWeights, eMaterialRenderMode_Diffuse);
			mpBlendProgramManager[i]->AddGenerateProgramVariableId("afAlpha",				kVar_afAlpha, eMaterialRenderMode_Diffuse);
			mpBlendProgramManager[i]->AddGenerateProgramVariableId("avFogStartAndLength",	kVar_avFogStartAndLength, eMaterialRenderMode_Diffuse);
			mpBlendProgramManager[i]->AddGenerateProgramVariableId("avFogColor",			kVar_avFogColor, eMaterialRenderMode_Diffuse);
			mpBlendProgramManager[i]->AddGenerateProgramVariableId("afFalloffExp",			kVar_afFalloffExp, eMaterialRenderMode_Diffuse);
			mpBlendProgramManager[i]->AddGenerateProgramVariableId("a_mtxUV",				kVar_a_mtxUV, eMaterialRenderMode_Diffuse);
			mpBlendProgramManager[i]->AddGenerateProgramVariableId("afRefractionScale",		kVar_afRefractionScale, eMaterialRenderMode_Diffuse);
			mpBlendProgramManager[i]->AddGenerateProgramVariableId("afColorShift",			kVar_afRefractionColorShift, eMaterialRenderMode_Diffuse);
			mpBlendProgramManager[i]->AddGenerateProgramVariableId("afColorShiftMax",		kVar_afRefractionMaxColorShift, eMaterialRenderMode_Diffuse);
			mpBlendProgramManager[i]->AddGenerateProgramVariableId("a_mtxInvViewRotation",	kVar_a_mtxInvViewRotation, eMaterialRenderMode_Diffuse);
			mpBlendProgramManager[i]->AddGenerateProgramVariableId("avFrenselBiasPow",		kVar_avFrenselBiasPow, eMaterialRenderMode_Diffuse);
			mpBlendProgramManager[i]->AddGenerateProgramVariableId("avRimLightMulPow",		kVar_avRimLightMulPow, eMaterialRenderMode_Diffuse);
			mpBlendProgramManager[i]->AddGenerateProgramVariableId("avLightColor",			kVar_avLightColor, eMaterialRenderMode_Diffuse);
			mpBlendProgramManager[i]->AddGenerateProgramVariableId("afFogAlpha",			kVar_afFogAlpha, eMaterialRenderMode_Diffuse);
			mpBlendProgramManager[i]->AddGenerateProgramVariableId("afEmissionStrength",	kVar_afEmissionStrength, eMaterialRenderMode_Diffuse);
			mpBlendProgramManager[i]->AddGenerateProgramVariableId("afEnvMapStrength",		kVar_afEnvMapStrength, eMaterialRenderMode_Diffuse);
			mpBlendProgramManager[i]->AddGenerateProgramVariableId("aEnvMapColor",			kVar_aEnvMapColor, eMaterialRenderMode_Diffuse);
			mpBlendProgramManager[i]->AddGenerateProgramVariableId("afContactFadeAmount",	kVar_afContactFadeAmount, eMaterialRenderMode_Diffuse);
			mpBlendProgramManager[i]->AddGenerateProgramVariableId("afFarPlane",			kVar_afFarPlane, eMaterialRenderMode_Diffuse);
			mpBlendProgramManager[i]->AddGenerateProgramVariableId("avRenderTargetSize",	kVar_avRenderTargetSize,eMaterialRenderMode_Diffuse);
			mpBlendProgramManager[i]->AddGenerateProgramVariableId("abLimitLightInfluence",	kVar_abLimitLightInfluence,eMaterialRenderMode_Diffuse);
		}
	}
	void cMaterialType_Translucent::DestroyData()
	{
		for(int i=0; i<5; ++i) mpBlendProgramManager[i]->DestroyShadersAndPrograms();
	}

	//--------------------------------------------------------------------------

	iTexture* cMaterialType_Translucent::GetTextureForUnit(cMaterial *apMaterial,eMaterialRenderMode aRenderMode, int alUnit)
	{
		cMaterialType_Translucent_Vars *pVars = (cMaterialType_Translucent_Vars*)apMaterial->GetVars();

		bool bRefractionEnabled = pVars->mbRefraction && iRenderer::GetRefractionEnabled();

		////////////////////////////
		//Diffuse
		if(aRenderMode == eMaterialRenderMode_Diffuse || aRenderMode == eMaterialRenderMode_DiffuseFog)
		{
			switch(alUnit)
			{
			case 0: return apMaterial->GetTexture(eMaterialTexture_Diffuse);
			case 1: return apMaterial->GetTexture(eMaterialTexture_NMap);
			case 2: if(bRefractionEnabled)
						return mpGraphics->GetRenderer(eRenderer_Main)->GetRefractionTexture();
					else
						return NULL;
			case 3: return apMaterial->GetTexture(eMaterialTexture_CubeMap);
			case 4: return apMaterial->GetTexture(eMaterialTexture_CubeMapAlpha);
			case 5:
				{
					if (pVars->mfContactFadeAmount > 0.0f)
					{
						return mpGraphics->GetRenderer(eRenderer_Main)->GetLinearDepthTexture();
					}
					else
					{
						return NULL;
					}
				}
			}
		}
		////////////////////////////
		//Illumination
		else if(aRenderMode == eMaterialRenderMode_Illumination || aRenderMode == eMaterialRenderMode_IlluminationFog)
		{
			switch(alUnit)
			{
			case 1: return apMaterial->GetTexture(eMaterialTexture_NMap);
			case 3: return apMaterial->GetTexture(eMaterialTexture_CubeMap);
			case 4: return apMaterial->GetTexture(eMaterialTexture_CubeMapAlpha);
			}
		}

		return NULL;
	}

	//--------------------------------------------------------------------------

	iTexture* cMaterialType_Translucent::GetSpecialTexture(cMaterial *apMaterial, eMaterialRenderMode aRenderMode,iRenderer *apRenderer, int alUnit)
	{
		return NULL;
	}
	
	//--------------------------------------------------------------------------
	
	iGpuProgram* cMaterialType_Translucent::GetGpuProgram(cMaterial *apMaterial, eMaterialRenderMode aRenderMode, char alSkeleton)
	{
		cMaterialType_Translucent_Vars *pVars = (cMaterialType_Translucent_Vars*)apMaterial->GetVars();

		bool bRefractionEnabled = pVars->mbRefraction && iRenderer::GetRefractionEnabled();
		bool bRefractionEdgeCheck = bRefractionEnabled && iRenderer::GetRefractionEdgeCheckEnabled();
		bool bRefractionColorShift = bRefractionEnabled && iRenderer::GetRefractionColorShiftEnabled();

		////////////////////////////
		//Diffuse
		if(aRenderMode == eMaterialRenderMode_Diffuse || aRenderMode == eMaterialRenderMode_DiffuseFog)
		{
			int lProgramNum = apMaterial->GetBlendMode()-1;
			
			tFlag lFlags =0;
			if(apMaterial->GetTexture(eMaterialTexture_Diffuse))			lFlags |= eFeature_Diffuse_DiffuseMap;
			if(aRenderMode == eMaterialRenderMode_DiffuseFog)				lFlags |= eFeature_Diffuse_Fog;
			if(apMaterial->HasUvAnimation())								lFlags |= eFeature_Diffuse_UvAnimation;
			if(apMaterial->GetTexture(eMaterialTexture_NMap))				lFlags |= eFeature_Diffuse_NormalMap;
			if(bRefractionEnabled && apMaterial->GetTexture(eMaterialTexture_CubeMap))
			{
				lFlags |= eFeature_Diffuse_EnvMap;
				if(apMaterial->GetTexture(eMaterialTexture_CubeMapAlpha))	lFlags |= eFeature_Diffuse_CubeMapAlpha;
			}
			if (bRefractionEnabled)											lFlags |= eFeature_Diffuse_UseRefraction;
			if (pVars->mbRefractionNormals && bRefractionEnabled)			lFlags |= eFeature_Diffuse_UseScreenNormal;
			if (pVars->mbRefractionEdgeCheck 
				&& bRefractionEdgeCheck)									lFlags |= eFeature_Diffuse_UseRefractionEdgeCheck;
			if (pVars->mfRefractionColorShift > 0 &&
				pVars->mfRefractionMaxColorShift > 0 &&
				bRefractionColorShift)										lFlags |= eFeature_Diffuse_UseRgbShift;
			if (pVars->mfContactFadeAmount > 0.0f &&
				iRenderer::GetTranslucentUseSceneDepth())			lFlags |= eFeature_Diffuse_UseSceneDepth;

			return mpBlendProgramManager[lProgramNum]->GenerateProgram(eMaterialRenderMode_Diffuse, lFlags);
		}
		////////////////////////////
		//Illumination
		if(aRenderMode == eMaterialRenderMode_Illumination || aRenderMode == eMaterialRenderMode_IlluminationFog)
		{
			if(bRefractionEnabled==false && apMaterial->GetTexture(eMaterialTexture_CubeMap))
			{
				int lProgramNum = eMaterialBlendMode_Add - 1;
				
				tFlag lFlags =0;
				if(aRenderMode == eMaterialRenderMode_IlluminationFog)	lFlags |= eFeature_Diffuse_Fog;
				if(apMaterial->GetTexture(eMaterialTexture_NMap))		lFlags |= eFeature_Diffuse_NormalMap;
				if(apMaterial->GetTexture(eMaterialTexture_CubeMap))
				{
					lFlags |= eFeature_Diffuse_EnvMap;
					if(apMaterial->GetTexture(eMaterialTexture_CubeMapAlpha))	lFlags |= eFeature_Diffuse_CubeMapAlpha;
				}
				
				return mpBlendProgramManager[lProgramNum]->GenerateProgram(eMaterialRenderMode_Diffuse, lFlags);
			}
		}

		return NULL;
	}

	//--------------------------------------------------------------------------

	void cMaterialType_Translucent::SetupTypeSpecificData(eMaterialRenderMode aRenderMode, iGpuProgram* apProgram,iRenderer *apRenderer)
	{
	}
	
	//--------------------------------------------------------------------------

	void cMaterialType_Translucent::SetupMaterialSpecificData(eMaterialRenderMode aRenderMode, iGpuProgram* apProgram, cMaterial *apMaterial,iRenderer *apRenderer)
	{
		cMaterialType_Translucent_Vars *pVars = (cMaterialType_Translucent_Vars*)apMaterial->GetVars();

		apProgram->SetVec3f(kVar_avLumWeights, cVector3f(kLumWeightR, kLumWeightG, kLumWeightB));
		apProgram->SetFloat(kVar_afEmissionStrength, pVars->mfEmissionStrength);

		bool bIlluminationPass = (aRenderMode == eMaterialRenderMode_IlluminationFog || aRenderMode == eMaterialRenderMode_Illumination);
		bool bRefractionEnabled = pVars->mbRefraction && iRenderer::GetRefractionEnabled();
		bool bRefractionColorShift = bRefractionEnabled && iRenderer::GetRefractionColorShiftEnabled();

		/////////////////////////
		//UV Animation
		if(apMaterial->HasUvAnimation())
		{
			apProgram->SetMatrixf(kVar_a_mtxUV, apMaterial->GetUvMatrix());
		}

		////////////////////////////
		//Reflection vars
		if(apMaterial->GetTexture(eMaterialTexture_CubeMap) && 
			(bRefractionEnabled && bIlluminationPass==false) || (bRefractionEnabled==false && bIlluminationPass) )
		{
			cMatrixf mtxInvView = apRenderer->GetCurrentFrustum()->GetViewMatrix().GetTranspose();
			apProgram->SetMatrixf(kVar_a_mtxInvViewRotation, mtxInvView.GetRotation());

			apProgram->SetVec2f(kVar_avFrenselBiasPow, cVector2f(pVars->mfFrenselBias, pVars->mfFrenselPow));
			apProgram->SetVec2f(kVar_avRimLightMulPow, cVector2f(pVars->mfRimLightMul, pVars->mfRimLightPow)); 
			apProgram->SetFloat(kVar_afEnvMapStrength, pVars->mfEnvMapStrength);
			apProgram->SetColor4f(kVar_aEnvMapColor, pVars->mEnvMapColorMul);
		}

		////////////////////////////
		//Refraction & Depth
		if(aRenderMode == eMaterialRenderMode_DiffuseFog || aRenderMode == eMaterialRenderMode_Diffuse)
		{
			if(bRefractionEnabled)
			{
				apProgram->SetFloat(kVar_afRefractionScale, pVars->mfRefractionScale * (float)apRenderer->GetRenderTargetSize().x);
			}

			float fColorShift = pVars->mfRefractionColorShift;
			float fColorShiftMax = pVars->mfRefractionMaxColorShift;

			if(bRefractionColorShift && fColorShift > 0.0f && fColorShiftMax > 0.0f)
			{
				apProgram->SetFloat(kVar_afRefractionColorShift,	fColorShift);
				apProgram->SetFloat(kVar_afRefractionMaxColorShift, fColorShiftMax);
			}

			if (pVars->mfContactFadeAmount > 0.0f && iRenderer::GetTranslucentUseSceneDepth())
			{
				iTexture* pDepthTexture = apRenderer->GetLinearDepthTexture();

				apProgram->SetFloat(kVar_afContactFadeAmount,	pDepthTexture ? pVars->mfContactFadeAmount : 0.0f);
				apProgram->SetFloat(kVar_afFarPlane,			pDepthTexture ? apRenderer->GetCurrentFrustum()->GetFarPlane() : 0.0f);
				apProgram->SetVec2f(kVar_avRenderTargetSize,	cVector2f((float)apRenderer->GetRenderTargetSize().x, (float)apRenderer->GetRenderTargetSize().y));
			}
		}

		////////////////////////////
		//Fog
		if(aRenderMode == eMaterialRenderMode_DiffuseFog || aRenderMode == eMaterialRenderMode_IlluminationFog)
		{
			cWorld *pWorld = apRenderer->GetCurrentWorld();
			cFogArea* pFogArea = apRenderer->GetTempFogArea();

			cVector2f vFogStartAndLength = pFogArea ?
				cVector2f(pFogArea->GetStart(), pFogArea->GetEnd() - pFogArea->GetStart()) :
				cVector2f(pWorld->GetFogStart(), pWorld->GetFogEnd() - pWorld->GetFogStart());

			apProgram->SetVec2f(kVar_avFogStartAndLength, vFogStartAndLength);

			cVector3f vFogColor = pFogArea ?
				cVector3f(pFogArea->GetColor().r,  pFogArea->GetColor().g,  pFogArea->GetColor().b) :
				cVector3f(pWorld->GetFogColor().r, pWorld->GetFogColor().g, pWorld->GetFogColor().b);

			apProgram->SetVec3f(kVar_avFogColor, vFogColor);

			float fFogFalloffExp = pFogArea ?
				pFogArea->GetFalloffExp() :
				pWorld->GetFogFalloffExp();

			apProgram->SetFloat(kVar_afFalloffExp, fFogFalloffExp);

			float fFogAlpha = pFogArea ?
				pFogArea->GetColor().a :
				pWorld->GetFogColor().a;

			apProgram->SetFloat(kVar_afFogAlpha, fFogAlpha);
		}
	}
	
	//--------------------------------------------------------------------------

	void cMaterialType_Translucent::SetupObjectSpecificData(eMaterialRenderMode aRenderMode, iGpuProgram* apProgram, iRenderable* apObject, iRenderer* apRenderer)
	{
		cMaterialType_Translucent_Vars* pVars = (cMaterialType_Translucent_Vars*)apObject->GetMaterial()->GetVars();

		bool bAffectedByLights = pVars->mbAffectedByLightLevel && apObject->GetAffectedByLightLevel() && apRenderer->GetCurrentSettings()->mbLightsAffectTranslucent;

		if (bAffectedByLights)
		{
			// So that light level wont be update twice if this func should be called
			const bool bDiffuse = aRenderMode == eMaterialRenderMode_Diffuse || aRenderMode == eMaterialRenderMode_DiffuseFog;

			if (bDiffuse)
			{
				apObject->UpdateLightSample(apRenderer->GetFrameTime());

				if (apObject->GetLightLevelUpdateTimer() >= kTranslucentLightUpdateInterval)
				{
					const bool bInfBV =	apObject->GetRenderType() == eRenderableType_Billboard ||
										apObject->GetRenderType() == eRenderableType_ParticleEmitter ||
										cMath::Vector3Abs( apObject->GetBoundingVolume()->GetSize() ).Length() < kEpsilonf;

					const cVector3f vCenterPos = bInfBV ? apObject->GetWorldPosition() : apObject->GetBoundingVolume()->GetWorldCenter();

					apObject->SetLightLevelStartColor(apObject->GetLightLevelColor());
					apObject->SetLightLevelTargetColor(apRenderer->GetCurrentWorld()->GetLightContributionAtPoint(vCenterPos));
					apObject->ResetLightLevelUpdateTimer();
				}

				const float fT = cMath::Clamp(apObject->GetLightLevelUpdateTimer() / kTranslucentLightUpdateInterval, 0.0f, 1.0f);

				const cColor& startCol = apObject->GetLightLevelStartColor();
				const cColor& targetCol = apObject->GetLightLevelTargetColor();

				cColor curColor = startCol;

				curColor.r = startCol.r + (targetCol.r - startCol.r) * fT;
				curColor.g = startCol.g + (targetCol.g - startCol.g) * fT;
				curColor.b = startCol.b + (targetCol.b - startCol.b) * fT;

				apObject->SetLightLevelColor(curColor);
			}

			const cColor& lightColor = apObject->GetLightLevelColor();

			apProgram->SetFloat(kVar_afAlpha, apRenderer->GetTempAlpha());
			apProgram->SetVec3f(kVar_avLightColor, cVector3f(lightColor.r, lightColor.g, lightColor.b));
		}
		else
		{
			apProgram->SetFloat(kVar_afAlpha, apRenderer->GetTempAlpha());
			apProgram->SetVec3f(kVar_avLightColor, cVector3f(1.0f, 1.0f, 1.0f));
		}

		apProgram->SetInt(kVar_abLimitLightInfluence, (	pVars->mbLimitLightInfluence && bAffectedByLights ) ? 1 : 0 );
	}

	//--------------------------------------------------------------------------

	iMaterialVars* cMaterialType_Translucent::CreateSpecificVariables()
	{
		cMaterialType_Translucent_Vars* pVars = hplNew(cMaterialType_Translucent_Vars,());

		return pVars;
	}

	//--------------------------------------------------------------------------

	void cMaterialType_Translucent::LoadVariables(cMaterial *apMaterial, cResourceVarsObject *apVars)
	{
		cMaterialType_Translucent_Vars *pVars = (cMaterialType_Translucent_Vars*)apMaterial->GetVars();
		if(pVars==NULL)
		{
			pVars = (cMaterialType_Translucent_Vars*)CreateSpecificVariables();
			apMaterial->SetVars(pVars);
		}

		pVars->mbRefraction =				apVars->GetVarBool(	"Refraction",			false);
		pVars->mbRefractionEdgeCheck =		apVars->GetVarBool(	"RefractionEdgeCheck",	true);
		pVars->mbRefractionNormals =		apVars->GetVarBool(	"RefractionNormals",	true);
		pVars->mfRefractionScale  =			apVars->GetVarFloat("RefractionScale",		1.0f);
		pVars->mfRefractionColorShift =		apVars->GetVarFloat("ColorShift",			0.1f);
		pVars->mfRefractionMaxColorShift =	apVars->GetVarFloat("ColorMaxShift",		5.0f);
		pVars->mfFrenselBias =				apVars->GetVarFloat("FrenselBias",			0.2f);
		pVars->mfFrenselPow =				apVars->GetVarFloat("FrenselPow",			8.0);
		pVars->mfRimLightMul =				apVars->GetVarFloat("RimLightMul",			0.0f);
		pVars->mfRimLightPow =				apVars->GetVarFloat("RimLightPow",			8.0f);
		pVars->mbAffectedByLightLevel =		apVars->GetVarBool(	"AffectedByLightLevel",	false);
		pVars->mbLimitLightInfluence =		apVars->GetVarBool("LimitLightInfluence", false);
		pVars->mbTranslucentShadowCaster =	apVars->GetVarBool(	"CastsShadows",			false);
		pVars->mfEmissionStrength =			apVars->GetVarFloat("EmissionStrength",		1.0f);
		pVars->mfEnvMapStrength =			apVars->GetVarFloat("EnvMapStrength",		1.0f);
		pVars->mEnvMapColorMul =			apVars->GetVarColor("EnvMapColor",			cColor(1,1));
		pVars->mfContactFadeAmount =		apVars->GetVarFloat("ContactFadeAmount",	0.0f);

		apMaterial->SetIsAffectedByLightLevel(pVars->mbAffectedByLightLevel);
	}

	//--------------------------------------------------------------------------

	void cMaterialType_Translucent::GetVariableValues(cMaterial *apMaterial, cResourceVarsObject *apVars)
	{
		cMaterialType_Translucent_Vars* pVars = (cMaterialType_Translucent_Vars*)apMaterial->GetVars();

		apVars->AddVarBool( "Refraction",			pVars->mbRefraction);
		apVars->AddVarBool( "RefractionEdgeCheck",	pVars->mbRefractionEdgeCheck);
		apVars->AddVarBool( "RefractionNormals",	pVars->mbRefractionNormals);
		apVars->AddVarFloat("RefractionScale",		pVars->mfRefractionScale);
		apVars->AddVarFloat("ColorShift",			pVars->mfRefractionColorShift);
		apVars->AddVarFloat("ColorMaxShift",		pVars->mfRefractionMaxColorShift);
		apVars->AddVarFloat("FrenselBias",			pVars->mfFrenselBias);
		apVars->AddVarFloat("FrenselPow",			pVars->mfFrenselPow);
		apVars->AddVarFloat("RimLightMul",			pVars->mfRimLightMul);
		apVars->AddVarFloat("RimLightPow",			pVars->mfRimLightPow);
		apVars->AddVarBool( "AffectedByLightLevel",	pVars->mbAffectedByLightLevel);
		apVars->AddVarBool( "LimitLightInfluence",	pVars->mbLimitLightInfluence);
		apVars->AddVarBool( "CastsShadows",			pVars->mbTranslucentShadowCaster);
		apVars->AddVarFloat("EmissionStrength",		pVars->mfEmissionStrength);
		apVars->AddVarFloat("EnvMapStrength",		pVars->mfEnvMapStrength);
		apVars->AddVarColor("EnvMapColor",			pVars->mEnvMapColorMul);
		apVars->AddVarFloat("ContactFadeAmount",	pVars->mfContactFadeAmount);
	}

	//--------------------------------------------------------------------------

	void cMaterialType_Translucent::CompileMaterialSpecifics(cMaterial *apMaterial)
	{
		cMaterialType_Translucent_Vars* pVars = static_cast<cMaterialType_Translucent_Vars*>(apMaterial->GetVars());

		/////////////////////////////////////
		//Set up specifics
		apMaterial->SetHasSpecificSettings(eMaterialRenderMode_Diffuse,true);
		apMaterial->SetHasObjectSpecificsSettings(eMaterialRenderMode_Diffuse,true);

		apMaterial->SetHasSpecificSettings(eMaterialRenderMode_DiffuseFog,true);
		apMaterial->SetHasObjectSpecificsSettings(eMaterialRenderMode_DiffuseFog,true);

		apMaterial->SetHasSpecificSettings(eMaterialRenderMode_Illumination,true);
		apMaterial->SetHasObjectSpecificsSettings(eMaterialRenderMode_Illumination,true);

		apMaterial->SetHasSpecificSettings(eMaterialRenderMode_IlluminationFog,true);
		apMaterial->SetHasObjectSpecificsSettings(eMaterialRenderMode_IlluminationFog,true);

		/////////////////////////////////////
		//Set up the refraction
		bool bRefractionEnabled = pVars->mbRefraction && iRenderer::GetRefractionEnabled();
		bool bRefractionEdgeCheck = iRenderer::GetRefractionEdgeCheckEnabled();
		bool bRefractionColorShift = iRenderer::GetRefractionColorShiftEnabled();

		if(bRefractionEnabled)
		{
			apMaterial->SetHasRefraction(true);
			
			if (bRefractionEdgeCheck)
			{
				apMaterial->SetUseRefractionEdgeCheck(pVars->mbRefractionEdgeCheck);
			}

			if(bRefractionColorShift)
			{
				apMaterial->SetRefractionColorShiftAmount(pVars->mfRefractionColorShift);
				apMaterial->SetRefractionColorShiftMax(pVars->mfRefractionMaxColorShift);
			}
			//Note: No need to set blend mode to None since rendered sets that when refraction is true!
			//		Also, this gives problems when recompiling, since the material data would not be accurate!
		}

		/////////////////////////////////////
		//Set up the reflections
		if (apMaterial->GetTexture(eMaterialTexture_CubeMap) && !bRefractionEnabled)
		{
			apMaterial->SetHasTranslucentIllumination(true);
		}
	}
	
	//--------------------------------------------------------------------------


}
