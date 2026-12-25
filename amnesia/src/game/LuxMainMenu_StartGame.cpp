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

#include "LuxMainMenu_StartGame.h"
#include "LuxBase.h"
#include "LuxInputHandler.h"
#include "LuxDebugHandler.h"
#include "LuxSaveHandler.h"
#include "LuxSoundHandler.h"

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// CONSTRUCTORS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

cLuxMainMenu_StartGame::cLuxMainMenu_StartGame(cGuiSet *apGuiSet, cGuiSkin *apGuiSkin) : iLuxMainMenuWindow(apGuiSet, apGuiSkin)
{
	mvWindowSize = cVector2f(400, 220);
	mvWindowSize.x *= apGuiSkin->GetScale();
	mvWindowSize.y *= apGuiSkin->GetScale();
#if MAC_OS || LINUX
	mpStartButton = 0;
#else
    mpStartButton = NULL;
#endif
}

//-----------------------------------------------------------------------

cLuxMainMenu_StartGame::~cLuxMainMenu_StartGame()
{
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// PUBLIC METHODS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

void cLuxMainMenu_StartGame::CreateGui()
{
	const float fScale = mpGuiSkin->GetScale();

	//////////////////////////
	//Window
	mpWindow = mpGuiSet->CreateWidgetWindow(eWidgetWindowButtonFlag_None,cVector3f(0,0,5),mvWindowSize, kTranslate("MainMenu", "Start Game"));
	mpWindow->SetLabelTextOffset(cVector2f(0, -mpWindow->GetDefaultFontSize().y * 0.25f));
	mpWindow->AddCallback(eGuiMessage_OnUpdate, this, kGuiCallback(WindowOnUpdate));

	float fBorderSize = 15* fScale;
	cVector3f vPos = cVector3f(fBorderSize, 60 * fScale +fBorderSize, 0.1f);

	//////////////////////////
	//Buttons
	float fButtonWidth = 120 * fScale;
	float fButtonSepp = 3 * fScale;

	std::vector<iWidget*> vButtons;

	vPos.x = (mvWindowSize.x ) - ((fButtonWidth * 2.0f) + fButtonSepp * 4);
	vPos.y = mpWindow->GetSize().y - 35 * fScale;

	// Start Game
	cWidgetButton* pButton = mpGuiSet->CreateWidgetButton(vPos, cVector2f(fButtonWidth * 2.0f + fButtonSepp, 30 * fScale), kTranslate("MainMenu", "Start Game"), mpWindow);
	pButton->AddCallback(eGuiMessage_ButtonPressed,this, kGuiCallback(PressStartGame));
	pButton->AddCallback(eGuiMessage_UIButtonPress,this, kGuiCallback(UIPressStart));
	mpStartButton = pButton;
	vButtons.push_back(mpStartButton);

	vPos.x = (vPos.x / 2.0f) - (fButtonWidth / 2.0f);

	// Cancel
	pButton = mpGuiSet->CreateWidgetButton(vPos, cVector2f(fButtonWidth, 30 * fScale), kTranslate("Global", "Cancel"), mpWindow);
	pButton->AddCallback(eGuiMessage_ButtonPressed, this, kGuiCallback(PressCancel));
	pButton->AddCallback(eGuiMessage_UIButtonPress, this, kGuiCallback(UIPressCancel));
	vButtons.push_back(pButton);

	// Normal
	float fButtonHeight = 30.0f * fScale;

	vPos.x = (mvWindowSize.x) - ((fButtonWidth * 2.0f) + fButtonSepp * 4);

	cVector3f vButtonPosition = cVector3f(
		(vPos.x / 2.0f) - (fButtonWidth / 2.0f), 
		(fBorderSize + (mvWindowSize.y / 4.0f)) - (fButtonHeight / 2.0f), 
		0.1f);
	vButtonPosition.z = 0.1f;

	////////////////////////////////////////
	// Difficulty Level Selection
	cColor cColDefFontButtons = cColor(1.f, 1.0f);

	// Easy
	mpEasyModeButton = mpGuiSet->CreateWidgetButton(vButtonPosition, cVector2f(fButtonWidth, 30 * fScale), kTranslate("MainMenu", "EasyDifficulty"), mpWindow);
	mpEasyModeButton->AddCallback(eGuiMessage_ButtonPressed, this, kGuiCallback(PressEasyMode));
	mpEasyModeButton->AddCallback(eGuiMessage_UIButtonPress, this, kGuiCallback(UIPressEasyMode));
	mpEasyModeButton->SetDefaultFontColor(cColDefFontButtons);
	vButtons.push_back(mpEasyModeButton);

	vButtonPosition.y += 35 * fScale + fButtonSepp;

	// Normal
	mpNormalModeButton = mpGuiSet->CreateWidgetButton(vButtonPosition, cVector2f(fButtonWidth, 30 * fScale), kTranslate("MainMenu","NormalDifficulty"), mpWindow);
	mpNormalModeButton->AddCallback(eGuiMessage_ButtonPressed, this, kGuiCallback(PressNormalMode));
	mpNormalModeButton->AddCallback(eGuiMessage_UIButtonPress, this, kGuiCallback(UIPressNormalMode));
	mpNormalModeButton->SetDefaultFontColor(cColDefFontButtons);
	vButtons.push_back(mpNormalModeButton);

	vButtonPosition.y += 35 * fScale + fButtonSepp;

	// Hard
	mpHardModeButton = mpGuiSet->CreateWidgetButton(vButtonPosition, cVector2f(fButtonWidth, 30 * fScale), kTranslate("MainMenu", "HardDifficulty"), mpWindow);
	mpHardModeButton->AddCallback(eGuiMessage_ButtonPressed, this, kGuiCallback(PressHardMode));
	mpHardModeButton->AddCallback(eGuiMessage_UIButtonPress, this, kGuiCallback(UIPressHardmode));
	mpHardModeButton->SetDefaultFontColor(cColDefFontButtons);

	vButtons.push_back(mpHardModeButton);

	vButtonPosition.y += 50 * fScale + fButtonSepp;

	////////////////////////////////////////
	// Set up focus navigation
	
	// 0 = Start Game
	// 1 = Cancel
	// 2 = Easy
	// 3 = Normal
	// 4 = Hard

	vButtons[0]->SetFocusNavigation(eUIArrow_Down, vButtons[2]);
	vButtons[0]->SetFocusNavigation(eUIArrow_Up, vButtons[4]);
	vButtons[0]->SetFocusNavigation(eUIArrow_Left, vButtons[1]);
	vButtons[0]->SetFocusNavigation(eUIArrow_Right, vButtons[1]);

	vButtons[1]->SetFocusNavigation(eUIArrow_Up, vButtons[4]);
	vButtons[1]->SetFocusNavigation(eUIArrow_Right, vButtons[0]);
	vButtons[1]->SetFocusNavigation(eUIArrow_Down, vButtons[2]);

	vButtons[2]->SetFocusNavigation(eUIArrow_Up, vButtons[1]);
	vButtons[2]->SetFocusNavigation(eUIArrow_Down, vButtons[3]);
	
	vButtons[3]->SetFocusNavigation(eUIArrow_Up, vButtons[2]);
	vButtons[3]->SetFocusNavigation(eUIArrow_Down, vButtons[4]);

	vButtons[4]->SetFocusNavigation(eUIArrow_Up, vButtons[3]);
	vButtons[4]->SetFocusNavigation(eUIArrow_Left, vButtons[1]);
	vButtons[4]->SetFocusNavigation(eUIArrow_Down, vButtons[1]);

	vPos.x = 0;
	vPos.y = mpWindow->GetSize().y - ((90 + 10 + 30) * fScale);


	////////////////////////////////////////
	// Description

	cVector3f vDescriptionPos = cVector3f(
		mvWindowSize.x - ((fButtonWidth * 2.0f) + fButtonSepp * 4),
		30 * fScale + fBorderSize,
		0.1f
	);

	cVector2f vDescriptionSize = cVector2f(mvWindowSize.x - (vDescriptionPos.x + fButtonSepp)  , mvWindowSize.y - (fBorderSize * 2) - 60 * fScale);
	vDescriptionSize.x -= fButtonSepp * 3.0f;

	////////////////////////////////////////
	// No difficulty selected
	mpLDescription = mpGuiSet->CreateWidgetLabel(vDescriptionPos, vDescriptionSize, kTranslate("MainMenu", "DifficultyDescription"), mpWindow);
	mpLDescription->SetWordWrap(true);
	mpLDescription->SetTextAlign(eFontAlign_Center);
	mpLDescription->SetClipActive(true);
	mpLDescription->SetScrollSpeedMul(4.0f);
	mpLDescription->SetDrawBackGround(true);
	mpLDescription->SetBackGroundColor(cColor(0, 0.5f));
}

//-----------------------------------------------------------------------

void cLuxMainMenu_StartGame::ExitPressed()
{
	if (mpGuiSet->PopUpIsActive()) return;

	gpBase->mpMainMenu->SetWindowActive(eLuxMainMenuWindow_LastEnum);
}

//-----------------------------------------------------------------------

void cLuxMainMenu_StartGame::OnSetActive(bool abX)
{
	if (abX)
	{
		//////////////////////////
		//Custom Story Difficulty
		cColor cButtonTextCol = mpGuiSkin->GetFont(eGuiSkinFont_Default)->mColor;
		tString sDesc = "DifficultyDescription";
		tString sTitle = "Start Game";
		tWString sTitleAdd = _W("");

		if (gpBase->mpCustomStory)
		{
			sDesc = "DifficultyDescriptionCustomStory";
			sTitle = "Start Custom Story";
			sTitleAdd = _W(" '") + gpBase->mpCustomStory->msName + _W("'");

			if(!gpBase->mpCustomStory->mbSupportsDifficultyLevels)
			{
				cButtonTextCol = cColor(0.5f, 1.0f) * cButtonTextCol;
			}
		}
		mpEasyModeButton->SetDefaultFontColor(cButtonTextCol);
		mpHardModeButton->SetDefaultFontColor(cButtonTextCol);
		mpLDescription->SetText(kTranslate("MainMenu", sDesc));
		
		const tWString sWindowTitle = kTranslate("MainMenu", sTitle) + sTitleAdd;
		mpWindow->SetText(sWindowTitle);

		mpWindow->SetLabelTextOffset(cVector2f(0, 0));

		if (gpBase->mpCustomStory)
		{
			cGuiSkinFont* pFont			= mpGuiSkin->GetFont(eGuiSkinFont_WindowLabel);
			const float fTextWidth		= pFont->mpFont->GetLength(pFont->mvSize, sWindowTitle.c_str());
			const float fLeft			= mpGuiSkin->GetGfx(eGuiSkinGfx_WindowCornerLU)->GetActiveSize().x;
			const float fRight			= mpGuiSkin->GetGfx(eGuiSkinGfx_WindowCornerRU)->GetActiveSize().x;
			const float fWinWidth		= mpWindow->GetSize().x - fLeft - fRight;
			const float fDefaultOffset	= mpGuiSkin->GetAttribute(eGuiSkinAttribute_WindowLabelTextOffset).x;
			const float fOffsetX		= (fWinWidth - fTextWidth) * 0.5f - fDefaultOffset;

			mpWindow->SetLabelTextOffset(cVector2f(fOffsetX, 0));
		}

		mpGuiSet->SetDefaultFocusNavWidget(mpStartButton);
		mpGuiSet->SetFocusedWidget(mpStartButton);
	}
}

//-----------------------------------------------------------------------

bool cLuxMainMenu_StartGame::WindowOnUpdate(iWidget* apWidget, const cGuiMessageData& aData)
{
	return true; 
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu_StartGame, WindowOnUpdate);

//-----------------------------------------------------------------------
//-----------------------------------------------------------------------

bool cLuxMainMenu_StartGame::PressEasyMode(iWidget* apWidget, const cGuiMessageData& aData)
{
	tString sDesc = "EasyDifficultyDescription";
	cColor cUnselectedCol = mpGuiSkin->GetFont(eGuiSkinFont_Default)->mColor;
	cVector3f vSelectedCol = mpGuiSkin->GetAttribute(eGuiSkinAttribute_DefaultFontHighlightColor);
	cColor cSelectedCol = cColor(vSelectedCol.x, vSelectedCol.y, vSelectedCol.z, cUnselectedCol.a);

	if (gpBase->mpCustomStory)
	{
		if (gpBase->mpCustomStory->mbSupportsDifficultyLevels)
		{
			sDesc = "EasyDifficultyDescriptionCS";
		}
		else
		{
			cSelectedCol = cColor(0.5f, 1.0f) * cSelectedCol;
			cUnselectedCol = cColor(0.5f, 1.0f) * cUnselectedCol;
			
			sDesc = "DifficultyDescriptionCS_Invalid";
		}
	}

	mpEasyModeButton->SetDefaultFontColor(cSelectedCol);

	if (gpBase->mpCustomStory && !gpBase->mpCustomStory->mbSupportsDifficultyLevels)
		mpNormalModeButton->SetDefaultFontColor(mpGuiSkin->GetFont(eGuiSkinFont_Default)->mColor);
	else
		mpNormalModeButton->SetDefaultFontColor(cUnselectedCol);

	mpHardModeButton->SetDefaultFontColor(cUnselectedCol);
	mpLDescription->SetText(kTranslate("MainMenu", sDesc));

	gpBase->SetDifficulty(eLuxDifficultyLevel_Easy);
	
	gpBase->mpSoundHandler->PlayUI(eLuxUISound_MenuPositive);

	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu_StartGame, PressEasyMode);

bool cLuxMainMenu_StartGame::PressNormalMode(iWidget* apWidget, const cGuiMessageData& aData)
{
	tString sDesc = "NormalDifficultyDescription";
	cColor cUnselectedCol = mpGuiSkin->GetFont(eGuiSkinFont_Default)->mColor;
	cVector3f vSelectedCol = mpGuiSkin->GetAttribute(eGuiSkinAttribute_DefaultFontHighlightColor);
	cColor cSelectedCol = cColor(vSelectedCol.x, vSelectedCol.y, vSelectedCol.z, cUnselectedCol.a);

	if (gpBase->mpCustomStory)
	{
		sDesc = "NormalDifficultyDescriptionCS";
		if (!gpBase->mpCustomStory->mbSupportsDifficultyLevels)
		{
			cUnselectedCol = cColor(0.5f, 1.0f) * cUnselectedCol;
		}
	}
	mpEasyModeButton->SetDefaultFontColor(cUnselectedCol);
	mpNormalModeButton->SetDefaultFontColor(cSelectedCol);
	mpHardModeButton->SetDefaultFontColor(cUnselectedCol);
	mpLDescription->SetText(kTranslate("MainMenu", sDesc));

	gpBase->SetDifficulty(eLuxDifficultyLevel_Normal);
	gpBase->mpSoundHandler->PlayUI(eLuxUISound_MenuPositive);

	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu_StartGame, PressNormalMode);

bool cLuxMainMenu_StartGame::PressHardMode(iWidget* apWidget, const cGuiMessageData& aData)
{
	tString sDesc = "HardDifficultyDescription";
	cColor cUnselectedCol = mpGuiSkin->GetFont(eGuiSkinFont_Default)->mColor;
	cVector3f vSelectedCol = mpGuiSkin->GetAttribute(eGuiSkinAttribute_DefaultFontHighlightColor);
	cColor cSelectedCol = cColor(vSelectedCol.x, vSelectedCol.y, vSelectedCol.z, cUnselectedCol.a);

	if (gpBase->mpCustomStory)
	{
		if (gpBase->mpCustomStory->mbSupportsDifficultyLevels)
		{
			sDesc = "HardDifficultyDescriptionCS";
		}
		else
		{
			cSelectedCol = cColor(0.5f, 1.0f) * cSelectedCol;
			cUnselectedCol = cColor(0.5f, 1.0f) * cUnselectedCol;
			sDesc = "DifficultyDescriptionCS_Invalid";
		}
	}

	mpEasyModeButton->SetDefaultFontColor(cUnselectedCol);
	
	if (gpBase->mpCustomStory && !gpBase->mpCustomStory->mbSupportsDifficultyLevels)
		mpNormalModeButton->SetDefaultFontColor(mpGuiSkin->GetFont(eGuiSkinFont_Default)->mColor);
	else
		mpNormalModeButton->SetDefaultFontColor(cUnselectedCol);
	
	mpHardModeButton->SetDefaultFontColor(cSelectedCol);
	mpLDescription->SetText(kTranslate("MainMenu", sDesc));
	
	gpBase->SetDifficulty(eLuxDifficultyLevel_Hard);
	gpBase->mpSoundHandler->PlayUI(eLuxUISound_MenuPositive);

	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu_StartGame, PressHardMode);

//-----------------------------------------------------------------------
//-----------------------------------------------------------------------

bool cLuxMainMenu_StartGame::ClickedStartGamePopup(iWidget* apWidget, const cGuiMessageData& aData)
{
	bool bStartGame = aData.mlVal == 0 ? true : false;

	if (bStartGame)
	{
		//TDD
		if (!gpBase->mpCustomStory)
		{
			gpBase->SetCustomStory(NULL);
			gpBase->mpMainMenu->ExitMenu(eLuxMainMenuExit_StartGame);
			gpBase->mpMainMenu->SetWindowActive(eLuxMainMenuWindow_LastEnum);
		}
		//CS
		else
		{
			gpBase->StartCustomStory();
		}
	}
	else
	{
		mpGuiSet->SetFocusedWidget(mpStartButton);
	}

	gpBase->mpSoundHandler->PlayUI(bStartGame ? eLuxUISound_MenuPositive : eLuxUISound_MenuNegative);
	mpGuiSet->SetDrawFocus(!bStartGame);
	
	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu_StartGame, ClickedStartGamePopup);

//-----------------------------------------------------------------------

bool cLuxMainMenu_StartGame::PressStartGame(iWidget* apWidget, const cGuiMessageData& aData)
{
	mpGuiSet->SetDrawFocus(gpBase->mpInputHandler->IsGamepadPresent());

	tWString sDiffDescription;
	cGuiPopUpMessageBox* pPopUp;

	if (gpBase->GetDifficulty() == eLuxDifficultyLevel_None)
	{
		pPopUp = mpGuiSet->CreatePopUpMessageBox(_W(""), kTranslate("MainMenu", "No difficulty selected!"), kTranslate("MainMenu", "OK"), _W(""), NULL, NULL);
		pPopUp->GetGuiSet()->SetDrawFocus(mpGuiSet->GetDrawFocus());
		gpBase->mpSoundHandler->PlayUI(eLuxUISound_MenuNegative);
		return true;
	}
	else
	{
		switch (gpBase->GetDifficulty())
		{
			case eLuxDifficultyLevel_Easy:
				sDiffDescription = kTranslate("MainMenu", "Start a new easy game?");
				break;

			case eLuxDifficultyLevel_Hard:
				sDiffDescription = kTranslate("MainMenu", "Start a new hard game?");
				break;

			default:
				sDiffDescription = kTranslate("MainMenu", "Start a new game?");
				break;
		}
		gpBase->mpSoundHandler->PlayUI(eLuxUISound_MenuPositive);
	}

	if (gpBase->mpCustomStory)
	{
		sDiffDescription = kTranslate("MainMenu", "Start new custom story?");
	}

	pPopUp = mpGuiSet->CreatePopUpMessageBox(_W(""), sDiffDescription,
		kTranslate("MainMenu", "Yes"), kTranslate("MainMenu", "No"),
		this,
		kGuiCallback(ClickedStartGamePopup));
	
	pPopUp->GetGuiSet()->SetDrawFocus(mpGuiSet->GetDrawFocus());
	pPopUp->SetKillOnEscapeKey(false);

	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu_StartGame, PressStartGame);

//-----------------------------------------------------------------------
//-----------------------------------------------------------------------

bool cLuxMainMenu_StartGame::UIPressEasyMode(iWidget* apWidget, const cGuiMessageData& aData)
{
	switch (aData.mlVal)
	{
	case eUIButton_Primary:
		return false;

	case eUIButton_Secondary:
		return PressCancel(apWidget, aData);
	}

	return false;
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu_StartGame, UIPressEasyMode);

bool cLuxMainMenu_StartGame::UIPressNormalMode(iWidget* apWidget, const cGuiMessageData& aData)
{
	switch (aData.mlVal)
	{
	case eUIButton_Primary:
		return false;

	case eUIButton_Secondary:
		return PressCancel(apWidget, aData);
	}

	return false;

	return false;
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu_StartGame, UIPressNormalMode);

bool cLuxMainMenu_StartGame::UIPressHardmode(iWidget* apWidget, const cGuiMessageData& aData)
{
	switch (aData.mlVal)
	{
	case eUIButton_Primary:
		return false;

	case eUIButton_Secondary:
		return PressCancel(apWidget, aData);
	}

	return false;

	return false;
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu_StartGame, UIPressHardmode);

//-----------------------------------------------------------------------
//-----------------------------------------------------------------------

bool cLuxMainMenu_StartGame::UIPressCancel(iWidget* apWidget, const cGuiMessageData& aData)
{
	switch(aData.mlVal)
	{
	case eUIButton_Primary: return PressCancel(apWidget, aData);
	case eUIButton_Secondary: return PressCancel(apWidget, aData);
	}

	return false;
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu_StartGame, UIPressCancel);

bool cLuxMainMenu_StartGame::PressCancel(iWidget* apWidget, const cGuiMessageData& aData)
{
	gpBase->mpSoundHandler->PlayUI(eLuxUISound_MenuNegative);
	mpLDescription->SetText(kTranslate("MainMenu", "DifficultyDescription"));
	cColor fontCol = mpGuiSkin->GetFont(eGuiSkinFont_Default)->mColor;
	mpEasyModeButton->SetDefaultFontColor(fontCol);
	mpNormalModeButton->SetDefaultFontColor(fontCol);
	mpHardModeButton->SetDefaultFontColor(fontCol);
	gpBase->SetDifficulty(eLuxDifficultyLevel(0));
	ExitCallback(NULL, cGuiMessageData(0));
	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu_StartGame, PressCancel);

//-----------------------------------------------------------------------

bool cLuxMainMenu_StartGame::ExitCallback(iWidget* apWidget, const cGuiMessageData& aData)
{
	bool bOkPressed = aData.mlVal == 0 ? true : false;
	if (bOkPressed == false)
		return true;

	if (gpBase->mpCustomStory == NULL)
	{
		gpBase->mpMainMenu->SetWindowActive(eLuxMainMenuWindow_LastEnum);
	}
	else
	{
		gpBase->mpMainMenu->SetWindowActive(eLuxMainMenuWindow_CustomStory);
		this->SetActive(false);
	}

	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu_StartGame, ExitCallback);

//-----------------------------------------------------------------------

bool cLuxMainMenu_StartGame::UIPressStart(iWidget* apWidget, const cGuiMessageData& aData)
{
	switch (aData.mlVal)
	{
	case eUIButton_Primary:	return PressStartGame(apWidget, aData);
	case eUIButton_Secondary: return PressCancel(apWidget, aData);
	}

	return false;
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu_StartGame, UIPressStart);