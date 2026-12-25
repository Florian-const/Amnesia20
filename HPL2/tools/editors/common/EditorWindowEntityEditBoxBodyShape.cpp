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

#include "EditorWindowEntityEditBoxBodyShape.h"

#include "EntityWrapperBodyShape.h"
#include "EntityWrapperBody.h"


#include "EditorEditModeSelect.h"
#include "EditorSelection.h"

#include "EditorWorld.h"
#include "EditorActionEntity.h"
#include "EditorActionsBodies.h"

//----------------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////////
// CONSTRUCTORS
//////////////////////////////////////////////////////////////////////////////

//----------------------------------------------------------------------------

cEditorWindowEntityEditBoxBodyShape::cEditorWindowEntityEditBoxBodyShape(cEditorEditModeSelect* apEditMode, cEntityWrapperBodyShape* apObject) : cEditorWindowEntityEditBox(apEditMode,apObject)
{
	mpEntity = apObject;
}

//----------------------------------------------------------------------------

cEditorWindowEntityEditBoxBodyShape::~cEditorWindowEntityEditBoxBodyShape()
{
	
}

//----------------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////////
// PUBLIC METHODS
//////////////////////////////////////////////////////////////////////////////

//----------------------------------------------------------------------------

void cEditorWindowEntityEditBoxBodyShape::Create()
{
	const float fPadding = mpEditor->GetUserInterfacePadding();
	const float fTabLabelWidth = (mpTabs->GetSize().x - (fPadding * 2)) / 2;

	////////////////////////////////////////
	// Properties in Tab 'General'
	mpTabGeneral = mpTabs->AddTab(_W("General"));
	mpTabGeneral->GetTabLabel()->SetSize(cVector2f(fTabLabelWidth, mpTabGeneral->GetTabLabel()->GetSize().y));

	AddPropertyName(mpTabGeneral);
	AddPropertyPosition(mpTabGeneral);
	AddPropertyRotation(mpTabGeneral);
	AddPropertyScale(mpTabGeneral);

	cVector3f vPos = cVector3f(fPadding, fPadding,0.1f);
	mpInpName->SetPosition(vPos);
	vPos.y += mpInpName->GetSize().y + fPadding;
	mpInpPosition->SetPosition(vPos);
	vPos.y += mpInpPosition->GetSize().y + fPadding;
	mpInpRotation->SetPosition(vPos);
	vPos.y += mpInpRotation->GetSize().y + fPadding;
	mpInpScale->SetPosition(vPos);
	vPos.y += mpInpScale->GetSize().y + fPadding;

    ////////////////////////////////////////
	// Properties in Tab 'Specific'
	mpTabBodyShape = mpTabs->AddTab(_W("Shape"));
	mpTabBodyShape->GetTabLabel()->SetSize(cVector2f(fTabLabelWidth, mpTabBodyShape->GetTabLabel()->GetSize().y));

	AddButtonBody(mpTabBodyShape);
}

//----------------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////////
// PROTECTED METHODS
//////////////////////////////////////////////////////////////////////////////

//----------------------------------------------------------------------------

void cEditorWindowEntityEditBoxBodyShape::OnUpdate(float afTimeStep)
{
	cEditorWindowEntityEditBox::OnUpdate(afTimeStep);
}

//----------------------------------------------------------------------------

void cEditorWindowEntityEditBoxBodyShape::AddButtonBody(cWidgetTab* apParentTab)
{
	const float fPadding = mpEditor->GetUserInterfacePadding();
	cVector3f vPos = cVector3f(fPadding, fPadding,0.1f);
	
	const cVector2f vButtonSize = cVector2f(apParentTab->GetSize().x - (fPadding * 2), mpSkin->GetFont(eGuiSkinFont_Default)->mvSize.y * 2);
	const tWStringVec vText = { _W("Create Body") , _W("Detach from body") };

	for(int i=0; i<2; ++i)
	{
		vPos.y += (fPadding + vButtonSize.y) * i;
		mvButtons[i] = mpSet->CreateWidgetButton(vPos,vButtonSize, vText[i], apParentTab);
		mvButtons[i]->AddCallback(eGuiMessage_ButtonPressed, this, kGuiCallback(Button_OnPressed));
	}
}

//----------------------------------------------------------------------------

bool cEditorWindowEntityEditBoxBodyShape::Button_OnPressed(iWidget* apWidget, const cGuiMessageData& aData)
{
	cEntityWrapperBody* pParentBody = mpEntity->GetParentBody();
	iEditorWorld* pWorld = mpEditor->GetEditorWorld();
	tIntList& lstShapeIDs = mpEditor->GetSelection()->GetEntityIDs();

	iEditorAction* pAction = NULL;

	if(apWidget==mvButtons[0])
	{
		if(pParentBody!=NULL)
			return true;

		pAction = mpEntity->CreateActionCreateBody();
	}
	else if(apWidget==mvButtons[1])
	{
		if(pParentBody==NULL)
			return true;

		pAction = hplNew(cEditorActionBodyRemoveShapes,(pWorld, lstShapeIDs));
	}

	mpEditor->AddAction(pAction);
	return true;
}
kGuiCallbackDeclaredFuncEnd(cEditorWindowEntityEditBoxBodyShape,Button_OnPressed);

//----------------------------------------------------------------------------
