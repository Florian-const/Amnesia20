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

#include "LuxBase.h"

#include "LuxInputHandler.h"

#include "LuxMapHandler.h"
#include "LuxMapHelper.h"
#include "LuxMap.h"

#include "LuxDebugHandler.h"
#include "LuxSaveHandler.h"
#include "LuxScriptHandler.h"
#include "LuxHelpFuncs.h"
#include "LuxEffectRenderer.h"
#include "LuxMusicHandler.h"
#include "LuxSoundHandler.h"
#include "LuxMessageHandler.h"
#include "LuxEffectHandler.h"
#include "LuxJournal.h"
#include "LuxCompletionCountHandler.h"
#include "LuxGlobalDataHandler.h"
#include "LuxHintHandler.h"
#include "LuxConfigHandler.h"
#include "LuxPostEffects.h"
#include "LuxInsanityHandler.h"
#include "LuxProgressLogHandler.h"
#include "LuxLoadScreenHandler.h"

#include "LuxInventory.h"

#include "LuxCredits.h"

#include "LuxDemoEnd.h"

#include "LuxPreMenu.h"

#include "LuxMainMenu.h"

#include "LuxPlayer.h"

#include "LuxStaticProp.h"

#include "LuxProp_Object.h"
#include "LuxProp_SwingDoor.h"
#include "LuxProp_Lever.h"
#include "LuxProp_Wheel.h"
#include "LuxProp_Lamp.h"
#include "LuxProp_Photocell.h"
#include "LuxProp_MoveObject.h"
#include "LuxProp_Item.h"
#include "LuxProp_Chest.h"
#include "LuxProp_LevelDoor.h"
#include "LuxProp_Button.h"
#include "LuxProp_OilBarrel.h"
#include "LuxProp_EmotionStone.h"
#include "LuxProp_NPC.h"
#include "LuxProp_MultiSlider.h"

#include "LuxCritter_Bug.h"
#include "LuxCritter_Spider.h"

#include "LuxAreaNodes.h"
#include "LuxArea_Script.h"
#include "LuxArea_Flashback.h"
#include "LuxArea_Ladder.h"
#include "LuxArea_Liquid.h"
#include "LuxArea_Sticky.h"
#include "LuxArea_Insanity.h"
#include "LuxArea_Examine.h"
#include "LuxArea_Sign.h"
#include "LuxArea_Rope.h"
#include "LuxArea_Reverb.h"
#include "LuxArea_SlimeDamage.h"

#include "LuxEnemy_Grunt.h"
#include "LuxEnemy_WaterLurker.h"
#include "LuxEnemy_ManPig.h"

#include "LuxCommentaryIcon.h"
#include "LuxAchievementHandler_Local.h"
#include "LuxPlayTimeTracker.h"

#include <windows.h>
#undef Log
#undef ERROR

//////////////////////////////////////////////////////////////////////////
// GLOBAL FUNCTIONS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

#define kCurrentVersion_Main 1
#define kCurrentVersion_Minor 4

//-----------------------------------------------------------------------

extern tString gsSerialKey;

//-----------------------------------------------------------------------

eLuxAxis StringToAxis(const tString &asAxis)
{
	tString sLowAxis = cString::ToLowerCase(asAxis);

	if(sLowAxis == "x") return eLuxAxis_X;
	if(sLowAxis == "y") return eLuxAxis_Y;
	if(sLowAxis == "z") return eLuxAxis_Z;

	Error("Axis '%s' does not exist!\n", asAxis.c_str());

	return eLuxAxis_X;
}

//-----------------------------------------------------------------------

void LuxCalcGuiSetOffset(const cVector2f &avVirtualSizeIn, const cVector2f& avScreenSize, cVector2f& avOutSize, cVector2f & avOutOffset)
{
	////////////////////////
	// Verify resolution
	cVector2f vScreenResolution = avScreenSize;
	cVector2f vNullRes			= cVector2f(1920.0f, 1080.0f);
	if(vScreenResolution.x <= 0 || vScreenResolution.y <= 0) 
	{
		int lW = 0, lH = 0;
		cPlatform::GetDisplayResolution(0, lW, lH);
		if (lW > 0 && lH > 0)	vScreenResolution = cVector2f((float)lW, (float)lH);
		else					vScreenResolution = vNullRes;
	}

	////////////////////////
	// Compatibility (legacy)
	if (gpBase->GetHudLegacy())
	{
		float fWantedRatio = avVirtualSizeIn.x / avVirtualSizeIn.y;
		float fScreenRatio = vScreenResolution.x / vScreenResolution.y;
		float fScaleFactor = vScreenResolution.y / avVirtualSizeIn.y;

		if (fScreenRatio >= (4.0f / 3.0f) - kEpsilonf) 
		{
			float fAddX = avVirtualSizeIn.x * (fScreenRatio - fWantedRatio);
			avOutSize.x = avVirtualSizeIn.x + fAddX;
			avOutSize.y = avVirtualSizeIn.y;
			avOutOffset.x = fAddX * 0.5f;
			avOutOffset.y = 0.0f;
		}
		else
		{
			avOutSize = avVirtualSizeIn;
			avOutOffset = cVector2f(0, 0);
		}

		return;
	}

	////////////////////////
	// Calculate scaling
	float fsX			= vScreenResolution.x / avVirtualSizeIn.x;
	float fsY			= vScreenResolution.y / avVirtualSizeIn.y;
	float fScaleFactor  = cMath::Min(cMath::Min(fsX, fsY), 1.0f);

	////////////////////////
	// Scale
	avOutSize.x = vScreenResolution.x / fScaleFactor;
	avOutSize.y = vScreenResolution.y / fScaleFactor;

	////////////////////////
	// Fit
	float fCenter = 0.5f;
	avOutOffset.x = fCenter * (avOutSize.x - avVirtualSizeIn.x);
	avOutOffset.y = fCenter * (avOutSize.y - avVirtualSizeIn.y);
}

void LuxCalcGuiSetScreenOffset(const cVector2f &avVirtualSizeIn, cVector2f& avOutSize, cVector2f & avOutOffset)
{
	LuxCalcGuiSetOffset(avVirtualSizeIn, gpBase->mpEngine->GetGraphics()->GetLowLevel()->GetScreenSizeFloat(), avOutSize, avOutOffset);
}

//-----------------------------------------------------------------------

void ProgLog(eLuxProgressLogLevel aLevel, const tString& asMessage)
{
	gpBase->mpProgressLogHandler->AddLog(aLevel, asMessage);
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// CUSTOM STORY SETTINGS CONSTRUCTORS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

cLuxCustomStorySettings::cLuxCustomStorySettings()
{
}

cLuxCustomStorySettings::cLuxCustomStorySettings(cLuxCustomStorySettings* apStory)
{
	msStoryRootFolder = apStory->msStoryRootFolder;

	msName = apStory->msName;
	msAuthor = apStory->msAuthor;

	msDefaultExtraLanguage = apStory->msDefaultExtraLanguage;
	msExtraLangFilePrefix = apStory->msExtraLangFilePrefix;
	
	msMapsFolder = apStory->msMapsFolder;
	msStartMap = apStory->msStartMap;
	msStartPos = apStory->msStartPos;

	mbSupportsDifficultyLevels = apStory->mbSupportsDifficultyLevels;

	msInitCfgFile = apStory->msInitCfgFile;
	mbCSFullConversion = apStory->mbCSFullConversion;
}

cLuxCustomStorySettings::~cLuxCustomStorySettings()
{
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// CUSTOM STORY SETTINGS PUBLIC METHODS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

bool cLuxCustomStorySettings::CreateFromPath(const tWString& asPath)
{
	/////////////////////////////////////////////////////////////////
	// We must make sure this is a valid custom story: 
	//	- first checking if its a valid path,
	//	- then checking the custom_story_settings.cfg file
	//	- then checking if the data in the cfg file at least exists
	if(cPlatform::FolderExists(asPath)==false)
		return false;

	tString sErrorMsg;

	tWString sFile = cString::AddSlashAtEndW(asPath) + gpBase->GetAdditionalResourceRootIdentifier();
	bool bValid = false;

	cConfigFile* pCustomStoryCfg = hplNew(cConfigFile,(sFile));
	bValid = pCustomStoryCfg->Load();

	//Log("Loading Custom Stories: CFG '%s' loaded: %d \n", cString::To8Char(sFile).c_str(), bValid ? 1:0);

	if(bValid)
	{
		msStoryRootFolder = cString::AddSlashAtEndW(asPath);

		msMapsFolder = cString::To8Char(msStoryRootFolder) + pCustomStoryCfg->GetString("Main", "MapsFolder", "maps");
		msMapsFolder = cString::AddSlashAtEnd(msMapsFolder);

		msStartMap = pCustomStoryCfg->GetString("Main", "StartMap", "");
		msStartPos = pCustomStoryCfg->GetString("Main", "StartPos", "");

		mbSupportsDifficultyLevels = pCustomStoryCfg->GetBool("Main", "SupportsDifficultyLevels", false);

		msInitCfgFile = pCustomStoryCfg->GetStringW("Main", "InitCfgFile", _W(""));
		mbCSFullConversion = msInitCfgFile.empty() == false;
		msInitCfgFile = mbCSFullConversion ? msStoryRootFolder + msInitCfgFile : _W("");

		tWString sStartMapPath = cString::To16Char(msMapsFolder) + cString::To16Char(msStartMap);

		if(msStartMap=="" || cPlatform::FileExists(sStartMapPath)==false)
		{
			if(mbCSFullConversion == false)
			{
				sErrorMsg = "could not find start map";
				bValid = false;
			}
		}

		msName = cString::To16Char(pCustomStoryCfg->GetString("Main", "Name", ""));
		if (msName == _W(""))
		{
			msName = kTranslate("CustomStory", "NoName");
		}

		msAuthor = cString::To16Char(pCustomStoryCfg->GetString("Main", "Author", ""));
		if (msAuthor == _W(""))
		{
			msAuthor = kTranslate("CustomStory", "NoAuthor");
		}

		this->msImgFile = pCustomStoryCfg->GetString("Main", "ImgFile", "");
		msImgFile = msImgFile == "" ? msImgFile : cString::To8Char(msStoryRootFolder) + msImgFile;

		msExtraLangFilePrefix = pCustomStoryCfg->GetString("Main", "ExtraLangFilePrefix", "extra_");
		msDefaultExtraLanguage = pCustomStoryCfg->GetString("Main", "DefaultExtraLangFile", gpBase->msDefaultGameLanguage);

		Log("\n - CS Load Start - \n Root Folder '%s'\n MapFolder: '%s'\n Image: %s\n LanguageFile: %s \n Full Conversion: '%d' \n MainInitCfg: '%s'\n - CS Load Complete - \n", cString::To8Char(msStoryRootFolder).c_str(), msMapsFolder.c_str(), msImgFile.c_str(), msDefaultExtraLanguage.c_str(), mbCSFullConversion ? 1 : 0, cString::To8Char(msInitCfgFile).c_str());
	}
	else
	{
		sErrorMsg = "could not find custom_story_settings.cfg file or it was invalid";
	}

	if(bValid==false)
		Log("Error creating custom story from path \"%ls\" : %s.\n", asPath.c_str(), sErrorMsg.c_str());

	hplDelete(pCustomStoryCfg);

	return bValid;
}

//-----------------------------------------------------------------------

void cLuxCustomStorySettings::SetActive()
{
	cLuxCustomStorySettings* pStory = hplNew(cLuxCustomStorySettings,(this));
	
	gpBase->SetCustomStory(pStory);
}

//-----------------------------------------------------------------------

bool cLuxCustomStorySettings::StartGame()
{
	gpBase->mpMainMenu->SetWindowActive(eLuxMainMenuWindow_LastEnum);

	gpBase->mpInputHandler->ChangeState(eLuxInputState_Game);

	if (gpBase->GetDifficulty() == eLuxDifficultyLevel_Hard)
		gpBase->mpSaveHandler->SetHardModeRunID();

	gpBase->SetContainer("Default");
	gpBase->mpEngine->GetUpdater()->BroadcastMessageToAll(eUpdateableMessage_Reset);

	gpBase->mpProgressLogHandler->CreateAndResetLogFile();

	return gpBase->StartGame(msStartMap, msMapsFolder, msStartPos);
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// CONSTRUCTORS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

cLuxBase::cLuxBase()
{
	///////////////////////////////
	// Init pointers
	mpEngine = NULL;

	mpMainConfig = NULL;
	mpUserConfig = NULL;
	mpUserKeyConfig = NULL;
	mpDefaultUserKeyConfig = NULL;

	mpCustomStory = NULL;

	mpMenuCfg = NULL;
	mpGameCfg = NULL;
	mpDemoCfg = NULL;

	mpAchiDef  = NULL;
	mpAchiProg = NULL;

	mpCurrentMapLoading = NULL;

	///////////////////////////////
	// Init string
	msGameName = "";
	msCurrentLanguage = "";
	msRootFolder = _W("");

	///////////////////////////////
	// Init variables
	mbGameFullConversion = false;

	///////////////////////////////
	// Difficulty
	mCurrentDifficultyLevel = eLuxDifficultyLevel_Normal;
	mbAllowDifficultyLevels = false;
}

//-----------------------------------------------------------------------

cLuxBase::~cLuxBase()
{
	ExitEngine();

	if(mpCustomStory)
		hplDelete(mpCustomStory);
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// PUBLIC METHODS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

bool cLuxBase::Init(const tString &asCommandline)
{
	/////////////////////////////
	// Load Additional Resources
	if (!LoadAdditionalResourcesSettings())
		return false;

	/////////////////////////////
	// Parse the command line
	if(ParseCommandLine(asCommandline)==false) return false;
	Log("Command-Line----------------------------------------\n");
	Log("\t Parsed string: '%s'.\n", asCommandline.c_str());
	Log("\n");

	/////////////////////////////
	// Init basic app and engine stuff
	if(InitApp()==false) return false;

	/////////////////////////////
	// Load the config files
	if(InitMainConfig()==false) return false;

	Log("Version %d.%d \n",kCurrentVersion_Main, kCurrentVersion_Minor);
	Log("\n");
	
	/////////////////////////////
	// Init the engine
	if(InitEngine()==false) return false;

	/////////////////////////////
	// Check so all needed features are supported
	if(CheckFeatureSupport()==false) return false;

	/////////////////////////////
	// Init the game data and structures
	if(InitGame()==false) return false;

	/////////////////////////////
	// Init sound effects
	if (InitEnvSound() == false)
		Error("Failed to initialize environmental sound!\n");

	//////////////////////////
	// Start premenu
	if(mbShowPreMenu && mbShowMenu)
	{
		SetContainer("PreMenu");
	}
	//////////////////////////
	// Start menu
	else if(mbShowMenu)
	{
		///////////////////////////////////////
		// Draw loading screen
		mpLoadScreenHandler->DrawMenuScreen();

		SetContainer("MainMenu");
	}
	//////////////////////////
	// Start game directly and create default profile
	else
	{
		//Create (if not existing) and set profile.
		tWString sProfile = DeveloperMode() ? msDevProfileName : msDefaultProfileName;
		CreateProfile(sProfile);
		SetProfile(sProfile);

		//Load user config
		if(InitUserConfig()==false) return false;
		
		//Unlock input if not in window
		if (mpDebugHandler->GetDebugWindowActive() == false)
		{
			if (mpConfigHandler->mDisplayMode != eDisplayMode_Fullscreen)
			{
				mpEngine->GetInput()->GetLowLevel()->LockInput(true);
			}
			mpEngine->GetInput()->GetLowLevel()->RelativeMouse(true);
		}

		//Load map and start game.
		if (DeveloperMode())
		{
			if (!StartGameDev()) 
				return false;
		}
		else
		{
			if (!StartGame("", "", "")) 
				return false;
		}
	}

	
	//////////////////////////
	//The init is over
	InitOver();
		
	return true;
}

//-----------------------------------------------------------------------

void cLuxBase::Exit()
{
	if(mbSaveConfigAtExit)
		SaveConfig();

	ExitGame();
	ExitConfig();
}

//-----------------------------------------------------------------------

void cLuxBase::Run()
{
	mpEngine->Run();
}

void cLuxBase::Reset()
{
	mpEngine->GetUpdater()->BroadcastMessageToAll(eUpdateableMessage_Reset);
}

//-----------------------------------------------------------------------

void cLuxBase::Relaunch(const tWString& asArgs)
{
	if (cPlatform::RunCloneProgram(asArgs))
		mpEngine->Exit();
	else
		Error("Relaunch failed.");
}

//-----------------------------------------------------------------------

void cLuxBase::RunModuleMessage(eLuxUpdateableMessage aMessage, void * apData)
{
	for(size_t i=0; i<mvModules.size(); ++i)
	{
		iLuxUpdateable *pModule = mvModules[i];

		pModule->LuxRunMessage(aMessage, apData);
	}
}

bool cLuxBase::StartGame(const tString& asFile, const tString& asFolder, const tString& asStartPos)
{
	///////////////////////////////////////
	// Draw loading screen
	mpLoadScreenHandler->DrawMenuScreen();

	///////////////////
	//Reset everything
	mpEngine->GetUpdater()->BroadcastMessageToAll(eUpdateableMessage_Reset);
	mpProgressLogHandler->CreateAndResetLogFile();

	///////////////////
	//Get map file
	tString sMapFile = asFile;
	if(sMapFile == "")
	{
		if(mpCustomStory)
			sMapFile = mpCustomStory->msStartMap;
		else
			sMapFile = mpUserConfig->GetString("Map","File","");

		if(sMapFile == "") sMapFile = msStartMapFile;
	}

	///////////////////
	//Get map folder
	tString sMapFolder = asFolder;
	if(sMapFolder == "")
	{
		if(mpCustomStory)
			sMapFolder = mpCustomStory->msMapsFolder;
		else
			sMapFolder = mpUserConfig->GetString("Map","Folder","");

		if(sMapFolder == "") sMapFolder = msStartMapFolder;
	}

    mpMapHandler->SetMapFolder(sMapFolder);

	///////////////////
	//Get start pos
    tString sStartPos = asStartPos;
	if(sStartPos == "")
	{
		if(mpCustomStory)
			sStartPos = mpCustomStory->msStartPos;
		else
			sStartPos = mpUserConfig->GetString("Map","StartPos","");

		if(sStartPos == "") sStartPos = msStartMapPos;

	}

	//////////////////
	//Global script
	mpGlobalDataHandler->LoadAndInitGlobalScript();
	
	//////////////////
	//Load map
	cLuxMap *pMap = mpMapHandler->LoadMap(sMapFile, true);
	mpMapHandler->SetCurrentMap(pMap, true, true, sStartPos);
	
	///////////////////
	//Send message that game has been started.
	RunModuleMessage(eLuxUpdateableMessage_OnGameStart, NULL);

	return true;
}

//-----------------------------------------------------------------------

bool cLuxBase::StartGameDev()
{
	tWString sRoot = cPlatform::FindParentDirectoryContainingFile(cString::To16Char(msDevMap), msAdditionalResourcesRootIdentifier);

	if (!sRoot.empty())
	{
		cLuxCustomStorySettings* pStory = hplNew(cLuxCustomStorySettings, ());

		if (!pStory->CreateFromPath(sRoot))
		{
			hplDelete(pStory);
			Error("Could not start custom story for developer mode!\n");
			return false;
		}

		SetCustomStory(pStory);

		Log("Custom story for dev mode: %s\n", cString::To8Char(sRoot).c_str());
	}
	else
	{
		tWString sMapDir = cString::GetFilePathW(cString::To16Char(msDevMap));
		mpEngine->GetResources()->AddResourceDir(sMapDir, false);
	}

	mpLoadScreenHandler->DrawMenuScreen();

	mpEngine->GetUpdater()->BroadcastMessageToAll(eUpdateableMessage_Reset);
	mpProgressLogHandler->CreateAndResetLogFile();

	if (mpCustomStory)
		mpMapHandler->SetMapFolder(mpCustomStory->msMapsFolder);

	mpGlobalDataHandler->LoadAndInitGlobalScript();

	cLuxMap* pMap = mpMapHandler->LoadMap(msDevMap, true);

	if (!pMap)
		return false;

	mpMapHandler->SetCurrentMap(pMap, true, true, "");

	RunModuleMessage(eLuxUpdateableMessage_OnGameStart, NULL);

	return true;
}

//-----------------------------------------------------------------------

bool cLuxBase::StartCustomStory()
{
	if (mpCustomStory == NULL) return false;
	return mpCustomStory->StartGame();
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// PRIVATE METHODS
//////////////////////////////////////////////////////////////////////////

//#define LOG_CRC 0

//-----------------------------------------------------------------------

static tWString GetModRootFolderFallback(const tWString& asPath)
{
	if (asPath.empty()) return _W("");

	tWString s = asPath;
	for (auto& ch : s) if (ch == L'/') ch = L'\\';

	size_t p = s.find_last_of(L'\\');

	if (p == tWString::npos)
		return cString::AddSlashAtEndW(cPlatform::GetWorkingDir());

	if (p == 0)
		return _W("\\");

	s.erase(p);

	size_t q = s.find_last_of(L'\\');
	tWString last = (q == tWString::npos) ? s : s.substr(q + 1);
	if (cString::ToLowerCaseW(last) == _W("config"))
	{
		if (q == tWString::npos)
			return cString::AddSlashAtEndW(cPlatform::GetWorkingDir());

		s.erase(q + 1);
	}
	else
	{
		if (!s.empty() && s.back() != L'\\')
			s.push_back(L'\\');
	}

	return s;
}

bool cLuxBase::ParseCommandLine(const tString &asCommandline)
{
	//////////////////////////
	// Debug
	// 
	// if(!asCommandline.empty())
	// while (!IsDebuggerPresent()) Sleep(50);

	tString sCommandline = asCommandline;

	if (sCommandline.size() >= 2 && sCommandline.front() == '"' && sCommandline.back() == '"')
	{
		sCommandline = sCommandline.substr(1, sCommandline.size() - 2);
	}

	msDefaultInitConfigFile = _W("config/main_init.cfg");
	msInitConfigFile = msDefaultInitConfigFile;
	msRootFolder = _W("");

	mbDeveloperMode = false;
	mbGameFullConversion = false;

	//////////////////////////////////
	//Main Init config file
	if (sCommandline == "")
	{
		//The Dark Descent
		msInitConfigFile = msDefaultInitConfigFile;
	}
	else if (cString::GetFileExt(sCommandline) == "map")
	{
		//Developer mode
		mbDeveloperMode = true;
		msDevMap = sCommandline;

		tWString sRoot = cPlatform::FindParentDirectoryContainingFile(cString::To16Char(msDevMap), msAdditionalResourcesRootIdentifier);

		if (sRoot.empty())
			return true;

		// Check if a full conversion
		cConfigFile cfg(sRoot + msAdditionalResourcesRootIdentifier);

		if (!cfg.Load())
			return false;

		tWString sInitCfg = cfg.GetStringW("Main", "InitCfgFile", _W(""));

		if (!sInitCfg.empty())
		{
			msRootFolder = sRoot;
			msInitConfigFile = sRoot + sInitCfg;

			if (!cPlatform::FileExists(msInitConfigFile))
				return false;

			mbGameFullConversion = true;
		}
	}
	else
	{
		//Full Conversion
		msInitConfigFile = cString::To16Char(sCommandline);
		msRootFolder = cPlatform::FindParentDirectoryContainingFile(msInitConfigFile, msAdditionalResourcesRootIdentifier);

		if (msRootFolder.empty())
			msRootFolder = GetModRootFolderFallback(msInitConfigFile);

		if (msRootFolder.empty())
		{
			Error("Could not find full conversion root!\n");
			return false;
		}

		mbGameFullConversion = true;

		Log("Full Conversion Root Folder: %s\n", cString::To8Char(msRootFolder).c_str());
	}
	return true;
}

//-----------------------------------------------------------------------

#include "LuxBasePersonal.h"

//-----------------------------------------------------------------------

bool cLuxBase::InitApp()
{
	tString  sRoot8		= cString::To8Char(msRootFolder);
	tWString sRoot16	= msRootFolder;

	// We load this HERE so the "userdir" magic can work
	tWString sPersonalDir = cPlatform::GetSystemSpecialPath(eSystemPath_Personal);

	/////////////////////////
	// Load the Init file
	cConfigFile *pInitCfg = hplNew(cConfigFile, (msInitConfigFile ));

	if(pInitCfg->Load()==false){
		msErrorMessage =_W("Could not load main init file: ")+msInitConfigFile;
		return false;
	}
	
	//Set the name of the folder (in Lux) that all save stuff will be put.
	msMainSaveFolder = pInitCfg->GetStringW("Directories","MainSaveFolder",_W(""));
	
	/////////////////////////////
	//Config file paths

	// User Config
	tWString sUserConfig = pInitCfg->GetStringW("ConfigFiles", "DefaultUserSettings", _W(""));
	msDefaultUserConfigPath = pInitCfg->ResolveConfigPathW(sRoot16, sUserConfig);

	// Default User Keys
	tWString sUserKeys = pInitCfg->GetStringW("ConfigFiles", "DefaultUserKeysSDL2", pInitCfg->GetStringW("ConfigFiles", "DefaultUserKeys", _W("")));
	msDefaultUserKeyConfigPath = pInitCfg->ResolveConfigPathW(sRoot16, sUserKeys);

	// Default Main Settings
	tWString sMainSettings = pInitCfg->GetStringW("ConfigFiles", "DefaultMainSettingsSDL2", pInitCfg->GetStringW("ConfigFiles", "DefaultMainSettings", _W("")));
	msDefaultMainConfigPath = pInitCfg->ResolveConfigPathW(sRoot16, sMainSettings);

	/////////////////////////////
	// Handle empty entries

	if(msDefaultUserKeyConfigPath.empty() || msDefaultMainConfigPath.empty())
	{
		if(msInitConfigFile != msDefaultInitConfigFile)
		{
			cConfigFile *pInitCfgDefaults = hplNew(cConfigFile, (msDefaultInitConfigFile));
			
			/////
			// Failed to load Main Init
			if(pInitCfgDefaults->Load()==false)
			{
				msErrorMessage =_W("Could not load default main init file: ")+msDefaultInitConfigFile;
				hplDelete(pInitCfgDefaults);
				hplDelete(pInitCfg);
				return false;
			}

			/////
			// Missing cfg files definitions
			tWString sMissingCfg = _W("The following 'ConfigFiles' path entries were not defined in ") + msInitConfigFile;

			if(msDefaultMainConfigPath.empty())
			{
				sMissingCfg += _W("\n - DefaultMainSettings or DefaultMainSettingsSDL2");
				
				tWString sMainSettings =	pInitCfgDefaults->GetStringW("ConfigFiles", "DefaultMainSettingsSDL2",
											pInitCfgDefaults->GetStringW("ConfigFiles", "DefaultMainSettings", _W("")));

				msDefaultMainConfigPath = pInitCfgDefaults->ResolveConfigPathW(_W(""), sMainSettings);
			}

			if(msDefaultUserKeyConfigPath.empty())
			{
				sMissingCfg += _W("\n - DefaultUserKeys or DefaultUserKeysSDL2");

				tWString sUserKeys =	pInitCfgDefaults->GetStringW("ConfigFiles", "DefaultUserKeysSDL2",
										pInitCfgDefaults->GetStringW("ConfigFiles", "DefaultUserKeys", _W("")));

				msDefaultUserKeyConfigPath = pInitCfgDefaults->ResolveConfigPathW(_W(""), sUserKeys);
			}

			sMissingCfg += _W("\nGame defaults will be used");
			
			hplDelete(pInitCfgDefaults);

			/////
			// Create Warning Message
			if(msDefaultMainConfigPath.empty()==false && msDefaultUserKeyConfigPath.empty()==false)
			{
				cPlatform::CreateMessageBox(eMsgBoxType_Warning, _W("Warning"), sMissingCfg.c_str());
			}
		}
		
		if(msDefaultMainConfigPath.empty() || msDefaultUserKeyConfigPath.empty())
		{
			msErrorMessage = _W("Could not load default settings files:");

			if (msDefaultMainConfigPath.empty())
			{
				msErrorMessage += _W("\n - DefaultMainSettings");
			}

			if (msDefaultUserKeyConfigPath.empty())
			{
				msErrorMessage += _W("\n - DefaultUserKeys");
			}

			hplDelete(pInitCfg);

			return false;
		}
	}

	msGameConfigPath		= pInitCfg->ResolveConfigPathW(sRoot16, pInitCfg->GetStringW("ConfigFiles", "Game", _W("")));
	msMenuConfigPath		= pInitCfg->ResolveConfigPathW(sRoot16, pInitCfg->GetStringW("ConfigFiles", "Menu", _W("")));
	msPreMenuConfigPath		= pInitCfg->ResolveConfigPathW(sRoot16, pInitCfg->GetStringW("ConfigFiles", "PreMenu", _W("")));
	msDemoConfigPath		= pInitCfg->ResolveConfigPathW(sRoot16, pInitCfg->GetStringW("ConfigFiles", "Demo", _W("")));

	msResourceConfigPath	= pInitCfg->ResolveConfigPath(sRoot8, pInitCfg->GetString("ConfigFiles", "Resources", ""));
	msMaterialConfigPath	= pInitCfg->ResolveConfigPath(sRoot8, pInitCfg->GetString("ConfigFiles", "Materials", ""));

	msDefaultBaseLanguage	= pInitCfg->GetString("ConfigFiles", "DefaultBaseLanguage", "");
	msDefaultGameLanguage	= pInitCfg->GetString("ConfigFiles", "DefaultGameLanguage", "");

	msBaseLanguageFolder	= pInitCfg->GetString("Directories", "BaseLanguageFolder", "");
	msGameLanguageFolder	= pInitCfg->GetString("Directories", "GameLanguageFolder", "");

	////////////////////////////////
	// Special case for .lang files
	{
		tString sCandidateBase = sRoot8 + msBaseLanguageFolder + msDefaultBaseLanguage;
		tString sCandidateGame = sRoot8 + msGameLanguageFolder + msDefaultGameLanguage;

		if (cPlatform::FileExists(cString::To16Char(sCandidateBase)))
		{
			msBaseLanguageFolder = sRoot8 + msBaseLanguageFolder;
		}

		if (cPlatform::FileExists(cString::To16Char(sCandidateGame)))
		{
			msGameLanguageFolder = sRoot8 + msGameLanguageFolder;
		}

		////////////////
		// Mods may be missing base lang entries from the main game
		if (msInitConfigFile != msDefaultInitConfigFile)
		{
			cConfigFile* pLuxInitCfg = hplNew(cConfigFile, (msDefaultInitConfigFile));

			if(pLuxInitCfg->Load())
			{
				msLuxBaseLanguage = pLuxInitCfg->GetString("ConfigFiles", "DefaultBaseLanguage", "");
				msLuxBaseLanguageFolder = pLuxInitCfg->GetString("Directories", "BaseLanguageFolder", "");

				msLuxGameLanguage = pLuxInitCfg->GetString("ConfigFiles", "DefaultGameLanguage", "");
				msLuxGameLanguageFolder = pLuxInitCfg->GetString("Directories", "GameLanguageFolder", "");
			}
		}
	}

	/////////////
	// Custom Stories Scope
	if (!pInitCfg->GetBool("Variables", "ShowLocalCustomStoriesOnly", false))
	{
		msCustomStoryPath[eLuxCustomStoriesScope_Global] = pInitCfg->GetString("Directories", "CustomStoryPath", "");
		msCustomStoryPath[eLuxCustomStoriesScope_Workshop] = cString::To8Char(GetWorkShopPath(57300));
	}
	if (msInitConfigFile != msDefaultInitConfigFile)
	{
		msCustomStoryPath[eLuxCustomStoriesScope_Local] = sRoot8 + pInitCfg->GetString("Directories", "CustomStoryPath", "");
	}

	/////////////
	// Variables
	msGameName = pInitCfg->GetString("Variables","GameName","");
	mbAllowDifficultyLevels = pInitCfg->GetBool("Variables", "AllowDifficultyLevels", pInitCfg->GetBool("Variables", "AllowHardMode", false));
	mbAllowCustomStories = pInitCfg->GetBool("Variables", "AllowCustomStories", true);

	/////////////
	// Start map
	msStartMapFile = pInitCfg->GetString("StartMap","File","");
	msStartMapFolder = pInitCfg->ResolveConfigPath(sRoot8, pInitCfg->GetString("StartMap", "Folder", ""));
	msStartMapPos = pInitCfg->GetString("StartMap","Pos","");

	//Delete the config file
	hplDelete(pInitCfg);
	
	//////////////////////////////
    //Set up the directories to be created
    tWStringVec vDirs;
    hpl::SetupBaseDirs(vDirs, PERSONAL_RELATIVEGAME_PARENT, msMainSaveFolder);

    //Create directories	
    hpl::CreateBaseDirs(vDirs, sPersonalDir);

	//Set the base directory from which all saving will take place.
	msBaseSavePath = cString::AddSlashAtEndW(sPersonalDir + PERSONAL_RELATIVEROOT PERSONAL_RELATIVEGAME_PARENT + msMainSaveFolder);

	if (!cPlatform::FolderExists(msBaseSavePath))
	{
		Error("\nCould not create base save directory '%s'.\nPersonal directory: '%s'\nMain save folder: '%s'\n\n",
			cString::To8Char(msBaseSavePath).c_str(), cString::To8Char(sPersonalDir).c_str(), cString::To8Char(msMainSaveFolder).c_str());

		msErrorMessage = _W("Could not create the game's save directory:\n") + msBaseSavePath;

		return false;
	}

	//Set Crash flag file path
	msCrashFlagPath = msBaseSavePath + _W("crash_flag");
	msFirstStartFlagPath = msBaseSavePath + _W("first_start_flag");

	/////////////////////////
	//Set up log file locations
	SetLogFile(msBaseSavePath + _W("hpl.log"));
	SetUpdateLogFile(msBaseSavePath + _W("hpl_update.log"));

	return true;
}

//-----------------------------------------------------------------------

bool cLuxBase::CheckFeatureSupport()
{
	iLowLevelGraphics *pLowLevelGfx = mpEngine->GetGraphics()->GetLowLevel();

	///////////////////////////////
	// Features
	{
		if(pLowLevelGfx->GetCaps(eGraphicCaps_ShaderModel_2)==0)
		{
			msErrorMessage = _W("Shader model 2 not supported! Make sure your graphic card drivers are up to date!\n");
			return false;
		}

		if(pLowLevelGfx->GetCaps(eGraphicCaps_MaxDrawBuffers)<4)
		{
			msErrorMessage = _W("Not enough drawbuffers supported! Make sure your graphic card drivers are up to date!\n");
			return false;
		}

		if(pLowLevelGfx->GetCaps(eGraphicCaps_PackedDepthStencil)==0)
		{
			msErrorMessage = _W("Packed Depth and Stencil not supported! Make sure your graphic card drivers are up to date!\n");
			return false;
		}
	}
	
	return true;
}

//-----------------------------------------------------------------------

cConfigFile* cLuxBase::LoadConfigFile(const tWString& asDefaultPath, const tWString& asWantedPath, bool abForceLoadDefault, bool *abDidLoadDefault)
{
	cConfigFile *pConfig;
	bool bLoadedWantedPath = false;

	//////////////////////
	//Check if wanted exist and created config using existing file
	if(abForceLoadDefault==false && cPlatform::FileExists(asWantedPath))
	{
		pConfig = hplNew( cConfigFile, (asWantedPath) );
		bLoadedWantedPath = true;
	}
	else
	{
		pConfig = hplNew( cConfigFile, (asDefaultPath) );
	}

	////////////////////////////////////
	// Load the settings config file
	if(pConfig->Load()==false)
	{
		msErrorMessage = _W("Failed to load config file! ")+pConfig->GetFileLocation();
		return NULL;
	}

	//Set correct path for saving.
	if(bLoadedWantedPath==false)
	{
		pConfig->SetFileLocation(asWantedPath);
	}
	if (abDidLoadDefault) {
		*abDidLoadDefault = !bLoadedWantedPath;
	}

	return pConfig;
}

//-----------------------------------------------------------------------

bool cLuxBase::InitMainConfig()
{
	/////////////////////////////////////////////////
	// Load the main settings
	const tWString sMainConfigFile = DeveloperMode() ?		_W("dev_main_settings.cfg"):
															_W("main_settings.cfg");

	const tWString sDefaultConfigFile = DeveloperMode() ?	_W("config/default_dev_main_settings.cfg"): 
															msDefaultMainConfigPath;

	mpMainConfig = LoadConfigFile(sDefaultConfigFile, msBaseSavePath + sMainConfigFile, false);

	if(mpMainConfig==NULL) return false;

	//Load some basic variables
	mbSaveConfigAtExit = mpMainConfig->GetBool("Main","SaveConfig",true);
	mbExitMenuDirectly = mpMainConfig->GetBool("Main","ExitMenuDirectly",false);
	
	msDefaultProfileName = mpMainConfig->GetStringW("Main", "DefaultProfileName", _W(""));
	msDevProfileName = DEV_PROFILE;

	mbShowPreMenu = mpMainConfig->GetBool("Main", "ShowPreMenu", true);
	mbShowMenu	  = mpMainConfig->GetBool("Main", "ShowMenu",true);

	mbSkipLegacy_HUD = mpMainConfig->GetBool("HeadUpDisplay", "SkipLegacy", false);

	SetUpdateLogActive(mpMainConfig->GetBool("Main","UpdateLogActive", true));

	////////////////////////////////////
	// Load the game config file
	mpGameCfg = hplNew( cConfigFile, (msGameConfigPath) );
	if(mpGameCfg->Load()==false)
	{
		msErrorMessage = _W("Failed to load game config file!");
		return false;
	}

	////////////////////////////////////
	// Load the menu config file
	mpMenuCfg = hplNew( cConfigFile, (msMenuConfigPath) );

	if(mpMenuCfg->Load()==false)
	{
		msErrorMessage = _W("Failed to load menu config file!");
		return false;
	}

	////////////////////////////////////
	// Load the demo config file
	mpDemoCfg = hplNew( cConfigFile, (msDemoConfigPath) );
	if(mpDemoCfg->Load()==false)
	{
		mpDemoCfg = NULL;
	}

	///////////////////////////////////
	// Create and init config handler
	mpConfigHandler = hplNew(cLuxConfigHandler,());
	mpConfigHandler->LoadMainConfig();

	return true;
}

bool cLuxBase::InitUserConfig()
{
	////////////////////////////////////////////////
	// Clear previous config
	if(mpUserConfig) 
		hplDelete(mpUserConfig);

	if(mpUserKeyConfig) 
		hplDelete(mpUserKeyConfig);

	if (mpDefaultUserKeyConfig)
		hplDelete(mpDefaultUserKeyConfig);

	mpUserConfig = NULL;
	mpUserKeyConfig = NULL;
	mpDefaultUserKeyConfig = NULL;

	/////////////////////////////////////////////////
	// Load default key configuration
	mpDefaultUserKeyConfig = hplNew(cConfigFile, (msDefaultUserKeyConfigPath));

	if (mpDefaultUserKeyConfig->Load() == false)
	{
		msErrorMessage = _W("Failed to load default user key configuration: ") + msDefaultUserKeyConfigPath;

		hplDelete(mpDefaultUserKeyConfig);
		mpDefaultUserKeyConfig = NULL;

		return false;
	}

	////////////////////////////////////////////////
	// Check if a valid profile is set
	if(msProfileName.empty())
		return false;
	
	/////////////////////////////////////////////////
	// Load the user settings
	mpUserConfig = LoadConfigFile(msDefaultUserConfigPath, msMainProfileSavePath +_W("user_settings.cfg") );
	if(mpUserConfig==NULL) return false;

	/////////////////////////
	//Load user key config
	bool bDidLoadDefault;
	mpUserKeyConfig = LoadConfigFile(msDefaultUserKeyConfigPath, msMainProfileSavePath +_W("user_keys.cfg") , false, &bDidLoadDefault);
	if(mpUserKeyConfig==NULL) return false;

#ifdef __APPLE__
	// Heinous kludge to get a default Mac keyboard shortcut without relying on different config files.
	if (bDidLoadDefault) {
		mpUserKeyConfig->SetString("Attack", "Secondary", "Keyboard::LeftMeta");
	}
#endif
	/////////////////////////
	//Let all modules load user config.
	RunModuleMessage(eLuxUpdateableMessage_LoadUserConfig);

	InitAchievements_Local(msBaseSavePath, msMainProfileSavePath);

	return true;
}

void cLuxBase::ExitConfig()
{
	hplDelete(mpConfigHandler);

	Log(" Deleting config files.\n");

	hplDelete(mpMainConfig);

	if(mpUserConfig) 
		hplDelete(mpUserConfig);

	if(mpUserKeyConfig) 
		hplDelete(mpUserKeyConfig);

	if (mpDefaultUserKeyConfig)
		hplDelete(mpDefaultUserKeyConfig);

	hplDelete(mpGameCfg);
	hplDelete(mpMenuCfg);

	if(mpDemoCfg)
		hplDelete(mpDemoCfg);
}

//-----------------------------------------------------------------------

void cLuxBase::SaveConfig()
{
	/////////////////////////////////////
	//Save all stuff
	mpConfigHandler->SaveMainConfig();

	//////////////////////////////////
	//Make other modules save too!
	RunModuleMessage(eLuxUpdateableMessage_SaveMainConfig);
	if(mpUserConfig) RunModuleMessage(eLuxUpdateableMessage_SaveUserConfig);

	/////////////////////
	// Main variables
	mpMainConfig->SetBool("Main", "ShowMenu", mbShowMenu);
	mpMainConfig->SetBool("Main", "ShowPreMenu", mbShowPreMenu);

	mpMainConfig->SetBool("Main","UpdateLogActive",GetUpdateLogActive());

	///////////////////////
	//Save the config files
	Log(" Saving main config.\n");
	mpMainConfig->Save();
	if(mpUserConfig)
	{
		Log(" Saving user config.\n");
		mpUserConfig->Save();
		if(mpUserKeyConfig)
			mpUserKeyConfig->Save();
	}
}

//-----------------------------------------------------------------------

void cLuxBase::SetContainer(const tString& asContainer)
{
	const tString sCurrentContainer = mpEngine->GetUpdater()->GetCurrentContainerName();

	//Log("Changing container from '%s' to '%s'", sCurrentContainer.c_str(), asContainer.c_str());

	if	(asContainer == "Journal" ||	asContainer == "Inventory" || 
		(asContainer == "MainMenu" && sCurrentContainer != "Credits"))
	{
		mpHelpFuncs->CreateAndBlurScreenCapture(true);
	}

	mpEngine->GetUpdater()->SetContainer(asContainer);
}

//-----------------------------------------------------------------------

int CalculateDepthDiv(int alAoSamples, int alTranspQ, cVector2l vRes)
{
	if (alTranspQ == 2 && alAoSamples >= 16)
		return (vRes.x * vRes.y >= 3840 * 2160) ? 2 : 1;

	if (alTranspQ == 0 && alAoSamples < 8)
		return 4;

	return 2;
}

bool cLuxBase::InitEngine()
{
	//////////////////////////////////////////////////////////////////
	//Prepare to init, create crash_flag just in case it actually crashes :)
	// Skip this now that we have a launcher.
	//RaiseCrashFlag();
	
	//////////////////////
	// Init Variables
	cEngineInitVars vars;
	
	cVector2l vScreenSize = mpConfigHandler->mvScreenSize;
	vars.mGraphics.mvScreenSize = vScreenSize;
	vars.mGraphics.mlDisplay = mpConfigHandler->mlDisplay;
	vars.mGraphics.mDisplayMode = mpConfigHandler->mDisplayMode;
	vars.mGraphics.msWindowCaption = msGameName + " Loading...";

	//////////////////////
	// Sound Setup
	vars.mSound.mlSoundDeviceID = mpConfigHandler->mlSoundDevID;
	vars.mSound.mlMaxChannels = mpConfigHandler->mlMaxSoundChannels;
	vars.mSound.mlStreamBufferCount = mpConfigHandler->mlSoundStreamBuffers;
	vars.mSound.mlStreamBufferSize = mpConfigHandler->mlSoundStreamBufferSize;
	vars.mSound.mbUseHRTF = mpConfigHandler->mbHRTF;

	// Sound device filter set here (if needed)
#if defined(_WIN32)
	iLowLevelSound::SetSoundDeviceNameFilter("software");
#endif
	
	//////////////////////
	// Shadow Quality
	iRenderer::SetShadowMapQuality((eShadowMapQuality)mpConfigHandler->mlShadowQuality);
	iRenderer::SetShadowMapResolution((eShadowMapResolution)mpConfigHandler->mlShadowRes);
	
	//////////////////////
	// Parallax Quality
	iRenderer::SetParallaxQuality((eParallaxQuality)mpConfigHandler->mlParallaxQuality);
	iRenderer::SetParallaxEnabled(mpConfigHandler->mbParallaxEnabled);

	//////////////////////
	// Transparency Quality
	int lTranspQuality = cMath::Clamp(mpConfigHandler->mlTranspQuality, 1, 3);
	
	mpConfigHandler->mbWaterRelfection =		lTranspQuality > 1;
	mpConfigHandler->mbLightsAffectTranslucent= lTranspQuality > 1;
	mpConfigHandler->mbParticleCollisions =		lTranspQuality > 2;
	iRenderer::SetWaterUseSceneDepth(			lTranspQuality > 2);
	iRenderer::SetTranslucentUseSceneDepth(		lTranspQuality > 2);
	
	//////////////////////
	// Refraction Quality
	int lRefraction = cMath::Clamp(mpConfigHandler->mlRefraction, 0, 3);
	iRenderer::SetRefractionEnabled(			lRefraction > 0);
	iRenderer::SetRefractionEdgeCheckEnabled(	lRefraction > 1);
	iRenderer::SetRefractionColorShiftEnabled(	lRefraction > 2);

	//////////////////////
	// SSAO Quality
	int lSSAOSamples = mpConfigHandler->mlSSAOSamples;
	cRendererDeferred::SetSSAONumOfSamples(lSSAOSamples);
	cRendererDeferred::SetSSAOLoaded(mpConfigHandler->mbSSAOActive);
	bool bSsaoRangeCheck = mpConfigHandler->mbSSAORangeCheck;
	cRendererDeferred::SetSSAORangeCheck(bSsaoRangeCheck);

	if (!bSsaoRangeCheck)
	{
		cRendererDeferred::SetSSAOScatterLengthMul(0.2f);
		cRendererDeferred::SetSSAOScatterLengthMin(0.015f);
		cRendererDeferred::SetSSAOScatterLengthMax(0.13f);
		cRendererDeferred::SetSSAODepthDiffMul(1.5f);
		cRendererDeferred::SetSSAOSkipEdgeLimit(3.0f);
		cRendererDeferred::SetSSAOExp(1.0f);
		cRendererDeferred::SetSSAOIntensity(1.0f);
	}

	//////////////////////
	// Depth Quality
	int lW, lH; cPlatform::GetDisplayResolution(0, lW, lH);
	vScreenSize = (vScreenSize.x > 0 && vScreenSize.y > 0) ? vScreenSize : cVector2l(lW, lH);
	iRenderer::SetDepthSizeDiv(CalculateDepthDiv(lSSAOSamples, lTranspQuality, vScreenSize));

	//////////////////////
	// Deferred Setup
	cRendererDeferred::SetGBufferType((eDeferredGBuffer)mpMainConfig->GetInt("Graphics","GBufferType", eDeferredGBuffer_64Bit));
	cRendererDeferred::SetNumOfGBufferTextures(mpMainConfig->GetInt("Graphics","NumOfGBufferTextures", kMaxDrawColorBuffers));
	cRendererDeferred::SetOcclusionTestLargeLights(mpConfigHandler->mbOcclusionTestLights);

	iLowLevelGraphics::SetForceShaderModel3And4Off(mpConfigHandler->mbForceShaderModel3And4Off);

	//////////////////////
	// Resources Setup
	cResources::SetForceCacheLoadingAndSkipSaving(mpConfigHandler->mbForceCacheLoadingAndSkipSaving);
	cResources::SetCreateAndLoadCompressedMaps(false);
    
	/////////////////////////
	// Create the engine
	mpEngine = CreateHPLEngine(eHplAPI_OpenGL, eHplSetup_All, &vars);
	
	/////////////////////////
	// Sync whatever SDL resolved resolution to
	{
		cVector2l vRes = mpEngine->GetGraphics()->GetLowLevel()->GetScreenSizeInt();

		if (vRes.x > 0 && vRes.y > 0)
		{
			mpConfigHandler->mvScreenSize = vRes;
		}
	}

	/////////////////////////
	// Set up more properties
	mpEngine->GetGraphics()->GetLowLevel()->SetVsyncActive(mpConfigHandler->mbVSync, mpConfigHandler->mbAdaptiveVSync);
	
	float fGamma = mpMainConfig->GetFloat("Graphics","Gamma", 1.0f);
	mpEngine->GetGraphics()->GetLowLevel()->SetBrightness(fGamma);

	mpEngine->SetWaitIfAppOutOfFocus(mpMainConfig->GetBool("Engine","SleepWhenOutOfFocus", true));

	cMaterialManager* pMatMgr = mpEngine->GetResources()->GetMaterialManager();
	pMatMgr->SetTextureSizeDownScaleLevel(mpConfigHandler->mlTextureQuality);
	pMatMgr->SetTextureFilter((eTextureFilter)mpConfigHandler->mlTextureFilter);
	pMatMgr->SetTextureAnisotropy(mpConfigHandler->mfTextureAnisotropy);
	
	cSound *pSound = mpEngine->GetSound();
	pSound->GetLowLevel()->SetVolume(mpMainConfig->GetFloat("Sound","Volume",1.0f));
	pSound->GetSoundHandler()->SetVoiceVolume(mpMainConfig->GetFloat("Sound", "VoiceVolume", 0.8f));

	/////////////////////////
	//Load configurations
	mpEngine->GetResources()->LoadResourceDirsFile(msResourceConfigPath, msRootFolder);

	mpEngine->GetPhysics()->LoadSurfaceData(msMaterialConfigPath);

	/////////////////////////
	//Load the start language
	LoadLanguage(mpMainConfig->GetString("Main", "StartLanguage",msDefaultGameLanguage));

	/////////////////////////
	// Misc set up
	mpEngine->GetResources()->GetMeshManager()->SetFastloadMaterial("fastload_material.mat");

	////////////////////////////////////////////////
	// Check stuff matches after engine creation
	iSoundDeviceIdentifier* pSndDevice = mpEngine->GetSound()->GetLowLevel()->GetCurrentSoundDevice();
	mpConfigHandler->mlSoundDevID = pSndDevice->GetID();
	
	return true;
}

void cLuxBase::ExitEngine()
{
	if(mpEngine) DestroyHPLEngine(mpEngine);
}

//-----------------------------------------------------------------------

//Helper functions to more easily create modules.

#define CreateModule( aClassType, asContainer ) (aClassType*)AddModule(hplNew(aClassType, () ), asContainer);
#define CreateGlobalModule( aClassType) (aClassType*)AddGlobalModule(hplNew(aClassType, () ));

//-----------------------------------------------------------------------

bool cLuxBase::InitGame()
{
	///////////////////////////////////////
	// Demo output
#ifdef LUX_DEMO_VERSION
	Log("- DEMO VERSION -\n");
#endif

	///////////////////////////////////////
	// Create game data
	mvHudVirtualCenterSize = GetHudLegacy() ? cVector2f(800,600) : cVector2f(3840,2160);
	LuxCalcGuiSetScreenOffset(mvHudVirtualCenterSize, mvHudVirtualSize, mvHudVirtualOffset);
	mvHudVirtualStartPos = cVector3f(-mvHudVirtualOffset.x, -mvHudVirtualOffset.y, 0);

	Log("Head-up display canvas created with the size of:\n   x: %f,\n   y: %f pixels.\n\n", mvHudVirtualCenterSize.x, mvHudVirtualCenterSize.y);

	mpGameHudSet = mpEngine->GetGui()->CreateSet("GameHud", NULL);
	mpGameHudSet->SetVirtualSize(mvHudVirtualSize, -1000, 1000, mvHudVirtualOffset);
	mpGameDebugSet = mpEngine->GetGui()->CreateSet("GameDebug", NULL);
	mpGameDebugSet->SetDrawPriority(1);
	mpGameHudSet->SetDrawPriority(0);

	const cVector2f vScreenSize = gpBase->mpEngine->GetGraphics()->GetLowLevel()->GetScreenSizeFloat();
	if (vScreenSize.x > 0.0f && vScreenSize.y > 0.0f)
	{
		const cVector2f vPerAxisScale = cVector2f(vScreenSize.x / 1920.f, vScreenSize.y / 1080.f);
		float fMul = cMath::Min(vPerAxisScale.x, vPerAxisScale.y);
		mfSkinScaleMul = cMath::Clamp(fMul, 0.5f, 2.0f);
	}
	else
	{
		mfSkinScaleMul = 1.0f;
	}

	/////////////////////////////
	// Load another font if game is in chinese, 
	// might want to fix this later since some debug text is tiny now

	if (msCurrentLanguage == "chinese.lang")
	{
		mpDefaultFont = mpEngine->GetResources()->GetFontManager()->CreateFontData("game_default.fnt");
		mpSubtitleFont = mpEngine->GetResources()->GetFontManager()->CreateFontData("game_default.fnt");
	}
	else
	{
		mpDefaultFont = mpEngine->GetResources()->GetFontManager()->CreateFontData("font_default.fnt");
	
		tString sSubtFont = mpMenuCfg->GetString("Subtitles", "DefaultFont", "font_default.fnt");
		mpSubtitleFont = mpEngine->GetResources()->GetFontManager()->CreateFontData(sSubtFont);

		if(mpSubtitleFont == NULL)
			mpSubtitleFont = mpEngine->GetResources()->GetFontManager()->CreateFontData("font_default.fnt");
	}

	///////////////////////////////////////
	// Create updater containers
	mpEngine->GetUpdater()->AddContainer("PreMenu");
	mpEngine->GetUpdater()->AddContainer("MainMenu");	
	mpEngine->GetUpdater()->AddContainer("Inventory");
	mpEngine->GetUpdater()->AddContainer("Journal");
	mpEngine->GetUpdater()->AddContainer("Credits");
	mpEngine->GetUpdater()->AddContainer("LoadScreen");
	mpEngine->GetUpdater()->AddContainer("DemoEnd");

	///////////////////////////////////////
	// Create Modules

	//Global
	mpInputHandler = CreateGlobalModule( cLuxInputHandler);
	mpHelpFuncs = CreateGlobalModule( cLuxHelpFuncs);
	mpSaveHandler = CreateGlobalModule( cLuxSaveHandler);
	mpScriptHandler = CreateGlobalModule( cLuxScriptHandler);
	mpProgressLogHandler = CreateGlobalModule( cLuxProgressLogHandler);
	mpAchievementHandler_Local = CreateGlobalModule(cLuxAchievementHandler_Local);
	mpAchievementHandler_Local_CustomStories = CreateGlobalModule(cLuxAchievementHandler_Local);
	mpPlayTimeTracker = CreateGlobalModule(cLuxPlayTimeTracker);
	mpSoundHandler = CreateGlobalModule(cLuxSoundHandler);

	//Default
	mpMapHandler = CreateModule( cLuxMapHandler, "Default");
	mpMapHelper = CreateModule( cLuxMapHelper, "Default");
	mpPlayer = CreateModule( cLuxPlayer, "Default");
	mpInsanityHandler = CreateModule( cLuxInsanityHandler, "Default"); 
	mpDebugHandler = CreateModule( cLuxDebugHandler, "Default");
	mpEffectRenderer = CreateModule( cLuxEffectRenderer, "Default");
	mpMusicHandler = CreateModule( cLuxMusicHandler, "Default");
	mpMessageHandler = CreateModule( cLuxMessageHandler, "Default");
	mpEffectHandler = CreateModule( cLuxEffectHandler, "Default");
	mpCompletionCountHandler = CreateModule( cLuxCompletionCountHandler, "Default"); 
	mpGlobalDataHandler = CreateModule( cLuxGlobalDataHandler, "Default"); 
	mpHintHandler = CreateModule( cLuxHintHandler, "Default"); 
	mpPostEffectHandler = CreateModule( cLuxPostEffectHandler, "Default"); 

	//PreMenu
	mpPreMenu = CreateModule( cLuxPreMenu, "PreMenu");

	//Main Menu
	mpMainMenu = CreateModule( cLuxMainMenu, "MainMenu");

	////////////
	// Scale pointers
	cGuiSkin* pSkin = mpMainMenu->GetSet()->GetSkin();

	if (pSkin)
	{
		for (int i = eGuiSkinGfx_PointerNormal; i <= eGuiSkinGfx_PointerText; i++)
		{
			cGuiGfxElement* pCursor = pSkin->GetGfx((eGuiSkinGfx)i);

			if (pCursor)
				pCursor->SetActiveSize(pCursor->GetImageSize() * mfSkinScaleMul);
		}
	}

	//Inventory
	mpInventory = CreateModule( cLuxInventory, "Inventory");

	//Journal
	mpJournal = CreateModule( cLuxJournal, "Journal");

	//Credits
	mpCredits = CreateModule( cLuxCredits, "Credits");

	//Demo End
	if(mpDemoCfg)
		mpDemoEnd = CreateModule( cLuxDemoEnd, "DemoEnd");

	//Load screen
	mpLoadScreenHandler = CreateModule( cLuxLoadScreenHandler, "LoadScreen");


	//Make sure all of the modules are reset!
	mpEngine->GetUpdater()->BroadcastMessageToAll(eUpdateableMessage_Reset);

	///////////////////////////////////////
	// Create and Add Loaders
	mpEngine->GetResources()->AddEntityLoader(hplNew(cLuxStaticPropLoader, ("StaticProp")));

    mpEngine->GetResources()->AddEntityLoader(hplNew(cLuxPropLoader_Object, ("Object")));
	mpEngine->GetResources()->AddEntityLoader(hplNew(cLuxPropLoader_SwingDoor, ("SwingDoor")));
	mpEngine->GetResources()->AddEntityLoader(hplNew(cLuxPropLoader_Lever, ("Lever")));
	mpEngine->GetResources()->AddEntityLoader(hplNew(cLuxPropLoader_Wheel, ("Wheel")));
	mpEngine->GetResources()->AddEntityLoader(hplNew(cLuxPropLoader_Lamp, ("Lamp")));
	mpEngine->GetResources()->AddEntityLoader(hplNew(cLuxPropLoader_Photocell, ("Photocell")));
	mpEngine->GetResources()->AddEntityLoader(hplNew(cLuxPropLoader_MoveObject, ("MoveObject")));
	mpEngine->GetResources()->AddEntityLoader(hplNew(cLuxPropLoader_Item, ("Item")));
	mpEngine->GetResources()->AddEntityLoader(hplNew(cLuxPropLoader_Chest, ("Chest")));
	mpEngine->GetResources()->AddEntityLoader(hplNew(cLuxPropLoader_LevelDoor, ("LevelDoor")));
	mpEngine->GetResources()->AddEntityLoader(hplNew(cLuxPropLoader_Button, ("Button")));
	mpEngine->GetResources()->AddEntityLoader(hplNew(cLuxPropLoader_OilBarrel, ("OilBarrel")));
	
#ifndef LUX_DEMO_VERSION
	mpEngine->GetResources()->AddEntityLoader(hplNew(cLuxPropLoader_EmotionStone, ("EmotionStone")));
	mpEngine->GetResources()->AddEntityLoader(hplNew(cLuxPropLoader_NPC, ("NPC")));
	mpEngine->GetResources()->AddEntityLoader(hplNew(cLuxPropLoader_MultiSlider, ("MultiSlider")));
#endif
	
	mpEngine->GetResources()->AddEntityLoader(hplNew(cLuxPropLoader_Critter_Bug, ("CritterBug")));
	mpEngine->GetResources()->AddEntityLoader(hplNew(cLuxPropLoader_Critter_Spider, ("CritterSpider")));

	mpEngine->GetResources()->AddEntityLoader(hplNew(cLuxEnemyLoader_Grunt, ("Enemy_Grunt")));
	mpEngine->GetResources()->AddEntityLoader(hplNew(cLuxEnemyLoader_WaterLurker, ("Enemy_WaterLurker")));
	mpEngine->GetResources()->AddEntityLoader(hplNew(cLuxEnemyLoader_ManPig, ("Enemy_ManPig")));

#ifndef LUX_DEMO_VERSION
	mpEngine->GetResources()->AddEntityLoader(hplNew(cLuxCommentaryIconLoader, ("CommentaryIcon")));
#endif

	mpEngine->GetResources()->AddAreaLoader(hplNew(cLuxAreaNodeLoader_PlayerStart, ("PlayerStart")));
	mpEngine->GetResources()->AddAreaLoader(hplNew(cLuxAreaNodeLoader_PathNode, ("PathNode")));
	mpEngine->GetResources()->AddAreaLoader(hplNew(cLuxAreaNodeLoader_PosNode, ("PosNode")));
	mpEngine->GetResources()->AddAreaLoader(hplNew(cLuxAreaNodeLoader_ItemNode, ("ItemNode")));

	mpEngine->GetResources()->AddAreaLoader(hplNew(cLuxAreaLoader_Script, ("Script")));
	mpEngine->GetResources()->AddAreaLoader(hplNew(cLuxAreaLoader_Flashback, ("Flashback")));
#ifndef LUX_DEMO_VERSION
	mpEngine->GetResources()->AddAreaLoader(hplNew(cLuxAreaLoader_Ladder, ("Ladder")));
#endif
	mpEngine->GetResources()->AddAreaLoader(hplNew(cLuxAreaLoader_Liquid, ("Liquid")));
#ifndef LUX_DEMO_VERSION
	mpEngine->GetResources()->AddAreaLoader(hplNew(cLuxAreaLoader_Sticky, ("Sticky")));
#endif
	mpEngine->GetResources()->AddAreaLoader(hplNew(cLuxAreaLoader_Insanity, ("Insanity")));
	mpEngine->GetResources()->AddAreaLoader(hplNew(cLuxAreaLoader_Examine, ("Examine")));
	mpEngine->GetResources()->AddAreaLoader(hplNew(cLuxAreaLoader_Sign, ("Sign")));
	mpEngine->GetResources()->AddAreaLoader(hplNew(cLuxAreaLoader_SlimeDamage, ("SlimeDamage")));
	mpEngine->GetResources()->AddAreaLoader(hplNew(cLuxAreaRopeLoader, ("Rope")));
	mpEngine->GetResources()->AddAreaLoader(hplNew(cLuxAreaLoader_Reverb, ("Reverb")));
	 

	RunModuleMessage(eLuxUpdateableMessage_LoadFonts);
	///////////////////////////////////////////////////////
	// Run the LoadMainConfig message for game modules, couldn't be run before
	RunModuleMessage(eLuxUpdateableMessage_LoadMainConfig);

	return true;
}


//-----------------------------------------------------------------------

void cLuxBase::ExitGame()
{
	Log(" Deleting game modules.\n");
	for(size_t i=0; i<mvModules.size(); ++i)
	{
		Log("   '%s'\n", mvModules[i]->GetName().c_str());
		hplDelete( mvModules[i]);
	}
}

//-----------------------------------------------------------------------

void cLuxBase::InitOver()
{
	//Set proper caption when loading is done.
    gpBase->mpEngine->GetGraphics()->GetLowLevel()->SetWindowCaption(msGameName);
}

//-----------------------------------------------------------------------

bool cLuxBase::CreateProfile(const tWString& asName)
{
	const tWString sPath = cString::AddSlashAtEndW(msBaseSavePath + asName);

	if (cPlatform::FolderExists(sPath))
		return false;

	cPlatform::CreateDirectories(sPath);

	if (!cPlatform::FolderExists(sPath))
	{
		Error("\nCould not create profile directory '%s'.\nBase save path: '%s'\nProfile name: '%s'\n\n",
			cString::To8Char(sPath).c_str(), cString::To8Char(msBaseSavePath).c_str(), cString::To8Char(asName).c_str());

		return false;
	}

	return true;
}

void cLuxBase::SetProfile(const tWString& asName)
{
	//If a profile is already set, save it.
	if(msProfileName != _W("") && mpUserConfig)
	{
		// User variables

		// Commented out cos there's no language setting in user config now
		//mpUserConfig->SetString("Game", "Language",msCurrentLanguage);
		
		//Save the config files
		Log(" Saving user config.\n");
		mpUserConfig->Save();
		if(mpUserKeyConfig)
			mpUserKeyConfig->Save();
	} 

	msProfileName = asName;
	if(msProfileName!=_W(""))
	{
		msMainProfileSavePath = cString::AddSlashAtEndW(msBaseSavePath + asName,_W('/'));
		msProfileSavePath = msMainProfileSavePath;
		Log("\n--------------------------------------------------------\n");
		Log("\nSetting profile: '%s'\nPath: '%s'\n",cString::To8Char(asName).c_str(), cString::To8Char(msMainProfileSavePath).c_str());
		Log("\n--------------------------------------------------------\n");
	}
	else
	{
		msMainProfileSavePath = _W("");
		msProfileSavePath = _W("");
	}
}

//-----------------------------------------------------------------------

void cLuxBase::PreloadSound(const tString &asFile)
{
	if(asFile=="") return;
	gpBase->mpEngine->GetResources()->GetSoundEntityManager()->Preload(asFile);
}

void cLuxBase::PreloadParticleSystem(const tString &asFile)
{
	if(asFile=="") return;
	gpBase->mpEngine->GetResources()->GetParticleManager()->Preload(asFile);	
}

//-----------------------------------------------------------------------

tWString cLuxBase::GetWorkShopPath(uint32_t appId)
{
	tWString sWorkDir = cString::RemoveSlashAtEndW(cPlatform::GetWorkingDir());
	Log("Steam workshop: Game Directory = %s\n", cString::To8Char(sWorkDir).c_str());

	tString sWorkDir8 = cString::To8Char(sWorkDir);
	size_t posSteamApps = sWorkDir8.find("steamapps");
	//posSteamApps = std::string::npos;

	///////////////////////////////
	//Did not find steamapps folder
	if (posSteamApps == std::string::npos)
	{
		Error("Steam workshop: 'steamapps' not found in working directory path. Trying Program Files..\n");

		bool bX86 = true;
		size_t posProgramFiles = sWorkDir8.find("Program Files (x86)");
		if (posProgramFiles == std::string::npos)
		{
			posProgramFiles = sWorkDir8.find("Program Files");
			bX86 = false;
		}
		//posProgramFiles = std::string::npos;
		
		//////////////////////
		//Found Program Files
		if (posProgramFiles != std::string::npos)
		{
			size_t endPos = posProgramFiles + (bX86 ? strlen("Program Files (x86)") : strlen("Program Files"));
			sWorkDir8.erase(endPos);
			Log("Steam workshop: Program Files = %s\n", sWorkDir8.c_str()); // C:\Program Files(x86) or
																			// C:\Program Files

			tWStringList tWFolders;
			cPlatform::FindFoldersInDir(tWFolders, cString::AddSlashAtEndW(cString::To16Char(sWorkDir8)), false);

			for (tWStringListIt it = tWFolders.begin(); it != tWFolders.end(); ++it)
			{
				tString sFolderName8 = cString::To8Char(*it);

				for (auto& ch : sFolderName8)
					ch = (char)tolower((unsigned char)ch);

				if (sFolderName8 == "steam")
				{
					tString sWorkshop8 = sWorkDir8 + "\\Steam\\steamapps\\workshop\\content\\" + cString::ToString(appId);
					Log("Steam workshop: Workshop Content = %s\n", sWorkshop8.c_str());
					return cString::To16Char(sWorkshop8);
				}
			}
		}
		/////////////////////////////
		//Did not find Program Files
		else
		{
			Error("Steam workshop: Could NOT find Steam directory. Trying Registry..\n");

			HKEY hKey;
			if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Valve\\Steam", 0, KEY_READ, &hKey) != ERROR_SUCCESS)
			{
				Error("Steam workshop: Steam registry key not found.\n");
				return _W("");
			}

			wchar_t buffer[MAX_PATH];
			DWORD bufSize = sizeof(buffer);
			DWORD type = REG_SZ;

			if (RegQueryValueExW(hKey, L"SteamPath", NULL, &type, (LPBYTE)buffer, &bufSize) != ERROR_SUCCESS)
			{
				RegCloseKey(hKey);
				Error("Steam workshop: Steam registry key not found.\n");
				return _W("");
			}

			RegCloseKey(hKey);
			tString sSteamPath8 = cString::To8Char(tWString(buffer)); // C:\Program Files(x86)\Steam
			sSteamPath8 += "\\steamapps\\workshop\\content\\"+cString::ToString(appId);

			for (auto& ch : sSteamPath8)
				if (ch == '/') ch = '\\';

			Log("Steam workshop: Workshop Content = %s\n", sSteamPath8.c_str());
			return cString::To16Char(sSteamPath8);
		}

		return _W("");
	}

	////////////////////////
	//Found steamapps folder
	size_t tSteamAppsEnd = posSteamApps + strlen("steamapps");
	tString sSteamApps = sWorkDir8.erase(tSteamAppsEnd);
	Log("Steam workshop: Steam Apps = %s\n", sSteamApps.c_str());  // C:\Program Files(x86)\Steam\steamapps

	tString sWorkshop8 = sSteamApps + "\\workshop\\content\\" + cString::ToString(appId);
	Log("Steam workshop: Workshop Content = %s\n", sWorkshop8.c_str());

	return cString::To16Char(sWorkshop8);
}

//-----------------------------------------------------------------------

void cLuxBase::SetCustomStory(cLuxCustomStorySettings* apCustomStory)
{
	//Debug
	//Log("Trying to set custom story 0x%x\n", apCustomStory);

	if(mpCustomStory==apCustomStory)
		return;

	//Debug
	//Log(" Not current one, setting up\n", apCustomStory);

	if(mpCustomStory)
	{
		hplDelete(mpCustomStory);
		mpCustomStory = NULL;
	}

	mpCustomStory = apCustomStory;

	if(mpCustomStory)
	{
		tWStringVec vStoryFolders;
		tWString sSep = _W("/");
		cString::GetStringVecW(mpCustomStory->msStoryRootFolder, vStoryFolders, &sSep);
		tWString sStoryFolder = vStoryFolders[vStoryFolders.size()-1];

		msProfileSavePath = cString::AddSlashAtEndW(msMainProfileSavePath + _W("custom")) +
								cString::AddSlashAtEndW(sStoryFolder);

		//Per-custom-story achievements
		cLuxAchievementHandler_Local* pAHandler = gpBase->mpAchievementHandler_Local_CustomStories;
		if (pAHandler && !mpCustomStory->mbCSFullConversion)
		{
			pAHandler->Init(msProfileSavePath, msProfileSavePath);
		}

		mpEngine->GetResources()->AddResourceDir(mpCustomStory->msStoryRootFolder, true);
	}
	else
		msProfileSavePath = msMainProfileSavePath;

	LoadLanguage(msCurrentLanguage, true);
}

//-----------------------------------------------------------------------

bool cLuxBase::LoadLanguage(const tString& asName, bool abForceReload)
{
	cResources *pResources = mpEngine->GetResources();

	////////////////////////////////////////////
	//Check if the language is already loaded.
	tString sLowName = cString::ToLowerCase(asName);
	if(msCurrentLanguage == sLowName && abForceReload==false) return false;

	if(msCurrentLanguage != "")
	{
		pResources->ClearTranslations();	
	}

	msCurrentLanguage = sLowName;

	tString sGameFileName = cString::SetFileExt(asName,"lang");
	tString sBaseFileName = "base_"+sGameFileName;

	////////////////////////////////////////////
	//Build extra_[language].lang for custom stories
	if(mpCustomStory && mpCustomStory->msExtraLangFilePrefix!="")
	{
		tString sExtraLangFileName = cString::To8Char(mpCustomStory->msStoryRootFolder) + mpCustomStory->msExtraLangFilePrefix + sGameFileName;
		if(gpBase->mpEngine->GetResources()->GetFileSearcher()->GetFilePath(sExtraLangFileName)!=_W(""))
			pResources->AddLanguageFile(sExtraLangFileName, true);
	}

	////////////////////////////////////////////
	//Load
	tString sGame = msGameLanguageFolder + sGameFileName;
	tString sBase = msBaseLanguageFolder + sBaseFileName;
	pResources->AddLanguageFile(sGame, true);
	pResources->AddLanguageFile(sBase, true);

	////////////////////////////////////////////
	//Fill in missing entries in custom stories
	if(mpCustomStory && sGameFileName != mpCustomStory->msDefaultExtraLanguage)
	{
		pResources->AddLanguageFile(cString::To8Char(mpCustomStory->msStoryRootFolder) + 
										mpCustomStory->msExtraLangFilePrefix + 
										mpCustomStory->msDefaultExtraLanguage, false);
	}

	////////////////////////////////////////////
	//Fill in missing entries from other lang files
	if(sGameFileName != msDefaultGameLanguage)
		pResources->AddLanguageFile(msGameLanguageFolder + msDefaultGameLanguage, false);

	if(sBaseFileName != msDefaultBaseLanguage)	
		pResources->AddLanguageFile(msBaseLanguageFolder + msDefaultBaseLanguage, false);

	////////////////////////////////////////////
	//Fill in missing entries in full conversion mods
	if (mbGameFullConversion)
	{
		tString sLuxGame = msLuxGameLanguageFolder + msLuxGameLanguage;
		tString sLuxBase = msLuxBaseLanguageFolder + msLuxBaseLanguage;

		if (!msLuxGameLanguage.empty() && sGame != sLuxGame)
		{
			pResources->AddLanguageFile(sLuxGame, false);
		}

		if (!msLuxBaseLanguage.empty() && sBase != sLuxBase)
		{
			pResources->AddLanguageFile(sLuxBase, false);
		}
	}

	return true;
}

//-----------------------------------------------------------------------

const tWString& cLuxBase::Translate(const tString& asCat, const tString& asEntry)
{
	cResources* pResources = mpEngine->GetResources();

	tString sDifficultyCat;

	if		(GetDifficulty() == eLuxDifficultyLevel_Easy)	sDifficultyCat = asCat + "_DifficultyLevelEasy";
	else if (GetDifficulty() == eLuxDifficultyLevel_Hard)	sDifficultyCat = asCat + "_DifficultyLevelHard";

	if (!sDifficultyCat.empty())
	{
		bool bFound = false;
		const tWString& sText = pResources->Translate(sDifficultyCat, asEntry, true, &bFound);

		if (bFound) return sText;
	}

	return pResources->Translate(asCat, asEntry);
}

//-----------------------------------------------------------------------


iLuxUpdateable* cLuxBase::AddModule(iLuxUpdateable *apModule, const tString& asContainer)
{
	mpEngine->GetUpdater()->AddUpdate(asContainer, apModule);
	mvModules.push_back(apModule);
	return apModule;
}

iLuxUpdateable* cLuxBase::AddGlobalModule(iLuxUpdateable *apModule)
{
	mpEngine->GetUpdater()->AddGlobalUpdate(apModule);
	mvModules.push_back(apModule);
	return apModule;
}

//-----------------------------------------------------------------------

bool cLuxBase::InitEnvSound()
{
	iLowLevelSound* pSound= mpEngine->GetSound()->GetLowLevel();
	int lSlot = 0;

	cConfigFile* pSoundData = hplNew( cConfigFile, (_W("sounds/SoundEffects.dat")));
	if (pSoundData->Load() == false) {hplDelete(pSoundData); return false;}

	//////////////////
	// Reverb
	cSoundEffect_ReverbParams reverbParams;
	for (int i = eLuxReverbSize_Small; i < eLuxReverbSize_LastEnum; i++)
	{
		const eLuxReverbSize reverbSize = (eLuxReverbSize)i;
		const tString sEffectName = "Reverb" + ReverbSizeToString(reverbSize);

		///////////////////////
		//Load presets
		reverbParams.mfDensity				= pSoundData->GetFloat(sEffectName, "Density", 1.0f);
		reverbParams.mfDiffusion			= pSoundData->GetFloat(sEffectName, "Diffusion", 1.0f);
		reverbParams.mfGain					= pSoundData->GetFloat(sEffectName, "Gain", 0.32f);
		reverbParams.mfGainHF				= pSoundData->GetFloat(sEffectName, "GainHF", 0.89f);
		reverbParams.mfGainLF				= pSoundData->GetFloat(sEffectName, "GainLF", 0.0f);
		reverbParams.mfDecayTime			= pSoundData->GetFloat(sEffectName, "DecayTime", 1.49f);
		reverbParams.mfDecayHFRatio			= pSoundData->GetFloat(sEffectName, "DecayHFRatio", 0.83f);
		reverbParams.mfDecayLFRatio			= pSoundData->GetFloat(sEffectName, "DecayLFRatio", 1.0f);
		reverbParams.mfReflectionsGain		= pSoundData->GetFloat(sEffectName, "ReflectionsGain", 0.05f);
		reverbParams.mfReflectionsDelay		= pSoundData->GetFloat(sEffectName, "ReflectionsDelay", 0.007f);
		reverbParams.mfLateReverbGain		= pSoundData->GetFloat(sEffectName, "LateReverbGain", 1.25f);
		reverbParams.mfLateReverbDelay		= pSoundData->GetFloat(sEffectName, "LateReverbDelay", 0.011f);
		reverbParams.mfEchoTime				= pSoundData->GetFloat(sEffectName, "EchoTime", 0.25f);
		reverbParams.mfEchoDepth			= pSoundData->GetFloat(sEffectName, "EchoDepth", 0.0f);
		reverbParams.mfModulationTime		= pSoundData->GetFloat(sEffectName, "ModulationTime", 0.25f);
		reverbParams.mfModulationDepth		= pSoundData->GetFloat(sEffectName, "ModulationDepth", 0.0f);
		reverbParams.mfAirAbsorptionGainHF	= pSoundData->GetFloat(sEffectName, "AirAbsorptionGainHF", 0.994f);
		reverbParams.mfHFReference			= pSoundData->GetFloat(sEffectName, "HFReference", 5000.0f);
		reverbParams.mfLFReference			= pSoundData->GetFloat(sEffectName, "LFReference", 250.0f);
		reverbParams.mfRoomRolloffFactor	= pSoundData->GetFloat(sEffectName, "RoomRolloffFactor", 0.0f);
		reverbParams.mbDecayHFLimit			= pSoundData->GetBool(sEffectName,	"DecayHFLimit", false);

		///////////////////////
		//Create effect
		int lResult = pSound->CreateEffectAndAddToAuxSlot(eSoundEffectType_Reverb, sEffectName, &reverbParams, lSlot);

		if (lResult < 0)
		{
			hplDelete(pSoundData);
			return false;
		}
		mlReverbSizeSlot[reverbSize] = lSlot;
		++lSlot;
	}

	mlReverbSizeSlot[eLuxReverbSize_None] = -1;
	mpEngine->GetSound()->GetSoundHandler()->SetCheckSoundOcclusion(mpConfigHandler->mbSoundOcclusion);
	hplDelete(pSoundData);
	return true;
}

//-----------------------------------------------------------------------

void cLuxBase::RaiseCrashFlag()
{
	FILE* pCrashFlagFile = cPlatform::OpenFile(msCrashFlagPath.c_str(), _W("w"));
	fclose(pCrashFlagFile);
}

void cLuxBase::LowerCrashFlag()
{
	cPlatform::RemoveFile(msCrashFlagPath);
}

bool cLuxBase::CheckCrashFlag()
{
	return cPlatform::FileExists(msCrashFlagPath);
}

//-----------------------------------------------------------------------

void cLuxBase::RaiseFirstStartFlag()
{
	if(CheckFirstStartFlag())
		return;

	FILE* pFirstStartFlagFile = cPlatform::OpenFile(msFirstStartFlagPath.c_str(), _W("w"));
	fclose(pFirstStartFlagFile);
}

void cLuxBase::LowerFirstStartFlag()
{
	cPlatform::RemoveFile(msFirstStartFlagPath);
}

bool cLuxBase::CheckFirstStartFlag()
{
	return cPlatform::FileExists(msFirstStartFlagPath);
}

//-----------------------------------------------------------------------

void cLuxBase::InitAchievements_Local(const tWString& asPathGame, const tWString& asPathUser)
{
	cLuxAchievementHandler_Local* pHandler = mpAchievementHandler_Local;
	if (!pHandler) return;

	///////////////////////////////////
	// Start up the handler
	pHandler->Init(asPathGame, asPathUser);
	
	///////////////////////////////////
	// Full Conversions
	if (mbGameFullConversion)
	{
		return;
	}

	///////////////////////////////////
	// Amnesia: The Dark Descent
	pHandler->CreateAchievement("NOPE", true);
	pHandler->CreateAchievement("Alchemist", true);
	pHandler->CreateAchievement("Beaconer", true);
	pHandler->CreateAchievement("EscapeArtist", true);
	pHandler->CreateAchievement("Plodder", true);
	pHandler->CreateAchievement("Lodger", true);
	pHandler->CreateAchievement("Gallant", true);
	pHandler->CreateAchievement("Daunter", true);
	pHandler->CreateAchievement("Recusant", true);
	pHandler->CreateAchievement("Artificer", true);
	pHandler->CreateAchievement("Descendant", true);
	pHandler->CreateAchievement("Sleuth", true);
	pHandler->CreateAchievement("Peruser", true);
	pHandler->CreateAchievement("Liquefier", true);
	pHandler->CreateAchievement("Vaulter", true);
	pHandler->CreateAchievement("Pipeworker", true);
	pHandler->CreateAchievement("Unaided", true);
	pHandler->CreateAchievement("Foreseer", true);
	pHandler->CreateAchievement("Improviser", true);
	pHandler->CreateAchievement("Extrovert", true);
	pHandler->CreateAchievement("Boor", true);
	pHandler->CreateAchievement("Introvert", true);
	pHandler->CreateAchievement("Quitter", true);
	pHandler->CreateAchievement("Besieger", true);
	pHandler->CreateAchievement("Betrayer", true);
	pHandler->CreateAchievement("Valetudinarian", true);
	pHandler->CreateAchievement("Oilmonger", true);
	pHandler->CreateAchievement("Illuminatus", true);
	pHandler->CreateAchievement("Prodigal", true);
	pHandler->CreateAchievement("Restorer", true);
	pHandler->CreateAchievement("Fugitive", true);
	pHandler->CreateAchievement("Tenebrist", true);
	pHandler->CreateAchievement("Husbander", true);
	pHandler->CreateAchievement("MasterArchivist", true);
	pHandler->CreateAchievement("Bedlamite", true);
	pHandler->CreateAchievement("SelfMaster", true);
	pHandler->CreateAchievement("Luddite", true);
	pHandler->CreateAchievement("Survivor", true);
	pHandler->CreateAchievement("Sacrifice", true);
	pHandler->CreateAchievement("Benefactor", true);
	pHandler->CreateAchievement("Fleetfoot", true);
	pHandler->CreateAchievement("Hale", true);
	pHandler->CreateAchievement("Forbearer", true);
	pHandler->CreateAchievement("Masochist", true);
	pHandler->CreateAchievement("Hastener", true);
	pHandler->CreateAchievement("Monomaniac", true);
	pHandler->CreateAchievement("Insanity", true);
}

//-----------------------------------------------------------------------

void cLuxBase::UnlockAchievement(const tString& asName)
{
	cLuxAchievementHandler_Local* pAchHdlr = mpAchievementHandler_Local;
	if (!pAchHdlr) return;

	cLuxAchievement* pAch = pAchHdlr->GetAchievement(asName);
	if (!pAch) return;

	pAchHdlr->UnlockAchievement(pAch);
}
bool cLuxBase::GetAchievementUnlocked(const tString& asName)
{
	cLuxAchievementHandler_Local* pAchHdlr = mpAchievementHandler_Local;
	if (!pAchHdlr) return false;

	cLuxAchievement* pAch = pAchHdlr->GetAchievement(asName);
	if (!pAch) return false;

	return pAchHdlr->GetAchievementUnlocked(pAch);
}

//-----------------------------------------------------------------------

bool cLuxBase::LoadAdditionalResourcesSettings()
{
	tWString sFile = _W("resources.cfg");
	cConfigFile cfg(sFile);

	if (!cfg.Load())
	{
		Error("Could not load %s.", cString::To8Char(sFile).c_str());
		return false;
	}

	msAdditionalResourcesRootIdentifier = cfg.GetStringW("Resources", "AdditionalResourcesRootIdentifier",_W(""));

	return true;
}

//-----------------------------------------------------------------------