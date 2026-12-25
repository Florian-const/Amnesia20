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

#include "LuxJournal.h"

#include "LuxMapHandler.h"
#include "LuxInputHandler.h"
#include "LuxHelpFuncs.h"
#include "LuxPlayer.h"
#include "LuxEffectHandler.h"
#include "LuxProgressLogHandler.h"
#include "LuxMap.h"
#include "LuxInventory.h"
#include "LuxHintHandler.h"
#include "LuxSoundHandler.h"

 //-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// GLOBAL STRUCTS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

static eLuxJournalState gvPressExitState[eLuxJournalState_LastEnum] =
{
	eLuxJournalState_LastEnum,	//Main,
	eLuxJournalState_Main,		//Notes,
	eLuxJournalState_Main,		//Diaries,
	eLuxJournalState_Main,		//QuestLog,
	eLuxJournalState_Notes,		//OpenNote
	eLuxJournalState_Diaries,	//OpenDiary
	eLuxJournalState_Diaries	//OpenNarratedDiary
};

static tString gsBackgroundImage[eLuxJournalState_LastEnum] =
{
		"journal/bg_main.tga",			//Main,
		"journal/bg_notes.tga",			//Notes,
		"journal/bg_diaries.tga",		//Diaries,
		"journal/bg_questlog.tga",		//QuestLog,
		"",		//OpenNote
		"",		//OpenDiary
		""		//OpenNarratedDiary
};

static tString gsBackgroundImageLegacy[eLuxJournalState_LastEnum] =
{
		"journal/legacy/bg_main.tga",			
		"journal/legacy/bg_notes.tga",			
		"journal/legacy/bg_diaries.tga",		
		"journal/legacy/bg_questlog.tga",		
		"",		
		"",		
		""		
};

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// WIDGET DATA
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

void cLuxJournalTextData::Update(float afTimeStep)
{
    if(mpWidget->GetMouseIsOver() || mpWidget->HasFocus())
	{
		mfEffectfAlpha += afTimeStep * 4.0f;
		if(mfEffectfAlpha > 1) mfEffectfAlpha = 1;
	}
	else
	{
		mfEffectfAlpha -= afTimeStep * 2.0f;
		if(mfEffectfAlpha < 0) mfEffectfAlpha = 0;
	}

	const float fT = mfEffectfAlpha;
	cColor color;
	color.r = mNormalColor.r + (mSelectedColor.r - mNormalColor.r) * fT;
	color.g = mNormalColor.g + (mSelectedColor.g - mNormalColor.g) * fT;
	color.b = mNormalColor.b + (mSelectedColor.b - mNormalColor.b) * fT;
	color.a = mNormalColor.a + (mSelectedColor.a - mNormalColor.a) * fT;
	mpWidget->SetDefaultFontColor(color);

}

//////////////////////////////////////////////////////////////////////////
// LIST ENTRY
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

void cLuxJournal_ListEntry::AddWidget(iWidget *apWidget)
{
	mlstWidgets.push_back(apWidget);
}

void cLuxJournal_ListEntry::SetVisible(bool abX)
{
	tWidgetListIt it = mlstWidgets.begin(); 
	for(; it != mlstWidgets.end(); ++it)
	{
		iWidget *pWidget = *it;
		pWidget->SetEnabled(abX);
		pWidget->SetVisible(abX);
	}
}

//-----------------------------------------------------------------------

void cLuxJournal_ListPage::SetVisible(bool abX)
{
	for(size_t i=0; i<mvEntries.size(); ++i)
	{
		mvEntries[i].SetVisible(abX);
	}

}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// STATE DATA
//////////////////////////////////////////////////////////////////////////

cLuxJournalStateData::cLuxJournalStateData(cLuxJournal *apJournal, eLuxJournalState aState)
{
	mpJournal = apJournal;
	mState = aState;

	mpRootWidget = mpJournal->mpGuiSet->CreateWidgetDummy();

	Reset();
}

//-----------------------------------------------------------------------

void cLuxJournalStateData::Reset()
{
	mfAlpha =0;
}

//-----------------------------------------------------------------------

void cLuxJournalStateData::OnEnter()
{
	if(mState == eLuxJournalState_Diaries || mState == eLuxJournalState_Notes || mState == eLuxJournalState_QuestLog)
	{
		int lIdx = mpJournal->GetNoteListIndex(mState);
		
		mpJournal->SetNoteListPage(mpJournal->mlCurrentNoteListPage[lIdx], mState);	
	}
	
	mpJournal->mpGuiSet->SetDefaultFocusNavWidget(mpJournal->mpWidgetDefaultNav[mState]);
	mpJournal->mpGuiSet->SetFocusedWidget(mpJournal->mpWidgetDefaultNav[mState]);
}

//-----------------------------------------------------------------------

void cLuxJournalStateData::DestroySessionWidgets()
{
	for(tWidgetListIt it = mlstSessionWidgets.begin(); it != mlstSessionWidgets.end(); ++it)
	{
		mpJournal->mpGuiSet->DestroyWidget(*it);
	}	
	mlstSessionWidgets.clear();
}

//-----------------------------------------------------------------------

void cLuxJournalStateData::Update(float afTimeStep)
{
	/////////////////////
	//Alpha
	if(mState == mpJournal->mCurrentState)
	{
		mfAlpha += afTimeStep * 2.0f;
		if(mfAlpha>1) mfAlpha = 1;
	}
	else
	{
		mfAlpha -= afTimeStep * 5.0f;
		if(mfAlpha<0) mfAlpha = 0;
	}

	/////////////////////
	//Session widgets
	for(tWidgetListIt it = mlstSessionWidgets.begin(); it != mlstSessionWidgets.end(); ++it)
	{
		iWidget *pWidget = *it;
		cColor col = pWidget->GetColorMul();
		col.a = mpJournal->mfAlpha * mfAlpha;
		pWidget->SetColorMul(col);
	}

}

//-----------------------------------------------------------------------

void cLuxJournalStateData::OnDraw(float afFrameTime)
{
	float fAlpha = mfAlpha * mpJournal->mfAlpha;

	///////////////////////
	//Note open
	if(	mState==eLuxJournalState_OpenNote || 
		mState == eLuxJournalState_OpenDiary  || 
		mState == eLuxJournalState_OpenNarratedDiary)
	{
		if(mpJournal->mvPages.empty()) return;

		/////////////////////////
		// Header
		cVector3f vHeaderPos(gpBase->mvHudVirtualCenterSize.x / 2, mpJournal->mfNoteHeaderStartY, 3);

		mpJournal->mpGuiSet->DrawFont(mpJournal->msHeader, mpJournal->mpFontMenu,vHeaderPos, mpJournal->mvNoteHeaderFontSize, cColor(1,fAlpha),eFontAlign_Center);

		/////////////////////////
		// Text
		cLuxNotePage *pPage = &mpJournal->mvPages[mpJournal->mlCurrentNotePage];

		cVector3f vPos((gpBase->mvHudVirtualCenterSize.x / 2) - (mpJournal->mfNoteTextWidth/2), mpJournal->mfNoteTextStartY, 3);
		
		{
			float fHalfRowNum = ((float)pPage->mvRows.size())*0.5f;
			vPos.y = ((gpBase->mvHudVirtualCenterSize.y / 2)) - (mpJournal->mfNoteRowDist * fHalfRowNum);
		}
		
		for(size_t i=0; i<pPage->mvRows.size(); ++i)
		{
			mpJournal->mpGuiSet->DrawFont(pPage->mvRows[i], mpJournal->mpFontDefault, vPos, mpJournal->mvNoteFontSize, cColor(1,fAlpha));
			vPos.y += mpJournal->mfNoteRowDist;
		}
	}

	/////////////////////////
	// Background Image
	if(mpJournal->mpStateBackgroundGfx && mpJournal->mCurrentState == mState)
	{
		cVector2f vSize = mpJournal->mpStateBackgroundGfx->GetActiveSize();
		cVector3f vPos = cVector3f(
			(gpBase->mvHudVirtualCenterSize.x / 2) - (vSize.x / 2),
			(gpBase->mvHudVirtualCenterSize.y / 2) - (vSize.y / 2),
			1);

		mpJournal->mpGuiSet->DrawGfx(mpJournal->mpStateBackgroundGfx, vPos, -1, cColor(1, fAlpha));
	}
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// DIARY
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

cLuxDiaryContainer::~cLuxDiaryContainer()
{
	STLDeleteAll(mvDiaries);
};

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// CONSTRUCTORS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

cLuxJournal::cLuxJournal() : iLuxUpdateable("LuxJournal")
{
	///////////////////////////////
	//Get Engine
	mpGui = gpBase->mpEngine->GetGui();
	mpScene = gpBase->mpEngine->GetScene();
	mpGraphics = gpBase->mpEngine->GetGraphics();

	///////////////////////////////
	//Setup GUI stuff
	mpGuiSkin = mpGui->CreateSkin("gui_main_menu.skin", gpBase->GetSkinScaleMul());
	mpGuiSet = mpGui->CreateSet("Inventory", mpGuiSkin);
	mpGuiSet->SetDrawMouse(false);//Init
	
	mvGuiSetCenterSize = gpBase->mvHudVirtualCenterSize;
	LuxCalcGuiSetScreenOffset(mvGuiSetCenterSize, mvGuiSetSize, mvGuiSetOffset);
	mvGuiSetStartPos = cVector3f(-mvGuiSetOffset.x,-mvGuiSetOffset.y,0);

	mpGuiSet->SetVirtualSize(mvGuiSetSize, -1000,1000, mvGuiSetOffset);
	mpGuiSet->SetActive(false);

	///////////////////////////////
	//Create Viewport
	mpViewport = mpScene->CreateViewport();
	mpViewport->SetActive(false);
	mpViewport->SetVisible(false);

	mpViewport->AddGuiSet(mpGuiSet);


	///////////////////////////////
	//Load settings
	mvScreenSize = gpBase->mpEngine->GetGraphics()->GetLowLevel()->GetScreenSizeFloat();

	mfNoteTextWidth = gpBase->mpMenuCfg->GetFloat("Journal","NoteTextWidth",450);
	mlNoteMaxPageRows = gpBase->mpMenuCfg->GetInt("Journal","NoteMaxPageRows",18);
	mvNoteFontSize = gpBase->mpMenuCfg->GetVector2f("Journal", "NoteFontSize", 20);
	mfNoteRowDist = gpBase->mpMenuCfg->GetFloat("Journal", "NoteRowDist", 21);
	mvNoteHeaderFontSize = gpBase->mpMenuCfg->GetVector2f("Journal", "NoteHeaderFontSize", 25);
	mfNoteHeaderStartY = gpBase->mpMenuCfg->GetFloat("Journal", "NoteHeaderStartY", 60);
	mfNoteTextStartY = gpBase->mpMenuCfg->GetFloat("Journal", "NoteTextStartY", 105);
	mfGuiMaxListY = gpBase->mpMenuCfg->GetFloat("Journal", "GuiMaxListY", 450);
	mfGuiListHeaderY = gpBase->mpMenuCfg->GetFloat("Journal", "GuiListHeaderY", 40);

	//Main Gui (Notes, Diaries, Mementos, Back)
	mfMainGuiStartPosY = gpBase->mpMenuCfg->GetFloat("Journal", "MainGuiStartPosY", 200);
	mvMainGuiLabelSize = gpBase->mpMenuCfg->GetVector2f("Journal", "MainGuiLabelSize", cVector2f(200, 25));
	mfMainGuiStartLabelSpacing = gpBase->mpMenuCfg->GetFloat("Journal", "MainGuiStartLabelSpacing", 50);
	mfMainGuiLabelFontHeight = gpBase->mpMenuCfg->GetFloat("Journal", "MainGuiLabelFontHeight", 30);
	mfBackTextY = gpBase->mpMenuCfg->GetFloat("Journal", "BackTextY", 530);
	mMainGuiDefaultLabelColor  = gpBase->mpMenuCfg->GetColor("Journal", "MainGuiDefaultLabelColor",  cColor(1,1));
	mMainGuiSelectedLabelColor = gpBase->mpMenuCfg->GetColor("Journal", "MainGuiSelectedLabelColor", cColor(0.8f,1));
	mbMainGuiAnimateSelectedLabel = gpBase->mpMenuCfg->GetBool("Journal", "MainGuiAnimateSelectedLabel", true);
	mvMainGuiSelectedLabelEffectColor = gpBase->mpMenuCfg->GetVector3f("Journal", "MainGuiSelectedLabelEffectColor", cVector3f(1,0,0));

	//Note and Diary Gui (No notes message/diaries, notes/diares list & icons)
	mvGuiHeaderSize = gpBase->mpMenuCfg->GetVector2f("Journal", "GuiHeaderSize", cVector2f(300, 32));
	mfGuiLabelFontHeight = gpBase->mpMenuCfg->GetFloat("Journal", "GuiLabelFontHeight", 24);
	mfGuiListStart = gpBase->mpMenuCfg->GetFloat("Journal", "GuiListStart", 100);
	mvGuiListIconPad = gpBase->mpMenuCfg->GetVector2f("Journal", "GuiListIconPad", cVector2f(-25, 2));
	mvGuiListIconSize = gpBase->mpMenuCfg->GetVector2f("Journal", "GuiListIconSize", cVector2f(20, 20));
	mfGuiListEntrySpacing = gpBase->mpMenuCfg->GetFloat("Journal", "GuiListEntrySpacing", 30);

	//Navigation Gui (Left+Right+Down+BACK)
	mvNavigationIconsSize = gpBase->mpMenuCfg->GetVector2f("Journal", "NavigationIconsSize", cVector2f(65, 46));
	mfNavigationIconsOffsetX = gpBase->mpMenuCfg->GetFloat("Journal", "NavigationIconsOffsetX", 80);

	//Mementos
	mfQuestFontHeight = gpBase->mpMenuCfg->GetFloat("Journal", "QuestFontHeight", 19);
	mfQuestTextMaxWidth = gpBase->mpMenuCfg->GetFloat("Journal", "QuestTextMaxWidth", 500);
	mfQuestDashPadX = gpBase->mpMenuCfg->GetFloat("Journal", "QuestDashPadX", 15);
	int lMaxDiff = gpBase->mpMenuCfg->GetInt("Journal", "ShowQuestLogMaxDifficulty", (int)eLuxDifficultyLevel_Normal);
	mShowQuestLogMaxDiff = (eLuxDifficultyLevel)cMath::Clamp(lMaxDiff, (int)0, (int)eLuxDifficultyLevel_LastEnum-1);

	///////////////////////////////
	//Load state data
	mvStateData.resize(eLuxJournalState_LastEnum);
	for(size_t i=0; i<mvStateData.size(); ++i)
	{
		mvStateData[i] = hplNew(cLuxJournalStateData, (this, (eLuxJournalState)i) );
	}

	///////////////////////////////
	//Load Data
	mpWhiteGfx = mpGui->CreateGfxFilledRect(cColor(1,1), eGuiMaterial_Alpha);

	mpFontDefault = NULL;
	mpFontMenu = NULL;
}

//-----------------------------------------------------------------------

cLuxJournal::~cLuxJournal()
{
	STLDeleteAll(mvNotes);
	STLDeleteAll(mvQuestNotes);
	STLDeleteAll(mvDiaryContainers);
	STLDeleteAll(mvStateData);
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// PUBLIC METHODS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

void cLuxJournal::OnClearFonts()
{
}

void cLuxJournal::LoadFonts()
{
	tString sFontFile = gpBase->mpMenuCfg->GetString("Journal","DefaultFont","game_journal.fnt");
	mpFontDefault = LoadFont(sFontFile);

	if (mpFontDefault == NULL)
		mpFontDefault = LoadFont("game_journal.fnt");

	tString sFontMenu = gpBase->mpMenuCfg->GetString("Journal","MenuFont","game_header.fnt");
	mpFontMenu = LoadFont(sFontMenu);

	if (mpFontMenu == NULL)
		mpFontMenu = LoadFont("game_header.fnt");
}

//-----------------------------------------------------------------------

void cLuxJournal::OnStart()
{
	
}

//-----------------------------------------------------------------------

void cLuxJournal::Reset()
{
	///////////////////////////////
	//Reset variables
	mfAlpha =0;	

	mfNarrationTime = 0;

	mbActive = false;

	mfMouseOverPulse =0;

	mpStateBackgroundGfx = NULL;

	mbForceInstantExit = false;
	mbOpenedFromInventory = false;

	mlLastReadTextEntry = -1;
	mlLastReadTextType = -1;

	mpVoiceEntry = NULL;

	for(int i=0; i<eLuxJournalState_LastEnum; ++i)
	{
		mpImageForward[i] = NULL;	
		mpImageBackward[i] = NULL;
	}

	for(int i=0; i<3; ++i)
		mlCurrentNoteListPage[i] =0;


	STLDeleteAll(mvNotes);
	STLDeleteAll(mvQuestNotes);
	STLDeleteAll(mvDiaryContainers);

	ResetSessionVars();
}

//-----------------------------------------------------------------------

void cLuxJournal::OnGameStart(){}

//-----------------------------------------------------------------------

void cLuxJournal::Update(float afTimeStep)
{
	/////////////////////////
	// Update alpha
	if(mbActive)
	{
		mfAlpha += afTimeStep*2;
		if(mfAlpha >1) mfAlpha =1;
	}
	else
	{
		mfAlpha -= afTimeStep*3;
		if(mfAlpha<0)
		{
			mfAlpha =0;
			
			if(mbOpenedFromInventory)
			{
				gpBase->mpInventory->SetEnterFromJournal(true);
				gpBase->SetContainer("Inventory");
			}
			else
			{
				gpBase->SetContainer("Default");
				gpBase->mpInputHandler->ChangeState(eLuxInputState_Game);
			}
		}
	}

	/////////////////////////
	// Update Mouse over pulse
	mfMouseOverPulse += afTimeStep;

	/////////////////////////
	// Update state data
	for(size_t i=0; i<mvStateData.size(); ++i)
	{
		mvStateData[i]->Update(afTimeStep);
	}

	/////////////////////////
	// Update widget data
	for(tLuxJournalWidgetDataIt it = mlstSessionWidgetData.begin(); it != mlstSessionWidgetData.end(); ++it)
	{
		iLuxJournalWidgetData *pData = *it;

        pData->Update(afTimeStep);
	}

	/////////////////////
	//Check if narration voice is finished
	if(mCurrentState == eLuxJournalState_OpenNarratedDiary && mbActive)
	{
		cSoundHandler* pSoundHandler = gpBase->mpEngine->GetSound()->GetSoundHandler();

		if (mpVoiceEntry)
		{
			if (pSoundHandler->IsValid(mpVoiceEntry, mlVoiceEntryID))
			{
				if (mpVoiceEntry->GetChannel())
					mfNarrationTime += afTimeStep;
			}
			else if (mfNarrationTime > 0.0f)
			{
				mpVoiceEntry = NULL;
				ExitPressed(false, false);
			}
		}
	}

	////////////////////////
	//Update extra effects
	gpBase->mpEffectHandler->GetSanityGainFlash()->Update(afTimeStep);
}

//-----------------------------------------------------------------------

void cLuxJournal::OnEnterContainer(const tString& asOldContainer)
{
	////////////////////////
	//Create stuff
	CreateGui();

	////////////////////////////
	//Create overlay
	tString sJournalOverlay = "journal_gradient.tga";
	mpJournalOverlay = mpGui->CreateGfxTexture("graphics/inventory/" + sJournalOverlay, eGuiMaterial_Modulative, eTextureType_2D);
	iTexture* pOverlayTex = mpJournalOverlay->GetTexture();
	pOverlayTex->SetUseMipMaps(false);

	////////////////////////////
	//Set up states and viewport
	mbActive = true;

	gpBase->mpInputHandler->ChangeState(eLuxInputState_Journal);

	mpViewport->SetActive(true);
	mpViewport->SetVisible(true);
	mpGuiSet->SetActive(true);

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

	mpGuiSet->ResetMouseOver();
	mpGui->SetFocus(mpGuiSet);
	
	//gpBase->mpMapHandler->PauseSoundsAndMusic();

	/////////////////////
	//Effects
	gpBase->mpHelpFuncs->PlayGuiSoundData("journal_open", eSoundEntryType_Gui, true);

	gpBase->mpMapHandler->GetCurrentMap()->GetPhysicsWorld()->FadeoutAllLoopSounds(1.0f);

	gpBase->mpPlayer->StopTerrorSound();

	///////////////////////////
	//Pause voices and turn down volume on world sounds
	if(mbOpenedFromInventory == false)
	{
		gpBase->mpEffectHandler->GetPlayVoice()->PauseCurrentVoices();
		
		cSoundHandler *pSoundHandler = gpBase->mpEngine->GetSound()->GetSoundHandler();
		pSoundHandler->FadeGlobalVolume(0.5f, 0.5f,eSoundEntryType_World,eLuxGlobalVolumeType_GameMenu, false);
	}

	/////////////////////
	//Reset variables
	ResetSessionVars();

	/////////////////////
	//Load main background

	if (!gpBase->GetHudLegacy()) {
		if(gsBackgroundImage[mCurrentState]!="")
				SetStateBackgroundGfx(gsBackgroundImage[mCurrentState]);
	}
	else {
		if (gsBackgroundImageLegacy[mCurrentState] != "")
			SetStateBackgroundGfx(gsBackgroundImageLegacy[mCurrentState]);
	}
}

//-----------------------------------------------------------------------

void cLuxJournal::OnLeaveContainer(const tString& asNewContainer)
{
	///////////////////////////
	//Pause voices and turn down volume on world sounds
	if(mbOpenedFromInventory == false)
	{
		gpBase->mpEffectHandler->GetPlayVoice()->UnpauseCurrentVoices();

		cSoundHandler *pSoundHandler = gpBase->mpEngine->GetSound()->GetSoundHandler();
		pSoundHandler->FadeGlobalVolume(1.0f, 0.5f,eSoundEntryType_World,eLuxGlobalVolumeType_GameMenu, false);
	}

	////////////////////////////
	//Set up states
	mpViewport->SetActive(false);
	mpViewport->SetVisible(false);
	mpGuiSet->SetActive(false);

	DestroyGui();

	mbForceInstantExit = false;
	mbOpenedFromInventory = false;

	if (mpJournalOverlay) mpGui->DestroyGfx(mpJournalOverlay);
	mpJournalOverlay = NULL;
}

//-----------------------------------------------------------------------

void cLuxJournal::OnDraw(float afFrameTime)
{
	////////////////////////
	//Draw background
	//Overlay
	if (mpJournalOverlay)
		mpGuiSet->DrawGfx(mpJournalOverlay, mvGuiSetStartPos + cVector3f(0, 0, 0.4f), mvGuiSetSize, cColor(1, 1));

	// Blur texture
	cGuiGfxElement* pScreenGfx = gpBase->mpHelpFuncs->GetScreenCapture();

	if (pScreenGfx && mfAlpha < 1)
		mpGuiSet->DrawGfx(pScreenGfx, mvGuiSetStartPos + cVector3f(0, 0, 0), mvGuiSetSize);

	cGuiGfxElement* pBlurScreenGfx = gpBase->mpHelpFuncs->GetBlurredScreenCapture();
	if (pBlurScreenGfx)
		mpGuiSet->DrawGfx(pBlurScreenGfx, mvGuiSetStartPos + cVector3f(0, 0, 0.2f), mvGuiSetSize, cColor(1, mfAlpha));


	for(size_t i=0; i<mvStateData.size(); ++i)
	{
		if(mvStateData[i]->mfAlpha > 0)
			mvStateData[i]->OnDraw(afFrameTime);
	}

	//////////////////////////////////
	//Fade
	if(mbOpenedFromInventory)
	{
		mpGuiSet->DrawGfx(mpWhiteGfx,mvGuiSetStartPos+cVector3f(0,0,20),mvGuiSetSize,cColor(0, 1.0f - mfAlpha*mfAlpha));
	}

	////////////////////////
	//Draw extra effects
	gpBase->mpEffectHandler->GetSanityGainFlash()->DrawFlash(mpGuiSet, afFrameTime);
}

//-----------------------------------------------------------------------

void cLuxJournal::ExitPressed(bool abInstantExit, bool abFromInput)
{
	if(mbActive==false) return;

	if (abFromInput && mCurrentState == eLuxJournalState_OpenNarratedDiary && mfNarrationTime < 0.2f)
	{
		cSoundHandler* pSoundHandler = gpBase->mpEngine->GetSound()->GetSoundHandler();

		if (mpVoiceEntry && pSoundHandler->IsValid(mpVoiceEntry, mlVoiceEntryID) && mpVoiceEntry->GetChannel())
			return;
	}

	////////////////////
	//Narrated diary open
	if(	mCurrentState == eLuxJournalState_OpenNarratedDiary && 
		mlCurrentNotePage < (int)mvPages.size()-1)
	{
		SetNotePage(mlCurrentNotePage+1);	
	}
	////////////////////
	//Exit the journal directly
	else if(abInstantExit || mbForceInstantExit)
	{
		Exit();
		gpBase->mpHelpFuncs->PlayGuiSoundData("journal_close", eSoundEntryType_Gui, true);

		gpBase->mpHintHandler->Add("RecentlyReadText", kTranslate("Hints", "RecentlyReadText"), -1);
	}
	////////////////////
	//Go to state above.
	else
	{
		eLuxJournalState newState = gvPressExitState[mCurrentState];
	    
		if(newState == eLuxJournalState_LastEnum)
		{
			Exit();
			gpBase->mpHelpFuncs->PlayGuiSoundData("journal_close", eSoundEntryType_Gui, true);
		}
		else
		{
			ChangeState(newState);
		}
	}
}

//-----------------------------------------------------------------------

void cLuxJournal::Exit()
{
	if(mbActive==false) return;

	if(mbForceInstantExit)
	{
		gpBase->mpProgressLogHandler->AddLog(eLuxProgressLogLevel_Low, "Forced Instant Exit in Journal (player finished reading).");
	}

	cSoundHandler *pSoundHandler = gpBase->mpEngine->GetSound()->GetSoundHandler();
	if(mpVoiceEntry && pSoundHandler->IsValid(mpVoiceEntry,mlVoiceEntryID))
	{
		mpVoiceEntry->FadeOut(3.0f);
	}
	mpVoiceEntry = NULL;

	gpBase->mpInputHandler->ChangeState(eLuxInputState_Null);

	mpGuiSet->SetDrawMouse(false);

	mpGui->SetFocus(NULL);

	mbActive = false;
}

//-----------------------------------------------------------------------

cLuxNote* cLuxJournal::AddNote(const tString& asNameAndTextEntry, const tString& asImage)
{
	cLuxNote *pNote = hplNew( cLuxNote, () );

	pNote->msNameEntry = "Note_"+asNameAndTextEntry+"_Name";
	pNote->msTextEntry = "Note_"+asNameAndTextEntry+"_Text";
	
	tString sExt = cString::GetFileExt(asImage);

	tString sImg = "journal" + gpBase->GetHudFolder() + asImage.substr(asImage.find_last_of("/") + 1);

	pNote->msImageFile = cString::SetFileExt( cString::SetFileExt(sImg,"")+"_large",sExt);
	pNote->msIconFile = cString::SetFileExt( cString::SetFileExt(sImg,"")+"_icon",sExt);
	
    mvNotes.push_back(pNote);

	gpBase->mpPlayer->GiveSanityBoost(eLuxPlayerSanityBoost_NotePickup);
	return pNote;
}

//-----------------------------------------------------------------------

bool cLuxJournal::RemoveNote(const tString& asNameAndTextEntry)
{
	if (mbActive) return false;

	tString sBase, sNameEntry, sTextEntry;
	GetNoteEntry(asNameAndTextEntry, sBase, sNameEntry, sTextEntry);

	for (size_t i = 0; i < mvNotes.size(); ++i)
	{
		cLuxNote* pNote = mvNotes[i];
		if (pNote->msNameEntry == sNameEntry && pNote->msTextEntry == sTextEntry)
		{
			if (mlLastReadTextType == 0)
			{
				if (mlLastReadTextEntry == (int)i)
				{
					mlLastReadTextType	= -1;
					mlLastReadTextCat	= -1;
					mlLastReadTextEntry = -1;
				}
				else if (mlLastReadTextEntry > (int)i)
				{
					--mlLastReadTextEntry;
				}
			}

			hplDelete(pNote);
			mvNotes.erase(mvNotes.begin() + i);
			return true;
		}
	}

	return false;
}

//-----------------------------------------------------------------------

bool cLuxJournal::RemoveAllNotes()
{
	if (mbActive) return false;

	for (size_t i = 0; i < mvNotes.size(); ++i)
	{
		hplDelete(mvNotes[i]);
	}
	mvNotes.clear();

	if (mlLastReadTextType == 0)
	{
		mlLastReadTextType	= -1;
		mlLastReadTextCat	= -1;
		mlLastReadTextEntry = -1;
	}

	return true;
}

//-----------------------------------------------------------------------

bool cLuxJournal::HasNote(const tString& asNameAndTextEntry) const
{
	tString sBase, sNameEntry, sTextEntry;
	GetNoteEntry(asNameAndTextEntry, sBase, sNameEntry, sTextEntry);

	for (size_t i = 0; i < mvNotes.size(); ++i)
	{
		const cLuxNote* pNote = mvNotes[i];
		
		if (pNote == NULL) continue;

		if (pNote->msNameEntry == sNameEntry || pNote->msTextEntry == sTextEntry)
		{
			return true;
		}
	}

	return false;
}

//-----------------------------------------------------------------------

cLuxDiary* cLuxJournal::AddDiary(const tString& asNameAndTextEntry, const tString& asImage, int &alCurrentEntryIdx)
{
	cLuxDiary *pDiary = hplNew( cLuxDiary, () );
	
    cLuxDiaryContainer *pContainer = CreateDiaryContainer(asNameAndTextEntry);
	//int lNum = (int)pContainer->mvDiaries.size()+1;
	const int lNum = pContainer->mlNextDiaryEntryIdx++;
	alCurrentEntryIdx = lNum;

	pDiary->msNameEntry = "Diary_"+asNameAndTextEntry+"_Name"+cString::ToString(lNum);
	pDiary->msTextEntry = "Diary_"+asNameAndTextEntry+"_Text"+cString::ToString(lNum);

	tString sExt = cString::GetFileExt(asImage);
	tString sImg = "journal" + gpBase->GetHudFolder() + asImage.substr(asImage.find_last_of("/") + 1);

	pDiary->msImageFile = cString::SetFileExt( cString::SetFileExt(sImg,"")+"_large",sExt);
	pDiary->msIconFile = cString::SetFileExt( cString::SetFileExt(sImg,"")+"_icon",sExt);

	pContainer->mvDiaries.push_back(pDiary);

	gpBase->mpPlayer->GiveSanityBoost(eLuxPlayerSanityBoost_DiaryPickup);
	return pDiary;
}

//-----------------------------------------------------------------------

bool cLuxJournal::RemoveDiary(const tString& asNameAndTextEntry, int alCurrentEntryIdx, bool abRememberProgress)
{
	if (mbActive) return false;

	tString sBase, sFullEntry;
	int lParsedIdx = -1;

	GetDiaryEntry(asNameAndTextEntry, sBase, lParsedIdx, sFullEntry);

	if (lParsedIdx > 0)
	{
		if (alCurrentEntryIdx > 0 && alCurrentEntryIdx != lParsedIdx)
		{
			return false;
		}

		alCurrentEntryIdx = lParsedIdx;
	}

	if (alCurrentEntryIdx <= 0)
	{
		return false;
	}

	cLuxDiaryContainer* pContainer = GetDiaryContainer(sBase);
	if (pContainer == NULL) return false;

	const tString sIndex = cString::ToString(alCurrentEntryIdx);
	const tString sNameEntry = "Diary_" + sBase + "_Name" + sIndex;
	const tString sTextEntry = "Diary_" + sBase + "_Text" + sIndex;


	for (size_t i = 0; i < pContainer->mvDiaries.size(); ++i)
	{
		cLuxDiary* pDiary = pContainer->mvDiaries[i];
		if (pDiary->msNameEntry == sNameEntry && pDiary->msTextEntry == sTextEntry)
		{
			if (mlLastReadTextType == 1 &&
				mlLastReadTextCat >= 0 &&
				mlLastReadTextCat < (int)mvDiaryContainers.size() &&
				mvDiaryContainers[mlLastReadTextCat] == pContainer)
			{
				if (mlLastReadTextEntry == (int)i)
				{
					mlLastReadTextCat = -1;
					mlLastReadTextEntry = -1;
				}
				else if (mlLastReadTextEntry > (int)i)
				{
					--mlLastReadTextEntry;
				}
			}

			hplDelete(pDiary);
			pContainer->mvDiaries.erase(pContainer->mvDiaries.begin() + i);

			//////////////////////////////////
			// Remove but keep index!
			if (abRememberProgress == false)
			{
				if (pContainer->mvDiaries.empty())
				{
					size_t lRemovedContIdx = 0;
					bool bFound = false;

					for (size_t cont = 0; cont < mvDiaryContainers.size(); ++cont)
					{
						if (mvDiaryContainers[cont] == pContainer)
						{
							lRemovedContIdx = cont;
							bFound = true;
							hplDelete(pContainer);
							mvDiaryContainers.erase(mvDiaryContainers.begin() + cont);
							break;
						}
					}

					if (bFound && mlLastReadTextType == 1)
					{
						if (mlLastReadTextCat == (int)lRemovedContIdx)
						{
							mlLastReadTextCat = -1;
							mlLastReadTextEntry = -1;
						}
						else if (mlLastReadTextCat > (int)lRemovedContIdx)
						{
							--mlLastReadTextCat;
						}
					}
				}
				else
				{
					int lMaxIdx = 0;
					const tString sPrefix = "Diary_" + sBase + "_Name";

					for (size_t diary = 0; diary < pContainer->mvDiaries.size(); ++diary)
					{
						int lIdx = GetDiaryEntrySuffix(pContainer->mvDiaries[diary]->msNameEntry, sPrefix);
						if (lIdx > lMaxIdx) lMaxIdx = lIdx;
					}

					pContainer->mlNextDiaryEntryIdx = lMaxIdx + 1;
				}
			}
			return true;
		}
	}

	return false;
}

//-----------------------------------------------------------------------

bool cLuxJournal::RemoveAllDiaries(bool abRememberProgress)
{
	if (mbActive) return false;

	if (abRememberProgress)
	{
		for (size_t cont = 0; cont < mvDiaryContainers.size(); ++cont)
		{
			cLuxDiaryContainer* pContainer = mvDiaryContainers[cont];
			for (size_t i = 0; i < pContainer->mvDiaries.size(); ++i)
			{
				hplDelete(pContainer->mvDiaries[i]);
			}
			pContainer->mvDiaries.clear();
		}
	}
	else
	{
		for (size_t cont = 0; cont < mvDiaryContainers.size(); ++cont)
		{
			hplDelete(mvDiaryContainers[cont]);
		}
		mvDiaryContainers.clear();
	}

	if (mlLastReadTextType == 1)
	{
		mlLastReadTextCat = -1;
		mlLastReadTextEntry = -1;
	}

	return true;
}

//-----------------------------------------------------------------------

bool cLuxJournal::HasDiary(const tString& asNameAndTextEntry) const
{
	tString sQuery = asNameAndTextEntry;

	//   ..._Name1 or Diary_..._Name1
	tString sFullEntry = sQuery;

	if (cString::Sub(sFullEntry, 0, 6) != "Diary_")
	{
		sFullEntry = "Diary_" + sFullEntry;
	}
	
	tString sBase = sQuery;

	if (cString::Sub(sBase, 0, 6) == "Diary_")
	{
		sBase = cString::Sub(sBase, 6);
	}

	for (size_t lCont = 0; lCont < mvDiaryContainers.size(); ++lCont)
	{
		const cLuxDiaryContainer* pContainer = mvDiaryContainers[lCont];
		
		if (pContainer == NULL) continue;

		// Name only will return if any has any idex
		if (pContainer->msType == sBase && pContainer->mvDiaries.empty() == false)
		{
			return true;
		}

		// Full entry returns the exact index
		for (size_t lDiary = 0; lDiary < pContainer->mvDiaries.size(); ++lDiary)
		{
			const cLuxDiary* pDiary = pContainer->mvDiaries[lDiary];
			
			if (pDiary == NULL) continue;

			if (pDiary->msNameEntry == sFullEntry || pDiary->msTextEntry == sFullEntry)
			{
				return true;
			}
		}
	}

	return false;
}

//-----------------------------------------------------------------------

bool cLuxJournal::AddQuestNote(const tString& asName, const tString& asNameAndTextEntry)
{
	for(size_t i=0; i<mvQuestNotes.size(); ++i)
	{
		if(mvQuestNotes[i]->msName == asName) return false;
	}
	cLuxQuestNote *pQuestNote = hplNew( cLuxQuestNote, () );

	pQuestNote->msName = asName;
	pQuestNote->msNameEntry = "Quest_"+asNameAndTextEntry+"_Name";
	pQuestNote->msTextEntry = "Quest_"+asNameAndTextEntry+"_Text";
	pQuestNote->mbActive = true;

	mvQuestNotes.push_back(pQuestNote);
	
	gpBase->mpPlayer->GiveSanityBoost(eLuxPlayerSanityBoost_QuestAdd);
	return true;
}

//-----------------------------------------------------------------------

bool cLuxJournal::DisableQuestNote(const tString& asName)
{
	for(size_t i=0; i<mvQuestNotes.size(); ++i)
	{
		if(mvQuestNotes[i]->msName == asName)
		{
			if(mvQuestNotes[i]->mbActive)
			{
				mvQuestNotes[i]->mbActive = false;
				gpBase->mpPlayer->GiveSanityBoost(eLuxPlayerSanityBoost_QuestComplete);
				return true;
			}
			else
			{
				return false;
			}
			
		}
	}

	Error("Quest '%s' does not exist!\n", asName.c_str());
	return false;
    
	/*std::vector<cLuxQuestNote*>::iterator it = mvQuestNotes.begin(); 
	for(; it != mvQuestNotes.end(); ++it)
	{
		cLuxQuestNote* pQuest = *it;
		if(pQuest->msName == asName)
		{
			hplDelete(pQuest);
            mvQuestNotes.erase(it);
			return;
		}
	}*/
}

//-----------------------------------------------------------------------

void cLuxJournal::DisableAllQuestNotes()
{
	for (size_t i = 0; i < mvQuestNotes.size(); ++i)
	{
		if (mvQuestNotes[i] && mvQuestNotes[i]->mbActive)
		{
			mvQuestNotes[i]->mbActive = false;
		}
	}
}

//-----------------------------------------------------------------------

cLuxQuestNote* cLuxJournal::GetQuestNote(const tString& asName)
{
	for(size_t i=0; i<mvQuestNotes.size(); ++i)
	{
		if(mvQuestNotes[i]->msName == asName)
		{
			return mvQuestNotes[i];
		}
	}
	return NULL;
}

//-----------------------------------------------------------------------

bool cLuxJournal::CanShowQuestLog() const
{
	return gpBase->GetDifficulty() <= mShowQuestLogMaxDiff;
}

//-----------------------------------------------------------------------

void cLuxJournal::ChangeState(eLuxJournalState aState)
{
	mCurrentState = aState;
	
	if (!gpBase->GetHudLegacy()) {
		if (gsBackgroundImage[aState] != "")
			SetStateBackgroundGfx(gsBackgroundImage[mCurrentState]);
	}
	else {
		if (gsBackgroundImageLegacy[aState] != "")
			SetStateBackgroundGfx(gsBackgroundImageLegacy[mCurrentState]);
	}

	for(size_t i=0; i<mvStateData.size(); ++i)
	{
		cWidgetDummy *pRoot = mvStateData[i]->mpRootWidget;
		if(i == mCurrentState)	pRoot->SetVisible(true);
		else					pRoot->SetVisible(false);
	}

	mvStateData[mCurrentState]->OnEnter();
}

//-----------------------------------------------------------------------

void cLuxJournal::OpenNote(cLuxNote *apNote, bool abNarration, bool abFromJournal)
{
	///////////////////////////
	// Get the entry number of the diary
	mlLastReadTextType =0;
	mlLastReadTextCat =-1;
	mlLastReadTextEntry =-1;
	for(size_t i=0; i<mvNotes.size(); ++i)
	{
		if(mvNotes[i] == apNote)
		{
			mlLastReadTextEntry = (int)i;
			break;
		}
	}

	///////////////////////////
	// Open the diary
	if(abNarration)
	{
		ChangeState(eLuxJournalState_OpenNarratedDiary);
		LoadNarrationText(kTranslate("Journal", apNote->msNameEntry), kTranslate("Journal", apNote->msTextEntry) );
	}
	else
	{
		ChangeState(eLuxJournalState_OpenNote);
		LoadText(kTranslate("Journal", apNote->msNameEntry), kTranslate("Journal", apNote->msTextEntry) );
	}
	
	SetStateBackgroundGfx(apNote->msImageFile);

	if (abFromJournal)
	{
		tString sName = apNote->msNameEntry;
		sName = cString::ReplaceStringTo(sName, "Note_", "");
		sName = cString::ReplaceStringTo(sName, "_Name", "");

		gpBase->mpMapHandler->GetCurrentMap()->RunItemActionScript(sName);
	}
}

//-----------------------------------------------------------------------

bool cLuxJournal::OpenNoteEntry(const tString& asNameAndTextEntry)
{
	tString sBase, sNameEntry, sTextEntry;
	GetNoteEntry(asNameAndTextEntry, sBase, sNameEntry, sTextEntry);

	for (size_t i = 0; i < mvNotes.size(); ++i)
	{
		cLuxNote* pNote = mvNotes[i];
		if (pNote == NULL) continue;

		if (pNote->msNameEntry == sNameEntry || pNote->msTextEntry == sTextEntry)
		{
			gpBase->SetContainer("Journal");

			SetForceInstantExit(false);
			OpenNote(pNote, false, true);

			return true;
		}
	}

	return false;
}

//-----------------------------------------------------------------------

void cLuxJournal::OpenDiary(cLuxDiary *apDiary, bool abNarration, bool abFromJournal)
{
	SetDiaryAsLastRead(apDiary);
		
	///////////////////////////
	// Open the diary
	if(abNarration)
	{
		ChangeState(eLuxJournalState_OpenNarratedDiary);
		LoadNarrationText(kTranslate("Journal", apDiary->msNameEntry), kTranslate("Journal", apDiary->msTextEntry) );
	}
	else
	{
		ChangeState(eLuxJournalState_OpenDiary);
		LoadText(kTranslate("Journal", apDiary->msNameEntry), kTranslate("Journal", apDiary->msTextEntry) );
	}
	
	SetStateBackgroundGfx(apDiary->msImageFile);

	if (abFromJournal)
	{
		tString sName = apDiary->msNameEntry;
		sName = cString::ReplaceStringTo(sName, "Diary_", "");

		tString sRepl = "";

		const int lNameLen = static_cast<int>(sName.length());

		if (lNameLen > 0 &&
			cString::ToInt(cString::Sub(sName, lNameLen - 1, 1).c_str(), -1) > 0)
		{
			sRepl = "_";
		}

		sName = cString::ReplaceStringTo(sName, "_Name", sRepl);

		gpBase->mpMapHandler->GetCurrentMap()->RunItemActionScript(sName);
	}
}

//-----------------------------------------------------------------------

bool cLuxJournal::OpenDiaryEntry(const tString& asNameAndTextEntry, int alEntryIdx)
{
	tString sQuery = asNameAndTextEntry;

	tString sFullEntry = sQuery;

	if (cString::Sub(sFullEntry, 0, 6) != "Diary_")
		sFullEntry = "Diary_" + sFullEntry;

	for (size_t cont = 0; cont < mvDiaryContainers.size(); ++cont)
	{
		cLuxDiaryContainer* pContainer = mvDiaryContainers[cont];
		if (pContainer == NULL) continue;

		for (size_t i = 0; i < pContainer->mvDiaries.size(); ++i)
		{
			cLuxDiary* pDiary = pContainer->mvDiaries[i];
			if (pDiary == NULL) continue;

			if (pDiary->msNameEntry == sFullEntry || pDiary->msTextEntry == sFullEntry)
			{
				gpBase->SetContainer("Journal");
				SetForceInstantExit(false);
				OpenDiary(pDiary, false, true);
				return true;
			}
		}
	}

	tString sBase = sQuery;

	if (cString::Sub(sBase, 0, 6) == "Diary_")
		sBase = cString::Sub(sBase, 6);

	cLuxDiaryContainer* pContainer = GetDiaryContainer(sBase);
	if (pContainer == NULL)
		return false;

	// If there is only one entry, the index is unnecessary.
	if (alEntryIdx <= 0)
	{
		if (pContainer->mvDiaries.size() != 1)
			return false;

		cLuxDiary* pDiary = pContainer->mvDiaries[0];

		gpBase->SetContainer("Journal");
		SetForceInstantExit(false);
		OpenDiary(pDiary, false, true);
		return true;
	}

	const tString sIndex = cString::ToString(alEntryIdx);
	const tString sNameEntry = "Diary_" + sBase + "_Name" + sIndex;
	const tString sTextEntry = "Diary_" + sBase + "_Text" + sIndex;

	for (size_t i = 0; i < pContainer->mvDiaries.size(); ++i)
	{
		cLuxDiary* pDiary = pContainer->mvDiaries[i];
		if (pDiary == NULL) continue;

		if (pDiary->msNameEntry == sNameEntry || pDiary->msTextEntry == sTextEntry)
		{
			gpBase->SetContainer("Journal");
			SetForceInstantExit(false);
			OpenDiary(pDiary, false, true);
			return true;
		}
	}

	return false;
}

//-----------------------------------------------------------------------

void cLuxJournal::SetDiaryAsLastRead(cLuxDiary *apDiary)
{
	///////////////////////////
	// Get the cat and entry of the diary
	mlLastReadTextType = 1;
	mlLastReadTextCat = -1;
	mlLastReadTextEntry = -1;
	for(size_t cat=0; cat<mvDiaryContainers.size(); ++cat)
	{
		cLuxDiaryContainer* pCont = mvDiaryContainers[cat];
		for(size_t entry=0; entry<pCont->mvDiaries.size(); ++entry)
		{
			if(apDiary == pCont->mvDiaries[entry])
			{
				mlLastReadTextCat = (int)cat;
				mlLastReadTextEntry = (int)entry;
				break;
			}
		}
		if(mlLastReadTextCat >=0) break;
	}
}

//-----------------------------------------------------------------------

void cLuxJournal::OpenLastReadText()
{
	if(mlLastReadTextEntry<0 || mlLastReadTextType<0) return;

	///////////////////
	//Note
	if(mlLastReadTextType ==0)
	{
		if(mlLastReadTextEntry >= (int)mvNotes.size()) return;

		SetForceInstantExit(true);
		gpBase->SetContainer("Journal");
		OpenNote(mvNotes[mlLastReadTextEntry], false, true);
	}
	///////////////////
	//Diary
	else
	{
		if(mlLastReadTextCat<0) return;
		if(mlLastReadTextCat >= (int)mvDiaryContainers.size()) return;
		if(mlLastReadTextEntry >= (int)mvDiaryContainers[mlLastReadTextCat]->mvDiaries.size())return;
		
		SetForceInstantExit(true);
		gpBase->SetContainer("Journal");
		OpenDiary(mvDiaryContainers[mlLastReadTextCat]->mvDiaries[mlLastReadTextEntry], false, true);
	}
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// PRIVATE METHODS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

cLuxDiaryContainer* cLuxJournal::CreateDiaryContainer(const tString& asType)
{
	for(size_t i=0; i<mvDiaryContainers.size(); ++i)
	{
		cLuxDiaryContainer *pContainer = mvDiaryContainers[i];
		if(pContainer->msType==asType) return pContainer;
	}

	cLuxDiaryContainer *pContainer = hplNew(cLuxDiaryContainer, () );
	pContainer->mlNextDiaryEntryIdx = 1;
	pContainer->msType = asType;
	mvDiaryContainers.push_back(pContainer);
	return pContainer;
}

cLuxDiaryContainer* cLuxJournal::GetDiaryContainer(const tString& asType)
{
	for (size_t i = 0; i < mvDiaryContainers.size(); ++i)
	{
		cLuxDiaryContainer* pContainer = mvDiaryContainers[i];
		if (pContainer->msType == asType)
			return pContainer;
	}
	return NULL;
}

//-----------------------------------------------------------------------

void cLuxJournal::GetNoteEntry(const tString& asEntry, tString& asBase, tString& asNameEntry, tString& asTextEntry) const
{
	asBase = asEntry;

	if (cString::Sub(asBase, 0, 5) == "Note_")
	{
		asBase = cString::Sub(asBase, 5);
	}

	const int lLen = static_cast<int>(asBase.length());

	if (lLen > 5 && (cString::Sub(asBase, lLen - 5) == "_Name" || cString::Sub(asBase, lLen - 5) == "_Text"))
	{
		asBase = cString::Sub(asBase, 0, lLen - 5);
	}

	asNameEntry = "Note_" + asBase + "_Name";
	asTextEntry = "Note_" + asBase + "_Text";
}

void cLuxJournal::GetDiaryEntry(const tString& asEntry, tString& asBase, int& alParsedIdx, tString& asFullEntry) const
{
	asFullEntry = asEntry;

	if (cString::Sub(asFullEntry, 0, 6) != "Diary_")
	{
		asFullEntry = "Diary_" + asFullEntry;
	}

	asBase = asEntry;

	if (cString::Sub(asBase, 0, 6) == "Diary_")
	{
		asBase = cString::Sub(asBase, 6);
	}

	alParsedIdx = -1;

	size_t lMarkerPos = asBase.rfind("_Name");

	if (lMarkerPos == tString::npos)
	{
		lMarkerPos = asBase.rfind("_Text");
	}

	if (lMarkerPos != tString::npos)
	{
		const tString sIndex = asBase.substr(lMarkerPos + 5);

		if (!sIndex.empty())
		{
			alParsedIdx = cString::ToInt(sIndex.c_str(), -1);
		}

		asBase = asBase.substr(0, lMarkerPos);
	}
}

//-----------------------------------------------------------------------


void cLuxJournal::SetupLabel(cWidgetLabel *apLabel, const cVector2f& avSize, int alIdx, eLuxJournalState aState, bool abInteractable, iFontData *apFont, eFontAlign aFontAlign)
{
	if(apFont==NULL) apFont = mpFontMenu;

	apLabel->SetDefaultFontColor(abInteractable ? mMainGuiDefaultLabelColor : cColor(1, 1));
	apLabel->SetDefaultFontSize(avSize);
	apLabel->SetTextAlign(aFontAlign);
	apLabel->SetUserValue(alIdx);
	apLabel->SetDefaultFontType(apFont);
	AddSessionWidget(aState, apLabel);

	if (abInteractable)
	{
		cLuxJournalTextData* pData = hplNew(cLuxJournalTextData, (apLabel, aState, mMainGuiDefaultLabelColor, mMainGuiSelectedLabelColor, true));
		apLabel->SetUserData(pData);
		mlstSessionWidgetData.push_back(pData);
	}
}

//-----------------------------------------------------------------------

void cLuxJournal::SetupImage(cWidgetImage *apImage, int alIdx, eLuxJournalState aState)
{
	apImage->SetUserValue(alIdx);
	AddSessionWidget(aState, apImage);

	cLuxJournalTextData *pData = hplNew(cLuxJournalTextData, (apImage, aState, mMainGuiDefaultLabelColor, mMainGuiSelectedLabelColor, false));
	apImage->SetUserData(pData);
	mlstSessionWidgetData.push_back(pData);
}

//-----------------------------------------------------------------------

void cLuxJournal::SetupNavigationWidgets(eLuxJournalState aState, int alListIndex, int alForwardIndex, int alBackwardIndex, cWidgetDummy *apRoot)
{
	cVector2f vSize = mvNavigationIconsSize;
	cVector3f vPos = cVector3f(
		(mvGuiSetCenterSize.x / 2) + (mfNoteTextWidth / 2) - vSize.x - mfNavigationIconsOffsetX,
		mfNoteTextStartY + ((float)mlNoteMaxPageRows + 1) * mfNoteRowDist, 
		3);

	iWidget* pFwd = NULL;
	iWidget* pRet = NULL;
	iWidget* pBck = NULL;

	//Forward
	mpImageForward[aState] = mpGuiSet->CreateWidgetImage("journal"+gpBase->GetHudFolder()+"note_forward.tga",vPos,vSize,eGuiMaterial_Alpha,false,apRoot);
	mpImageForward[aState]->AddCallback(eGuiMessage_OnDraw,this, kGuiCallback(ImageButtonOnDraw));
	mpImageForward[aState]->AddCallback(eGuiMessage_MouseDown,this, kGuiCallback(NoteArrowClick));
	SetupImage(mpImageForward[aState], alForwardIndex, aState);
	pFwd = mpImageForward[aState];

	//Return
	if(aState == eLuxJournalState_Diaries || aState == eLuxJournalState_Notes || aState == eLuxJournalState_QuestLog)
	{
		cWidgetLabel* pLabel = mpGuiSet->CreateWidgetLabel(cVector3f((mvGuiSetCenterSize.x / 2) - (mvMainGuiLabelSize.x / 2),mfBackTextY,3) , mvMainGuiLabelSize,kTranslate("Journal","MainBack"), apRoot);
		SetupLabel(pLabel,mfMainGuiLabelFontHeight, aState, aState, true, mpFontMenu);
		pLabel->AddCallback(eGuiMessage_MouseDown,this, kGuiCallback(NoteBackClick));
		pLabel->AddCallback(eGuiMessage_OnDraw,this, kGuiCallback(ListTextOnDraw));
		pLabel->AddCallback(eGuiMessage_UIButtonPress, this, kGuiCallback(UIListenerJournalPress));

		pRet = pLabel;
	}
	else
	{
		cWidgetImage* pImage = mpGuiSet->CreateWidgetImage("journal"+gpBase->GetHudFolder()+"note_return.tga",0, vSize,eGuiMaterial_Alpha,false,apRoot);

		if(aState != eLuxJournalState_OpenNarratedDiary)
		{
			float fPosX = (mvGuiSetCenterSize.x / 2) - (pImage->GetSize().x / 2);
			pImage->SetPosition(cVector3f(fPosX, mfBackTextY, 3));
			pImage->AddCallback(eGuiMessage_OnDraw,this, kGuiCallback(ImageButtonOnDraw));
			pImage->AddCallback(eGuiMessage_MouseDown,this, kGuiCallback(NoteBackClick));
			pImage->AddCallback(eGuiMessage_UIButtonPress, this, kGuiCallback(UIListenerJournalPress));
			SetupImage(pImage, aState, aState);
		}
		else
		{
			pImage->SetVisible(false);
		}

		pRet = pImage;
	}

	pRet->AddCallback(eGuiMessage_UIButtonPress, this, kGuiCallback(NoteBackUIButtonPress));
	pRet->SetGlobalUIInputListener(true);
	mpWidgetReturn[aState] = pRet;

	//Backward
	vPos.x = (mvGuiSetCenterSize.x / 2) - (mfNoteTextWidth / 2) + mfNavigationIconsOffsetX;
	mpImageBackward[aState] = mpGuiSet->CreateWidgetImage("journal"+gpBase->GetHudFolder()+"note_backward.tga",vPos,vSize,eGuiMaterial_Alpha,false,apRoot);
	mpImageBackward[aState]->AddCallback(eGuiMessage_OnDraw,this, kGuiCallback(ImageButtonOnDraw));
	mpImageBackward[aState]->AddCallback(eGuiMessage_MouseDown,this, kGuiCallback(NoteArrowClick));
	SetupImage(mpImageBackward[aState], alBackwardIndex, aState);

	pBck = mpImageBackward[aState];


	cWidgetDummy* pUIListener = mpGuiSet->CreateWidgetDummy(0, apRoot);
	pUIListener->SetUserValue(aState);
	pUIListener->SetGlobalUIInputListener(true);
	pUIListener->AddCallback(eGuiMessage_UIArrowPress, this, kGuiCallback(UIListenerArrowPress));
}

//-----------------------------------------------------------------------

void cLuxJournal::AddSessionWidget(eLuxJournalState aState, iWidget *apWidget)
{
	mvStateData[aState]->mlstSessionWidgets.push_back(apWidget);
}

//-----------------------------------------------------------------------

void cLuxJournal::ResetSessionVars()
{
	SetStateBackgroundGfx("");
	mCurrentState = eLuxJournalState_Main;

    mlCurrentNotePage =0;
	
	for(size_t i=0; i<mvStateData.size(); ++i)
	{
		mvStateData[i]->Reset();
	}
}

//-----------------------------------------------------------------------

void cLuxJournal::SetStateBackgroundGfx(const tString& asFile)
{
	if (mpStateBackgroundGfx)
	{
		mpGui->DestroyGfx(mpStateBackgroundGfx);
		mpStateBackgroundGfx = NULL;
	}

	if (asFile != "")
	{
		mpStateBackgroundGfx = mpGui->CreateGfxTexture(asFile, eGuiMaterial_Alpha, eTextureType_Rect);
	}
}

//-----------------------------------------------------------------------

void cLuxJournal::LoadText(const tWString& asName, const tWString& asText)
{
	msHeader = asName;

	mvPages.clear();

	tWStringVec sTempRows;
	mpFontDefault->GetWordWrapRows(mfNoteTextWidth, mvNoteFontSize.y, mvNoteFontSize, asText, &sTempRows);

	int lRowCount = 0;
	///////////////////////////////
	// Iterate rows
	for (size_t i = 0; i < sTempRows.size(); ++i)
	{
		//Insert empty row for voice tags
		if (cString::SubW(sTempRows[i], 0, 6) == _W("[voice"))
		{
			if (mvPages.empty() == false)
			{
				mvPages.back().mvRows.push_back(_W(""));
				lRowCount++;
			}
			continue;
		}
		///////////////////////////////
		// If first row, max row num is reach or a new page tag found, then make new page and push all coming rows there.
		if (mvPages.empty() || lRowCount >= mlNoteMaxPageRows || sTempRows[i] == _W("[new_page]"))
		{
			mvPages.push_back(cLuxNotePage());
			lRowCount = 0;
			if (sTempRows[i] == _W("[new_page]")) continue;
		}

		mvPages.back().mvRows.push_back(sTempRows[i]);
		lRowCount++;
	}

	SetNotePage(0);
}

//-----------------------------------------------------------------------

void cLuxJournal::LoadNarrationText(const tWString &asName ,const tWString &asText)
{
	msHeader = asName;

	mvPages.clear();

	tWStringVec sDraftRows;
	mpFontDefault->GetWordWrapRows(mfNoteTextWidth, mvNoteFontSize.y, mvNoteFontSize,asText, &sDraftRows);

    tWStringVec sTempRows;
	/////////////////////////////////
	//Make sure command rows (begining with [ is on the same line!)
	for(size_t i=0; i<sDraftRows.size(); ++i)
	{
		if(sDraftRows[i].length()==0)
		{
			sTempRows.push_back(sDraftRows[i]);
		}
		else if(sDraftRows[i][0] == _W('[') && sDraftRows[i][sDraftRows[i].length()-1] != _W(']') )
		{
			sTempRows.push_back(sDraftRows[i]);
			++i;
			if(i<sDraftRows.size()) sTempRows.back() += sDraftRows[i];
		}
		else
		{
			sTempRows.push_back(sDraftRows[i]);
		}
	}


	int lRowCount =0;
	///////////////////////////////
	// Iterate rows
	for(size_t i=0; i<sTempRows.size(); ++i)
	{
		bool bIsVoiceRow = false;
		if(sTempRows[i].length()>6 && cString::SubW(sTempRows[i],0,6)  == _W("[voice"))
		{
			bIsVoiceRow = true;
		}
		
		//Skip new page
		if(sTempRows[i] == _W("[new_page]")) continue;
		
		////////////////////////////////////////
		// If first page or a voice row, add all coming lines to new page.
		if (mvPages.empty() || bIsVoiceRow)
		{
			if (mvPages.empty() || (bIsVoiceRow && !mvPages.back().msVoice.empty()))
			{
				mvPages.push_back(cLuxNotePage());
				lRowCount = 0;
			}
			
			////////////////////////////////////////
			// Get the filename and add to page.
			if(bIsVoiceRow)
			{
				tWString sSep = _W(" []");//Get voice and filename as seperate strings.
				tWStringVec vArgs;
				cString::GetStringVecW(sTempRows[i],vArgs, &sSep);
				
                if(vArgs.size()!=2)
				{
					Error("Voice lines '%s' has bad syntax! Found %d arguments!\n",cString::To8Char(sTempRows[i]).c_str(),vArgs.size());
				}
				else
				{
					mvPages.back().msVoice = cString::To8Char(vArgs[1]);
				}

				continue;
			}
		}

		mvPages.back().mvRows.push_back(sTempRows[i]);
		lRowCount++;
	}

	/*for(size_t i=0; i<mvPages.size(); ++i)
	{
		Log("Page %d: '%s'\n", i, mvPages[i].msVoice.c_str());
		for(size_t j=0; j<mvPages[i].mvRows.size(); ++j)
		{
			Log(" '%s'\n", cString::To8Char(mvPages[i].mvRows[j]).c_str());
		}
	}*/
	
	SetNotePage(0);
}

//-----------------------------------------------------------------------

void cLuxJournal::SetNotePage(int alPageNum)
{
	mlCurrentNotePage = alPageNum;

	///////////////////////////////
	//No arrows for narrated diary.
	//Play voice instead!
	if (mCurrentState == eLuxJournalState_OpenNarratedDiary)
	{
		mfNarrationTime = 0.0f;

		if (alPageNum >= 0 && alPageNum < static_cast<int>(mvPages.size()))
		{
			cSoundHandler* pSoundHandler = gpBase->mpEngine->GetSound()->GetSoundHandler();

			if (mpVoiceEntry && pSoundHandler->IsValid(mpVoiceEntry, mlVoiceEntryID))
			{
				mpVoiceEntry->FadeOut(3.0f);
			}

			mpVoiceEntry = NULL;
			mlVoiceEntryID = -1;

			if (!mvPages[alPageNum].msVoice.empty())
			{
				mpVoiceEntry = pSoundHandler->PlayGuiStream(mvPages[alPageNum].msVoice, false, false, 1.0f);

				if (mpVoiceEntry)
				{
					mpVoiceEntry->SetVoice(true);
					mlVoiceEntryID = mpVoiceEntry->GetId();
				}
			}
		}
		return;
	}

	///////////////////////////////
	//Set up arrows
	int lX =  mCurrentState;
	if(mlCurrentNotePage == 0){
		mpImageBackward[lX]->SetEnabled(false);
		mpImageBackward[lX]->SetVisible(false);
	}
	else {
		mpImageBackward[lX]->SetEnabled(true);
		mpImageBackward[lX]->SetVisible(true);
	}

	if(mlCurrentNotePage >= (int)mvPages.size()-1){
		mpImageForward[lX]->SetEnabled(false);
		mpImageForward[lX]->SetVisible(false);
	}
	else {
		mpImageForward[lX]->SetEnabled(true);
		mpImageForward[lX]->SetVisible(true);
	}
}

//-----------------------------------------------------------------------

int cLuxJournal::GetDiaryEntrySuffix(const tString& asEntry, const tString& asPrefix)
{
	if (cString::Sub(asEntry, 0, (int)asPrefix.length()) != asPrefix)
		return -1;

	tString sNum = cString::Sub(asEntry, (int)asPrefix.length());
	if (sNum.empty()) return -1;

	return cString::ToInt(sNum.c_str(), -1);
}

//-----------------------------------------------------------------------

int cLuxJournal::GetNoteListIndex(eLuxJournalState aState)
{
	if(aState == eLuxJournalState_Notes)		return 0;
	else if(aState == eLuxJournalState_Diaries)	return 1;
	else										return 2;
}

//-----------------------------------------------------------------------

void cLuxJournal::SetNoteListPage(int alPageNum, eLuxJournalState aState)
{
	int lIdx = GetNoteListIndex(aState);

	mlCurrentNoteListPage[lIdx] = alPageNum;


	std::vector<cLuxJournal_ListPage> &vPages = mvNoteListPages[lIdx];
	if(mlCurrentNoteListPage[lIdx] >= vPages.size())
	{
		//No pages, disable both arrows.
		mpImageBackward[aState]->SetEnabled(false);
		mpImageBackward[aState]->SetVisible(false);

		mpImageForward[aState]->SetEnabled(false);
		mpImageForward[aState]->SetVisible(false);

		mpWidgetDefaultNav[aState] = mpWidgetReturn[aState];
		
		return;
	}


	///////////////////////////////
	//Set only current page visible
	for(size_t i=0; i<vPages.size(); ++i)
	{
		vPages[i].SetVisible(mlCurrentNoteListPage[lIdx] == i);
	}

	//////////////////////////////////////////////////////////////////
	// Set up last touches in focus navigation
	iWidget* pFirstNote = vPages[mlCurrentNoteListPage[lIdx]].mvEntries.front().mlstWidgets.front();
	iWidget* pLastNote = vPages[mlCurrentNoteListPage[lIdx]].mvEntries.back().mlstWidgets.front();

	if(aState != eLuxJournalState_QuestLog)
		mpWidgetDefaultNav[aState] = pFirstNote;
	else
		mpWidgetDefaultNav[aState] = mpWidgetReturn[aState];

	//mpWidgetReturn[aState]->SetFocusNavigation(eUIArrow_Up, pLastNote);
	//mpImageBackward[aState]->SetFocusNavigation(eUIArrow_Up, pLastNote);
	//mpImageForward[aState]->SetFocusNavigation(eUIArrow_Up, pLastNote);

	mpGuiSet->SetDefaultFocusNavWidget(mpWidgetDefaultNav[aState]);
	mpGuiSet->SetFocusedWidget(mpWidgetDefaultNav[aState]);
	
	///////////////////////////////
	//Set up arrows
	if(mlCurrentNoteListPage[lIdx] == 0){
		mpImageBackward[aState]->SetEnabled(false);
		mpImageBackward[aState]->SetVisible(false);
	}
	else {
		mpImageBackward[aState]->SetEnabled(true);
		mpImageBackward[aState]->SetVisible(true);
	}

	if(mlCurrentNoteListPage[lIdx] >= (int)vPages.size()-1){
		mpImageForward[aState]->SetEnabled(false);
		mpImageForward[aState]->SetVisible(false);
	}
	else {
		mpImageForward[aState]->SetEnabled(true);
		mpImageForward[aState]->SetVisible(true);
	}
}



//-----------------------------------------------------------------------

void cLuxJournal::CreateGui()
{
	CreateMainGui();
	CreateNotesGui();
	CreateDiariesGui();
	CreateOpenNoteGui();
	CreateQuestNotesGui();

	ChangeState(eLuxJournalState_Main);
}

//-----------------------------------------------------------------------

void cLuxJournal::DestroyGui()
{
	for(size_t i=0; i<mvStateData.size(); ++i)
	{
		mvStateData[i]->DestroySessionWidgets();
	}
    
	STLDeleteAll(mlstSessionWidgetData);

	SetStateBackgroundGfx("");
}

//-----------------------------------------------------------------------

void cLuxJournal::CreateMainGui()
{
	cWidgetDummy *pState = mvStateData[eLuxJournalState_Main]->mpRootWidget;
	
	/////////////////////////
	// State select
	cVector3f vStartPos = cVector3f(
		(mvGuiSetCenterSize.x / 2) - (mvMainGuiLabelSize.x / 2),
		mfMainGuiStartPosY, 
		3);

	cWidgetLabel *pLabel = NULL;
	float fSize = mfMainGuiLabelFontHeight;

	std::vector<iWidget*> vLabels;

	//Notes
	pLabel = mpGuiSet->CreateWidgetLabel(vStartPos, mvMainGuiLabelSize, kTranslate("Journal","Notes"), pState);
	SetupLabel(pLabel,fSize,0, eLuxJournalState_Main, true);
	pLabel->AddCallback(eGuiMessage_MouseDown,this, kGuiCallback(MainMenuTextClick));
	pLabel->AddCallback(eGuiMessage_OnDraw,this, kGuiCallback(MainMenuTextOnDraw));
	vLabels.push_back(pLabel);

	vStartPos.y += mfMainGuiStartLabelSpacing;

	mpWidgetDefaultNav[eLuxJournalState_Main] = pLabel;
	
	//Diaries
	pLabel = mpGuiSet->CreateWidgetLabel(vStartPos, mvMainGuiLabelSize,kTranslate("Journal","Diaries"), pState);
	SetupLabel(pLabel,fSize,1, eLuxJournalState_Main, true);
	pLabel->AddCallback(eGuiMessage_MouseDown,this, kGuiCallback(MainMenuTextClick));
	pLabel->AddCallback(eGuiMessage_OnDraw,this, kGuiCallback(MainMenuTextOnDraw));
	vLabels.push_back(pLabel);
	
	vStartPos.y += mfMainGuiStartLabelSpacing;

	if(CanShowQuestLog())
	{
		//Quest Log
		pLabel = mpGuiSet->CreateWidgetLabel(vStartPos, mvMainGuiLabelSize,kTranslate("Journal","Quest Log"), pState);
		SetupLabel(pLabel,fSize,2, eLuxJournalState_Main,  true);
		pLabel->AddCallback(eGuiMessage_MouseDown,this, kGuiCallback(MainMenuTextClick));
		pLabel->AddCallback(eGuiMessage_OnDraw,this, kGuiCallback(MainMenuTextOnDraw));
		vLabels.push_back(pLabel);
	}

	//Back
	pLabel = mpGuiSet->CreateWidgetLabel(cVector3f(vStartPos.x, mfBackTextY, vStartPos.z), mvMainGuiLabelSize,kTranslate("Journal","MainBack"), pState);
	SetupLabel(pLabel,fSize, 3, eLuxJournalState_Main, true);
	pLabel->AddCallback(eGuiMessage_MouseDown,this, kGuiCallback(MainMenuTextClick));
	pLabel->AddCallback(eGuiMessage_OnDraw,this, kGuiCallback(MainMenuTextOnDraw));
	vLabels.push_back(pLabel);


	//////////////////////////////////////////////////////////////////////
	// Set up navigation / Label callbacks
	{
		for(size_t i=0; i<vLabels.size(); ++i)
		{
			iWidget* pWidget = vLabels[i];

			pWidget->AddCallback(eGuiMessage_MouseDown,this, kGuiCallback(MainMenuTextClick));
			pWidget->AddCallback(eGuiMessage_UIButtonPress,this, kGuiCallback(MainMenuUIButtonPress));
			pWidget->AddCallback(eGuiMessage_OnDraw,this, kGuiCallback(MainMenuTextOnDraw));



			int lPrev = (int)i-1;
			int lNext = (int)i+1;
			
			if(lPrev>=0)
				pWidget->SetFocusNavigation(eUIArrow_Up, vLabels[lPrev]);
			if(lNext<vLabels.size())
				pWidget->SetFocusNavigation(eUIArrow_Down,vLabels[lNext]);
		}

		mpWidgetDefaultNav[eLuxJournalState_Main] = vLabels[0];
	}
}

//-----------------------------------------------------------------------


void cLuxJournal::CreateNotesGui()
{
	cWidgetDummy *pRoot = mvStateData[eLuxJournalState_Notes]->mpRootWidget;

	/////////////////////////
	// vars setup
	cVector3f vStartPos = cVector3f(
		(mvGuiSetCenterSize.x / 2) - (mvGuiHeaderSize.x / 2), 
		mfGuiListHeaderY,
		3);
	cWidgetLabel *pLabel = NULL;
	cWidgetImage *pImage = NULL;
	eLuxJournalState state = eLuxJournalState_Notes;
	int lListIdx = 0;

	mvNoteListPages[lListIdx].clear();

	/////////////////////////////
	// Header
	pLabel = mpGuiSet->CreateWidgetLabel(vStartPos, mvGuiHeaderSize,kTranslate("Journal","Notes"), pRoot);
	SetupLabel(pLabel, mvNoteHeaderFontSize, 0, eLuxJournalState_Notes, false);

	vStartPos.y = mfGuiListStart;

	/////////////////////////////
	// No Notes
	if(mvNotes.empty())
	{
		vStartPos.y = mvGuiSetCenterSize.y /2 - mfGuiLabelFontHeight;
		pLabel = mpGuiSet->CreateWidgetLabel(vStartPos,cVector2f(mvGuiHeaderSize.x, mfGuiLabelFontHeight) ,kTranslate("Journal","NotesEmpty"), pRoot);
		SetupLabel(pLabel, mfGuiLabelFontHeight, 0, eLuxJournalState_Notes, false, mpFontDefault);
	}
	/////////////////////////////
	// Has notes
	else
	{
		mvNoteListPages[lListIdx].push_back(cLuxJournal_ListPage());
		cLuxJournal_ListPage *pListPage = &mvNoteListPages[lListIdx].back();

		for(size_t i=0; i<mvNotes.size(); ++i)
		{
			cLuxNote *pNote = mvNotes[i];

			//Check if new page is needed!
			if(vStartPos.y > mfGuiMaxListY)
			{
				vStartPos.y = mfGuiListStart;
				mvNoteListPages[lListIdx].push_back(cLuxJournal_ListPage());
				pListPage = &mvNoteListPages[lListIdx].back();
			}
			
			//Add label
			pLabel = mpGuiSet->CreateWidgetLabel(vStartPos,cVector2f(mvGuiHeaderSize.x, mfGuiLabelFontHeight),kTranslate("Journal",pNote->msNameEntry), pRoot);
			SetupLabel(pLabel, mfGuiLabelFontHeight, (int)i, eLuxJournalState_Notes, true, mpFontDefault, eFontAlign_Left);
			pLabel->AddCallback(eGuiMessage_MouseDown,this, kGuiCallback(NoteTextClick));
			pLabel->AddCallback(eGuiMessage_OnDraw,this, kGuiCallback(ListTextOnDraw));

			pLabel->AddCallback(eGuiMessage_UIButtonPress,this, kGuiCallback(JournalItemUIButtonPress));

			//Add icon
			pImage = mpGuiSet->CreateWidgetImage(pNote->msIconFile, vStartPos + cVector3f(mvGuiListIconPad.x, 0, 1), mvGuiListIconSize, eGuiMaterial_Alpha, false, pRoot);
			SetupImage(pImage,(int)i,eLuxJournalState_Notes);

			//Add list entry
			pListPage->mvEntries.push_back(cLuxJournal_ListEntry());
			pListPage->mvEntries.back().AddWidget(pLabel);
			pListPage->mvEntries.back().AddWidget(pImage);
			
			vStartPos.y += mfGuiListEntrySpacing;
		}
	}

	for(size_t i=0; i<mvNoteListPages[lListIdx].size(); ++i)
	{
		cLuxJournal_ListPage *pListPage = &mvNoteListPages[lListIdx][i];
		for(size_t j=0; j<pListPage->mvEntries.size(); ++j)
		{
			cLuxJournal_ListEntry* pListEntry = &pListPage->mvEntries[j];
			int lPrev = (int)j-1;
			int lNext = (int)j+1;

			iWidget* pLabel = pListEntry->mlstWidgets.front();
			
			if(lPrev>=0)
				pLabel->SetFocusNavigation(eUIArrow_Up, pListPage->mvEntries[lPrev].mlstWidgets.front());
			if(lNext<pListPage->mvEntries.size())
				pLabel->SetFocusNavigation(eUIArrow_Down, pListPage->mvEntries[lNext].mlstWidgets.front());
		}
	}

	////////////////////////
	// Navigation
	SetupNavigationWidgets(state, lListIdx, 2, 3, pRoot);


	////////////////////////
	// Set start page
	mlCurrentNoteListPage[lListIdx] = (int)mvNoteListPages[lListIdx].size()-1;
}

//-----------------------------------------------------------------------

void cLuxJournal::CreateDiariesGui()
{
	cWidgetDummy *pRoot = mvStateData[eLuxJournalState_Diaries]->mpRootWidget;
	
	/////////////////////////
	// vars setup
	cVector3f vStartPos = cVector3f(
		(mvGuiSetCenterSize.x / 2) - (mvGuiHeaderSize.x / 2),
		mfGuiListHeaderY,
		3);
	cWidgetLabel *pLabel = NULL;
	cWidgetImage *pImage = NULL;
	eLuxJournalState state = eLuxJournalState_Diaries;
	int lListIdx = 1;

	mvNoteListPages[lListIdx].clear();

	/////////////////////////////
	// Header
	pLabel = mpGuiSet->CreateWidgetLabel(cVector3f(vStartPos), mvGuiHeaderSize,kTranslate("Journal","Diaries"), pRoot);
	SetupLabel(pLabel, mvNoteHeaderFontSize, 0, eLuxJournalState_Diaries, false);

	vStartPos.y = mfGuiListStart;

	/////////////////////////////
	// No Diaries
	bool bHasDiaries = false;
	for (size_t cont = 0; cont < mvDiaryContainers.size(); ++cont)
	{
		if (mvDiaryContainers[cont] && mvDiaryContainers[cont]->mvDiaries.empty() == false)
		{
			bHasDiaries = true;
			break;
		}
	}

	if (bHasDiaries == false)
	{
		vStartPos.y = mvGuiSetCenterSize.y /2 - mfGuiLabelFontHeight;
		pLabel = mpGuiSet->CreateWidgetLabel(vStartPos,cVector2f(mvGuiHeaderSize.x, mfGuiLabelFontHeight),kTranslate("Journal","DiariesEmpty"), pRoot);
		SetupLabel(pLabel, mfGuiLabelFontHeight, 0, eLuxJournalState_Diaries, false, mpFontDefault);
	}
	/////////////////////////////
	// Has Diaries
	else
	{
		mvNoteListPages[lListIdx].push_back(cLuxJournal_ListPage());
		cLuxJournal_ListPage *pListPage = &mvNoteListPages[lListIdx].back();

		for(size_t cont=0; cont<mvDiaryContainers.size(); ++cont)
		{
			cLuxDiaryContainer *pCont = mvDiaryContainers[cont];

			for(size_t i=0; i<pCont->mvDiaries.size(); ++i)
			{
				cLuxDiary* pDiary = pCont->mvDiaries[i];

				//Check if new page is needed!
				if (vStartPos.y > mfGuiMaxListY)
				{
					vStartPos.y = mfGuiListStart;
					mvNoteListPages[lListIdx].push_back(cLuxJournal_ListPage());
					pListPage = &mvNoteListPages[lListIdx].back();
				}

				pLabel = mpGuiSet->CreateWidgetLabel(vStartPos, cVector2f(mvGuiHeaderSize.x, mfGuiLabelFontHeight), kTranslate("Journal", pDiary->msNameEntry), pRoot);
				SetupLabel(pLabel, mfGuiLabelFontHeight, (int)i, eLuxJournalState_Diaries, true, mpFontDefault, eFontAlign_Left);
				pLabel->AddCallback(eGuiMessage_MouseDown, this, kGuiCallback(DiaryTextClick));

				pLabel->AddCallback(eGuiMessage_UIButtonPress, this, kGuiCallback(JournalItemUIButtonPress));

				pLabel->AddCallback(eGuiMessage_OnDraw, this, kGuiCallback(ListTextOnDraw));

				cLuxJournalTextData* pData = (cLuxJournalTextData*)pLabel->GetUserData();
				pData->mpExtraData = pDiary;

				pImage = mpGuiSet->CreateWidgetImage(pDiary->msIconFile, vStartPos + cVector3f(mvGuiListIconPad.x, 0, 1), mvGuiListIconSize, eGuiMaterial_Alpha, false, pRoot);
				SetupImage(pImage, (int)i, eLuxJournalState_Diaries);

				//Add list entry
				pListPage->mvEntries.push_back(cLuxJournal_ListEntry());
				pListPage->mvEntries.back().AddWidget(pLabel);
				pListPage->mvEntries.back().AddWidget(pImage);

				vStartPos.y += mfGuiListEntrySpacing;
			}
		}
	}

	for(size_t i=0; i<mvNoteListPages[lListIdx].size(); ++i)
	{
		cLuxJournal_ListPage *pListPage = &mvNoteListPages[lListIdx][i];
		for(size_t j=0; j<pListPage->mvEntries.size(); ++j)
		{
			cLuxJournal_ListEntry* pListEntry = &pListPage->mvEntries[j];
			int lPrev = (int)j-1;
			int lNext = (int)j+1;

			iWidget* pLabel = pListEntry->mlstWidgets.front();
			
			if(lPrev>=0)
				pLabel->SetFocusNavigation(eUIArrow_Up, pListPage->mvEntries[lPrev].mlstWidgets.front());
			if(lNext<pListPage->mvEntries.size())
				pLabel->SetFocusNavigation(eUIArrow_Down, pListPage->mvEntries[lNext].mlstWidgets.front());
		}
	}

	////////////////////////
	// Navigation
	SetupNavigationWidgets(state, lListIdx, 2, 3, pRoot);


	////////////////////////
	// Set start page
	mlCurrentNoteListPage[lListIdx] = (int)mvNoteListPages[lListIdx].size()-1;
}

//-----------------------------------------------------------------------

void cLuxJournal::CreateQuestNotesGui()
{
	cWidgetDummy *pRoot = mvStateData[eLuxJournalState_QuestLog]->mpRootWidget;

	/////////////////////////
	// vars setup
	cVector3f vStartPos = cVector3f((mvGuiSetCenterSize.x / 2) - (mvGuiHeaderSize.x / 2), mfGuiListHeaderY, 3);
	cWidgetLabel *pLabel = NULL;
	eLuxJournalState state = eLuxJournalState_QuestLog;
	int lListIdx = 2;

	mvNoteListPages[lListIdx].clear();

	/////////////////////////////
	// Header
	pLabel = mpGuiSet->CreateWidgetLabel(cVector3f(vStartPos), mvGuiHeaderSize, kTranslate("Journal","Quest Log"), pRoot);
	SetupLabel(pLabel, mvNoteHeaderFontSize, 0, eLuxJournalState_QuestLog, false);

	vStartPos.y = mfGuiListStart;

	/////////////////////////////
	// Check if there are any active quests
	bool bHasActiveQuests = false;
	for(size_t i=0; i<mvQuestNotes.size(); ++i)
	{
		cLuxQuestNote *pQuest = mvQuestNotes[i];
		if(pQuest->mbActive)
		{
			bHasActiveQuests = true;
			break;
		}
	}

	/////////////////////////////
	// No Quests
	if(bHasActiveQuests==false)
	{
		//vStartPos.x = 250;
		vStartPos.y = mvGuiSetCenterSize.y / 2 - mfGuiLabelFontHeight;
		pLabel = mpGuiSet->CreateWidgetLabel(vStartPos, cVector2f(mvGuiHeaderSize.x, mfGuiLabelFontHeight), kTranslate("Journal","QuestsEmpty"), pRoot);
		SetupLabel(pLabel, mfGuiLabelFontHeight, 0, eLuxJournalState_QuestLog, false, mpFontDefault);
	}
	/////////////////////////////
	// Has Quests
	else
	{
		vStartPos.x = (mvGuiSetCenterSize.x / 2) - (mfQuestTextMaxWidth / 2);

		mvNoteListPages[lListIdx].push_back(cLuxJournal_ListPage());
		cLuxJournal_ListPage *pListPage = &mvNoteListPages[lListIdx].back();

		for(int i=(int)mvQuestNotes.size()-1; i>=0; --i)
		{
			cLuxQuestNote *pQuest = mvQuestNotes[i];
			if(pQuest->mbActive==false) continue;

			tWStringVec vRows;
			mpFontDefault->GetWordWrapRows(mfQuestTextMaxWidth, mfGuiLabelFontHeight, mfQuestFontHeight, kTranslate("Journal", pQuest->msTextEntry), &vRows);

			//Check if new page is needed! make sure to check so all rows fit
			if(vStartPos.y > (mfGuiListStart*2) && (vStartPos.y + (vRows.size()-1)* mfGuiLabelFontHeight) > mfGuiMaxListY)
			{
				vStartPos.y = mfGuiListStart;
				mvNoteListPages[lListIdx].push_back(cLuxJournal_ListPage());
				pListPage = &mvNoteListPages[lListIdx].back();
			}

			//Add list entry
			pListPage->mvEntries.push_back(cLuxJournal_ListEntry());
			
			//Start sign ("-")
			pLabel = mpGuiSet->CreateWidgetLabel(vStartPos - (cVector3f(mfQuestDashPadX,0,1)),cVector2f(mfGuiLabelFontHeight*0.5f, mfGuiLabelFontHeight),_W("-"), pRoot);
			SetupLabel(pLabel, mfQuestFontHeight, (int)i, eLuxJournalState_QuestLog, false, mpFontDefault, eFontAlign_Left);
			pListPage->mvEntries.back().AddWidget(pLabel);

			//Text
			for(size_t j=0; j<vRows.size(); ++j)
			{
				pLabel = mpGuiSet->CreateWidgetLabel(vStartPos,cVector2f(mfQuestTextMaxWidth, mfGuiLabelFontHeight),vRows[j], pRoot);
				SetupLabel(pLabel, mfQuestFontHeight, (int)i, eLuxJournalState_QuestLog, false, mpFontDefault, eFontAlign_Left);
				pListPage->mvEntries.back().AddWidget(pLabel);
				vStartPos.y += mfGuiLabelFontHeight;
			}

									
			vStartPos.y += mfGuiListEntrySpacing;
		}
	}

	////////////////////////
	// Navigation
	SetupNavigationWidgets(state, lListIdx, 2, 3, pRoot);


	////////////////////////
	// Set start page
	mlCurrentNoteListPage[lListIdx] = (int)mvNoteListPages[lListIdx].size()-1;
}

//-----------------------------------------------------------------------

void cLuxJournal::CreateOpenNoteGui()
{
	////////////////////////////////
	// Diary and note
	for(int i=0; i<3; ++i)
	{
		eLuxJournalState state = i==0 ? eLuxJournalState_OpenNote : (i == 1 ? eLuxJournalState_OpenDiary : eLuxJournalState_OpenNarratedDiary);
		
		cWidgetDummy *pRoot = mvStateData[state]->mpRootWidget;
		
		cWidgetLabel *pImage = NULL;
		cWidgetLabel *pLabel = NULL;

		////////////////////////
		// Navigation
		SetupNavigationWidgets(state, -1, 0,1, pRoot);

		mpWidgetDefaultNav[state] = mpWidgetReturn[state];
	}

	////////////////////////////////
	// Narrated note
	cWidgetDummy *pRoot = mvStateData[eLuxJournalState_OpenNarratedDiary]->mpRootWidget;
	
	cWidgetFrame *pClickFrame = mpGuiSet->CreateWidgetFrame(mvGuiSetStartPos, mvGuiSetSize, false, pRoot);
	//pClickFrame->AddCallback(eGuiMessage_MouseDown,this, kGuiCallback(NoteClickFrameClick));
	pClickFrame->AddCallback(eGuiMessage_UIButtonPress,this, kGuiCallback(NoteClickFrameClick));
	pClickFrame->SetGlobalUIInputListener(true);

	mpImageBackward[eLuxJournalState_OpenNarratedDiary]->SetVisible(false);
	mpImageBackward[eLuxJournalState_OpenNarratedDiary]->SetEnabled(false);
	mpImageForward[eLuxJournalState_OpenNarratedDiary]->SetVisible(false);;
	mpImageForward[eLuxJournalState_OpenNarratedDiary]->SetVisible(false);;
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// CALLBACK METHODS
//////////////////////////////////////////////////////////////////////////


bool cLuxJournal::MainMenuTextClick(iWidget* apWidget, const cGuiMessageData& aData)
{
	//Notes
	if(apWidget->GetUserValue()==0)
	{
		ChangeState(eLuxJournalState_Notes);
		mpWidgetDefaultNav[eLuxJournalState_Main] = apWidget;
	}
	//Diaries
	else if(apWidget->GetUserValue()==1)
	{
		ChangeState(eLuxJournalState_Diaries);
		mpWidgetDefaultNav[eLuxJournalState_Main] = apWidget;
	}
	//Quest Log
	else if(apWidget->GetUserValue()==2)
	{
		ChangeState(eLuxJournalState_QuestLog);
		mpWidgetDefaultNav[eLuxJournalState_Main] = apWidget;
	}
	//Back
	else if(apWidget->GetUserValue()==3)
	{
		ExitPressed(false);
	}
	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxJournal, MainMenuTextClick);

//-----------------------------------------------------------------------

bool cLuxJournal::MainMenuUIButtonPress(iWidget* apWidget, const cGuiMessageData& aData)
{
	if(aData.mlVal==eUIButton_Secondary)
	{
		if(UIListenerButtonPress(apWidget, aData) == false)
		{
			return NoteBackClick(apWidget, cGuiMessageData(eGuiMouseButton_Left));
		}

		return true;
	}
	
	if(aData.mlVal==eUIButton_Primary)
		return MainMenuTextClick(apWidget, aData);

	return false;
}
kGuiCallbackDeclaredFuncEnd(cLuxJournal, MainMenuUIButtonPress);

//-----------------------------------------------------------------------

bool cLuxJournal::MainMenuTextOnDraw(iWidget* apWidget, const cGuiMessageData& aData)
{
	cLuxJournalTextData *pData = (cLuxJournalTextData*)apWidget->GetUserData();

	if(pData->mfEffectfAlpha >0)
	{
		float fScale = cMath::Min(mvScreenSize.x / 1920.0f, mvScreenSize.y / 1080.0f);

		float fT;
		float fXAdd;

		if (mbMainGuiAnimateSelectedLabel)
		{
			fT = 0.3f + (sin(mfMouseOverPulse * 2.5f) + 1.0f) * 0.7f * 0.5f;
			fXAdd = (1.0f + (1.0f - fT) * 5.0f) * fScale;
		}
		else
		{
			fT = 0.7f;
			fXAdd = 3.0f * fScale;
		}

		cVector3f vPos = apWidget->GetGlobalPosition() - cVector3f(fXAdd/2,2*fScale,1);
		vPos.x += apWidget->GetSize().x/2;

		cVector2f vSize = apWidget->GetDefaultFontSize() + cVector2f(fXAdd,4*fScale);

		float fAlpha = apWidget->GetColorMul().a*fT *pData->mfEffectfAlpha;
		mpGuiSet->DrawFont(	apWidget->GetText(), mpFontMenu, vPos, vSize, 
			cColor(mvMainGuiSelectedLabelEffectColor.x, mvMainGuiSelectedLabelEffectColor.y, mvMainGuiSelectedLabelEffectColor.z, fAlpha),
							eFontAlign_Center);
	}
	
	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxJournal, MainMenuTextOnDraw);

//-----------------------------------------------------------------------

bool cLuxJournal::ListTextOnDraw(iWidget* apWidget, const cGuiMessageData& aData)
{
	cLuxJournalTextData *pData = (cLuxJournalTextData*)apWidget->GetUserData();
	cWidgetLabel *pLabel = static_cast<cWidgetLabel*>(apWidget);

	if(pData->mfEffectfAlpha >0)
	{
		float fScale = cMath::Min(mvScreenSize.x / 1920.0f, mvScreenSize.y / 1080.0f);

		float fT;
		float fXAdd;

		if (mbMainGuiAnimateSelectedLabel)
		{
			fT = 0.3f + (sin(mfMouseOverPulse * 2.5f) + 1.0f) * 0.7f * 0.5f;
			fXAdd = (1.0f + (1.0f - fT) * 5.0f) * fScale;
		}
		else
		{
			fT = 0.7f;
			fXAdd = 3.0f * fScale;
		}

		cVector2f vSize = apWidget->GetDefaultFontSize() + cVector2f(fXAdd,4*fScale);
		float fAlpha = apWidget->GetColorMul().a*fT *pData->mfEffectfAlpha;
		
		//////////////////////
		//Centered text
		if(pLabel->GetTextAlign() == eFontAlign_Center)
		{
			cVector3f vPos = apWidget->GetGlobalPosition() - cVector3f(fXAdd/2,2*fScale,1);
			vPos.x += apWidget->GetSize().x/2;
			
			mpGuiSet->DrawFont(	apWidget->GetText(), apWidget->GetDefaultFontType(), vPos, vSize, 
				cColor(mvMainGuiSelectedLabelEffectColor.x, mvMainGuiSelectedLabelEffectColor.y, mvMainGuiSelectedLabelEffectColor.z, fAlpha), eFontAlign_Center);
		}
		//////////////////////
		//Left Aligned
		else if(pLabel->GetTextAlign() == eFontAlign_Left)
		{
			float fSizeAdd =	apWidget->GetDefaultFontType()->GetLength(vSize, apWidget->GetText().c_str()) - 
								apWidget->GetDefaultFontType()->GetLength(apWidget->GetDefaultFontSize(), apWidget->GetText().c_str());

			cVector3f vPos = apWidget->GetGlobalPosition() - cVector3f(fSizeAdd/2,2*fScale,1);

			mpGuiSet->DrawFont(	apWidget->GetText(), apWidget->GetDefaultFontType(), vPos, vSize, 
				cColor(mvMainGuiSelectedLabelEffectColor.x, mvMainGuiSelectedLabelEffectColor.y, mvMainGuiSelectedLabelEffectColor.z, fAlpha), eFontAlign_Left);
		}
	}

	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxJournal, ListTextOnDraw);

//-----------------------------------------------------------------------

bool cLuxJournal::NoteTextClick(iWidget* apWidget, const cGuiMessageData& aData)
{
	OpenNote(mvNotes[apWidget->GetUserValue()], false, true);

	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxJournal, NoteTextClick);

//-----------------------------------------------------------------------

bool cLuxJournal::NoteBackClick(iWidget* apWidget, const cGuiMessageData& aData)
{
	//if(UIListenerButtonPress(apWidget, aData))
	//{
	//	return true;
	//}

	if(aData.mlVal != eUIButton_Primary && aData.mlVal != eUIButton_Secondary)
		return true;

	ExitPressed(false);

	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxJournal, NoteBackClick);

//-----------------------------------------------------------------------

bool cLuxJournal::UIListenerJournalPress(iWidget* apWidget, const cGuiMessageData& aData)
{
	if(aData.mlVal == eUIButton_Primary)
		UIListenerButtonPress(apWidget, aData);

	else if (aData.mlVal == eUIButton_Secondary)
		ExitPressed(false);

	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxJournal, UIListenerJournalPress);

//-----------------------------------------------------------------------

bool cLuxJournal::DiaryTextClick(iWidget* apWidget, const cGuiMessageData& aData)
{
	cLuxJournalTextData* pData = (cLuxJournalTextData*)apWidget->GetUserData();

	OpenDiary((cLuxDiary*)pData->mpExtraData, false, true);

	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxJournal, DiaryTextClick);

//-----------------------------------------------------------------------

bool cLuxJournal::ImageButtonOnDraw(iWidget* apWidget, const cGuiMessageData& aData)
{
	cLuxJournalTextData* pData = (cLuxJournalTextData*)apWidget->GetUserData();
	const eLuxJournalState journalState = pData->mType;

	cLuxInputHandler* pInp = gpBase->mpInputHandler;

	bool bUseGamepad = (pInp->IsGamepadPresent() && pInp->GetLastUserInputType() == eUserInputType_Gamepad);

	if (!bUseGamepad) return true;

	cGuiGfxElement* pGfx = NULL;

	if (apWidget == mpImageForward[journalState])
		pGfx = pInp->GetGamepadButtonIcon(eGamepadButton_DpadRight);

	else if (apWidget == mpImageBackward[journalState])
		pGfx = pInp->GetGamepadButtonIcon(eGamepadButton_DpadLeft);

	else if (apWidget == mpWidgetReturn[journalState])
		pGfx = pInp->GetGamepadButtonIcon(eGamepadButton_DpadDown);

	if (pGfx == NULL) return true;

	cVector3f vPos;
	/*vPos.x = mvGuiSetCenterSize.x * .5f;
	vPos.x +=	(apWidget == mpImageForward[journalState]) ?
				pGfx->GetImageSize().x * 2.0f :
				(apWidget == mpImageBackward[journalState]) ?
				-pGfx->GetImageSize().x * 2.0f :
				0;*/

	vPos.x = apWidget->GetGlobalPosition().x;
	vPos.x += apWidget->GetSize().x*.5f;
	vPos.x -= pGfx->GetImageSize().x * 0.5f;
	vPos.y = mfNoteTextStartY + ((float)mlNoteMaxPageRows + 0.5f) * mfNoteRowDist;
	vPos.z = 5;

	mpGuiSet->DrawGfx(pGfx, vPos, pGfx->GetImageSize(), apWidget->GetColorMul());

	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxJournal, ImageButtonOnDraw);

//-----------------------------------------------------------------------

bool cLuxJournal::NoteArrowClick(iWidget* apWidget, const cGuiMessageData& aData)
{
	///////////////////////////7
	// Open Note

	//Forward
	if(apWidget->GetUserValue()==0)		
	{
		SetNotePage(mlCurrentNotePage+1);
	}
	//Backward
	else if(apWidget->GetUserValue()==1)
	{
		SetNotePage(mlCurrentNotePage-1);
	}
	///////////////////////////7
	// Note List

	//Forward
	else if(apWidget->GetUserValue()==2) 
	{
		SetNoteListPage(mlCurrentNoteListPage[GetNoteListIndex(mCurrentState)]+1, mCurrentState);
	}
	//Backward
	else if(apWidget->GetUserValue()==3)
	{
		SetNoteListPage(mlCurrentNoteListPage[GetNoteListIndex(mCurrentState)]-1, mCurrentState);
	}

	///////////////////////////7
	// Play sound
	gpBase->mpHelpFuncs->PlayGuiSoundData("journal_page", eSoundEntryType_Gui, true);
	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxJournal, NoteArrowClick);

//-----------------------------------------------------------------------

bool cLuxJournal::NoteClickFrameClick(iWidget* apWidget, const cGuiMessageData& aData)
{
	ExitPressed(false);
	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxJournal, NoteClickFrameClick);

//-----------------------------------------------------------------------

bool cLuxJournal::JournalItemUIButtonPress(iWidget* apWidget, const cGuiMessageData& aData)
{
	if(aData.mlVal==eUIButton_Primary)
	{
		cLuxJournalTextData* pData = static_cast<cLuxJournalTextData*>(apWidget->GetUserData());
		eLuxJournalState type = pData->mType;

		switch(type)
		{
		case eLuxJournalState_Diaries:
			return DiaryTextClick(apWidget, aData);
		case eLuxJournalState_Notes:
			return NoteTextClick(apWidget, aData);
		}
	}

	return false;
}
kGuiCallbackDeclaredFuncEnd(cLuxJournal, JournalItemUIButtonPress);

//-----------------------------------------------------------------------

bool cLuxJournal::UIListenerArrowPress(iWidget* apWidget, const cGuiMessageData& aData)
{
	int lType = apWidget->GetUserValue();

	iWidget* pBack = mpImageBackward[lType];
	iWidget* pForward = mpImageForward[lType];

	bool bLeftAllowed = pBack->IsVisible();
	bool bRightAllowed = pForward->IsVisible();

	
	
	switch(aData.mlVal)
	{
	case eUIArrow_Left:
		if(bLeftAllowed) return NoteArrowClick(pBack, cGuiMessageData(eGuiMouseButton_Left));
			break;

	case eUIArrow_Right:
		if(bRightAllowed) return NoteArrowClick(pForward, cGuiMessageData(eGuiMouseButton_Left));
			break;

	case eUIArrow_Down:
		if(gpBase->mpInputHandler->GetGamepad() && gpBase->mpInputHandler->GetGamepad()->ButtonIsDown(eGamepadButton_DpadDown) == false) 
			break;

		if(lType == eLuxJournalState_OpenNote
		|| lType == eLuxJournalState_OpenDiary
		|| lType == eLuxJournalState_OpenNarratedDiary)
		{
			ExitPressed(false);
			return true;
		}
		break;
	}
	
	return false;
}
kGuiCallbackDeclaredFuncEnd(cLuxJournal, UIListenerArrowPress);

//-----------------------------------------------------------------------

bool cLuxJournal::UIListenerButtonPress(iWidget* apWidget, const cGuiMessageData& aData)
{
	int lType = apWidget->GetUserValue();

	if(!(lType == eLuxJournalState_OpenNote || lType == eLuxJournalState_OpenDiary	|| lType == eLuxJournalState_OpenNote || lType == eLuxJournalState_OpenNarratedDiary)) return false;

	iWidget* pBack = mpImageBackward[lType];
	iWidget* pForward = mpImageForward[lType];

	bool bLeftAllowed = pBack->IsVisible();
	bool bRightAllowed = pForward->IsVisible();

	switch(aData.mlVal)
	{
	case eUIButton_Secondary:
		if(bLeftAllowed) return NoteArrowClick(pBack, cGuiMessageData(eGuiMouseButton_Left));
		else
		{
			ExitPressed(false);
			return true;
		}
	case eUIButton_Primary:
		if(bRightAllowed) return NoteArrowClick(pForward, cGuiMessageData(eGuiMouseButton_Left));
		break;
	}

	return false;
}
kGuiCallbackDeclaredFuncEnd(cLuxJournal, UIListenerButtonPress);

//-----------------------------------------------------------------------

bool cLuxJournal::NoteBackUIButtonPress(iWidget* apWidget, const cGuiMessageData& aData)
{
	/*
	if(aData.mlVal==eUIButton_Secondary)
	{
		return NoteBackClick(apWidget, aData);
	}
	*/
	return false;
}

kGuiCallbackDeclaredFuncEnd(cLuxJournal, NoteBackUIButtonPress);

//-----------------------------------------------------------------------