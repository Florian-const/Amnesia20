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

#include "EditorWindowLights.h"
#include "EditorEditModeLights.h"

#include "EntityWrapperLight.h"


//---------------------------------------------------------------------------

/////////////////////////////////////////////////////////////////////////////
// CONSTRUCTORS
/////////////////////////////////////////////////////////////////////////////

//---------------------------------------------------------------------------

cEditorWindowLights::cEditorWindowLights(cEditorEditModeLights* apEditMode) : iEditModeObjectCreatorWindow(apEditMode)
{
}

//---------------------------------------------------------------------------

/////////////////////////////////////////////////////////////////////////////
// PROTECTED METHODS
/////////////////////////////////////////////////////////////////////////////

//---------------------------------------------------------------------------

bool cEditorWindowLights::WindowSpecificInputCallback(iEditorInput* apInput)
{
	if(apInput==mpInpLightType)
	{
		cEditorEditModeLights* pEditMode = (cEditorEditModeLights*)mpEditMode;
		pEditMode->SetSubType(mpInpLightType->GetValue());
	}
	

	return true;
}



//---------------------------------------------------------------------------

void cEditorWindowLights::OnInitLayout()
{	
	const float fPadding = mpEditor->GetUserInterfacePadding();
	
	/////////////////////
	// Frame
	cVector2f vScreenSize = mpEditor->GetEngine()->GetGraphics()->GetLowLevel()->GetScreenSizeFloat();
	cVector2f vFrameSize;
	vFrameSize.x = vScreenSize.x - (mpEditor->GetLayoutVec3f(eLayoutVec3_ViewportAreaPos).x + mpEditor->GetLayoutVec2f(eLayoutVec2_ViewportAreaSize).x);
	vFrameSize.y = 70;

	mpBGFrame->SetSize(vFrameSize);
	mpBGFrame->SetClipActive(false);

	/////////////////////
	// Group
	cVector2f vGroupSize;
	vGroupSize.x = vFrameSize.x - (fPadding*2);
	vGroupSize.y = vFrameSize.y - (fPadding*2);
	mpBGGroup = mpSet->CreateWidgetGroup(cVector3f(fPadding, fPadding, 0.1f), vGroupSize, _W("Lights"), mpBGFrame);

	/////////////////////
	// Input
	const float fTextBoxWidth = vGroupSize.x - (fPadding * 2);
	cVector3f vPos = cVector3f(fPadding, fPadding, 0.1f);
	mpInpLightType = CreateInputEnum(vPos, _W("Light Type"), "", tWStringList(), mpBGGroup, fTextBoxWidth);

	cEditorEditModeLights* pEditMode = (cEditorEditModeLights*)mpEditMode;
	for(int i=0;i<pEditMode->GetTypeNum();++i)
	{
		iEntityWrapperTypeLight* pType = (iEntityWrapperTypeLight*)pEditMode->GetType(i);
		mpInpLightType->AddValue(cString::To16Char(pType->GetXmlElementName()));
	}

	mpInpLightType->SetValue(1);

	vPos.y += mpInpLightType->GetSize().y + fPadding;

	/////////////////////
	// Expand bg
	mpBGGroup->SetSize(cVector2f(mpBGGroup->GetSize().x, vPos.y));
	mpBGFrame->SetSize(cVector2f(mpBGFrame->GetSize().x, mpBGGroup->GetSize().y + mpBGGroup->GetLocalPosition().y + fPadding));
}

//---------------------------------------------------------------------------
