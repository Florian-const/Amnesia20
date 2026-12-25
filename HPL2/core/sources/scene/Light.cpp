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

#include "scene/Light.h"

#include "system/String.h"

#include "impl/tinyXML/tinyxml.h"


#include "system/LowLevelSystem.h"
#include "system/Platform.h"

#include "math/Math.h"

#include "resources/Resources.h"
#include "resources/TextureManager.h"
#include "resources/FileSearcher.h"

#include "scene/ParticleSystem.h"
#include "scene/World.h"
#include "scene/BillBoard.h"
#include "scene/SoundEntity.h"
#include "scene/MeshEntity.h"
#include "scene/RenderableContainer.h"
#include "scene/Camera.h"

#include "graphics/Material.h"
#include "graphics/MaterialType.h"
#include "graphics/SubMesh.h"
#include "graphics/LowLevelGraphics.h"
#include "graphics/Renderer.h"



namespace hpl {

	//////////////////////////////////////////////////////////////////////////
	// CONSTRUCTORS
	//////////////////////////////////////////////////////////////////////////

	//-----------------------------------------------------------------------

	iLight::iLight(tString asName, cResources *apResources) : iRenderable(asName)
	{
		///////////////////////////////
		//Managers and highlevel init
		mpWorld = NULL;
		mpTextureManager = apResources->GetTextureManager();
		mpFileSearcher = apResources->GetFileSearcher();

		///////////////////////////////
		//Render properties
		mbApplyTransformToBV = false;

		mShadowMapResolution	= eShadowMapResolution_High;
		mShadowSoftness			= eShadowMapBlurAmount_None;
		mbOcclusionCullShadowCasters = false;

		mfShadowMapBiasMul = 1;
		mfShadowMapSlopeScaleBiasMul = 1;
			
		///////////////////////////////
		//Fade and flicker init
		mDiffuseColor = 0;
		mDefaultDiffuseColor = 0;
		mSpecularColor = 0;
		mbCastShadows = false;
		mlShadowCastersAffected = eObjectVariabilityFlag_All;
		mfSourceRadius = 0;
		mfFadeTime=0;

		mfRadius = 0;
		mfRadiusSq = 0;
		mfInvRadiusSq = 0;

		mbFlickering = false;
		mfFlickerStateLength = 0;

		msFlickerSyncLightName.clear();
		mlFlickerSyncLightId = -1;
		mbFlickerSyncUseOnColor = false;
		mbFlickerSyncUseOnRadius = false;
		mbFlickerSyncLastOn = false;
		mbFlickerSyncHasLastState = false;
		mbFlickerSyncSavedColor = false;
		mbFlickerSyncSavedRadius = false;
		mFlickerSyncSavedColor = 0;
		mfFlickerSyncSavedRadius = 0;

		///////////////////////////////
		//Data init
		mpFalloffMap =NULL;
		mpGoboTexture=NULL;

        mpVisibleNodeTracker = hplNew( cVisibleRCNodeTracker, () );
	}

	//-----------------------------------------------------------------------

	iLight::~iLight()
	{
		if(mpVisibleNodeTracker) hplDelete(mpVisibleNodeTracker);
		if(mpFalloffMap) mpTextureManager->Destroy(mpFalloffMap);
		if(mpGoboTexture) mpTextureManager->Destroy(mpGoboTexture);
	}	

	//-----------------------------------------------------------------------

	//////////////////////////////////////////////////////////////////////////
	// PUBLIC METHODS
	//////////////////////////////////////////////////////////////////////////
	
	//-----------------------------------------------------------------------

	void iLight::OnChangeVisible()
	{ 
		for(size_t i =0; i<mvBillboards.size(); ++i)
		{
			mvBillboards[i].mpBillboard->SetVisible(mbIsVisible);
		}
	}

	bool iLight::IsVisible()
	{ 
		if(mDiffuseColor.r <=0 && mDiffuseColor.g <=0 && mDiffuseColor.b <=0 && mDiffuseColor.a <=0) 
			return false;
		if(mfRadius <= 0) return false;

		return mbIsVisible; 
	}

	//-----------------------------------------------------------------------


	void iLight::SetDiffuseColor(cColor aColor)
	{
		bool bWasVisble = (mDiffuseColor.r >0 || mDiffuseColor.g >0 || mDiffuseColor.b >0 || mDiffuseColor.a >0);
		
		mDiffuseColor = aColor;

		bool bVisible = (mDiffuseColor.r >0 || mDiffuseColor.g >0 || mDiffuseColor.b >0 || mDiffuseColor.a >0);
		
		//Check if the light changed its visibility
		if(mbIsVisible && bVisible != bWasVisble && mpRenderCallback)
		{
			mpRenderCallback->OnVisibleChange(this); 
		}

		OnSetDiffuse();
	}

	//-----------------------------------------------------------------------

	void iLight::UpdateLight(float afTimeStep)
	{	
		UpdateFade(afTimeStep);
		UpdateFlicker(afTimeStep);
	}

	//-----------------------------------------------------------------------

	void iLight::UpdateFade(float afTimeStep)
	{
		/////////////////////////////////////////////
		// Fade
		if (mfFadeTime <= 0) return;

		float fNewRadius = mfRadius + mfRadiusAdd * afTimeStep;
		SetRadius(fNewRadius);

		mDiffuseColor.r += mColAdd.r * afTimeStep;
		mDiffuseColor.g += mColAdd.g * afTimeStep;
		mDiffuseColor.b += mColAdd.b * afTimeStep;
		mDiffuseColor.a += mColAdd.a * afTimeStep;
		SetDiffuseColor(mDiffuseColor);

		mfFadeTime -= afTimeStep;

		//Set the dest values.
		if (mfFadeTime <= 0)
		{
			mfFadeTime = 0;
			SetDiffuseColor(mDestCol);
			SetRadius(mfDestRadius);
		}
	}

	//-----------------------------------------------------------------------

	void iLight::UpdateFlicker(float afTimeStep)
	{
		/////////////////////////////////////////////
		// Flickering
		if (!mbFlickering || mfFadeTime > 0) return;
		
		//////////////////////
		//On
		if (mbFlickerOn)
		{
			if (mfFlickerTime >= mfFlickerStateLength)
			{
				mbFlickerOn = false;
				if (!mbFlickerFade)
				{
					SetDiffuseColor(mFlickerOffColor);
					SetRadius(mfFlickerOffRadius);
				}
				else
				{
					FadeTo(mFlickerOffColor, mfFlickerOffRadius, cMath::RandRectf(mfFlickerOffFadeMinLength, mfFlickerOffFadeMaxLength));
				}
				//Sound
				if (msFlickerOffSound != "") {
					cSoundEntity* pSound = mpWorld->CreateSoundEntity("FlickerOff",
						msFlickerOffSound, true);
					if (pSound)
					{
						pSound->SetIsSaved(false);
						pSound->SetPosition(GetWorldPosition());
					}
				}

				OnFlickerOff();

				mfFlickerTime = 0;
				mfFlickerStateLength = cMath::RandRectf(mfFlickerOffMinLength, mfFlickerOffMaxLength);
			}
		}
		//////////////////////
		//Off
		else
		{
			if (mfFlickerTime >= mfFlickerStateLength)
			{
				mbFlickerOn = true;
				if (!mbFlickerFade)
				{
					SetDiffuseColor(mFlickerOnColor);
					SetRadius(mfFlickerOnRadius);
				}
				else
				{
					FadeTo(mFlickerOnColor, mfFlickerOnRadius, cMath::RandRectf(mfFlickerOnFadeMinLength, mfFlickerOnFadeMaxLength));
				}
				if (msFlickerOnSound != "") {
					cSoundEntity* pSound = mpWorld->CreateSoundEntity("FlickerOn", msFlickerOnSound, true);
					if (pSound)
					{
						pSound->SetIsSaved(false);
						pSound->SetPosition(GetWorldPosition());
					}
				}

				OnFlickerOn();

				mfFlickerTime = 0;
				mfFlickerStateLength = cMath::RandRectf(mfFlickerOnMinLength, mfFlickerOnMaxLength);
			}
		}

		mfFlickerTime += afTimeStep;
	}

	//-----------------------------------------------------------------------

	void iLight::FadeTo(const cColor& aCol, float afRadius, float afTime)
	{
		if(afTime<=0) afTime = 0.0001f;

		mfFadeTime = afTime;

		mColAdd.r = (aCol.r - mDiffuseColor.r)/afTime;
		mColAdd.g = (aCol.g - mDiffuseColor.g)/afTime;
		mColAdd.b = (aCol.b - mDiffuseColor.b)/afTime;
		mColAdd.a = (aCol.a - mDiffuseColor.a)/afTime;

		mfRadiusAdd = (afRadius - mfRadius)/afTime;

		mfDestRadius = afRadius;
		mDestCol = aCol;
	}

	void iLight::StopFading()
	{
		mfFadeTime =0;
	}

	bool iLight::IsFading()
	{
		return mfFadeTime != 0;
	}

	//-----------------------------------------------------------------------

	void iLight::SetFlickerActive(bool abX)
	{
		mbFlickering = abX;
	}

	//-----------------------------------------------------------------------

	void iLight::SetFlickerSyncLight(const tString& asLightName, const int alId)
	{
		if (msFlickerSyncLightName == asLightName && mlFlickerSyncLightId == alId)
			return;

		msFlickerSyncLightName = asLightName;
		mlFlickerSyncLightId = alId;

		mbFlickerSyncHasLastState = false;
		StopFading();
	}

	void iLight::SetFlickerSyncUseOnColor(bool abX)
	{
		mbFlickerSyncUseOnColor = abX;
	}

	void iLight::SetFlickerSyncUseOnRadius(bool abX)
	{
		mbFlickerSyncUseOnRadius = abX;
	}

	//-----------------------------------------------------------------------

	void iLight::SynchronizeFlicker(iLight* apSourceLight, float afTimeStep)
	{
		if (apSourceLight == NULL) return;
		if (apSourceLight == this) return;

		const bool bHadLastState = mbFlickerSyncHasLastState;
		const bool bLastOn = mbFlickerSyncLastOn;

		mbFlickering = apSourceLight->mbFlickering;
		mbFlickerOn = apSourceLight->mbFlickerOn;
		mfFlickerTime = apSourceLight->mfFlickerTime;
		mfFlickerStateLength = apSourceLight->mfFlickerStateLength;

		const bool bStateChanged = !bHadLastState || bLastOn != mbFlickerOn;

		mbFlickerSyncHasLastState = true;
		mbFlickerSyncLastOn = mbFlickerOn;

		const cColor targetColor =
			mbFlickerSyncUseOnColor
			? apSourceLight->GetDiffuseColor()
			: (mbFlickerOn ? mFlickerOnColor : mFlickerOffColor);

		const float fTargetRadius =
			mbFlickerSyncUseOnRadius
			? apSourceLight->GetRadius()
			: (mbFlickerOn ? mfFlickerOnRadius : mfFlickerOffRadius);

		// Master has no active flicker
		if (!mbFlickering)
		{
			// An entity may have explicitly set this light black or started a fade
			UpdateLogic(afTimeStep);

			if (mbFlickerSyncUseOnColor)
				SetDiffuseColor(apSourceLight->GetDiffuseColor());

			if (mbFlickerSyncUseOnRadius)
				SetRadius(apSourceLight->GetRadius());

			return;
		}

		if (!bStateChanged)
		{
			UpdateFade(afTimeStep);

			if (mbFlickerSyncUseOnColor)
				SetDiffuseColor(apSourceLight->GetDiffuseColor());

			if (mbFlickerSyncUseOnRadius)
				SetRadius(apSourceLight->GetRadius());

			return;
		}

		if (apSourceLight->mfFadeTime > 0.0f && (!mbFlickerSyncUseOnColor || !mbFlickerSyncUseOnRadius))
		{
			FadeTo(targetColor, fTargetRadius, apSourceLight->mfFadeTime);

			if (mbFlickerSyncUseOnColor)
				SetDiffuseColor(apSourceLight->GetDiffuseColor());

			if (mbFlickerSyncUseOnRadius)
				SetRadius(apSourceLight->GetRadius());
		}
		else
		{
			StopFading();
			SetDiffuseColor(targetColor);
			SetRadius(fTargetRadius);
		}
	}

	//-----------------------------------------------------------------------

	void iLight::SetFlicker(const cColor& aOffCol, float afOffRadius,
		float afOnMinLength, float afOnMaxLength,const tString &asOnSound,const tString &asOnPS,
		float afOffMinLength, float afOffMaxLength,const tString &asOffSound,const tString &asOffPS,
		bool abFade,	float afOnFadeMinLength, float afOnFadeMaxLength, 
						float afOffFadeMinLength, float afOffFadeMaxLength)
	{
		mFlickerOffColor = aOffCol;
		mfFlickerOffRadius = afOffRadius;

		mfFlickerOnMinLength = afOnMinLength;
		mfFlickerOnMaxLength = afOnMaxLength;
		msFlickerOnSound = asOnSound;
		msFlickerOnPS = asOnPS;

		mfFlickerOffMinLength = afOffMinLength;
		mfFlickerOffMaxLength = afOffMaxLength;
		msFlickerOffSound = asOffSound;
		msFlickerOffPS = asOffPS;

		mbFlickerFade = abFade;

		mfFlickerOnFadeMinLength = afOnFadeMinLength;
		mfFlickerOnFadeMaxLength = afOnFadeMaxLength;
		mfFlickerOffFadeMinLength = afOffFadeMinLength;
		mfFlickerOffFadeMaxLength = afOffFadeMaxLength;

		mFlickerOnColor = mDiffuseColor;
		mfFlickerOnRadius = mfRadius;

		mbFlickerOn = true;
		mfFlickerTime =0;

		mfFadeTime =0;

		mfFlickerStateLength = cMath::RandRectf(mfFlickerOnMinLength,mfFlickerOnMaxLength);
	}

	//-----------------------------------------------------------------------

	void iLight::SetFlickerOnColor(const cColor& aOnColor)
	{
		mFlickerOnColor = aOnColor;

		if (mbFlickering && mbFlickerOn)
		{
			if (mfFadeTime > 0)
			{
				mDestCol = aOnColor;

				mColAdd.r = (mDestCol.r - mDiffuseColor.r) / mfFadeTime;
				mColAdd.g = (mDestCol.g - mDiffuseColor.g) / mfFadeTime;
				mColAdd.b = (mDestCol.b - mDiffuseColor.b) / mfFadeTime;
				mColAdd.a = (mDestCol.a - mDiffuseColor.a) / mfFadeTime;
			}
			else
			{
				SetDiffuseColor(aOnColor);
			}
		}
	}

	//-----------------------------------------------------------------------

	void iLight::SetFlickerOnRadius(float afOnRadius)
	{
		mfFlickerOnRadius = afOnRadius;

		if (mbFlickering && mbFlickerOn)
		{
			if (mfFadeTime > 0)
			{
				mfDestRadius = afOnRadius;
				mfRadiusAdd = (mfDestRadius - mfRadius) / mfFadeTime;
			}
			else
			{
				SetRadius(afOnRadius);
			}
		}
	}

	//-----------------------------------------------------------------------
	
	bool iLight::CheckObjectIntersection(iRenderable *apObject)
	{
		//Log("------ Checking %s with light %s -----\n",apObject->GetName().c_str(), GetName().c_str());
		//Log(" BV: min: %s max: %s\n",	apObject->GetBoundingVolume()->GetMin().ToString().c_str(),
		//								apObject->GetBoundingVolume()->GetMax().ToString().c_str());
		
		//////////////////////////////////////////////////////////////
		// If the lights cast shadows, cull objects that are in shadow
		if(mbCastShadows)
		{
			return CollidesWithBV(apObject->GetBoundingVolume());
		}
		/////////////////////////////////////////////////
		//Light is not in shadow, do not do any culling
		else
		{
			//Log("No shadow, using BV\n");
			return CollidesWithBV(apObject->GetBoundingVolume());
		}
	}

	//-----------------------------------------------------------------------

	void iLight::SetRadius(float afX)
	{ 
		if(mfRadius == afX) return;

		mfRadius = afX;

		mfRadiusSq = mfRadius * mfRadius;
		mfInvRadiusSq = mfRadiusSq > 0.0f ? 1.0f / mfRadiusSq : 0.0f;

		mbUpdateBoundingVolume = true;
		
		//This is so that the render container is updated.
		SetTransformUpdated();
	}
	//-----------------------------------------------------------------------

	void iLight::UpdateLogic(float afTimeStep)
	{
		UpdateLight(afTimeStep);
		if (mfFadeTime > 0 || mbFlickering)
		{
			mbUpdateBoundingVolume = true;

			//This is so that the render container is updated.
			//SetTransformUpdated();
		}
	}

	//-----------------------------------------------------------------------

	cBoundingVolume* iLight::GetBoundingVolume()
	{
		if(mbUpdateBoundingVolume)
		{
			UpdateBoundingVolume();
			mbUpdateBoundingVolume = false;
		}

		return &mBoundingVolume;
	}
	
	//-----------------------------------------------------------------------

	cMatrixf* iLight::GetModelMatrix(cFrustum* apFrustum)
	{
		return &GetWorldMatrix();
	}
	
	//-----------------------------------------------------------------------
	
	iTexture *iLight::GetFalloffMap()
	{
		return mpFalloffMap;
	}

	void iLight::SetFalloffMap(iTexture* apTexture)
	{
		if (mpFalloffMap)
		{
			mpTextureManager->Destroy(mpFalloffMap);
			mpFalloffMap = NULL;
		}

		mvFalloffCache.clear();
		mpFalloffMap = apTexture;

		if (mpFalloffMap)
		{
			mpFalloffMap->SetWrapS(eTextureWrap_ClampToEdge);
			mpFalloffMap->SetWrapT(eTextureWrap_ClampToEdge);

			BuildFalloffCache(mpFalloffMap, mvFalloffCache);
		}
	}

	//-----------------------------------------------------------------------

	void iLight::SetGoboTexture(iTexture *apTexture)
	{
		//Destroy any old texture.
		if(mpGoboTexture) mpTextureManager->Destroy(mpGoboTexture);

		mpGoboTexture = apTexture;
		if(mpGoboTexture) mpGoboTexture->SetWrapSTR(eTextureWrap_ClampToEdge);
	}

	//-----------------------------------------------------------------------

	iTexture* iLight::GetGoboTexture()
	{
		return mpGoboTexture;	
	}

	//-----------------------------------------------------------------------

	void iLight::AddShadowCaster(iRenderable *apObject)
	{
		m_mapShadowCasterCache.insert(tShadowCasterCacheMap::value_type(apObject, apObject->GetTransformUpdateCount()));
	}
	
	bool iLight::ShadowCasterIsValid(iRenderable *apObject)
	{
		tShadowCasterCacheMapIt it = m_mapShadowCasterCache.find(apObject);
		if(it == m_mapShadowCasterCache.end()) return false;

		return it->second == apObject->GetTransformUpdateCount();
	}
	
	bool iLight::ShadowCastersAreUnchanged(const tRenderableVec &avObjects)
	{
		size_t lDynObjectCount=0;
		for(size_t i=0; i<avObjects.size(); ++i)
		{
			iRenderable *pObject = avObjects[i];
			if(pObject->IsStatic()==false)
			{
				lDynObjectCount++;
				if(ShadowCasterIsValid(avObjects[i])==false)
				{
					return false;
				}
			}
		}
		
		if(lDynObjectCount != m_mapShadowCasterCache.size()) return false;
		
		return true;
	}

	void iLight::SetShadowCasterCacheFromVec(const tRenderableVec &avObjects)
	{
		m_mapShadowCasterCache.clear();

		for(size_t i=0; i<avObjects.size(); ++i)
		{
			if(avObjects[i]->IsStatic()==false) AddShadowCaster(avObjects[i]);
		}
	}
	
	void iLight::ClearShadowCasterCache()
	{
		m_mapShadowCasterCache.clear();
	}

	//-----------------------------------------------------------------------

	void iLight::AddShadowCasterExclusion(iRenderable* apObject)
	{
		if (apObject == NULL) return;

		m_setShadowCasterExclusions.insert(apObject);

		ClearShadowCasterCache();
		SetTransformUpdated();
	}

	bool iLight::HasShadowCasterExclusion(iRenderable* apObject) const
	{
		return m_setShadowCasterExclusions.find(apObject) != m_setShadowCasterExclusions.end();
	}

	//-----------------------------------------------------------------------

	void iLight::LoadXMLProperties(const tString asFile)
	{
		tWString sPath = mpFileSearcher->GetFilePath(asFile);
		if(sPath != _W(""))
		{
			FILE *pFile = cPlatform::OpenFile(sPath, _W("rb"));
			if(pFile==NULL) return;

			TiXmlDocument *pDoc = hplNew( TiXmlDocument,() );
			if(pDoc->LoadFile(pFile))
			{
				TiXmlElement *pRootElem = pDoc->RootElement();
				
                TiXmlElement *pMainElem = pRootElem->FirstChildElement("MAIN");
				if(pMainElem!=NULL)
				{
					mbCastShadows = cString::ToBool(pMainElem->Attribute("CastsShadows"),mbCastShadows);

					mDiffuseColor.a = cString::ToFloat(pMainElem->Attribute("Specular"),mDiffuseColor.a);
					
					tString sFalloffImage = cString::ToString(pMainElem->Attribute("FalloffImage"),"");
					iTexture *pTexture = mpTextureManager->Create1D(sFalloffImage,false);
					if(pTexture) SetFalloffMap(pTexture);

					ExtraXMLProperties(pMainElem);
				}
				else
				{
					Error("Cannot find main element in %s\n",asFile.c_str());
				}
			}
			else
			{
				Error("Couldn't load file '%s'\n",asFile.c_str());
			}
			if(pFile) fclose(pFile);
			hplDelete(pDoc);
		}
		else
		{
			Error("Couldn't find file '%s'\n",asFile.c_str());
		}

	}

	//-----------------------------------------------------------------------

	void iLight::AttachBillboard(cBillboard *apBillboard, const cColor &aBaseColor)
	{
		cLightBillboardConnection bbConnection;

		bbConnection.mpBillboard = apBillboard;
		bbConnection.mBaseColor = aBaseColor;

		apBillboard->SetColor(aBaseColor * cColor(mDiffuseColor.r,mDiffuseColor.g,mDiffuseColor.b,1));
		apBillboard->SetVisible(IsVisible());

		mvBillboards.push_back(bbConnection);
	}

	//-----------------------------------------------------------------------

	void iLight::RemoveBillboard(cBillboard *apBillboard)
	{
		std::vector<cLightBillboardConnection>::iterator it = mvBillboards.begin();
		for(; it != mvBillboards.end(); ++it)
		{
			cLightBillboardConnection &bbConnection = *it;
			if(bbConnection.mpBillboard == apBillboard)
			{
				mvBillboards.erase(it);
				break;
			}
		}
	}

	//-----------------------------------------------------------------------


	
	//////////////////////////////////////////////////////////////////////////
	// PROTECTED METHODS
	//////////////////////////////////////////////////////////////////////////

	//-----------------------------------------------------------------------

	void iLight::RenderShadow(iRenderable *apObject,cRenderSettings *apRenderSettings,
				iLowLevelGraphics *apLowLevelGraphics)
	{
		
	}

	//-----------------------------------------------------------------------
	
	void iLight::OnFlickerOff()
	{
		//Particle system
		if(msFlickerOffPS!=""){
			cParticleSystem *pPS = mpWorld->CreateParticleSystem(GetName() + "_PS", msFlickerOffPS, cVector3f(1,1,1));
			if(pPS) pPS->SetMatrix(GetWorldMatrix());
		}
	}

	//-----------------------------------------------------------------------

	void iLight::OnFlickerOn()
	{
		//Particle system
		if(msFlickerOnPS!=""){
			cParticleSystem *pPS = mpWorld->CreateParticleSystem(GetName() + "_PS", msFlickerOnPS, cVector3f(1,1,1));
			if(pPS) pPS->SetMatrix(GetWorldMatrix());
		}

	}

	//-----------------------------------------------------------------------

	void iLight::OnSetDiffuse()
	{
		for(size_t i =0; i<mvBillboards.size(); ++i)
		{
			mvBillboards[i].mpBillboard->SetColor( mvBillboards[i].mBaseColor * cColor(mDiffuseColor.r,mDiffuseColor.g,mDiffuseColor.b,1));
		}
	}

	//-----------------------------------------------------------------------

	float iLight::GetRadialFalloff(float afDistSq01) const
	{
		if (!mvFalloffCache.empty()) return SampleFalloffCache(mvFalloffCache, afDistSq01);

		return cMath::Clamp(1.0f - afDistSq01, 0.0f, 1.0f); // This must match the light shader: clamp(1.0 - fDistSq01, 0.0, 1.0);
	}
	
	float iLight::SampleFalloffCache(const tFloatVec& avCache, float afT) const
	{
		if (avCache.empty()) return 1.0f;

		if (avCache.size() == 1) return avCache[0];

		// ClampToEdge
		if (afT < 0.0f) afT = 0.0f;
		if (afT > 1.0f) afT = 1.0f;

		const int lSize = (int)avCache.size();
		
		const float fPos = afT * (float)lSize - 0.5f;

		const float fFloor = floorf(fPos);

		int lIndex0 = (int)fFloor;
		int lIndex1 = lIndex0 + 1;

		const float fFrac = fPos - fFloor;

		// Clamp texel indices to edges
		if (lIndex0 < 0) lIndex0 = 0;
		if (lIndex0 >= lSize) lIndex0 = lSize - 1;

		if (lIndex1 < 0) lIndex1 = 0;
		if (lIndex1 >= lSize) lIndex1 = lSize - 1;

		return	avCache[lIndex0] * (1.0f - fFrac) + avCache[lIndex1] * fFrac;
	}

	void iLight::BuildFalloffCache(iTexture* apTexture, tFloatVec& avCache)
	{
		avCache.clear();

		if (apTexture == NULL)
			return;

		const unsigned char* pData = apTexture->GetCpuData();

		if (pData == NULL)
			return;

		const int lWidth = apTexture->GetSize().x;

		if (lWidth <= 0)
			return;

		avCache.resize(lWidth);

		for (int i = 0; i < lWidth; ++i)
		{
			// Shader uses red,
			// thanks to cBitMap conversion this is always RGBA
			avCache[i] = (float)pData[i * 4] / 255.0f;
		}
	}
}
