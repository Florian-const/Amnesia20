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

#include "LuxProp_Lamp.h"

#include "LuxPlayer.h"
#include "LuxPlayerState.h"
#include "LuxMap.h"
#include "LuxInventory.h"
#include "LuxMessageHandler.h"
#include "LuxHelpFuncs.h"
#include "LuxGlobalDataHandler.h"

//////////////////////////////////////////////////////////////////////////
// LOADER
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

cLuxPropLoader_Lamp::cLuxPropLoader_Lamp(const tString& asName) : iLuxPropLoader(asName)
{
}

//-----------------------------------------------------------------------

iLuxProp *cLuxPropLoader_Lamp::CreateProp(const tString& asName, int alID, cLuxMap *apMap)
{
	return hplNew(cLuxProp_Lamp, (asName, alID,apMap) );
}

//-----------------------------------------------------------------------

void cLuxPropLoader_Lamp::LoadVariables(iLuxProp *apProp, cXmlElement *apRootElem)
{
	cLuxProp_Lamp  *pLamp = static_cast<cLuxProp_Lamp*>(apProp);

	///////////////////////////
	// General
	pLamp->mbCanBeLitByPlayer				= GetVarBool("CanBeLitByPlayer", true);
	pLamp->mbCanBeGrabbed					= GetVarBool("CanBeGrabbed", false);
	pLamp->mbCastsShadowByOwnLight			= GetVarBool("CastsShadowByOwnLight", true);
	pLamp->mfLitImpulse						= GetVarFloat("LitImpulse", 0.0f);

	///////////////////////////
	// Grab specific
	pLamp->mGrabData.mbGrabUseDepth			= GetVarBool("GrabUseDepth", false);
	pLamp->mGrabData.mfGrabDepth			= GetVarFloat("GrabDepth", 1.5f);
	pLamp->mGrabData.mfGrabDepthInc			= GetVarFloat("GrabDepthInc", 0.1f);
	pLamp->mGrabData.mfGrabMinDepth			= GetVarFloat("GrabMinDepth", 1.0f);
	pLamp->mGrabData.mfGrabMaxDepth			= GetVarFloat("GrabMaxDepth", 2.0f);
	pLamp->mGrabData.mvGrabPositionOffset	= GetVarVector3f("GrabPositionOffset", 0.0f);
	pLamp->mGrabData.mvGrabRotationOffset	= cMath::Vector3ToRad(GetVarVector3f("GrabRotationOffset", 0.0f));
	pLamp->mGrabData.mfGrabThrowImpulse		= GetVarFloat("GrabThrowImpulse", 10.0f);
	pLamp->mGrabData.mbGrabUseOffset		= GetVarBool("GrabUseOffset", true);
	pLamp->mGrabData.mfGrabMassMul			= GetVarFloat("GrabMassMul", 0.1f);
	pLamp->mGrabData.mfForceMul				= GetVarFloat("GrabForceMul", 1);
	pLamp->mGrabData.mfTorqueMul			= GetVarFloat("GrabTorqueMul", 1);
	pLamp->mGrabData.mbUseRotation			= GetVarBool("GrabUseRotation", true);
}

//-----------------------------------------------------------------------

void cLuxPropLoader_Lamp::LoadInstanceVariables(iLuxProp *apProp, cResourceVarsObject *apInstanceVars)
{
    cLuxProp_Lamp  *pLamp = static_cast<cLuxProp_Lamp*>(apProp);

	pLamp->SetLit(apInstanceVars->GetVarBool("Lit",true), false);

	/////////////////////////////////
	//Set shadow properties
	pLamp->msShadowResolution= apInstanceVars->GetVarString("ShadowResolution", "Default");
	pLamp->msShadowSoftness = apInstanceVars->GetVarString("ShadowSoftness", "Default");
	pLamp->mbCastsShadows = apInstanceVars->GetVarBool("CastsShadows", false);

	///////////////////////////////// 
	//Connect lights to the lamp
	pLamp->msConnectionLights = apInstanceVars->GetVarString("ConnectedLight", "");

	tStringVec vConnectedLightNameVec;
	cString::GetStringVec(pLamp->msConnectionLights, vConnectedLightNameVec);
	pLamp->mvConnectionLights = vConnectedLightNameVec;

	pLamp->mfConnectionLightAmount		= apInstanceVars->GetVarFloat("ConnectionLightAmount",		0);
	pLamp->mbConnectionLightUseOnColor	= apInstanceVars->GetVarBool ("ConnectionLightUseOnColor",	false);
	pLamp->mbConnectionLightUseSpec		= apInstanceVars->GetVarBool ("ConnectionLightUseSpec",		false);
	pLamp->mbConnectionLightStartBlack	= apInstanceVars->GetVarBool ("ConnectionLightStartBlack",	false);
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// LAMP LIGHT CONNECTION
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

cLuxLampLightConnection::cLuxLampLightConnection(iLight *apLight)
{
	mpLight = apLight;
}

cLuxLampLightConnection::~cLuxLampLightConnection()
{
	tLuxLampLightConnection_LampListIt it = mlstLamps.begin();
	for (; it != mlstLamps.end(); ++it)
	{
		cLuxLampLightConnection_Lamp* pLampConnection = *it;
		cLuxProp_Lamp* pLamp = pLampConnection->mpLamp;

		for (size_t i = 0; i < pLamp->mvLightConnections.size(); ++i)
		{
			if (pLamp->mvLightConnections[i] == this)
				pLamp->mvLightConnections[i] = NULL;
		}
	}

	STLDeleteAll(mlstLamps);
}

//-----------------------------------------------------------------------

static void MaxOne(cColor& aColor)
{
	float fMax = aColor.r;

	if (aColor.g > fMax) fMax = aColor.g;
	if (aColor.b > fMax) fMax = aColor.b;

	if (fMax > 1.0f)
	{
		const float fScale = 1.0f / fMax;

		aColor.r *= fScale;
		aColor.g *= fScale;
		aColor.b *= fScale;
	}
}

void cLuxLampLightConnection::Update(float afTimeStep)
{
	bool bStartBlack = false;

	tLuxLampLightConnection_LampListIt itStart = mlstLamps.begin();
	for (; itStart != mlstLamps.end(); ++itStart)
	{
		cLuxLampLightConnection_Lamp* pLampConnection = *itStart;

		if (pLampConnection->mbStartBlack)
		{
			bStartBlack = true;
			break;
		}
	}

	cColor finalColor = bStartBlack
		? cColor(0, 0)
		: mpLight->GetDefaultDiffuseColor();

	tLuxLampLightConnection_LampListIt it = mlstLamps.begin();
	for (; it != mlstLamps.end(); ++it)
	{
		cLuxLampLightConnection_Lamp* pLampConnection = *it;
		cLuxProp_Lamp* pLamp = pLampConnection->mpLamp;
		if (pLamp->mvLights.empty()) continue;

		cColor lightColor = cColor(0, 0);
		int lLightCount = 0;

		if (pLampConnection->mbUseLightOnColor)
		{
			for (size_t i = 0; i < pLamp->mvLights.size(); ++i)
			{
				if (pLamp->mvLights[i] == NULL) continue;
				if (i >= pLamp->mvEffectLightData.size()) continue;

				cColor currentColor = pLamp->mvEffectLightData[i].mOnColor;
				MaxOne(currentColor);

				lightColor = lightColor + currentColor;
				++lLightCount;
			}
		}
		else
		{
			for (size_t i = 0; i < pLamp->mvLights.size(); ++i)
			{
				iLight* pLight = pLamp->mvLights[i];
				if (pLight == NULL) continue;

				cColor currentColor = pLight->GetDiffuseColor();
				MaxOne(currentColor);

				lightColor = lightColor + currentColor;
				++lLightCount;
			}
		}

		if (lLightCount <= 0) continue;

		lightColor = lightColor * (1.0f / (float)lLightCount);

		if (pLampConnection->mbUseLightSpec == false)
		{
			lightColor.a = 0;
		}

		finalColor = finalColor + lightColor * pLampConnection->mfAmount * pLamp->GetEffectsAlpha();
	}

	mpLight->SetDiffuseColor(finalColor);
}

//-----------------------------------------------------------------------

void cLuxLampLightConnection::AddLamp(cLuxProp_Lamp *apLamp, float afAmount, bool abUseOnColor, bool abUseSpec, bool abStartBlack)
{
	cLuxLampLightConnection_Lamp *pLampConnection = hplNew( cLuxLampLightConnection_Lamp, () );
	pLampConnection->mpLamp =apLamp;
	pLampConnection->mfAmount = afAmount;
	pLampConnection->mbUseLightOnColor = abUseOnColor;
	pLampConnection->mbUseLightSpec = abUseSpec;
	pLampConnection->mbStartBlack = abStartBlack;

	mlstLamps.push_back(pLampConnection);
}

//-----------------------------------------------------------------------

void cLuxLampLightConnection::RemoveLamp(cLuxProp_Lamp *apLamp)
{
	tLuxLampLightConnection_LampListIt it = mlstLamps.begin();
	for(; it != mlstLamps.end(); )
	{
		cLuxLampLightConnection_Lamp *pLampConnection = *it;
		if(pLampConnection->mpLamp == apLamp)
		{
			hplDelete(pLampConnection);
			it = mlstLamps.erase(it);
        }
		else
		{
			++it;
		}
	}
}

//-----------------------------------------------------------------------


//////////////////////////////////////////////////////////////////////////
// CONSTRUCTORS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

cLuxProp_Lamp::cLuxProp_Lamp(const tString& asName, int alID, cLuxMap* apMap) : iLuxProp(asName, alID, apMap, eLuxPropType_Lamp)
{
	mbLit = true;
	mvLightConnections.clear();
	mbSelfCastSetup = false;
	mbShadowPropertiesSetup = false;
	mbLightConnectionSetup = false;
	msShadowResolution = "Default";
	msShadowSoftness = "Default";
	mbCastsShadows = false;
}

//-----------------------------------------------------------------------

cLuxProp_Lamp::~cLuxProp_Lamp()
{
	for (size_t i = 0; i < mvLightConnections.size(); ++i)
	{
		if (mvLightConnections[i])
			mvLightConnections[i]->RemoveLamp(this);
	}

	mvLightConnections.clear();
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// PUBLIC METHODS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

bool cLuxProp_Lamp::CanInteract(iPhysicsBody *apBody)
{
	if(CanBeIgnitByPlayer() && mbLit==false) return true;
	if(!mlstInteractCallbacks.empty()) return true;
	
	return false;
}

//-----------------------------------------------------------------------

bool cLuxProp_Lamp::OnInteract(iPhysicsBody *apBody, const cVector3f &avPos)
{
	//////////////////////
	//Turn off
	if(mbLit)
	{
		//SetLit(false, true);
		//Nothing...
	}
	//////////////////////
	//Ignite
	else
	{
		/////////////////////
		// Check so has enough tinderboxes
		if(gpBase->mpPlayer->GetTinderboxes()<=0)
		{
			gpBase->mpMessageHandler->SetMessage(kTranslate("Game","NoMoreTinderboxes"), 0);
			return false;
		}

		/////////////////////
		// Add sanity
		gpBase->mpPlayer->GiveSanityBoost(eLuxPlayerSanityBoost_TinderboxUse);

		////////////////////
		// Negate tinderboxes
		gpBase->mpPlayer->AddTinderboxes(-1);
		
		gpBase->mpHelpFuncs->PlayGuiSoundData("ui_use_tinderbox", eSoundEntryType_Gui, true);

		/////////////////////
		// Impulse
		if (mfLitImpulse > 0.0f)
		{
			for (iPhysicsBody* pBody : mvBodies)
			{
				if (pBody->GetMass() <= 0.0f) continue;
				
				cVector2f vLampPos = cVector2f(pBody->GetWorldPosition().x, pBody->GetWorldPosition().z);
				cVector2f vPlayerPos = cVector2f(gpBase->mpPlayer->GetCharacterBody()->GetPosition().x, gpBase->mpPlayer->GetCharacterBody()->GetPosition().z);

				cVector2f vImpulseDir = vLampPos - vPlayerPos;

				if (vImpulseDir.Normalize() <= kEpsilonf) continue;

				pBody->AddImpulse(cVector3f(vImpulseDir.x * mfLitImpulse, 0, vImpulseDir.y * mfLitImpulse));
			}
		}

		const cVector3f vLightPos = GetWorldCenterPos();
		mpMap->BroadcastEnemyMessage(eLuxEnemyMessage_PlayerLight, true, vLightPos, 20.0f, 0.0f, false, vLightPos, mfEffectsOnTime, eLuxEnemyPlayerLightPhase_Start);

		SetLit(true, true);
		
		RunCallbackFunc("OnIgnite");
		mpMap->RunItemActionScript("tinderbox");

	}

	return true;
}

//-----------------------------------------------------------------------

void cLuxProp_Lamp::OnResetProperties()
{

}

//-----------------------------------------------------------------------

void cLuxProp_Lamp::OnSetupAfterLoad(cWorld *apWorld)
{
	
}

//-----------------------------------------------------------------------

void cLuxProp_Lamp::UpdatePropSpecific(float afTimeStep)
{
	////////////////////////////
	// Setup light connections
	if(mbLightConnectionSetup == false)
	{
		SetupLampLightConnection();
	}
	////////////////////////////
	// Setup shadow res and blur
	if (mbShadowPropertiesSetup == false)
	{
		SetupShadowProperties();
	}
	////////////////////////////
	// Exclude self from casting shadows
	if (mbSelfCastSetup == false && mpMeshEntity)
	{
		if (!mbCastsShadowByOwnLight)
		{
			for (iLight* pLight : mvLights)
			{
				if (pLight && pLight->GetLightType() == eLightType_Spot)
				{
					for (int i = 0; i < mpMeshEntity->GetSubMeshEntityNum(); ++i)
						pLight->AddShadowCasterExclusion(mpMeshEntity->GetSubMeshEntity(i));
				}
			}
		}
		mbSelfCastSetup = true;
	}
}

//-----------------------------------------------------------------------

void cLuxProp_Lamp::BeforePropDestruction()
{
}

//-----------------------------------------------------------------------

eLuxFocusCrosshair cLuxProp_Lamp::GetFocusCrosshair(iPhysicsBody *apBody, const cVector3f &avPos)
{
	if(mCustomFocusCrossHair != eLuxFocusCrosshair_Default && mbLit==true)
	{
		return mCustomFocusCrossHair;
	}

	if (CanInteract(apBody))
	{
		if (mCustomFocusCrossHair) return mCustomFocusCrossHair;
		return eLuxFocusCrosshair_Ignite;
	}

	return eLuxFocusCrosshair_Default;
}

tWString cLuxProp_Lamp::GetFocusText()
{
	if(CanInteract(GetMainBody()) && mbLit==false) 
	{
		return _W("x ") + cString::ToStringW(gpBase->mpPlayer->GetTinderboxes());
	}
	return _W("");
}

//-----------------------------------------------------------------------

void cLuxProp_Lamp::SetLit(bool abX, bool abUseEffects)
{
	if(mbLit == abX) return;

    mbLit =  abX;
	
	SetEffectsActive(mbLit, abUseEffects);
}

//-----------------------------------------------------------------------

void cLuxProp_Lamp::OnConnectionStateChange(iLuxEntity *apEntity, int alState)
{
	if(alState > 0)	SetLit(true, true);
	if(alState < 0)	SetLit(false, true);
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// PRIVATE METHODS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

void cLuxProp_Lamp::SetupLampLightConnection()
{
	for (size_t i = 0; i < mvConnectionLights.size(); ++i)
	{
		const tString& sConnectionLight = mvConnectionLights[i];
		if (sConnectionLight == "") continue;

		iLight* pConnectionLight = NULL;

		//Iterate all lights and get light with name and with NO parent (otherwise a light connected to an entity is gotten).
		cLightListIterator lightIt = mpWorld->GetLightIterator();
		while (lightIt.HasNext())
		{
			iLight* pLight = lightIt.Next();
			if (pLight->GetEntityParent() == NULL && pLight->GetName() == sConnectionLight)
			{
				pConnectionLight = pLight;
				break;
			}
		}
			
		if(pConnectionLight)
		{
			cLuxLampLightConnection* pConnection = mpMap->AddLampLightConnection(	this,pConnectionLight,
																					mfConnectionLightAmount,
																					mbConnectionLightUseOnColor,
																					mbConnectionLightUseSpec,
																					mbConnectionLightStartBlack);

			if (pConnection)
				mvLightConnections.push_back(pConnection);
		}
		else
		{
			Error("Light '%s' that is connected to lamp '%s' does not exist!\n", sConnectionLight.c_str(), msName.c_str());
		}
	}
	mbLightConnectionSetup = true;
}

//-----------------------------------------------------------------------

void cLuxProp_Lamp::SetupShadowProperties()
{
	eShadowMapResolution eRes =			eShadowMapResolution_LastEnum;
	if (msShadowResolution == "Ultra")	eRes = eShadowMapResolution_Ultra;
	if (msShadowResolution == "High")	eRes = eShadowMapResolution_High;
	if (msShadowResolution == "Medium")	eRes = eShadowMapResolution_Medium;
	if (msShadowResolution == "Low")	eRes = eShadowMapResolution_Low;

	eShadowMapBlurAmount eSoftness =	eShadowMapBlurAmount_LastEnum;
	if (msShadowSoftness == "Ultra")	eSoftness = eShadowMapBlurAmount_Ultra;
	if (msShadowSoftness == "High")		eSoftness = eShadowMapBlurAmount_High;
	if (msShadowSoftness == "Medium")	eSoftness = eShadowMapBlurAmount_Medium;
	if (msShadowSoftness == "Low")		eSoftness = eShadowMapBlurAmount_Low;
	if (msShadowSoftness == "None")		eSoftness = eShadowMapBlurAmount_None;

	for (iLight* pLight : mvLights) 
	{
		////////////////////////////
		// Shadow res and blur
		if (!pLight) continue;
		if (pLight->GetLightType() != eLightType_Spot) continue;

		pLight->SetCastShadows(mbCastsShadows);

		if(eRes != eShadowMapResolution_LastEnum)
		pLight->SetShadowMapResolution(eRes);

		if (eSoftness != eShadowMapBlurAmount_LastEnum)
		pLight->SetShadowMapBlurAmount(eSoftness);
	}

	mbShadowPropertiesSetup = true;
}

//-----------------------------------------------------------------------

bool cLuxProp_Lamp::CanBeIgnitByPlayer()
{
	if(mbLit || mbCanBeLitByPlayer==false) return false;
	return true;
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// SAVE DATA STUFF
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

kBeginSerialize(cLuxProp_Lamp_SaveData, iLuxProp_SaveData)
kSerializeVar(mbLit,						eSerializeType_Bool)
kSerializeVar(mbLightConnectionSetup,		eSerializeType_Bool)

kSerializeVar(mbCastsShadows,				eSerializeType_Bool)
kSerializeVar(msShadowResolution,			eSerializeType_String)
kSerializeVar(msShadowSoftness,				eSerializeType_String)
kSerializeVar(mbShadowPropertiesSetup,		eSerializeType_Bool)

kSerializeVar(msConnectionLights,			eSerializeType_String)
kSerializeVar(mfConnectionLightAmount,		eSerializeType_Float32)
kSerializeVar(mbConnectionLightUseOnColor,	eSerializeType_Bool)
kSerializeVar(mbConnectionLightUseSpec,		eSerializeType_Bool)
kSerializeVar(mbConnectionLightStartBlack,		eSerializeType_Bool)
kEndSerialize()

//-----------------------------------------------------------------------

iLuxEntity_SaveData* cLuxProp_Lamp::CreateSaveData()
{
	return hplNew(cLuxProp_Lamp_SaveData, ());
}

//-----------------------------------------------------------------------

void cLuxProp_Lamp::SaveToSaveData(iLuxEntity_SaveData* apSaveData)
{
	//////////////////
	//Init
	super_class::SaveToSaveData(apSaveData);
	cLuxProp_Lamp_SaveData *pData = static_cast<cLuxProp_Lamp_SaveData*>(apSaveData);

	//////////////////
	//Set variables
	kCopyToVar(pData,mbLit);
	kCopyToVar(pData,mbShadowPropertiesSetup);
	kCopyToVar(pData,mbCastsShadows);
	kCopyToVar(pData,msShadowResolution);
	kCopyToVar(pData,msShadowSoftness);
	kCopyToVar(pData,mbLightConnectionSetup);
	kCopyToVar(pData,msConnectionLights);
	kCopyToVar(pData,mfConnectionLightAmount);
	kCopyToVar(pData,mbConnectionLightUseOnColor);
	kCopyToVar(pData,mbConnectionLightUseSpec);
	kCopyToVar(pData, mbConnectionLightStartBlack);
}

//-----------------------------------------------------------------------

void cLuxProp_Lamp::LoadFromSaveData(iLuxEntity_SaveData* apSaveData)
{
	//////////////////
	//Init
	super_class::LoadFromSaveData(apSaveData);
	cLuxProp_Lamp_SaveData *pData = static_cast<cLuxProp_Lamp_SaveData*>(apSaveData);
	
	//////////////////
	//Set variables
	kCopyFromVar(pData,	mbLit);
	//kCopyFromVar(pData, mbShadowPropertiesSetup);
	mbShadowPropertiesSetup = false;
	kCopyFromVar(pData, mbCastsShadows);
	kCopyFromVar(pData, msShadowResolution);
	kCopyFromVar(pData, msShadowSoftness);
	kCopyFromVar(pData, mbLightConnectionSetup);

	kCopyFromVar(pData, msConnectionLights);
	
	mvConnectionLights.clear();
	cString::GetStringVec(msConnectionLights, mvConnectionLights);

	kCopyFromVar(pData, mfConnectionLightAmount);
	kCopyFromVar(pData, mbConnectionLightUseOnColor);
	kCopyFromVar(pData, mbConnectionLightUseSpec);
	kCopyFromVar(pData, mbConnectionLightStartBlack);
}

//-----------------------------------------------------------------------

void cLuxProp_Lamp::SetupSaveData(iLuxEntity_SaveData *apSaveData)
{
	super_class::SetupSaveData(apSaveData);

	SetupLampLightConnection();
}

//-----------------------------------------------------------------------
