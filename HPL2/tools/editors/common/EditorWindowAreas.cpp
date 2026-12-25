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

#include "EditorWindowAreas.h"
#include "EditorEditModeAreas.h"

#include "EntityWrapperArea.h"


//---------------------------------------------------------------------------

/////////////////////////////////////////////////////////////////////////////
// CONSTRUCTORS
/////////////////////////////////////////////////////////////////////////////

//---------------------------------------------------------------------------

cEditorWindowAreas::cEditorWindowAreas(cEditorEditModeAreas* apEditMode) : iEditModeObjectCreatorWindow(apEditMode)
{
}

//---------------------------------------------------------------------------

//---------------------------------------------------------------------------

/////////////////////////////////////////////////////////////////////////////
// PROTECTED METHODS
/////////////////////////////////////////////////////////////////////////////

//---------------------------------------------------------------------------

bool cEditorWindowAreas::AreaType_OnChange(iWidget* apWidget, const cGuiMessageData& aData)
{
	cEditorEditModeAreas* pEditMode = (cEditorEditModeAreas*)mpEditMode;
	pEditMode->SetSubType(mpComboBoxAreaType->GetSelectedItem());
	return true;
}
kGuiCallbackDeclaredFuncEnd(cEditorWindowAreas, AreaType_OnChange);

//---------------------------------------------------------------------------



//---------------------------------------------------------------------------

void cEditorWindowAreas::OnInitLayout()
{
	const float fPadding = mpEditor->GetUserInterfacePadding();

	/////////////////////
	// Frame
	cVector2f vScreenSize = mpEditor->GetEngine()->GetGraphics()->GetLowLevel()->GetScreenSizeFloat();
	cVector2f vFrameSize;
	vFrameSize.x = vScreenSize.x - (mpEditor->GetLayoutVec3f(eLayoutVec3_ViewportAreaPos).x + mpEditor->GetLayoutVec2f(eLayoutVec2_ViewportAreaSize).x);
	vFrameSize.y = 100;

	mpBGFrame->SetSize(vFrameSize);
	mpBGFrame->SetClipActive(false);

	/////////////////////
	// Group
	cVector2f vGroupSize;
	vGroupSize.x = vFrameSize.x - (fPadding * 2);
	vGroupSize.y = vFrameSize.y - (fPadding * 2);
	mpBGGroup = mpSet->CreateWidgetGroup(cVector3f(fPadding, fPadding, 0.1f), vGroupSize, _W("Areas"), mpBGFrame);

	/////////////////////
	// Input
	cVector3f vPos = cVector3f(fPadding, fPadding, 0.1f);
	const float fCbWidth = mpBGGroup->GetSize().x - (fPadding*2);

	mpComboBoxAreaType = mpSet->CreateWidgetComboBox(vPos, cVector2f(fCbWidth,-1), _W(""), mpBGGroup);
	mpComboBoxAreaType->AddCallback(eGuiMessage_SelectionChange,this,kGuiCallback(AreaType_OnChange));

	cEditorEditModeAreas* pEditMode = (cEditorEditModeAreas*)mpEditMode;
	for(int i=0;i<pEditMode->GetTypeNum();++i)
	{
		cEntityWrapperTypeArea* pAreaType = (cEntityWrapperTypeArea*)pEditMode->GetType(i);
		mpComboBoxAreaType->AddItem(pAreaType->GetAreaType());
	}
	if (mpComboBoxAreaType->GetItemNum() > 0)
	{
		mpComboBoxAreaType->SetSelectedItem(0);
	}

	vPos.y += mpComboBoxAreaType->GetSize().y + fPadding;

	/////////////////////
	// Expand bg
	mpBGGroup->SetSize(cVector2f(mpBGGroup->GetSize().x, vPos.y));
	mpBGFrame->SetSize(cVector2f(mpBGFrame->GetSize().x, mpBGGroup->GetSize().y + mpBGGroup->GetLocalPosition().y + fPadding));
}

//---------------------------------------------------------------------------
