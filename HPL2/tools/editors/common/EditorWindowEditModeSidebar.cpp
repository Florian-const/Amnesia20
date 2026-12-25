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

#include "EditorWindowEditModeSidebar.h"
#include "EditorBaseClasses.h"
#include "EditorEditMode.h"

//----------------------------------------------------------------

iEditorWindowEditModeSidebar::iEditorWindowEditModeSidebar(iEditorBase* apEditor) : iEditorWindow(apEditor,"Edit Mode Sidebar")
{
}

//----------------------------------------------------------------

iEditorWindowEditModeSidebar::~iEditorWindowEditModeSidebar()
{
}

//----------------------------------------------------------------

void iEditorWindowEditModeSidebar::OnInitLayout()
{
	const float fPadding = mpEditor->GetUserInterfacePadding();
	cVector3f vPos = cVector3f(fPadding, fPadding,0.1f);
	float fButtonSize = mpEditor->GetLayoutVec3f(eLayoutVec3_ViewportAreaPos).x - (fPadding *2);
	eKey key = eKey_1;
	int lKeyMod = 0;

	tEditorEditModeVec& vEditModes = mpEditor->GetEditModes();
	for(int i=0;i<(int)vEditModes.size();++i)
	{
		bool bInv = false;
		iEditorEditMode* pEditMode = vEditModes[i];
		tString sEditModeName = pEditMode->GetName();

		if (sEditModeName == "Combine") continue;

		tString sFilename = cString::ToLowerCase(cString::ReplaceCharTo(sEditModeName, " ", ""));
		cGuiGfxElement* pImg = mpSet->GetGui()->CreateSkinSpecificGfx("/editmode_" + sFilename + ".tga", mpEditor->GetSkinGuiFolder(), eGuiMaterial_Alpha, bInv);
		pImg->SetActiveSize(fButtonSize*(2.0f/3.0f));

		cWidgetButton* pButton = mpSet->CreateWidgetButton(vPos, fButtonSize, _W(""), mpBGFrame, true);
		pButton->AddCallback(eGuiMessage_ButtonPressed, this, kGuiCallback(Button_Pressed));
		mpSet->AddGlobalShortcut(lKeyMod, key, pButton, eGuiMessage_ButtonPressed);
		pButton->SetUserData(pEditMode);
		pButton->SetImage(pImg);
		pButton->SetInvertGraphics(bInv);

		tWString sTooltip = cString::ToStringW(key - eKey_0);

		if (lKeyMod != 0)
		{
			if (lKeyMod == eKeyModifier_Shift)
				sTooltip = _W("Shift+") + sTooltip;
		}

		sTooltip = cString::To16Char(pEditMode->GetName()) + _W(" (") + sTooltip + _W(")");
		pButton->SetToolTip(sTooltip);

		mvEditModeButtons.push_back(pButton);

		vPos.y += fButtonSize + fPadding * 0.5f;

		////////////////
		// Assign key
		key = (eKey)(key + 1);

		if (key > eKey_9)
		{
			key = eKey_1;

			if (lKeyMod == 0)
				lKeyMod = (int)eKeyModifier_Shift;
			else
				lKeyMod = 0;
		}
	}

	SetSize(cVector2f(
		fButtonSize + (fPadding *2), 
		vPos.y + fPadding)
	);
}

//----------------------------------------------------------------

bool iEditorWindowEditModeSidebar::Button_Pressed(iWidget* apWidget, const cGuiMessageData& aData)
{
	if(iEditorEditMode *pCurrent = mpEditor->GetCurrentEditMode())
	mpEditor->SetPreviousEditMode(pCurrent);
	mpEditor->SetCurrentEditMode((iEditorEditMode*)apWidget->GetUserData());
	mpEditor->SetLayoutNeedsUpdate(true);

	return true;
}
kGuiCallbackDeclaredFuncEnd(iEditorWindowEditModeSidebar, Button_Pressed);

//----------------------------------------------------------------

void iEditorWindowEditModeSidebar::OnUpdate(float afTimeStep)
{
	iEditorEditMode* pEditMode = mpEditor->GetCurrentEditMode();
	for(int i=0; i<(int)mvEditModeButtons.size(); ++i)
	{
		bool bPressed = (pEditMode==(iEditorEditMode*)mvEditModeButtons[i]->GetUserData());

		mvEditModeButtons[i]->SetPressed(bPressed, false);
	}
}


//----------------------------------------------------------------
