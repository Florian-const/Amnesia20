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

#include "EditorWindowSelect.h"
#include "EditorEditModeSelect.h"
#include "EditorWorld.h"
#include "EntityWrapper.h"

//---------------------------------------------------------------------------

/////////////////////////////////////////////////////////////////////////////
// CONSTRUCTORS
/////////////////////////////////////////////////////////////////////////////

//---------------------------------------------------------------------------

cEditorWindowSelect::cEditorWindowSelect(cEditorEditModeSelect* apEditMode) : iEditModeWindow(apEditMode)
{
	mToolMode = eSelectToolMode_Translate;
	mvScreenSize = mpEditor->GetEngine()->GetGraphics()->GetLowLevel()->GetScreenSizeFloat();
}

//---------------------------------------------------------------------------

/////////////////////////////////////////////////////////////////////////////
// PUBLIC METHODS
/////////////////////////////////////////////////////////////////////////////

//---------------------------------------------------------------------------



//---------------------------------------------------------------------------

void cEditorWindowSelect::SetSelectableTools(bool abTranslate, bool abRotate, bool abScale)
{
	mvButtons[0]->SetEnabled(abTranslate);
	mvButtons[1]->SetEnabled(abRotate);
	mvButtons[2]->SetEnabled(abScale);
	
	eSelectToolMode oldMode = mToolMode;
	if(mToolMode==eSelectToolMode_LastEnum)
		mToolMode = eSelectToolMode_Translate;

	if(abRotate==false)
	{
		if(mToolMode==eSelectToolMode_Rotate)
			mToolMode = eSelectToolMode_Translate;
	}
	if(abScale==false)
	{
		if(mToolMode==eSelectToolMode_Scale)
			mToolMode = eSelectToolMode_Translate;
	}
	if(abTranslate==false)
		if(mToolMode==eSelectToolMode_Translate)
			mToolMode = eSelectToolMode_LastEnum;
	
	((cEditorEditModeSelect*)mpEditMode)->SetSelectToolMode(mToolMode);
	
	UpdateButtonHighLight();
}

//---------------------------------------------------------------------------

void cEditorWindowSelect::AddFilter(eEditorEntityType aType)
{
	////////////////////////////////////////////////
	// First check if the filter is already added
	std::list<cWidgetButton*>::iterator it = mlstBFilters.begin();
	for(;it!=mlstBFilters.end();++it)
	{
		cWidgetButton* pButton = *it;
		if(pButton->GetUserValue()==aType)
			return;
	}

	// Then add the button if the given type exists in the editor
	iEntityWrapperType* pType = mpEditor->GetEditorWorld()->GetEntityTypeByID(aType);
	if(pType==NULL)
		return;

	float fButtonSize = 25;
	fButtonSize *= mpEditor->GetUserInterfaceScale();

	const tWString& sTypeName = pType->GetName();
	cWidgetButton* pButton = mpSet->CreateWidgetButton(0, cVector2f(fButtonSize), cString::SubW(sTypeName,0,2), mpObjectTypeGroup, true);
	pButton->SetUserValue(aType);
	pButton->SetToolTipEnabled(true);
	pButton->SetToolTip(sTypeName);
	pButton->AddCallback(eGuiMessage_ButtonPressed, this, kGuiCallback(FilterButtonPressed));
	mlstBFilters.push_back(pButton);

	UpdateFilterButtons();
}

//---------------------------------------------------------------------------

/////////////////////////////////////////////////////////////////////////////
// PROTECTED METHODS
/////////////////////////////////////////////////////////////////////////////

//---------------------------------------------------------------------------

void cEditorWindowSelect::UpdateButtonHighLight()
{
	cColor normalColor = cColor(0,1);
	cColor highlightColor = cColor(1,0,0,1.0f);

	for(int i=eSelectToolMode_Translate;i<3;++i)
	{
		bool bPressed = (i==(int)mToolMode);
		mvButtons[i]->SetPressed(bPressed, false);
	}
}

//---------------------------------------------------------------------------

void cEditorWindowSelect::UpdateFilterButtons()
{
	////////////////////////////////////////////////
	// Position filter buttons according to the order they were added
	const float fPadding = mpEditor->GetUserInterfacePadding();
	cVector3f vPos;
	vPos.x = fPadding;
	vPos.y = fPadding + mpCBSelectAll->GetSize().y + fPadding;
	vPos.z = 0.1f;

	std::list<cWidgetButton*>::iterator it = mlstBFilters.begin();

	for(;it!=mlstBFilters.end();++it)
	{
		cWidgetButton* pB = *it;
		if(pB==NULL) continue;

		pB->SetPosition(vPos);

		float fButtonWidth = pB->GetSize().x;
		if(vPos.x+fButtonWidth + (fPadding*2) < mpObjectTypeGroup->GetSize().x)
		{
            vPos.x += pB->GetSize().x + (fPadding*0.5f);
		}
		else
		{
			vPos.x = fPadding;
			vPos.y += pB->GetSize().y + (fPadding * 0.5f);
		}
	}
}

//---------------------------------------------------------------------------

bool cEditorWindowSelect::TypeChange(iWidget* apWidget, const cGuiMessageData& aData)
{
	return true;
}
kGuiCallbackDeclaredFuncEnd(cEditorWindowSelect, TypeChange);

//---------------------------------------------------------------------------

bool cEditorWindowSelect::ButtonPressed(iWidget* apWidget, const cGuiMessageData& aData)
{
	if(apWidget==mvButtons[0])
	{
		mToolMode = eSelectToolMode_Translate;
	}
	else if(apWidget==mvButtons[1])
	{
		mToolMode = eSelectToolMode_Rotate;
	}
	else if(apWidget==mvButtons[2])
	{
		mToolMode = eSelectToolMode_Scale;
	}

	UpdateButtonHighLight();

	((cEditorEditModeSelect*)mpEditMode)->SetSelectToolMode(mToolMode);
	return true;
}
kGuiCallbackDeclaredFuncEnd(cEditorWindowSelect, ButtonPressed);

//---------------------------------------------------------------------------

bool cEditorWindowSelect::FilterButtonPressed(iWidget* apWidget, const cGuiMessageData& aData)
{
	cEditorEditModeSelect* pEditMode = (cEditorEditModeSelect*)mpEditMode;
	cUIPickFilter* pFilter = pEditMode->GetFilter();
	
	// TAB cycle shortcut
	if (apWidget == mpObjectTypeGroup)
	{
		if (mpCBSelectAll->IsChecked())
		{
			mpCBSelectAll->SetChecked(false);
			mpCBSelectMultipleTypes->SetChecked(true);

			pFilter->SetAllPass(false);
		}
		//else if (mpCBSelectMultipleTypes->IsChecked())
		//{
		//	// MultiSelect -> Nothing
		//	mpCBSelectAll->SetChecked(false);
		//	mpCBSelectMultipleTypes->SetChecked(false);

		//	pFilter->SetAllPass(false);

		//	std::list<cWidgetButton*>::iterator it = mlstBFilters.begin();
		//	for (; it != mlstBFilters.end(); ++it)
		//	{
		//		cWidgetButton* pButton = *it;
		//		int type = pButton->GetUserValue();

		//		pButton->SetPressed(false);
		//		pFilter->SetTypeFilter(type, false);
		//	}
		//}
		else
		{
			mpCBSelectAll->SetChecked(true);
			mpCBSelectMultipleTypes->SetChecked(false);

			pFilter->SetAllPass(true);
		}

		mpEditor->SetLayoutNeedsUpdate(true);
		return true;
	}
	else if (apWidget == mpCBSelectAll)
	{
		bool bChecked = mpCBSelectAll->IsChecked();

		pFilter->SetAllPass(bChecked);

		if (bChecked)
			mpCBSelectMultipleTypes->SetChecked(false);
	}
	else if (apWidget == mpCBSelectMultipleTypes)
	{
		if (mpCBSelectMultipleTypes->IsChecked())
		{
			mpCBSelectAll->SetChecked(false);
			pFilter->SetAllPass(false);
		}
	}
	else
	{
		std::list<cWidgetButton*>::iterator it = mlstBFilters.begin();
		for (; it != mlstBFilters.end(); ++it)
		{
			cWidgetButton* pButton = *it;
			int type = pButton->GetUserValue();

			bool bFilterSet = false;

			if (mpCBSelectMultipleTypes->IsChecked())
			{
				if (apWidget == pButton)
					pFilter->SetTypeFilter(type, pButton->IsPressed());
			}
			else
			{
				if (apWidget == pButton)
					bFilterSet = true;
				else
					bFilterSet = false;

				pFilter->SetTypeFilter(type, bFilterSet);
			}
		}
	}

	mpEditor->SetLayoutNeedsUpdate(true);

	return true;
}
kGuiCallbackDeclaredFuncEnd(cEditorWindowSelect, FilterButtonPressed);

//---------------------------------------------------------------------------

void cEditorWindowSelect::OnInitLayout()
{	
	const float fPadding = mpEditor->GetUserInterfacePadding();
	const float fTranslateButtonsSize = 30 * mpEditor->GetUserInterfaceScale();
	const float fTranslateButtonPadding = fPadding / 2;

	////////////////////
	// Background Frame
	const float fBackgroundFrameSizeX = mvScreenSize.x - (mpEditor->GetLayoutVec2f(eLayoutVec2_ViewportAreaSize).x + mpEditor->GetLayoutVec3f(eLayoutVec3_ViewportAreaPos).x);
	const float fBackgroundFrameSizeY = (fPadding * 2) + (fTranslateButtonPadding * 2) + (fTranslateButtonsSize * 3);

	mpBGFrame->SetSize(cVector2f(fBackgroundFrameSizeX, fBackgroundFrameSizeY));
	mpBGFrame->SetClipActive(false);

	////////////////////
	// Object type group
	cVector2f vGroupSize;
	vGroupSize.x = fBackgroundFrameSizeX - (fPadding * 2) - fTranslateButtonPadding - fTranslateButtonsSize;
	vGroupSize.y = (fTranslateButtonsSize * 3) + (fTranslateButtonPadding * 2);
	
	mpObjectTypeGroup = mpSet->CreateWidgetGroup(cVector3f(fPadding, fPadding, 0.1f), vGroupSize, _W("Select Object Type"), mpBGFrame);

	////////////////////
	// Select All Checkbox
	cVector3f vPos = cVector3f(fPadding);
	vPos.z = 0.1f;

	const float fFontY = mpSkin->GetFont(eGuiSkinFont_Default)->mvSize.y;
	
	mpCBSelectAll = mpSet->CreateWidgetCheckBox(vPos, -1, _W("All"), mpObjectTypeGroup);
	mpCBSelectAll->GetCheckBoxGraphic(0, 0)->SetActiveSize(fFontY);
	mpCBSelectAll->GetCheckBoxGraphic(0, 1)->SetActiveSize(fFontY);
	mpCBSelectAll->GetCheckBoxGraphic(1, 0)->SetActiveSize(fFontY); 
	mpCBSelectAll->GetCheckBoxGraphic(1, 1)->SetActiveSize(fFontY); 
	mpCBSelectAll->AddCallback(eGuiMessage_CheckChange, this, kGuiCallback(FilterButtonPressed));
	mpCBSelectAll->SetToolTip(_W("Select every object type (TAB)"));

	vPos.x += mpCBSelectAll->GetSize().x + fPadding;

	////////////////////
	// Multiselect
	mpCBSelectMultipleTypes = mpSet->CreateWidgetCheckBox(vPos, -1, _W("MultiSelect"), mpObjectTypeGroup);
	mpCBSelectMultipleTypes->GetCheckBoxGraphic(0, 0)->SetActiveSize(fFontY);
	mpCBSelectMultipleTypes->GetCheckBoxGraphic(0, 1)->SetActiveSize(fFontY);
	mpCBSelectMultipleTypes->GetCheckBoxGraphic(1, 0)->SetActiveSize(fFontY);
	mpCBSelectMultipleTypes->GetCheckBoxGraphic(1, 1)->SetActiveSize(fFontY);
	mpCBSelectMultipleTypes->AddCallback(eGuiMessage_CheckChange, this, kGuiCallback(FilterButtonPressed));
	mpCBSelectMultipleTypes->SetToolTip(_W("Select only chosen object types (TAB)"));

	mpObjectTypeGroup->AddCallback(eGuiMessage_KeyPress, this, kGuiCallback(FilterButtonPressed));
	mpSet->AddGlobalShortcut(0, eKey_Tab, mpObjectTypeGroup, eGuiMessage_KeyPress, false, false);

	////////////////////
	// Translation Buttons
	tString sButtonText[] = { "Translate", "Rotate", "Scale" };
	tWString sShortcutText[] = { _W(" (Q)"), _W(" (W)"), _W(" (E)") };
	eKey vButtonKey[] = { eKey_Q, eKey_W, eKey_E };

	vPos.x = fPadding + vGroupSize.x + fTranslateButtonPadding;
	vPos.y = fPadding;

	for(int i=0;i<3;++i)
	{
		bool bInv;
		cGuiGfxElement* pGfx = mpSet->GetGui()->CreateSkinSpecificGfx("/editmode_select_" + cString::ToLowerCase(sButtonText[i]) + ".tga", mpEditor->GetSkinGuiFolder(), eGuiMaterial_Alpha, bInv);

		cWidgetButton* pButton = mpSet->CreateWidgetButton(vPos, fTranslateButtonsSize,_W(""), mpBGFrame);
		pButton->SetToolTipEnabled(true);
		pButton->SetToolTip(cString::To16Char(sButtonText[i]) + sShortcutText[i]);
		pButton->SetToggleable(true);
		pGfx->SetActiveSize(fTranslateButtonsSize * (2.0f/3.0f));
		pButton->SetImage(pGfx);
		pButton->SetInvertGraphics(bInv);
		pButton->AddCallback(eGuiMessage_ButtonPressed, this, kGuiCallback(ButtonPressed));
		mvButtons[i] = pButton;
		mvShortcuts[i] = mpSet->AddGlobalShortcut(0, vButtonKey[i], pButton, eGuiMessage_ButtonPressed, false, false);

		vPos.y += fTranslateButtonPadding + fTranslateButtonsSize;
	}

	////////////////////
	// Types Buttons
	tIntList& lstTypes = ((cEditorEditModeSelect*)mpEditMode)->GetCurrentFilteredTypes();
	tIntListIt it = lstTypes.begin();
	for(;it!=lstTypes.end();++it)
	{
		AddFilter((eEditorEntityType)*it);
	}

	////////////////////
	// Adjust frame size
	mpBGFrame->SetSize(cVector2f(mpBGFrame->GetSize().x, mpObjectTypeGroup->GetLocalPosition().y + mpObjectTypeGroup->GetSize().y + fPadding));
}

//---------------------------------------------------------------------------

void cEditorWindowSelect::OnUpdate(float afTimeStep)
{
	iEditorWindow::OnUpdate(afTimeStep);

	cEditorEditModeSelect* pEditMode = ((cEditorEditModeSelect*)mpEditMode);
	cUIPickFilter* pFilter = pEditMode->GetFilter();

	bool bAllPass = pFilter->GetAllPass();
	mpCBSelectAll->SetChecked(bAllPass, false);

	std::list<cWidgetButton*>::iterator it = mlstBFilters.begin();
	for(;it!=mlstBFilters.end();++it)
	{
		cWidgetButton* pButton = *it;
		pButton->SetPressed(pFilter->GetTypeFilter(pButton->GetUserValue()), false);
		pButton->SetEnabled(bAllPass==false);
	}
}

//---------------------------------------------------------------------------

void cEditorWindowSelect::OnSetActive(bool abX)
{
	for(int i=0;i<3;++i)
		mvShortcuts[i]->SetEnabled(abX);
}

//---------------------------------------------------------------------------
