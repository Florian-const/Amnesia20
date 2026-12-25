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

#include "EditorWindowEntitySearch.h"

#include "EditorEditModeSelect.h"
#include "EditorWorld.h"
#include "EditorSelection.h"

#include "EntityWrapper.h"
#include "EditorActionEntity.h"

#include <algorithm>

//-------------------------------------------------------------------------------

////////////////////////////////////////////////////////////////////////////////
// CONSTRUCTORS
////////////////////////////////////////////////////////////////////////////////

//-------------------------------------------------------------------------------

cEditorWindowEntitySearch::cEditorWindowEntitySearch(iEditorBase* apEditor) : iEditorWindowPopUp(apEditor,"Search Window", false, false, 
																								 false, cVector2f(-1))
{
	mpEditMode = (cEditorEditModeSelect*)mpEditor->GetEditMode("Select");
	mbStartingWithLocation = true;
	mbMustUpdateList = true;
	mbUpdateHighlights = true;

	for(int i=0;i<3;++i)
		mvButtons[i] = NULL;

	mpLabelSearch = NULL;
	mpInputSearch = NULL;

	mpLabelInside = NULL;
	mpComboBoxInside = NULL;

	mpListFoundEntities = NULL;
}


cEditorWindowEntitySearch::~cEditorWindowEntitySearch()
{
}

//-------------------------------------------------------------------------------

////////////////////////////////////////////////////////////////////////////////
// PUBLIC METHODS
////////////////////////////////////////////////////////////////////////////////

//-------------------------------------------------------------------------------

//-------------------------------------------------------------------------------

////////////////////////////////////////////////////////////////////////////////
// PROTECTED METHODS
////////////////////////////////////////////////////////////////////////////////

//-------------------------------------------------------------------------------

bool cEditorWindowEntitySearch::SearchParam_OnChange(iWidget* apWidget, const cGuiMessageData& aData)
{
	mbMustUpdateList = true;
	UpdateFoundEntities();
	return true;
}
kGuiCallbackDeclaredFuncEnd(cEditorWindowEntitySearch,SearchParam_OnChange);

//-------------------------------------------------------------------------------

bool cEditorWindowEntitySearch::InputCallback(iWidget* apWidget, const cGuiMessageData& aData)
{
	tIntList lstEntityIDs;
	for(int i=0;i<mpListFoundEntities->GetMultiSelectionNum();++i)
	{
		cWidgetItem* pItem = mpListFoundEntities->GetItem(mpListFoundEntities->GetMultiSelection(i));
		iEntityWrapper* pEnt = (iEntityWrapper*)pItem->GetUserData();
		int lEntityID = pEnt->GetID();
		lstEntityIDs.push_back(lEntityID);
	}

	iEditorAction* pAction = NULL;

	if(apWidget==mpListFoundEntities)
	{
		pAction = mpEditMode->CreateSelectEntityAction(lstEntityIDs,eSelectActionType_Select);
	}
	else if(apWidget == mvButtons[0])
	{
		pAction = mpEditor->CreateFocusOnSelectionAction();
	}
	else if(apWidget == mvButtons[1])
	{
		pAction = mpEditMode->CreateDeleteEntitiesAction(lstEntityIDs);
	}

	mpEditor->AddAction(pAction);


	return true;
}
kGuiCallbackDeclaredFuncEnd(cEditorWindowEntitySearch,InputCallback);

//-------------------------------------------------------------------------------

bool cEditorWindowEntitySearch::StringLocation_OnCheckChange(iWidget* apWidget, const cGuiMessageData& aData)
{
	return true;
}
kGuiCallbackDeclaredFuncEnd(cEditorWindowEntitySearch,StringLocation_OnCheckChange);

//-------------------------------------------------------------------------------

void cEditorWindowEntitySearch::UpdateFoundEntities()
{
	if(mbMustUpdateList==false)
		return;

	mbMustUpdateList = false;

	int lCursorPos = mpListFoundEntities->GetCursorPos();
	mpListFoundEntities->ClearItems();

	tString sSearchString = cString::ToLowerCase(cString::To8Char(mpInputSearch->GetText()));
	int lSearchIn = mpComboBoxInside->GetSelectedItem();

	tEntityWrapperMap& mapEntities = mpEditMode->GetEditorWorld()->GetEntities();
	tEntityWrapperMapIt it = mapEntities.begin();
	for(;it!=mapEntities.end();++it)
	{
		iEntityWrapper* pEnt = it->second;
		tString sObjString;
		const tWString& sTypeString = pEnt->GetTypeName();

		switch(lSearchIn)
		{
		case 0:		// Object Name
			sObjString = pEnt->GetName();
			break;
		//case 1:		// Object Tag
		//	sObjString = pEnt->GetTag();
		//	break;
		case 1:		// Object Type
			sObjString = cString::To8Char(sTypeString);
			break;
		default:
			sObjString = pEnt->GetName();
			break;
		}

		sObjString = cString::ToLowerCase(sObjString);

		int lPos = cString::GetFirstStringPos(sObjString, sSearchString);

		bool bAddItem = sSearchString=="" || lPos>=0 ;
		if(bAddItem)
		{
			cWidgetItem* pItem = mpListFoundEntities->AddItem();

			pItem->AddProperty(cString::ToStringW(pEnt->GetID()));
			pItem->AddProperty(cString::To16Char(pEnt->GetName()));
			//pItem->AddProperty(cString::To16Char(pEnt->GetTag()));
			pItem->AddProperty(sTypeString);
			pItem->SetUserData(pEnt);
		}
	}

	mpListFoundEntities->SetCursorPos(lCursorPos, true, true);
	mbUpdateHighlights=true;
	UpdateItemHighlight();
}

//-------------------------------------------------------------------------------

void cEditorWindowEntitySearch::UpdateItemHighlight()
{
	if(mbUpdateHighlights==false)
		return;

	mbUpdateHighlights = false;
	cEditorSelection* pSelection = mpEditor->GetSelection();
	tEntityWrapperList& lstEntities = pSelection->GetEntities();

	mpListFoundEntities->ClearSelection();
	for(int i=0;i<mpListFoundEntities->GetItemNum();++i)
	{
		cWidgetItem* pItem = mpListFoundEntities->GetItem(i);
		iEntityWrapper* pEnt = (iEntityWrapper*) pItem->GetUserData();

		if(find(lstEntities.begin(), lstEntities.end(), pEnt)!=lstEntities.end())
			pItem->SetSelected(true);
	}
}


//-------------------------------------------------------------------------------

void cEditorWindowEntitySearch::OnInitLayout()
{
	const float fTop = 35 * mpEditor->GetUserInterfaceScale();
	const float fPadding = mpEditor->GetUserInterfacePadding();

	/////////////////////////////////////////////
	// Window Setup
	iEditorWindowPopUp::OnInitLayout();
	
	cVector2f vWindowSize = cVector2f(500, 500);
	vWindowSize.x *= mpEditor->GetUserInterfaceScale();
	vWindowSize.y *= mpEditor->GetUserInterfaceScale();

	mpWindow->SetSize(vWindowSize);
	mpWindow->SetText(_W("Find Objects"));

	/////////////////////////////////////////////
	// Group
	cVector3f vPos = cVector3f(fPadding, fTop, 0.1f);
	cVector2f vGroupSize = vWindowSize;
	vGroupSize.x -= fPadding*2;
	vGroupSize.y -= fTop + fPadding;

	mpBGGroup = mpSet->CreateWidgetGroup(vPos, vGroupSize, L"", mpWindow);
	vPos.y = fPadding;

	/////////////////////////////////////////////
	// Lower Buttons
	cVector2f vButtonsSize;
	cVector3f vButtonsPos;
	
	vButtonsPos.x = (vGroupSize.x * 0.5f) + fPadding;
	
	vButtonsSize.x = vGroupSize.x - (vButtonsPos.x + fPadding*2);
	vButtonsSize.x /= 2;
	vButtonsSize.y = mpSkin->GetFont(eGuiSkinFont_Default)->mvSize.y * 2;

	vButtonsPos.y = vGroupSize.y - (fPadding + vButtonsSize.y);

	/////////////////////////////////////////////
	// Search Text
	mpLabelSearch = mpSet->CreateWidgetLabel(vPos, -1, _W("Search Text:"), mpBGGroup);
	vPos.x += mpLabelSearch->GetSize().x+(fPadding*0.5f);

	mpInputSearch = mpSet->CreateWidgetTextBox(vPos, (vGroupSize.x * (2.0f/3.0f)) - vPos.x, _W(""), mpBGGroup, eWidgetTextBoxInputType_Normal);
	mpInputSearch->AddCallback(eGuiMessage_TextChange, this, kGuiCallback(SearchParam_OnChange));
	vPos.x += mpInputSearch->GetSize().x + fPadding;

	/////////////////////////////////////////////
	// Text filter
	mpLabelInside = mpSet->CreateWidgetLabel(vPos, -1, _W("Search In:"), mpBGGroup);
	vPos.x += mpLabelInside->GetSize().x + (fPadding*0.5f);

	mpComboBoxInside = mpSet->CreateWidgetComboBox(vPos, (vGroupSize.x) - (vPos.x+fPadding), _W(""), mpBGGroup);
	mpComboBoxInside->AddItem(_W("Name"));
	//mpComboBoxInside->AddItem(_W("Tag"));
	mpComboBoxInside->AddItem(_W("Type"));
	mpComboBoxInside->SetSelectedItem(0);
	mpComboBoxInside->AddCallback(eGuiMessage_SelectionChange, this, kGuiCallback(SearchParam_OnChange));

	vPos.x = fPadding;
	vPos.y += mpComboBoxInside->GetSize().y + fPadding;

	//////////////////////////////////////////
	// Found Entities List
	cVector2f vListSize;
	vListSize.x = vGroupSize.x - (fPadding * 2);
	vListSize.y = vGroupSize.y - (vPos.y+(fPadding*2)+vButtonsSize.y);

	mpListFoundEntities = mpSet->CreateWidgetMultiPropertyListBox(vPos, vListSize, mpBGGroup);
	mpListFoundEntities->SetBackgroundZ(-0.01f);
	mpListFoundEntities->SetAllowMultiSelection(true);
	mpListFoundEntities->AddCallback(eGuiMessage_SelectionChange, this, kGuiCallback(InputCallback));

	const float fScrollBarSize = mpSkin->GetAttribute(eGuiSkinAttribute_SliderButtonSize).x;

	float fRatio = (1.0f / 7.0f);
	mpListFoundEntities->AddColumn("ID", 0);
	mpListFoundEntities->SetColumnWidth(0, (vListSize.x - fScrollBarSize) * fRatio);

	fRatio = (4.0f / 7.0f);
	mpListFoundEntities->AddColumn("Name", 1);
	mpListFoundEntities->SetColumnWidth(1, (vListSize.x - fScrollBarSize) * fRatio);

	fRatio = (2.0f / 7.0f);
	mpListFoundEntities->AddColumn("Type", 2);
	mpListFoundEntities->SetColumnWidth(2, (vListSize.x - fScrollBarSize) * fRatio);

	tWString vButtonStrings[] = {
		_W("Focus (F)"),
		_W("Delete (Del)"),
	};
	vButtonsPos.z = vPos.z + 0.1f;
	for(int i=0;i<2;++i)
	{
		vButtonsPos.x += (fPadding * i) + (vButtonsSize.x * i);

		cWidgetButton* pButton = mpSet->CreateWidgetButton(vButtonsPos,vButtonsSize,vButtonStrings[i], mpBGGroup);

		pButton->AddCallback(eGuiMessage_ButtonPressed, this, kGuiCallback(InputCallback));
		mvButtons[i] = pButton;
	}
}

//-------------------------------------------------------------------------------

void cEditorWindowEntitySearch::OnUpdate(float afTimeStep)
{
	if(IsActive())
	{
		UpdateFoundEntities();
		UpdateItemHighlight();
	}
}

//-------------------------------------------------------------------------------

void cEditorWindowEntitySearch::OnWorldModify()
{
	mbMustUpdateList = true;
}

//-------------------------------------------------------------------------------

void cEditorWindowEntitySearch::OnSelectionChange()
{
	mbUpdateHighlights = true;
}

//-------------------------------------------------------------------------------

void cEditorWindowEntitySearch::OnSetActive(bool abX)
{
	iEditorWindowPopUp::OnSetActive(abX);
	
	if(abX)
	{
		mbMustUpdateList = true;
		mbUpdateHighlights = true;

		UpdateFoundEntities();

		mpSet->SetFocusedWidget(mpInputSearch);
		mpInputSearch->SetSelectedText(0);
	}
}

//-------------------------------------------------------------------------------
