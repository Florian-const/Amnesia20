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

#include "EditorWindowJoints.h"
#include "EditorEditModeJoints.h"

#include "EditorGrid.h"
#include "EntityWrapper.h"

//-------------------------------------------------------------------

////////////////////////////////////////////////////////////////////
// CONSTRUCTORS
////////////////////////////////////////////////////////////////////

//-------------------------------------------------------------------

cEditorWindowJoints::cEditorWindowJoints(cEditorEditModeJoints* apEditMode) : iEditModeObjectCreatorWindow(apEditMode)
{
}

cEditorWindowJoints::~cEditorWindowJoints()
{
}

//-------------------------------------------------------------------

////////////////////////////////////////////////////////////////////
// PUBLIC METHODS
////////////////////////////////////////////////////////////////////

//-------------------------------------------------------------------

//-------------------------------------------------------------------

void cEditorWindowJoints::Reset()
{
	ResetInputs();
}

//-------------------------------------------------------------------

////////////////////////////////////////////////////////////////////
// PROTECTED METHODS
////////////////////////////////////////////////////////////////////

//-------------------------------------------------------------------

void cEditorWindowJoints::OnInitLayout()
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
	mpBGGroup = mpSet->CreateWidgetGroup(cVector3f(fPadding, fPadding, 0.1f), vGroupSize, _W("Joints"), mpBGFrame);

	///////////////////////////////////////////////////
	// Joint Selection
	cVector3f vPos = cVector3f(fPadding, fPadding, 1);
	const float fCbWidth = vGroupSize.x - (fPadding * 2);

	cEditorEditModeJoints* pEditMode = (cEditorEditModeJoints*)mpEditMode;
	mpJointSelection = mpSet->CreateWidgetComboBox(vPos, cVector2f(fCbWidth, -1), _W(""), mpBGGroup);
	mpJointSelection->AddCallback(eGuiMessage_SelectionChange, (iEditorInput*)this, kGuiCallback(SelectJoint));
	
	for(int i=0;i<pEditMode->GetTypeNum();++i)
	{
		iEntityWrapperType* pType = pEditMode->GetType(i);
		mpJointSelection->AddItem(cString::To16Char(pType->GetXmlElementName()));
	}
	mpJointSelection->SetSelectedItem(0);

	vPos.y += mpJointSelection->GetSize().y + fPadding;

	/////////////////////
	// Expand bg
	mpBGGroup->SetSize(cVector2f(mpBGGroup->GetSize().x, vPos.y));
	mpBGFrame->SetSize(cVector2f(mpBGFrame->GetSize().x, mpBGGroup->GetSize().y + mpBGGroup->GetLocalPosition().y + fPadding));
}

//-------------------------------------------------------------------

void cEditorWindowJoints::OnSetActive(bool abX)
{
	Reset();
}

//-------------------------------------------------------------------

void cEditorWindowJoints::ResetInputs(){}

//-------------------------------------------------------------------

bool cEditorWindowJoints::SelectJoint(iWidget* apWidget, const cGuiMessageData& aData)
{
	if (apWidget == mpJointSelection)
	{
		cEditorEditModeJoints* pEditMode = (cEditorEditModeJoints*)mpEditMode;
		pEditMode->SetSubType(mpJointSelection->GetSelectedItem());
	}
	return true;
}
kGuiCallbackDeclaredFuncEnd(cEditorWindowJoints, SelectJoint);