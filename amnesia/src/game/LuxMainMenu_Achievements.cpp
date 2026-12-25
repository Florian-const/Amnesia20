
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

 //-----------------------------------------------------------------------

#include "LuxMainMenu_Achievements.h"
#include "LuxMapHandler.h"
#include "LuxSoundHandler.h"

 //-----------------------------------------------------------------------

 //////////////////////////////////////////////////////////////////////////
 // CONSTRUCTORS
 //////////////////////////////////////////////////////////////////////////

 //-----------------------------------------------------------------------

cLuxMainMenu_Achievements::cLuxMainMenu_Achievements(cGuiSet* apGuiSet, cGuiSkin* apGuiSkin) : iLuxMainMenuWindow(apGuiSet, apGuiSkin)
{
	mvWindowSize = cVector2f(600, 500);
	mvWindowSize.x *= apGuiSkin->GetScale();
	mvWindowSize.y *= apGuiSkin->GetScale();
	mpAHandler = NULL;
}

cLuxMainMenu_Achievements::~cLuxMainMenu_Achievements()
{
	gpBase->mpEngine->GetGui()->DestroyGfx(mpLockedIcon);
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// PUBLIC METHODS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

void cLuxMainMenu_Achievements::CreateGui()
{
	const float fScale = mpGuiSkin->GetScale();

	//////////////////////////
	//Window
	mpWindow = mpGuiSet->CreateWidgetWindow(eWidgetWindowButtonFlag_None, cVector3f(0, 0, 5), mvWindowSize, kTranslate("MainMenu", "Achievements"));
	mpWindow->SetLabelTextOffset(cVector2f(0, mpWindow->GetDefaultFontSize().y*0.75f));
	mpWindow->AddCallback(eGuiMessage_OnUpdate, this, kGuiCallback(WindowOnUpdate));

	float fBorderSize = 15 * fScale;
	cVector3f vPos = cVector3f(fBorderSize, (60 * fScale) + fBorderSize, 0.1f);

	//////////////////////////
	//Achievements list
	mpAchievementsListBox =
		mpGuiSet->CreateWidgetListBox(
			vPos + cVector3f(0, 0, 1),
			cVector2f((mvWindowSize.x - fBorderSize * 2), mvWindowSize.y * 0.5f),
			mpWindow);
	mpAchievementsListBox->AddCallback(eGuiMessage_SelectionChange, this, kGuiCallback(SelectItem));
	mpAchievementsListBox->AddCallback(eGuiMessage_GetUINavFocus, this, kGuiCallback(LockList));
	mpAchievementsListBox->SetDrawCheckBoxes(true);

	//////////////////////////
	//Cancel Button
	float fButtonHeight = 30 * fScale;
	float fButtonWidth = 80 * fScale;
	float fButtonSepp = 3 * fScale;

	vPos.x = mpWindow->GetSize().x - (fButtonWidth * 2) - fButtonSepp - (5 * fScale);
	vPos.x += fButtonWidth + fButtonSepp;
	vPos.y = mpWindow->GetSize().y - (25*fScale) - (10*fScale);
	cWidgetButton* pButton = mpGuiSet->CreateWidgetButton(vPos, cVector2f(fButtonWidth, fButtonHeight), kTranslate("Global", "Cancel"), mpWindow);
	pButton->AddCallback(eGuiMessage_UIButtonPress, this, kGuiCallback(UIPressCancel));
	pButton->AddCallback(eGuiMessage_ButtonPressed, this, kGuiCallback(PressCancel));
	pButton->SetGlobalUIInputListener(true);

	/////////////////////////////////////////////
	// Focus navigation
	mpAchievementsListBox->SetFocusNavigation(eUIArrow_Down, pButton);
	pButton->SetFocusNavigation(eUIArrow_Up, mpAchievementsListBox);

	//////////////////////////
	//Image
	vPos.y = mpAchievementsListBox->GetSize().y + mpAchievementsListBox->GetLocalPosition().y + fBorderSize;
	vPos.x = fBorderSize;
	float fImgSize = mpWindow->GetSize().y - vPos.y - fBorderSize;
	mpLockedIcon = mpGui->CreateGfxImage("achievements/locked.jpg", eGuiMaterial_Diffuse);
	mpAchievementIcon =
		mpGuiSet->CreateWidgetImage(
			"",
			vPos,
			cVector2f(fImgSize),
			eGuiMaterial_Alpha,
			false,
			mpWindow);

	//////////////////////////
	//Text-box name
	vPos.x += fImgSize + fBorderSize;
	vPos.y += fBorderSize * 0.33f;
	mvPosTextNameActive = vPos;

	vPos.x = fBorderSize;
	cVector2f vSize = {
		mpWindow->GetSize().x - (fBorderSize * 0.5f) - vPos.x,
		fBorderSize * 2
		};
	mpAchievementsName = mpGuiSet->CreateWidgetLabel(vPos, vSize, kTranslate("Achievements", "NoAchievementDesc_Name"), mpWindow);
	mpAchievementsName->SetDefaultFontType(mpGuiSkin->GetFont(eGuiSkinFont_WindowLabel)->mpFont);
	mpAchievementsName->SetDefaultFontColor(mpGuiSkin->GetFont(eGuiSkinFont_WindowLabel)->mColor);
	mpAchievementsName->SetDefaultFontSize(mpGuiSkin->GetFont(eGuiSkinFont_WindowLabel)->mvSize);
	mpAchievementsName->SetTextAlign(eFontAlign_Left);
	mpAchievementsName->SetClipActive(true);
	mpAchievementsName->SetDrawBackGround(false);

	//////////////////////////
	//Text-box description
	vPos.y += mpAchievementsName->GetSize().y + (3*fScale);
	mvPosTextDescActive = cVector3f(mvPosTextNameActive.x,vPos.y, vPos.z); 
	
	vSize.x -= pButton->GetSize().x *2;
	vSize.y = mpWindow->GetSize().y - fBorderSize - vPos.y - pButton->GetSize().y;
	mpAchievementsDesc = mpGuiSet->CreateWidgetLabel(vPos, vSize, kTranslate("Achievements", "NoAchievementDesc_Desc"), mpWindow);
	mpAchievementsDesc->SetWordWrap(true);
	mpAchievementsDesc->SetTextAlign(eFontAlign_Left);
	mpAchievementsDesc->SetClipActive(true);
	mpAchievementsDesc->SetScrollSpeedMul(4.0f);
	mpAchievementsDesc->SetDrawBackGround(false);
}

//-----------------------------------------------------------------------

void cLuxMainMenu_Achievements::ExitPressed()
{
	gpBase->mpMainMenu->SetWindowActive(eLuxMainMenuWindow_LastEnum);
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// PRIVATE METHODS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

void cLuxMainMenu_Achievements::OnSetActive(bool abX)
{
	if (abX)
	{
		mpAHandler = 
			gpBase->mpCustomStory ?
			gpBase->mpAchievementHandler_Local_CustomStories :
			gpBase->mpAchievementHandler_Local;

		PopulateAchievementsList();

		mpGuiSet->SetDefaultFocusNavWidget(mpAchievementsListBox);
		mpGuiSet->SetFocusedWidget(mpAchievementsListBox);

		mpAchievementsListBox->SetIsLocked(true);
	}
	else
	{
		ClearAchievementsList();
	}
}

//-----------------------------------------------------------------------

void cLuxMainMenu_Achievements::ResetElements()
{
	float fBorderSize = 15.0f * mpGuiSkin->GetScale();

	mpAchievementIcon->SetVisible(false);
	mpAchievementsDesc->SetText(kTranslate("Achievements", "NoAchievementDesc_Desc"));
	mpAchievementsDesc->SetPosition(cVector3f(fBorderSize, mvPosTextDescActive.y, mvPosTextDescActive.z));
	mpAchievementsName->SetText(kTranslate("Achievements", "NoAchievementDesc_Name"));
	mpAchievementsName->SetPosition(cVector3f(fBorderSize, mvPosTextNameActive.y, mvPosTextNameActive.z));
}

//-----------------------------------------------------------------------

void cLuxMainMenu_Achievements::PopulateAchievementsList()
{
	if (!mpAHandler) return;

	ClearAchievementsList();

	for (cLuxAchievement* pAchievement : mpAHandler->GetAchievementsVec())
	{
		if (!pAchievement) continue;

		tWString sName = kTranslate("Achievements", pAchievement->msName + "_Name");

		if (pAchievement->mbUnlocked && pAchievement->mbJustUnlocked)
			sName = _W(" * ") + sName;

		cWidgetItem* pItem = mpAchievementsListBox->AddItem(sName);
		pItem->SetUserData(pAchievement);
		pItem->SetUserValue(pAchievement->mbUnlocked ? 1 : 0);
	}
}

//-----------------------------------------------------------------------

void cLuxMainMenu_Achievements::ClearAchievementsList()
{
	for (int i = 0; i < mpAchievementsListBox->GetItemNum(); ++i)
	{
		cWidgetItem* pItem = mpAchievementsListBox->GetItem(i);
		pItem->SetUserData(NULL);
	}

	mpAchievementsListBox->ClearItems();
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// GUI CALLBACKS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

bool cLuxMainMenu_Achievements::SelectItem(iWidget* apWidget, const cGuiMessageData& aData)
{
	if (aData.mlVal < 0)
	{
		ResetElements();
		return true;
	}

	mpAchievementIcon->SetVisible(true);
	gpBase->mpSoundHandler->PlayUI(eLuxUISound_MenuPositive);

	cWidgetItem* pItem = mpAchievementsListBox->GetItem(mpAchievementsListBox->GetSelectedItem());
	if (!pItem) return true;

	cLuxAchievement* pAch = static_cast<cLuxAchievement*>(pItem->GetUserData());
	if (!pAch) return true;

	mpAchievementIcon->SetImage(pAch->mbUnlocked ? pAch->mpIcon : mpLockedIcon);
	mpAchievementsName->SetText(kTranslate("Achievements", pAch->msName + "_Name"));
	mpAchievementsName->SetPosition(mvPosTextNameActive);
	mpAchievementsDesc->SetText(kTranslate("Achievements", pAch->msName + "_Desc"));
	mpAchievementsDesc->SetPosition(mvPosTextDescActive);

	if (pAch->mbUnlocked && pAch->mbJustUnlocked)
	{
		pAch->mbJustUnlocked = false;
		pItem->SetText(kTranslate("Achievements", pAch->msName + "_Name"));

		// Save profile / achievement state here.
	}

	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu_Achievements, SelectItem);

bool cLuxMainMenu_Achievements::LockList(iWidget* apWidget, const cGuiMessageData& aData)
{
	mpAchievementsListBox->SetIsLocked(true);
	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu_Achievements, LockList);

bool cLuxMainMenu_Achievements::WindowOnUpdate(iWidget* apWidget, const cGuiMessageData& aData)
{
	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu_Achievements, WindowOnUpdate);

bool cLuxMainMenu_Achievements::PressCancel(iWidget* apWidget, const cGuiMessageData& aData)
{
	gpBase->mpSoundHandler->PlayUI(eLuxUISound_MenuNegative);
	ExitCallback(NULL, cGuiMessageData(0));
	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu_Achievements, PressCancel);

bool cLuxMainMenu_Achievements::UIPressCancel(iWidget* apWidget, const cGuiMessageData& aData)
{
	if (aData.mlVal == eUIButton_Secondary)
	{
		gpBase->mpSoundHandler->PlayUI(eLuxUISound_MenuNegative);
		ExitCallback(NULL, cGuiMessageData(0));
	}
	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu_Achievements, UIPressCancel);

bool cLuxMainMenu_Achievements::ExitCallback(iWidget* apWidget, const cGuiMessageData& aData)
{
	ClearAchievementsList();
	ResetElements();

	if (gpBase->mpCustomStory == NULL || 
		(gpBase->mpCustomStory && gpBase->mpMapHandler->MapIsLoaded() == true))
	{
		gpBase->mpMainMenu->SetWindowActive(eLuxMainMenuWindow_LastEnum);
	}
	else
	{

		gpBase->mpMainMenu->SetWindowActive(eLuxMainMenuWindow_CustomStory);
	}
	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu_Achievements, ExitCallback);