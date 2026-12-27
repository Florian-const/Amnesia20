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

#include "LuxMap.h"

#include "LuxConfigHandler.h"

#include "LuxEntity.h"
#include "LuxAreaNodes.h"

#include "LuxPlayer.h"
#include "LuxPlayerState.h"
#include "LuxDebugHandler.h"
#include "LuxCompletionCountHandler.h"
#include "LuxMusicHandler.h"
#include "LuxProgressLogHandler.h"
#include "LuxEffectHandler.h"
#include "LuxMapHandler.h"

#include "LuxEnemy.h"
#include "LuxEnemyPathfinder.h"

#include "LuxProp_SwingDoor.h"
#include "LuxProp_Item.h"
#include "LuxProp_Lamp.h"
#include "LuxArea_Sticky.h"
#include "LuxArea_Reverb.h"

#include <sstream>
#include <algorithm>

//////////////////////////////////////////////////////////////////////////
// DISSOLVE ENTITIES
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

cLuxDissolveEntity::cLuxDissolveEntity(cLuxMap *apMap)
{
	mpMap = apMap;
}

cLuxDissolveEntity::~cLuxDissolveEntity()
{
	mpMap->mpWorld->DestroyMeshEntity(mpEntity);	
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// CONSTRUCTORS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

cLuxMap::cLuxMap(const tString& asName)
{
	mpEngine = gpBase->mpEngine;

	msName = asName;

	mpLatestAddedEntity = NULL;

	mpScript = NULL;
	mbOnUpdateScript = false;
	msScriptFileFullPath = _W("");
	
	ClearScriptError();

	msLanternLitCallback = "";

	mlNumberOfQuests = 0;
	mlTotalCompletionAmount = 0;
	mlCurrentCompletionAmount = 0;

	mbUpdatingTimers = false;

	mbDeletingAllWorldEntities = false;

	mbCommentaryIconsActive = false;

	mbItemRandomizationPending = false;
	mbItemRandomizationDone = false;
}

//-----------------------------------------------------------------------

cLuxMap::~cLuxMap()
{
	STLDeleteAll(mlstTimers);
	
	STLDeleteAll(mlstLampLightConnections);

	mbDeletingAllWorldEntities = true;
	STLDeleteAll(mlstEntities);
	mbDeletingAllWorldEntities = false;
	

	STLMapDeleteAll(m_mapPlayerStartNodes);
	STLMapDeleteAll(m_mapPosNodes);
	STLMapDeleteAll(m_mapItemNodes);
	STLDeleteAll(mlstUseItemCallbacks);
	STLDeleteAll(mlstDissolveEntities);

	mpEngine->GetScene()->DestroyWorld(mpWorld);	

	if(mpScript)
		mpEngine->GetResources()->GetScriptManager()->Destroy(mpScript);
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// PUBLIC METHODS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

bool cLuxMap::LoadFromFile(const tString & asFile, bool abLoadEntities)
{
	msFileName = asFile;

	gpBase->mpCurrentMapLoading = this;	

	tWorldLoadFlag lFlags =0;
	//if(abLoadEntities==false) lFlags |= eWorldLoadFlag_NoGameEntities;
	if(abLoadEntities==false) lFlags |= eWorldLoadFlag_NoDynamicGameEntities;
	if(gpBase->mpConfigHandler->mbFastPhysicsLoad) lFlags |= eWorldLoadFlag_FastPhysicsLoad;
	if(gpBase->mpConfigHandler->mbFastStaticLoad) lFlags |= eWorldLoadFlag_FastStaticLoad;
	if(gpBase->mpConfigHandler->mbFastEntityLoad) lFlags |= eWorldLoadFlag_FastEntityLoad;

	//Script file
	bool bScriptExists = false;
	tString sScriptFile = cString::SetFileExt(asFile,"hps");
	msScriptFileFullPath = gpBase->mpEngine->GetResources()->GetFileSearcher()->GetFilePath(sScriptFile);
	if(msScriptFileFullPath !=_W(""))
	{
		bScriptExists = true;
	}
	else if(cResources::GetCreateAndLoadCompressedMaps())
	{
		sScriptFile = cString::SetFileExt(asFile,"chps");
		if(gpBase->mpEngine->GetResources()->GetFileSearcher()->GetFilePath(sScriptFile)!=_W("")) 
		{
			bScriptExists = true;
		}
	}
	
	if(bScriptExists)
	{
		tString sCompileMessages = "";
		mpScript = mpEngine->GetResources()->GetScriptManager()->CreateScript(sScriptFile, &sCompileMessages);
		if(mpScript==NULL)
		{
			if(gpBase->mbDeveloperMode || gpBase->mpConfigHandler->mbLoadDebugMenu)
			{
				mbScriptCompileFailed = true;
				msScriptErrorMessage = sCompileMessages;
			}
			else
			{
				tStringVec sMessRows;
				tString sSepp = "\n";
				cString::GetStringVec(sCompileMessages, sMessRows, &sSepp);

				tString sErrorMess = "";
				for (size_t i = 0; i < sMessRows.size(); ++i)
				{
					if (cString::GetFirstStringPos(sMessRows[i], "ERR") >= 0)
					{
						sErrorMess += " " + sMessRows[i] + "\n";
					}
				}

				FatalError("Could not load script file '%s'!\n%s", sScriptFile.c_str(), sErrorMess.c_str());
			}
		}
	}
	else
	{
		Error("Script file %s does not exist!\n", sScriptFile.c_str());
	}

	//Load the world
	mpWorld = mpEngine->GetScene()->LoadWorld(asFile,lFlags);
	if(mpWorld==NULL)
	{
		FatalError("Could not load world file '%s'\n", asFile.c_str());
	}

	mpPhysicsWorld = mpWorld->GetPhysicsWorld();

	mpWorld->SetParticleCollisionsEnabled(gpBase->mpConfigHandler->mbParticleCollisions);

	if(abLoadEntities) AfterWorldLoadEntitySetup();

	gpBase->mpCurrentMapLoading = NULL;

	return true;
}

//-----------------------------------------------------------------------

void cLuxMap::AfterWorldLoadEntitySetup()
{
	//Extra setup for entities
	tLuxEntityListIt entityIt = mlstEntities.begin();
	for(; entityIt != mlstEntities.end(); ++entityIt)
	{
		iLuxEntity *pEntity = *entityIt;

		pEntity->AfterWorldLoad();
	}
}

//-----------------------------------------------------------------------

void cLuxMap::OnEnter(bool abRunScript, bool abFirstTime)
{
	////////////////
	//Sound
	gpBase->mpMapHandler->ReloadEnemyHearableSounds();
	mpEngine->GetSound()->GetSoundHandler()->SetAuxSlot(gpBase->mlReverbSizeSlot[eLuxReverbSize_None]);
	mReverbSize = eLuxReverbSize_None;

	///////////////
	//On world load for all entities
	tLuxEntityListIt entityIt = mlstEntities.begin();
	for(; entityIt != mlstEntities.end(); ++entityIt)
	{
		iLuxEntity *pEntity = *entityIt;

		pEntity->OnMapEnter();
	}

	///////////////
	//Scripts
	mbOnUpdateScript = true;

	///////////////
	// Item randomization
	if (abFirstTime)
	{
		RunItemRandomization();
	}

	if(abRunScript)
	{
		///////////////
		//Run script
		if(mpScript) 
		{
			if(abFirstTime)
			{
				mpScript->Run("OnStart()");
				CalculateTotalCompletionAmount();
			}

			mpScript->Run("OnEnter()");
		}
	}
}

//-----------------------------------------------------------------------

void cLuxMap::OnLeave(bool abRunScript)
{
	mpEngine->GetResources()->GetSoundManager()->ClearPreloadedStreams();

	/////////////////////
	//Sound
	gpBase->mpMapHandler->ReloadEnemyHearableSounds();
	mpEngine->GetSound()->GetSoundHandler()->SetAuxSlot(gpBase->mlReverbSizeSlot[eLuxReverbSize_None]);
	mReverbSize = eLuxReverbSize_None;

	/////////////////////
	//Scripts
	if(abRunScript)
	{
		if(mpScript) mpScript->Run("OnLeave()");
	}
}

//-----------------------------------------------------------------------

void cLuxMap::Update(float afTimeStep)
{
	mfT += afTimeStep;

	UpdateCheckCommentaryIconActive(afTimeStep);
    UpdateDissolveEntities(afTimeStep);
	UpdateTimers(afTimeStep);
	RunUpdateScript(afTimeStep);

	UpdateToBeDesotroyedEntities(true);

	////////////////////////////////////
	// Iterate entities
	tLuxEntityListIt entityIt = mlstEntities.begin();
	for(; entityIt != mlstEntities.end(); ++entityIt)
	{
		iLuxEntity *pEntity = *entityIt;

        if(pEntity->IsActive()) 
			pEntity->UpdateLogic(afTimeStep);
	}

	UpdateToBeDesotroyedEntities(true);

	const float fUpdate = 1.f / 60.f;
	if (mfT < fUpdate) return;
	mfT -= fUpdate;

	UpdateLampLightConnections(afTimeStep);
	UpdateCheckReverbAreas(afTimeStep);
}

//-----------------------------------------------------------------------

void cLuxMap::RunUpdateScript(float afTimeStep)
{
	if (mpScript == NULL) return;
	if (!mbOnUpdateScript) return;
	if (this != gpBase->mpMapHandler->GetCurrentMap()) return;

	mpScript->RunFuncFloat("OnUpdate", afTimeStep);
}

//-----------------------------------------------------------------------

void cLuxMap::RunItemActionScript(const tString& asItemName)
{
	static const tString sFunc = "OnItemAction";

	for (tLuxUseItemCallbackListIt it = mlstUseItemCallbacks.begin();
		it != mlstUseItemCallbacks.end(); ++it)
	{
		cLuxUseItemCallback* pCallback = *it;
		if (pCallback && pCallback->msFunction == sFunc)
			return;
	}

	RunScript(sFunc + "(\"" + asItemName + "\")");
}

//-----------------------------------------------------------------------

void cLuxMap::RunScript(const tString& asCommand)
{
	if(mpScript==NULL) return;
	if(this != gpBase->mpMapHandler->GetCurrentMap()) return;

    mpScript->Run(asCommand);
}

bool cLuxMap::RecompileScript(tString *apOutput)
{
	if(mpScript)
		mpEngine->GetResources()->GetScriptManager()->Destroy(mpScript);
	mpScript = NULL;

	tString sScriptFile = cString::SetFileExt(msFileName,"hps");
	msScriptFileFullPath = gpBase->mpEngine->GetResources()->GetFileSearcher()->GetFilePath(sScriptFile);
	if(msScriptFileFullPath !=_W(""))
	{
		mpScript = mpEngine->GetResources()->GetScriptManager()->CreateScript(sScriptFile, apOutput);
		
		return mpScript != NULL;
	}
	else
	{
		Error("Script file %s does not exist!\n", sScriptFile.c_str());
		return true;
	}
}

//-----------------------------------------------------------------------

void cLuxMap::OnRenderSolid(cRendererCallbackFunctions* apFunctions)
{
	if(gpBase->mpDebugHandler->GetShowEntityInfo()==false) return;

	tLuxEntityListIt entityIt = mlstEntities.begin();
	for(; entityIt != mlstEntities.end(); ++entityIt)
	{
		iLuxEntity *pEntity = *entityIt;

		if(pEntity->IsActive()) 
			pEntity->OnRenderSolid(apFunctions);
	}
}

//-----------------------------------------------------------------------

void cLuxMap::PlacePlayerAtStartPos(const tString& asPosName)
{
	cLuxNode_PlayerStart* pNode = NULL;
	
	if(asPosName != "")
		pNode = GetPlayerStart(asPosName);

	if(pNode == NULL)
		pNode = GetFirstPlayerStart();

	if(pNode)
		gpBase->mpPlayer->PlaceAtStartNode(pNode);
}

//-----------------------------------------------------------------------

void cLuxMap::SetCheckPoint(const tString& asName, const tString& asStartPos, const tString& asCallback)
{
	if(msCheckPointName == asName) return;

	msCheckPointName = asName;
	msCheckPointStartPos = asStartPos;
	msCheckPointCallback = asCallback;
	mlCheckPointCount =0;

	////////////////////////////////////
	// Get the highest prio looping music playing
	msCheckPointMusic = "";
	for(int i= gpBase->mpMusicHandler->GetMaxPrio();i>=0; --i)
	{
		cLuxMusic *pMusic = gpBase->mpMusicHandler->GetMusic(i);
		if(pMusic->msFile != "" && pMusic->mbLoop && pMusic->mbSpecialEffect==false)
		{
			msCheckPointMusic = pMusic->msFile;
			mlCheckPointMusicPrio = i;
			mbCheckPointMusicResume = pMusic->mbResume;
			mfCheckPointMusicVolume = pMusic->mfVolume;
			break;
		}
	}
	
	gpBase->mpDebugHandler->AddMessage(	_W("Setting check point ") + cString::To16Char(msCheckPointName) +
										(msCheckPointMusic.empty() ? _W(".") : 
										_W(" Music: '") + cString::To16Char(msCheckPointMusic) + _W("'")),
										false);
}

//-----------------------------------------------------------------------


void cLuxMap::LoadCheckPoint()
{
	gpBase->mpDebugHandler->AddMessage(_W("Loading check point ") + cString::To16Char(msCheckPointName) +_W(" Count: ") + cString::ToStringW(mlCheckPointCount), false);
	gpBase->mpProgressLogHandler->AddLog(eLuxProgressLogLevel_High, "Loading checkpoint "+msCheckPointName+" count: "+cString::ToString(mlCheckPointCount));

	//////////////////////////////
	// Place player
	PlacePlayerAtStartPos(msCheckPointStartPos);

	//////////////////////////////
	// Enemies
	tLuxEnemyListIt it = mlstEnemies.begin(); 
	for(; it != mlstEnemies.end(); ++it)
	{
		iLuxEnemy *pEnemy = *it;
		pEnemy->SetActive(false);
		pEnemy->ResetProperties();
	}

	//////////////////////////////
	// Player
	gpBase->mpPlayer->ClearTerrorEnemies();

	//////////////////////////////
	// Effects
    gpBase->mpEffectHandler->GetFade()->FadeIn(0.2f);
    
	//////////////////////////////
	// Music
	gpBase->mpMusicHandler->Reset();
	if(msCheckPointMusic != "")
		gpBase->mpMusicHandler->Play(msCheckPointMusic, true, mfCheckPointMusicVolume, 1, mlCheckPointMusicPrio,mbCheckPointMusicResume, false);


	//////////////////////////////
	// Run script (last thing done!)
	RunScript(msCheckPointCallback + "(\""+ msCheckPointName + "\", "+cString::ToString(mlCheckPointCount)+")"  );
	
	mlCheckPointCount++;
}

//-----------------------------------------------------------------------

void cLuxMap::CreateEntity(const tString& asName, const tString& asFile, const cMatrixf& a_mtxTransform,const cVector3f& avScale)
{
	//Only set var if not already set!
	bool bSetCurrentMapLoading = gpBase->mpCurrentMapLoading==NULL;
	
	if(bSetCurrentMapLoading)	gpBase->mpCurrentMapLoading = this;

	mpWorld->CreateEntity(asName, a_mtxTransform, asFile,GetFreeEntityID() , true, avScale);

	if(bSetCurrentMapLoading)	gpBase->mpCurrentMapLoading = NULL;
}

//-----------------------------------------------------------------------

void cLuxMap::ClearScriptError()
{
	mbScriptCompileFailed = false;
	msScriptErrorMessage.clear();
}

//-----------------------------------------------------------------------

void cLuxMap::DestroyAllEntities()
{
	STLDeleteAll(mlstTimers);

	STLDeleteAll(mlstLampLightConnections);//Since these depend on entities, destroy...

	mbDeletingAllWorldEntities = true;
	STLDeleteAll(mlstEntities);
	mbDeletingAllWorldEntities = false;
	
	m_mapEntitiesByID.clear();
	m_mapEntitiesByName.clear();
	mlstToBeDestroyedEntities.clear();
	mpLatestAddedEntity = NULL;
	mlstEnemies.clear();
	mlstStickyAreas.clear();

	mbCommentaryIconsActive = false;//Can reset this since all commentary icons are destroyed
}

//-----------------------------------------------------------------------

void cLuxMap::AddEntity(iLuxEntity *apEntity)
{
	m_mapEntitiesByName.insert(tLuxEntityNameMap::value_type(cString::ToLowerCase(apEntity->GetName()), apEntity));
	m_mapEntitiesByID.insert(tLuxEntityIDMap::value_type(apEntity->GetID(), apEntity));
	mlstEntities.push_back(apEntity);

	mpLatestAddedEntity = apEntity;

	if(apEntity->GetEntityType() == eLuxEntityType_Enemy)
	{
		iLuxEnemy *pEnemy = static_cast<iLuxEnemy*>(apEntity);
		mlstEnemies.push_back(pEnemy);
	}
	else if(apEntity->GetEntityType() == eLuxEntityType_Area)
	{
		iLuxArea *pArea = static_cast<iLuxArea*>(apEntity);
		eLuxAreaType areaType = pArea->GetAreaType();

		switch (areaType)
		{
		case eLuxAreaType_Sticky: 
			mlstStickyAreas.push_back(static_cast<cLuxArea_Sticky*>(pArea));
			break;
		case eLuxAreaType_Reverb:
			mlstReverbAreas.push_back(static_cast<cLuxArea_Reverb*>(pArea));
			break;
		}
	}
}

void cLuxMap::DestroyEntity(iLuxEntity *apEntity)
{
	if(mbDeletingAllWorldEntities) Warning("Trying to delete entity '%s' when Map is destroying all entities!\n", apEntity->GetName().c_str());

	if(apEntity->GetDestroyMe()) return;

	apEntity->DestroyMe();
    mlstToBeDestroyedEntities.push_back(apEntity);
}

//-----------------------------------------------------------------------

iLuxEntity *cLuxMap::GetEntityByName(const tString& asName, eLuxEntityType aType, int alSubType)
{
	tLuxEntityNameMapIt it = m_mapEntitiesByName.find(cString::ToLowerCase(asName));
	if(it == m_mapEntitiesByName.end()) return NULL;

	iLuxEntity *pEntity = it->second;
	if(LuxIsCorrectType(pEntity, aType, alSubType)== false) return NULL;

	return pEntity;
}

iLuxEntity *cLuxMap::GetEntityByID(int alID, eLuxEntityType aType, int alSubType)
{
	tLuxEntityIDMapIt it = m_mapEntitiesByID.find(alID);
	if(it == m_mapEntitiesByID.end()) return NULL;

	iLuxEntity *pEntity = it->second;

	if(LuxIsCorrectType(pEntity, aType, alSubType)== false) return NULL;

	return pEntity;
}

//-----------------------------------------------------------------------

int cLuxMap::GetEntityCountFromFile(const tString& asFile, bool abCheckActive)
{
	int lCount = 0;

	tString sSearchedFile = cString::GetFileName(asFile);
	sSearchedFile = cString::SetFileExt(sSearchedFile, "");
	sSearchedFile = cString::ToLowerCase(sSearchedFile);
	sSearchedFile = cString::RemoveSlashAtEnd(sSearchedFile);

	tLuxEntityListIt entityIt = mlstEntities.begin();
	for (; entityIt != mlstEntities.end(); ++entityIt)
	{
		iLuxEntity* pEntity = *entityIt;
		if (!pEntity || !pEntity->GetMeshEntity())
			continue;

		tString sEntFile = cString::GetFileName(pEntity->GetMeshEntity()->GetSourceFile());
		sEntFile = cString::SetFileExt(sEntFile, "");
		sEntFile = cString::ToLowerCase(sEntFile);
		sEntFile = cString::RemoveSlashAtEnd(sEntFile);

		if (sEntFile != sSearchedFile) continue;

		if (abCheckActive && !pEntity->IsActive()) continue;

		++lCount;
	}

	return lCount;
}

//-----------------------------------------------------------------------

bool cLuxMap::EntityExists(iLuxEntity *apEntity)
{
	tLuxEntityListIt entityIt = mlstEntities.begin();
	for(; entityIt != mlstEntities.end(); ++entityIt)
	{
		iLuxEntity *pEntity = *entityIt;
		if(pEntity == apEntity) return true; 
	}

	return false;
}

//-----------------------------------------------------------------------

cLuxEntityIterator cLuxMap::GetEntityIterator()
{
	return cLuxEntityIterator(&mlstEntities);
}

//-----------------------------------------------------------------------

cLuxEnemyIterator cLuxMap::GetEnemyIterator()
{
	return cLuxEnemyIterator(&mlstEnemies);
}

//-----------------------------------------------------------------------

void cLuxMap::BroadcastEnemyMessage(eLuxEnemyMessage aType, bool abHasPosition, const cVector3f& avPos, float afRadius,
									float afTime, bool abLocalScope, const cVector3f& avX,float afX, int alX)
{
	tLuxEnemyListIt it = mlstEnemies.begin();
	for(; it != mlstEnemies.end(); ++it)
	{
		iLuxEnemy *pEnemy = *it;
		if(pEnemy->IsActive()==false) continue;

		////////////////////////////////
		// Check if the enemy is in range
		if(abHasPosition)
		{
			cBoundingVolume *pBv = pEnemy->GetCharacterBody()->GetCurrentBody()->GetBoundingVolume();
			if(cMath::CheckSphereIntersection(avPos, afRadius, pBv->GetWorldCenter(), pBv->GetRadius())==false)
			{
				continue;
			}
		}

		////////////////////////////////
		// Send message
        pEnemy->SendMessage(aType, afTime,abLocalScope,avX, afX, alX);
	}
}

//-----------------------------------------------------------------------

void cLuxMap::BroadcastEnemySoundMessage(const cVector3f& avPos, float afVolume ,float afMinDist, float afMaxDist, int alSoundIndex)
{
	const float fDistanceMul = gpBase->GetDifficulty() == eLuxDifficultyLevel_Hard ? 0.75f : 1.0f;
	const float fRange = afMaxDist / fDistanceMul;
	cLuxEnemyIterator it =GetEnemyIterator();
	while(it.HasNext())
	{
		iLuxEnemy *pEnemy = it.Next();
		if(pEnemy->IsActive()==false) continue;

		iPhysicsBody* pBody = pEnemy->GetCharacterBody()->GetCurrentBody();
		cBoundingVolume* pBv = pBody->GetBoundingVolume();
		const cVector3f& vCenter = pBv->GetWorldCenter();

		/////////////////////////
		// Check intersection
		if (cMath::CheckSphereIntersection(avPos, fRange, vCenter, pBv->GetRadius()) == false)
		{
			continue;
		}

		iCollideShape* pCharShape = pBody->GetShape();
		float fRadius = pCharShape->GetRadius() + 0.1f;
		float fHalfHeight = pCharShape->GetHeight() * 0.5f + 0.1f;
		cVector3f vDelta = avPos - vCenter;

		/////////////////////////
		// Check if not too close
		if ((vDelta.x * vDelta.x + vDelta.z * vDelta.z <= fRadius * fRadius) && cMath::Abs(vDelta.y) <= fHalfHeight)
		{
			continue;
		}

		/////////////////////////
		// Calculate volume
		float fDistance = cMath::Vector3Dist(vCenter, avPos) * fDistanceMul;
		float fHearVolume = 1.0f - cMath::Clamp( (fDistance - afMinDist)/(afMaxDist - afMinDist), 0.0f ,1.0f);
		fHearVolume *= afVolume;

		/////////////////////////
		// Send message
		pEnemy->SendMessage(eLuxEnemyMessage_SoundHeard, 0, false, avPos, fHearVolume, alSoundIndex);
	}
}

//-----------------------------------------------------------------------

int cLuxMap::GetInRangeEnemyNum()
{
	int lNum =0;
	cLuxEnemyIterator it =GetEnemyIterator();
	while(it.HasNext())
	{
		iLuxEnemy *pEnemy = it.Next();
		if(pEnemy->IsActive()==false) continue;
		if(pEnemy->GetPlayerInRange()==false) continue;
		
		++lNum;
	}

	return lNum;
}

//-----------------------------------------------------------------------

bool cLuxMap::AINodeIsUsedAsGoal(cAINode *apNode)
{
	cLuxEnemyIterator it =GetEnemyIterator();
	while(it.HasNext())
	{
		iLuxEnemy *pEnemy = it.Next();

		tAINodeList *pNodeList = pEnemy->GetPathFinder()->GetNodeList();
		if(pNodeList->empty()) continue;

		if(pNodeList->front() == apNode) return true;
	}
	return false;
}

//-----------------------------------------------------------------------

cVector3f cLuxMap::GetDoorOpenDirection(int alId)
{
	iLuxEntity* pEntity = GetEntityByID(alId);
	if (pEntity == NULL) return cVector3f(-1);
	if (pEntity->GetEntityType() != eLuxEntityType_Prop) return cVector3f(-1);

	iLuxProp* pProp = static_cast<iLuxProp*>(pEntity);
	if (pProp->GetPropType() != eLuxPropType_SwingDoor) return cVector3f(-1);

	cLuxProp_SwingDoor* pDoor = static_cast<cLuxProp_SwingDoor*>(pProp);
	return pDoor->GetDoorOpenDirection();
}

bool cLuxMap::DoorIsBroken(int alID)
{
	iLuxEntity *pEntity = GetEntityByID(alID);
	if(pEntity==NULL) return false;
	if(pEntity->GetEntityType() != eLuxEntityType_Prop) return false;

	iLuxProp *pProp = static_cast<iLuxProp*>(pEntity);
	if(pProp->GetPropType() != eLuxPropType_SwingDoor) return false;

    cLuxProp_SwingDoor *pDoor = static_cast<cLuxProp_SwingDoor*>(pProp);
	return pDoor->IsBroken();
}

bool cLuxMap::DoorIsBreakable(int alID)
{
	iLuxEntity* pEntity = GetEntityByID(alID);
	if (pEntity == NULL) return false;
	if (pEntity->GetEntityType() != eLuxEntityType_Prop) return false;

	iLuxProp* pProp = static_cast<iLuxProp*>(pEntity);
	if (pProp->GetPropType() != eLuxPropType_SwingDoor) return false;

	cLuxProp_SwingDoor* pDoor = static_cast<cLuxProp_SwingDoor*>(pProp);
	return !pDoor->GetDisableBreakable();
}

bool cLuxMap::DoorIsLocked(int alID)
{
	iLuxEntity* pEntity = GetEntityByID(alID);
	if (pEntity == NULL) return false;
	if (pEntity->GetEntityType() != eLuxEntityType_Prop) return false;

	iLuxProp* pProp = static_cast<iLuxProp*>(pEntity);
	if (pProp->GetPropType() != eLuxPropType_SwingDoor) return false;

	cLuxProp_SwingDoor* pDoor = static_cast<cLuxProp_SwingDoor*>(pProp);
	return pDoor->GetLocked();
}

bool cLuxMap::DoorIsClosed(int alID)
{
	iLuxEntity *pEntity = GetEntityByID(alID);
	if(pEntity==NULL) return false;
	if(pEntity->GetEntityType() != eLuxEntityType_Prop) return false;

	iLuxProp *pProp = static_cast<iLuxProp*>(pEntity);
	if(pProp->GetPropType() != eLuxPropType_SwingDoor) return false;

	cLuxProp_SwingDoor *pDoor = static_cast<cLuxProp_SwingDoor*>(pProp);
	return pDoor->GetClosed();	
}

void cLuxMap::SetDoorClosed(int alID, bool abClosed)
{
	iLuxEntity* pEntity = GetEntityByID(alID);
	if (pEntity == NULL) return;
	if (pEntity->GetEntityType() != eLuxEntityType_Prop) return;

	iLuxProp* pProp = static_cast<iLuxProp*>(pEntity);
	if (pProp->GetPropType() != eLuxPropType_SwingDoor) return;

	cLuxProp_SwingDoor* pDoor = static_cast<cLuxProp_SwingDoor*>(pProp);
	pDoor->SetDisableAutoClose(!abClosed);
	pDoor->SetClosed(abClosed, false);
}

int cLuxMap::GetDoorState(int alID)
{
	iLuxEntity *pEntity = GetEntityByID(alID);
	if(pEntity==NULL) return false;
	if(pEntity->GetEntityType() != eLuxEntityType_Prop) return false;

	iLuxProp *pProp = static_cast<iLuxProp*>(pEntity);
	if(pProp->GetPropType() != eLuxPropType_SwingDoor) return false;

	cLuxProp_SwingDoor *pDoor = static_cast<cLuxProp_SwingDoor*>(pProp);
	return pDoor->GetDoorState();
}

float cLuxMap::GetDoorOpenAmount(int alID)
{
	iLuxEntity* pEntity = GetEntityByID(alID);
	if (pEntity == NULL) return 0.0f;
	if (pEntity->GetEntityType() != eLuxEntityType_Prop) return 0.0f;

	iLuxProp* pProp = static_cast<iLuxProp*>(pEntity);
	if (pProp->GetPropType() != eLuxPropType_SwingDoor) return 0.0f;

	cLuxProp_SwingDoor* pDoor = static_cast<cLuxProp_SwingDoor*>(pProp);
	return pDoor->GetOpenAmount();
}

//-----------------------------------------------------------------------

bool cLuxMap::BodyIsInDetachableStickyArea(iPhysicsBody* apBody)
{
	for(tLuxArea_StickyListIt it = mlstStickyAreas.begin(); it != mlstStickyAreas.end(); ++it)
	{
		cLuxArea_Sticky *pStickyArea = *it;

		if(pStickyArea->GetAttachedBody() == apBody)
		{
			return pStickyArea->CanDetach();
		}
	}
	return false;
}

//-----------------------------------------------------------------------

bool cLuxMap::DetachBodyFromStickyArea(iPhysicsBody* apBody)
{
	for(tLuxArea_StickyListIt it = mlstStickyAreas.begin(); it != mlstStickyAreas.end(); ++it)
	{
		cLuxArea_Sticky *pStickyArea = *it;
		if(pStickyArea->GetAttachedBody() == apBody)
		{
			if(pStickyArea->CanDetach())
			{
				pStickyArea->DetachBody();
				return true;
			}
			else
			{
				return false;
			}
		}
	}
	return false;
}

//-----------------------------------------------------------------------

void cLuxMap::DestroyAllRopes()
{
	/////////////////////////////
	//Put all ropes in temporary list
	tRopeEntityList lstRopes; 
	cRopeEntityIterator ropeIt = mpWorld->GetRopeEntityIterator();
	while(ropeIt.HasNext())
	{
		lstRopes.push_back(ropeIt.Next());
	}

	/////////////////////////////
	//Destroy ropes in list
	for(tRopeEntityListIt it = lstRopes.begin(); it != lstRopes.end(); ++it)
	{
		cRopeEntity *pRope = *it;

        mpWorld->DestroyRopeEntity(pRope);
		mpPhysicsWorld->DestroyRope(pRope->GetPhysicsRope());
	}
}

//-----------------------------------------------------------------------

iPhysicsBody* cLuxMap::GetBodyFromEntityBodyIdPair(const cLuxIdPair &aIdPair)
{
	iLuxEntity *pEntity = GetEntityByID(aIdPair.mlParentId);
	if(pEntity==NULL) return NULL;

	if(pEntity->GetEntityType() == eLuxEntityType_Prop)
	{	
		iLuxProp *pProp = static_cast<iLuxProp*>(pEntity);

        return pProp->GetBodyFromID(aIdPair.mlChildId);	
	}
	else
	{
		return NULL;
	}
}

//-----------------------------------------------------------------------

bool cLuxMap::CheckCollision(iLuxCollideCallbackContainer *apCollider1, iLuxCollideCallbackContainer* apCollider2)
{
	cCollideData collideData;
	collideData.SetMaxSize(1);

	for(int body1=0; body1<apCollider1->GetBodyNum(); ++body1)
	for(int body2=0; body2<apCollider2->GetBodyNum(); ++body2)
	{
		iPhysicsBody *pBody1 = apCollider1->GetBody(body1);
		iPhysicsBody *pBody2 = apCollider2->GetBody(body2);

		if(cMath::CheckBVIntersection(*pBody1->GetBoundingVolume(), *pBody2->GetBoundingVolume())==false)
		{
			continue;
		}

		if(mpPhysicsWorld->CheckShapeCollision(pBody1->GetShape(), pBody1->GetLocalMatrix(), 
											pBody2->GetShape(), pBody2->GetLocalMatrix(),
											collideData,1,false))
		{
			return true;
		}
	}

	return false;
}

//-----------------------------------------------------------------------

void cLuxMap::AddPlayerStart(cLuxNode_PlayerStart *apNode)
{
	m_mapPlayerStartNodes.insert(tLuxPlayerStartMap::value_type(apNode->GetName(), apNode));
	mvPlayerStartNodes.push_back(apNode);
}

cLuxNode_PlayerStart * cLuxMap::GetPlayerStart(const tString & asName)
{
	tLuxPlayerStartMapIt it = m_mapPlayerStartNodes.find(asName);
	if(it == m_mapPlayerStartNodes.end())
	{
		Warning("Could not find player start node '%s'\n", asName.c_str());
		return NULL;
	}

	return it->second;
}

//-----------------------------------------------------------------------

cLuxNode_PlayerStart *cLuxMap::GetFirstPlayerStart()
{
	tLuxPlayerStartMapIt it = m_mapPlayerStartNodes.begin();
	if(it == m_mapPlayerStartNodes.end()) return NULL;

	return it->second;
}

//-----------------------------------------------------------------------

void cLuxMap::AddPosNode(cLuxNode_Pos *apNode)
{
	m_mapPosNodes.insert(tLuxPosNodeMap::value_type(apNode->GetName(), apNode));
}

cLuxNode_Pos *cLuxMap::GetPosNode(const tString & asName)
{
	tLuxPosNodeMapIt it = m_mapPosNodes.find(asName);
	if(it == m_mapPosNodes.end()){
		Warning("Could not find pos node '%s'\n", asName.c_str());
		return NULL;
	}

	return it->second;
}

//-----------------------------------------------------------------------

void cLuxMap::AddItemNode(cLuxNode_Item* apNode)
{
	m_mapItemNodes.insert(tLuxItemNodeMap::value_type(apNode->GetName(), apNode));
	mbItemRandomizationPending = true;
}

cLuxNode_Item* cLuxMap::GetItemNode(const tString& asName)
{
	tLuxItemNodeMapIt it = m_mapItemNodes.find(asName);
	if (it == m_mapItemNodes.end()) {
		Warning("Could not find item node '%s'\n", asName.c_str());
		return NULL;
	}

	return it->second;
}

//-----------------------------------------------------------------------

void cLuxMap::AddUseItemCallback(	const tString& asName, const tString& asItem, const tString& asEntity,
									const tString& asFunction, bool abAutoCallback)
{
	cLuxUseItemCallback *pCallback = hplNew(cLuxUseItemCallback, ());

	pCallback->msName = asName;
	pCallback->msItem = asItem;
	pCallback->msEntity = asEntity;
	pCallback->msFunction = asFunction;
	pCallback->mbAutoDestroy = abAutoCallback;
	
	mlstUseItemCallbacks.push_back(pCallback);
}

void cLuxMap::RemoveUseItemCallback( const tString& asName)
{
	tLuxUseItemCallbackListIt it = mlstUseItemCallbacks.begin();
	for(; it != mlstUseItemCallbacks.end(); ++it)
	{
		cLuxUseItemCallback *pCallback = *it;

		if(pCallback->msName == asName)
		{
			hplDelete(pCallback);
			mlstUseItemCallbacks.erase(it);
			return;
		}
	}

	Warning("Could not find use item callback '%s'!\n", asName.c_str());
}

void cLuxMap::RemoveUseItemCallback(cLuxUseItemCallback * apCallback, const tString& asName)
{
	tLuxUseItemCallbackListIt it = mlstUseItemCallbacks.begin();
	for(; it != mlstUseItemCallbacks.end(); ++it)
	{
		cLuxUseItemCallback *pCallback = *it;
		
		if(pCallback == apCallback)
		{
			//Safety check that the callback really is the same!
			if(asName != "" && pCallback->msName != asName)
			{
				break;	
			}

			hplDelete(apCallback);
			mlstUseItemCallbacks.erase(it);
			break;
		}
	}
}

cLuxUseItemCallback* cLuxMap::GetUseItemCallback(const tString& asItem, const tString& asEntity)
{
	tLuxUseItemCallbackListIt it = mlstUseItemCallbacks.begin();
	for(; it != mlstUseItemCallbacks.end(); ++it)
	{
		cLuxUseItemCallback *pCallback = *it;
		//Log("Checking '%s' n '%s' vs callback: '%s' '%s' '%s' '%s'\n", 
		//	asItem.c_str(), asEntity.c_str(), 
		//	pCallback->msName.c_str(), pCallback->msEntity.c_str(), pCallback->msItem.c_str(), pCallback->msFunction.c_str());

        if(pCallback->msItem == asItem && pCallback->msEntity == asEntity)
		{
			return pCallback;
		}
	}

	return NULL;
}

//-----------------------------------------------------------------------

void cLuxMap::AddTimer(const tString& asName, float afTime, const tString& asFunction)
{
	cLuxEventTimer *pTimer = hplNew( cLuxEventTimer, ());
	pTimer->msName = asName;
	pTimer->mfCount = afTime > 0 ? afTime : 0.001f; //Not allow 0 or lower for time!
	pTimer->msFunction = asFunction;
	pTimer->mbDestroyMe = false;

	mlstTimers.push_back(pTimer);
}

//-----------------------------------------------------------------------

void cLuxMap::RemoveTimer(const tString& asName)
{
	for(tLuxEventTimerListIt it= mlstTimers.begin(); it != mlstTimers.end(); )
	{
		cLuxEventTimer *pTimer = *it;
		if(pTimer->msName == asName)
		{
			if(mbUpdatingTimers)
			{
				pTimer->mbDestroyMe = true;
				++it;
			}
			else
			{
				it = mlstTimers.erase(it);
				hplDelete(pTimer);
				
			}
			
		}
		else
		{
			++it;
		}
	}
}

//-----------------------------------------------------------------------

cLuxEventTimer* cLuxMap::GetTimer(const tString& asName)
{
	for(tLuxEventTimerListIt it= mlstTimers.begin(); it != mlstTimers.end();++it)
	{
		cLuxEventTimer *pTimer = *it;
		if(pTimer->msName == asName)
		{
			return pTimer;
		}
	}

	return NULL;
}

//-----------------------------------------------------------------------

void cLuxMap::AddCompletionAmount(int alAmount, float afDelay)
{
	float fPrevious = mlTotalCompletionAmount==0 ? 0 : (float)mlCurrentCompletionAmount/(float)mlTotalCompletionAmount;
	mlCurrentCompletionAmount += alAmount;
	float fNew = mlTotalCompletionAmount==0 ? 0 : (float)mlCurrentCompletionAmount/(float)mlTotalCompletionAmount;

	gpBase->mpCompletionCountHandler->ShowCompletionIncrease(fPrevious, fNew, afDelay);

	//float fPercent = (float)mlCurrentCompletionAmount/(float)mlTotalCompletionAmount;
	//gpBase->mpDebugHandler->AddMessage(_W("Completion value: ")+cString::ToStringW(mlCurrentCompletionAmount) + _W(" / ")+
	//															cString::ToStringW(mlTotalCompletionAmount) + _W(" Percent: ")+
	//															cString::ToStringW(fPercent),
	//															false);
}

//-----------------------------------------------------------------------

void cLuxMap::AddDissolveEntity(cMeshEntity *apMeshEntity, float afTime)
{
	cMesh *pMesh = apMeshEntity->GetMesh();
	pMesh->IncUserCount();

	cMeshEntity *pNewEntity = mpWorld->CreateMeshEntity(apMeshEntity->GetName()+"_Dissolve", pMesh);
	pNewEntity->SetIlluminationAmount(apMeshEntity->GetIlluminationAmount());

	pNewEntity->Stop();

    cLuxDissolveEntity *pDissolveEnt = hplNew(cLuxDissolveEntity, (this));
	pDissolveEnt->mpEntity = pNewEntity;
	pDissolveEnt->mfFadeSpeed = 1.0f/afTime;
	pDissolveEnt->mfAlpha =1;

	//////////////////////
	//Set up transform
	if(pMesh->GetSkeleton())
	{
		pNewEntity->SetMatrix(apMeshEntity->GetWorldMatrix());

		for(int i=0; i<pNewEntity->GetBoneStateNum(); ++i)
		{
			cBoneState *pOldBone = apMeshEntity->GetBoneState(i);
			cBoneState *pNewBone = pNewEntity->GetBoneState(i);

			pNewBone->SetActive(false);
			pNewBone->SetMatrix(pOldBone->GetLocalMatrix());
		}
	}
	else
	{
		for(int i=0; i<pNewEntity->GetSubMeshEntityNum(); ++i)
		{
			cSubMeshEntity *pOldEnt = apMeshEntity->GetSubMeshEntity(i);
			cSubMeshEntity *pSubEnt = pNewEntity->GetSubMeshEntity(i);
			pSubEnt->SetMatrix(pOldEnt->GetWorldMatrix());
		}
	}

	
	mlstDissolveEntities.push_back(pDissolveEnt);
}

//-----------------------------------------------------------------------

cLuxLampLightConnection* cLuxMap::AddLampLightConnection(cLuxProp_Lamp *apLamp, iLight *apLight, float afAmount, bool abUseOnColor, bool abUseSpec, bool abStartBlack)
{
	cLuxLampLightConnection *pConnection = GetLampLightConnection(apLight);
	if(pConnection == NULL)
	{
		pConnection = hplNew(cLuxLampLightConnection, (apLight));
		mlstLampLightConnections.push_back(pConnection);
	}
    
	pConnection->AddLamp(apLamp, afAmount, abUseOnColor, abUseSpec, abStartBlack);
	pConnection->Update(0.001f);
	return pConnection;
}

//-----------------------------------------------------------------------

cLuxLampLightConnection* cLuxMap::GetLampLightConnection(iLight *apLight)
{
	tLuxLampLightConnectionListIt it = mlstLampLightConnections.begin();
	for(; it != mlstLampLightConnections.end(); ++it)
	{
		cLuxLampLightConnection* pConnection = *it;
        if(pConnection->GetLight() ==apLight) return pConnection;
	}
	return NULL;
}

//-----------------------------------------------------------------------

cLuxScriptVar* cLuxMap::GetVar(const tString &asName)
{
	tLuxScriptVarMapIt it = m_mapVars.find(asName);
	if(it != m_mapVars.end()) return &(it->second);

	m_mapVars.insert(tLuxScriptVarMap::value_type(asName, cLuxScriptVar(asName)));
	it = m_mapVars.find(asName);
	return &(it->second);
}

//-----------------------------------------------------------------------

static eLuxItemRandomCategory GetItemRandomCategory(eLuxItemType aItemType)
{
	switch (aItemType)
	{
	case eLuxItemType_Health:
	case eLuxItemType_LampOil:
	case eLuxItemType_Coins:
	case eLuxItemType_Sanity:
	case eLuxItemType_Tinderbox:	return eLuxItemRandomCategory_Consumable;

	case eLuxItemType_Diary:
	case eLuxItemType_Note:			return eLuxItemRandomCategory_Journal;

	case eLuxItemType_Puzzle:		return eLuxItemRandomCategory_Puzzle;

	default:						return eLuxItemRandomCategory_LastEnum;
	}
}

//-----------------------------------------------------------------------

static bool MatchItemToNode(int alItemIdx, const tLuxItemRandomizationVec& avItems, tIntVec& avNodeToItem, tIntVec& avItemToCandidate, tBoolVec& avVisitedNodes)
{
	const tLuxItemNodeCandidateVec& vCandidates = avItems[alItemIdx].mvCandidates;

	for (size_t candidateIdx = 0; candidateIdx < vCandidates.size(); ++candidateIdx)
	{
		const int lNodeIdx = vCandidates[candidateIdx].mlNodeIdx;

		if (avVisitedNodes[lNodeIdx])
		{
			continue;
		}

		avVisitedNodes[lNodeIdx] = true;

		const int lPreviousItem = avNodeToItem[lNodeIdx];

		if (lPreviousItem < 0 || MatchItemToNode(lPreviousItem, avItems, avNodeToItem, avItemToCandidate, avVisitedNodes))
		{
			avNodeToItem[lNodeIdx] = alItemIdx;
			avItemToCandidate[alItemIdx] = (int)candidateIdx;
			return true;
		}
	}

	return false;
}

void cLuxMap::RandomizeItemPositions()
{
	if (m_mapItemNodes.empty()) return;

	////////////////////////////////////
	// Get all nodes
	std::vector<cLuxNode_Item*> vNodes;
	vNodes.reserve(m_mapItemNodes.size());

	for (tLuxItemNodeMapIt it = m_mapItemNodes.begin(); it != m_mapItemNodes.end(); ++it)
	{
		cLuxNode_Item* pNode = it->second;

		if (!pNode) continue;

		pNode->SetOccupied(false);
		vNodes.push_back(pNode);
	}

	if (vNodes.empty()) return;

	////////////////////////////////////
	// Shuffle nodes order
	for (int i = (int)vNodes.size() - 1; i > 0; --i)
	{
		const int j = cMath::RandRectl(0, i);
		std::swap(vNodes[i], vNodes[j]);
	}

	////////////////////////////////////
	// Check for specific entities
	std::set<tString> setSpecificEntities;
	for (size_t nodeIdx = 0; nodeIdx < vNodes.size(); ++nodeIdx)
	{
		cLuxNode_Item* pNode = vNodes[nodeIdx];

		if (!pNode) continue;

		const tStringVec& vNames = pNode->GetSpecificEntityNames();

		for (size_t nameIdx = 0; nameIdx < vNames.size(); ++nameIdx)
		{
			if (!vNames[nameIdx].empty())
			{
				setSpecificEntities.insert(vNames[nameIdx]);
			}
		}
	}

	////////////////////////////////////
	// Collect all items
	tLuxItemRandomizationVec vItems;

	for (tLuxEntityListIt it = mlstEntities.begin(); it != mlstEntities.end(); ++it)
	{
		iLuxEntity* pEntity = *it;

		if (!pEntity || !pEntity->IsActive() || pEntity->GetInteractionDisabled())
		{
			continue;
		}


		if (pEntity->GetEntityType() != eLuxEntityType_Prop) continue;
		
		iLuxProp* pProp = static_cast<iLuxProp*>(pEntity);

		if (pProp->GetStaticPhysics()) continue;

		const tString& sEntityName = pProp->GetName();
		const bool bSpecificallyNamed = setSpecificEntities.find(sEntityName) != setSpecificEntities.end();

		///////////////////////
		// We do not really care whether its an item if specifically named to relocate
		eLuxItemRandomCategory itemCategory = eLuxItemRandomCategory_LastEnum;
		if(!bSpecificallyNamed)
		{
			if (pProp->GetPropType() != eLuxPropType_Item) continue;

			cLuxProp_Item* pItem = static_cast<cLuxProp_Item*>(pProp);

			itemCategory = GetItemRandomCategory(pItem->GetItemType());

			if (itemCategory == eLuxItemRandomCategory_LastEnum) continue;
		}

		if (pProp->GetBodyNum() <= 0)
		{
			Warning("Cannot randomize '%s': entity has no physics bodies. Specifically named? %s\n", pProp->GetName().c_str(), bSpecificallyNamed ? "Yes" : "No");
			continue;
		}

		iPhysicsBody* pBody = pProp->GetBody(0);

		if (!pBody)
		{
			Warning("Cannot randomize item '%s': body was null!\n", pProp->GetName().c_str()); 
			continue;
		}

		cLuxItemRandomization itemRandomization;
		itemRandomization.msEntityName			= sEntityName;
		itemRandomization.mpEntity				= pEntity;
		itemRandomization.mpBody				= pBody;
		itemRandomization.mCategory				= itemCategory;
		itemRandomization.mvOriginalPosition	= pBody->GetWorldPosition();
		itemRandomization.mbSpecificEntity		= bSpecificallyNamed;

		vItems.push_back(itemRandomization);
	}

	if (vItems.empty()) return;

	////////////////////////////////////
	// Shuffle items
	for (int i = (int)vItems.size() - 1; i > 0; --i)
	{
		const int j = cMath::RandRectl(0, i);
		std::swap(vItems[i], vItems[j]);
	}

	////////////////////////////////////
	// Build candidate graph
	for (size_t itemIndex = 0; itemIndex < vItems.size(); ++itemIndex)
	{
		cLuxItemRandomization& item = vItems[itemIndex];

		for (size_t nodeIdx = 0; nodeIdx < vNodes.size(); ++nodeIdx)
		{
			cLuxNode_Item* pNode = vNodes[nodeIdx];

			if (!pNode)
			{
				continue;
			}

			if (pNode->HasSpecificEntityNames())
			{
				if (!pNode->AcceptsSpecificEntity(item.msEntityName))
				{
					continue;
				}
				if (gpBase->GetDifficulty() < pNode->GetMinDifficulty())
				{
					continue;
				}
			}
			else
			{
				if (item.mbSpecificEntity)
				{
					continue;
				}

				if (!pNode->CanAccept(item.mCategory, item.mvOriginalPosition, gpBase->GetDifficulty()))
				{
					continue;
				}
			}

			cMatrixf mtxPlacement;

			if (!pNode->FindPlacement(mpPhysicsWorld, item.mpBody, mtxPlacement))
			{
				continue;
			}

			cLuxItemNodeCandidate candidate;
			candidate.mlNodeIdx = (int)nodeIdx;
			candidate.m_mtxPlacement = mtxPlacement;

			item.mvCandidates.push_back(candidate);
		}

		////////////////////////////////////
		// Shuffle candidates
		for (int i = (int)item.mvCandidates.size() - 1; i > 0; --i)
		{
			const int j = cMath::RandRectl(0, i);
			std::swap(item.mvCandidates[i], item.mvCandidates[j]);
		}
	}

	////////////////////////////////////
	// Match the picky items first
	tIntVec vItemOrder = tIntVec(vItems.size());

	for (size_t i = 0; i < vItems.size(); ++i)
	{
		vItemOrder[i] = (int)i;
	}

	for (int i = (int)vItemOrder.size() - 1; i > 0; --i)
	{
		const int j = cMath::RandRectl(0, i);
		std::swap(vItemOrder[i], vItemOrder[j]);
	}

	std::stable_sort(vItemOrder.begin(),vItemOrder.end(),[&vItems](int alLeft, int alRight)
	{
		return vItems[alLeft].mvCandidates.size() < vItems[alRight].mvCandidates.size();
	} );

	tIntVec vNodeToItem(vNodes.size(), -1);
	tIntVec vItemToCandidate(vItems.size(), -1);

	for (size_t i = 0; i < vItemOrder.size(); ++i)
	{
		tBoolVec vVisitedNodes = tBoolVec(vNodes.size(), false);
		MatchItemToNode(vItemOrder[i], vItems, vNodeToItem, vItemToCandidate, vVisitedNodes);
	}

	////////////////////////////////////
	// Apply assigned
	for (size_t itemIndex = 0; itemIndex < vItems.size(); ++itemIndex)
	{
		cLuxItemRandomization& item = vItems[itemIndex];

		const int lCandidateIdx = vItemToCandidate[itemIndex];

		if (lCandidateIdx < 0)
		{
			if (item.mpEntity)
			{
				/*Warning("Item randomization deactivated unassigned item '%s'.\n", item.mpItem->GetName().c_str());

				item.mpItem->SetFullGameSave(true);
				item.mpItem->SetActive(false);*/
			}

			continue;
		}

		const cLuxItemNodeCandidate& candidate = item.mvCandidates[lCandidateIdx];

		cLuxNode_Item* pNode = vNodes[candidate.mlNodeIdx];

		item.mpEntity->SetFullGameSave(true);
		item.mpBody->SetMatrix(candidate.m_mtxPlacement);

		pNode->SetOccupied(true);
	}
}

//-----------------------------------------------------------------------

void cLuxMap::SetItemRandomizationDone()
{
	mbItemRandomizationPending  = false;
	mbItemRandomizationDone		= true;
}

void cLuxMap::RunItemRandomization()
{
	if (!mbItemRandomizationPending || mbItemRandomizationDone || mlstEntities.empty() || m_mapItemNodes.empty())
	{
		return;
	}

	SetItemRandomizationDone();
	RandomizeItemPositions();
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// PRIVATE METHODS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

void cLuxMap::CalculateTotalCompletionAmount()
{
	////////////////
	//Quests
	mlTotalCompletionAmount += mlNumberOfQuests * gpBase->mpCompletionCountHandler->mlQuestCompletionValue;

	////////////////
	//Entities
	for(tLuxEntityListIt entityIt = mlstEntities.begin(); entityIt != mlstEntities.end(); ++entityIt)
	{
		iLuxEntity *pEntity = *entityIt;
		
		eLuxEntityType entityType = pEntity->GetEntityType();
		
		/////////////////////////
		// Prop
        if(entityType == eLuxEntityType_Prop)
		{
			iLuxProp *pProp = static_cast<iLuxProp*>(pEntity);
            eLuxPropType propType = pProp->GetPropType();

			/////////////////////////
			// Item
			if(propType == eLuxPropType_Item)
			{
				cLuxProp_Item *pItem = static_cast<cLuxProp_Item*>(pProp);
				eLuxItemType itemType = pItem->GetItemType();
				
                if(itemType == eLuxItemType_Puzzle) mlTotalCompletionAmount += gpBase->mpCompletionCountHandler->mlItemCompletionValue;
				if(itemType == eLuxItemType_Note) mlTotalCompletionAmount += gpBase->mpCompletionCountHandler->mlNoteCompletionValue;
				if(itemType == eLuxItemType_Diary) mlTotalCompletionAmount += gpBase->mpCompletionCountHandler->mlDiaryCompletionValue;
			}
			/////////////////////////
			// Chest
			else if(propType == eLuxPropType_Chest)
			{
				mlTotalCompletionAmount += gpBase->mpCompletionCountHandler->mlChestCompletionValue;
			}
		}
		/////////////////////////
		// Area
		else if(entityType == eLuxEntityType_Area)
		{
			iLuxArea *pArea = static_cast<iLuxArea*>(pEntity);
			eLuxAreaType areaType = pArea->GetAreaType();

            if(areaType == eLuxAreaType_Flashback) mlTotalCompletionAmount += gpBase->mpCompletionCountHandler->mlFlashbackCompletionValue;
		}
	}

	gpBase->mpDebugHandler->AddMessage(_W("Total completion value: ")+cString::ToStringW(mlTotalCompletionAmount), false);
}

//-----------------------------------------------------------------------

int cLuxMap::GetFreeEntityID()
{
	int lEntId =0;

	//Iterate the IDs until a free is found
	tLuxEntityIDMapIt it = m_mapEntitiesByID.begin();
	for(; it != m_mapEntitiesByID.end(); ++it)
	{
		int lId = it->first;
		
		if(lId != lEntId) return lEntId;
		++lEntId;
	}
	
	return lEntId;
}

//-----------------------------------------------------------------------

void cLuxMap::UpdateToBeDesotroyedEntities(bool abUseCallbacks)
{
	tLuxEntityListIt entityIt = mlstToBeDestroyedEntities.begin();
	for(; entityIt != mlstToBeDestroyedEntities.end(); ++entityIt)
	{
		iLuxEntity *pEntity = *entityIt;

		if(abUseCallbacks)
		{
			gpBase->mpPlayer->GetCurrentStateData()->OnDestroyEntity(pEntity);
			pEntity->BeforeEntityDestruction();
		}
		
		STLFindAndRemove(mlstEntities, pEntity);
		STLMapFindAndRemove(m_mapEntitiesByName, pEntity);
		STLMapFindAndRemove(m_mapEntitiesByID, pEntity);

		//Extra remove for enemies
		if(pEntity->GetEntityType() == eLuxEntityType_Enemy)
		{
			iLuxEnemy *pEnemy = static_cast<iLuxEnemy*>(pEntity);
			STLFindAndRemove(mlstEnemies, pEnemy);
		}
		//Extra remove for sticky areas
		else if(pEntity->GetEntityType() == eLuxEntityType_Area)
		{
			iLuxArea *pArea = static_cast<iLuxArea*>(pEntity);
			if(pArea->GetAreaType() == eLuxAreaType_Sticky)
			{
				STLFindAndRemove(mlstStickyAreas, static_cast<cLuxArea_Sticky*>(pArea));
			}
		}

		hplDelete(pEntity);
	}

	mlstToBeDestroyedEntities.clear();
}
//-----------------------------------------------------------------------

void cLuxMap::UpdateTimers(float afTimeStep)
{
	mbUpdatingTimers = true;

	//////////////////////
	// Update time (do this here so a timer callback is not called in the same loop as it is created)
	for(tLuxEventTimerListIt it= mlstTimers.begin(); it != mlstTimers.end(); ++it)
	{
		cLuxEventTimer *pTimer = *it;
		pTimer->mfCount -= afTimeStep;
	}

	//////////////////////
	// See if any timers should be deleted / called
	for(tLuxEventTimerListIt it= mlstTimers.begin(); it != mlstTimers.end(); )
	{
		cLuxEventTimer *pTimer = *it;

		if(pTimer->mfCount <=0 && pTimer->mbDestroyMe==false)
		{
			RunScript(pTimer->msFunction+"(\""+pTimer->msName+"\")");
			it = mlstTimers.erase(it);
			hplDelete(pTimer);
			
		}
		else
		{
			++it;
		}
	}
	
	for(tLuxEventTimerListIt it= mlstTimers.begin(); it != mlstTimers.end(); )
	{
		cLuxEventTimer *pTimer = *it;
		if(pTimer->mbDestroyMe)
		{
			it = mlstTimers.erase(it);
			hplDelete(pTimer);
			
		}
		else
		{
			++it;
		}
	}

	mbUpdatingTimers = false;
}

//-----------------------------------------------------------------------

void cLuxMap::UpdateDissolveEntities(float afTimeStep)
{
	tLuxDissolveEntityListIt it = mlstDissolveEntities.begin();
	for(; it != mlstDissolveEntities.end(); )
	{
		cLuxDissolveEntity *pEntity = *it;

        pEntity->mfAlpha-= pEntity->mfFadeSpeed *afTimeStep;
		pEntity->mpEntity->SetCoverageAmount(pEntity->mfAlpha);
		if(pEntity->mfAlpha<=0)
		{
			it = mlstDissolveEntities.erase(it);
			hplDelete(pEntity);
		}
		else
		{
			++it;
		}
	}
}

//-----------------------------------------------------------------------

void cLuxMap::UpdateLampLightConnections(float afTimeStep)
{
	tLuxLampLightConnectionListIt it = mlstLampLightConnections.begin();
	for(; it != mlstLampLightConnections.end(); ++it)
	{
		cLuxLampLightConnection* pConnection = *it;
		pConnection->Update(afTimeStep);
	}
}

//-----------------------------------------------------------------------

void cLuxMap::UpdateCheckCommentaryIconActive(float afTimeStep)
{
	if(mbCommentaryIconsActive == gpBase->mpMapHandler->GetShowCommentary()) return;

	mbCommentaryIconsActive = gpBase->mpMapHandler->GetShowCommentary();

	//////////////////////////////
	//Go through all entities and set commentary icons with proper active value
	tLuxEntityListIt entityIt = mlstEntities.begin();
	for(; entityIt != mlstEntities.end(); ++entityIt)
	{
		iLuxEntity *pEntity = *entityIt;

		if(pEntity->GetEntityType() == eLuxEntityType_CommentaryIcon)
		{
			pEntity->SetActive(mbCommentaryIconsActive);
		}
	}
}

//-----------------------------------------------------------------------

void cLuxMap::UpdateCheckReverbAreas(float afTimeStep)
{
	if (!gpBase->mpConfigHandler->mbEnableReverb)
	{
		if (mReverbSize != eLuxReverbSize_None)
		{
			mpEngine->GetSound()->GetSoundHandler()->SetAuxSlot(-1);
			mReverbSize = eLuxReverbSize_None;
		}
		return;
	}

	int lBestPrio = 0;
	eLuxReverbSize newRevSize = eLuxReverbSize_None;

	for (cLuxArea_Reverb* pReverbArea : mlstReverbAreas)
	{
		if (!pReverbArea->GetCollidesWithPlayer()) continue;

		const int lPrio = pReverbArea->GetPriority();
		if (lPrio > lBestPrio)
		{
			lBestPrio = lPrio;
			newRevSize = pReverbArea->GetReverbSize();
		}
	}

	if (newRevSize != mReverbSize)
	{
		mpEngine->GetSound()->GetSoundHandler()->SetAuxSlot(
			gpBase->mlReverbSizeSlot[newRevSize]);
		mReverbSize = newRevSize;
	}
}

//-----------------------------------------------------------------------