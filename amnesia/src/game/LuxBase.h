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

#ifndef LUX_BASE_H
#define LUX_BASE_H

//----------------------------------------------

#include "StdAfx.h"

#include "LuxTypes.h"

//----------------------------------------------

class cLuxMapHandler;
class cLuxMapHelper;
class cLuxInputHandler;

class cLuxEffectHandler;

class cLuxDebugHandler;
class cLuxSaveHandler;
class cLuxScriptHandler;
class cLuxHelpFuncs;
class cLuxEffectRenderer;
class cLuxMusicHandler;
class cLuxSoundHandler;
class cLuxMessageHandler;
class cLuxJournal;
class cLuxCompletionCountHandler;
class cLuxGlobalDataHandler;
class cLuxHintHandler;
class cLuxConfigHandler;
class cLuxPostEffectHandler;
class cLuxInsanityHandler;
class cLuxProgressLogHandler;
class cLuxLoadScreenHandler;
class cLuxAchievementHandler_Local;
class cLuxPlayTimeTracker;

class cLuxArea_Reverb;

class cLuxInventory;

class cLuxCredits;

class cLuxDemoEnd;

class cLuxPreMenu;

class cLuxMainMenu;

class cLuxPlayer;


//----------------------------------------------

extern eLuxAxis StringToAxis(const tString &asAxis);

/**
* Calculates an offset and size based on virtual size that keeps the ratio of the size. Note that the outsize is the size of the ENTIRE screen!
*/
extern void LuxCalcGuiSetOffset(const cVector2f &avVirtualSizeIn, const cVector2f& avScreenSize, cVector2f& avOutSize, cVector2f & avOutOffset);

/**
* Same as CalcGuiSetOffset, but assumes avScreenSize is fromm screen.
*/
extern void LuxCalcGuiSetScreenOffset(const cVector2f &avVirtualSizeIn, cVector2f& avOutSize, cVector2f & avOutOffset);


extern void ProgLog(eLuxProgressLogLevel aLevel, const tString& asMessage);

//----------------------------------------------

/**
 * LuxCustomStorySettings - class used to store custom made story data
 *
 */
class cLuxCustomStorySettings
{
public:
	cLuxCustomStorySettings();
	cLuxCustomStorySettings(cLuxCustomStorySettings* apStory);
	~cLuxCustomStorySettings();

	bool CreateFromPath(const tWString& asPath);

	/**
	 * Creates a copy of the current object and "feeds" it to cLuxBase
	 * (this because these objects are created and destroyed in the Custom Story List window)
	 */
	void SetActive();

	/**
	 * Starts a new game using the custom settings. 
	 * NOTE: Should be called from a copied object, NEVER from one in the Custom Story List window!!
	 */
	bool StartGame();

	tWString msName;
	tWString msAuthor;
	tString msImgFile;

	tWString msStoryRootFolder;
	tString msStartMap;
	tString msStartPos;
	tString msMapsFolder;

	tString msExtraLangFilePrefix;
	tString msDefaultExtraLanguage;

	bool mbSupportsDifficultyLevels;

	tWString msInitCfgFile;
	bool mbCSFullConversion;
};

typedef std::vector<cLuxCustomStorySettings*> tCustomStorySettingsVec;

//----------------------------------------------

class cLuxBase
{
public:	
	cLuxBase();
	~cLuxBase();

    bool Init(const tString &asCommandline);
	void Exit();

	void Run();

	void Reset();

	void Relaunch(const tWString& asArgs=_W(""));

	void RunModuleMessage(eLuxUpdateableMessage aMessage, void * apData=NULL);

	void SetContainer(const tString& asContainer);

	bool StartGame(const tString& asFile, const tString& asFolder, const tString& asStartPos);
	bool StartGameDev();
	bool StartCustomStory();

	void SaveConfig();

	bool InitUserConfig();

	bool CreateProfile(const tWString& asName);
	void SetProfile(const tWString& asName);

	void PreloadSound(const tString &asFile);
	void PreloadParticleSystem(const tString &asFile);

	tWString GetWorkShopPath(uint32_t appId = 57300);
	void SetCustomStory(cLuxCustomStorySettings* apCustomStory);

	const tWString& GetAdditionalResourceRootIdentifier() const { return msAdditionalResourcesRootIdentifier; }

//private:
	bool ParseCommandLine(const tString &asCommandline);

	bool InitApp();
	bool CheckFeatureSupport();

	bool InitMainConfig();
	void ExitConfig();

	cConfigFile* LoadConfigFile(const tWString& asDefaultPath, const tWString& asWantedPath, bool abForceLoadDefault=false, bool *abDidLoadDefault = NULL);

	bool InitEngine();
	void ExitEngine();

	bool InitGame();
	void ExitGame();

	bool InitEnvSound();

	void InitOver();

	bool LoadLanguage(const tString& asName, bool abForceReload=false);
	const tWString& Translate(const tString& asCat, const tString& asEntry);

	iLuxUpdateable *AddModule(iLuxUpdateable *apModule, const tString& asContainer);
	iLuxUpdateable *AddGlobalModule(iLuxUpdateable *apModule);

	void RaiseCrashFlag();
	void LowerCrashFlag();
	bool CheckCrashFlag();

	void RaiseFirstStartFlag();
	void LowerFirstStartFlag();
	bool CheckFirstStartFlag();

	void InitAchievements_Local(const tWString& asPathGame, const tWString& asPathUser);

	void SetDifficulty(eLuxDifficultyLevel aLevel) { mCurrentDifficultyLevel = aLevel; };
	eLuxDifficultyLevel GetDifficulty() { return mbAllowDifficultyLevels ? mCurrentDifficultyLevel : eLuxDifficultyLevel_Normal; }
	bool GetDifficultyLevelsAllowed() { return mbAllowDifficultyLevels; }

	tString		GetHudFolder() { return mbSkipLegacy_HUD ? "/" : "/legacy/"; }
	void		SetHudLegacy(bool abX) { mbSkipLegacy_HUD = !abX;}
	const bool	GetHudLegacy() { return !mbSkipLegacy_HUD; }

	const float GetSkinScaleMul() { return mfSkinScaleMul; }

	const bool DeveloperMode() { return mbDeveloperMode; }
	const tString GetDeveloperMap() const { return msDevMap; }

	void UnlockAchievement(const tString& asName);
	bool GetAchievementUnlocked(const tString& asName);

	/////////////////////////
	// Public variables
public:
	cEngine *mpEngine;

	cConfigFile* mpMainConfig;
	cConfigFile* mpUserConfig;
	cConfigFile* mpUserKeyConfig;
	cConfigFile* mpDefaultUserKeyConfig; // Cfg defined default key binds

	cConfigFile* mpGameCfg;
	cConfigFile* mpMenuCfg;
	cConfigFile* mpDemoCfg;

	cConfigFile* mpAchiDef;
	cConfigFile* mpAchiProg;

	cGuiSet *mpGameDebugSet;
	cGuiSet *mpGameHudSet;
	iFontData *mpDefaultFont;
	iFontData* mpSubtitleFont;
	cVector2f mvHudVirtualCenterSize;//This is size of what is inside a 4:3 ratio!
	cVector2f mvHudVirtualSize;
	cVector2f mvHudVirtualOffset;
	cVector3f mvHudVirtualStartPos;
	float mfSkinScaleMul;

	cLuxCustomStorySettings* mpCustomStory;

	cLuxConfigHandler *mpConfigHandler;
	cLuxInputHandler *mpInputHandler;
	cLuxEffectHandler *mpEffectHandler;
	cLuxMapHandler *mpMapHandler;
	cLuxMapHelper *mpMapHelper;
	cLuxDebugHandler *mpDebugHandler;
	cLuxSaveHandler *mpSaveHandler;
	cLuxScriptHandler *mpScriptHandler;
	cLuxHelpFuncs *mpHelpFuncs;
	cLuxEffectRenderer *mpEffectRenderer;
	cLuxInventory *mpInventory;
	cLuxPreMenu *mpPreMenu;
	cLuxMainMenu *mpMainMenu;
	cLuxPlayer *mpPlayer;
	cLuxPlayTimeTracker *mpPlayTimeTracker;
	cLuxMusicHandler *mpMusicHandler;
	cLuxSoundHandler *mpSoundHandler;
	cLuxMessageHandler *mpMessageHandler;
	cLuxJournal *mpJournal;
	cLuxCompletionCountHandler *mpCompletionCountHandler;
	cLuxGlobalDataHandler *mpGlobalDataHandler;
	cLuxHintHandler *mpHintHandler;
	cLuxPostEffectHandler *mpPostEffectHandler;
	cLuxInsanityHandler *mpInsanityHandler;
	cLuxProgressLogHandler *mpProgressLogHandler;
	cLuxLoadScreenHandler *mpLoadScreenHandler;
	cLuxCredits *mpCredits;
	cLuxDemoEnd* mpDemoEnd;
	cLuxAchievementHandler_Local* mpAchievementHandler_Local;
	cLuxAchievementHandler_Local* mpAchievementHandler_Local_CustomStories;

	tString msGameName;
	tWString msErrorMessage;

	bool mbShowPreMenu;
	bool mbShowMenu;

	tString msStartMapFile;
	tString msStartMapFolder;
	tString msStartMapPos;

	tWString msDefaultProfileName;
	tWString msDevProfileName;

	tWString msBaseSavePath;
	tWString msProfileSavePath;
	tWString msMainProfileSavePath;
	tWString msProfileName;

	bool mbExitMenuDirectly;

	bool mbGameFullConversion;
	bool mbDeveloperMode;
	bool mbAllowCustomStories;

	cLuxMap *mpCurrentMapLoading;

	/////////////////////////
	// Kinda private variables
	//---------------------------
	//startup
	tWString msRootFolder;

	tWString msDefaultInitConfigFile;
	tWString msInitConfigFile;
	//---------------------------
	//config paths
	tWString msDefaultMainConfigPath;
	tWString msDefaultUserConfigPath;
	tWString msDefaultUserKeyConfigPath;

	tString msResourceConfigPath;
	tString msLuxResourceConfigPath;
	tString msMaterialConfigPath;

	tWString msGameConfigPath;
	tWString msMenuConfigPath;
	tWString msPreMenuConfigPath;
	tWString msDemoConfigPath;
	//---------------------------
	//lang
	tString msDefaultBaseLanguage;
	tString msDefaultGameLanguage;

	tString msBaseLanguageFolder;
	tString msGameLanguageFolder;

	tString msLuxBaseLanguage;
	tString msLuxBaseLanguageFolder;

	tString msLuxGameLanguage;
	tString msLuxGameLanguageFolder;
	//---------------------------
	//directories
	tString msCustomStoryPath[eLuxCustomStoriesScope_LastEnum];
	tString msCurrentLanguage;
	tWString msMainSaveFolder;
	//---------------------------
	//flags
	tWString msCrashFlagPath;
	tWString msFirstStartFlagPath;
	//---------------------------
	//sound
	int mlReverbSizeSlot[eLuxReverbSize_LastEnum];

    bool mbSaveConfigAtExit;

	std::vector<iLuxUpdateable*> mvModules;

private:
	/////////////////////////
	// DIFFICULTY LEVELS
	eLuxDifficultyLevel mCurrentDifficultyLevel;
	bool mbAllowDifficultyLevels;

	/////////////////////////
	// HUD
	bool  mbSkipLegacy_HUD;
	tString msLegacyFolder_HUD;

	/////////////////////////
	// DEV
	tString msDevMap;
	bool LoadAdditionalResourcesSettings();
	tWString msAdditionalResourcesRootIdentifier;
};

//----------------------------------------------

extern cLuxBase* gpBase;

//----------------------------------------------


#endif // LUX_BASE_H
