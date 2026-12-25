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

#include "LuxMainMenu.h"

#include "LuxMap.h"
#include "LuxMapHandler.h"
#include "LuxInputHandler.h"
#include "LuxPlayer.h"
#include "LuxPlayerHelpers.h"
#include "LuxAreaNodes.h"
#include "LuxHelpFuncs.h"
#include "LuxSaveHandler.h"
#include "LuxConfigHandler.h"
#include "LuxDebugHandler.h"
#include "LuxLoadScreenHandler.h"
#include "LuxPlayTimeTracker.h"
#include "LuxSoundHandler.h"

#include "LuxMainMenu_Profile.h"
#include "LuxMainMenu_Options.h"
#include "LuxMainMenu_KeyConfig.h"
#include "LuxMainMenu_StartGame.h"
#include "LuxMainMenu_LoadGame.h"
#include "LuxMainMenu_CustomStory.h"
#include "LuxMainMenu_Achievements.h"

#include "LuxDemoEnd.h"
#include <sstream>
#include "LuxAchievementHandler_Local.h"

//--------------------------------------------------------------------------------

static const bool gbDebug_SkipBGScene = false;
static const bool gbDebug_FastLoadOptions = false;

//--------------------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// WINDOW INTERFACE
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

iLuxMainMenuWindow::iLuxMainMenuWindow(cGuiSet *apGuiSet, cGuiSkin *apGuiSkin)
{
	mpGui = gpBase->mpEngine->GetGui();

	mpGuiSet = apGuiSet;
	mpGuiSkin = apGuiSkin;

	mpWindow = NULL;

	mvScreenSize = gpBase->mpEngine->GetGraphics()->GetLowLevel()->GetScreenSizeFloat();
}

void iLuxMainMenuWindow::SetActive(bool abX)
{
	if(mpWindow == NULL) return;

    mpWindow->SetVisible(abX);
	mpWindow->SetEnabled(abX);

	if(abX)
	{
		mpWindow->CenterGlobalPositionInSet();
	}

	OnSetActive(abX);
}

//-----------------------------------------------------------------------


//////////////////////////////////////////////////////////////////////////
// CONSTRUCTORS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

cLuxMainMenu::cLuxMainMenu() : iLuxUpdateable("LuxDebugHandler")
{
	///////////////////////////////
	//Get Engine
	mpGui = gpBase->mpEngine->GetGui();
	mpScene = gpBase->mpEngine->GetScene();
	mpGraphics = gpBase->mpEngine->GetGraphics();

	///////////////////////////////
	//Setup GUI stuff
	mpGuiSkin = mpGui->CreateSkin("gui_main_menu.skin", gpBase->GetSkinScaleMul());
	mpGuiSet = mpGui->CreateSet("MainMenu",mpGuiSkin);
	mpGuiSet->SetDrawMouse(false);//Init
	
	//////////////////////////////
	// Make skin font size a bit bigger if its chinese
	if (gpBase->msCurrentLanguage == "chinese.lang")
	{
		mpGuiSet->GetSkin()->GetFont(eGuiSkinFont_Default)->mvSize *= 1.4f;
		mpGuiSet->GetSkin()->GetFont(eGuiSkinFont_Disabled)->mvSize *= 1.4f;
	}

	///////////////////////////////
	//Create Viewport
	mpViewport = mpScene->CreateViewport();
	mpViewport->SetActive(false);
	mpViewport->SetVisible(false);
	mpGuiSet->SetActive(false);

	mpViewport->AddGuiSet(mpGuiSet);

	///////////////////////
	// Create Windows
	mvWindows.resize(eLuxMainMenuWindow_LastEnum, NULL);

	mvWindows[eLuxMainMenuWindow_Profiles] = hplNew(cLuxMainMenu_Profile, (mpGuiSet, mpGuiSkin));
	mvWindows[eLuxMainMenuWindow_Options] = hplNew(cLuxMainMenu_Options, (mpGuiSet, mpGuiSkin));
	mvWindows[eLuxMainMenuWindow_KeyConfig] = hplNew(cLuxMainMenu_KeyConfig, (mpGuiSet, mpGuiSkin));
	mvWindows[eLuxMainMenuWindow_LoadGame] = hplNew(cLuxMainMenu_LoadGame, (mpGuiSet, mpGuiSkin));
	mvWindows[eLuxMainMenuWindow_StartGame] = hplNew(cLuxMainMenu_StartGame, (mpGuiSet, mpGuiSkin));

	cLuxMainMenu_CustomStory* pCustomStoryWindow = hplNew(cLuxMainMenu_CustomStory,(mpGuiSet, mpGuiSkin));
	mvWindows[eLuxMainMenuWindow_CustomStoryList] = hplNew(cLuxMainMenu_CustomStoryList, (mpGuiSet, mpGuiSkin, pCustomStoryWindow));
	mvWindows[eLuxMainMenuWindow_CustomStory] = pCustomStoryWindow;

	mvWindows[eLuxMainmenuWindow_Achievements] = hplNew(cLuxMainMenu_Achievements, (mpGuiSet, mpGuiSkin));


	///////////////////////
	// Load settings
	mvScreenSize = gpBase->mpEngine->GetGraphics()->GetLowLevel()->GetScreenSizeFloat();

	mfMainFadeInTime = gpBase->mpMenuCfg->GetFloat("Main","MainFadeInTime", 0);
	mfMainFadeOutTimeFast = gpBase->mpMenuCfg->GetFloat("Main","MainFadeOutTimeFast", 0);
	mfMainFadeOutTimeSlow = gpBase->mpMenuCfg->GetFloat("Main","MainFadeOutTimeSlow", 0);
	 
	mfTopMenuFadeInTime = gpBase->mpMenuCfg->GetFloat("Main","TopMenuFadeInTime", 0);
	mfTopMenuFadeOutTime = gpBase->mpMenuCfg->GetFloat("Main","TopMenuFadeOutTime", 0);
	
	mfPauseMenuOverlayMoveTime = gpBase->mpMenuCfg->GetFloat("Main", "PauseMenuOverlayMoveTime",0);
	mbPauseMenuUseMainMenuScene = gpBase->mpMenuCfg->GetBool("Main", "PauseMenuUseMainMenuScene", false);

	mvTopMenuStartPos = gpBase->mpMenuCfg->GetVector2f("Main","TopMenuStartRelativePos", 0) * mvScreenSize;
	mvTopMenuStartPos.z = 2;
	mvTopMenuFontSize = gpBase->mpMenuCfg->GetVector2f("Main","TopMenuFontRelativeSize", 0) * mvScreenSize;

	mvTopMenuStartPosInGame = gpBase->mpMenuCfg->GetVector2f("Main", "TopMenuStartRelativePosInGame", 0) * mvScreenSize;
	mvTopMenuStartPosInGame.z = 2;
	
	mvTopMenuFontSize.x  *= (mvScreenSize.y / mvScreenSize.x) / (3.0f/4.0f);//Make font more narrow to compensate for wide screen.
	mvTopMenuColor = gpBase->mpMenuCfg->GetColor("Main", "TopMenuFontColor", cColor(1.0f, 1.0f));
	mvTopMenuFocusColor = gpBase->mpMenuCfg->GetColor("Main", "TopMenuFontHighlightColor", cColor(232.0f / 255.0f, 201.0f / 255.0f, 28.0f / 255.0f, 1.0f));

	msMenuLogo = gpBase->mpMenuCfg->GetString("Main", "MainMenuLogo", "");
	if (msMenuLogo == "") msMenuLogo = gpBase->mpMenuCfg->GetString("Main", "MenuLogo", "menu_logo.tga");
	mbMenuLogoAdditive = gpBase->mpMenuCfg->GetBool("Main", "MainMenuLogoAdditive", false);
	mbMenuRandomizeLogo = gpBase->mpMenuCfg->GetBool("Main", "MainMenuLogoRandomize", false);
	mlMenuRandomizeLogoNum = gpBase->mpMenuCfg->GetInt("Main", "MainMenuLogoRandomizeNum", 0);
	
	mvLogoPos = gpBase->mpMenuCfg->GetVector2f("Main", "MainMenuLogoStartRelativePos", 0) * mvScreenSize;
	mvLogoPos.z = 2;

	mfLogoSize = -1.0f;
	mvLogoSize = cVector2f(0, 0);

	float fLogoSizeUniform = gpBase->mpMenuCfg->GetFloat("Main", "MainMenuLogoRelativeSizeUniform", -1.0f);
	if (fLogoSizeUniform > 0.0f)
	{
		float fRelSize = (mvScreenSize.x + mvScreenSize.y) / 4000.0f;
		mfLogoSize = fLogoSizeUniform * fRelSize;
	}
	else
	{
		mvLogoSize = gpBase->mpMenuCfg->GetVector2f("Main", "MainMenuLogoRelativeSize", 0) * mvScreenSize;
	}

	msMusic = gpBase->mpMenuCfg->GetString("Main", "Music", "");
	msZoomSound = gpBase->mpMenuCfg->GetString("Main", "ZoomSound", "");

	mfBgCamera_FOV= cMath::ToRad(gpBase->mpMenuCfg->GetFloat("Main", "BGCamera_FOV", 0.1f));
	mfBgCamera_ZoomedFOV = cMath::ToRad(gpBase->mpMenuCfg->GetFloat("Main", "BGCamera_ZoomedFOV", 1)); 
	
	///////////////////////////////
	//Load data
	mpFont = NULL;

	// Pause menu overlay
	mpPauseMenuOverlay			= NULL;
	mfPauseMenuOverlayPosY		= mvScreenSize.y;
	mfPauseMenuOverlayStartY	= mfPauseMenuOverlayPosY;
	mfPauseMenuOverlayPrevGoalY	= mfPauseMenuOverlayPosY;

	mpBlackFade = mpGui->CreateGfxFilledRect(cColor(0,1),eGuiMaterial_Alpha);

	mpBgCamera = NULL;
	mpBgWorld = NULL;

	///////////////////////////////
	//Setup variables
	mbGuiCreated = false;

	mbExiting = false;
	mbRecreateGui = false;

	mCurrentWindow = eLuxMainMenuWindow_LastEnum;

	mpLastFocusedItem = NULL;

	Reset();
}

//-----------------------------------------------------------------------

cLuxMainMenu::~cLuxMainMenu()
{
	for(size_t i=0; i<mvWindows.size(); ++i)
	{
		if(mvWindows[i]) hplDelete(mvWindows[i]);
	}
}

void cLuxMainMenu::OnQuit()
{
    cLuxMapHandler *mpMapHandler = gpBase->mpMapHandler;
    if(mpMapHandler->GetCurrentMap())
    {
        //Save
        gpBase->mpSaveHandler->AutoSave();
        // Destroy Map
        mpMapHandler->DestroyMap(mpMapHandler->GetCurrentMap(),false);

        //Reset game
        gpBase->mpEngine->GetUpdater()->BroadcastMessageToAll(eUpdateableMessage_Reset);
        gpBase->SetCustomStory(NULL);
    }
    
    //Quit Game
    mExitMessage = eLuxMainMenuExit_QuitGame;
    OnMenuExit();
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// PUBLIC METHODS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

void cLuxMainMenu::LoadUserConfig()
{
}

void cLuxMainMenu::SaveUserConfig()
{
	 
}

void cLuxMainMenu::OnClearFonts()
{
}

void cLuxMainMenu::LoadFonts()
{
	tString sFontFile = gpBase->mpMenuCfg->GetString("Main","TopMenuFont","menu.fnt");
	mpFont = LoadFont(sFontFile);

	if(mpFont == NULL)
		mpFont = LoadFont("menu.fnt");
}

//-----------------------------------------------------------------------

void cLuxMainMenu::OnStart()
{
}

//-----------------------------------------------------------------------


void cLuxMainMenu::Reset()
{
	//TODO: Destroy world and camera too!
	if(mpBgWorld)
		mpScene->DestroyWorld(mpBgWorld);
	if(mpBgCamera)
		mpScene->DestroyCamera(mpBgCamera);

	mpViewport->SetCamera(NULL);
	mpViewport->SetWorld(NULL);

	mpBgWorld = NULL;
	mpBgCamera = NULL;
}

//-----------------------------------------------------------------------

void cLuxMainMenu::OnEnterContainer(const tString& asOldContainer)
{
	//Unlock input if not in window
	if(gpBase->mpConfigHandler->mDisplayMode != eDisplayMode_Fullscreen) 
	{
		gpBase->mpEngine->GetInput()->GetLowLevel()->LockInput(false);
	}

	gpBase->mpEngine->GetInput()->GetLowLevel()->RelativeMouse(false);

	////////////////////////////
	//Set up states and viewport
	gpBase->mpInputHandler->ChangeState(eLuxInputState_MainMenu);

	mpViewport->SetActive(true);
	mpViewport->SetVisible(true);

	mpGuiSet->SetActive(true);
	mpGui->SetFocus(mpGuiSet);

	if(gpBase->mpMapHandler->MapIsLoaded()==false)
	{
		cMusicHandler* pMusHandler = gpBase->mpEngine->GetSound()->GetMusicHandler();
		pMusHandler->Play(msMusic, 1.0f, 0.35f, true, false);
		
		gpBase->SetDifficulty(eLuxDifficultyLevel(0));
	}
	else
	{
		ProgLog(eLuxProgressLogLevel_Low, "Enter main menu.");
		gpBase->mpMapHandler->PauseSoundsAndMusic();
	}

	if(gpBase->mpInputHandler->IsGamepadPresent() == false)
	{
		mpGuiSet->SetDrawMouse(true);
		mpGuiSet->SetMouseMovementEnabled(true);
	}
	else if(gpBase->mpInputHandler->IsGamepadPresent())
	{
		mpGuiSet->SetDrawMouse(false);
		mpGuiSet->SetMouseMovementEnabled(false);
	}

	////////////////////////////
	//Set up menu variables

	mfMenuFadeAlpha = 1.0f;	//Fade in from black or from sharp -> blurry if ingame
	
	mbExiting = false;

	mCurrentWindow = eLuxMainMenuWindow_LastEnum;

	CreateGui();
	CreateShaders();
	CreateBackground();

	////////////////////////////////////
	//No User Config, start with Profiles
	if(gpBase->mpUserConfig==NULL)
	{
		SetWindowActive(eLuxMainMenuWindow_Profiles);
	}
	
	//Always fade in top menu:
	mfTopMenuAlpha =0.01f;
	UpdateTopMenu(1.0f/60.0f);

	mfCamTimer = 0.0f;

	////////////////////////////////////
	//Debug
	if(gbDebug_FastLoadOptions)
	{
		gpBase->SetProfile(gpBase->msDefaultProfileName);
		gpBase->InitUserConfig();
		gpBase->mpMainMenu->RecreateGui();

		SetWindowActive(eLuxMainMenuWindow_Options);
	}
}

//-----------------------------------------------------------------------

void cLuxMainMenu::OnLeaveContainer(const tString& asNewContainer)
{
	//Unlock input if not in window
	if (gpBase->mpDebugHandler->GetDebugWindowActive() == false)
	{
		if(	gpBase->mpConfigHandler->mDisplayMode != eDisplayMode_Fullscreen)
		{
			gpBase->mpEngine->GetInput()->GetLowLevel()->LockInput(true);
		}
		gpBase->mpEngine->GetInput()->GetLowLevel()->RelativeMouse(true);
	}

	////////////////////////////
	//Turn off music
	if(gpBase->mpMapHandler->MapIsLoaded()==false)
	{
		cMusicHandler* pMusHandler = gpBase->mpEngine->GetSound()->GetMusicHandler();
		pMusHandler->Stop(0.33f);
	}

	////////////////////////////
	//Set up states
	mpViewport->SetActive(false);
	mpViewport->SetVisible(false);

	mpGuiSet->SetActive(false);

	DestroyBackground();
}

//-----------------------------------------------------------------------

void cLuxMainMenu::Update(float afTimeStep)
{
	//Log("Update start!\n");
	//Log("1\n");
	if(mbRecreateGui)
	{
		eLuxMainMenuWindow currentWindow = mCurrentWindow;
		mCurrentWindow = eLuxMainMenuWindow_LastEnum;
		//Log("1.1\n");
		CreateGui();
		//Log("1.2\n");
		SetWindowActive(currentWindow);

        mbRecreateGui = false;
	}

	//Log("2\n");
	UpdateBase(afTimeStep);
	//Log("3\n");
	UpdateTopMenu(afTimeStep);
	//Log("4\n");
	UpdatePauseMenuOverlay(afTimeStep);
	//Log("Update end!\n");

	//mpViewport->GetRenderSettings()->mbLog = true;
}

//-----------------------------------------------------------------------


void cLuxMainMenu::OnDraw(float afFrameTime)
{
	/////////////////////////////////
	// Pause menu
	// Screen background
	if(gpBase->mpMapHandler->MapIsLoaded())
	{
		if(	mfMenuFadeAlpha > 0 && mbExiting && mExitMessage != eLuxMainMenuExit_ReturnToGame )
		{
			mpGuiSet->DrawGfx(	mpBlackFade,cVector3f(0,0,50), mvScreenSize, cColor(1 ,mfMenuFadeAlpha));
		}

		//Pause menu overlay
		if(mpPauseMenuOverlay)
		mpGuiSet->DrawGfx(mpPauseMenuOverlay,cVector3f(0, mfPauseMenuOverlayPosY, 0.4f),mvScreenSize,cColor(1, 1));

		// Blur texture
		cGuiGfxElement* pScreenGfx		= gpBase->mpHelpFuncs->GetScreenCapture();
		cGuiGfxElement* pBlurScreenGfx	= gpBase->mpHelpFuncs->GetBlurredScreenCapture();
		if (pScreenGfx)
		{
			if (pScreenGfx && mfMenuFadeAlpha > 0)
				mpGuiSet->DrawGfx(pScreenGfx, cVector3f(0, 0, 0), mvScreenSize);

			if (pBlurScreenGfx)
				mpGuiSet->DrawGfx(pBlurScreenGfx, cVector3f(0, 0, 0.2f), mvScreenSize, cColor(1, 1 - mfMenuFadeAlpha));

			if (mfMenuFadeAlpha > 0 && mbExiting && mExitMessage != eLuxMainMenuExit_ReturnToGame)
			{
				mpGuiSet->DrawGfx(mpBlackFade, cVector3f(0, 0, 50), mvScreenSize, cColor(1, mfMenuFadeAlpha));
			}
		}
	}
	/////////////////////////////////
	// Main menu
	// 3D background
	else
	{
		if(mfMenuFadeAlpha > 0)
			mpGuiSet->DrawGfx(	mpBlackFade,cVector3f(0,0,50), mvScreenSize, cColor(1, mfMenuFadeAlpha));

		if (mpLogoGfx)
		{
			if (mfLogoSize > 0.0f)
			{
				cVector2f vSize = mpLogoGfx->GetImageSize() * mfLogoSize;
				mpGuiSet->DrawGfx(mpLogoGfx, mvLogoPos, vSize, cColor(1, mfTopMenuAlpha));
			}
			else
			{
				mpGuiSet->DrawGfx(mpLogoGfx, mvLogoPos, mvLogoSize, cColor(1, mfTopMenuAlpha));
			}
		}
	}
}

//-----------------------------------------------------------------------

void cLuxMainMenu::OnPostRender(float afFrameTime)
{
	//Debug:
	//Turn of logging so it only happens one frame?
	//mpViewport->GetRenderSettings()->mbLog->mbLog = true;
}

//-----------------------------------------------------------------------

void cLuxMainMenu::SetWindowActive(eLuxMainMenuWindow aWindow)
{
	if(mCurrentWindow == aWindow) return;

	eUserInputType inputType = gpBase->mpInputHandler->GetLastUserInputType();
	bool bDrawFocus = inputType == eUserInputType_Keyboard || inputType == eUserInputType_Gamepad;

	switch(aWindow)
	{
	case eLuxMainMenuWindow_Options:
	case eLuxMainMenuWindow_KeyConfig:
	case eLuxMainMenuWindow_LoadGame:
	case eLuxMainMenuWindow_Profiles:
	case eLuxMainMenuWindow_StartGame:
	case eLuxMainmenuWindow_Achievements:
	case eLuxMainMenuWindow_CustomStory:
	case eLuxMainMenuWindow_CustomStoryList:
		mpGuiSet->SetDrawFocus(bDrawFocus);
		break;
	default:
		mpGuiSet->SetDrawFocus(false);
		break;
	}

	if(mCurrentWindow != eLuxMainMenuWindow_LastEnum)
	{
		if(mvWindows[mCurrentWindow]) mvWindows[mCurrentWindow]->SetActive(false);
	}

	mCurrentWindow = aWindow;
	if(aWindow == eLuxMainMenuWindow_LastEnum)
	{
		SetTopMenuVisible(true);
	}
	else
	{
		SetTopMenuVisible(false);
		if(mvWindows[mCurrentWindow]) mvWindows[mCurrentWindow]->SetActive(true);
	}
}

//-----------------------------------------------------------------------

void cLuxMainMenu::ExitPressed()
{
	/////////////////////////
	//Top menu is active
	if(mCurrentWindow == eLuxMainMenuWindow_LastEnum)
	{
		if(gpBase->mpMapHandler->MapIsLoaded())
		{
			ExitMenu(eLuxMainMenuExit_ReturnToGame);
		}
	}
	/////////////////////////
	//Window is active
	else
	{
		iLuxMainMenuWindow *pWindow = mvWindows[mCurrentWindow];
        if(pWindow) pWindow->ExitPressed();		
	}

}

//-----------------------------------------------------------------------

void cLuxMainMenu::AppLostInputFocus()
{
	if(gpBase->mpMapHandler->MapIsLoaded()==false)
	{
		cMusicHandler* pMusHdlr = gpBase->mpEngine->GetSound()->GetMusicHandler();
		pMusHdlr->Pause();
	}
}

//-----------------------------------------------------------------------

void cLuxMainMenu::AppGotInputFocus()
{
	if(gpBase->mpMapHandler->MapIsLoaded()==false)
	{
		cMusicHandler* pMusHdlr = gpBase->mpEngine->GetSound()->GetMusicHandler();
		pMusHdlr->Resume();
	}
}

//-----------------------------------------------------------------------

void cLuxMainMenu::AppDeviceWasPlugged()
{
	bool bHasGamepad = gpBase->mpInputHandler->IsGamepadPresent();
	mpGuiSet->SetDrawFocus(bHasGamepad);
}

//-----------------------------------------------------------------------

void cLuxMainMenu::AppDeviceWasRemoved()
{
	AppDeviceWasPlugged();
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// PRIVATE METHODS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

void cLuxMainMenu::ExitMenu(eLuxMainMenuExit aMessage)
{
	SetTopMenuVisible(false);
	mbExiting = true;
	mExitMessage = aMessage;
	gpBase->mpInputHandler->ChangeState(eLuxInputState_Null);

	mpGuiSet->SetDrawMouse(false);
	mpGui->SetFocus(NULL);

	if(	aMessage == eLuxMainMenuExit_ContinueGame ||
		aMessage == eLuxMainMenuExit_StartGame)
	{
		if(msZoomSound != "")
			gpBase->mpEngine->GetSound()->GetSoundHandler()->PlayGui(msZoomSound, false, false,1.0f);
	}

	if (aMessage == eLuxMainMenuExit_QuitToMenu || aMessage == eLuxMainMenuExit_QuitAndSave)
	{
		tString mapName = gpBase->mpMapHandler->GetCurrentMap()->GetName();
		if (mapName == "00_rainy_hall" || mapName == "01_old_archives")
		{
			if(!gpBase->mpCustomStory && !gpBase->mbGameFullConversion)
			gpBase->UnlockAchievement("NOPE");
		}
	}
}

//-----------------------------------------------------------------------

void cLuxMainMenu::OnMenuExit()
{
	switch(mExitMessage)
	{
	////////////////
	// Quit Game
	case eLuxMainMenuExit_QuitGame:

		if(gpBase->mpDemoEnd && gpBase->mpDemoEnd->ShowOnAllExit())
			gpBase->SetContainer("DemoEnd");
		else
			gpBase->mpEngine->Exit();
		
		break;
	////////////////
	// Return To Game
	case eLuxMainMenuExit_ReturnToGame:
		
		ProgLog(eLuxProgressLogLevel_Low, "Return to game from menu");

		gpBase->mpInputHandler->ChangeState(eLuxInputState_Game);
		gpBase->SetContainer("Default");

		break;
	////////////////
	// Start Game
	case eLuxMainMenuExit_StartGame:

		gpBase->mpInputHandler->ChangeState(eLuxInputState_Game);

		//THIS IS VERY TEMP!
		//TODO: FIX!
		{
			if(gpBase->mpUserConfig==NULL)
			{
				gpBase->CreateProfile(gpBase->msDefaultProfileName);
				gpBase->SetProfile(gpBase->msDefaultProfileName);
				gpBase->InitUserConfig();
			}
			
			if (gpBase->GetDifficulty() == eLuxDifficultyLevel_Hard)
				gpBase->mpSaveHandler->SetHardModeRunID();

			gpBase->SetContainer("Default");

			gpBase->StartGame("", "", ""); //""= using user config values.
		}
		break;

	////////////////
	// Continue Game
	case eLuxMainMenuExit_ContinueGame:
		{

			gpBase->mpInputHandler->ChangeState(eLuxInputState_Game);

			if(gpBase->mpUserConfig==NULL)
			{
				gpBase->CreateProfile(gpBase->msDefaultProfileName);
				gpBase->SetProfile(gpBase->msDefaultProfileName);
				gpBase->InitUserConfig();
			}

			gpBase->SetContainer("Default");
			gpBase->mpEngine->GetUpdater()->BroadcastMessageToAll(eUpdateableMessage_Reset);

			gpBase->mpSaveHandler->AutoLoad(true);
		}
		break;
	////////////////
	// Quit To Menu
	case eLuxMainMenuExit_QuitToMenu:
		{
			gpBase->mpLoadScreenHandler->DrawMenuScreen();
			
			//Delete flashback save backup
			gpBase->mpSaveHandler->FireFlashbackCleanup();

			//Reset game
			gpBase->mpEngine->GetUpdater()->BroadcastMessageToAll(eUpdateableMessage_Reset);
			gpBase->SetCustomStory(NULL);

			//Start up menu again
			OnLeaveContainer("");
			OnEnterContainer("");
		}
		break;
	
	////////////////
	// Quit And Save
	case eLuxMainMenuExit_QuitAndSave:
		{
			gpBase->mpLoadScreenHandler->DrawMenuScreen();

			//Save
			gpBase->mpSaveHandler->AutoSave(_W("MANUAL"));
			gpBase->mpSaveHandler->ArmFlashbackCleanup(false);

			//Destroy map
			cLuxMapHandler *mpMapHandler = gpBase->mpMapHandler;
			if(mpMapHandler->GetCurrentMap())
			{
				mpMapHandler->DestroyMap(mpMapHandler->GetCurrentMap(),false);
			}
			
			//Reset game
			gpBase->mpEngine->GetUpdater()->BroadcastMessageToAll(eUpdateableMessage_Reset);
			gpBase->SetCustomStory(NULL);

			//Start up menu again
			OnLeaveContainer("");
			OnEnterContainer("");
		}
		break;
        
	}
}

//-----------------------------------------------------------------------

void cLuxMainMenu::UpdateBase(float afTimeStep)
{
	//////////////////////////
	//Exiting the main menu
	if(mbExiting)
	{
		//Do checks
		float fFadeSpeed = mfMainFadeOutTimeFast;
		bool bZoomCamera = false;

		if(	mExitMessage == eLuxMainMenuExit_StartGame ||
			mExitMessage == eLuxMainMenuExit_ContinueGame)
		{
			bZoomCamera = true;
			fFadeSpeed = mfMainFadeOutTimeSlow;
		}

		//Zoom in camera
		if(bZoomCamera && mpBgCamera)
		{
			mpBgCamera->SetFOV(mfBgCamera_FOV*(1.0f-mfMenuFadeAlpha) + mfBgCamera_ZoomedFOV*mfMenuFadeAlpha);
		}

		//Fade or exit!
		if(mfMenuFadeAlpha < 1.0f)
		{
			mfMenuFadeAlpha += afTimeStep * (1.0f/fFadeSpeed);
			if(mfMenuFadeAlpha > 1.0f) mfMenuFadeAlpha =1.0f;

			//gpBase->mpEngine->GetSound()->GetLowLevel()->SetVolume(1-mfMenuFadeAlpha);
		}
		else
		{
			OnMenuExit();
		}
	}
	//////////////////////////
	//Normal operation
	else
	{
		if (mpBgCamera && !gpBase->mpMapHandler->MapIsLoaded())
		{
			mfCamTimer += afTimeStep;

			float fT = cMath::Clamp(mfCamTimer / mfMainFadeOutTimeSlow, 0.0f, 1.0f);
			fT = 1.0f - powf(1.0f - fT, 3.0f);

			mpBgCamera->SetFOV(mfBgCamera_ZoomedFOV * (1.0f - fT) + mfBgCamera_FOV * fT);
		}

		if(mfMenuFadeAlpha > 0.0f)
		{
			mfMenuFadeAlpha -= afTimeStep * (1.0f/mfMainFadeInTime);
			if(mfMenuFadeAlpha < 0.0f) mfMenuFadeAlpha =0;
		}
	}
}

//-----------------------------------------------------------------------

void cLuxMainMenu::UpdateTopMenu(float afTimeStep)
{
	bool bAlphaChanged = false;

	////////////////
	// Visible
	if(mbTopMenuVisible && mbExiting==false)
	{
		if(mfTopMenuAlpha < 1.0f)
		{
			mfTopMenuAlpha += afTimeStep * (1.0f/mfTopMenuFadeInTime);
			if(mfTopMenuAlpha >1) mfTopMenuAlpha =1;
			bAlphaChanged = true;
		}
	}
	////////////////
	// Not Visible
	else
	{
		if(mfTopMenuAlpha > 0.0f)
		{
			mfTopMenuAlpha -= afTimeStep * (1.0f/mfTopMenuFadeOutTime);
			if(mfTopMenuAlpha <0) mfTopMenuAlpha =0;
			bAlphaChanged = true;
		}
	}


	////////////////////
	// Update widgets
	if(bAlphaChanged)
	{
		for(size_t i=0; i<mvTopMenuLabels.size(); ++i)
		{
			cWidgetLabel *pLabel = mvTopMenuLabels[i];

			cColor col = pLabel->GetDefaultFontColor();
			pLabel->SetDefaultFontColor(cColor(col.r, col.g, col.b, mfTopMenuAlpha));
		}
	}

	for (size_t i = 0; i < mvTopMenuLabels.size(); ++i)
	{
		cWidgetLabel *pLabel = mvTopMenuLabels[i];
		if (pLabel->GetName() == "Save")
		{
			if (pLabel->HasFocus())
			{
				mbFadeInDescription = true;
			}
			else
			{
				mbFadeInDescription = false;
			}
			break;
		}
	}


	if (mbFadeInDescription)
	{
		mfDescriptionAlpha += afTimeStep;
		if (mfDescriptionAlpha > 1.0f)
			mfDescriptionAlpha = 1.0f;
	}
	else
	{
		mfDescriptionAlpha -= afTimeStep;
		if (mfDescriptionAlpha < 0.5f)
			mfDescriptionAlpha = 0.5f;
	}
}

//-----------------------------------------------------------------------

void cLuxMainMenu::SetTopMenuVisible(bool abVisible)
{
	mbTopMenuVisible = abVisible;
	if(abVisible)
	{
		mpGuiSet->SetDefaultFocusNavWidget(mvTopMenuLabels.front());
		mpGuiSet->SetFocusedWidget(mpLastFocusedItem);

	}
	else
	{
		for(size_t i=0; i<mvTopMenuLabels.size(); ++i)
		{
			iWidget* pLabel = mvTopMenuLabels[i];
			if(pLabel->HasFocus())
			{
				mpLastFocusedItem = pLabel;
				
				break;
			}
		}
	}
}

//-----------------------------------------------------------------------

void cLuxMainMenu::UpdatePauseMenuOverlay(float afTimeStep)
{
	mfPauseMenuOverlayTimer += afTimeStep;
	float fWantedHeight = mbExiting ? mvScreenSize.y : mvTopMenuStartPos.y;

	if(fWantedHeight != mvScreenSize.y)
	{
		switch (mCurrentWindow)
		{
		case eLuxMainMenuWindow_Options:
			fWantedHeight = mvScreenSize.y;
			break;

		case eLuxMainMenuWindow_LastEnum:
			fWantedHeight = mvTopMenuStartPos.y;
			break;

		default:
			fWantedHeight = 0.0f;
			break;
		}
	}

	if (fWantedHeight != mfPauseMenuOverlayPrevGoalY)
	{
		mfPauseMenuOverlayStartY = mfPauseMenuOverlayPosY;
		mfPauseMenuOverlayTimer = 0.0f;
		mfPauseMenuOverlayPrevGoalY = fWantedHeight;
	}

	float fT = cMath::Clamp(mfPauseMenuOverlayTimer / mfPauseMenuOverlayMoveTime, 0.0f, 1.0f);
		  fT = cMath::SmoothCurve(fT);
	mfPauseMenuOverlayPosY = cMath::Interpolate(mfPauseMenuOverlayStartY, fWantedHeight, fT);
}

//-----------------------------------------------------------------------

void cLuxMainMenu::CreateGui()
{
	/////////////////////////////
	//If Gui is already created, then delete all widget before creating them again
	if(mbGuiCreated)
	{
		mpGuiSet->DestroyAllWidgets();
	}

	//////////////////////////
	// Create the gui parts
	CreateTopMenuGui();

	//////////////////////
	// Create the windows
	for(size_t i=0; i<mvWindows.size(); ++i)
	{
		iLuxMainMenuWindow *pWindow = mvWindows[i];
		if(pWindow){
			pWindow->CreateGui();
			pWindow->SetActive(false);
		}
	}

	mbGuiCreated = true;
}

//-----------------------------------------------------------------------

void cLuxMainMenu::SetupTopMenuLabel(cWidgetLabel *apLabel)
{
	apLabel->SetTextAlign(eFontAlign_Center);
	apLabel->SetDefaultFontColor(cColor(1,1));
	apLabel->SetDefaultFontSize(mvTopMenuFontSize*mfTopMenuFontSizeMul);
	apLabel->SetDefaultFontType(mpFont);
	apLabel->AddCallback(eGuiMessage_MouseEnter,this, kGuiCallback(TopMenuTextMouseEnter));
	apLabel->AddCallback(eGuiMessage_MouseLeave,this, kGuiCallback(TopMenuTextMouseLeave));
	apLabel->AddCallback(eGuiMessage_UIButtonPress, this, kGuiCallback(TopMenuTextPress));
	apLabel->AddCallback(eGuiMessage_GotFocus, this, kGuiCallback(TopMenuGotFocus));
	apLabel->AddCallback(eGuiMessage_OnDraw,this, kGuiCallback(TopMenuTextDraw));
	apLabel->SetAutogenerateSize(true);
	apLabel->SetPosition(apLabel->GetLocalPosition() - cVector3f(apLabel->GetSize().x*0.5f,0,0));

	/////////////////////////////////////////////////////
	// Set up navigation
	if (mvTopMenuLabels.empty() == false)
	{
		iWidget* pPrevLabel = mvTopMenuLabels.back();
		pPrevLabel->SetFocusNavigation(eUIArrow_Down, apLabel);

		apLabel->SetFocusNavigation(eUIArrow_Up, pPrevLabel);
	}
	mvTopMenuLabels.push_back(apLabel);
}

//-----------------------------------------------------------------------

void cLuxMainMenu::CreateTopMenuGui()
{
	///////////////////
	//Set up variables
	cWidgetLabel *pLabel =0;

	float fInvScreenRatio = mvScreenSize.y / mvScreenSize.x;
	float fWidthMul = fInvScreenRatio / (3.0f/4.0f);
	
	cVector2f vSize(mvScreenSize.x*0.15f, mvTopMenuFontSize.y);
	cVector3f vPos = gpBase->mpMapHandler->MapIsLoaded() ? mvTopMenuStartPosInGame : mvTopMenuStartPos;


	///////////////////
	//Init
	mvTopMenuLabels.clear();

	//TODO: Move these?
	mbTopMenuVisible = true;
	mfTopMenuAlpha = 1.0f;
	
	///////////////////
	//Create labels
	tWStringVec vLabels;
	vLabels.push_back(kTranslate("MainMenu","Continue"));
	vLabels.push_back(kTranslate("MainMenu","Back To Game"));
	vLabels.push_back(kTranslate("MainMenu","Start Game"));
	vLabels.push_back(kTranslate("MainMenu","Load Game"));
	vLabels.push_back(kTranslate("MainMenu","Custom Map"));
	vLabels.push_back(kTranslate("MainMenu","Options"));
	vLabels.push_back(kTranslate("MainMenu","Change Profile"));
	vLabels.push_back(kTranslate("MainMenu","Exit"));
	vLabels.push_back(kTranslate("MainMenu","ExitToMainMenu"));
	vLabels.push_back(kTranslate("MainMenu","ExitAndSave"));
	vLabels.push_back(kTranslate("MainMenu","SkipFlashback"));

	/////////////////////////////////////////////////
	// Set up font size to fit screen size
	// Determine longest label

	float fMaxLabelLength = 0;
	int lLongestStringSize;
	// Create a temp label to be able to access font data
	pLabel = mpGuiSet->CreateWidgetLabel();
	for(size_t i=0;i<vLabels.size();++i)
	{
		const tWString& sLabel = vLabels[i];

		float fLabelLength = pLabel->GetDefaultFontType()->GetLength(mvTopMenuFontSize, sLabel.c_str());

		if(fMaxLabelLength < fLabelLength)
		{
			fMaxLabelLength = fLabelLength;
			lLongestStringSize = (int)sLabel.size();
		}
	}
	mpGuiSet->DestroyWidget(pLabel);

	float fSafeMaxLabelLength = mvScreenSize.x * 0.35f;
	mfTopMenuFontSizeMul = 1.0f;

	///////////////////////////////////////////////////////////
	// If longest label is longer than safe length, compute new length
	if(fMaxLabelLength>fSafeMaxLabelLength)
	{
		float fCharWidth = fSafeMaxLabelLength/lLongestStringSize;
		mfTopMenuFontSizeMul = fCharWidth/mvTopMenuFontSize.x;

		mfTopMenuFontSizeMul = cMath::Clamp(mfTopMenuFontSizeMul, 0.7f, mfTopMenuFontSizeMul);
	}

	float fRowAdd = mvTopMenuFontSize.y*mfTopMenuFontSizeMul*1.3f;

	///////////////
	//Continue
	if(gpBase->mpMapHandler->MapIsLoaded()==false && gpBase->mpSaveHandler->SaveFileExists()) 
	{
		pLabel = mpGuiSet->CreateWidgetLabel(vPos,0,kTranslate("MainMenu","Continue"));
		pLabel->AddCallback(eGuiMessage_MouseDown,this, kGuiCallback(PressContinue));
		SetupTopMenuLabel(pLabel);
		vPos.y += fRowAdd;
	}

	///////////////
	//Start game
	if(gpBase->mpMapHandler->MapIsLoaded()) 
	{
		pLabel = mpGuiSet->CreateWidgetLabel(vPos,0,kTranslate("MainMenu","Back To Game"));
		pLabel->AddCallback(eGuiMessage_MouseDown,this, kGuiCallback(PressBackToGame));
	}
	else
	{
		pLabel = mpGuiSet->CreateWidgetLabel(vPos,0,kTranslate("MainMenu","Start Game"));
		pLabel->AddCallback(eGuiMessage_MouseDown,this, kGuiCallback(PressStartGame));
	}
	SetupTopMenuLabel(pLabel);
	vPos.y += fRowAdd;

	///////////////
	//Load game
	if(gpBase->mpSaveHandler->SaveFileExists() && gpBase->mpMapHandler->MapIsLoaded()==false)
	{
		pLabel = mpGuiSet->CreateWidgetLabel(vPos,0,kTranslate("MainMenu","Load Game"));
		pLabel->AddCallback(eGuiMessage_MouseDown,this,kGuiCallback(PressLoadGame));
		SetupTopMenuLabel(pLabel);
		vPos.y += fRowAdd;
	}

	///////////////
	//Custom map
	if(gpBase->mpMapHandler->MapIsLoaded()==false && gpBase->mbAllowCustomStories) 
	{
		pLabel = mpGuiSet->CreateWidgetLabel(vPos,0,kTranslate("MainMenu","Custom Map"));
		pLabel->AddCallback(eGuiMessage_MouseDown, this, kGuiCallback(PressCustomStory));
		SetupTopMenuLabel(pLabel);
		vPos.y += fRowAdd;
	}
	
	///////////////
	//Achievements
	bool bCustomStory = gpBase->mpCustomStory;
	bool bCSAchievements = bCustomStory && gpBase->mpAchievementHandler_Local_CustomStories->GetAchievementsVec().size() > 0;
	bool bGameAchievements = !bCustomStory && gpBase->mpAchievementHandler_Local->GetAchievementsVec().size() > 0;
	
	if(bCSAchievements || bGameAchievements)
	{
		pLabel = mpGuiSet->CreateWidgetLabel(vPos, 0, kTranslate("MainMenu", "Achievements"));
		pLabel->AddCallback(eGuiMessage_MouseDown, this, kGuiCallback(PressAchievements));
		SetupTopMenuLabel(pLabel);
		vPos.y += fRowAdd;
	}

	///////////////
	//Options
	pLabel = mpGuiSet->CreateWidgetLabel(vPos,0,kTranslate("MainMenu","Options"));
	pLabel->AddCallback(eGuiMessage_MouseDown,this, kGuiCallback(PressOptions));
	SetupTopMenuLabel(pLabel);
	vPos.y += fRowAdd;

	///////////////
	//Change profile
	if (!gpBase->DeveloperMode() && !gpBase->mpMapHandler->MapIsLoaded())
	{
		pLabel = mpGuiSet->CreateWidgetLabel(vPos,0,kTranslate("MainMenu","Change Profile"));
		pLabel->AddCallback(eGuiMessage_MouseDown,this, kGuiCallback(PressChangeProfile));
		SetupTopMenuLabel(pLabel);
		vPos.y += fRowAdd;
	}
	
	///////////////
	//Exit
	if(gpBase->mpMapHandler->MapIsLoaded()==false || gpBase->mbExitMenuDirectly || gpBase->DeveloperMode()) 
	{
		pLabel = mpGuiSet->CreateWidgetLabel(vPos,0,kTranslate("MainMenu","Exit"));
		pLabel->AddCallback(eGuiMessage_MouseDown,this, kGuiCallback(PressExit));
		SetupTopMenuLabel(pLabel);
		vPos.y += fRowAdd;

		if (gpBase->DeveloperMode() && gpBase->mpMapHandler->MapIsLoaded() && !gpBase->mpPlayer->IsDead() && gpBase->GetDifficulty() != eLuxDifficultyLevel_Hard)
		{
			pLabel = mpGuiSet->CreateWidgetLabel(vPos, 0, kTranslate("MainMenu", "ExitAndSave"));
			pLabel->AddCallback(eGuiMessage_MouseDown, this, kGuiCallback(PressExitAndSave));
			SetupTopMenuLabel(pLabel);
			vPos.y += fRowAdd;
		}
	}
	else
	{
		pLabel = mpGuiSet->CreateWidgetLabel(vPos,0,kTranslate("MainMenu","ExitToMainMenu"));
		pLabel->AddCallback(eGuiMessage_MouseDown,this, kGuiCallback(PressExitToMainMenu));
		SetupTopMenuLabel(pLabel);
		vPos.y += fRowAdd;

		if(gpBase->mpPlayer->IsDead()==false && gpBase->GetDifficulty() != eLuxDifficultyLevel_Hard)
		{
			// Set up label right above
			pLabel = mpGuiSet->CreateWidgetLabel(vPos,0,kTranslate("MainMenu","ExitAndSave"));
			pLabel->AddCallback(eGuiMessage_MouseDown, this, kGuiCallback(PressExitAndSave));
			SetupTopMenuLabel(pLabel);
			vPos.y += fRowAdd;
		}
	}

	///////////////
	//Skip Flashback
	if (gpBase->mpMapHandler->MapIsLoaded() && gpBase->mpPlayer->GetHelperFlashback()->IsActive())
	{
		pLabel = mpGuiSet->CreateWidgetLabel(vPos, 0, kTranslate("MainMenu", "SkipFlashback"));
		pLabel->AddCallback(eGuiMessage_MouseDown, this, kGuiCallback(PressSkipFlashback));
		SetupTopMenuLabel(pLabel);
		mpSkipFlashbackLabel = pLabel;
	}

	vPos.y += fRowAdd*2;
	
	/////////////////////////////////
	// Link first and last labels nav
	mvTopMenuLabels.front()->SetFocusNavigation(eUIArrow_Up, mvTopMenuLabels.back());
	mvTopMenuLabels.back()->SetFocusNavigation(eUIArrow_Down, mvTopMenuLabels.front());

	mpLastFocusedItem = mvTopMenuLabels.front();
	mpGuiSet->SetDefaultFocusNavWidget(mpLastFocusedItem);
	mpGuiSet->SetFocusedWidget(mpLastFocusedItem);

	/////////////////////////////////
	// Add Play Time Text
	mpPlayTimeLabel = mpGuiSet->CreateWidgetLabel(vPos, 0, gpBase->mpPlayTimeTracker->GetFormattedPlayTime((int)gpBase->mpPlayTimeTracker->GetPlayTime()));
	mpPlayTimeLabel->AddCallback(eGuiMessage_OnDraw, this, kGuiCallback(TopMenuTextDraw));
	mpPlayTimeLabel->SetTextAlign(eFontAlign_Center);
	mpPlayTimeLabel->SetDefaultFontColor(cColor(1.0f, 0.0f));
	mpPlayTimeLabel->SetDefaultFontSize(cVector2f(mvTopMenuFontSize.y , mvTopMenuFontSize.y) * mfTopMenuFontSizeMul * 0.5f);
	mpPlayTimeLabel->SetDefaultFontType(gpBase->mpSubtitleFont);
	mpPlayTimeLabel->SetAutogenerateSize(true);
	mpPlayTimeLabel->SetPosition(mpPlayTimeLabel->GetLocalPosition() - cVector3f(mpPlayTimeLabel->GetSize().x * 0.5f, 0, 0));
	mpPlayTimeLabel->SetVisible(gpBase->mpMapHandler->MapIsLoaded());
	mpPlayTimeLabel->SetEnabled(gpBase->mpMapHandler->MapIsLoaded());
}

//-----------------------------------------------------------------------

void cLuxMainMenu::CreateShaders()
{
	cPostEffectComposite* pPostEffectComp = mpGraphics->CreatePostEffectComposite();
	mpViewport->SetPostEffectComposite(pPostEffectComp);
	int lPrio = 100;

	//Bloom
	cPostEffectParams_HDRBloom postBloomParams;
	iPostEffect *pPostEffect_Bloom = mpGraphics->CreatePostEffect(&postBloomParams);
	pPostEffectComp->AddPostEffect(pPostEffect_Bloom, lPrio--);
	pPostEffect_Bloom->SetActive(true);

	//Tonemapping & exposure
	cPostEffectParams_Tonemap toneMapParams;
	iPostEffect *pPostEffect_Tonemap = mpGraphics->CreatePostEffect(&toneMapParams);
	pPostEffectComp->AddPostEffect(pPostEffect_Tonemap, lPrio--);
	pPostEffect_Tonemap->SetActive(true);

	//Color grade
	cPostEffectParams_ColorGrade colorGradeParams;
	iPostEffect *pPostEffect_ColorGrade = mpGraphics->CreatePostEffect(&colorGradeParams);
	pPostEffectComp->AddPostEffect(pPostEffect_ColorGrade, lPrio--);
	pPostEffect_ColorGrade->SetActive(true);

	//Lens Distortion
	cPostEffectParams_LensDistortion lensDistParams;
	lensDistParams.mbBarrelDistortion	 = false;
	lensDistParams.mbChromaticAberration = false;
	iPostEffect *pPostEffect_LensDistortion = mpGraphics->CreatePostEffect(&lensDistParams);
	pPostEffectComp->AddPostEffect(pPostEffect_LensDistortion, lPrio--);
	pPostEffect_LensDistortion->SetActive(true);

	//FXAA
	cPostEffectParams_FXAA fxaaParams;
	iPostEffect* pPostEffect_FXAA = mpGraphics->CreatePostEffect(&fxaaParams);
	pPostEffectComp->AddPostEffect(pPostEffect_FXAA, lPrio--);
	pPostEffect_FXAA->SetActive(true);

	//Sharpen
	cPostEffectParams_Sharpen sharpenParams;
	sharpenParams.mfSharpenStrength = 3.0f;
	iPostEffect* pPostEffect_Sharpen = mpGraphics->CreatePostEffect(&sharpenParams);
	pPostEffectComp->AddPostEffect(pPostEffect_Sharpen, lPrio--);
	pPostEffect_Sharpen->SetActive(true);

	//sRGB Encode
	cPostEffectParams_sRGBEncode encodeParams;
	iPostEffect *pPostEffect_sRGBEncode = mpGraphics->CreatePostEffect(&encodeParams);
	pPostEffectComp->AddPostEffect(pPostEffect_sRGBEncode, INT_MIN);
	pPostEffect_sRGBEncode->SetDisabled(!gpBase->mpEngine->GetGraphics()->GetLowLevel()->GetStandardRGBPipeline());
}

//-----------------------------------------------------------------------

void cLuxMainMenu::CreateBackground()
{
	////////////////////////////////////////////////////////
	// Pause Menu
	// Blur background
	if(gpBase->mpMapHandler->MapIsLoaded() && !mbPauseMenuUseMainMenuScene)
	{
		// Gradient
		tString sPauseMenuOverlay = "pause_menu_gradient.tga";
		mpPauseMenuOverlay = mpGui->CreateGfxTexture("graphics/main_menu/" + sPauseMenuOverlay, eGuiMaterial_Modulative, eTextureType_2D);
		iTexture* pOverlayTex = mpPauseMenuOverlay->GetTexture();
		pOverlayTex->SetUseMipMaps(false);
		pOverlayTex->SetFilter(eTextureFilter_Nearest);
	}

	////////////////////////////////////////////////////////
	// Main Menu
	// Load scene
	else
	{
		tString sLogo = msMenuLogo;
		if (mbMenuRandomizeLogo && mlMenuRandomizeLogoNum > 1)
		{
			tString::size_type lDot = sLogo.find_last_of('.');
			if (lDot != tString::npos)
			{
				sLogo.insert(lDot, "_" + cString::ToString(cMath::RandRectl(1, mlMenuRandomizeLogoNum)));
				Log("--------- Random Menu logo: '%s' ---------\n", sLogo);
			}
		}

		mpLogoGfx = mpGui->CreateGfxImage(sLogo, mbMenuLogoAdditive ? eGuiMaterial_Additive : eGuiMaterial_Alpha);
		if (mpLogoGfx && mfLogoSize <= 0.0f)
		{
			float fLogoAspect = mpLogoGfx->GetActiveSize().x / mpLogoGfx->GetActiveSize().y;
			mvLogoSize.x = mvLogoSize.y*fLogoAspect;
		}

		/////////////////////////////////////
		// World set up (from menu config)
		tString sBGWorldFile = gpBase->mpMenuCfg->GetString("Main", "BGScene", "");
		if(gbDebug_SkipBGScene) sBGWorldFile = "";
		
		if(sBGWorldFile != "")	mpBgWorld = mpScene->LoadWorld(sBGWorldFile, 0);
		else					mpBgWorld = NULL;

		mpBgCamera = mpScene->CreateCamera(eCameraMoveMode_Fly);	
		mpBgCamera->SetRotateMode(eCameraRotateMode_Matrix);

		//Camera Settings
		cVector2f vScreenSize = gpBase->mpEngine->GetGraphics()->GetLowLevel()->GetScreenSizeFloat();
		float mfAspect = vScreenSize.x / vScreenSize.y;
		mpBgCamera->SetFOV(mfBgCamera_ZoomedFOV);
		mpBgCamera->SetAspect(mfAspect);


		cMatrixf mtxCamMatrix = cMatrixf::Identity;

		if(mpBgWorld)
		{
			cStartPosEntity* pStartPos = mpBgWorld->GetStartPosEntity("CameraPos");
			if(pStartPos)
				mtxCamMatrix = pStartPos->GetWorldMatrix();
			else
				Error("Could not find start pos entity CameraPos in '%s'\n", sBGWorldFile.c_str());
		}
		
		mpBgCamera->SetRotationMatrix(cMath::MatrixInverse(mtxCamMatrix.GetRotation()));
		mpBgCamera->SetPosition(mtxCamMatrix.GetTranslation());

		//////////////////////////
		// Shaders
		cRenderSettings* pRenderSettings	= mpViewport->GetRenderSettings();
		pRenderSettings->mbUseEdgeSmooth	= true;
		pRenderSettings->mbSSAOActive		= true;

		if (mpBgWorld) mpViewport->SetWorld(mpBgWorld);
		mpViewport->SetCamera(mpBgCamera);
	}
}

//-----------------------------------------------------------------------

void cLuxMainMenu::DestroyBackground()
{
	///////////////////////////
	//Main Menu (scene/map)
	if(mpBgWorld && mpBgCamera)
	{
		if(mpLogoGfx) mpGui->DestroyGfx(mpLogoGfx);

		mpScene->DestroyCamera(mpBgCamera);
		mpScene->DestroyWorld(mpBgWorld);

		mpViewport->SetWorld(NULL);
		mpViewport->SetCamera(NULL);

		mpLogoGfx = NULL;
		mpBgCamera = NULL;
		mpBgWorld = NULL;
	}
	///////////////////////////
	//Pause menu (blurred bg)
	else
	{
		if (mpPauseMenuOverlay) mpGui->DestroyGfx(mpPauseMenuOverlay);
		mpPauseMenuOverlay = NULL;
	}
}

//-----------------------------------------------------------------------

void cLuxMainMenu::PlaySound(tString& asSoundName)
{
	if (asSoundName != "") 
	{
		cSoundHandler* pSound = gpBase->mpEngine->GetSound()->GetSoundHandler();
		pSound->PlayGui(asSoundName, true, false, 1);
	}
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// GUI CALLBACKS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

bool cLuxMainMenu::TopMenuTextMouseEnter(iWidget* apWidget, const cGuiMessageData& aData)
{
	if (mbTopMenuVisible) 
	{
		mpGuiSet->SetFocusedWidget(apWidget);
	}
	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu, TopMenuTextMouseEnter);

bool cLuxMainMenu::TopMenuTextMouseLeave(iWidget* apWidget, const cGuiMessageData& aData)
{
	if(mbTopMenuVisible)
	{
		if(mpGuiSet->GetFocusedWidget()==apWidget)
			mpGuiSet->SetFocusedWidget(NULL);
	}
	//apWidget->SetDefaultFontColor(cColor(1.0f, mfTopMenuAlpha));
	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu, TopMenuTextMouseLeave);

bool cLuxMainMenu::TopMenuTextPress(iWidget* apWidget, const cGuiMessageData& aData)
{
	if (aData.mlVal & eUIButton_Primary)
	{
		return apWidget->ProcessMessage(eGuiMessage_MouseDown, aData);
	}
	else if(aData.mlVal&eUIButton_Secondary)
	{
		ExitPressed();
		return true;
	}
	return false;
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu, TopMenuTextPress);

bool cLuxMainMenu::TopMenuGotFocus(iWidget* apWidget, const cGuiMessageData& aData)
{
	if (mbTopMenuVisible)
		gpBase->mpSoundHandler->PlayUI(eLuxUISound_TopMenuHover);

	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu, TopMenuGotFocus);

bool cLuxMainMenu::TopMenuTextDraw(iWidget* apWidget, const cGuiMessageData& aData)
{
	float fMul = 1.0f;
	
	if (apWidget == mpPlayTimeLabel || apWidget == mpSkipFlashbackLabel)
	{
		fMul = 0.5f;
	}

	//////////////////////////////
	// Draw
	if (apWidget->HasFocus())
	{
		apWidget->SetDefaultFontColor(cColor(mvTopMenuFocusColor.r*fMul, mvTopMenuFocusColor.g*fMul, mvTopMenuFocusColor.b*fMul, mvTopMenuFocusColor.a *mfTopMenuAlpha));
	}
	else
	{
		apWidget->SetDefaultFontColor(cColor(mvTopMenuColor.r*fMul, mvTopMenuColor.g*fMul, mvTopMenuColor.b*fMul, mvTopMenuColor.a*mfTopMenuAlpha));
	}

	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu, TopMenuTextDraw);

//-----------------------------------------------------------------------

bool cLuxMainMenu::PressContinue(iWidget* apWidget, const cGuiMessageData& aData)
{
	if(mbTopMenuVisible==false)
		return true;

	SetTopMenuVisible(false);
	
	mpGuiSet->SetDrawFocus(gpBase->mpInputHandler->IsGamepadPresent());
	cGuiPopUpMessageBox *pPopUp = mpGuiSet->CreatePopUpMessageBox(_W(""),kTranslate("MainMenu","Continue old game?"),
										kTranslate("MainMenu","Yes"), kTranslate("MainMenu","No"),
										this,
										kGuiCallback(ClickedContinuePopup));
	pPopUp->GetGuiSet()->SetDrawFocus(mpGuiSet->GetDrawFocus());
	pPopUp->SetKillOnEscapeKey(false);

	gpBase->mpSoundHandler->PlayUI(eLuxUISound_TopMenuClick);

	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu, PressContinue)


bool cLuxMainMenu::ClickedContinuePopup(iWidget* apWidget, const cGuiMessageData& aData)
{
	bool bStartGame = aData.mlVal ==0 ? true : false;
	mpGuiSet->SetDrawFocus(false);

	if(bStartGame)
	{
		ExitMenu(eLuxMainMenuExit_ContinueGame);
	}
	else
	{
		SetTopMenuVisible(true);
	}

	gpBase->mpSoundHandler->PlayUI(bStartGame ? eLuxUISound_MenuPositive : eLuxUISound_MenuNegative);

	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu, ClickedContinuePopup)

//-----------------------------------------------------------------------

bool cLuxMainMenu::PressStartGame(iWidget* apWidget, const cGuiMessageData& aData)
{
	if(mbTopMenuVisible==false) return true;

	if(gpBase->GetDifficultyLevelsAllowed())
	{
		SetWindowActive(eLuxMainMenuWindow_StartGame);
	}
	else
	{
		cGuiPopUpMessageBox* pPopUp = mpGuiSet->CreatePopUpMessageBox(_W(""), kTranslate("MainMenu", "Start a new game?"),
			kTranslate("MainMenu", "Yes"), kTranslate("MainMenu", "No"),
			this,
			kGuiCallback(ClickedStartGamePopup));
	}
	
	gpBase->mpSoundHandler->PlayUI(eLuxUISound_TopMenuClick);

	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu, PressStartGame);

bool cLuxMainMenu::ClickedStartGamePopup(iWidget* apWidget, const cGuiMessageData& aData)
{
	bool bStartGame = aData.mlVal ==0 ? true : false;
	mpGuiSet->SetDrawFocus(false);
	
	if(bStartGame)
	{
		gpBase->SetCustomStory(NULL);
		ExitMenu(eLuxMainMenuExit_StartGame);
	}
	else
	{
		SetTopMenuVisible(true);
	}
	
	gpBase->mpSoundHandler->PlayUI(bStartGame ? eLuxUISound_MenuPositive : eLuxUISound_MenuNegative);

	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu, ClickedStartGamePopup);

//-----------------------------------------------------------------------

bool cLuxMainMenu::PressBackToGame(iWidget* apWidget, const cGuiMessageData& aData)
{
	if(mbTopMenuVisible==false)
		return true;

	ExitMenu(eLuxMainMenuExit_ReturnToGame);
	
	gpBase->mpSoundHandler->PlayUI(eLuxUISound_TopMenuClick);

	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu, PressBackToGame);

//-----------------------------------------------------------------------

bool cLuxMainMenu::PressLoadGame(iWidget* apWidget, const cGuiMessageData& aData)
{
	if(mbTopMenuVisible==false)
		return true;

	SetWindowActive(eLuxMainMenuWindow_LoadGame);

	gpBase->mpSoundHandler->PlayUI(eLuxUISound_TopMenuClick);

	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu, PressLoadGame);

bool cLuxMainMenu::ClickedLoadGamePopup(iWidget* apWidget, const cGuiMessageData& aData)
{
	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu, ClickedLoadGamePopup);

//-----------------------------------------------------------------------

bool cLuxMainMenu::PressCustomStory(iWidget* apWidget, const cGuiMessageData& aData)
{
	if(mbTopMenuVisible==false)
		return true;

	SetWindowActive(eLuxMainMenuWindow_CustomStoryList);

	gpBase->mpSoundHandler->PlayUI(eLuxUISound_TopMenuClick);

	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu, PressCustomStory);

bool cLuxMainMenu::PressAchievements(iWidget* apWidget, const cGuiMessageData& aData)
{
	if (mbTopMenuVisible == false)
		return true;

	SetWindowActive(eLuxMainmenuWindow_Achievements);

	gpBase->mpSoundHandler->PlayUI(eLuxUISound_TopMenuClick);

	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu, PressAchievements);

//-----------------------------------------------------------------------

bool cLuxMainMenu::PressExit(iWidget* apWidget, const cGuiMessageData& aData)
{
	if(mbTopMenuVisible==false)
		return true;

	SetTopMenuVisible(false);
	
	mpGuiSet->SetDrawFocus(gpBase->mpInputHandler->IsGamepadPresent());
	cGuiPopUpMessageBox *pPopUp = mpGuiSet->CreatePopUpMessageBox(_W(""),kTranslate("MainMenu", "Sure you want to quit?"),
									kTranslate("MainMenu", "Yes"), kTranslate("MainMenu", "No"),
									this,
									kGuiCallback(ClickedExitPopup));
	pPopUp->GetGuiSet()->SetDrawFocus(mpGuiSet->GetDrawFocus());
	pPopUp->SetKillOnEscapeKey(false);

	gpBase->mpSoundHandler->PlayUI(eLuxUISound_TopMenuClick);

	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu, PressExit);

bool cLuxMainMenu::ClickedExitPopup(iWidget* apWidget, const cGuiMessageData& aData)
{
	bool bExit = aData.mlVal ==0 ? true : false;
	mpGuiSet->SetDrawFocus(false);

	if(bExit)
	{
		ExitMenu(eLuxMainMenuExit_QuitGame);
	}
	else
	{
		SetTopMenuVisible(true);
	}

	gpBase->mpSoundHandler->PlayUI(bExit ? eLuxUISound_MenuNegative : eLuxUISound_MenuPositive);

	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu, ClickedExitPopup);

//-----------------------------------------------------------------------

bool cLuxMainMenu::PressExitToMainMenu(iWidget* apWidget, const cGuiMessageData& aData)
{
	if(mbTopMenuVisible==false)
		return true;

	SetTopMenuVisible(false);

	mpGuiSet->SetDrawFocus(gpBase->mpInputHandler->IsGamepadPresent());
	cGuiPopUpMessageBox *pPopUp = mpGuiSet->CreatePopUpMessageBox(_W(""),kTranslate("MainMenu", "Sure you want to exit to main menu?"),
																kTranslate("MainMenu", "Yes"), kTranslate("MainMenu", "No"),
																this,
																kGuiCallback(ClickedExitToMainMenuPopup));
	pPopUp->GetGuiSet()->SetDrawFocus(mpGuiSet->GetDrawFocus());
	pPopUp->SetKillOnEscapeKey(false);
		
	gpBase->mpSoundHandler->PlayUI(eLuxUISound_TopMenuClick);

	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu, PressExitToMainMenu);

bool cLuxMainMenu::ClickedExitToMainMenuPopup(iWidget* apWidget, const cGuiMessageData& aData)
{
	bool bExit = aData.mlVal ==0 ? true : false;
	mpGuiSet->SetDrawFocus(false);

	if(bExit)
	{
		ExitMenu(eLuxMainMenuExit_QuitToMenu);
	}
	else
	{
		SetTopMenuVisible(true);
	}

	gpBase->mpSoundHandler->PlayUI(bExit ? eLuxUISound_MenuNegative : eLuxUISound_MenuPositive);

	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu, ClickedExitToMainMenuPopup);

//-----------------------------------------------------------------------

bool cLuxMainMenu::PressExitAndSave(iWidget* apWidget, const cGuiMessageData& aData)
{
	if(mbTopMenuVisible==false)
		return true;

	SetTopMenuVisible(false);
	
	mpGuiSet->SetDrawFocus(gpBase->mpInputHandler->IsGamepadPresent());
	cGuiPopUpMessageBox *pPopUp = mpGuiSet->CreatePopUpMessageBox(_W(""),kTranslate("MainMenu", "Sure you want to exit and save?"),
		kTranslate("MainMenu", "Yes"), kTranslate("MainMenu", "No"),
		this,
		kGuiCallback(ClickedExitAndSavePopup));
	pPopUp->GetGuiSet()->SetDrawFocus(mpGuiSet->GetDrawFocus());
	pPopUp->SetKillOnEscapeKey(false);

	gpBase->mpSoundHandler->PlayUI(eLuxUISound_TopMenuClick);

	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu, PressExitAndSave);

bool cLuxMainMenu::ClickedExitAndSavePopup(iWidget* apWidget, const cGuiMessageData& aData)
{
	bool bExit = aData.mlVal ==0 ? true : false;
	mpGuiSet->SetDrawFocus(false);

	if(bExit)
	{
		ExitMenu(eLuxMainMenuExit_QuitAndSave);
	}
	else
	{
		SetTopMenuVisible(true);
	}

	gpBase->mpSoundHandler->PlayUI(bExit ? eLuxUISound_MenuNegative : eLuxUISound_MenuPositive);

	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu, ClickedExitAndSavePopup);

//-----------------------------------------------------------------------

bool cLuxMainMenu::PressChangeProfile(iWidget* apWidget, const cGuiMessageData& aData)
{
	if(mbTopMenuVisible==false)
		return true;

	SetWindowActive(eLuxMainMenuWindow_Profiles);

	gpBase->mpSoundHandler->PlayUI(eLuxUISound_TopMenuClick);

	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu, PressChangeProfile);

//-----------------------------------------------------------------------

bool cLuxMainMenu::PressSkipFlashback(iWidget* apWidget, const cGuiMessageData& aData)
{
	if (mbTopMenuVisible == false)
		return true;

	gpBase->mpPlayer->GetHelperFlashback()->Skip();

	ExitMenu(eLuxMainMenuExit_ReturnToGame);

	gpBase->mpSoundHandler->PlayUI(eLuxUISound_TopMenuClick);

	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu, PressSkipFlashback);

//-----------------------------------------------------------------------

bool cLuxMainMenu::PressOptions(iWidget* apWidget, const cGuiMessageData& aData)
{
	if(mbTopMenuVisible==false)
		return true;

	SetWindowActive(eLuxMainMenuWindow_Options);

	gpBase->mpSoundHandler->PlayUI(eLuxUISound_TopMenuClick);

	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu, PressOptions);

