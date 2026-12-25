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

#include "EditorWindowEntityEditBox.h"

#include "EditorWorld.h"
#include "EditorGrid.h"
#include "EntityWrapper.h"

#include "EditorSelection.h"
#include "EditorActionSelection.h"
#include "EditorActionEntity.h"
#include "EditorActionsBodies.h"
#include "EditorHelper.h"

#include "EntityWrapperBodyShape.h"

#include <algorithm>


//----------------------------------------------------------------------------

int cEditorWindowEntityEditBox::mLastEditedType = -1;
int cEditorWindowEntityEditBox::mCurrentEditedType = -1;
int cEditorWindowEntityEditBox::mlLastTabOpened = -1;

//----------------------------------------------------------------------------

cEditorWindowEntityEditBox::cEditorWindowEntityEditBox(cEditorEditModeSelect* apEditMode,iEntityWrapper* apEntity) : iEditModeWindow(apEditMode)
{
	mpEditMode = apEditMode;
	mpEntity = apEntity;
	if(mpEntity)
		mCurrentEditedType = mpEntity->GetTypeID();
	else
		mCurrentEditedType = -1;
    
	mpTabs = NULL;

	mpInpName = NULL;
	mpInpTag = NULL;
	mpInpActive = NULL;
	mpInpPosition = NULL;
	mpInpScale = NULL;
	mpInpRotation = NULL;

	mpChildHighlighter = NULL;
}

cEditorWindowEntityEditBox::~cEditorWindowEntityEditBox()
{
	if(mpChildHighlighter)
	{
		hplDelete(mpChildHighlighter);
	}
}

//----------------------------------------------------------------------------

void cEditorWindowEntityEditBox::SetUpGeneralTab()
{
	if(mpEntity==NULL)
		return;

/*	cVector3f vPos = cVector3f(10,10,0.1f);
	if(mpInpName)
	{
		mpInpName->SetPosition(vPos);
		vPos.y += mpInpName->GetSize().y+5;
	}
	if(mpInpTag)
	{
		mpInpTag->SetPosition(vPos);
		vPos.y += mpInpTag->GetSize().y+5;
	}
	if(mpInpActive)
	{
		mpInpActive->SetPosition(vPos);
		vPos.y += mpInpActive->GetSize().y+5;
	}
	if(mpInpPosition)
	{
		mpInpPosition->SetPosition(vPos);
		vPos.y += mpInpPosition->GetSize().y+5;
	}
	if(mpInpScale)
	{
		mpInpScale->SetPosition(vPos);
		vPos.y += mpInpScale->GetSize().y+5;
	}
	if(mpInpRotation)
	{
		mpInpRotation->SetPosition(vPos);
		vPos.y += mpInpRotation->GetSize().y+5;
	}

	mvStartFramePos = vPos;*/
}

//----------------------------------------------------------------------------



void cEditorWindowEntityEditBox::AddPropertyName(cWidgetTab* apParentTab)
{
	const float fTextInputWidthReserve = (mpEditor->GetUserInterfacePadding() * 2) + mpSkin->GetAttribute(eGuiSkinAttribute_SliderButtonSize).x;
	mpInpName = CreateInputString(0, _W("Name"),"", apParentTab, apParentTab->GetSize().x - fTextInputWidthReserve);
	mpInpName->SetCanEdit(mpEntity->IsRenameable());
}

//----------------------------------------------------------------------------

void cEditorWindowEntityEditBox::AddPropertyPosition(cWidgetTab* apParentTab)
{
	const float fTextInputWidthReserve = (mpEditor->GetUserInterfacePadding() * 2) + mpSkin->GetAttribute(eGuiSkinAttribute_SliderButtonSize).x;

	tWStringList lstLabels;
	lstLabels.push_back(_W("X "));
	lstLabels.push_back(_W("Y "));
	lstLabels.push_back(_W("Z "));

	float fTwoCharWidth = apParentTab->GetDefaultFontType()->GetLength(apParentTab->GetDefaultFontSize(), _W("AA"));
	const float fTextBoxWidth = apParentTab->GetSize().x - (fTextInputWidthReserve + fTwoCharWidth);

	mpInpPosition = CreateInputVec3(0, _W("Position"), "", apParentTab, fTextBoxWidth, lstLabels,
									eEditorInputLayoutStyle_ColumnLabelOnTop, mpEditor->GetGrid()->GetSnapSeparation());
	mpInpPosition->SetDecimals(3);
	mpInpPosition->SetCanEdit(mpEntity->CanTranslate());
}

//----------------------------------------------------------------------------

void cEditorWindowEntityEditBox::AddPropertyRotation(cWidgetTab* apParentTab)
{
	const float fTextInputWidthReserve = (mpEditor->GetUserInterfacePadding() * 2) + mpSkin->GetAttribute(eGuiSkinAttribute_SliderButtonSize).x;

	tWStringList lstLabels;
	lstLabels.push_back(_W("X "));
	lstLabels.push_back(_W("Y "));
	lstLabels.push_back(_W("Z "));

	float fTwoCharWidth = apParentTab->GetDefaultFontType()->GetLength(apParentTab->GetDefaultFontSize(), _W("AA"));
	const float fTextBoxWidth = apParentTab->GetSize().x - (fTextInputWidthReserve + fTwoCharWidth);

	mpInpRotation = CreateInputVec3(0, _W("Rotation"), "", apParentTab, fTextBoxWidth, lstLabels,
									eEditorInputLayoutStyle_ColumnLabelOnTop,
									cMath::ToDeg(cEditorSelection::GetRotateSnap()));
	mpInpRotation->SetDecimals(3);
	mpInpRotation->SetCanEdit(mpEntity->CanRotate());
}

//----------------------------------------------------------------------------

void cEditorWindowEntityEditBox::AddPropertyScale(cWidgetTab* apParentTab)
{
	const float fTextInputWidthReserve = (mpEditor->GetUserInterfacePadding() * 2) + mpSkin->GetAttribute(eGuiSkinAttribute_SliderButtonSize).x;

	tWStringList lstLabels;
	lstLabels.push_back(_W("X "));
	lstLabels.push_back(_W("Y "));
	lstLabels.push_back(_W("Z "));

	float fTwoCharWidth = apParentTab->GetDefaultFontType()->GetLength(apParentTab->GetDefaultFontSize(), _W("AA"));
	const float fTextBoxWidth = apParentTab->GetSize().x - (fTextInputWidthReserve + fTwoCharWidth);

	mpInpScale = CreateInputVec3(0, _W("Scale"), "", apParentTab, fTextBoxWidth, lstLabels,
									eEditorInputLayoutStyle_ColumnLabelOnTop, 
									cEditorSelection::GetScaleSnap());
	mpInpScale->SetDecimals(3);
	mpInpScale->SetCanEdit(mpEntity->CanScale());
}

//----------------------------------------------------------------------------

void cEditorWindowEntityEditBox::AddPropertyActive(cWidgetTab* apParentTab)
{
	mpInpActive = CreateInputBool(0, _W("Active"), "", apParentTab);
}

//----------------------------------------------------------------------------

void cEditorWindowEntityEditBox::AddPropertySetAttachments(cWidgetTab* apParentTab)
{
	const float fPadding = mpEditor->GetUserInterfacePadding();
	const float fInputWidth = apParentTab->GetSize().x - (fPadding * 2);
	const float fFontY = mpSkin->GetFont(eGuiSkinFont_Default)->mvSize.y;

	cVector3f vPos = cVector3f(fPadding, fPadding,0.1f);

	mpChildHighlighter = hplNew(cEntitySelectorHighlighter,(mpEditMode));
	mpChildHighlighter->SetMouseUpCallback(this, kGuiCallback(Child_OnPick));

	////////////////
	// Filter buttons
	const tIntVec& vFilters = mpEntity->GetAttachableTypes();
	
	const float fButtonPad = fPadding * 0.25f;
	const float fButtonSize = cMath::Max((fInputWidth - (fButtonPad * vFilters.size()-1)) / vFilters.size(), fFontY * 1.25f);

	for(int i=0;i<(int)vFilters.size();++i)
	{
		iEntityWrapperType* pType = this->mpEditor->GetEditorWorld()->GetEntityTypeByID(vFilters[i]);
		cWidgetButton* pButton = mpSet->CreateWidgetButton(vPos, fButtonSize, _W(""), apParentTab);
		pButton->SetToggleable(true);
		pButton->SetUserValue(pType->GetID());
		pButton->SetText(cString::SubW(pType->GetName(),0,2));
		pButton->SetToolTip(pType->GetName());
		pButton->AddCallback(eGuiMessage_ButtonPressed, this, kGuiCallback(InputCallback));
		pButton->SetPressed(true);
		vPos.x += (fButtonSize + fButtonPad);

		/////////////////
		// Advance row (if needed. likely not.)
		if(vPos.x > fInputWidth)
		{
			vPos.y += (fButtonSize + fButtonPad);
			vPos.x = fPadding;
		}

		mvBAttachFilters.push_back(pButton);
	}
	vPos.y = mvBAttachFilters.back()->GetLocalPosition().y + fButtonSize + fPadding;
	vPos.x = fPadding;
	
	/////////////////
	// Attach / Clear
	mpBEditAttachments = mpSet->CreateWidgetButton(vPos, cVector2f(fInputWidth, fFontY * 2), _W("Add Attachments"), apParentTab);
	mpBEditAttachments->AddCallback(eGuiMessage_ButtonPressed, this, kGuiCallback(InputCallback));
	vPos.y += mpBEditAttachments->GetSize().y + fPadding;

	mpBClearAttachments = mpSet->CreateWidgetButton(vPos, cVector2f(fInputWidth, fFontY * 2), _W("Clear Attachments"), apParentTab);
	mpBClearAttachments->AddCallback(eGuiMessage_ButtonPressed, this, kGuiCallback(InputCallback));
}

//----------------------------------------------------------------------------

bool cEditorWindowEntityEditBox::InputCallback(iWidget* apWidget, const cGuiMessageData& aData)
{
	int lID = mpEntity->GetID();
	iEditorAction* pAction = NULL;
	iEditorWorld* pWorld = mpEditor->GetEditorWorld();

	if(apWidget == mpBEditAttachments)
	{
		// TODO : This is quite temp, but works now
		if (mpEditMode->GetCurrentEntitySelector() == mpChildHighlighter)
		{
			mpEditMode->SetCurrentEntitySelector(NULL);
			mpBEditAttachments->SetText(_W("Attach"));

			if (mlstAttachedChildren != mpEntity->GetChildren())
			{
				tIntList lstNormalChildIDs;
				tIntList lstBodyShapeIDs;

				tEntityWrapperListIt it = mlstAttachedChildren.begin();
				for (; it != mlstAttachedChildren.end(); ++it)
				{
					iEntityWrapper* pChild = *it;
					if (pChild == NULL)
						continue;

					if (mpEntity->GetTypeID() == eEditorEntityType_Body &&
						pChild->GetTypeID() == eEditorEntityType_BodyShape)
					{
						cEntityWrapperBodyShape* pShape = (cEntityWrapperBodyShape*)pChild;

						if (pShape->HasParentBody() == false)
							lstBodyShapeIDs.push_back(pShape->GetID());
					}
					else
					{
						lstNormalChildIDs.push_back(pChild->GetID());
					}
				}

				cEditorActionCompoundAction* pCompoundAction = hplNew(cEditorActionCompoundAction, ("Attach"));

				if (lstNormalChildIDs.empty() == false)
					pCompoundAction->AddAction(hplNew(cEditorActionEntityAttachChildren,(pWorld, lID, lstNormalChildIDs)));

				if (lstBodyShapeIDs.empty() == false)
					pCompoundAction->AddAction(hplNew(cEditorActionBodyAddShapes,(pWorld, lID, lstBodyShapeIDs)));

				if (lstNormalChildIDs.empty() == false || lstBodyShapeIDs.empty() == false)
					pAction = pCompoundAction;
				else
					hplDelete(pCompoundAction);
			}

			mpChildHighlighter->Reset();
			mlstAttachedChildren.clear();
		}
		else
		{
			if(mpChildHighlighter->IsAtLeastOneFilterActive())
			{
				mpBEditAttachments->SetText(_W("Done"));
				mpEditMode->SetCurrentEntitySelector(mpChildHighlighter);
				mlstAttachedChildren = mpEntity->GetChildren();
				mpChildHighlighter->SetHighlightedEntities(mlstAttachedChildren);
			}
			else
			{
				mpEditor->ShowMessageBox(_W("Warning"), _W("Activate at least one filter."), _W("OK"),_W(""),NULL,NULL);
			}
		}
	}
	else if(apWidget==mpBClearAttachments)
	{
		pAction = hplNew( cEditorActionEntityAttachChildren, (pWorld, lID, tIntList()));
	}
	else
	{
		for (int i = 0; i < (int)mvBAttachFilters.size(); ++i)
		{
			cWidgetButton* pButton = mvBAttachFilters[i];
			if (apWidget == pButton)
			{
				eEditorEntityType type = (eEditorEntityType)pButton->GetUserValue();
				mpChildHighlighter->GetFilter()->SetTypeFilter(type, pButton->IsPressed());

				if (mpChildHighlighter->IsAtLeastOneFilterActive() == false)
				{
					mpEditor->ShowMessageBox(_W("Warning"), _W("Activate at least one filter."), _W("OK"), _W(""), NULL,NULL);
					pButton->SetPressed(true);
					mpChildHighlighter->GetFilter()->SetTypeFilter(type, true);
				}

				mpEditor->SetLayoutNeedsUpdate(true);
				break;
			}
		}
	}

	if (pAction) mpEditor->AddAction(pAction);

	return true;
}
kGuiCallbackDeclaredFuncEnd(cEditorWindowEntityEditBox, InputCallback);

//----------------------------------------------------------------------------
//----------------------------------------------------------------------------

void cEditorWindowEntityEditBox::OnInitLayout()
{	
	////////////////////
	const float fPadding = mpEditor->GetUserInterfacePadding();
	float fStartY = 620;
	tEditorWindowList lstWindows = mpEditor->GetWindowsList();
	for (tEditorWindowList::iterator it = lstWindows.begin(); it != lstWindows.end(); ++it)
	{
		iEditorWindow* pWindow = *it;
		if (pWindow && pWindow->GetName() == "Select Edit Mode Window")
			fStartY = pWindow->GetPosition().y + pWindow->GetSize().y;
	}

	cVector2f vScreenSize = mpEditor->GetEngine()->GetGraphics()->GetLowLevel()->GetScreenSizeFloat();
	cVector2f vBackgroundFrameSize;
	vBackgroundFrameSize.x = vScreenSize.x - (mpEditor->GetLayoutVec3f(eLayoutVec3_ViewportAreaPos).x + mpEditor->GetLayoutVec2f(eLayoutVec2_ViewportAreaSize).x);
	vBackgroundFrameSize.y = vScreenSize.y - fStartY;

	////////////////////

	mpBGFrame->SetSize(vBackgroundFrameSize);
	mpTabs = mpSet->CreateWidgetTabFrame(cVector3f(fPadding, fPadding, 0.1f), cVector2f(vBackgroundFrameSize.x - (fPadding * 2), vBackgroundFrameSize.y - (fPadding *2)),_W(""), mpBGFrame);

	Create();
}

//----------------------------------------------------------------------------

void cEditorWindowEntityEditBox::OnUpdate(float afTimeStep)
{
	if(mpEntity==NULL)return;

	if(mpInpName)
		mpInpName->SetValue(cString::To16Char(mpEntity->GetName()),false);
	if(mpInpTag)
		mpInpTag->SetValue(cString::To16Char(mpEntity->GetTag()), false);
	if(mpInpActive)
		mpInpActive->SetValue(mpEntity->IsActive(), false);

	if(mpInpPosition)
		mpInpPosition->SetValue(mpEntity->GetPosition(), false);
	if(mpInpRotation)
	{
		cVector3f vRot = mpEntity->GetRotation();
		vRot.x = cMath::ToDeg(vRot.x);
		vRot.y = cMath::ToDeg(vRot.y);
		vRot.z = cMath::ToDeg(vRot.z);
		mpInpRotation->SetValue(vRot, false);
	}
	if(mpInpScale)
		mpInpScale->SetValue(mpEntity->GetScale(), false);

	if(mpChildHighlighter)
	{
		for(int i=0;i<(int)mvBAttachFilters.size();++i)
		{
			cWidgetButton* pButton = mvBAttachFilters[i];
			if(pButton)
				pButton->SetPressed(mpChildHighlighter->GetFilter()->GetTypeFilter((eEditorEntityType)pButton->GetUserValue()), false);
		}
	}
}

//----------------------------------------------------------------------------

void cEditorWindowEntityEditBox::OnSetActive(bool abX)
{
	if(abX)
	{
		if(mCurrentEditedType!=-1 && 
			mLastEditedType==mCurrentEditedType)
			mpTabs->SetTabOnTopByIndex(mlLastTabOpened);
	}
	else
	{
		mLastEditedType = mCurrentEditedType;
		mlLastTabOpened = mpTabs?mpTabs->GetTabOnTopIndex():-1;
	}
}

//----------------------------------------------------------------------------

bool cEditorWindowEntityEditBox::Child_OnPick(iWidget* apWidget, const cGuiMessageData& aData)
{
	iEntityWrapper* pEnt = mpChildHighlighter->GetPickedEntity();
	if(pEnt==NULL)
		return InputCallback(mpBEditAttachments, cGuiMessageData());

	tEntityWrapperListIt it = find(mlstAttachedChildren.begin(), mlstAttachedChildren.end(), pEnt);
	if(it!=mlstAttachedChildren.end())
	{
		mpChildHighlighter->RemoveHighlightedEntity(*it);
		mlstAttachedChildren.erase(it);
	}
	else
	{
		mpChildHighlighter->AddHighlightedEntity(pEnt);
		mlstAttachedChildren.push_back(pEnt);
	}
	return true;
}
kGuiCallbackDeclaredFuncEnd(cEditorWindowEntityEditBox,Child_OnPick);

//----------------------------------------------------------------------------

bool cEditorWindowEntityEditBox::WindowSpecificInputCallback(iEditorInput* apInput)
{
	tIntList lstEntityIDs;
	lstEntityIDs.push_back(mpEntity->GetID());
	iEditorAction* pAction = NULL;
	iEditorWorld* pWorld = mpEditor->GetEditorWorld();

	if(apInput==mpInpName)
	{
		tString sName = cString::To8Char(mpInpName->GetValue());
		if(mpEntity->GetName()!=sName && pWorld->IsNameAvailable(sName)==false)
			mpEditor->ShowMessageBox(_W("Warning"), _W("There is already an object with same name"), _W("OK"), _W(""), NULL, NULL);
		else
            pAction = mpEntity->CreateSetPropertyActionString(eObjStr_Name, sName);
	}
	else if(apInput==mpInpTag)
	{
		tString sTag = cString::To8Char(mpInpTag->GetValue());
		pAction = mpEntity->CreateSetPropertyActionString(eObjStr_Tag, sTag);
	}
	else if(apInput==mpInpActive)
	{
		pAction = mpEntity->CreateSetPropertyActionBool(eObjBool_Active, mpInpActive->GetValue());
	}
	else if(apInput==mpInpPosition)
	{
		pAction = mpEntity->CreateModifyPositionAction(mpEditMode, mpInpPosition->GetValue());
	}
	else if(apInput==mpInpScale)
	{
		pAction = mpEntity->CreateModifyScaleAction(mpEditMode, mpInpScale->GetValue());
	}
	else if(apInput==mpInpRotation)
	{
		cVector3f vRot = mpInpRotation->GetValue();
		vRot.x = cMath::ToRad(vRot.x);
		vRot.y = cMath::ToRad(vRot.y);
		vRot.z = cMath::ToRad(vRot.z);

		pAction = mpEntity->CreateModifyRotationAction(mpEditMode, vRot);
	}
	else
		return false;

	mpEditor->AddAction(pAction);

	return true;
}

//----------------------------------------------------------------------------
//----------------------------------------------------------------------------
//----------------------------------------------------------------------------

cEditorWindowEntityEditBoxUserDefinedEntity::cEditorWindowEntityEditBoxUserDefinedEntity(cEditorEditModeSelect* apEditMode, iEntityWrapperUserDefinedEntity* apVarEntity) : cEditorWindowEntityEditBox(apEditMode, apVarEntity)
{
	mpEntity = apVarEntity;

	mpInputPanel = NULL;
	mbRefreshInputs = false;
}

//----------------------------------------------------------------------------

cEditorWindowEntityEditBoxUserDefinedEntity::~cEditorWindowEntityEditBoxUserDefinedEntity()
{
	hplDelete(mpInputPanel);
}

//----------------------------------------------------------------------------

void cEditorWindowEntityEditBoxUserDefinedEntity::AddInputs(cWidgetTab* apParentTab, const cVector3f& avStartPos)
{
	const float fPadding = mpEditor->GetUserInterfacePadding();
	cVector3f vPos = cVector3f(fPadding,fPadding,0.1f);
	cVector2f vSize = apParentTab->GetSize();
	vSize.x -= fPadding*2;
	vSize.y -= (fPadding * 2);
	vSize.y *= 0.95f;

	mpFVars = mpSet->CreateWidgetFrame(vPos, vSize, false, apParentTab, false, true, "InputPanel");

	mpInputPanel = mpEntity->GetClass()->CreateInputPanel(this, mpFVars, false);
	mpInputPanel->SetCallback(this, VarInputCallbackStaticHelper);
}

//----------------------------------------------------------------------------

bool cEditorWindowEntityEditBoxUserDefinedEntity::VarInputCallback(iEditorVarInput* apInput)
{
	iEditorAction* pAction = mpEntity->CreateActionSetUserVariable(apInput->GetVar()->GetName(), apInput->GetInput()->GetValue());
	mpEditor->AddAction(pAction);

	return true;
}

bool cEditorWindowEntityEditBoxUserDefinedEntity::VarInputCallbackStaticHelper(void* apWin, iEditorVarInput* apInput)
{
	cEditorWindowEntityEditBoxUserDefinedEntity* pWin = (cEditorWindowEntityEditBoxUserDefinedEntity*)apWin;
	return pWin->VarInputCallback(apInput);
}

//----------------------------------------------------------------------------

void cEditorWindowEntityEditBoxUserDefinedEntity::OnUpdate(float afTimeStep)
{
	cEditorWindowEntityEditBox::OnUpdate(afTimeStep);

	if(mbRefreshInputs)
	{
		mbRefreshInputs=false;
		hplDelete(mpInputPanel);

		mpInputPanel = mpEntity->GetClass()->CreateInputPanel(this, mpFVars, false);
		mpInputPanel->SetCallback(this, VarInputCallbackStaticHelper);
	}

	mpInputPanel->Update();
}

//----------------------------------------------------------------------------

