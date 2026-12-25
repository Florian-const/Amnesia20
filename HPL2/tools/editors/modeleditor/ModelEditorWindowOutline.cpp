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

#include "ModelEditorWindowOutline.h"

#include "../common/EntityWrapper.h"
#include "../common/EntityWrapperBodyShape.h"
#include "../common/EntityWrapperBody.h"
#include "../common/EntityWrapperJoint.h"
#include "../common/EditorWorld.h"

#include "../common/EditorActionEntity.h"
#include "../common/EditorActionsBodies.h"
#include "../common/EditorEditModeSelect.h"
#include "../common/EditorSelection.h"

#include "../common/EditorHelper.h"

#include "ModelEditor.h"

#include <algorithm>

//------------------------------------------------------------------------------------

/////////////////////////////////////////////////////////////////////////
// CONSTRUCTORS
/////////////////////////////////////////////////////////////////////////

//------------------------------------------------------------------------------------

cModelEditorWindowOutlineHelper::cModelEditorWindowOutlineHelper(cModelEditorWindowOutline* apWindow, tIntList& alstIDs) : iEditorWindowPopUp(apWindow->GetEditor(), 
																																			  "Attach helper window", 
																																			  true, true, true,
																																			  cVector2f(-1)), 
																																			  mlstTempIDs(alstIDs)
{
	mpCallbackObject = NULL;
	mpCallback = NULL;
	mpFilter = hplNew(cUIPickFilter,("OutlineHelper"));
}

cModelEditorWindowOutlineHelper::~cModelEditorWindowOutlineHelper()
{
	hplDelete(mpFilter);
}

//------------------------------------------------------------------------------------

void cModelEditorWindowOutlineHelper::SetAllowedTypes(const tIntVec& avTypes)
{
	for(int i=0;i<(int)avTypes.size();++i)
		mpFilter->SetTypeFilter(avTypes[i], true);

	PopulateList();
	UpdateHighlightedItems();
}

//------------------------------------------------------------------------------------

void cModelEditorWindowOutlineHelper::ExcludeIDs(tIntList& alstIDs)
{
	tIntListIt it = alstIDs.begin();
}

//------------------------------------------------------------------------------------

void cModelEditorWindowOutlineHelper::SetCallback(void *apCallbackObject, tGuiCallbackFunc apCallback)
{
	mpCallbackObject = apCallbackObject;
	mpCallback = apCallback;
}

//------------------------------------------------------------------------------------

void cModelEditorWindowOutlineHelper::OnInitLayout()
{
	const float fPadding = mpEditor->GetUserInterfacePadding();
	const float fScale = mpEditor->GetUserInterfaceScale();
	
	iEditorWindowPopUp::OnInitLayout();

	cVector2f vWinSize = cVector2f(230, 500);
	vWinSize.x *= fScale;
	vWinSize.y *= fScale;

	mpWindow->SetText(_W("Attach"));
	mpWindow->SetSize(vWinSize);

	cVector3f vGroupPos = cVector3f(fPadding, mpWindow->GetDefaultLabelFontSize().y + mpWindow->GetLabelOffset().y + fPadding, 0.1f);
	cVector2f vGroupSize = vWinSize;
	vGroupSize.x -= fPadding * 2;
	vGroupSize.y -= vGroupPos.y + fPadding;

	mpBGGroup = mpSet->CreateWidgetGroup(vGroupPos, vGroupSize, L"", mpWindow);

	cVector2f vButtonSize;
	vButtonSize.x = (vGroupSize.x - (fPadding * 2))-fPadding;
	vButtonSize.x /= 2;
	vButtonSize.y = 25 * fScale;

	cVector3f vPos = cVector3f(fPadding, fPadding, 1.0f);
	cVector2f vSize = cVector2f(vGroupSize);
	vSize.x -= fPadding * 2;
	vSize.y -= (fPadding * 3) + vButtonSize.y;

	mpListObjects = mpSet->CreateWidgetListBox(vPos, vSize, mpBGGroup);
	mpListObjects->AddCallback(eGuiMessage_SelectionChange, this, kGuiCallback(List_OnSelectionChange));
	mpListObjects->SetAllowMultiSelection(true);
	vPos.y += mpListObjects->GetSize().y+ fPadding;

	for(int i=0;i<2;i++)
	{
		vPos.x += ((fPadding * 0.5f) + vButtonSize.x) * i;
		mvButtons[i] = mpSet->CreateWidgetButton(vPos, vButtonSize, _W(""), mpBGGroup);
		mvButtons[i]->AddCallback(eGuiMessage_ButtonPressed, this, kGuiCallback(Button_OnPressed));
	}
	mvButtons[0]->SetText(_W("OK"));
	mvButtons[1]->SetText(_W("Cancel"));
}

//------------------------------------------------------------------------------------

void cModelEditorWindowOutlineHelper::OnSetActive(bool abX)
{
	iEditorWindowPopUp::OnSetActive(abX);
}

//------------------------------------------------------------------------------------

bool cModelEditorWindowOutlineHelper::Button_OnPressed(iWidget* apWidget, const cGuiMessageData& aData)
{
	if(apWidget==mvButtons[0])
	{
		if(mpCallbackObject && mpCallback)
		{
			mpCallback(mpCallbackObject, NULL, cGuiMessageData());
		}
	}
	else if(apWidget==mvButtons[1])
	{
	}

	SetActive(false);

	return true;
}
kGuiCallbackDeclaredFuncEnd(cModelEditorWindowOutlineHelper,Button_OnPressed);

//------------------------------------------------------------------------------------

bool cModelEditorWindowOutlineHelper::List_OnSelectionChange(iWidget* apWidget, const cGuiMessageData& aData)
{
	mlstTempIDs.clear();
	for(int i=0;i<this->mpListObjects->GetMultiSelectionNum();++i)
	{
		int lIndex = mpListObjects->GetMultiSelection(i);

		mlstTempIDs.push_back(mvIDList[lIndex]);
	}

	return true;
}
kGuiCallbackDeclaredFuncEnd(cModelEditorWindowOutlineHelper,List_OnSelectionChange);

//------------------------------------------------------------------------------------

void cModelEditorWindowOutlineHelper::PopulateList()
{
	mvIDList.clear();
	mpListObjects->ClearItems();

	tEntityWrapperMap& mapEntities = mpEditor->GetEditorWorld()->GetEntities();

	tEntityWrapperMapIt itEntities = mapEntities.begin();
	for(;itEntities!=mapEntities.end();++itEntities)
	{
		iEntityWrapper* pEnt = itEntities->second;
		if(pEnt->EntitySpecificFilterCheck(false, mpFilter->GetTypeFilter(pEnt->GetTypeID())))
		{
			mpListObjects->AddItem(pEnt->GetName());
			mvIDList.push_back(pEnt->GetID());
		}
	}
}

//------------------------------------------------------------------------------------

void cModelEditorWindowOutlineHelper::UpdateHighlightedItems()
{
	mpListObjects->ClearSelection();
	for(int i=0;i<(int)mvIDList.size();++i)
	{
		//Log("i==%d - Testing id: %d\n", i, mvIDList[i]);
		if(find(mlstTempIDs.begin(), mlstTempIDs.end(), mvIDList[i])!=mlstTempIDs.end())
		{
			mpListObjects->SetSelectedItem(i, false, false, eListBoxSelectType_Select, false);
			//Log("Selecting id: %d\n", mvIDList[i]);
		}
	}
}

//------------------------------------------------------------------------------------

void cModelEditorWindowOutlineHelper::SetMultiSelectionEnabled(bool abX)
{
	mpListObjects->SetAllowMultiSelection(abX);
}

//------------------------------------------------------------------------------------

/////////////////////////////////////////////////////////////////////////
// CONSTRUCTORS
/////////////////////////////////////////////////////////////////////////

//------------------------------------------------------------------------------------

cModelEditorWindowOutline::cModelEditorWindowOutline(iEditorBase* apEditor) : iEditorWindowPopUp(apEditor, "Outline Window", false, false, false, cVector2f(360, 400))
{
	mbHideConnectedShapes = false;
}

//------------------------------------------------------------------------------------

/////////////////////////////////////////////////////////////////////////
// PUBLIC METHODS
/////////////////////////////////////////////////////////////////////////

//------------------------------------------------------------------------------------

cWidgetButton* cModelEditorWindowOutline::AddButtonDetach()
{
	mpButtonDetach = mpSet->CreateWidgetButton(-1, -1, _W("Detach"), mpBGGroup);
	mpButtonDetach->AddCallback(eGuiMessage_ButtonPressed, this, kGuiCallback(InputCallback));

	iEntityWrapper* pEnt = GetSelectedEntity();
	if (pEnt->GetParent() == NULL)
		mpButtonDetach->SetEnabled(false);

	return mpButtonDetach;
}

//------------------------------------------------------------------------------------

cWidgetButton* cModelEditorWindowOutline::AddButtonAttachParent()
{
	mpButtonAttachParent = mpSet->CreateWidgetButton(-1, -1, _W("Attach Parent"), mpBGGroup);
	mpButtonAttachParent->AddCallback(eGuiMessage_ButtonPressed, this, kGuiCallback(InputCallback));
	return mpButtonAttachParent;
}

//------------------------------------------------------------------------------------

cWidgetButton* cModelEditorWindowOutline::AddButtonAttachChild()
{
	mpButtonAttachChild = mpSet->CreateWidgetButton(-1,-1, _W("Attach Child"), mpBGGroup);
	mpButtonAttachChild->AddCallback(eGuiMessage_ButtonPressed, this, kGuiCallback(InputCallback));
	return mpButtonAttachChild;
}

//------------------------------------------------------------------------------------

cWidgetButton* cModelEditorWindowOutline::AddButtonEditAttachments()
{
	mpButtonEditAttachments = mpSet->CreateWidgetButton(-1, -1, _W("Edit Attachments"), mpBGGroup);
	mpButtonEditAttachments->AddCallback(eGuiMessage_ButtonPressed, this, kGuiCallback(InputCallback));
	return mpButtonEditAttachments;
}

//------------------------------------------------------------------------------------

cWidgetButton* cModelEditorWindowOutline::AddButtonDetachParent()
{
	mpButtonDetachParent = mpSet->CreateWidgetButton(-1, -1, _W("Detach Parent"), mpBGGroup);
	mpButtonDetachParent->AddCallback(eGuiMessage_ButtonPressed, this, kGuiCallback(InputCallback));

	iEntityWrapperJoint* pJoint = (iEntityWrapperJoint*)GetSelectedEntity();
	if (pJoint->GetParentBody() == NULL)
		mpButtonDetachParent->SetEnabled(false);

	return mpButtonDetachParent;
}

//------------------------------------------------------------------------------------

cWidgetButton* cModelEditorWindowOutline::AddButtonDetachChild()
{
	mpButtonDetachChild = mpSet->CreateWidgetButton(-1, -1, _W("Detach Child"), mpBGGroup);
	mpButtonDetachChild->AddCallback(eGuiMessage_ButtonPressed, this, kGuiCallback(InputCallback));

	iEntityWrapperJoint* pJoint = (iEntityWrapperJoint*)GetSelectedEntity();
	if(pJoint->GetChildBody()==NULL)
		mpButtonDetachChild->SetEnabled(false);

	return mpButtonDetachChild;
}

//------------------------------------------------------------------------------------

void cModelEditorWindowOutline::ClearEditPanel()
{
	std::vector<iWidget*> vWidgets;
	if(mpButtonDetach)
	{
		vWidgets.push_back(mpButtonDetach);
		mpButtonDetach = NULL;
	}
	if(mpButtonAttachParent)
	{
		vWidgets.push_back(mpButtonAttachParent);
		mpButtonAttachParent = NULL;
	}
	if(mpButtonAttachChild)
	{
		vWidgets.push_back(mpButtonAttachChild);
		mpButtonAttachChild = NULL;
	}
	if(mpButtonEditAttachments)
	{
		vWidgets.push_back(mpButtonEditAttachments);
		mpButtonEditAttachments = NULL;
	}
	if(mpButtonDetachParent)
	{
		vWidgets.push_back(mpButtonDetachParent);
		mpButtonDetachParent = NULL;
	}
	if(mpButtonDetachChild)
	{
		vWidgets.push_back(mpButtonDetachChild);
		mpButtonDetachChild = NULL;
	}
	

	for(int i=0;i<(int)vWidgets.size();++i)
	{
		mpSet->DestroyWidget(vWidgets[i]);
	}
}

//------------------------------------------------------------------------------------

/////////////////////////////////////////////////////////////////////////
// PROTECTED METHODS
/////////////////////////////////////////////////////////////////////////

//------------------------------------------------------------------------------------

void cModelEditorWindowOutline::PopulateList()
{
	mlModificationStamp = mpEditor->GetEditorWorld()->GetNumModifications();

	mbHideConnectedShapes = mpCheckBoxHideShapes->IsChecked();

	mvIDList.clear();
	mlstAddedChildren.clear();
	mpListObjects->ClearItems();

	tEntityWrapperMap& mapEntities = mpEditor->GetEditorWorld()->GetEntities();
	mvIDList.reserve(mapEntities.size());

	tEntityWrapperMapIt itEntities = mapEntities.begin();
	for(;itEntities!=mapEntities.end();++itEntities)
	{
		iEntityWrapper* pEnt = itEntities->second;
		if(pEnt->GetParent()==NULL)
		{
			AddObjectToList(pEnt, 0);
		}
	}
}

//------------------------------------------------------------------------------------

void cModelEditorWindowOutline::UpdateHighlightedItems()
{
	mpListObjects->ClearSelection();

	cEditorSelection* pSelection = mpEditor->GetSelection();
	if(pSelection->GetNumEntities()==0)
		return;

	for(int i=0;i<(int)mvIDList.size();++i)
	{
		if(pSelection->HasEntity(mvIDList[i]))
			mpListObjects->SetSelectedItem(i,false, false, eListBoxSelectType_Select, false);
	}
}

//------------------------------------------------------------------------------------

void cModelEditorWindowOutline::UpdateEditPanel()
{
	ClearEditPanel();

	iEntityWrapper* pEnt = GetSelectedEntity();
	if(pEnt==NULL) return;

	tWidgetButtonVec vButtons;

	switch(pEnt->GetTypeID())
	{
	case eEditorEntityType_Joint:
		vButtons.push_back(AddButtonAttachChild());
		vButtons.push_back(AddButtonAttachParent());
		vButtons.push_back(AddButtonDetachChild());
		vButtons.push_back(AddButtonDetachParent());
		break;
	case eEditorEntityType_Body:
	case eEditorEntityType_Bone:
		vButtons.push_back(AddButtonEditAttachments());
		break;
	case eEditorEntityType_Light:
	case eEditorEntityType_SubMesh:
	case eEditorEntityType_ParticleSystem:
	case eEditorEntityType_Sound:
	case eEditorEntityType_Billboard:
		vButtons.push_back(AddButtonDetach());
		break;
	}

	const float fPadding = mpEditor->GetUserInterfacePadding();
	const float fScale = mpEditor->GetUserInterfaceScale();
	const cVector2f vButtonSize = cVector2f(mpBGGroup->GetSize().x - (fPadding * 2), 25.0f * fScale);

	cVector3f vPos = mpCheckBoxHideShapes->GetLocalPosition();
	vPos.y += mpCheckBoxHideShapes->GetSize().y + fPadding;

	for (size_t i = 0; i < vButtons.size(); ++i)
	{
		cWidgetButton* pButton = vButtons[i];
		if (!pButton) continue;

		///////////////
		// Scale
		pButton->SetSize(vButtonSize);
		
		///////////////
		// Position
		pButton->SetPosition(vPos);
		vPos.y += pButton->GetSize().y + fPadding;
	}

	cVector2f vGroupSize = mpBGGroup->GetSize();
	vGroupSize.y = vPos.y;
	mpBGGroup->SetSize(vGroupSize);
	
	cVector2f vWinSize = mpWindow->GetSize();
	vWinSize.y = mpBGGroup->GetLocalPosition().y + mpBGGroup->GetSize().y + fPadding;
	mpWindow->SetSize(vWinSize);
}

//------------------------------------------------------------------------------------

void cModelEditorWindowOutline::AddObjectToList(iEntityWrapper* apEntity, int alLevel)
{
	if(apEntity==NULL)
		return;

	int lID = apEntity->GetID();
	int type = apEntity->GetTypeID();
	if(type==eEditorEntityType_BodyShape)
	{
		cEntityWrapperBodyShape* pShape = (cEntityWrapperBodyShape*)apEntity;
		if(alLevel==0 && pShape->GetParentBody()!=NULL)
			return;
	}

	tIntListIt it = find(mlstAddedChildren.begin(), mlstAddedChildren.end(), lID);
	if(it==mlstAddedChildren.end())
	{
		tString sName = apEntity->GetName();
		for(int i=0;i<alLevel;++i)
			sName = "   > " + sName;

		cWidgetItem* pItem = mpListObjects->AddItem(sName);
		mvIDList.push_back(lID);
		mlstAddedChildren.push_back(lID);
		
		if(type==eEditorEntityType_Joint)
		{
			iEntityWrapperJoint* pJoint = (iEntityWrapperJoint*)apEntity;
			cEntityWrapperBody* vBodies[] = { pJoint->GetParentBody(), pJoint->GetChildBody() };
			
			tString sJointConnectedEntryPrefix[] = { "(Parent) ", "(Child) " };

            for(int i=0;i<2;++i)
			{
				tString sEntryText;
				for(int j=0;j<=alLevel;++j)
					sEntryText = "   > " + sEntryText;

				int lID = -1;
				tString sBodyName = "N/A";
				if(vBodies[i])
				{
					lID = vBodies[i]->GetID();
					sBodyName = vBodies[i]->GetName();
				}
				sEntryText += sJointConnectedEntryPrefix[i] + sBodyName;
				mpListObjects->AddItem(sEntryText);
				mvIDList.push_back(lID);
			}
		}
		else if(type==eEditorEntityType_Body)
		{
			cEntityWrapperBody* pBody = (cEntityWrapperBody*)apEntity;
			if(mbHideConnectedShapes==false)
			{
				const tEntityWrapperList& lstShapes = pBody->GetComponents();
				tEntityWrapperList::const_iterator itShapes = lstShapes.begin();
				for(;itShapes!=lstShapes.end();++itShapes)
				{
					iEntityWrapper* pShape = *itShapes;
					AddObjectToList(pShape, alLevel+1);
				}
			}
		}

		tEntityWrapperList& lstChildren = apEntity->GetChildren();
		tEntityWrapperListIt itChildren = lstChildren.begin();
		for(;itChildren!=lstChildren.end();++itChildren)
		{
			iEntityWrapper* pChild = *itChildren;
			AddObjectToList(pChild, alLevel+1);
		}
	}
}

//------------------------------------------------------------------------------------

void cModelEditorWindowOutline::OnSetActive(bool abX)
{
	iEditorWindowPopUp::OnSetActive(abX);

	if(abX)
	{
		PopulateList();
		UpdateHighlightedItems();
		UpdateEditPanel();
	}
}

//------------------------------------------------------------------------------------

void cModelEditorWindowOutline::OnInitLayout()
{
	const float fPadding = mpEditor->GetUserInterfacePadding();
	const float fScale   = mpEditor->GetUserInterfaceScale();
	
	cVector2f vWinSize = cVector2f(500,400);
	vWinSize.x *= fScale;
	vWinSize.y *= fScale;

	iEditorWindowPopUp::OnInitLayout();
	mpWindow->SetText(_W("Outline"));
	mpWindow->SetSize(vWinSize);

	cVector3f vGroupPos = cVector3f(fPadding, mpWindow->GetDefaultLabelFontSize().y + mpWindow->GetLabelOffset().y + fPadding, 0.1f);
	cVector2f vGroupSize = vWinSize;
	vGroupSize.x -= vGroupPos.x * 2;
	vGroupSize.y -= vGroupPos.y + fPadding;

	mpBGGroup = mpSet->CreateWidgetGroup(vGroupPos, vGroupSize, L"", mpWindow);

	const float fCheckBoxSizeY = mpBGGroup->GetDefaultFontSize().y;

	cVector3f vPos = cVector3f(fPadding, fPadding, 1.0f);
	cVector2f vSize = cVector2f(vGroupSize.x - (fPadding*2), vGroupSize.y - ((fPadding*4) + fCheckBoxSizeY));

	mpListObjects = mpSet->CreateWidgetListBox(vPos, vSize, mpBGGroup);
	mpListObjects->AddCallback(eGuiMessage_SelectionChange, this, kGuiCallback(InputCallback));
	mpListObjects->SetAllowMultiSelection(true);
	vPos.y += mpListObjects->GetSize().y + fPadding;

	mpCheckBoxHideShapes = mpSet->CreateWidgetCheckBox(vPos, -1, _W("Hide Connected Shapes"), mpBGGroup);
	mpCheckBoxHideShapes->AddCallback(eGuiMessage_CheckChange, this, kGuiCallback(InputCallback));
	vPos.y += mpCheckBoxHideShapes->GetSize().y + fPadding;

	//////////////////
	// Resize Win and BG
	vGroupSize = mpBGGroup->GetSize();
	vGroupSize.y = vPos.y;
	mpBGGroup->SetSize(vGroupSize);
	
	vWinSize = mpWindow->GetSize();
	vWinSize.y = mpBGGroup->GetLocalPosition().y + mpBGGroup->GetSize().y + fPadding;
	mpWindow->SetSize(vWinSize);

	////////////////////////////////////////////////////////
	
	mpButtonAttachChild		= NULL;
	mpButtonDetachChild		= NULL;
	mpButtonAttachParent	= NULL;
	mpButtonDetachParent	= NULL;
	mpButtonDetach			= NULL;
	mpButtonEditAttachments = NULL;
}

//------------------------------------------------------------------------------------

void cModelEditorWindowOutline::OnUpdate(float afTimeStep)
{
	iEditorWindowPopUp::OnUpdate(afTimeStep);

	if(IsActive()) 
	{
		if(mpEditor->GetEditorWorld()->GetNumModifications()!=mlModificationStamp)
			PopulateList();

		UpdateHighlightedItems();
		UpdateEditPanel();
	}
}

//------------------------------------------------------------------------------------

bool cModelEditorWindowOutline::InputCallback(iWidget* apWidget, const cGuiMessageData& aData)
{
    iEntityWrapper* pEnt = GetSelectedEntity();
	tIntList lstIDs;
	bool bCreateHelper=false;
	bool bHelperMultiSelect=false;
	tGuiCallbackFunc pCallback = NULL;
	
	int lExcludedID = -1;
	//if(mpListObjects->GetLastPerformedAction()==eListBoxActionType_SingleDeselect)
	//	lExcludedID = mvIDList[mpListObjects->GetDeselectedItem()];
			
	for(int i=0;i<mpListObjects->GetMultiSelectionNum();++i)
	{
		int lIndex = mpListObjects->GetMultiSelection(i);
		int lTempID = mvIDList[lIndex];
		if(lTempID!=lExcludedID)
			lstIDs.push_back(lTempID);
	}

	mlstTempIDs.clear();
	
	cModelEditorWindowOutlineHelper* pHelper = NULL;
	iEditorAction* pAction = NULL;

	if(apWidget==mpCheckBoxHideShapes)
	{
		PopulateList();
	}
	else if(apWidget==mpListObjects)
	{
		cEditorEditModeSelect* pEditMode = (cEditorEditModeSelect*)mpEditor->GetEditMode("Select");
	
		pAction = pEditMode->CreateSelectEntityAction(lstIDs, eSelectActionType_Select);
	}
	else if(apWidget==mpButtonDetach)
	{
		if(pEnt) 
			pAction = hplNew(cEditorActionEntityDetachChildren,(mpEditor->GetEditorWorld(), pEnt->GetParent()->GetID(), lstIDs));
	}
	else if(apWidget==mpButtonAttachParent)
	{
		bCreateHelper = true;
		pCallback = kGuiCallback(AttachParentBodyCallback);
	}
	else if(apWidget==mpButtonAttachChild)
	{
		iEntityWrapperJoint* pJoint = (iEntityWrapperJoint*) pEnt;
		if(pJoint->GetChildBody())
			mlstTempIDs.push_back(pJoint->GetChildBody()->GetID());

		bCreateHelper = true;
		pCallback = kGuiCallback(AttachChildBodyCallback);
	}
	else if(apWidget==mpButtonEditAttachments)
	{
		cEditorHelper::GetIDsFromEntityList(pEnt->GetChildren(), mlstTempIDs);

		if (pEnt->GetTypeID() == eEditorEntityType_Body)
		{
			cEntityWrapperBody* pBody = (cEntityWrapperBody*)pEnt;

			const tEntityWrapperList& lstShapes = pBody->GetComponents();
			tEntityWrapperList::const_iterator itShapes = lstShapes.begin();

			for (; itShapes != lstShapes.end(); ++itShapes)
			{
				iEntityWrapper* pShape = *itShapes;
				if (pShape == NULL)
					continue;

				int lShapeID = pShape->GetID();

				if (find(mlstTempIDs.begin(), mlstTempIDs.end(), lShapeID) == mlstTempIDs.end())
					mlstTempIDs.push_back(lShapeID);
			}
		}

		bCreateHelper = true;
		bHelperMultiSelect = true;
		pCallback = kGuiCallback(SetAttachmentsCallback);
	}
	else if(apWidget==mpButtonDetachParent)
	{
		pAction = pEnt->CreateSetPropertyActionInt(eJointInt_ParentID, -1);
			//hplNew(cEditorActionJointAttachBody,(pEnt->GetID(), mpEditor->GetEditorWorld(), eEditorJointAttachedBody_Parent, -1));
	}
	else if(apWidget==mpButtonDetachChild)
	{
		pAction = pEnt->CreateSetPropertyActionInt(eJointInt_ChildID, -1);
		//pAction = hplNew(cEditorActionJointAttachBody,(pEnt->GetID(), mpEditor->GetEditorWorld(), eEditorJointAttachedBody_Child, -1));
	}

	if(bCreateHelper)
	{
		pHelper = CreateHelperWindow(mlstTempIDs, pCallback, bHelperMultiSelect);
		pHelper->SetPosition(mpWindow->GetGlobalPosition() + cVector3f(mpWindow->GetSize().x,0,0));
		pHelper->SetAllowedTypes(pEnt->GetAttachableTypes());
	}

	mpEditor->AddAction(pAction);

	return true;
}
kGuiCallbackDeclaredFuncEnd(cModelEditorWindowOutline, InputCallback);

//------------------------------------------------------------------------------------

bool cModelEditorWindowOutline::AttachParentBodyCallback(iWidget* apWidget, const cGuiMessageData& aData)
{
	iEntityWrapper* pJoint = GetSelectedEntity();

	if(pJoint->GetTypeID()==eEditorEntityType_Joint)
	{
		int lBodyID = -1;
		if(mlstTempIDs.empty()==false) lBodyID = mlstTempIDs.front();
		mpEditor->AddAction(pJoint->CreateSetPropertyActionInt(eJointInt_ParentID, lBodyID));
		//mpEditor->AddAction(hplNew(cEditorActionJointAttachBody,(pJoint->GetID(), mpEditor->GetEditorWorld(), eEditorJointAttachedBody_Parent, lBodyID)));
	}
	
	return true;
}
kGuiCallbackDeclaredFuncEnd(cModelEditorWindowOutline, AttachParentBodyCallback);

//------------------------------------------------------------------------------------

bool cModelEditorWindowOutline::AttachChildBodyCallback(iWidget* apWidget, const cGuiMessageData& aData)
{
	iEntityWrapper* pJoint = GetSelectedEntity();

	if(pJoint->GetTypeID()==eEditorEntityType_Joint)
	{
		int lBodyID = -1;
		if(mlstTempIDs.empty()==false) lBodyID = mlstTempIDs.front();
		mpEditor->AddAction(pJoint->CreateSetPropertyActionInt(eJointInt_ChildID, lBodyID));
	}
	return true;
}
kGuiCallbackDeclaredFuncEnd(cModelEditorWindowOutline, AttachChildBodyCallback);

//------------------------------------------------------------------------------------

bool cModelEditorWindowOutline::SetAttachmentsCallback(iWidget* apWidget, const cGuiMessageData& aData)
{
	iEditorWorld* pWorld = mpEditor->GetEditorWorld();
	iEntityWrapper* pEnt = GetSelectedEntity();

	if (pEnt == NULL)
		return true;

	tIntList lstNormalChildIDs;
	tIntList lstBodyShapeIDs;

	tIntListIt it = mlstTempIDs.begin();
	for (; it != mlstTempIDs.end(); ++it)
	{
		iEntityWrapper* pChild = pWorld->GetEntity(*it);
		
		if (pChild == NULL) continue;

		if (pEnt->GetTypeID()	== eEditorEntityType_Body &&
			pChild->GetTypeID() == eEditorEntityType_BodyShape)
		{
			cEntityWrapperBodyShape* pShape = (cEntityWrapperBodyShape*)pChild;

			if (pShape->HasParentBody() == false) lstBodyShapeIDs.push_back(*it);
		}
		else
		{
			lstNormalChildIDs.push_back(*it);
		}
	}

	cEditorActionCompoundAction* pAction = hplNew(cEditorActionCompoundAction, ("Attach"));

	if (lstNormalChildIDs.empty() == false)
	{
		pAction->AddAction(hplNew(cEditorActionEntityAttachChildren,
			(pWorld, pEnt->GetID(), lstNormalChildIDs)));
	}

	if (lstBodyShapeIDs.empty() == false)
	{
		pAction->AddAction(hplNew(cEditorActionBodyAddShapes,
			(pWorld, pEnt->GetID(), lstBodyShapeIDs)));
	}

	if (lstNormalChildIDs.empty() == false || lstBodyShapeIDs.empty() == false)
		mpEditor->AddAction(pAction);
	else
		hplDelete(pAction);

	return true;
}
kGuiCallbackDeclaredFuncEnd(cModelEditorWindowOutline, SetAttachmentsCallback);

//------------------------------------------------------------------------------------

cModelEditorWindowOutlineHelper* cModelEditorWindowOutline::CreateHelperWindow(tIntList& alstIDs, tGuiCallbackFunc apCallback, bool abMulti)
{
	cModelEditorWindowOutlineHelper* pHelper = hplNew(cModelEditorWindowOutlineHelper,(this, alstIDs) );
	pHelper->Init();
	mpEditor->AddWindow(pHelper);
	pHelper->SetCallback(this, apCallback);
	pHelper->SetActive(true);
	pHelper->SetMultiSelectionEnabled(abMulti);
	pHelper->SetPosition(mvPos + cVector3f(mpWindow->GetSize().x,0,10));

	return pHelper;
}

//------------------------------------------------------------------------------------

iEntityWrapper* cModelEditorWindowOutline::GetSelectedEntity()
{
	iEntityWrapper* pEnt = NULL;
	int lID=-1;
	bool bAllSameEntity = true;

	int lSize = mpListObjects->GetMultiSelectionNum();
	for(int i=0;i<lSize;++i)
	{
		int lIdx = mpListObjects->GetMultiSelection(i);
		if(lID!=-1 && lID!= mvIDList[lIdx])
		{
			bAllSameEntity = false;
			break;
		}
		lID = mvIDList[lIdx];
	}

	if(bAllSameEntity)
		pEnt = mpEditor->GetEditorWorld()->GetEntity(lID);

	return pEnt;
}

//------------------------------------------------------------------------------------
