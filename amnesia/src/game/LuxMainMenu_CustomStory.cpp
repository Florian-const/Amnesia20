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

#include "LuxMainMenu_CustomStory.h"

#include "LuxInputHandler.h"
#include "LuxSaveHandler.h"
#include "LuxProgressLogHandler.h"
#include "LuxMainMenu_StartGame.h"
#include "LuxAchievementHandler_Local.h"
#include "LuxSoundHandler.h"

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// CONSTRUCTORS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

cLuxMainMenu_CustomStory::cLuxMainMenu_CustomStory(cGuiSet* apGuiSet, cGuiSkin* apGuiSkin) : iLuxMainMenuWindow(apGuiSet, apGuiSkin)
{
	mvWindowSize = cVector2f(600,440);
	mvWindowSize.x *= apGuiSkin->GetScale();
	mvWindowSize.y *= apGuiSkin->GetScale();
	mpStory = NULL;
}

//-----------------------------------------------------------------------

cLuxMainMenu_CustomStory::~cLuxMainMenu_CustomStory()
{
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// PUBLIC METHODS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

void cLuxMainMenu_CustomStory::CreateGui()
{
	const float fScale = mpGuiSkin->GetScale();

	//////////////////////////
	//Window
	mpWindow = mpGuiSet->CreateWidgetWindow(eWidgetWindowButtonFlag_None,cVector3f(0,0,5),mvWindowSize, _W(""));

	float fBorderSize = 15 * fScale;
	cVector3f vPos = cVector3f(fBorderSize, (60* fScale)+fBorderSize, 0.1f);

	mpIPicture = mpGuiSet->CreateWidgetImage("", cVector3f(6 * fScale,75 * fScale,0.05f), cVector2f(588,360)* fScale, eGuiMaterial_Alpha, false, mpWindow);
	mpIPicture->SetColorMul(cColor(1,0.65f));
	
	mpLAuthor = mpGuiSet->CreateWidgetLabel(vPos+cVector3f(50,-35,0)* fScale, 0, _W(" "), mpWindow);
	mpLAuthor->SetDefaultFontColor(mpGuiSkin->GetFont(eGuiSkinFont_WindowLabel)->mColor);
	cWidgetFrame* pFDescription = mpGuiSet->CreateWidgetFrame(vPos + cVector3f(0,10,0)* fScale, cVector2f(420, 345) * fScale, false, mpWindow, false, true);
	mpLDesc = mpGuiSet->CreateWidgetLabel(0, pFDescription->GetSize() - cVector2f(20, 10) * fScale, _W(""), pFDescription);
	mpLDesc->SetWordWrap(true);

	mvButtons.clear();

	tWStringVec vLabels;
	vLabels.push_back(kTranslate("MainMenu","Continue"));
	vLabels.push_back(kTranslate("CustomStory","Start"));
	vLabels.push_back(kTranslate("MainMenu","Load Game"));
	vLabels.push_back(kTranslate("MainMenu", "Achievements"));
	vLabels.push_back(kTranslate("Global","Cancel"));

	float fButtonHeight = 30.0f * fScale;
	float fButtonWidth = 0;
	cWidgetButton* pButton = mpGuiSet->CreateWidgetButton(0,cVector2f(fButtonWidth, fButtonHeight),_W(""), mpWindow);

	//////////////////////////////////////////////////////////////
	// Get longest label string and set button width accordingly
	for(int i=0;i<(int)vLabels.size();++i)
	{
		const tWString& sLabel = vLabels[i];
		float fLabelLength = pButton->GetDefaultFontType()->GetLength(pButton->GetDefaultFontSize(), 
																		sLabel.c_str());

		if(fButtonWidth < fLabelLength)
			fButtonWidth = fLabelLength;
	}
	
	//////////////////////////
	//Buttons
	fButtonWidth += 20.0f*fScale;
	float fButtonSepp = 3*fScale;

	bool bSaveGameExists = gpBase->mpSaveHandler->SaveFileExists();

	vPos.x = mpWindow->GetSize().x - fButtonWidth-fButtonSepp-(5*fScale);
	vPos.y = mpWindow->GetSize().y*0.5f - ((25 + 10)*fScale);

	//Continue
	pButton->SetPosition(vPos);
	pButton->SetSize(cVector2f(fButtonWidth, fButtonHeight));
	pButton->SetText(vLabels[0]);
	pButton->AddCallback(eGuiMessage_ButtonPressed,this, kGuiCallback(PressContinue));

	mvButtons.push_back(pButton);
	
	vPos.y += fButtonHeight + fButtonSepp*2;

	//Start
	pButton  = mpGuiSet->CreateWidgetButton(vPos,cVector2f(fButtonWidth,fButtonHeight),vLabels[1],mpWindow);
	pButton->AddCallback(eGuiMessage_ButtonPressed,this, kGuiCallback(PressStart));

	mvButtons.push_back(pButton);

	vPos.y += fButtonHeight + fButtonSepp*2;

	//Load game
	pButton  = mpGuiSet->CreateWidgetButton(vPos,cVector2f(fButtonWidth,fButtonHeight),vLabels[2],mpWindow);
	pButton->AddCallback(eGuiMessage_ButtonPressed,this, kGuiCallback(PressLoadGame));

	mvButtons.push_back(pButton);

	vPos.y += fButtonHeight + fButtonSepp*2;

	////Achievements
	//pButton = mpGuiSet->CreateWidgetButton(vPos, cVector2f(fButtonWidth, fButtonHeight), vLabels[3], mpWindow);
	//pButton->AddCallback(eGuiMessage_ButtonPressed, this, kGuiCallback(PressAchievements));
	//pButton->SetVisible(false);
	//pButton->SetEnabled(false);	//disable for now, enable when the story is set

	////mvButtons.push_back(pButton);

	//Back
	pButton  = mpGuiSet->CreateWidgetButton(vPos,cVector2f(fButtonWidth,fButtonHeight),vLabels[4],mpWindow);
	pButton->AddCallback(eGuiMessage_ButtonPressed,this, kGuiCallback(PressBack));
	pButton->AddCallback(eGuiMessage_UIButtonPress, this, kGuiCallback(UIPressBack));
	pButton->SetGlobalUIInputListener(true);

	mvButtons.push_back(pButton);
}

//-----------------------------------------------------------------------

void cLuxMainMenu_CustomStory::SetCurrentStory(cLuxCustomStorySettings* apStory)
{
	if(mpStory==apStory)
		return;

	if(apStory==NULL)
	{
		gpBase->SetCustomStory(NULL);
		return;
	}

	mpStory = apStory;
	mpStory->SetActive();

	tWString sBy = kTranslate("CustomStory", "By");
	tWString sName, sAuthor, sDescription;

	// Retrieve story name
	sName = mpStory->msName;
	if(sName==_W(""))
		sName = kTranslate("CustomStory", "NoName");

	// Retrieve author name
	sAuthor = mpStory->msAuthor;
	if(sAuthor==_W(""))
        sAuthor = kTranslate("CustomStory", "NoAuthor");

	// Retrieve description
	sDescription = kTranslate("CustomStoryMain", "Description");
	if(sDescription==_W(""))
		sDescription = kTranslate("CustomStory", "NoDescription");

	// Create picture
	cGuiGfxElement* pGfx = mpIPicture->GetImage();
	if (pGfx)
	{
		mpGui->DestroyGfx(pGfx);
		pGfx = NULL;
	}

	if (mpStory->msImgFile != "")
	{
		iTexture* pTex = gpBase->mpEngine->GetResources()->GetTextureManager()->Create2D(
			mpStory->msImgFile, false, eTextureType_Rect);

		if (pTex)
			pGfx = mpGui->CreateGfxTexture(pTex, true, eGuiMaterial_Alpha);
	}

	mpIPicture->SetImage(pGfx);
		

	mpWindow->SetText(sName);
	mpLAuthor->SetText(sBy + _W(" ") + sAuthor);
	mpLDesc->SetText(sDescription);

	////////////////////////////////////////////////////
	// Set up buttons (positioning and visibility)
	if(mvButtons.empty())
		return;

	float fButtonSep = 3.0f;
	bool bSaveFileExists = gpBase->mpSaveHandler->SaveFileExists();
	tBoolVec vButtonAffectedBySave;
	// Continue button
	vButtonAffectedBySave.push_back(true);
	// Start button
	vButtonAffectedBySave.push_back(false);
	// Load game button
	vButtonAffectedBySave.push_back(true);
	//// Achiv button
	//vButtonAffectedBySave.push_back(false);
	// Cancel button
	vButtonAffectedBySave.push_back(false);



	cVector3f vButtonPos = mvButtons[0]->GetLocalPosition();
	for(int i=0;i<(int)mvButtons.size();++i)
	{
        cWidgetButton* pButton = mvButtons[i];

		// If button is not affected by the presence of save files or there are save files, the button will be active
		bool bButtonActive = (vButtonAffectedBySave[i]==false || bSaveFileExists);

		////Achievement Button
		//if (i == 3)
		//{
		//	bButtonActive =
		//		gpBase->mpAchievementHandler_Local_CustomStories->GetAchievementsVec().size() > 0 &&
		//		mpStory->mbCSFullConversion == false;
		//}

		pButton->SetEnabled(bButtonActive);
		pButton->SetVisible(bButtonActive);

		if(bButtonActive==false)
			continue;

		pButton->SetPosition(vButtonPos);

		vButtonPos.y += pButton->GetSize().y + fButtonSep*2;
	}
}


//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// PRIVATE METHODS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

void cLuxMainMenu_CustomStory::OnSetActive(bool abX)
{
	if (!abX)
		return;

	std::vector<iWidget*> vNavButtons;

	for (iWidget* pWidget : mvButtons)
	{
		if (!pWidget) continue;
		if (!pWidget->IsVisible()) continue;
		if (!pWidget->IsEnabled()) continue;

		vNavButtons.push_back(pWidget);
	}

	for (size_t i = 0; i < vNavButtons.size(); ++i)
	{
		iWidget* pWidget = vNavButtons[i];

		pWidget->SetFocusNavigation(eUIArrow_Up,
			i > 0 ? vNavButtons[i - 1] : NULL);

		pWidget->SetFocusNavigation(eUIArrow_Down,
			i + 1 < vNavButtons.size() ? vNavButtons[i + 1] : NULL);
	}

	if (!vNavButtons.empty())
	{
		mpGuiSet->SetDefaultFocusNavWidget(vNavButtons.front());
		mpGuiSet->SetFocusedWidget(vNavButtons.front());
	}
}

//-----------------------------------------------------------------------

bool cLuxMainMenu_CustomStory::PressContinue(iWidget* apWidget, const cGuiMessageData& aData)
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

	gpBase->mpSoundHandler->PlayUI(eLuxUISound_MenuPositive);

	return true; 
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu_CustomStory, PressContinue);

//-----------------------------------------------------------------------

bool cLuxMainMenu_CustomStory::PressStart(iWidget* apWidget, const cGuiMessageData& aData)
{
	//////////////////////////////////////////////////////
	//Custom Story
	if(gpBase->mpCustomStory->mbCSFullConversion == false)
	{
		//Create save folder if not already present
		tWString sProfileCustomSaveFolder = gpBase->msMainProfileSavePath + _W("custom");
		if (cPlatform::FolderExists(sProfileCustomSaveFolder) == false)
		{
			cPlatform::CreateFolder(sProfileCustomSaveFolder);
		}
		else
		{
			if (cPlatform::FolderExists(gpBase->msProfileSavePath) == false)
			{
				cPlatform::CreateFolder(gpBase->msProfileSavePath);
			}
		}

		gpBase->mpMainMenu->SetWindowActive(eLuxMainMenuWindow_StartGame);
	}
	//////////////////////////////////////////////////////
	//Full Conversion
	else
	{
		gpBase->Relaunch(gpBase->mpCustomStory->msInitCfgFile);
	}

	gpBase->mpSoundHandler->PlayUI(eLuxUISound_MenuPositive);

	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu_CustomStory, PressStart);

//-----------------------------------------------------------------------

bool cLuxMainMenu_CustomStory::PressLoadGame(iWidget* apWidget, const cGuiMessageData& aData)
{
	gpBase->mpMainMenu->SetWindowActive(eLuxMainMenuWindow_LoadGame);
	gpBase->mpSoundHandler->PlayUI(eLuxUISound_MenuPositive);
	return true; 
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu_CustomStory, PressLoadGame);

//-----------------------------------------------------------------------

bool cLuxMainMenu_CustomStory::PressBack(iWidget* apWidget, const cGuiMessageData& aData)
{
	SetCurrentStory(NULL);
	gpBase->mpMainMenu->SetWindowActive(eLuxMainMenuWindow_CustomStoryList);
	gpBase->mpSoundHandler->PlayUI(eLuxUISound_MenuNegative);
	return true; 
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu_CustomStory, PressBack);

//-----------------------------------------------------------------------

bool cLuxMainMenu_CustomStory::UIPressBack(iWidget* apWidget, const cGuiMessageData& aData)
{
	if (aData.mlVal == eUIButton_Secondary)
	{
		SetCurrentStory(NULL);
		gpBase->mpMainMenu->SetWindowActive(eLuxMainMenuWindow_CustomStoryList);
		gpBase->mpSoundHandler->PlayUI(eLuxUISound_MenuNegative);
		return true;
	}
	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu_CustomStory, UIPressBack);

//-----------------------------------------------------------------------

bool cLuxMainMenu_CustomStory::PressAchievements(iWidget* apWidget, const cGuiMessageData& aData)
{
	gpBase->mpMainMenu->SetWindowActive(eLuxMainmenuWindow_Achievements);
	gpBase->mpSoundHandler->PlayUI(eLuxUISound_MenuPositive);
	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu_CustomStory, PressAchievements);

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// CONSTRUCTORS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

cLuxMainMenu_CustomStoryList::cLuxMainMenu_CustomStoryList(cGuiSet *apGuiSet, cGuiSkin *apGuiSkin, cLuxMainMenu_CustomStory* apWindow) : iLuxMainMenuWindow(apGuiSet, apGuiSkin)
{
	mvWindowSize = cVector2f(600,500);
	mvWindowSize.x *= apGuiSkin->GetScale();
	mvWindowSize.y *= apGuiSkin->GetScale();

	mpStoryWindow = apWindow;
}

//-----------------------------------------------------------------------

cLuxMainMenu_CustomStoryList::~cLuxMainMenu_CustomStoryList()
{
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// PUBLIC METHODS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

void cLuxMainMenu_CustomStoryList::CreateGui()
{
	const float fScale = mpGuiSkin->GetScale();

	//////////////////////////
	//Window
	mpWindow = mpGuiSet->CreateWidgetWindow(eWidgetWindowButtonFlag_None,cVector3f(0,0,5),mvWindowSize,kTranslate("MainMenu","Custom Map"));
	mpWindow->SetLabelTextOffset(cVector2f(0, mpWindow->GetDefaultFontSize().y * 0.75f));
	mpWindow->AddCallback(eGuiMessage_OnUpdate, this, kGuiCallback(WindowOnUpdate));

	float fBorderSize = 15* fScale;
	cVector3f vPos = cVector3f(fBorderSize, (60* fScale)+fBorderSize, 0.1f);

	//////////////////////////
	//Custom story list
	mpLBStories = mpGuiSet->CreateWidgetListBox(vPos+cVector3f(0,0,1), cVector2f((mvWindowSize.x-fBorderSize*2),(300* fScale)), mpWindow);
	mpLBStories->AddCallback(eGuiMessage_SelectionChange, this, kGuiCallback(SelectStory));
	mpLBStories->AddCallback(eGuiMessage_SelectionDoubleClick, this, kGuiCallback(PressOK));
	mpLBStories->AddCallback(eGuiMessage_GetUINavFocus, this, kGuiCallback(LockList));
	mpLBStories->AddCallback(eGuiMessage_CheckChange, this, kGuiCallback(StorySelectionClickChange));

	//////////////////////////
	//Buttons
	float fButtonHeight = 30.0f * fScale;
	float fButtonWidth = 80*fScale;
	float fButtonSepp = 3*fScale;

	vPos.x = mpWindow->GetSize().x - (fButtonWidth*2) - fButtonSepp - (5*fScale);
	vPos.y = mpWindow->GetSize().y - ((25 + 10)*fScale);

	//Start
	mpBOK = mpGuiSet->CreateWidgetButton(vPos,cVector2f(fButtonWidth, fButtonHeight), kTranslate("Global", "OK"), mpWindow);
	mpBOK->AddCallback(eGuiMessage_ButtonPressed, this, kGuiCallback(PressOK));

	//Cancel
	vPos.x += fButtonWidth + fButtonSepp;
	cWidgetButton* pCancelButton = mpGuiSet->CreateWidgetButton(vPos, cVector2f(fButtonWidth, fButtonHeight),kTranslate("Global","Cancel"),mpWindow);
	pCancelButton->AddCallback(eGuiMessage_ButtonPressed,this, kGuiCallback(PressCancel));
	pCancelButton->AddCallback(eGuiMessage_UIButtonPress, this, kGuiCallback(UIPressCancel));
	pCancelButton->SetGlobalUIInputListener(true);

	//////////////////////////
	//Focus Navigation
	mpLBStories->SetFocusNavigation(eUIArrow_Down, mpBOK);
	mpBOK->SetFocusNavigation(eUIArrow_Up,			mpLBStories);
	mpBOK->SetFocusNavigation(eUIArrow_Right,		pCancelButton);
	pCancelButton->SetFocusNavigation(eUIArrow_Left, mpBOK);

	//////////////////////////
	//Text-box
	vPos.y = mpLBStories->GetSize().y + mpLBStories->GetLocalPosition().y + fBorderSize;
	vPos.x = fBorderSize;
	cVector2f vSize =
		cVector2f(
			mpWindow->GetSize().x - (fButtonWidth * 2) - (fBorderSize * 2),
			mpWindow->GetSize().y - vPos.y );
	mpTBStories = mpGuiSet->CreateWidgetLabel(vPos, vSize, kTranslate("MainMenu", "WorkShopMods"), mpWindow);
	
	cColor labelCol = mpGuiSkin->GetFont(eGuiSkinFont_Default)->mColor;
	labelCol.a *= (2.0f/3.0f);
	mpTBStories->SetDefaultFontColor(labelCol);
	
	cVector2f vFontSize = mpGuiSkin->GetFont(eGuiSkinFont_Default)->mvSize;
	vFontSize *= (3.0f/4.0f);
	mpTBStories->SetDefaultFontSize(vFontSize);

	mpTBStories->SetWordWrap(true);
	mpTBStories->SetTextAlign(eFontAlign_Left);
	mpTBStories->SetClipActive(true);
	mpTBStories->SetScrollSpeedMul(4.0f);
	mpTBStories->SetDrawBackGround(false);
}

//-----------------------------------------------------------------------


void cLuxMainMenu_CustomStoryList::ExitPressed()
{
	if(mpGuiSet->PopUpIsActive()) return;

	gpBase->mpMainMenu->SetWindowActive(eLuxMainMenuWindow_LastEnum);
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// PRIVATE METHODS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

void cLuxMainMenu_CustomStoryList::OnSetActive(bool abX)
{
	if (abX)
	{
		PopulateStoryList();

		mpGuiSet->SetDefaultFocusNavWidget(mpLBStories);
		mpGuiSet->SetFocusedWidget(mpLBStories);

		mpLBStories->SetIsLocked(true);
	}
	else
	{
		ClearStoryList();
	};
}

//-----------------------------------------------------------------------

void cLuxMainMenu_CustomStoryList::PopulateStoryList()
{
	/////////////////////////////////////////////////
	// Clear list
	ClearStoryList();

	for (int i = 0; i < eLuxCustomStoriesScope_LastEnum; ++i)
	{
		for (const tString& sStoryDir : gpBase->msCustomStoryPath[i])
		{
			if (sStoryDir.empty()) continue;

			tWString sPath = cString::AddSlashAtEndW(i == eLuxCustomStoriesScope_Workshop ? cString::UTF8ToWChar(sStoryDir) : cString::To16Char(sStoryDir));

			tWStringList lstStoryDirs;
			cPlatform::FindFoldersInDir(lstStoryDirs, sPath, false);

			//////////////////////////////////////////////////////////////////////
			// Try to create a story using every dir under the custom story dir
			// the CreateFromPath method will take care of checking it is a valid entry
			tWStringListIt it = lstStoryDirs.begin();
			for(;it!=lstStoryDirs.end();++it)
			{
				const tWString& sStoryPath = sPath + *it;
				cLuxCustomStorySettings* pStory = hplNew(cLuxCustomStorySettings,());

				if(pStory->CreateFromPath(sStoryPath))
				{
					tWString sScope =
						i == eLuxCustomStoriesScope_Workshop ? 
						_W("Steam") : 
						_W("non-Steam");
					tWString sType =
						pStory->mbCSFullConversion == false ? 
						_W("Custom Story") : 
						_W("Full Conversion");
					tWString sSufx = _W(" | ") + sScope + _W(" ") + sType;
					tWString sName = pStory->msName + sSufx;

					cWidgetItem* pItem = mpLBStories->AddItem(sName);
					pItem->SetUserData(pStory);
				}
				else
					hplDelete(pStory);
			}
		}
	}
}

//-----------------------------------------------------------------------

void cLuxMainMenu_CustomStoryList::ClearStoryList()
{
	for(int i=0;i<mpLBStories->GetItemNum();++i)
	{
		cWidgetItem* pItem = mpLBStories->GetItem(i);

		cLuxCustomStorySettings* pStory = (cLuxCustomStorySettings*)pItem->GetUserData();
		hplDelete(pStory);
	}

	mpLBStories->ClearItems();
}

//-----------------------------------------------------------------------

void cLuxMainMenu_CustomStoryList::LoadStory(int alIdx)
{
	/*cWidgetItem* pItem = mpLBStories->GetItem(alIdx);
	if(pItem==NULL)
		return;

	gpBase->mpInputHandler->ChangeState(eLuxInputState_Game);

	gpBase->mpEngine->GetUpdater()->SetContainer("Default");
	gpBase->mpEngine->GetUpdater()->BroadcastMessageToAll(eUpdateableMessage_Reset);

	gpBase->mpProgressLogHandler->CreateAndResetLogFile();

	ExitCallback(NULL, cGuiMessageData(0));

	gpBase->StartGame("", "", "");
	*/
}

//-----------------------------------------------------------------------

bool cLuxMainMenu_CustomStoryList::WindowOnUpdate(iWidget* apWidget, const cGuiMessageData& aData)
{
	return true; 
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu_CustomStoryList, WindowOnUpdate);

//-----------------------------------------------------------------------

bool cLuxMainMenu_CustomStoryList::SelectStory(iWidget* apWidget, const cGuiMessageData& aData)
{
	if (aData.mlVal >= 0)
		gpBase->mpSoundHandler->PlayUI(eLuxUISound_MenuPositive);

	return true; 
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu_CustomStoryList, SelectStory);

//-----------------------------------------------------------------------

bool cLuxMainMenu_CustomStoryList::PressOK(iWidget* apWidget, const cGuiMessageData& aData)
{
	/////////////////////////////////////////////////////////////
	// Check if the list has a valid selection, and warn if not
	if(mpLBStories->GetSelectedItem()<0)
	{
		mpGuiSet->CreatePopUpMessageBox(kTranslate("Global", "Warning"), 
										kTranslate("CustomStory", "NoValidStory"), 
										kTranslate("Global","OK"), _W(""), 
										NULL, NULL);
	}
	else
	{
		cWidgetItem* pItem = mpLBStories->GetItem(mpLBStories->GetSelectedItem());
		cLuxCustomStorySettings* pStory = (cLuxCustomStorySettings*)pItem->GetUserData();
		mpStoryWindow->SetCurrentStory(pStory);

		gpBase->mpMainMenu->SetWindowActive(eLuxMainMenuWindow_CustomStory);
	}

	gpBase->mpSoundHandler->PlayUI(eLuxUISound_MenuPositive);

	return true; 
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu_CustomStoryList, PressOK);

//-----------------------------------------------------------------------

bool cLuxMainMenu_CustomStoryList::PressCancel(iWidget* apWidget, const cGuiMessageData& aData)
{
	gpBase->mpSoundHandler->PlayUI(eLuxUISound_MenuNegative);
	ExitCallback(NULL, cGuiMessageData(0));
	return true; 
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu_CustomStoryList, PressCancel);

//-----------------------------------------------------------------------

bool cLuxMainMenu_CustomStoryList::UIPressCancel(iWidget* apWidget, const cGuiMessageData& aData)
{
	if (aData.mlVal == eUIButton_Secondary)
	{
		gpBase->mpSoundHandler->PlayUI(eLuxUISound_MenuNegative);
		ExitCallback(NULL, cGuiMessageData(0));
	}
	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu_CustomStoryList, UIPressCancel);

//-----------------------------------------------------------------------

bool cLuxMainMenu_CustomStoryList::LockList(iWidget* apWidget, const cGuiMessageData& aData)
{
	mpLBStories->SetIsLocked(true);
	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu_CustomStoryList, LockList);

//-----------------------------------------------------------------------

bool cLuxMainMenu_CustomStoryList::StorySelectionClickChange(iWidget* apWidget, const cGuiMessageData& aData)
{
	mpGuiSet->SetFocusedWidget(mpBOK);
	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu_CustomStoryList, StorySelectionClickChange);

//-----------------------------------------------------------------------

bool cLuxMainMenu_CustomStoryList::LoadStoryCallback(iWidget* apWidget, const cGuiMessageData& aData)
{
	bool bOkPressed = aData.mlVal==0? true : false;
	if(bOkPressed==false)
		return true;

	LoadStory(mpLBStories->GetSelectedItem());

	return true; 
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu_CustomStoryList, LoadStoryCallback);

//-----------------------------------------------------------------------

bool cLuxMainMenu_CustomStoryList::ExitCallback(iWidget* apWidget, const cGuiMessageData& aData)
{
	bool bOkPressed = aData.mlVal==0? true : false;
	if(bOkPressed==false)
	{
		gpBase->SetCustomStory(NULL);
		return true;
	}

	gpBase->mpMainMenu->SetWindowActive(eLuxMainMenuWindow_LastEnum);

	return true; 
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu_CustomStoryList, ExitCallback);

//-----------------------------------------------------------------------
