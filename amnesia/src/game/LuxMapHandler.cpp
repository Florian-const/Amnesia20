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

#include "LuxMapHandler.h"

#include "LuxMap.h"
#include "LuxPlayer.h"
#include "LuxEffectRenderer.h"
#include "LuxEffectHandler.h"
#include "LuxDebugHandler.h"
#include "LuxHelpFuncs.h"
#include "LuxSavedGame.h"
#include "LuxSaveHandler.h"
#include "LuxConfigHandler.h"
#include "LuxLoadScreenHandler.h"
#include "LuxMainMenu.h"

#include "LuxEnemy.h"

//////////////////////////////////////////////////////////////////////////
// SOUND ENTITY CALLBACK
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

cMapHandlerEnemySoundCallback::cMapHandlerEnemySoundCallback()
{
	Load();
}

//-----------------------------------------------------------------------

void cMapHandlerEnemySoundCallback::Load()
{
	///////////////////////
	//Load document 
	tString sFile = "sounds/EnemySounds.dat";
	iXmlDocument* pXmlDoc = gpBase->mpEngine->GetResources()->LoadXmlDocument(sFile);
	if (pXmlDoc == NULL)
	{
		Error("Couldn't load XML file '%s'!\n", sFile.c_str());
		return;
	}

	//////////////////////
	// Load data
	cXmlNodeListIterator it = pXmlDoc->GetChildIterator();
	while (it.HasNext())
	{
		cXmlElement* pChildElem = it.Next()->ToElement();
		tString sName = pChildElem->GetAttributeString("name");
		tString sDiff = pChildElem->GetAttributeString("minDifficulty");
		eLuxDifficultyLevel eDiff = gpBase->GetDifficulty();

		bool bAdd = false;

		if (sDiff == "")
			bAdd = true;
		else if (sDiff == "easy" && eDiff >= eLuxDifficultyLevel_Easy)
			bAdd = true;
		else if (sDiff == "normal" && eDiff >= eLuxDifficultyLevel_Normal)
			bAdd = true;
		else if (sDiff == "hard" && eDiff >= eLuxDifficultyLevel_Hard)
			bAdd = true;

		if (bAdd)
		{
			mvEnemyHearableSounds.push_back(sName);
			//Log("Adding Enemy-Hearable Sounds: %s\n", sName.c_str());
		}
	}

	gpBase->mpEngine->GetResources()->DestroyXmlDocument(pXmlDoc);
}

//-----------------------------------------------------------------------

void cMapHandlerEnemySoundCallback::OnSoundStart(cSoundEntry* apEntry)
{
	cLuxMap *pMap = gpBase->mpMapHandler->GetCurrentMap();
	if(pMap==NULL) return;
	
	///////////////////////////
	//Check if the sound is something to worry bout
	tString sSoundPath = cString::To8Char(apEntry->GetChannel()->GetData()->GetFullPath());

	int lSoundIndex = -1;

	for (size_t i = 0; i < mvEnemyHearableSounds.size(); ++i)
	{
		const tString& sName = mvEnemyHearableSounds[i];

		if (sSoundPath.find(sName) != tString::npos)
		{
			lSoundIndex = static_cast<int>(i);
			break;
		}
	}

	if (lSoundIndex < 0)
	{
		return;
	}
	
	///////////////////////////
	//Iterate enemies and send sound message to those close enough
	float fMaxDist	= apEntry->GetDefaultMaxDistance();
	float fMinDist	= apEntry->GetDefaultMinDistance();
	float fVolume	= apEntry->GetDefaultVolume();
	cVector3f vPos	= apEntry->GetChannel()->GetPositionIsRelative()
		? gpBase->mpPlayer->GetCharacterBody()->GetFeetPosition()
		: apEntry->GetChannel()->GetPosition();

	pMap->BroadcastEnemySoundMessage(vPos, fVolume, fMinDist, fMaxDist, lSoundIndex);
}

//-----------------------------------------------------------------------

void cMapHandlerEnemySoundCallback::Reload()
{
	mvEnemyHearableSounds.clear();
	Load();
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// RENDER CALLBACK
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

cLuxDebugRenderCallback::cLuxDebugRenderCallback()
{
}

//-----------------------------------------------------------------------

void cLuxDebugRenderCallback::OnPostSolidDraw(cRendererCallbackFunctions* apFunctions)
{
	if(mpPhysicsWorld)
	{
		apFunctions->SetMatrix(NULL);
		apFunctions->SetBlendMode(eMaterialBlendMode_Alpha);
		apFunctions->SetTextureRange(NULL,0);
		apFunctions->SetProgram(NULL);
		
		apFunctions->SetDepthTest(true);
		apFunctions->SetDepthWrite(false);

		//mpPhysicsWorld->RenderDebugGeometry(apFunctions->GetLowLevelGfx(), cColor(1,1,1,1));
	}

	gpBase->mpDebugHandler->RenderSolid(apFunctions);
	gpBase->mpMapHandler->RenderSolid(apFunctions);
	gpBase->mpPlayer->RenderSolid(apFunctions);
	gpBase->mpEffectRenderer->RenderSolid(apFunctions);
}

//-----------------------------------------------------------------------

void cLuxDebugRenderCallback::OnPostTranslucentDraw(cRendererCallbackFunctions* apFunctions)
{
	gpBase->mpPlayer->RenderTrans(apFunctions);
	gpBase->mpEffectRenderer->RenderTrans(apFunctions);
}

//-----------------------------------------------------------------------


//////////////////////////////////////////////////////////////////////////
// CONSTRUCTORS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

cLuxMapHandler::cLuxMapHandler() : iLuxUpdateable("LuxMapHandler")
{
	//////////////////////////
	//Create and setup view port
	mpViewport = gpBase->mpEngine->GetScene()->CreateViewport();
	gpBase->mpEngine->GetScene()->SetCurrentListener(mpViewport);

	//////////////////////////
	//Set up post effects
	cGraphics *pGraphics = gpBase->mpEngine->GetGraphics();
	cPostEffectComposite *pPostEffectComp = pGraphics->CreatePostEffectComposite();
	mpViewport->SetPostEffectComposite(pPostEffectComp);
	int lPrio = 100;
	
	//Bloom
	cPostEffectParams_HDRBloom postBloomParams;
	mpPostEffect_Bloom = pGraphics->CreatePostEffect(&postBloomParams);
	pPostEffectComp->AddPostEffect(mpPostEffect_Bloom, lPrio--);

	//Tonemapping & exposure
	cPostEffectParams_Tonemap toneMapParams;
	mpPostEffect_Tonemap = pGraphics->CreatePostEffect(&toneMapParams);
	pPostEffectComp->AddPostEffect(mpPostEffect_Tonemap, lPrio--);

	//Motion blur
	cPostEffectParams_ImageTrail motionBlurParams;
	motionBlurParams.mfAmount			= 1.0f/2.0f;
	motionBlurParams.mfCenterAmount		= 0.35f;
	motionBlurParams.mfCenterFeather	= 0.45f;
	motionBlurParams.mfCenterRadius		= 0.05f;
	mpPostEffect_MotionBlur = pGraphics->CreatePostEffect(&motionBlurParams);
	pPostEffectComp->AddPostEffect(mpPostEffect_MotionBlur, lPrio--);

	//Image trail
	cPostEffectParams_ImageTrail imageTrailParams;
	mpPostEffect_ImageTrail = pGraphics->CreatePostEffect(&imageTrailParams);
	pPostEffectComp->AddPostEffect(mpPostEffect_ImageTrail, lPrio--);
	mpPostEffect_ImageTrail->SetActive(false);

	//Radial
	cPostEffectParams_RadialBlur radialBlurParams;
	radialBlurParams.mfSize = 0.0f;
	mpPostEffect_RadialBlur = pGraphics->CreatePostEffect(&radialBlurParams);
	pPostEffectComp->AddPostEffect(mpPostEffect_RadialBlur, lPrio--);
	mpPostEffect_RadialBlur->SetActive(false);

	//Color grade
	cPostEffectParams_ColorGrade colorGradeParams;
	mpPostEffect_ColorGrade = pGraphics->CreatePostEffect(&colorGradeParams);
	pPostEffectComp->AddPostEffect(mpPostEffect_ColorGrade, lPrio--);

	cPostEffectParams_ColorConvTex colorBalanceParams;
	colorBalanceParams.msTextureFile = "";
	colorBalanceParams.mfFadeAlpha = 0.0f;
	colorBalanceParams.mMode = ePostEffectColorConvMode_PreserveLuma;
	mpPostEffect_ColorBalance = pGraphics->CreatePostEffect(&colorBalanceParams);
	pPostEffectComp->AddPostEffect(mpPostEffect_ColorBalance, lPrio--);
	mpPostEffect_ColorBalance->SetActive(false);

	//Sepia
	cPostEffectParams_ColorConvTex sepiaParams;
	sepiaParams.msTextureFile = "colorconv_sepia.tga";
	sepiaParams.mfFadeAlpha = 0.0f;
	sepiaParams.mMode = ePostEffectColorConvMode_Monochromatic;
	mpPostEffect_Sepia = pGraphics->CreatePostEffect(&sepiaParams);
	pPostEffectComp->AddPostEffect(mpPostEffect_Sepia, lPrio--);
	mpPostEffect_Sepia->SetActive(false);

	//Lens Distortion
	cPostEffectParams_LensDistortion lensDistParams;
	mpPostEffect_LensDistortion = pGraphics->CreatePostEffect(&lensDistParams);
	pPostEffectComp->AddPostEffect(mpPostEffect_LensDistortion, lPrio--);

	//FXAA
	cPostEffectParams_FXAA fxaaParams;
	mpPostEffect_FXAA = pGraphics->CreatePostEffect(&fxaaParams);
	pPostEffectComp->AddPostEffect(mpPostEffect_FXAA, lPrio--);

	//Sharpen
	cPostEffectParams_Sharpen sharpenParams;
	mpPostEffect_Sharpen = pGraphics->CreatePostEffect(&sharpenParams);
	pPostEffectComp->AddPostEffect(mpPostEffect_Sharpen, lPrio--);

	//sRGB Encode
	cPostEffectParams_sRGBEncode encodeParams;
	mpPostEffect_sRGBEncode = pGraphics->CreatePostEffect(&encodeParams);
	pPostEffectComp->AddPostEffect(mpPostEffect_sRGBEncode, INT_MIN);
	mpPostEffect_sRGBEncode->SetDisabled(!gpBase->mpEngine->GetGraphics()->GetLowLevel()->GetStandardRGBPipeline());

	//////////////////////////
	//Saving
	mpSavedGame = hplNew( cLuxSavedGameMapCollection, () );
	
	//////////////////////////
	//Callbacks
	/*mpSoundCallback = hplNew( cMapHandlerSoundCallback, () );
	cSoundEntity::AddGlobalCallback(mpSoundCallback);*/

	mpEnemySoundCallback = hplNew(cMapHandlerEnemySoundCallback,());
	gpBase->mpEngine->GetSound()->GetSoundHandler()->SetSoundStartListener(mpEnemySoundCallback);

	//////////////////////////
	//Threading
	mpSavedGameMutex = cPlatform::CreateMutEx();

	//////////////////////////
	//Variables
	mbPausedSoundsAndMusic = false;
	mpDataCache =NULL;

	Reset();
}

//-----------------------------------------------------------------------

cLuxMapHandler::~cLuxMapHandler()
{
	cSoundHandler* pSoundHdl = gpBase->mpEngine->GetSound()->GetSoundHandler();

	if (pSoundHdl)
	{
		pSoundHdl->SetSoundStartListener(NULL);

		tSoundEntryList* pEntries = pSoundHdl->GetEntryList();
		for (tSoundEntryListIt it = pEntries->begin(); it != pEntries->end(); ++it)
		{
			(*it)->RemoveCallback(mpEnemySoundCallback);
		}
	}

	STLDeleteAll(mlstMaps);

	hplDelete(mpSavedGame);
	hplDelete(mpSavedGameMutex);
	hplDelete(mpEnemySoundCallback);
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// PUBLIC METHODS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

void cLuxMapHandler::OnStart()
{
	//////////////////////
	//Set up viewport 	
	mpViewport->SetCamera(gpBase->mpPlayer->GetCamera());

	mpViewport->AddGuiSet(gpBase->mpGameDebugSet);
	mpViewport->AddGuiSet(gpBase->mpGameHudSet);
    
	mpViewport->AddRendererCallback(&mRenderCallback);
	UpdateViewportRenderProperties();
}

//-----------------------------------------------------------------------

void cLuxMapHandler::UpdateViewportRenderProperties()
{
	cRenderSettings *pRenderSettings = mpViewport->GetRenderSettings();

	pRenderSettings->mbLightsAffectTranslucent  = gpBase->mpConfigHandler->mbLightsAffectTranslucent;
	pRenderSettings->mbRenderWorldReflection	= gpBase->mpConfigHandler->mbWaterRelfection;
	pRenderSettings->mbRenderShadows			= gpBase->mpConfigHandler->mbShadowsActive;

	bool bFogAntiBand = gpBase->mpConfigHandler->mbFogAntiBand;
	pRenderSettings->mbFogQuantization	= bFogAntiBand;
	pRenderSettings->mbFogModulation	= bFogAntiBand;
}

//-----------------------------------------------------------------------

void cLuxMapHandler::Update(float afTimeStep)
{
	//TODO: Bad placement! Moooove!
	gpBase->mpEffectRenderer->ClearRenderLists();

	CheckMapChange(afTimeStep);

	if(mpCurrentMap && mMapChangeData.mbActive==false)
		mpCurrentMap->Update(afTimeStep);
}

//-----------------------------------------------------------------------

void cLuxMapHandler::Reset()
{
	// Stop all sounds (deleting maps will stop world entries, but will let GUI ones live)
	cSound *pSound = gpBase->mpEngine->GetSound();
	pSound->GetSoundHandler()->StopAll(eSoundEntryType_All);

	STLDeleteAll(mlstMaps);
	mpCurrentMap = NULL;

	ResumeSoundsAndMusic(); //Make sure that all sounds and music are resumed!

	msMapFolder = "";

	mbUpdateActive = true;

	mMapChangeData.mbActive = false;

	mpSavedGame->Reset();

	gpBase->mpHelpFuncs->CleanupData();

	DestroyDataCache();
}

//-----------------------------------------------------------------------

void cLuxMapHandler::OnQuit()
{
    gpBase->SetContainer("MainMenu");

    gpBase->mpLoadScreenHandler->DrawMenuScreen();

    //Destroy map
    cLuxMapHandler *mpMapHandler = gpBase->mpMapHandler;
    if(mpMapHandler->GetCurrentMap())
    {
        //Save
        gpBase->mpSaveHandler->AutoSave();
        
        mpMapHandler->DestroyMap(mpMapHandler->GetCurrentMap(),false);

        //Reset game
        gpBase->mpEngine->GetUpdater()->BroadcastMessageToAll(eUpdateableMessage_Reset);
        gpBase->SetCustomStory(NULL);
    }

    //Start up menu again
    gpBase->mpMainMenu->OnLeaveContainer("");
    gpBase->mpMainMenu->OnEnterContainer("");
}


//-----------------------------------------------------------------------

void cLuxMapHandler::LoadUserConfig()
{
	mbShowCommentary = gpBase->mpUserConfig->GetBool("Game","ShowCommentary", false);
}

void cLuxMapHandler::SaveUserConfig()
{
	gpBase->mpUserConfig->SetBool("Game","ShowCommentary", mbShowCommentary);
}

//-----------------------------------------------------------------------

void cLuxMapHandler::CreateDataCache()
{
	if(mpDataCache) DestroyDataCache();
	
	mpDataCache = hplNew(cLuxModelCache, () );
	mpDataCache->Create();
}

void cLuxMapHandler::DestroyDataCache()
{
	if(mpDataCache==NULL) return;
	hplDelete(mpDataCache);
	mpDataCache = NULL;
}

//-----------------------------------------------------------------------

void cLuxMapHandler::SetUpdateActive(bool abX)
{
	mbUpdateActive = abX;
	
	if(mpCurrentMap) mpCurrentMap->GetWorld()->SetActive(mbUpdateActive);
}

//-----------------------------------------------------------------------

void cLuxMapHandler::RenderSolid(cRendererCallbackFunctions* apFunctions)
{
	//mpViewport->GetRenderSettings()->mbLog = false;
	if(mpCurrentMap) mpCurrentMap->OnRenderSolid(apFunctions);
}

//-----------------------------------------------------------------------

void cLuxMapHandler::OnEnterContainer(const tString& asOldContainer)
{
	mpViewport->SetActive(true);
	mpViewport->SetVisible(true);

	if(mpCurrentMap) mpCurrentMap->GetWorld()->SetActive(true);

	ResumeSoundsAndMusic();
}

void cLuxMapHandler::OnLeaveContainer(const tString& asNewContainer)
{
	mpViewport->SetActive(false);
	mpViewport->SetVisible(false);

	if(mpCurrentMap) mpCurrentMap->GetWorld()->SetActive(false);
}


//-----------------------------------------------------------------------

void cLuxMapHandler::ChangeMap(const tString& asMapName, const tString& asStartPos, const tString& asStartSound, const tString& asEndSound)
{
	mMapChangeData.mbActive = true;
	mMapChangeData.msMapFile = cString::SetFileExt(asMapName, "map");
	mMapChangeData.msStartPos = asStartPos;
    mMapChangeData.msSound = asEndSound;

	gpBase->mpHelpFuncs->PlayGuiSoundData(asStartSound, eSoundEntryType_Gui);

	const float fTime = gpBase->mpPlayer->GetTerror() < 1.0 ? 1.5f : 0.9f;
	gpBase->mpEffectHandler->GetFade()->FadeOut(fTime);
	gpBase->mpPlayer->FadeMapTransitionFOVMulTo(0.75f, fTime);
	gpBase->mpEffectHandler->GetRadialBlur()->FadeToIn(0.05f, fTime);
	gpBase->mpEffectHandler->GetRadialBlur()->SetBlurStartDist(0.6f);

	gpBase->mpPlayer->SetActive(false);
}

//-----------------------------------------------------------------------

cLuxMap* cLuxMapHandler::LoadMap(const tString& asFileName, bool abLoadEntities)
{
	
	cLuxMap *pMap = hplNew( cLuxMap, ( FileToMapName(asFileName)) );
	tString sMapFile = "";

	if (asFileName.find_first_of("/\\") != std::string::npos)
	{
		sMapFile = asFileName;
	}
	else
	{
		sMapFile = msMapFolder + asFileName;
	}

	pMap->LoadFromFile(sMapFile, abLoadEntities);

	mlstMaps.push_back(pMap);

	return pMap;
}
//-----------------------------------------------------------------------

void cLuxMapHandler::DestroyMap(cLuxMap* apMap, bool abLoadingSaveGame)
{
	////////////////////////////////
	//If the map do me destroyed is current, make sure it is not current
	if(mpCurrentMap == apMap) SetCurrentMap(NULL, abLoadingSaveGame, false,"");

    STLFindAndDelete(mlstMaps,apMap);
}

//-----------------------------------------------------------------------

void cLuxMapHandler::SetCurrentMap(cLuxMap* apMap, bool abRunScript, bool abFirstTime, const tString& asPlayerPos)
{
	if(mpCurrentMap == apMap) return;

	//////////////////////////////////
	//Unload stuff from previous map
    if(mpCurrentMap)
	{
		mpCurrentMap->OnLeave(abRunScript);
		
		//Leave callback for modules
		gpBase->RunModuleMessage(eLuxUpdateableMessage_DestroyWorldEntities, mpCurrentMap);
		gpBase->RunModuleMessage(eLuxUpdateableMessage_OnMapLeave, mpCurrentMap);
	}

	mpCurrentMap = apMap;

	//////////////////////////////////
	//Setup stuff for previous map
	if(mpCurrentMap)
	{
		//Enter callback for modules
		gpBase->RunModuleMessage(eLuxUpdateableMessage_CreateWorldEntities, mpCurrentMap);
		gpBase->RunModuleMessage(eLuxUpdateableMessage_OnMapEnter, mpCurrentMap);

		//Set the player position
		mpCurrentMap->PlacePlayerAtStartPos(asPlayerPos);

		//Create an automatic checkpoint
		mpCurrentMap->SetCheckPoint("_auto", asPlayerPos, "");
		
		//Map enter callback
		mpCurrentMap->OnEnter(abRunScript, abFirstTime);

		//Set this as world in viewport
		mpViewport->SetWorld(mpCurrentMap->GetWorld());

		mRenderCallback.mpPhysicsWorld = mpCurrentMap->GetPhysicsWorld();
		mRenderCallback.mpLowLevelGfx = gpBase->mpEngine->GetGraphics()->GetLowLevel();
		
		UpdatePostEffectColorBalance();
	}
	else
	{
		//If no map, set NULL as world
		mpViewport->SetWorld(NULL);
	}
}

//-----------------------------------------------------------------------

void cLuxMapHandler::PauseSoundsAndMusic()
{
	if(mbPausedSoundsAndMusic) return;

	cSound *pSound = gpBase->mpEngine->GetSound();
	pSound->GetSoundHandler()->PauseAll(eSoundEntryType_All);
	pSound->GetMusicHandler()->Pause();
	mbPausedSoundsAndMusic = true;
}

void cLuxMapHandler::ResumeSoundsAndMusic()
{
	if(mbPausedSoundsAndMusic)
	{
		cSound *pSound = gpBase->mpEngine->GetSound();
		pSound->GetSoundHandler()->ResumeAll(eSoundEntryType_All);
		pSound->GetMusicHandler()->Resume();
		mbPausedSoundsAndMusic = false;
	}
}

//-----------------------------------------------------------------------

void cLuxMapHandler::UpdatePostEffectColorBalance()
{
	cPostEffect_ColorConvTex* pColorBalance = static_cast<cPostEffect_ColorConvTex*>(mpPostEffect_ColorBalance);

	if (mpCurrentMap == NULL || mpCurrentMap->GetWorld() == NULL)
	{
		pColorBalance->FadeOut(0.0f);
		pColorBalance->SetActive(false);
		return;
	}

	cWorld* pWorld = mpCurrentMap->GetWorld();

	const tString& sTexture = pWorld->GetColorBalanceTexture();
	const float fStrength	= pWorld->GetColorBalanceStrength();
	float fDuration			= pWorld->GetColorBalanceFadeDuration();

	pColorBalance->SetActive(true);
	
	if (pColorBalance->IsDisabled())
	{
		fDuration = 0.0f;
	}

	if (sTexture.empty() || fStrength <= kEpsilonf)
	{
		pColorBalance->FadeOut(fDuration);
	}
	else
	{
		pColorBalance->FadeTo(sTexture, fDuration, fStrength);
	}
}

//-----------------------------------------------------------------------

void cLuxMapHandler::ClearSaveMapCollection()
{
	mpSavedGameMutex->Lock();
		mpSavedGame->Reset();
	mpSavedGameMutex->Unlock();
}

//-----------------------------------------------------------------------

void cLuxMapHandler::SetSavedMapCollection(cLuxSavedGameMapCollection *apMaps)
{
	mpSavedGameMutex->Lock();
	{
		hplDelete(mpSavedGame);

		mpSavedGame = apMaps;
	}
	mpSavedGameMutex->Unlock();
}

//-----------------------------------------------------------------------

void cLuxMapHandler::AppLostInputFocus()
{
	PauseSoundsAndMusic();
}

//-----------------------------------------------------------------------

void cLuxMapHandler::AppGotInputFocus()
{
	ResumeSoundsAndMusic();
}

//-----------------------------------------------------------------------

void cLuxMapHandler::ReloadEnemyHearableSounds()
{
	if (mpEnemySoundCallback)
		mpEnemySoundCallback->Reload();
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// PRIVATE METHODS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

void cLuxMapHandler::LoadMainConfig()
{
	//FXAA
	mpPostEffect_FXAA->SetDisabled(gpBase->mpMainConfig->GetBool("Graphics", "PostEffectFXAA", true) == false);

	//Sharpen
	float fLoadedSharpness = gpBase->mpMainConfig->GetFloat("Graphics", "PostEffectSharpness", 2.0f);
	mpPostEffect_Sharpen->SetDisabled(false);
	if (cPostEffect_Sharpen* pSharpenPostfx = static_cast<cPostEffect_Sharpen*>(mpPostEffect_Sharpen))
		pSharpenPostfx->SetSharpness(fLoadedSharpness);

	//Image trail & Motion Blur
	mpPostEffect_ImageTrail->SetDisabled(		gpBase->mpMainConfig->GetBool("Graphics", "PostEffectImageTrail",			true)==false);
	mpPostEffect_MotionBlur->SetDisabled(		gpBase->mpMainConfig->GetBool("Graphics", "PostEffectMotionBlur",			true)==false);
	if (cPostEffect_ImageTrail* pMotBlur = static_cast<cPostEffect_ImageTrail*>(mpPostEffect_MotionBlur))
	{
		pMotBlur->SetAmount(					gpBase->mpMainConfig->GetFloat("Graphics", "PostEffectMotionBlurStrength",	0.15f));
	}

	//Sepia & Vibrance & Darkness Desaturation
	mpPostEffect_Sepia->SetDisabled(				gpBase->mpMainConfig->GetBool("Graphics", "PostEffectSepia",				true)==false);
	mpPostEffect_ColorBalance->SetDisabled(			gpBase->mpMainConfig->GetBool("Graphics", "PostEffectColorBalance",			true)==false);

	if(cPostEffect_ColorGrade* pColGrade = static_cast<cPostEffect_ColorGrade*>(mpPostEffect_ColorGrade))
	{
		pColGrade->SetVibranceActive(				gpBase->mpMainConfig->GetBool("Graphics", "PostEffectVibrance",				true));
		pColGrade->SetDarknessDesaturationActive(	gpBase->mpMainConfig->GetBool("Graphics", "PostEffectDarknessDesaturation", true));
	}

	//Vignette & Chr. Aberration & Barrel Distortion
	if (cPostEffect_LensDistortion* pLensDist = static_cast<cPostEffect_LensDistortion*>(mpPostEffect_LensDistortion))
	{
		pLensDist->SetVignetteActive(				gpBase->mpMainConfig->GetBool("Graphics", "PostEffectVignette",				true));
		pLensDist->SetChromaticAberrationActive(	gpBase->mpMainConfig->GetBool("Graphics", "PostEffectChromaticAberration",	true));
		pLensDist->SetBarrelDistortionActive(		gpBase->mpMainConfig->GetBool("Graphics", "PostEffectBarrelDistortion",		true));
	}

	mpPostEffect_Bloom->SetDisabled(		gpBase->mpMainConfig->GetBool(	"Graphics", "PostEffectBloom",		true)==false);
	mpPostEffect_RadialBlur->SetDisabled(	gpBase->mpMainConfig->GetBool(	"Graphics", "PostEffectRadialBlur", true)==false);
}

void cLuxMapHandler::SaveMainConfig()
{
	// FXAA
	gpBase->mpMainConfig->SetBool("Graphics", "PostEffectFXAA", mpPostEffect_FXAA->IsDisabled() == false);

	// Sharpen
	if (cPostEffect_Sharpen* pSharpenPostfx = static_cast<cPostEffect_Sharpen*>(mpPostEffect_Sharpen))
		gpBase->mpMainConfig->SetFloat("Graphics", "PostEffectSharpness", pSharpenPostfx->GetSharpness());

	//Image trail & Motion Blur
	gpBase->mpMainConfig->SetBool("Graphics", "PostEffectImageTrail", mpPostEffect_ImageTrail->IsDisabled()==false);
	gpBase->mpMainConfig->SetBool("Graphics", "PostEffectMotionBlur", mpPostEffect_MotionBlur->IsDisabled()==false);
	
	if (cPostEffect_ImageTrail* pMotBlur = static_cast<cPostEffect_ImageTrail*>(mpPostEffect_MotionBlur))
		gpBase->mpMainConfig->SetFloat("Graphics", "PostEffectMotionBlurStrength", pMotBlur->GetAmount());

	//Sepia & Vibrance & Darkness Desaturation
	gpBase->mpMainConfig->SetBool("Graphics", "PostEffectSepia",		mpPostEffect_Sepia->IsDisabled()		== false);
	gpBase->mpMainConfig->SetBool("Graphics", "PostEffectColorBalance", mpPostEffect_ColorBalance->IsDisabled() == false);

	if(cPostEffect_ColorGrade* pColGrade = static_cast<cPostEffect_ColorGrade*>(mpPostEffect_ColorGrade))
	{
		gpBase->mpMainConfig->SetBool("Graphics", "PostEffectVibrance",				pColGrade->GetVibranceActive());
		gpBase->mpMainConfig->SetBool("Graphics", "PostEffectDarknessDesaturation", pColGrade->GetDarknessDesaturationActive());
	}
	
	//Vignette & Chr. Aberration & Barrel Distortion
	if (cPostEffect_LensDistortion* pLensDist = static_cast<cPostEffect_LensDistortion*>(mpPostEffect_LensDistortion))
	{
		gpBase->mpMainConfig->SetBool("Graphics", "PostEffectVignette",				pLensDist->GetVignetteActive());
		gpBase->mpMainConfig->SetBool("Graphics", "PostEffectChromaticAberration",	pLensDist->GetChromaticAberrationActive());
		gpBase->mpMainConfig->SetBool("Graphics", "PostEffectBarrelDistortion",		pLensDist->GetBarrelDistortionActive());
	}

	gpBase->mpMainConfig->SetBool("Graphics", "PostEffectBloom",		mpPostEffect_Bloom->IsDisabled()==false);
	gpBase->mpMainConfig->SetBool("Graphics", "PostEffectRadialBlur",	mpPostEffect_RadialBlur->IsDisabled()==false);
}

//-----------------------------------------------------------------------

tString cLuxMapHandler::FileToMapName(const tString& asFile)
{
	return cString::ToLowerCase(cString::GetFileName(cString::SetFileExt(asFile, "")));
}

//-----------------------------------------------------------------------

void cLuxMapHandler::SetShowCommentary(bool abX)
{
	mbShowCommentary = abX;

	if(mbShowCommentary==false)
	{
		gpBase->mpEffectHandler->GetPlayCommentary()->Stop();
	}
}

//-----------------------------------------------------------------------

void cLuxMapHandler::CheckMapChange(float afTimeStep)
{
	if(mMapChangeData.mbActive==false) return;
	if(gpBase->mpEffectHandler->GetFade()->IsFading()) return;

	///////////////////////////////////////
	// Setup variables
	bool bMapLoaded = false;

	///////////////////////////////////////
	// Fade out and disable player
	mMapChangeData.mbActive = false;
	
	float fTime = gpBase->mpPlayer->GetTerror() < 1.0 ? 2.0f : 1.5f;
	gpBase->mpEffectHandler->GetFade()->FadeIn(fTime);
	gpBase->mpPlayer->FadeMapTransitionFOVMulTo(1.0f, fTime);
	gpBase->mpEffectHandler->GetRadialBlur()->FadeToIn(0.0f, fTime);
	
	gpBase->mpPlayer->SetActive(true);

	///////////////////////////////////////
	// Write pending savegame queries
	cLuxSaveHandlerThreadClass* pThreadClass = gpBase->mpSaveHandler->GetThreadClass();
	if(pThreadClass->IsRunning())
		pThreadClass->ProcessPendingSaves();

	//////////////////////////////////
	//Clean up
	// Must do this before OnEnter!
	gpBase->mpHelpFuncs->CleanupData();

	///////////////////////
	// Load map
	tString sNewMapName = FileToMapName(mMapChangeData.msMapFile);
	if(mpCurrentMap->GetName() != sNewMapName)
	{
		mpSavedGameMutex->Lock();

		///////////////
		//On leave world for all entities
		cLuxEntityIterator it = mpCurrentMap->GetEntityIterator();
		while (it.HasNext())
			it.Next()->OnMapLeave();

		//////////////////////
		// Run onleave before saving!
		mpCurrentMap->RunScript("OnLeave()");//since script is not run in SetCurrenMap

		///////////////////////////////////////
		// Draw loading screen
		gpBase->mpLoadScreenHandler->DrawGameScreen();

		//////////////////////
		// Save old map
		mpSavedGame->SaveMap(mpCurrentMap);

		//////////////////////
		// Fadeout sounds and disable stop (meaning they will fade even when sound entities are destroyed)
		gpBase->mpEngine->GetSound()->GetSoundHandler()->FadeOutAll(eSoundEntryType_World, 0.5f, true);
		
		//////////////////////
		// Load new map
		cLuxMap *pLastMap = mpCurrentMap;
		cLuxMap *pMap = LoadMap(mMapChangeData.msMapFile,true);
		if(pMap == NULL)
		{
			Error("Could not load map '%s'!\n", mMapChangeData.msMapFile.c_str());

			mpSavedGameMutex->Unlock();
			return;
		}

		//////////////////////
		// Set new and destroy old
		bool bFirstTime = mpSavedGame->MapExists(sNewMapName)==false;	
		
		SetCurrentMap(pMap, false, bFirstTime, mMapChangeData.msStartPos);
		DestroyMap(pLastMap, false);

		//////////////////////
		// Load new map data
		mpSavedGame->LoadMap(mpCurrentMap);
		
		UpdatePostEffectColorBalance();

		//////////////////////
		// Run enter script! (otherwise a save in oneter will not be correct!)
		if(bFirstTime) mpCurrentMap->RunScript("OnStart()");
		mpCurrentMap->RunScript("OnEnter()");

		mpSavedGameMutex->Unlock();

		//////////////////////////////////
		//Check if any more load time needed
		bMapLoaded = true;
		
		ProgLog(eLuxProgressLogLevel_High, "Entering map "+ mpCurrentMap->GetName());
	}
	///////////////////////
	// Map already loaded.
	else
	{
		mpCurrentMap->PlacePlayerAtStartPos(mMapChangeData.msStartPos);
	}

	//////////////////////////////////
	// Check if text should be left on a bit longer
	if (bMapLoaded)
	{
		gpBase->mpLoadScreenHandler->GameScreenLoadDone(mMapChangeData.msSound);
	}
	else
	{
		gpBase->mpHelpFuncs->PlayGuiSoundData(mMapChangeData.msSound, eSoundEntryType_Gui);
	}
}

//-----------------------------------------------------------------------



