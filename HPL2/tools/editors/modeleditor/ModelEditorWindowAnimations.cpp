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

#include "ModelEditorWindowAnimations.h"
#include "ModelEditor.h"
#include "ModelEditorWorld.h"

#include <algorithm>

//------------------------------------------------------------------------------------

cModelEditorWindowAnimations::cModelEditorWindowAnimations(cModelEditor* apEditor) : iEditorWindowPopUp(apEditor, "Animation edition window", true, true, false, cVector2f(-1))
{
	mpEditor = apEditor;
}

//------------------------------------------------------------------------------------

void cModelEditorWindowAnimations::OnSetActive(bool abX)
{
	iEditorWindowPopUp::OnSetActive(abX);
	
	if(abX)
	{
		mpEditor->SetFlags(eModelEditorFlag_TestWindowActive, false);

		cModelEditorWorld* pWorld = (cModelEditorWorld*)mpEditor->GetEditorWorld();

		mvTempAnimations = ((cModelEditorWorld*)mpEditor->GetEditorWorld())->GetAnimations();

		cMesh* pMesh = pWorld->GetMesh() ? pWorld->GetMesh()->GetMesh() : NULL;

		tString sExt = pMesh ? cString::ToLowerCase(cString::GetFileExt(cString::To8Char(pMesh->GetFullPath()))) : "";

		bool bIsGLTF = (sExt == "gltf" || sExt == "glb");

		mpInpAnimClip->ClearValues();

		if (bIsGLTF && pMesh)
		{
			for (int i = 0; i < pMesh->GetAnimationNum(); ++i)
			{
				cAnimation* pClip = pMesh->GetAnimation(i);

				tString sName = pClip->GetAnimationName();

				if (sName.empty())
					sName = pClip->GetName();

				mpInpAnimClip->AddValue(cString::To16Char(sName));
			}
		}

		mpInpAnimFile->GetHandle()->SetVisible(!bIsGLTF);
		mpInpAnimClip->GetHandle()->SetVisible(bIsGLTF);

		mpEditor->SetLayoutNeedsUpdate(true);
	}
}

//------------------------------------------------------------------------------------

void cModelEditorWindowAnimations::OnInitLayout()
{
	const float fPadding = mpEditor->GetUserInterfacePadding();
	const float fScale   = mpEditor->GetUserInterfaceScale();
	const float fFontY   = mpSkin->GetFont(eGuiSkinFont_Default)->mvSize.y;

	//////////////////////////////////////////////////
	cVector2f vWinSize = cVector2f(650, 450);
	vWinSize.x *= fScale;
	vWinSize.y *= fScale;

	iEditorWindowPopUp::OnInitLayout();

	mpWindow->SetText(_W("Edit Animations"));
	mpWindow->SetSize(vWinSize);

	//////////////////////////////////////////////////
	// List of animations
	cVector3f vPos = cVector3f(fPadding, mpSkin->GetFont(eGuiSkinFont_WindowLabel)->mvSize.y + fPadding, 0.1f);

	cWidgetLabel* pLabel = mpSet->CreateWidgetLabel(vPos,-1,_W("Animations"), mpWindow);
	vPos.y += fFontY + (fPadding*0.5f);

	cVector2f vListButtonsSize;
	vListButtonsSize.y = fFontY * 1.5f;

	cVector2f vListSize;
	vListSize.x = vWinSize.x * (1.0f/3.0f);
	vListSize.y = vWinSize.y - (vPos.y + fPadding + vListButtonsSize.y + (fPadding*0.5f));

	vListButtonsSize.x = ((vListSize.x + mpSkin->GetAttribute(eGuiSkinAttribute_ListBoxSliderWidth).x) / 2) - fPadding;

	vPos.z = + 1;
	mpListAnimations = mpSet->CreateWidgetListBox(vPos,vListSize, mpWindow);
	mpListAnimations->AddCallback(eGuiMessage_SelectionChange, this, kGuiCallback(InputCallback));
	vPos.y += mpListAnimations->GetSize().y + (fPadding * 0.5f);

	///////////////////////////////////////////
	// Add animation button
	mpBAddAnimation = mpSet->CreateWidgetButton(vPos, vListButtonsSize, _W("Add"), mpWindow);
	mpBAddAnimation->AddCallback(eGuiMessage_ButtonPressed,this,kGuiCallback(InputCallback));
	mpBAddAnimation->SetToolTip(_W("Add new animation"));
	vPos.x += mpBAddAnimation->GetSize().x + (fPadding*0.5f);

	///////////////////////////////////////////
	// Remove animation button
	mpBRemAnimation = mpSet->CreateWidgetButton(vPos, vListButtonsSize, _W("Del"), mpWindow);
	mpBRemAnimation->SetToolTip(_W("Delete current animation"));
	mpBRemAnimation->AddCallback(eGuiMessage_ButtonPressed,this,kGuiCallback(InputCallback));

	///////////////////////////////////////////
	// OK button
	cVector2f vMainButtonsSize;
	vMainButtonsSize.x = 100 * fScale;
	vMainButtonsSize.y = fFontY * 1.5f;

	vPos.x = vWinSize.x - ((fPadding*0.5f + fPadding) + (vMainButtonsSize.x) * 2);
	vPos.y = vWinSize.y - (fPadding + vMainButtonsSize.y);

	mpBOK = mpSet->CreateWidgetButton(vPos, vMainButtonsSize,_W("OK"), mpWindow);
	mpBOK->AddCallback(eGuiMessage_ButtonPressed,this,kGuiCallback(InputCallback));
	vPos.x += mpBOK->GetSize().x + (fPadding*0.5f);

	///////////////////////////////////////////
	// Cancel button
	mpBCancel = mpSet->CreateWidgetButton(vPos, vMainButtonsSize,_W("Cancel"), mpWindow);
	mpBCancel->AddCallback(eGuiMessage_ButtonPressed,this,kGuiCallback(InputCallback));

	///////////////////////////////////////////
	// Animation Data Group
	vPos.x = mpListAnimations->GetLocalPosition().x + mpListAnimations->GetSize().x + fPadding;
	vPos.y = mpListAnimations->GetLocalPosition().y;

	cVector2f vGroupSize;
	vGroupSize.x = vWinSize.x - (mpListAnimations->GetSize().x + mpListAnimations->GetLocalPosition().x + (fPadding * 2));
	vGroupSize.y = mpListAnimations->GetSize().y;

	cWidgetGroup* pGroupAnim = mpSet->CreateWidgetGroup(vPos, vGroupSize, _W("Animation Data"), mpWindow);

	///////////////////////////////////////////
	// Anim name
	vPos.x = fPadding;
	vPos.y = fPadding;
	
	cVector2f vSize;
	vSize.x = (pGroupAnim->GetSize().x - (fPadding * 3)) / 2;
	vSize.y = -1;

	mpInpAnimName = CreateInputString(vPos,_W("Anim. Name"), "", pGroupAnim, vSize.x);
	vPos.x += vSize.x + fPadding;
	
	///////////////////////////////////////////
	// Anim file
	mpInpAnimFile = CreateInputFile(vPos, _W("Anim. File"), "", pGroupAnim, vSize.x);
	mpInpAnimFile->SetBrowserType(eEditorResourceType_ModelAnim);

	mpInpAnimClip = CreateInputEnum(vPos, _W("Anim. Clip"), "", tWStringList(), pGroupAnim, vSize.x);

	///////////////////////////////////////////
	// Anim speed
	vPos.x = mpInpAnimName->GetPosition().x;
	vPos.y = mpInpAnimName->GetSize().y + fPadding;
	mpInpAnimSpeed = CreateInputNumber(vPos, _W("Anim. Speed"), "", pGroupAnim, mpInpAnimName->GetSize().x, 0.1f);
	mpInpAnimSpeed->GetInputWidget()->SetToolTip(_W("Animation playback speed."));

	///////////////////////////////////////////
	// Special Event Time
	vPos.x = mpInpAnimFile->GetPosition().x;
	mpInpAnimSpecialEventTime = CreateInputNumber(vPos, _W("Special Event Time"), "", pGroupAnim, mpInpAnimFile->GetTextBoxWidth(), 0.1f);
	mpInpAnimSpecialEventTime->GetInputWidget()->SetToolTip(_W("When, during the animation, a special event occurs.\nE.g.: A point in the animation when the enemy physically attacks during its attack animation."));

	///////////////////////////////////////////
	// Events List
	cVector2f vEventButtonSize;
	vEventButtonSize.y = fFontY * 1.5f;

	vPos.x = fPadding;
	vPos.y = mpInpAnimSpeed->GetPosition().y + mpInpAnimSpeed->GetSize().y + fPadding;

	mpLEvent = mpSet->CreateWidgetLabel(vPos, cVector2f(mpInpAnimSpeed->GetSize().x,fFontY), _W("Anim. Events"), pGroupAnim);
	vPos.y += mpLEvent->GetSize().y;

	vSize.x = (pGroupAnim->GetSize().x - (fPadding*3)) / 2;
	vSize.y = pGroupAnim->GetSize().y - (vPos.y + (vEventButtonSize.y + (fPadding * 0.5f) + fPadding));

	vEventButtonSize.x = (vSize.x - (fPadding*0.5f))/2;

	mpListEvents = mpSet->CreateWidgetListBox(vPos, vSize, pGroupAnim);
	mpListEvents->AddCallback(eGuiMessage_SelectionChange, this, kGuiCallback(InputCallback));

	vPos.y = mpListEvents->GetSize().y + mpListEvents->GetLocalPosition().y + fPadding*0.5f;
	vPos.x = mpListEvents->GetLocalPosition().x;
	vPos.z = 2;

	///////////////////////////////////////////
	// Add/Remove Events
	mpBAddEvent = mpSet->CreateWidgetButton(vPos, vEventButtonSize, _W("Add"), pGroupAnim);
	mpBAddEvent->SetToolTip(_W("Add new event"));
	mpBAddEvent->AddCallback(eGuiMessage_ButtonPressed, this, kGuiCallback(InputCallback));
	vPos.x += mpBAddEvent->GetSize().x + (fPadding * 0.5f);
	
	mpBRemEvent = mpSet->CreateWidgetButton(vPos, vEventButtonSize, _W("Del"), pGroupAnim);
	mpBRemEvent->SetToolTip(_W("Delete current event"));
	mpBRemEvent->AddCallback(eGuiMessage_ButtonPressed, this, kGuiCallback(InputCallback));

	///////////////////////////////////////////
	// Event Group
	vPos.x = mpListEvents->GetLocalPosition().x + mpListEvents->GetSize().x + fPadding;
	vPos.y = mpListEvents->GetLocalPosition().y;
	vSize.x = pGroupAnim->GetSize().x - (mpListEvents->GetSize().x + (fPadding * 3));
	vSize.y = pGroupAnim->GetSize().y - (mpListEvents->GetLocalPosition().y + fPadding);

	mpGEvent = mpSet->CreateWidgetGroup(vPos, vSize, _W("Event Properties"), pGroupAnim);

	/////////////////////////////////
	// Animation Event Attributes
	vPos.x = fPadding;
	vPos.y = -1;
	vSize.x = mpGEvent->GetSize().x - (fPadding * 2);

	// Time
	mpInpEventTime = CreateInputNumber(-1, _W("Event Time"),"", mpGEvent, vSize.x);
	
	// Type
	mpInpEventType = CreateInputEnum(-1, _W("Event Type"), "", tWStringList(), mpGEvent, vSize.x);
	mpInpEventType->GetInputWidget()->SetToolTip(_W("Type of event:\nPlaySound: plays any sound defined in Event Value.\nStep: Marks a step. Used for walking/running animations."));
	mpInpEventType->AddValue(_W("PlaySound"));
	mpInpEventType->AddValue(_W("Step"));
	
	// Value
	mpInpEventValue = CreateInputString(-1, _W("Event Value"), "", mpGEvent, vSize.x);
	mpInpEventValue->GetInputWidget()->SetToolTip(_W("Additional data for the event."));

	const float fInpEventTimeH =
		mpInpEventTime->GetLabelWidget()->GetSize().y +
		mpInpEventTime->GetInputWidget()->GetSize().y +
		fPadding;

	const float fInpEventTypeH =
		mpInpEventType->GetLabelWidget()->GetSize().y +
		mpInpEventType->GetInputWidget()->GetSize().y +
		fPadding;

	const float fInpEventValueH =
		mpInpEventValue->GetLabelWidget()->GetSize().y +
		mpInpEventValue->GetInputWidget()->GetSize().y +
		fPadding;

	const float fGEventH = mpGEvent->GetSize().y;

	float fSpacing = (fGEventH - fInpEventTimeH - fInpEventTypeH - fInpEventValueH) / 4.0f;

	if (fSpacing < 0.0f)
		fSpacing = 0.0f;

	vPos.y = fSpacing;
	mpInpEventTime->SetPosition(vPos);

	vPos.y += fInpEventTimeH + fSpacing;
	mpInpEventType->SetPosition(vPos);

	vPos.y += fInpEventTypeH + fSpacing;
	mpInpEventValue->SetPosition(vPos);
}

//------------------------------------------------------------------------------------

void cModelEditorWindowAnimations::OnUpdate(float afTimeStep)
{
	int lSelectedItem = mpListAnimations->GetSelectedItem();
	mpListAnimations->ClearItems();
	for(int i=0;i<(int)mvTempAnimations.size();++i)
		mpListAnimations->AddItem(mvTempAnimations[i].GetName());

	mpListAnimations->SetSelectedItem(lSelectedItem);
}

//------------------------------------------------------------------------------------

bool cModelEditorWindowAnimations::InputCallback(iWidget* apWidget, const cGuiMessageData& aData)
{
	if(apWidget==mpBAddAnimation)
	{
		mvTempAnimations.push_back(cAnimationWrapper());
		cAnimationWrapper& anim = mvTempAnimations.back();

		tString sName;
		int i=(int)mvTempAnimations.size();
		do
		{
			sName = "Animation "+cString::ToString(i++);
		}
		while (CheckAnimNameAvailable(sName)==false);

		anim.SetName(sName);

		mpEditor->SetLayoutNeedsUpdate(true);
	}
	else if(apWidget==mpBRemAnimation)
	{
		int lSelectedItem = mpListAnimations->GetSelectedItem();
		if(lSelectedItem!=-1)
		{
			cAnimationWrapper* anim = &mvTempAnimations[lSelectedItem];
			std::vector<cAnimationWrapper> vTemp;
			for(int i=0;i<(int)mvTempAnimations.size();++i)
				if(mvTempAnimations[i].GetName()!=anim->GetName())
					vTemp.push_back(mvTempAnimations[i]);

			mvTempAnimations = vTemp;
			mpEditor->SetLayoutNeedsUpdate(true);
		}
	}
	else if(apWidget==mpBAddEvent)
	{
		int lSelectedAnim = mpListAnimations->GetSelectedItem();

		cAnimationWrapper* pAnim = &mvTempAnimations[lSelectedAnim];

		pAnim->AddEvent();
		mpEditor->SetLayoutNeedsUpdate(true);
	}
	else if(apWidget==mpBRemEvent)
	{
		int lSelectedAnim = mpListAnimations->GetSelectedItem();

		cAnimationWrapper* pAnim = &mvTempAnimations[lSelectedAnim];

		pAnim->RemoveEvent(this->mpListEvents->GetSelectedItem());
		mpEditor->SetLayoutNeedsUpdate(true);
	}
	else if(apWidget==mpBOK)
	{
		bool bAnimationsValid = true;
		tAnimWrapperVec vTemp;
		for(int i=0;i<(int)mvTempAnimations.size();++i)
		{
			cAnimationWrapper& pAnim = mvTempAnimations[i];
			if(pAnim.IsValid())
				vTemp.push_back(pAnim);
			else
			{
				bAnimationsValid = false;
				break;
			}
		}

		if(bAnimationsValid)
		{
			((cModelEditorWorld*)mpEditor->GetEditorWorld())->SetAnimations(vTemp);
			SetActive(false);
		}
		else
			mpEditor->ShowMessageBox(_W("Warning!"), _W("Animations were not saved due to errors (blank fields)"), _W("OK"),_W(""), NULL, NULL);
	}
	else if(apWidget==mpBCancel)
	{
		SetActive(false);
	}
	else if(apWidget==mpListAnimations)
	{
		UpdateAnimInputs();
	}
	else if(apWidget==mpListEvents)
	{
		UpdateEventInputs();
	}

	return true;
}
kGuiCallbackDeclaredFuncEnd(cModelEditorWindowAnimations,InputCallback);

//------------------------------------------------------------------------------------

bool cModelEditorWindowAnimations::WindowSpecificInputCallback(iEditorInput* apInput)
{
	int lSelectedItem = mpListAnimations->GetSelectedItem();
	cAnimationWrapper* pAnim = NULL;
	cAnimationEventWrapper* pEvent = NULL;
	if(lSelectedItem!=-1)
	{
		pAnim = &mvTempAnimations[lSelectedItem];
		int lSelectedEvent = mpListEvents->GetSelectedItem();
		pEvent = pAnim->GetEvent(lSelectedEvent);
	}

	if(apInput==mpInpAnimName)
	{
		pAnim->SetName(cString::To8Char(mpInpAnimName->GetValue()));
		mpEditor->SetLayoutNeedsUpdate(true);
	}
	else if(apInput==mpInpAnimFile)
	{
		pAnim->SetFile(cString::To8Char(mpInpAnimFile->GetValue()));		
	}
	else if (apInput == mpInpAnimClip)
	{
		if (pAnim)
		{
			tString sClip = cString::To8Char(mpInpAnimClip->GetEnumValue(mpInpAnimClip->GetValue()));

			pAnim->SetClipName(sClip);

			cModelEditorWorld* pWorld = (cModelEditorWorld*)mpEditor->GetEditorWorld();

			cMesh* pMesh = pWorld->GetMesh() ? pWorld->GetMesh()->GetMesh() : NULL;

			if (pMesh)
				pAnim->SetFile(cString::To8Char(pMesh->GetFullPath()));
		}
	}
	else if(apInput==mpInpAnimSpeed)
	{
		pAnim->SetSpeed(mpInpAnimSpeed->GetValue());
	}
	else if(apInput==mpInpAnimSpecialEventTime)
	{
		pAnim->SetSpecialEventTime(mpInpAnimSpecialEventTime->GetValue());
	}
	else if(apInput==mpInpEventTime)
	{
		pEvent->SetTime(mpInpEventTime->GetValue());
	}
	else if(apInput==mpInpEventType)
	{
		pEvent->SetType(cString::To8Char(mpInpEventType->GetEnumValue(mpInpEventType->GetValue())));
		
		int lSelectedEvent = mpListEvents->GetSelectedItem();
		if (lSelectedEvent != -1)
			mpListEvents->GetItem(lSelectedEvent)->SetText(GetEventListText(lSelectedEvent, *pEvent));
	}
	else if(apInput==mpInpEventValue)
	{
		pEvent->SetValue(cString::To8Char(mpInpEventValue->GetValue()));
	}
	

	return true;
}

//------------------------------------------------------------------------------------

bool cModelEditorWindowAnimations::CheckAnimNameAvailable(const tString& asName)
{
	for(int i=0;i<(int)mvTempAnimations.size();++i)
	{
		if(asName==mvTempAnimations[i].GetName())
			return false;
	}

	return true;
}

//------------------------------------------------------------------------------------

void cModelEditorWindowAnimations::UpdateAnimInputs()
{
	int lSelectedItem = mpListAnimations->GetSelectedItem();
	tString sName = "";
	tString sFile = "";
	tString sClipName = "";
	float fSpeed = 0;
	float fSpecialEventTime = 0;
	bool bValidAnimation = (lSelectedItem!=-1);
	std::vector<cAnimationEventWrapper> vTempEvents;

	if(bValidAnimation)
	{
		cAnimationWrapper* pAnim = &mvTempAnimations[lSelectedItem];
		sName = pAnim->GetName();
		sFile = pAnim->GetFile();
		sClipName = pAnim->GetClipName();
		fSpeed = pAnim->GetSpeed();
		fSpecialEventTime = pAnim->GetSpecialEventTime();

		vTempEvents = pAnim->GetEvents();
	}

	mpInpAnimName->SetValue(cString::To16Char(sName), false);
	mpInpAnimFile->SetValue(cString::To16Char(sFile), false);
	((iEditorInput*)mpInpAnimClip)->SetValue(cString::To16Char(sClipName), false);
	mpInpAnimSpeed->SetValue(fSpeed, false);
	mpInpAnimSpecialEventTime->SetValue(fSpecialEventTime, false);

	mpListEvents->ClearItems();
	for (int i = 0; i < (int)vTempEvents.size(); ++i)
		mpListEvents->AddItem(GetEventListText(i, vTempEvents[i]));

	mpBAddEvent->SetEnabled(bValidAnimation);
	mpBRemEvent->SetEnabled(bValidAnimation);

	mpInpAnimName->GetHandle()->SetEnabled(bValidAnimation);
	mpInpAnimFile->GetHandle()->SetEnabled(bValidAnimation);
	mpInpAnimClip->GetHandle()->SetEnabled(bValidAnimation);
	mpInpAnimSpeed->GetHandle()->SetEnabled(bValidAnimation);
	mpInpAnimSpecialEventTime->GetHandle()->SetEnabled(bValidAnimation);

	mpLEvent->SetEnabled(bValidAnimation);
	mpListEvents->SetEnabled(bValidAnimation);

	UpdateEventInputs();
}

//------------------------------------------------------------------------------------

void cModelEditorWindowAnimations::UpdateEventInputs()
{
	int lSelectedAnim = mpListAnimations->GetSelectedItem();
	cAnimationWrapper* pAnim =NULL;
	if(lSelectedAnim!=-1)
	pAnim = &mvTempAnimations[mpListAnimations->GetSelectedItem()];
	
	int lSelectedItem = mpListEvents->GetSelectedItem();
	float fEventTime = 0;
	tWString sType = _W("");
	tString sValue = "";
	bool bValidEvent = (pAnim!=NULL && lSelectedItem!=-1);

	if(bValidEvent)
	{
		cAnimationEventWrapper* pEvent = pAnim->GetEvent(lSelectedItem);
		fEventTime = pEvent->GetTime();
		sType = cString::To16Char(pEvent->GetType());
		sValue = pEvent->GetValue();
	}

	mpInpEventTime->SetValue(fEventTime, false);
	((iEditorInput*)mpInpEventType)->SetValue(sType, false);
	mpInpEventValue->SetValue(cString::To16Char(sValue), false);

	mpGEvent->SetEnabled(bValidEvent);
}

//------------------------------------------------------------------------------------

tWString cModelEditorWindowAnimations::GetEventListText(int alIdx, cAnimationEventWrapper& aEvent)
{
	tWString sText = _W("Event ") + cString::ToStringW(alIdx + 1);
	tWString sType = cString::To16Char(aEvent.GetType());

	if (sType.empty() == false)
		sText += _W(" (") + sType + _W(")");

	return sText;
}

//------------------------------------------------------------------------------------

