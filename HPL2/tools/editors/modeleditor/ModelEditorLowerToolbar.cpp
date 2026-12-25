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

#include "ModelEditorLowerToolbar.h"

#include "ModelEditor.h"

#include "../common/EditorActionHandler.h"

#include "../common/EditorWindowViewport.h"
#include "../common/EditorGrid.h"
#include "../common/EditorActionMisc.h"

#include "ModelEditorWindowPhysicsTest.h"

//---------------------------------------------------------------

//////////////////////////////////////////////////////////////////
// CONSTRUCTORS
//////////////////////////////////////////////////////////////////

//---------------------------------------------------------------

cModelEditorLowerToolbar::cModelEditorLowerToolbar(iEditorBase* apEditor) : iEditorWindowLowerToolbar(apEditor)
{
	mpTestWindow = NULL;
}

//---------------------------------------------------------------

cModelEditorLowerToolbar::~cModelEditorLowerToolbar()
{
}

//---------------------------------------------------------------

//////////////////////////////////////////////////////////////////
// PUBLIC METHODS
//////////////////////////////////////////////////////////////////

//---------------------------------------------------------------

void cModelEditorLowerToolbar::OnInitLayout()
{
	SetSize(cVector2f(
		mpEditor->GetLayoutVec2f(eLayoutVec2_ViewportAreaSize).x,
		mvScreenSize.y - (mpEditor->GetLayoutVec2f(eLayoutVec2_ViewportAreaSize).y + mpEditor->GetLayoutVec3f(eLayoutVec3_ViewportAreaPos).y)));

	const float fPadding = mpEditor->GetUserInterfacePadding();
	cVector3f vPos = cVector3f(fPadding, fPadding, 0.1f);

	//Grid
	iWidget* pHandle = AddGridControls();
	pHandle->SetPosition(vPos);
	vPos.x += pHandle->GetSize().x + fPadding;

	//Viewport
	pHandle = AddViewportControls();
	pHandle->SetPosition(vPos);
	vPos.x += pHandle->GetSize().x + fPadding;
	
	//test
	{
		const float fButtonSize = GetSize().y - (fPadding * 2);
		bool bInv;
		cGuiGfxElement* pImg = mpSet->GetGui()->CreateSkinSpecificGfx("button_test.tga", mpEditor->GetSkinGuiFolder(), eGuiMaterial_Alpha, bInv);
		pImg->SetActiveSize(fButtonSize * (2.0f / 3.0f));

		mpButtonTest = mpSet->CreateWidgetButton(vPos, fButtonSize, _W(""), mpBGFrame,true);
		mpButtonTest->AddCallback(eGuiMessage_ButtonPressed, this, kGuiCallback(ButtonPressed));
		mpButtonTest->SetImage(pImg);
		mpButtonTest->SetInvertGraphics(bInv);
		mpButtonTest->SetToolTip(_W("Model Test (CTRL+SPACE)"));
		mpButtonTest->SetToolTipEnabled(true);
		mpButtonTest->SetGlobalKeyPressListener(true);
		mpSet->AddGlobalShortcut(eKeyModifier_Ctrl, eKey_Space, mpButtonTest, eGuiMessage_ButtonPressed);

		pHandle = mpButtonTest;
		vPos.x += pHandle->GetSize().x+fPadding;
	}

	//lights
	const float fButtonPadding = fPadding * 0.25f;
	pHandle = AddLightingControls();
	pHandle->SetPosition(vPos);
	vPos.x += pHandle->GetSize().x + fButtonPadding;
	
	//cam
	pHandle = AddCameraControls();
	pHandle->SetPosition(vPos);
}

//---------------------------------------------------------------

//////////////////////////////////////////////////////////////////
// PROTECTED METHODS
//////////////////////////////////////////////////////////////////

//---------------------------------------------------------------

bool cModelEditorLowerToolbar::ButtonPressed(iWidget* apWidget, const cGuiMessageData& aData)
{
	if (apWidget == mpButtonTest)
	{
		static_cast<cModelEditor*>(mpEditor)->ToggleTestWindow();
	}

	return true;
}
kGuiCallbackDeclaredFuncEnd(cModelEditorLowerToolbar, ButtonPressed);

//---------------------------------------------------------------

void cModelEditorLowerToolbar::OnUpdate(float afTimeStep)
{
	iEditorWindowLowerToolbar::OnUpdate(afTimeStep);

	mpButtonTest->SetPressed(mpEditor->GetFlags(eModelEditorFlag_TestWindowActive), false);
}


//---------------------------------------------------------------
