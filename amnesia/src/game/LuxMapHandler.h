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

#ifndef LUX_MAP_HANDLER_H
#define LUX_MAP_HANDLER_H

//----------------------------------------------

#include "LuxBase.h"

//----------------------------------------------

class cLuxMap;
class cLuxSavedGameMapCollection;
class cLuxModelCache;

typedef std::list<cLuxMap*> tLuxMapList;
typedef tLuxMapList::iterator tLuxMapListIt;

//----------------------------------------------

class cMapHandlerEnemySoundCallback : public iSoundEntryCallback
{
public:
	cMapHandlerEnemySoundCallback();

	void OnSoundStart(cSoundEntry* apEntry);
	void Reload();

	tStringVec GetEnemyHearableSounds() const { return mvEnemyHearableSounds; }

private:
	void Load();

	tStringVec mvEnemyHearableSounds;
};

//----------------------------------------------

class cLuxDebugRenderCallback : public iRendererCallback
{
public:
	cLuxDebugRenderCallback();

	void OnPostSolidDraw(cRendererCallbackFunctions* apFunctions);

	void OnPostTranslucentDraw(cRendererCallbackFunctions* apFunctions);

	iPhysicsWorld* mpPhysicsWorld;
	iLowLevelGraphics* mpLowLevelGfx;
};


//----------------------------------------------

class cLuxMapHandler_ChangeMap
{
public:
	cLuxMapHandler_ChangeMap() : mbActive(false){}

	bool mbActive;
	tString msMapFile;
	tString msStartPos;
	tString msSound;
};

//----------------------------------------------

class cLuxMapHandler : public iLuxUpdateable
{
friend class cMapHandlerSoundCallback;
public:	
	cLuxMapHandler();
	~cLuxMapHandler();
	
	void OnStart();
	void Update(float afTimeStep);
	void Reset();
    void OnQuit();

	void LoadUserConfig();
	void SaveUserConfig();

	void CreateDataCache();
	void DestroyDataCache();

	void UpdateViewportRenderProperties();

	void SetUpdateActive(bool abX);
	
	void RenderSolid(cRendererCallbackFunctions* apFunctions);

	void OnEnterContainer(const tString& asOldContainer);
	void OnLeaveContainer(const tString& asNewContainer);

	void ChangeMap(const tString& asMapName, const tString& asStartPos, const tString& asStartSound, const tString& asEndSound);

	bool MapIsLoaded(){ return mpCurrentMap != NULL;}

	cLuxMap* LoadMap(const tString& asName, bool abLoadEntities);
	void DestroyMap(cLuxMap* apMap, bool abRunScript);

	void SetCurrentMap(cLuxMap* apMap, bool abRunScript, bool abFirstTime, const tString& asPlayerPos);
	cLuxMap* GetCurrentMap(){ return mpCurrentMap;}

	cViewport* GetViewport(){ return mpViewport;}

	const tString& GetMapFolder(){ return msMapFolder;}
	void SetMapFolder(const tString& asFolder){ msMapFolder = asFolder;}

	void PauseSoundsAndMusic();
	void ResumeSoundsAndMusic();

	iPostEffect *GetPostEffect_ImageTrail(){ return mpPostEffect_ImageTrail;}
	iPostEffect *GetPostEffect_MotionBlur(){ return mpPostEffect_MotionBlur;}
	iPostEffect *GetPostEffect_Sepia(){ return mpPostEffect_Sepia;}
	iPostEffect* GetPostEffect_ColorBalance() { return mpPostEffect_ColorBalance; }
	iPostEffect *GetPostEffect_RadialBlur(){ return mpPostEffect_RadialBlur;}
	iPostEffect* GetPostEffect_sRGBEncode() { return mpPostEffect_sRGBEncode; }
	iPostEffect* GetPostEffect_Tonemap() { return mpPostEffect_Tonemap; }
	iPostEffect* GetPostEffect_Bloom() { return mpPostEffect_Bloom; }
	iPostEffect* GetPostEffect_LensDistortion() { return mpPostEffect_LensDistortion; }
	iPostEffect* GetPostEffect_ColorGrade() { return mpPostEffect_ColorGrade; }
	iPostEffect* GetPostEffect_FXAA() { return mpPostEffect_FXAA; }
	iPostEffect* GetPostEffect_Sharpen() { return mpPostEffect_Sharpen; }

	void UpdatePostEffectColorBalance();

	void ClearSaveMapCollection();
	cLuxSavedGameMapCollection *GetSavedMapCollection(){ return mpSavedGame;}
	void SetSavedMapCollection(cLuxSavedGameMapCollection *apMaps);

	tString FileToMapName(const tString& asFile);

	void SetShowCommentary(bool abX);
	bool GetShowCommentary(){ return mbShowCommentary;}

	void AppLostInputFocus();
	void AppGotInputFocus();

	void ReloadEnemyHearableSounds();
	cMapHandlerEnemySoundCallback* GetEnemySoundCallback() { return mpEnemySoundCallback; }

	//////////////////////////////////
	// Used to lock the SavedMapCollection
    iMutex *mpSavedGameMutex; 
private:
	void LoadMainConfig();
	void SaveMainConfig();

	void CheckMapChange(float afTimeStep);

	cLuxDebugRenderCallback mRenderCallback;

	tString msMapFolder;

	cLuxModelCache *mpDataCache;

	cLuxMap* mpCurrentMap;

	tLuxMapList mlstMaps;

	cViewport *mpViewport;
	cMapHandlerEnemySoundCallback* mpEnemySoundCallback;

	bool mbPausedSoundsAndMusic;

	bool mbUpdateActive;

	bool mbShowCommentary;

	iPostEffect *mpPostEffect_ImageTrail;
	iPostEffect *mpPostEffect_MotionBlur;
	iPostEffect *mpPostEffect_Sepia;
	iPostEffect *mpPostEffect_ColorBalance;
	iPostEffect *mpPostEffect_RadialBlur;
	iPostEffect *mpPostEffect_sRGBEncode;
	iPostEffect *mpPostEffect_Tonemap;
	iPostEffect *mpPostEffect_Bloom;
	iPostEffect *mpPostEffect_LensDistortion;
	iPostEffect *mpPostEffect_ColorGrade;
	iPostEffect *mpPostEffect_FXAA;
	iPostEffect *mpPostEffect_Sharpen;

	cLuxMapHandler_ChangeMap mMapChangeData;

	cLuxSavedGameMapCollection *mpSavedGame;
};

//----------------------------------------------


#endif // LUX_MAP_HANDLER_H
