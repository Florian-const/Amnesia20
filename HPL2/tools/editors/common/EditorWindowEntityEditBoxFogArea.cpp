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

#include "EditorWindowEntityEditBoxFogArea.h"
#include "EditorHelper.h"
#include "EntityWrapperFogArea.h"
#include "EditorInput.h"

//------------------------------------------------------------

cEditorWindowEntityEditFogArea::cEditorWindowEntityEditFogArea(cEditorEditModeSelect* apEditMode, cEntityWrapperFogArea* apArea) : cEditorWindowEntityEditBox(apEditMode,apArea)
{
	mpFogArea = apArea;
}

//------------------------------------------------------------

cEditorWindowEntityEditFogArea::~cEditorWindowEntityEditFogArea()
{
}

//------------------------------------------------------------

void cEditorWindowEntityEditFogArea::Create()
{
	const float fPadding = mpEditor->GetUserInterfacePadding();
	const float fTextInputWidthReserve = (fPadding * 2) + mpSkin->GetAttribute(eGuiSkinAttribute_SliderButtonSize).x;
	const float fTabLabelWidth = (mpTabs->GetSize().x - (fPadding * 2)) / 2;
	/////////////
	// General Tab
	cWidgetTab* pTabGeneral = mpTabs->AddTab(_W("General"));
	pTabGeneral->GetTabLabel()->SetSize(cVector2f(fTabLabelWidth, pTabGeneral->GetTabLabel()->GetSize().y));

	AddPropertyName(pTabGeneral);
	AddPropertyActive(pTabGeneral);
	AddPropertyPosition(pTabGeneral);
	AddPropertyRotation(pTabGeneral);
	AddPropertyScale(pTabGeneral);

	mpInpScale->SetLabel(_W("Size"));

	cVector3f vPos = cVector3f(fPadding,fPadding,0.1f);
	mpInpName->SetPosition(vPos);
	vPos.y += mpInpName->GetSize().y+fPadding;
	mpInpActive->SetPosition(vPos);
	vPos.y += mpInpActive->GetSize().y+fPadding;
	mpInpPosition->SetPosition(vPos);
	vPos.y += mpInpPosition->GetSize().y+fPadding;
	mpInpRotation->SetPosition(vPos);
	vPos.y += mpInpRotation->GetSize().y+fPadding;
	mpInpScale->SetPosition(vPos);
	vPos.y += mpInpScale->GetSize().y+fPadding*2;
	
	/////////////
	// Fog Tab
	const float fInputWidth = mpTabs->GetSize().x - fTextInputWidthReserve;

	cWidgetTab* pTab = mpTabs->AddTab(_W("Fog"));
	pTab->GetTabLabel()->SetSize(cVector2f(fTabLabelWidth, pTab->GetTabLabel()->GetSize().y));

	vPos = cVector3f(fPadding,fPadding,0.1f);
	mpInpColor = CreateInputColorFrame(vPos, _W("Color"),"", pTab);
	vPos.y += mpInpColor->GetSize().y + fPadding * 0.5f;

	mpInpShowBacksideWhenInside = CreateInputBool(vPos, _W("Show backside when inside"), "", pTab);
	mpInpShowBacksideWhenInside->GetInputWidget()->SetToolTip(_W("If false, the fog is fully visible when the camera is inside it."));
	vPos.y += mpInpShowBacksideWhenInside->GetSize().y + fPadding * 0.5f;

	mpInpShowBacksideWhenOutside = CreateInputBool(vPos, _W("Show backside when outside"), "", pTab);
	mpInpShowBacksideWhenOutside->GetInputWidget()->SetToolTip(_W("If false, the fog is fully visible when the camera is outside it."));
	vPos.y += mpInpShowBacksideWhenOutside->GetSize().y + fPadding * 2;

	mpInpStart = CreateInputNumber(vPos, _W("Start"), "", pTab, fInputWidth, 1.0f);
	mpInpStart->GetInputWidget()->SetToolTip(_W("Distance from the camera at which the fog starts."));
	vPos.y += mpInpStart->GetSize().y + fPadding * 0.5f;

	mpInpEnd = CreateInputNumber(vPos, _W("End"), "", pTab, fInputWidth, 1.0f);
	mpInpEnd->GetInputWidget()->SetToolTip(_W("Distance from the camera at which the fog ends."));
	vPos.y += mpInpEnd->GetSize().y + fPadding *0.5f;

	mpInpFalloffExp = CreateInputNumber(vPos, _W("FalloffExp"), "", pTab, fInputWidth, 0.05f);
	mpInpFalloffExp->GetInputWidget()->SetToolTip(_W("Speed at which the fog reaches full color."));

}

//------------------------------------------------------------

void cEditorWindowEntityEditFogArea::OnUpdate(float afTimeStep)
{
	cEditorWindowEntityEditBox::OnUpdate(afTimeStep);
	mpInpColor->SetValue(mpFogArea->GetColor(), false);
	mpInpStart->SetValue(mpFogArea->GetStart(), false);
	mpInpEnd->SetValue(mpFogArea->GetEnd(), false);
	mpInpFalloffExp->SetValue(mpFogArea->GetFalloffExp(), false);
	mpInpShowBacksideWhenInside->SetValue(mpFogArea->GetShownBacksideWhenInside(), false);
	mpInpShowBacksideWhenOutside->SetValue(mpFogArea->GetShownBacksideWhenOutside(), false);
}

//------------------------------------------------------------

bool cEditorWindowEntityEditFogArea::WindowSpecificInputCallback(iEditorInput* apInput)
{
	if(cEditorWindowEntityEditBox::WindowSpecificInputCallback(apInput))
		return true;

	iEditorAction* pAction = NULL;
	int lID = mpEntity->GetID();
	iEditorWorld* pWorld = mpEditor->GetEditorWorld();

	tString strFilename;

	/////////////////////////////////////////////////////
	if(apInput==mpInpColor)
	{
		pAction = mpEntity->CreateSetPropertyActionColor(eFogAreaCol_Color, mpInpColor->GetValue());
	}
	else if(apInput==mpInpStart)
	{
		pAction = mpEntity->CreateSetPropertyActionFloat(eFogAreaFloat_Start, mpInpStart->GetValue());
	}
	else if(apInput==mpInpEnd)
	{
		pAction = mpEntity->CreateSetPropertyActionFloat(eFogAreaFloat_End, mpInpEnd->GetValue());
	}
	else if(apInput==mpInpFalloffExp)
	{
		pAction = mpEntity->CreateSetPropertyActionFloat(eFogAreaFloat_FalloffExp, mpInpFalloffExp->GetValue());
	}
	else if(apInput==mpInpShowBacksideWhenInside)
	{
		pAction = mpEntity->CreateSetPropertyActionBool(eFogAreaBool_ShownBacksideWhenInside, mpInpShowBacksideWhenInside->GetValue());
	}
	else if(apInput==mpInpShowBacksideWhenOutside)
	{
		pAction = mpEntity->CreateSetPropertyActionBool(eFogAreaBool_ShownBacksideWhenOutside, mpInpShowBacksideWhenOutside->GetValue());
	}
	else
		return false;
	
	mpEditor->AddAction(pAction);

	return true;
}

//----------------------------------------------------------------------------

