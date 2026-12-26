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

#include "LuxSaveHandler.h"

#include "LuxMapHandler.h"
#include "LuxMap.h"
#include "LuxEntity.h"
#include "LuxProp.h"
#include "LuxPlayer.h"
#include "LuxInventory.h"
#include "LuxJournal.h"
#include "LuxMusicHandler.h"
#include "LuxMessageHandler.h"
#include "LuxSavedGameTypes.h"
#include "LuxEffectHandler.h"
#include "LuxGlobalDataHandler.h"
#include "LuxHintHandler.h"
#include "LuxHelpFuncs.h"
#include "LuxInsanityHandler.h"
#include "LuxProgressLogHandler.h"
#include "LuxLoadScreenHandler.h"
#include "LuxSavedGame.h"
#include "LuxPlayerHelpers.h"
#include "LuxPlayTimeTracker.h"
#include "LuxAchievementHandler_Local.h"

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// CONSTRUCTORS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

cLuxSaveHandlerThreadClass::cLuxSaveHandlerThreadClass()
{
	mpThread = NULL;
	mpSaveMutex = cPlatform::CreateMutEx();
}

cLuxSaveHandlerThreadClass::~cLuxSaveHandlerThreadClass()
{
	if(IsRunning())
	{
		mpThread->Stop();
		hplDelete(mpThread);
	}
	hplDelete(mpSaveMutex);
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// PUBLIC METHODS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

bool cLuxSaveHandlerThreadClass::IsRunning()
{
	return mpThread!=NULL;
}

//-----------------------------------------------------------------------

void cLuxSaveHandlerThreadClass::SetUpThread()
{
	mpThread = cPlatform::CreateThread(this);
	mpThread->SetPriority(eThreadPrio_Low);
	mpThread->SetUpdateRate(1.0f);
	mpThread->Start();
}

//-----------------------------------------------------------------------

void cLuxSaveHandlerThreadClass::Save(cLuxSaveGame_SaveData* apSaveData, const tWString& asFile)
{
	if(apSaveData==NULL)
		return;

	mpSaveMutex->Lock();

	mvSaveData.push_back(apSaveData);
	mvSaveFileNames.push_back(asFile);

	mpSaveMutex->Unlock();
}

//-----------------------------------------------------------------------

void cLuxSaveHandlerThreadClass::ProcessPendingSaves()
{
	std::vector<cLuxSaveGame_SaveData*> vSaveDataCopy;
	std::vector<tWString> vSaveFileNamesCopy;

	mpSaveMutex->Lock();
	if(mvSaveData.empty()==false)
	{
		vSaveDataCopy = mvSaveData;
		vSaveFileNamesCopy = mvSaveFileNames;

		mvSaveData.clear();
		mvSaveFileNames.clear();
	}
	mpSaveMutex->Unlock();

	// Force a wait until all saves are processed
	iMutex* pMutex = gpBase->mpMapHandler->mpSavedGameMutex;
	pMutex->Lock();
	{
		for(int i=0;i<(int)vSaveDataCopy.size();++i)
		{
			cLuxSaveGame_SaveData* pData = vSaveDataCopy[i];
			const tWString& sFile = vSaveFileNamesCopy[i];

			//Need to set saved maps before saving!
			pData->mpSavedMaps = gpBase->mpMapHandler->GetSavedMapCollection();

			cSerializeClass::SaveToFile(pData,sFile,"SaveGame");

			hplDelete(pData);
		}
	}
	pMutex->Unlock();
}

//-----------------------------------------------------------------------

void cLuxSaveHandlerThreadClass::UpdateThread()
{
	ProcessPendingSaves();
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// CONSTRUCTORS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

cLuxSaveHandler::cLuxSaveHandler() : iLuxUpdateable("LuxSaveHandler")
{
	mbInitialized = false;
	mbStartThread = false;

	mbFlashbackSave = true;

	mlMaxAutoSaves =  gpBase->mpGameCfg->GetInt("Saving","MaxAutoSaves",20);
	mlSaveNameCount =0;

	mlHardModeRunId = -1;
}

//-----------------------------------------------------------------------

cLuxSaveHandler::~cLuxSaveHandler()
{
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// PUBLIC METHODS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

void cLuxSaveHandler::OnStart()
{

}

//-----------------------------------------------------------------------

void cLuxSaveHandler::Update(float afTimeStep)
{
	if (!mbFlashbackSave && !gpBase->mpPlayer->GetHelperFlashback()->IsActive())
	{
		FireFlashbackCleanup();
	}
}

//-----------------------------------------------------------------------

void cLuxSaveHandler::Reset()
{
	if(mbInitialized==false)
	{
		mbInitialized = true;
		if(mbStartThread) mSaveHandlerThreadClass.SetUpThread();
	}
}

//-----------------------------------------------------------------------

void cLuxSaveHandler::SaveGameToFile(const tWString& asFile, bool abSaveSnapshot)
{
	Log("\n-------- BEGIN SAVE ---------\n\n");
	Log("Save file: '%s'\n", cString::To8Char(asFile).c_str());

	cLuxSaveGame_SaveData* pData = CreateSaveGameData();

	if(mSaveHandlerThreadClass.IsRunning())
		mSaveHandlerThreadClass.Save(pData, asFile);
	else
	{
		pData->mpSavedMaps = gpBase->mpMapHandler->GetSavedMapCollection();
		cSerializeClass::SaveToFile(pData,asFile,"SaveGame");
		hplDelete(pData);
	}


	// Save snapshot?
	if(abSaveSnapshot)
	{
		tWString sFileExt = cString::GetFileExtW(asFile);
		tWString sFileName = cString::SubW(asFile,0, (int)asFile.size()-((int)sFileExt.size()+1)) +  _W(".jpg");
		
		cEngine *pEngine = gpBase->mpEngine;
		
		cBitmap *pBmp = pEngine->GetGraphics()->GetLowLevel()->CopyFrameBufferToBitmap();
		pEngine->GetResources()->GetBitmapLoaderHandler()->SaveBitmap(pBmp,sFileName,0);
		hplDelete(pBmp);
	}

	if (gpBase->mpAchievementHandler_Local)
	{
		gpBase->mpAchievementHandler_Local->SaveProgress();
	}

	Log("\n-------- END SAVE ---------\n\n");

}

//-----------------------------------------------------------------------

void cLuxSaveHandler::LoadGameFromFile(const tWString& asFile)
{
	Log("\n-------- BEGIN LOAD ---------\n\n");
	Log("Save file:\n\t'%s'\n", cString::To8Char(asFile).c_str());

	cLuxSaveGame_SaveData * pSaveGame = hplNew(cLuxSaveGame_SaveData, ());

	//cSerializeClass::SetLog(true);
	cSerializeClass::LoadFromFile(pSaveGame,asFile);
	//cSerializeClass::SetLog(false);
	
	LoadSaveGameData(pSaveGame);

	hplDelete(pSaveGame);

	Log("\n-------- END LOAD ---------\n\n");
}

//-----------------------------------------------------------------------

void cLuxSaveHandler::FireFlashbackCleanup()
{
	if (ArmedForFlashbackCleanup())
	{
		tWString sNewestSaveName = GetNewestSaveFile(gpBase->msProfileSavePath);

		if (!sNewestSaveName.empty())
		{
			tWString sNewestSaveFullPath = gpBase->msProfileSavePath + sNewestSaveName;
			cPlatform::RemoveFile(sNewestSaveFullPath);
			ArmFlashbackCleanup(false);
		}
	}
}

//-----------------------------------------------------------------------

void cLuxSaveHandler::HandleHardModeDeath()
{
	FlushPendingSaves();

	if (mlHardModeRunId < 0) return;

	tWString sCheckpoint = GetNewestHardModeSaveFile(gpBase->msProfileSavePath, mlHardModeRunId, eLuxHardSaveType_Checkpoint);

	if (sCheckpoint.empty())
	{
		DeleteHardModeSaveFiles(mlHardModeRunId, eLuxHardSaveType_Resume);
		return;
	}
	
	DeleteHardModeResumeFilesNewerThan(gpBase->msProfileSavePath, mlHardModeRunId, sCheckpoint);
}

int cLuxSaveHandler::SetHardModeRunID()
{
	int lRunId = gpBase->mpUserConfig->GetInt("Game", "HardModeRunID", 0);
	lRunId++;
	
	gpBase->mpUserConfig->SetInt("Game", "HardModeRunID", lRunId);
	gpBase->mpUserConfig->Save();

	mlHardModeRunId = lRunId;

	return lRunId;
}

//-----------------------------------------------------------------------

bool cLuxSaveHandler::AutoSave(const tWString& asPrefix)
{
	//////////////////////
	// FLASHBACK
	if (gpBase->mpPlayer->GetHelperFlashback()->IsActive())
	{
		return true;
	}

	//////////////////////
	// HARD
	if (gpBase->GetDifficulty() == eLuxDifficultyLevel_Hard)
	{
		//Use HardModeSave() instead!
		return true;
	}

	if(!ArmedForFlashbackCleanup())
	{
		DeleteOldestSaveFiles(gpBase->msProfileSavePath, mlMaxAutoSaves, "AUTO");
	}
	
	SaveGameToFile(gpBase->msProfileSavePath+GetSaveName(asPrefix));

	return true;
}


//-----------------------------------------------------------------------

bool cLuxSaveHandler::AutoLoad(bool abResetProgressLogger)
{
	// Wait until any pending save is done.
	if(mSaveHandlerThreadClass.IsRunning())
		mSaveHandlerThreadClass.ProcessPendingSaves();
	
	//Get newest file (if any!)
	tWString sFile = GetNewestSaveFile(gpBase->msProfileSavePath);
	if(sFile == _W(""))
	{
		Error("Could not find a save file in '%s'!\n", cString::To8Char(gpBase->msProfileSavePath).c_str());
		return false;
	}

	//Reset the progress logger.
	if(abResetProgressLogger)
	{
		gpBase->mpProgressLogHandler->CreateAndResetLogFile();
	}


	LoadGameFromFile(gpBase->msProfileSavePath+sFile);
		
	return true;
}

//-----------------------------------------------------------------------

bool cLuxSaveHandler::HardModeSave(eLuxHardSaveType aType)
{
	if (mlHardModeRunId < 0)
	{
		Error("Cannot create Hard Mode save without a valid run ID!\n");
		return false;
	}

	tWString sSaveName = GetHardModeSaveName(aType);

	if (sSaveName.empty()) return false;

	SaveGameToFile(gpBase->msProfileSavePath + sSaveName);

	return true;
}

//-----------------------------------------------------------------------

bool cLuxSaveHandler::SaveFileExists()
{
	if(gpBase->msProfileSavePath==_W("")) return false;

	return GetNewestSaveFile(gpBase->msProfileSavePath)!=_W("");
}

//-----------------------------------------------------------------------

cLuxSaveGame_SaveData *cLuxSaveHandler::CreateSaveGameData()
{
	cLuxSaveGame_SaveData *pSave = hplNew(cLuxSaveGame_SaveData, ());

	/////////////////////
	// Difficulty
	pSave->mDifficultyLevel = gpBase->GetDifficulty();
	pSave->mlHardModeRunId = mlHardModeRunId;

	////////////////////

	pSave->msMapFolder = gpBase->mpMapHandler->GetMapFolder();

	pSave->mInventory.FromInventory(gpBase->mpInventory);
	pSave->mJournal.FromJournal(gpBase->mpJournal);
    pSave->mPlayer.FromPlayer(gpBase->mpPlayer);
	pSave->mMap.FromMap(gpBase->mpMapHandler->GetCurrentMap());
	pSave->mMusicHandler.FromMusicHandler(gpBase->mpMusicHandler);
	pSave->mEffectHandler.FromEffectHandler(gpBase->mpEffectHandler);
	pSave->mGlobalDataHandler.FromGlobalDataHandler(gpBase->mpGlobalDataHandler);
	pSave->mHintHandler.FromHintHandler(gpBase->mpHintHandler);
	pSave->mInsanityHandler.FromInsanityHandler(gpBase->mpInsanityHandler);
	pSave->mLoadScreenHandler.FromLoadScreenHandler(gpBase->mpLoadScreenHandler);
	pSave->mPlayTime.FromPlayTimeTracker(gpBase->mpPlayTimeTracker);

	return pSave;
}

//-----------------------------------------------------------------------

void cLuxSaveHandler::LoadSaveGameData(cLuxSaveGame_SaveData *apSave)
{
	cLuxMap *pOldMap = NULL;
	cLuxMap *pCurrentMap = gpBase->mpMapHandler->GetCurrentMap();

	//////////////////////////////////////
	// Draw loading screen
	gpBase->mpLoadScreenHandler->DrawMenuScreen();

	//////////////////////////////////////
	// Destroy cache data
	gpBase->mpMapHandler->DestroyDataCache();

	///////////////////
	// Reset stuff (A better way to do this? Some weak reset that can be broadcasted?)
	if(pCurrentMap)
	{
		gpBase->RunModuleMessage(eLuxUpdateableMessage_DestroyWorldEntities, pCurrentMap);

		gpBase->mpPlayer->Reset();
		gpBase->mpInventory->Reset();
		gpBase->mpJournal->Reset();
		gpBase->mpMusicHandler->Reset();
		gpBase->mpMessageHandler->Reset();
		gpBase->mpEffectHandler->Reset();
		gpBase->mpGlobalDataHandler->Reset();
		gpBase->mpHintHandler->Reset();
		gpBase->mpInsanityHandler->Reset();
		gpBase->mpLoadScreenHandler->Reset();
		gpBase->mpMapHandler->GetSavedMapCollection()->Reset();

		gpBase->mpEngine->GetSound()->GetSoundHandler()->StopAll(eSoundEntryType_World | eSoundEntryType_Gui);
		gpBase->mpEngine->GetSound()->GetMusicHandler()->Stop(100.0f);
	}


	///////////////////
	// Save cache
	cLuxModelCache cache;
	cache.Create();

	///////////////////
	// Difficulty
	gpBase->SetDifficulty(apSave->mDifficultyLevel);

	///////////////////
	// Setup variables
	tString msOldMapFolder = gpBase->mpMapHandler->GetMapFolder();
    gpBase->mpMapHandler->SetMapFolder(apSave->msMapFolder);

	///////////////////
	// Load script files

	gpBase->mpInventory->LoadScript();
	gpBase->mpGlobalDataHandler->LoadScript();
	
	///////////////////
	// Load new map
	if(	pCurrentMap==NULL || 
		msOldMapFolder != gpBase->mpMapHandler->GetMapFolder() || 
		pCurrentMap->GetFileName() != apSave->mMap.msFileName)
	{
		cLuxMap *pNewMap = gpBase->mpMapHandler->LoadMap(apSave->mMap.msFileName, false);
		if(pNewMap==NULL) FatalError("Could not load quicksave map '%s'\n", apSave->mMap.msFileName.c_str());
	
		// Destroy old and set new
		if(pCurrentMap) gpBase->mpMapHandler->DestroyMap(pCurrentMap, false);
		gpBase->mpMapHandler->SetCurrentMap(pNewMap, false, false,"");

		pCurrentMap = pNewMap;

		pCurrentMap->GetWorld()->DestroyAllSoundEntities();
		pCurrentMap->GetWorld()->DestroyAllParticleSystems();
	}
	/////////////////////
	//Clear current
	else
	{
		pCurrentMap->GetWorld()->DestroyAllSoundEntities();
		pCurrentMap->GetWorld()->DestroyAllParticleSystems();

		pCurrentMap->DestroyAllEntities();
		
		//Destroy all to be destroyed particle systems
		cParticleSystemIterator partIt = pCurrentMap->GetWorld()->GetParticleSystemIterator();
		while(partIt.HasNext())
		{
			cParticleSystem *pPS = partIt.Next();
            if(pPS->IsDying()) pPS->KillInstantly();		
		}

		//TODO: Destroy all special in player (???)
		
		// Create map data
		gpBase->RunModuleMessage(eLuxUpdateableMessage_CreateWorldEntities, pCurrentMap);
	}
	
	///////////////////
	// Load save data
	apSave->mMap.ToMap(pCurrentMap);

	gpBase->mpMapHandler->UpdatePostEffectColorBalance();

	apSave->mHintHandler.ToHintHandler(pCurrentMap, gpBase->mpHintHandler);
	apSave->mPlayer.ToPlayer(pCurrentMap, gpBase->mpPlayer);
	apSave->mInventory.ToInventory(pCurrentMap, gpBase->mpInventory);
	apSave->mJournal.ToJournal(pCurrentMap, gpBase->mpJournal);
	apSave->mMusicHandler.ToMusicHandler(pCurrentMap, gpBase->mpMusicHandler);
	apSave->mEffectHandler.ToEffectHandler(pCurrentMap, gpBase->mpEffectHandler);
	apSave->mGlobalDataHandler.ToGlobalDataHandler(pCurrentMap, gpBase->mpGlobalDataHandler);
	apSave->mInsanityHandler.ToInsanityHandler(pCurrentMap, gpBase->mpInsanityHandler);
	apSave->mLoadScreenHandler.ToLoadScreenHandler(pCurrentMap, gpBase->mpLoadScreenHandler);
	apSave->mPlayTime.ToPlayTimeTracker(gpBase->mpPlayTimeTracker);

	///////////////////
	// Load saved maps
	gpBase->mpMapHandler->SetSavedMapCollection(apSave->mpSavedMaps);
	
	if (apSave->mDifficultyLevel == eLuxDifficultyLevel_Hard)
		mlHardModeRunId = apSave->mlHardModeRunId;
	else
		mlHardModeRunId = -1;

	//////////////////////////////////
	//Clean up
	gpBase->mpHelpFuncs->CleanupData();
	
	///////////////////
	// Destroy cache
	cache.Destroy();

}

//-----------------------------------------------------------------------

static tWString GetMonthName(int alMonth)
{
	switch (alMonth)
	{
	case 1:  return kTranslate("Save", "January");
	case 2:  return kTranslate("Save", "February");
	case 3:  return kTranslate("Save", "March");
	case 4:  return kTranslate("Save", "April");
	case 5:  return kTranslate("Save", "May");
	case 6:  return kTranslate("Save", "June");
	case 7:  return kTranslate("Save", "July");
	case 8:  return kTranslate("Save", "August");
	case 9:  return kTranslate("Save", "September");
	case 10: return kTranslate("Save", "October");
	case 11: return kTranslate("Save", "November");
	case 12: return kTranslate("Save", "December");
	default: return _W("ERROR");
	}
}

//-----------------------------------------------------------------------

tWString cLuxSaveHandler::GetProperSaveName(const tWString& asFile)
{
	tWString sProperName;

	tWStringVec vSaveNameStrings;
	tWString sSeparator = _W("_");
	cString::GetStringVecW(asFile, vSaveNameStrings, &sSeparator);

	if (vSaveNameStrings.size() != 6)
		return _W("INVALID SAVE FILE SYNTAX");

	// TYPE - Map - DD Month YYYY - Play time H:MM:SS

	tWString sPlayTime = vSaveNameStrings[5];
	tWString sExt = cString::GetFileExtW(sPlayTime);
	if (sExt == _W("sav"))
		sPlayTime = cString::SubW(sPlayTime, 0, (int)sPlayTime.size() - 4);

	int lMonth = cString::ToInt(cString::To8Char(vSaveNameStrings[3]).c_str(), -1);

	sProperName += vSaveNameStrings[0];
	sProperName += _W(" - ");
	sProperName += kTranslate("Levels", cString::To8Char(vSaveNameStrings[1]));
	sProperName += _W(" - ");
	sProperName += vSaveNameStrings[2];
	sProperName += _W(" ");
	sProperName += GetMonthName(lMonth);
	sProperName += _W(" ");
	sProperName += vSaveNameStrings[4];
	sProperName += _W(" - ");
	sProperName += gpBase->mpPlayTimeTracker->GetFormattedPlayTime(cString::ToInt(cString::To8Char(sPlayTime).c_str(), 0));

	return sProperName;
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// PRIVATE METHODS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

tWString cLuxSaveHandler::GetSaveName(const tWString& asPrefix)
{
	cLuxMap* pCurrentMap = gpBase->mpMapHandler->GetCurrentMap();
	tString sMapName = pCurrentMap->GetDisplayNameEntry();
	if (sMapName.empty()) sMapName = "NULL";

	cDate currentDate = cPlatform::GetDate();
	int lPlayTimeSeconds = (int)gpBase->mpPlayTimeTracker->GetPlayTime();

	tWString sFileName = asPrefix + _W("_") +
		cString::To16Char(sMapName) + _W("_") +
		cString::ToStringW(currentDate.month_day) + _W("_") +
		cString::ToStringW(currentDate.month + 1) + _W("_") +
		cString::ToStringW(currentDate.year) + _W("_") +
		cString::ToStringW(lPlayTimeSeconds) +
		_W(".sav");

	return sFileName;
}

//-----------------------------------------------------------------------

tWString cLuxSaveHandler::GetHardModeSavePrefix(int alRunID, eLuxHardSaveType aType)
{
	tWString sType;

	switch (aType)
	{
	case eLuxHardSaveType_Resume:
		sType = _W("R");
		break;

	case eLuxHardSaveType_Checkpoint:
		sType = _W("C");
		break;

	default:
		Error("Invalid Hard Mode save type!\n");
		return _W("");
	}

	return _W("HARD") + cString::ToStringW(alRunID) + sType;
}

tWString cLuxSaveHandler::GetHardModeSaveName(eLuxHardSaveType aType)
{
	tWString sPrefix = GetHardModeSavePrefix(mlHardModeRunId, aType);

	if (sPrefix.empty()) return _W("");

	return GetSaveName(sPrefix);
}

tWString cLuxSaveHandler::GetNewestHardModeSaveFile(const tWString& asFolder, int alRunID, eLuxHardSaveType aType)
{
	tWStringList lstFiles;

	tWString sMask = GetHardModeSavePrefix(alRunID, aType) + _W("_*.sav");

	cPlatform::FindFilesInDir(lstFiles, asFolder, sMask);

	if (lstFiles.empty()) return _W("");

	cDate newestDate;
	tWString sNewestFile;
	bool bFirst = true;

	for (tWStringListIt it = lstFiles.begin(); it != lstFiles.end(); ++it)
	{
		tWString sFile = *it;
		tWString sPath = asFolder + sFile;

		cDate fileDate = cPlatform::FileModifiedDate(sPath);

		if (bFirst || fileDate > newestDate)
		{
			bFirst = false;
			newestDate = fileDate;
			sNewestFile = sFile;
		}
	}

	return sNewestFile;
}

void cLuxSaveHandler::DeleteHardModeResumeFilesNewerThan(const tWString& asFolder, int alRunID, const tWString& asReferenceFile)
{
	if (asReferenceFile.empty()) return;

	tWString sReferencePath = asFolder + asReferenceFile;
	cDate referenceDate = cPlatform::FileModifiedDate(sReferencePath);

	tWStringList lstFiles;

	tWString sMask = GetHardModeSavePrefix(alRunID, eLuxHardSaveType_Resume) + _W("_*.sav");

	cPlatform::FindFilesInDir(lstFiles, asFolder, sMask);

	for (tWStringListIt it = lstFiles.begin(); it != lstFiles.end(); ++it)
	{
		tWString sFile = *it;
		tWString sPath = asFolder + sFile;

		cDate fileDate = cPlatform::FileModifiedDate(sPath);

		if (fileDate > referenceDate)
		{
			cPlatform::RemoveFile(sPath);
		}
	}
}

void cLuxSaveHandler::DeleteHardModeSaveFiles(int alRunID, eLuxHardSaveType aType)
{
	tWStringList lstFiles;

	tWString sMask = GetHardModeSavePrefix(alRunID, aType) + _W("_*.sav");

	cPlatform::FindFilesInDir(lstFiles, gpBase->msProfileSavePath, sMask);

	for (tWStringListIt it = lstFiles.begin(); it != lstFiles.end(); ++it)
	{
		cPlatform::RemoveFile(gpBase->msProfileSavePath + *it);
	}
}

//-----------------------------------------------------------------------

void cLuxSaveHandler::DeleteOldestSaveFiles(const tWString &asFolder, int alMax, tString asMask)
{
	//////////////////////////
	// Get save files
	tWStringList lstFiles;
	cPlatform::FindFilesInDir(lstFiles, asFolder, cString::To16Char(asMask) + _W("*.sav"));

	//////////////////////////
	// If more than max, delete the oldest. Continue until delete failed or size is below max.
	size_t lLastSize = 0;
	while( (int)lstFiles.size() >= alMax && lLastSize != lstFiles.size())
	{
		cDate oldestDate;
		tWStringListIt oldestIt = lstFiles.end();
		tWString sOldestPath;

		bool bFirst = true;

		//////////////////////////////////////////
		//Iterate the files and look for oldest
		for(tWStringListIt it = lstFiles.begin(); it != lstFiles.end(); ++it)
		{
			tWString sFile = *it;
			tWString sPath = asFolder + sFile;
			cDate fileDate = cPlatform::FileCreationDate(sPath);

			//Log(" '%s' date: %s\n", cString::To8Char(sFile).c_str(), fileDate.ToString().c_str());

			if(bFirst || fileDate < oldestDate)
			{
				bFirst = false;
				oldestDate = fileDate;
				sOldestPath = sPath;
				oldestIt = it;
			}
		}

		//////////////////////////////////////////
		//Delete the oldest file and remove from list.
		//Log("Oldest: '%s'\n", cString::To8Char(sOldestPath).c_str());
		lLastSize = lstFiles.size();
		if(oldestIt != lstFiles.end())
		{
			cPlatform::RemoveFile(sOldestPath);
			lstFiles.erase(oldestIt);
		}
	}

}

tWString cLuxSaveHandler::GetNewestSaveFile(const tWString &asFolder)
{
	//////////////////////////
	// Get save files
	tWStringList lstFiles;
	cPlatform::FindFilesInDir(lstFiles, asFolder, _W("*.sav"));

	if(lstFiles.empty()) return _W("");

	cDate newestDate;
	tWString sNewestFile;
	bool bFirst = true;

	//////////////////////////////////////////
	//Iterate the files and look for newest
	for(tWStringListIt it = lstFiles.begin(); it != lstFiles.end(); ++it)
	{
		tWString sFile = *it;
		tWString sPath = asFolder + sFile;
		cDate fileDate = cPlatform::FileModifiedDate(sPath);

		if(bFirst || fileDate > newestDate)
		{
			bFirst = false;
			newestDate = fileDate;
			sNewestFile = sFile;
		}
	}

	return sNewestFile;
}

//-----------------------------------------------------------------------

void cLuxSaveHandler::FlushPendingSaves()
{
	if (mSaveHandlerThreadClass.IsRunning()) mSaveHandlerThreadClass.ProcessPendingSaves();
}

