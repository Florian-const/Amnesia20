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

#include "EditorWindowBodies.h"
#include "EditorEditModeBodies.h"

#include "EditorGrid.h"

//-------------------------------------------------------------------

static tWString gsEditorShapeName[] =
{
	_W("Box"),
	_W("Cylinder"),
	_W("Capsule"),
	_W("Sphere")
};

////////////////////////////////////////////////////////////////////
// CONSTRUCTORS
////////////////////////////////////////////////////////////////////

//-------------------------------------------------------------------

cEditorWindowBodies::cEditorWindowBodies(cEditorEditModeBodies* apEditMode) : iEditModeObjectCreatorWindow(apEditMode)
{
}

cEditorWindowBodies::~cEditorWindowBodies()
{
}

//-------------------------------------------------------------------

////////////////////////////////////////////////////////////////////
// PUBLIC METHODS
////////////////////////////////////////////////////////////////////

//-------------------------------------------------------------------

//-------------------------------------------------------------------

//-------------------------------------------------------------------

void cEditorWindowBodies::Reset()
{
	ResetInputs();
}

//-------------------------------------------------------------------

eEditorBodyShape cEditorWindowBodies::GetBodyShapeType()
{
	return (eEditorBodyShape) mpShapeSelection->GetSelectedItem();
}

//-------------------------------------------------------------------

////////////////////////////////////////////////////////////////////
// PROTECTED METHODS
////////////////////////////////////////////////////////////////////

//-------------------------------------------------------------------

void cEditorWindowBodies::OnInitLayout()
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
	mpBGGroup = mpSet->CreateWidgetGroup(cVector3f(fPadding, fPadding, 0.1f), vGroupSize, _W("Shapes"), mpBGFrame);

	//////////////////////
	// Shape Selection
	cVector3f vPos = cVector3f(fPadding, fPadding, 1);
	const float fCbWidth = vGroupSize.x - (fPadding*2);
	
	mpShapeSelection = mpSet->CreateWidgetComboBox(vPos,cVector2f(fCbWidth,-1),_W(""), mpBGGroup);
	for(int i=0; i< eEditorBodyShape_LastEnum; ++i)
	{
		mpShapeSelection->AddItem(gsEditorShapeName[i]);
	}
	mpShapeSelection->SetSelectedItem(0);

	vPos.y += mpShapeSelection->GetSize().y + fPadding;

	/////////////////////
	// Expand bg
	mpBGGroup->SetSize(cVector2f(mpBGGroup->GetSize().x, vPos.y));
	mpBGFrame->SetSize(cVector2f(mpBGFrame->GetSize().x, mpBGGroup->GetSize().y + mpBGGroup->GetLocalPosition().y + fPadding));
	
}

void cEditorWindowBodies::OnSetActive(bool abX)
{
	if(abX)
		Reset();
}

//-------------------------------------------------------------------

void cEditorWindowBodies::ResetInputs()
{
	
}


//-------------------------------------------------------------------


