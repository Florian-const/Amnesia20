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

#include "EditorWindowLowerToolbar.h"

#include "EditorBaseClasses.h"
#include "EditorInput.h"

#include "../common/EditorActionHandler.h"

#include "../common/EditorWindowViewport.h"
#include "../common/EditorSelection.h"
#include "../common/EditorGrid.h"
#include "../common/EditorClipPlane.h"
#include "../common/EditorWorld.h"
#include "../common/EditorActionMisc.h"

//---------------------------------------------------------------

//////////////////////////////////////////////////////////////////
// CONSTRUCTORS
//////////////////////////////////////////////////////////////////

//---------------------------------------------------------------

iEditorWindowLowerToolbar::iEditorWindowLowerToolbar(iEditorBase* apEditor) : iEditorWindow(apEditor, "Lower Toolbar" )
{	
	mpGridControlsGroup = NULL;
	mpBPlaneSwitch = NULL;
	mpBSnap = NULL;
	mpGridControlsGroup = NULL;
	mpInpPlaneHeight = NULL;
	mpInpSnapSep = NULL;
	
	mpHandleViewportControls = NULL;
	mpBEnlargeViewport = NULL;

	mpHandleLighting =NULL;
	mpBGlobalAmbientLight = NULL;
	mpBGlobalPointLight = NULL;

	mpHandleCamera = NULL;
	mpBCameraLockToGrid = NULL;

	mpGClipPlanes = NULL;

	mbClipPlaneAdded = false;
	mbClipPlaneRemoved = false;
	mbClipPlaneVecUpdated = false;

	mbLTCamTemp = true;

	mvScreenSize = mpEditor->GetEngine()->GetGraphics()->GetLowLevel()->GetScreenSizeFloat();
}

//---------------------------------------------------------------

iEditorWindowLowerToolbar::~iEditorWindowLowerToolbar()
{
}

//---------------------------------------------------------------

//////////////////////////////////////////////////////////////////
// PUBLIC METHODS
//////////////////////////////////////////////////////////////////

//---------------------------------------------------------------

void iEditorWindowLowerToolbar::OnInitLayout()
{
	//////////////////////////////
	// Set up layout
	SetSize(cVector2f(
		mpEditor->GetLayoutVec2f(eLayoutVec2_ViewportAreaSize).x,
		mvScreenSize.y - (mpEditor->GetLayoutVec2f(eLayoutVec2_ViewportAreaSize).y + mpEditor->GetLayoutVec3f(eLayoutVec3_ViewportAreaPos).y)));
}

//---------------------------------------------------------------

//////////////////////////////////////////////////////////////////
// PROTECTED METHODS
//////////////////////////////////////////////////////////////////

//---------------------------------------------------------------

iWidget* iEditorWindowLowerToolbar::AddGridControls()
{
	const float fPadding = mpEditor->GetUserInterfacePadding();
	const float fNumberInputWidth = 140 * mpEditor->GetUserInterfaceScale();

	tWString sGuiGfx = mpEditor->GetSkinGuiFolder();

	////////////////////
	// Grid Controls group
	cVector3f vPos = cVector3f(fPadding, fPadding, 0.1f);
	
	mpGridControlsGroup = mpSet->CreateWidgetGroup(vPos, cVector2f(0, GetSize().y - (fPadding*2)), _W("Grid Controls"), mpBGFrame);
	
	////////////////////
	// Plane switch
	const float fButtonSize = mpGridControlsGroup->GetSize().y - (fPadding * 2);

	mpBPlaneSwitch = mpSet->CreateWidgetButton(vPos, fButtonSize, _W(""), mpGridControlsGroup);
	mpBPlaneSwitch->AddCallback(eGuiMessage_ButtonPressed, this, kGuiCallback(InputCallback));
	mpBPlaneSwitch->SetToolTip(_W("Cycle Grid Orientations (Y)"));
	mpBPlaneSwitch->SetToolTipEnabled(true);
	mpBPlaneSwitch->AddShortcut(0, eKey_Y, eGuiMessage_ButtonPressed, true, false);

	vPos.x += mpBPlaneSwitch->GetSize().x + fPadding;

	////////////////////
	// Snap controls
	bool bInv;
	cGuiGfxElement* pImg = mpSet->GetGui()->CreateSkinSpecificGfx("button_snap.tga", mpEditor->GetSkinGuiFolder(), eGuiMaterial_Alpha, bInv);
	pImg->SetActiveSize(fButtonSize * (2.0f/3.0f));
	mpBSnap = mpSet->CreateWidgetButton(vPos, fButtonSize, _W(""), mpGridControlsGroup);
	mpBSnap->SetToggleable(true);
	mpBSnap->SetImage(pImg);
	mpBSnap->SetInvertGraphics(bInv);
	mpBSnap->AddCallback(eGuiMessage_ButtonPressed, this, kGuiCallback(InputCallback));
	mpBSnap->SetToolTip(_W("Grid Snap (R)"));
	mpBSnap->SetToolTipEnabled(true);
	mpSet->AddGlobalShortcut(0, eKey_R, mpBSnap, eGuiMessage_ButtonPressed);

	vPos.x += mpBSnap->GetSize().x + fPadding;

	////////////////////
	// Height
	mpInpPlaneHeight = CreateInputNumber(vPos, _W("Grid Height"), "", mpGridControlsGroup, fNumberInputWidth, 0.25f);
	mpInpPlaneHeight->GetInputWidget()->SetToolTip(_W("(CTRL + SCROLL)"));
	mpInpPlaneHeight->GetInputWidget()->SetToolTipEnabled(true);
	
	vPos.y -= mpInpPlaneHeight->GetLabelWidget()->GetSize().y * 0.5f;
	mpInpPlaneHeight->SetPosition(vPos);

	const float fNumericAddButtonsWidth = (mpInpPlaneHeight->GetInputWidget()->GetSize().y + 1) * 2;
	vPos.x += mpInpPlaneHeight->GetSize().x + fPadding + fNumericAddButtonsWidth;
	
	////////////////////
	// Separation
	mpInpSnapSep = CreateInputNumber(vPos, _W("Grid Size"), "", mpGridControlsGroup, fNumberInputWidth, 0.25f);
	vPos.x += mpInpSnapSep->GetInputWidget()->GetSize().x + fPadding + fNumericAddButtonsWidth;

	mpGridControlsGroup->SetSize(cVector2f(vPos.x, mpGridControlsGroup->GetSize().y));

	return mpGridControlsGroup;
}

iWidget* iEditorWindowLowerToolbar::AddLightingControls()
{
	const float fPadding = mpEditor->GetUserInterfacePadding();
	const float fButtonPadding = fPadding * (1.0f / 4.0f);
	const float fSpanY = (GetSize().y - (fPadding * 2));
	const float fButtonSize = (fSpanY - fButtonPadding) / 2;

	mpHandleLighting = mpSet->CreateWidgetDummy(0, mpBGFrame);

	cVector3f vPos = cVector3f(0, 0, 0.1f);

	////////////////
	//Ambient Light
	mpBGlobalAmbientLight = mpSet->CreateWidgetButton(vPos, fButtonSize, _W("A"), mpHandleLighting);
	mpBGlobalAmbientLight->SetToggleable(true);
	mpBGlobalAmbientLight->AddCallback(eGuiMessage_ButtonPressed, this, kGuiCallback(InputCallback));
	mpBGlobalAmbientLight->SetToolTip(_W("Global Box Light (A)"));
	mpBGlobalAmbientLight->SetToolTipEnabled(true);
	mpSet->AddGlobalShortcut(0, eKey_A, mpBGlobalAmbientLight, eGuiMessage_ButtonPressed);

	vPos.y += mpBGlobalAmbientLight->GetSize().y + fButtonPadding;
	
	////////////////
	//Point Light
	mpBGlobalPointLight = mpSet->CreateWidgetButton(vPos, fButtonSize, _W("P"), mpHandleLighting);
	mpBGlobalPointLight->SetToolTip(_W("Global Point Light (A)"));
	mpBGlobalPointLight->SetToolTipEnabled(true);
	mpBGlobalPointLight->SetToggleable(true);
	mpBGlobalPointLight->AddCallback(eGuiMessage_ButtonPressed, this, kGuiCallback(InputCallback));

	return mpHandleLighting;
}

iWidget* iEditorWindowLowerToolbar::AddViewportControls()
{
	mpHandleViewportControls = mpSet->CreateWidgetDummy(0, mpBGFrame);
	const float fPadding = mpEditor->GetUserInterfacePadding();
	const float fButtonSize = GetSize().y - (fPadding * 2);

	bool bInv;
	cGuiGfxElement* pImg = mpSet->GetGui()->CreateSkinSpecificGfx("button_enlarge.tga", mpEditor->GetSkinGuiFolder(), eGuiMaterial_Alpha, bInv);
	pImg->SetActiveSize(fButtonSize * (2.0f / 3.0f));

	mpBEnlargeViewport = mpSet->CreateWidgetButton(0, fButtonSize, _W(""), mpHandleViewportControls);
	mpBEnlargeViewport->SetToggleable(true);
	mpBEnlargeViewport->SetImage(pImg);
	mpBEnlargeViewport->SetInvertGraphics(bInv);
	mpBEnlargeViewport->AddCallback(eGuiMessage_ButtonPressed,this, kGuiCallback(InputCallback));
	mpBEnlargeViewport->SetToolTip(_W("Enlarge Viewport (SPACE)"));
	mpBEnlargeViewport->SetToolTipEnabled(true);

	mpSet->AddGlobalShortcut(0, eKey_Space, mpBEnlargeViewport, eGuiMessage_ButtonPressed);
	
	return mpHandleViewportControls;
}

iWidget* iEditorWindowLowerToolbar::AddCameraControls()
{
	const float fPadding = mpEditor->GetUserInterfacePadding();
	const float fButtonPadding = fPadding * (1.0f / 4.0f);
	const float fSpanY = (GetSize().y - (fPadding * 2));
	const float fButtonSize = (fSpanY - fButtonPadding) / 2;

	mpHandleCamera = mpSet->CreateWidgetDummy(0, mpBGFrame);

	cVector3f vPos = cVector3f(0, 0, 0.1f);

	mpBCameraLockToGrid = mpSet->CreateWidgetButton(vPos, fButtonSize, _W("LT"), mpHandleCamera);
	mpBCameraLockToGrid->AddCallback(eGuiMessage_ButtonPressed, this, kGuiCallback(InputCallback));
	mpBCameraLockToGrid->SetToggleable(true);
	mpBCameraLockToGrid->SetToolTip(_W("Lock Camera to Grid (T)"));
	mpBCameraLockToGrid->SetToolTipEnabled(true);
	mpSet->AddGlobalShortcut(0, eKey_T, mpBCameraLockToGrid, eGuiMessage_ButtonPressed);

	vPos.y += mpBCameraLockToGrid->GetSize().y + fButtonPadding;

	mpBCameraFocusOnSelection = mpSet->CreateWidgetButton(vPos, fButtonSize, _W("F"), mpHandleCamera);
	mpBCameraFocusOnSelection->AddCallback(eGuiMessage_ButtonPressed, this, kGuiCallback(InputCallback));
	mpBCameraFocusOnSelection->SetToolTip(_W("Focus on Selected (F)"));
	mpBCameraFocusOnSelection->SetToolTipEnabled(true);
	mpSet->AddGlobalShortcut(0, eKey_F, mpBCameraFocusOnSelection, eGuiMessage_ButtonPressed);

	return mpHandleCamera;
}

iWidget* iEditorWindowLowerToolbar::AddClipPlaneControls()
{
	const float fPadding = mpEditor->GetUserInterfacePadding();
	const float fButtonPadding = fPadding * (1.0f / 4.0f);
	const float fSpanY = (GetSize().y - (fPadding * 2));
	const float fButtonSize = (fSpanY - fButtonPadding) / 2;
	cVector3f vPos = cVector3f(0, 0, 0.1f);

	////////////////
	// Group
	mpGClipPlanes = mpSet->CreateWidgetGroup(vPos, cVector2f(0, fSpanY), _W("Clip planes"), mpBGFrame);
	mpGClipPlanes->SetDefaultFontSize(iEditorInput::GetFontSize());

	////////////////
	// Drop-down
	const float fWidth = 80.0f * mpEditor->GetUserInterfaceScale();
	vPos.x = fPadding;
	mpInpClipPlanes = CreateInputEnum(vPos, _W(""), "", tWStringList(), mpGClipPlanes, fWidth);
	mpInpClipPlanes->SetMaxShownItems(5);
	mpInpClipPlanes->SetPosition(cVector3f(vPos.x, fPadding, vPos.z));

	const float fInpClpPlanesPosY = (fSpanY /2) - (mpInpClipPlanes->GetSize().y + mpInpClipPlanes->GetLabelWidget()->GetSize().y) / 2;
	mpInpClipPlanes->SetPosition(cVector3f(vPos.x, fInpClpPlanesPosY, vPos.z));

	////////////////
	// Add clip
	const float fClipButtonSize = fButtonSize * (2.0f/3.0f);
	vPos.x += mpInpClipPlanes->GetSize().x + fButtonPadding;
	vPos.y = (fSpanY / 2) - (fClipButtonSize / 2);

	mpBAddClipPlane = mpSet->CreateWidgetButton(vPos, fClipButtonSize, _W("+"), mpGClipPlanes);
	mpBAddClipPlane->AddCallback(eGuiMessage_ButtonPressed, this, kGuiCallback(InputCallback));
	
	vPos.x += mpBAddClipPlane->GetSize().x + fButtonPadding;

	////////////////
	// Remove clip
	mpBRemClipPlane = mpSet->CreateWidgetButton(vPos, fClipButtonSize, _W("-"), mpGClipPlanes);
	mpBRemClipPlane->AddCallback(eGuiMessage_ButtonPressed, this, kGuiCallback(InputCallback));
	vPos.x = mpBRemClipPlane->GetLocalPosition().x + mpBRemClipPlane->GetSize().x + (fPadding * 2);
	vPos.y = (fSpanY - fButtonSize) / 2;

	////////////////
	// Clip orentation
	mpBClipNormalSwitch = mpSet->CreateWidgetButton(vPos, fButtonSize, _W(""), mpGClipPlanes);
	mpBClipNormalSwitch->AddCallback(eGuiMessage_ButtonPressed, this, kGuiCallback(InputCallback));
	mpBClipNormalSwitch->SetToolTip(_W("Cycle Clip-Plane orientations."));
	mpBClipNormalSwitch->SetToolTipEnabled(true);

	vPos.x += mpBClipNormalSwitch->GetSize().x + fPadding;

	////////////////
	// Height
	mpInpClipPlaneHeight = CreateInputNumber(vPos, _W("Height"), "", mpGClipPlanes, 120.0f * mpEditor->GetUserInterfaceScale(), 0.25f);
	const float fInpClpPlanesHghtPosY = (fSpanY / 2) - (mpInpClipPlaneHeight->GetSize().y + mpInpClipPlaneHeight->GetLabelWidget()->GetSize().y) / 2;
	mpInpClipPlaneHeight->SetPosition(cVector3f(vPos.x, fInpClpPlanesHghtPosY, vPos.z));

	mpSet->AddGlobalShortcut(0, eKey_O, mpInpClipPlaneHeight->GetInputWidget(), eGuiMessage_TextBoxValueUp);
	mpSet->AddGlobalShortcut(0, eKey_L, mpInpClipPlaneHeight->GetInputWidget(), eGuiMessage_TextBoxValueDown);
	
	const float fNumericAddButtonsWidth = (mpInpClipPlaneHeight->GetInputWidget()->GetSize().y + 1) * 2;
	vPos.x += mpInpClipPlaneHeight->GetSize().x + fPadding + fNumericAddButtonsWidth;
	vPos.y = mpBClipNormalSwitch->GetLocalPosition().y;

	////////////////
	// Cull size (pos/neg)
	mpBClipPlaneCullSide = mpSet->CreateWidgetButton(vPos, fButtonSize, _W(""), mpGClipPlanes);
	mpBClipPlaneCullSide->AddCallback(eGuiMessage_ButtonPressed, this, kGuiCallback(InputCallback));
	mpBClipPlaneCullSide->SetToolTip(_W("Invert Clip-Plane Culled Side"));
	mpBClipPlaneCullSide->SetToolTipEnabled(true);

	vPos.x += mpBClipPlaneCullSide->GetSize().x + fPadding;

	////////////////
	// Active
	mpInpClipPlaneActive = CreateInputBool(0, _W("Active"), "", mpGClipPlanes);

	vPos.y = (fSpanY / 2) - (mpInpClipPlaneActive->GetInputWidget()->GetSize().y / 2);

	mpInpClipPlaneActive->SetPosition(vPos);

	vPos.x += mpInpClipPlaneActive->GetInputWidget()->GetSize().x + fPadding;

	///////////////
	//Group size
	mpGClipPlanes->SetSize(cVector2f(vPos.x, mpGClipPlanes->GetSize().y));

	return mpGClipPlanes;
}

//---------------------------------------------------------------

void iEditorWindowLowerToolbar::SetFocusedClipPlane(int alX)
{
	if(mpInpClipPlanes)
		mpInpClipPlanes->SetValue(alX);
}

//---------------------------------------------------------------

int iEditorWindowLowerToolbar::GetFocusedClipPlane()
{
	if(mpInpClipPlanes)
		return mpInpClipPlanes->GetValue();

	return -1;
}

//---------------------------------------------------------------

//---------------------------------------------------------------

void iEditorWindowLowerToolbar::OnUpdate(float afTimeStep)
{
	iEditorWorld* pWorld = mpEditor->GetEditorWorld();
	cEditorWindowViewport* pViewport = mpEditor->GetFocusedViewport();
	cEditorGrid* pGrid = pViewport->GetGrid();

	bool bCameraIsOrtho = pViewport->GetVCamera()->IsOrtho();
    
	float fSnapSeparation = pGrid->GetSnapSeparation();

	bool bCameraIsLockedToGrid = mpEditor->GetFlags(eEditorFlag_LockedToGrid);

	if(mpGridControlsGroup)
	{
		mpBPlaneSwitch->SetText(pGrid->GetPlaneString());
		mpBPlaneSwitch->SetEnabled(bCameraIsOrtho==false);
		
		mpInpPlaneHeight->SetValue(pGrid->GetHeight(), false);
		mpInpPlaneHeight->GetInputWidget()->SetEnabled(bCameraIsLockedToGrid);
		mpInpPlaneHeight->GetInputWidget()->SetToolTipEnabled(bCameraIsLockedToGrid);
		mpInpSnapSep->SetValue(fSnapSeparation, false);

		mpBSnap->SetPressed(mpEditor->GetFlags(eEditorFlag_SnapToGrid), false);
	}

	if(mpHandleLighting)
	{
		mpBGlobalAmbientLight->SetPressed(mpEditor->GetFlags(eEditorFlag_AmbientLightLit), false);
		mpBGlobalPointLight->SetPressed(mpEditor->GetFlags(eEditorFlag_PointLightLit), false);
	}

	if(mpHandleViewportControls)
	{
		mpBEnlargeViewport->SetPressed(mpEditor->GetFlags(eEditorFlag_ViewportEnlarged), false);
	}

	if(mpHandleCamera)
	{
		mpBCameraLockToGrid->SetEnabled(bCameraIsOrtho==false);
		mpBCameraLockToGrid->SetPressed(mpEditor->GetFlags(eEditorFlag_LockedToGrid), false);
	}

	if(mpGClipPlanes)
	{
		int lPrevIndex = mpInpClipPlanes->GetValue();
		tEditorClipPlaneVec& vClipPlanes = pWorld->GetClipPlanes();
		bool bClipPlaneNumUpdated = pWorld->ClipPlaneNumUpdated();
		if(bClipPlaneNumUpdated)
		{
			mpInpClipPlanes->ClearValues();
			for(int i=0;i<(int)vClipPlanes.size();++i)
				mpInpClipPlanes->AddValue(cString::ToStringW(i+1));

			int lIndex = -1;

			if(mbClipPlaneAdded)
			{
				mbClipPlaneAdded = false;
				lIndex = (int)vClipPlanes.size()-1;
			}
			if(mbClipPlaneRemoved)
			{
				mbClipPlaneRemoved = false;
				lIndex = lPrevIndex-1;
				if(lIndex<0 && vClipPlanes.empty()==false)
					lIndex=0;
			}

			mpInpClipPlanes->SetValue(lIndex, false);
		}
		UpdateClipPlaneControls();
	}
}

//---------------------------------------------------------------

bool iEditorWindowLowerToolbar::WindowSpecificInputCallback(iEditorInput* apInput)
{
	iEditorWorld* pWorld = mpEditor->GetEditorWorld();

	cEditorGrid* pGrid = mpEditor->GetFocusedViewport()->GetGrid();
	ePlaneNormal plane = pGrid->GetPlaneNormal();
	iEditorAction* pAction = NULL;

	int lClipPlaneIdx = -1;
	if(mpInpClipPlanes) lClipPlaneIdx = mpInpClipPlanes->GetValue();
	cEditorClipPlane* pClipPlane = pWorld->GetClipPlane(lClipPlaneIdx);

	if(apInput==mpInpPlaneHeight)
	{
		cVector3f vHeight = pGrid->GetHeights();
		vHeight.v[pGrid->GetPlaneNormal()] = mpInpPlaneHeight->GetValue();
		pAction = hplNew(cEditorActionPlaneChangeHeight,(pGrid, vHeight));
	}
	else if(apInput==mpInpSnapSep)
	{
		pAction = hplNew(cEditorActionGridChangeSnapSeparation,(pGrid, mpInpSnapSep->GetValue()));
	}
	else if(apInput==mpInpClipPlanes)
	{
		UpdateClipPlaneControls();
	}
	else if(apInput==mpInpClipPlaneHeight)
	{
		if(pClipPlane)
		{
			cVector3f vHeight = pClipPlane->GetHeights();
			vHeight.v[pClipPlane->GetPlaneNormal()] = mpInpClipPlaneHeight->GetValue();
			
			pAction = hplNew(cEditorActionClipPlaneSetHeight,(pWorld, lClipPlaneIdx, vHeight));
		}
	}
	else if(apInput==mpInpClipPlaneActive)
	{
		if(pClipPlane)
		{
			pAction = hplNew(cEditorActionClipPlaneSetActive,(pWorld, lClipPlaneIdx, mpInpClipPlaneActive->GetValue()));
		}
	}

	mpEditor->AddAction(pAction);

	return pAction!=NULL;
}

bool iEditorWindowLowerToolbar::InputCallback(iWidget* apWidget, const cGuiMessageData& aData)
{
	/*tString sWidgetName = apWidget ? apWidget->GetName() : "NULL";
	tString sMessageType = cString::ToString(aData.mMessage);

	Log("InputCallback: Widget = %s, Message = %s\n", sWidgetName.c_str(), sMessageType.c_str());*/

	iEditorWorld* pWorld = mpEditor->GetEditorWorld();

	cEditorGrid* pGrid = mpEditor->GetFocusedViewport()->GetGrid();
	float fSnap = pGrid->GetSnapSeparation();
	float fHeight = pGrid->GetHeight();

	int lClipPlaneIdx = -1;
	cEditorClipPlane* pClipPlane = NULL;
	if(mpGClipPlanes)
	{
		lClipPlaneIdx = mpInpClipPlanes->GetValue();
		pClipPlane = pWorld->GetClipPlane(lClipPlaneIdx);
	}

	iEditorAction* pAction = NULL;

	///////////////////////////
	// Enlarge Viewport
	if(apWidget==mpBEnlargeViewport)
	{
		bool bEnlarged = mpEditor->GetFlags(eEditorFlag_ViewportEnlarged);
		mpEditor->SetFlags(eEditorFlag_ViewportEnlarged, !bEnlarged);
	}
	///////////////////////////
	// GridPlane switch button
	else if(apWidget==mpBPlaneSwitch)
	{
		int currentPlane = (int)pGrid->GetPlaneNormal();
		currentPlane = ((currentPlane+1) %(int)ePlaneNormal_LastEnum);

		pAction = hplNew(cEditorActionPlaneChangeNormal,(pGrid,(ePlaneNormal) currentPlane));
	}
	///////////////////////////
	// Grid snap button
	else if(apWidget==mpBSnap)
	{
		bool bLocked = mpEditor->GetFlags(eEditorFlag_SnapToGrid);
		mpEditor->SetFlags(eEditorFlag_SnapToGrid, !bLocked);
	}
	///////////////////////////
	// Editor Lights
	else if (apWidget == mpBGlobalAmbientLight || apWidget == mpBGlobalPointLight)
	{
		bool lLitAmb = mpEditor->GetFlags(eEditorFlag_AmbientLightLit);
		bool lLitPnt = mpEditor->GetFlags(eEditorFlag_PointLightLit);

		//Shortcut
		if(aData.mKeyPress.mKey == eKey_A)
		{
			if (!lLitAmb && !lLitPnt)			//BOTH OFF 
			{
				mpEditor->SetFlags(eEditorFlag_AmbientLightLit, true);
			}
			else if (lLitAmb && !lLitPnt)		//ONLY AMB
			{
				mpEditor->SetFlags(eEditorFlag_PointLightLit, true);
			}
			else if (!lLitAmb && lLitPnt)		//ONLY PNT
			{
				mpEditor->SetFlags(eEditorFlag_PointLightLit, false);
			}
			else if (lLitAmb && lLitPnt)		//BOTH ON
			{
				mpEditor->SetFlags(eEditorFlag_AmbientLightLit, false);
			}
		}
		//Normal
		else
		{
			if(apWidget == mpBGlobalAmbientLight)
				mpEditor->SetFlags(eEditorFlag_AmbientLightLit, !lLitAmb);
			else
				mpEditor->SetFlags(eEditorFlag_PointLightLit, !lLitPnt);
		}
	}
	///////////////////////////
	// Camera lock to grid button
	else if(apWidget==mpBCameraLockToGrid)
	{
		bool bLockedTG = mpEditor->GetFlags(eEditorFlag_LockedToGrid);
		mpEditor->SetFlags(eEditorFlag_LockedToGrid, !bLockedTG);
	}
	else if(apWidget==mpBCameraFocusOnSelection)
	{
		pAction = mpEditor->CreateFocusOnSelectionAction();
	}
	else if(apWidget==mpBAddClipPlane)
	{
		mbClipPlaneAdded = true;
		pAction = hplNew(cEditorActionClipPlaneAdd,(mpEditor->GetEditorWorld()));
	}
	else if(apWidget==mpBRemClipPlane)
	{
		mbClipPlaneRemoved = true;
		if(lClipPlaneIdx!=-1)
		{
			mbClipPlaneVecUpdated = true;
			pAction = hplNew(cEditorActionClipPlaneRemove,(pWorld, lClipPlaneIdx));
		}
	}

	else if(apWidget==mpBClipNormalSwitch)
	{
		if(pClipPlane)
		{
			int currentPlane = (int)pClipPlane->GetPlaneNormal();
			currentPlane = ((currentPlane+1) %(int)ePlaneNormal_LastEnum);

			pAction = hplNew(cEditorActionClipPlaneSetNormal,(pWorld, lClipPlaneIdx, currentPlane));
		}
	}
	else if(apWidget==mpBClipPlaneCullSide)
	{
		if(pClipPlane)
		{
			pAction = hplNew(cEditorActionClipPlaneSetCullingOnPositiveSide,(pWorld, lClipPlaneIdx, !pClipPlane->GetCullingOnPositiveSide()));
		}
	}
	
	mpEditor->AddAction(pAction);

	return true;
}
kGuiCallbackDeclaredFuncEnd(iEditorWindowLowerToolbar,InputCallback);

//---------------------------------------------------------------

void iEditorWindowLowerToolbar::UpdateClipPlaneControls()
{
	if(mpGClipPlanes)
	{
		int lPlaneIdx = mpInpClipPlanes->GetValue();
		iEditorWorld* pWorld = mpEditor->GetEditorWorld();
	
		cEditorClipPlane* pPlane = pWorld->GetClipPlane(lPlaneIdx);
		bool bEnabled = (pPlane!=NULL);

		mpInpClipPlaneHeight->GetHandle()->SetEnabled(bEnabled);
		mpBClipNormalSwitch->SetEnabled(bEnabled);
		mpBClipPlaneCullSide->SetEnabled(bEnabled);
		mpInpClipPlaneActive->GetHandle()->SetEnabled(bEnabled);

        if(pPlane)
		{
			mpInpClipPlaneHeight->SetValue(pPlane->GetHeight(),false);
			mpBClipNormalSwitch->SetText(pPlane->GetPlaneString());
			mpBClipPlaneCullSide->SetText(pPlane->GetCullingOnPositiveSide()?_W("Pos"):_W("Neg"));
			mpInpClipPlaneActive->SetValue(pPlane->IsActive(), false);
		}
	}

}

//---------------------------------------------------------------

//---------------------------------------------------------------
