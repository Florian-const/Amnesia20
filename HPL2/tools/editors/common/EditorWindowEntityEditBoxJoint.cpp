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

#include "EditorWindowEntityEditBoxJoint.h"

#include "EntityWrapperBody.h"
#include "EntityWrapperJoint.h"
#include "EntityWrapperJointBall.h"
#include "EntityWrapperJointHinge.h"
#include "EntityWrapperJointScrew.h"
#include "EntityWrapperJointSlider.h"

#include "EditorEditModeSelect.h"

#include "EditorWindowViewport.h"
#include "EditorWorld.h"

#include "EditorActionsBodies.h"

#include "EditorInput.h"


//----------------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////////
// JOINT EDIT BOX
//////////////////////////////////////////////////////////////////////////////

//----------------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////////
// CONSTRUCTORS
//////////////////////////////////////////////////////////////////////////////

//----------------------------------------------------------------------------

cEditorWindowEntityEditBoxJoint::cEditorWindowEntityEditBoxJoint(cEditorEditModeSelect* apEditMode,iEntityWrapperJoint* apObject) : cEditorWindowEntityEditBox(apEditMode,apObject)
{
	mpEntity = apObject;

	mpCurrentBodyHighlighter = NULL;
}

//----------------------------------------------------------------------------

cEditorWindowEntityEditBoxJoint::~cEditorWindowEntityEditBoxJoint()
{
	
}

//----------------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////////
// PUBLIC METHODS
//////////////////////////////////////////////////////////////////////////////

//----------------------------------------------------------------------------

void cEditorWindowEntityEditBoxJoint::Create()
{
	const float fPadding = mpEditor->GetUserInterfacePadding();
	const float fTabLabelWidth = (mpTabs->GetSize().x - (fPadding * 3)) / 4;
	
	////////////////////////////////////////
	// Properties in Tab 'General'
	mpTabGeneral = mpTabs->AddTab(_W("General"));
	mpTabGeneral->GetTabLabel()->SetSize(cVector2f(fTabLabelWidth, mpTabGeneral->GetTabLabel()->GetSize().y));

	AddPropertyName(mpTabGeneral);
	AddPropertyPosition(mpTabGeneral);
	AddPropertyRotation(mpTabGeneral);

	cVector3f vPos = cVector3f(fPadding, fPadding,0.1f);
	mpInpName->SetPosition(vPos);
	vPos.y += mpInpName->GetSize().y + fPadding;
	mpInpPosition->SetPosition(vPos);
	vPos.y += mpInpPosition->GetSize().y + fPadding;
	mpInpRotation->SetPosition(vPos);
	vPos.y += mpInpRotation->GetSize().y;

	////////////////////////////////////////
	// Properties in Tab 'Base'
	mpTabJointBase = mpTabs->AddTab(_W("Base"));
	mpTabJointBase->GetTabLabel()->SetSize(cVector2f(fTabLabelWidth, mpTabJointBase->GetTabLabel()->GetSize().y));
	AddPropertySetJointBase(mpTabJointBase);

	////////////////////////////////////////
	// Properties in Tab 'Specific'
	mpTabSpecific = mpTabs->AddTab();
	
	switch(mpEntity->GetJointType())
	{
	case eEditorEntityJointType_Ball:
		mpTabSpecific->SetText(_W("Ball"));
		AddPropertySetBall(mpTabSpecific);
		break;
	case eEditorEntityJointType_Hinge:
		mpTabSpecific->SetText(_W("Hinge"));
		AddPropertySetHinge(mpTabSpecific);
		break;
	case eEditorEntityJointType_Screw:
		mpTabSpecific->SetText(_W("Screw"));
		AddPropertySetScrewSlider(mpTabSpecific);
		break;
	case eEditorEntityJointType_Slider:
		mpTabSpecific->SetText(_W("Slider"));
		AddPropertySetScrewSlider(mpTabSpecific);
		break;
	default:
		break;
	}
	mpTabSpecific->GetTabLabel()->SetSize(cVector2f(fTabLabelWidth, mpTabSpecific->GetTabLabel()->GetSize().y));

	////////////////////////////////////////
	// Properties in Tab 'Sound'
	mpTabJointSounds = mpTabs->AddTab(_W("Sound"));
	mpTabJointSounds->GetTabLabel()->SetSize(cVector2f(fTabLabelWidth, mpTabJointSounds->GetTabLabel()->GetSize().y));
	AddPropertySetJointSounds(mpTabJointSounds);
}

//----------------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////////
// PROTECTED METHODS
//////////////////////////////////////////////////////////////////////////////

//----------------------------------------------------------------------------

void cEditorWindowEntityEditBoxJoint::OnUpdate(float afTimeStep)
{
	cEditorWindowEntityEditBox::OnUpdate(afTimeStep);

	////////////////////////////////////////////
	// Joint base inputs
	cEntityWrapperBody* pChild  = mpEntity->GetChildBody();
	cEntityWrapperBody* pParent = mpEntity->GetParentBody();

	for (int i = 0; i < 2; ++i)
	{
		cEntityWrapperBody* pBody = (i == 0) ? pParent : pChild;
		tWString sBodyName = _W("N/A");

		if (pBody)
		{
			tString sName = static_cast<iEntityWrapper*>(pBody)->GetName();
			if (sName.empty() == false)
				sBodyName = cString::To16Char(sName);
		}

		const tWString sNew = tWString(_W("Current ")) + ((i == 0) ? _W("Parent Body: ") : _W("Child Body: ")) + sBodyName;

		cWidgetButton* pButton = mvButtons[i];

		if (sNew != pButton->GetToolTip())
			pButton->SetToolTip(sNew);
	}
	
	const bool bChild  = (pChild  != NULL);
	const bool bParent = (pParent != NULL);

	mpCheckBoxStickyMinLimit->SetChecked(mpEntity->GetStickyMinLimit(), false);
	mpCheckBoxStickyMinLimit->SetEnabled(bChild);
	mpCheckBoxStickyMaxLimit->SetChecked(mpEntity->GetStickyMaxLimit(), false);
	mpCheckBoxStickyMaxLimit->SetEnabled(bChild);

	mpInputMoveSound->SetText(cString::To16Char(mpEntity->GetMoveSound()));
	
	{
		tWString sValue = cString::To16Char(mpEntity->GetMoveType());
		for(int i=0;i<mpInpMoveType->GetNumValues();++i)
		{
			if(sValue==mpInpMoveType->GetEnumValue(i))
			{
				mpInpMoveType->SetValue(i, false);
				break;
			}
		}
	}

	mpInputMinMoveSpeed->SetNumericValue(mpEntity->GetMinMoveSpeed());
	mpInputMinMoveFreq->SetNumericValue(mpEntity->GetMinMoveFreq());
	mpInputMinMoveFreqSpeed->SetNumericValue(mpEntity->GetMinMoveFreqSpeed());
	mpInputMinMoveVolume->SetNumericValue(mpEntity->GetMinMoveVolume());
	
	//mpInputMaxMoveSpeed->SetNumericValue(mpEntity->GetMaxMoveSpeed());
	mpInputMaxMoveFreq->SetNumericValue(mpEntity->GetMaxMoveFreq());
	mpInputMaxMoveFreqSpeed->SetNumericValue(mpEntity->GetMaxMoveFreqSpeed());
	mpInputMaxMoveVolume->SetNumericValue(mpEntity->GetMaxMoveVolume());
	
	mpInputMiddleMoveSpeed->SetNumericValue(mpEntity->GetMiddleMoveSpeed());
	mpInputMiddleMoveVolume->SetNumericValue(mpEntity->GetMiddleMoveVolume());

	mpInputMinLimitSound->SetText(cString::To16Char(mpEntity->GetMinLimitSound()));
	mpInputMaxLimitSound->SetText(cString::To16Char(mpEntity->GetMaxLimitSound()));

	mpInputMinLimitMinSpeed->SetNumericValue(mpEntity->GetMinLimitMinSpeed());
	mpInputMinLimitMaxSpeed->SetNumericValue(mpEntity->GetMinLimitMaxSpeed());
	mpInputMaxLimitMinSpeed->SetNumericValue(mpEntity->GetMaxLimitMinSpeed());
	mpInputMaxLimitMaxSpeed->SetNumericValue(mpEntity->GetMaxLimitMaxSpeed());

	{
		mpInputLimitStepCount->SetNumericValue((float)mpEntity->GetLimitStepCount());
		mpInputLimitStepCount->SetEnabled(bChild);
		mpLabelLimitStepCount->SetEnabled(bChild);
	}

	bool bBreakable = mpEntity->IsBreakable();

	mpCheckBoxBreakable->SetChecked(bBreakable, false);
	{
		mpInputBreakForce->SetNumericValue(mpEntity->GetBreakForce());
		mpInputBreakForce->SetEnabled(bBreakable);
		mpLabelBreakForce->SetEnabled(bBreakable);
	}
	{
		mpInputBreakSound->SetText(cString::To16Char(mpEntity->GetBreakSound()));
		mpInputBreakSound->SetEnabled(bBreakable);
		mpLabelBreakSound->SetEnabled(bBreakable);
	}
	mpCheckBoxCollideBodies->SetChecked(mpEntity->GetCollideBodies(), false);
	mpCheckBoxCollideBodies->SetEnabled( (bParent && bChild) );

	////////////////////////////////////////////
	// Specific inputs
	switch(mpEntity->GetJointType())
	{
	case eEditorEntityJointType_Ball:
		mpInputMaxConeAngle->SetNumericValue(((cEntityWrapperJointBall*)mpEntity)->GetMaxConeAngle());
		mpInputMaxTwistAngle->SetNumericValue(((cEntityWrapperJointBall*)mpEntity)->GetMaxTwistAngle());
		break;
	case eEditorEntityJointType_Hinge:
		mpInputMinAngle->SetNumericValue(((cEntityWrapperJointHinge*)mpEntity)->GetMinAngle());
		mpInputMaxAngle->SetNumericValue(((cEntityWrapperJointHinge*)mpEntity)->GetMaxAngle());
		break;
	case eEditorEntityJointType_Screw:
	{
		const float fMin = ((cEntityWrapperJointScrew*)mpEntity)->GetMinDistance();
		const float fMax = ((cEntityWrapperJointScrew*)mpEntity)->GetMaxDistance();

		const float fNewMin = cMath::Min(fMin, fMax);
		const float fNewMax = cMath::Max(fMin, fMax);

		mpInputMinDistance->SetNumericValue(fNewMin);
		mpInputMaxDistance->SetNumericValue(fNewMax);

		if (fMin > fMax)
		{
			mpEditor->AddAction(mpEntity->CreateSetPropertyActionFloat(eJointScrewFloat_MinDistance, fNewMin));
			mpEditor->AddAction(mpEntity->CreateSetPropertyActionFloat(eJointScrewFloat_MaxDistance, fNewMax));
		}

		break;
	}
	case eEditorEntityJointType_Slider:
		mpInputMinDistance->SetNumericValue(((cEntityWrapperJointSlider*)mpEntity)->GetMinDistance());
		mpInputMaxDistance->SetNumericValue(((cEntityWrapperJointSlider*)mpEntity)->GetMaxDistance());
		break;
	default:
		break;
	}
}

//----------------------------------------------------------------------------

void cEditorWindowEntityEditBoxJoint::AddPropertySetJointBase(cWidgetTab* apParentTab)
{
	const float fPadding = mpEditor->GetUserInterfacePadding();
	const float fTextInputWidthReserve = (fPadding * 2) + mpSkin->GetAttribute(eGuiSkinAttribute_SliderButtonSize).x;
	const float fInputWidth = apParentTab->GetSize().x - fTextInputWidthReserve;
	const float fFontY = mpSkin->GetFont(eGuiSkinFont_Default)->mvSize.y;

	////////////////////////////////////////////
	// Joint base inputs
	cVector3f vPos = cVector3f(fPadding, fPadding, 0.1f);
	const tWStringVec vButtonsText = { _W("Set Parent Body"), _W("Set Child Body") };
	const cVector2f vButtonSize = cVector2f(fInputWidth, fFontY*2);

	for(int i=0;i<2; ++i)
	{
		vPos.y += (fPadding + vButtonSize.y) * i;
		mvButtons[i] = mpSet->CreateWidgetButton(vPos, vButtonSize, vButtonsText[i], apParentTab);
		mvButtons[i]->AddCallback(eGuiMessage_ButtonPressed, this, kGuiCallback(Button_OnPressed));
	}
	vPos.y += mvButtons[1]->GetSize().y + fPadding;

	mpCheckBoxCollideBodies = mpSet->CreateWidgetCheckBox(vPos, fInputWidth, _W("Body Collision"), apParentTab);
	mpCheckBoxCollideBodies->AddCallback(eGuiMessage_CheckChange, this, kGuiCallback(InputCallback));
	mpCheckBoxCollideBodies->SetToolTip(_W("If parent and child bodies of this joint are allowed to collide with each other."));
	vPos.y += mpCheckBoxCollideBodies->GetSize().y + fPadding * 2;

	////////////////////////////////////////////

	const tWString sStickyLimitsTT = _W("Prevents the child body to bounce around when joint limit is exceeded.");

	mpCheckBoxStickyMinLimit = mpSet->CreateWidgetCheckBox(vPos, 0, _W("Sticky Min. Limit"), apParentTab);
	mpCheckBoxStickyMinLimit->AddCallback(eGuiMessage_CheckChange, this, kGuiCallback(InputCallback));
	mpCheckBoxStickyMinLimit->SetToolTip(sStickyLimitsTT);
	vPos.y += mpCheckBoxStickyMinLimit->GetSize().y+ (fPadding * 0.5f);

	mpCheckBoxStickyMaxLimit = mpSet->CreateWidgetCheckBox(vPos, 0, _W("Sticky Max. Limit"), apParentTab);
	mpCheckBoxStickyMaxLimit->AddCallback(eGuiMessage_CheckChange, this, kGuiCallback(InputCallback));
	mpCheckBoxStickyMaxLimit->SetToolTip(sStickyLimitsTT);
	vPos.y += mpCheckBoxStickyMaxLimit->GetSize().y + fPadding;
	
	mpLabelLimitStepCount = mpSet->CreateWidgetLabel(vPos, cVector2f(fInputWidth, fFontY), _W("Limit Step Count"), apParentTab);
	vPos.y += mpLabelLimitStepCount->GetSize().y;

	mpInputLimitStepCount = mpSet->CreateWidgetTextBox(vPos, fInputWidth, _W(""), apParentTab, eWidgetTextBoxInputType_Numeric,1);
	mpInputLimitStepCount->AddCallback(eGuiMessage_TextBoxEnter, this, kGuiCallback(InputCallback));
	mpInputLimitStepCount->SetDecimals(0);
	mpInputLimitStepCount->SetToolTip(_W("How long must the joint stay near its min./max. limit before the child body can auto-sleep (lower saves CPU)."));
	mpSet->AddToTabOrder(mpInputLimitStepCount); 
	vPos.y += mpInputLimitStepCount->GetSize().y + fPadding;
	
	mpCheckBoxBreakable = mpSet->CreateWidgetCheckBox(vPos, 0, _W("Breakable"), apParentTab);
	mpCheckBoxBreakable->AddCallback(eGuiMessage_CheckChange, this, kGuiCallback(InputCallback));
	mpCheckBoxBreakable->SetToolTip(_W("Whether the joint can break. Leaves child and parent bodies disconnected."));
	vPos.y += mpCheckBoxBreakable->GetSize().y + (fPadding * 0.5f);

	mpLabelBreakForce = mpSet->CreateWidgetLabel(vPos, cVector2f(fInputWidth, fFontY), _W("Break Force"), apParentTab);
	vPos.y+= mpLabelBreakForce->GetSize().y;
	
	mpInputBreakForce = mpSet->CreateWidgetTextBox(vPos, fInputWidth, _W(""), apParentTab, eWidgetTextBoxInputType_Numeric,0.5f);
	mpInputBreakForce->AddCallback(eGuiMessage_TextBoxEnter, this, kGuiCallback(InputCallback));
	mpInputBreakForce->SetToolTip(_W("Force needed for the joint to break."));
	mpInputBreakForce->SetDecimals(3);
	mpSet->AddToTabOrder(mpInputBreakForce);
}

//----------------------------------------------------------------------------

void cEditorWindowEntityEditBoxJoint::AddPropertySetJointSounds(cWidgetTab* apParentTab)
{
	const float fPadding = mpEditor->GetUserInterfacePadding();
	const float fTextInputWidthReserve = (fPadding * 2) + mpSkin->GetAttribute(eGuiSkinAttribute_SliderButtonSize).x;
	float fInputWidth = apParentTab->GetSize().x - fTextInputWidthReserve;
	const float fFontY = mpSkin->GetFont(eGuiSkinFont_Default)->mvSize.y;

	cVector3f vPos = cVector3f(fPadding, fPadding, 0.1f);
	
	////////////////////////////////////////////
	// Joint sound inputs
	mpInpMoveType = CreateInputEnum(vPos, _W("Move Type"), "", tWStringList(), apParentTab, fInputWidth);
	mpInpMoveType->AddValue(_W("Angular"));
	mpInpMoveType->AddValue(_W("Linear"));
	mpInpMoveType->GetInputWidget()->SetToolTip(_W("Angular: Sound reacts to rotational speed (e.g.: cranks, wheels).\nLinear: Sound reacts to translational speed (e.g.: levers, drawers)."));

	vPos.y += mpInpMoveType->GetSize().y + fPadding;
    
	////////////////////////////////////////////
	
	cWidgetGroup* pSoundGroup = mpSet->CreateWidgetGroup(vPos, cVector2f(fInputWidth, 0), _W("Move Sound"), apParentTab);

	cWidgetLabel* pLabel = NULL;

	fInputWidth = fInputWidth - (fPadding * 2);
	const float fHalfInputWidth = fInputWidth / 2;
	float fFileInputWidth = (fInputWidth - ((fPadding * 0.5f) + mpInpMoveType->GetInputWidget()->GetSize().y));

	vPos.x = fPadding;
	vPos.y = fPadding;

	mpLabelMoveSound = mpSet->CreateWidgetLabel(vPos, cVector2f(fInputWidth, fFontY), _W("Move Sound File"), pSoundGroup);
	vPos.y+= mpLabelMoveSound->GetSize().y;

	mpInputMoveSound = mpSet->CreateWidgetTextBox(vPos, fFileInputWidth, _W(""), pSoundGroup);
	mpInputMoveSound->AddCallback(eGuiMessage_TextBoxEnter, this, kGuiCallback(InputCallback));
	mpInputMoveSound->SetToolTip(_W("Sound to play when joint movement is detected."));

	vPos.x += mpInputMoveSound->GetSize().x + (fPadding * 0.5f);

	mpButtonMoveSoundBrowse = mpSet->CreateWidgetButton(vPos, mpInputMoveSound->GetSize().y, _W("..."), pSoundGroup);
	mpButtonMoveSoundBrowse->AddCallback(eGuiMessage_ButtonPressed, this, kGuiCallback(BrowseButton_OnPressed));
	vPos.x = fPadding;
	vPos.y += mpInputMoveSound->GetSize().y + (fPadding * 0.5f);

	////////////////////////////////////////////

	const float fBigLabelSize = fFontY * 1.125f;
	pLabel = mpSet->CreateWidgetLabel(vPos, cVector2f(fInputWidth, fBigLabelSize), _W("Min.:"), pSoundGroup);
	pLabel->SetDefaultFontSize(fBigLabelSize);
	vPos.y += pLabel->GetSize().y;

	mpLabelMinMoveSpeed = mpSet->CreateWidgetLabel(vPos, cVector2f(fHalfInputWidth, fFontY), _W("Speed Req."), pSoundGroup);
	mpLabelMinMoveSpeed->SetToolTip(_W("Speed Requirement"));
	vPos.x = fHalfInputWidth + fPadding;
	
	mpLabelMinMoveFreq = mpSet->CreateWidgetLabel(vPos, 0, _W("Pitch Mul."), pSoundGroup);
	mpLabelMinMoveFreq->SetToolTip(_W("Pitch Multiplier"));
	vPos.x = fPadding;
	vPos.y+= mpLabelMinMoveSpeed->GetSize().y;

	mpInputMinMoveSpeed = mpSet->CreateWidgetTextBox(vPos, fHalfInputWidth, _W(""), pSoundGroup, eWidgetTextBoxInputType_Numeric , 0.5f);
	mpInputMinMoveSpeed->AddCallback(eGuiMessage_TextBoxEnter, this, kGuiCallback(InputCallback));
	mpInputMinMoveSpeed->SetDecimals(3);
	mpInputMinMoveSpeed->SetToolTip(_W("At what minimum joint movement speed to start playing the sound."));
	vPos.x = fHalfInputWidth + fPadding;
	
	mpInputMinMoveFreq = mpSet->CreateWidgetTextBox(vPos, fHalfInputWidth, _W(""), pSoundGroup, eWidgetTextBoxInputType_Numeric, 0.5f);
	mpInputMinMoveFreq->AddCallback(eGuiMessage_TextBoxEnter, this, kGuiCallback(InputCallback));
	mpInputMinMoveFreq->SetToolTip(_W("Pitch multiplier for the sound at the minimum allowed movement speed."));
	mpInputMinMoveFreq->SetDecimals(3);
	vPos.x = fPadding;
	vPos.y += mpInputMinMoveFreq->GetSize().y + fPadding * 0.5f;
	
	////////////////////////////////////////////

	mpLabelMinMoveFreqSpeed = mpSet->CreateWidgetLabel(vPos, cVector2f(fHalfInputWidth, fFontY), _W("Pitch Speed Req."), pSoundGroup);
	mpLabelMinMoveFreqSpeed->SetToolTip(_W("Pitch Speed Requirement"));
	vPos.x = fHalfInputWidth + fPadding;
	
	mpLabelMinMoveVolume = mpSet->CreateWidgetLabel(vPos, 0, _W("Volume"), pSoundGroup);
	vPos.x = fPadding;
	vPos.y += mpLabelMinMoveFreqSpeed->GetSize().y;

	mpInputMinMoveFreqSpeed = mpSet->CreateWidgetTextBox(vPos, fHalfInputWidth, _W(""), pSoundGroup, eWidgetTextBoxInputType_Numeric , 0.5f);
	mpInputMinMoveFreqSpeed->AddCallback(eGuiMessage_TextBoxEnter, this, kGuiCallback(InputCallback));
	mpInputMinMoveFreqSpeed->SetDecimals(3);
	mpInputMinMoveFreqSpeed->SetToolTip(_W("Joint movement speed at which the sound's pitch will be equal to Minimum Pitch Multiplier."));
	vPos.x = fHalfInputWidth + fPadding;

	mpInputMinMoveVolume = mpSet->CreateWidgetTextBox(vPos, fHalfInputWidth, _W(""), pSoundGroup, eWidgetTextBoxInputType_Numeric,0.5f);
	mpInputMinMoveVolume->AddCallback(eGuiMessage_TextBoxEnter, this, kGuiCallback(InputCallback));
	mpInputMinMoveVolume->SetToolTip(_W("Volume at the minimum allowed movement speed."));
	mpInputMinMoveVolume->SetDecimals(3);
	vPos.x = fPadding;
	vPos.y += mpInputMinMoveVolume->GetSize().y + fPadding;

	////////////////////////////////////////////

	pLabel = mpSet->CreateWidgetLabel(vPos, cVector2f(fInputWidth, fBigLabelSize), _W("Max.:"), pSoundGroup);
	pLabel->SetDefaultFontSize(fBigLabelSize);
	vPos.y += pLabel->GetSize().y;

	/*mpLabelMaxMoveSpeed = mpSet->CreateWidgetLabel(vPos, cVector2f(fHalfInputWidth, fFontY), _W("Speed"), pSoundGroup);
	vPos.x = fHalfInputWidth + fPadding;*/

	mpLabelMaxMoveFreq = mpSet->CreateWidgetLabel(vPos, cVector2f(fInputWidth, fFontY), _W("Pitch Mul."), pSoundGroup);
	mpLabelMaxMoveFreq->SetToolTip(_W("Pitch Multiplier"));
	vPos.x = fPadding;
	vPos.y += mpLabelMaxMoveFreq->GetSize().y;

	//mpInputMaxMoveSpeed = mpSet->CreateWidgetTextBox(vPos, fHalfInputWidth, _W(""), pSoundGroup, eWidgetTextBoxInputType_Numeric, 0.5f);
	//mpInputMaxMoveSpeed->AddCallback(eGuiMessage_TextBoxEnter, this, kGuiCallback(InputCallback));
	//mpInputMaxMoveSpeed->SetDecimals(3);
	//vPos.x = fHalfInputWidth + fPadding;

	mpInputMaxMoveFreq = mpSet->CreateWidgetTextBox(vPos, fInputWidth, _W(""), pSoundGroup, eWidgetTextBoxInputType_Numeric,0.5f);
	mpInputMaxMoveFreq->AddCallback(eGuiMessage_TextBoxEnter, this, kGuiCallback(InputCallback));
	mpInputMaxMoveFreq->SetDecimals(3);
	mpInputMaxMoveFreq->SetToolTip(_W("Pitch multiplier for the sound at the maximum allowed movement speed."));
	vPos.x = fPadding;
	vPos.y += mpInputMaxMoveFreq->GetSize().y + (fPadding * 0.5f);

	////////////////////////////////////////////

	mpLabelMaxMoveFreqSpeed = mpSet->CreateWidgetLabel(vPos, cVector2f(fHalfInputWidth, fFontY), _W("Pitch Speed Req."), pSoundGroup);
	mpLabelMaxMoveFreqSpeed->SetToolTip(_W("Pitch Speed Requirement"));
	vPos.x = fHalfInputWidth + fPadding;

	mpLabelMaxMoveVolume = mpSet->CreateWidgetLabel(vPos, cVector2f(fHalfInputWidth, fFontY), _W("Volume"), pSoundGroup);
	vPos.x = fPadding;
	vPos.y += mpLabelMaxMoveFreqSpeed->GetSize().y;

	mpInputMaxMoveFreqSpeed = mpSet->CreateWidgetTextBox(vPos, fHalfInputWidth, _W(""), pSoundGroup, eWidgetTextBoxInputType_Numeric, 0.5f);
	mpInputMaxMoveFreqSpeed->AddCallback(eGuiMessage_TextBoxEnter, this, kGuiCallback(InputCallback));
	mpInputMaxMoveFreqSpeed->SetToolTip(_W("Joint movement speed at which the sound's pitch will be equal to Maximum Pitch Multiplier."));
	vPos.x = fHalfInputWidth + fPadding;

	mpInputMaxMoveVolume = mpSet->CreateWidgetTextBox(vPos, fHalfInputWidth, _W(""), pSoundGroup, eWidgetTextBoxInputType_Numeric,0.5f);
	mpInputMaxMoveVolume->AddCallback(eGuiMessage_TextBoxEnter, this, kGuiCallback(InputCallback));
	mpInputMaxMoveVolume->SetToolTip(_W("Volume of the sound when joint movement speed is at Maximum Pitch Speed Requirement."));
	vPos.x = fPadding;
	vPos.y += mpInputMaxMoveVolume->GetSize().y + fPadding;

	////////////////////////////////////////////

	pLabel = mpSet->CreateWidgetLabel(vPos, cVector2f(fInputWidth, fFontY), _W("Mid.:"), pSoundGroup);
	vPos.y += pLabel->GetSize().y;

	mpLabelMiddleMoveSpeed = mpSet->CreateWidgetLabel(vPos, cVector2f(fHalfInputWidth, fFontY), _W("Speed Req."), pSoundGroup);
	mpLabelMiddleMoveSpeed->SetToolTip(_W("Speed Requirement"));
	vPos.x = fHalfInputWidth + fPadding;

	mpLabelMiddleMoveVolume = mpSet->CreateWidgetLabel(vPos, cVector2f(fHalfInputWidth, fFontY), _W("Volume"), pSoundGroup);
	vPos.x = fPadding;
	vPos.y += mpLabelMiddleMoveSpeed->GetSize().y;

	mpInputMiddleMoveSpeed = mpSet->CreateWidgetTextBox(vPos, fHalfInputWidth, _W(""), pSoundGroup, eWidgetTextBoxInputType_Numeric, 0.5f);
	mpInputMiddleMoveSpeed->AddCallback(eGuiMessage_TextBoxEnter, this, kGuiCallback(InputCallback));
	mpInputMiddleMoveSpeed->SetToolTip(_W("Defines joint movement speed at which the sound plays at default pitch."));
	vPos.x = fHalfInputWidth + fPadding;

	mpInputMiddleMoveVolume = mpSet->CreateWidgetTextBox(vPos, fHalfInputWidth, _W(""), pSoundGroup, eWidgetTextBoxInputType_Numeric,0.5f);
	mpInputMiddleMoveVolume->AddCallback(eGuiMessage_TextBoxEnter, this, kGuiCallback(InputCallback));
	mpInputMiddleMoveVolume->SetToolTip(_W("Volume used at set Middle Speed."));
	vPos.x = fPadding;
	vPos.y += mpInputMiddleMoveVolume->GetSize().y + fPadding;

	pSoundGroup->SetSize(cVector2f(pSoundGroup->GetSize().x, vPos.y));
	vPos.y += pSoundGroup->GetLocalPosition().y + fPadding;

	////////////////////////////////////////////

	cWidgetGroup* pLimitSoundGroup = mpSet->CreateWidgetGroup(vPos, cVector2f(apParentTab->GetSize().x - fTextInputWidthReserve, 0), _W("At-Limit Sounds"), apParentTab);
	vPos.x = fPadding;
	vPos.y = fPadding;

	mpLabelMinLimitSound = mpSet->CreateWidgetLabel(vPos, cVector2f(fInputWidth, fFontY), _W("Min. Limit Sound:"), pLimitSoundGroup);
	mpLabelMinLimitSound->SetToolTip(_W("Minimum Limit Sound"));
	vPos.y+= mpLabelMinLimitSound->GetSize().y;

	mpInputMinLimitSound = mpSet->CreateWidgetTextBox(vPos, fFileInputWidth, _W(""), pLimitSoundGroup);
	mpInputMinLimitSound->AddCallback(eGuiMessage_TextBoxEnter, this, kGuiCallback(InputCallback));
	mpInputMinLimitSound->SetToolTip(_W("Sound to play when joint is at the minimum limit."));
	vPos.x += mpInputMinLimitSound->GetSize().x + (fPadding * 0.5f);

	mpButtonMinLimitSoundBrowse = mpSet->CreateWidgetButton(vPos, mpInputMinLimitSound->GetSize().y, _W("..."), pLimitSoundGroup);
	mpButtonMinLimitSoundBrowse->AddCallback(eGuiMessage_ButtonPressed, this, kGuiCallback(BrowseButton_OnPressed));
	vPos.x = fPadding;
	vPos.y += mpInputMinLimitSound->GetSize().y + (fPadding * 0.5f);

	mpLabelMinLimitMinSpeed = mpSet->CreateWidgetLabel(vPos, cVector2f(fHalfInputWidth, fFontY), _W("Min. Speed"), pLimitSoundGroup);
	mpLabelMinLimitMinSpeed->SetToolTip(_W("Minimum Limit Sound Speed"));
	vPos.x = fHalfInputWidth + (fPadding * 0.5f);

	mpLabelMinLimitMaxSpeed = mpSet->CreateWidgetLabel(vPos, cVector2f(fHalfInputWidth, fFontY), _W("Max. Speed"), pLimitSoundGroup);
	mpLabelMinLimitMaxSpeed->SetToolTip(_W("Maximum Limit Sound Speed"));
	vPos.x = fPadding;
	vPos.y+= mpLabelMinLimitMinSpeed->GetSize().y;

	mpInputMinLimitMinSpeed = mpSet->CreateWidgetTextBox(vPos, fHalfInputWidth, _W(""), pLimitSoundGroup, eWidgetTextBoxInputType_Numeric, 0.5f);
	mpInputMinLimitMinSpeed->AddCallback(eGuiMessage_TextBoxEnter, this, kGuiCallback(InputCallback));
	vPos.x = fHalfInputWidth + fPadding;

	mpInputMinLimitMaxSpeed = mpSet->CreateWidgetTextBox(vPos, fHalfInputWidth, _W(""), pLimitSoundGroup, eWidgetTextBoxInputType_Numeric, 0.5f);
	mpInputMinLimitMaxSpeed->AddCallback(eGuiMessage_TextBoxEnter, this, kGuiCallback(InputCallback));
	vPos.x = fPadding;
	vPos.y += mpInputMinLimitMinSpeed->GetSize().y + (fPadding * 2);

	////////////////////////////////////////////

	mpLabelMaxLimitSound = mpSet->CreateWidgetLabel(vPos, cVector2f(fInputWidth, fFontY), _W("Max. Limit Sound:"), pLimitSoundGroup);
	mpLabelMaxLimitSound->SetToolTip(_W("Maximum Limit Sound"));
	vPos.y += mpLabelMaxLimitSound->GetSize().y;

	mpInputMaxLimitSound = mpSet->CreateWidgetTextBox(vPos, fFileInputWidth, _W(""), pLimitSoundGroup);
	mpInputMaxLimitSound->AddCallback(eGuiMessage_TextBoxEnter, this, kGuiCallback(InputCallback));
	mpInputMaxLimitSound->SetToolTip(_W("Sound to play when joint is at the maximum limit."));
	vPos.x += mpInputMaxLimitSound->GetSize().x + (fPadding*0.5f);

	mpButtonMaxLimitSoundBrowse = mpSet->CreateWidgetButton(vPos, mpInputMaxLimitSound->GetSize().y, _W("..."), pLimitSoundGroup);
	mpButtonMaxLimitSoundBrowse->AddCallback(eGuiMessage_ButtonPressed, this, kGuiCallback(BrowseButton_OnPressed));
	vPos.x = fPadding;
	vPos.y += mpInputMaxLimitSound->GetSize().y + (fPadding * 0.5f);

	mpLabelMinLimitMinSpeed = mpSet->CreateWidgetLabel(vPos, cVector2f(fHalfInputWidth, fFontY), _W("Min. Speed"), pLimitSoundGroup);
	mpLabelMinLimitMinSpeed->SetToolTip(_W("Minimum Limit Sound Speed"));
	vPos.x = fHalfInputWidth + fPadding;

	mpLabelMinLimitMaxSpeed = mpSet->CreateWidgetLabel(vPos, 0, _W("Max. Speed"), pLimitSoundGroup);
	mpLabelMinLimitMaxSpeed->SetToolTip(_W("Maximum Limit Sound Speed"));
	vPos.x = fPadding;
	vPos.y+= mpLabelMinLimitMinSpeed->GetSize().y;

	mpInputMaxLimitMinSpeed = mpSet->CreateWidgetTextBox(vPos, fHalfInputWidth, _W(""), pLimitSoundGroup, eWidgetTextBoxInputType_Numeric, 0.5f);
	mpInputMaxLimitMinSpeed->AddCallback(eGuiMessage_TextBoxEnter, this, kGuiCallback(InputCallback));
	vPos.x = fHalfInputWidth + fPadding;

	mpInputMaxLimitMaxSpeed = mpSet->CreateWidgetTextBox(vPos, fHalfInputWidth, _W(""), pLimitSoundGroup, eWidgetTextBoxInputType_Numeric, 0.5f);
	mpInputMaxLimitMaxSpeed->AddCallback(eGuiMessage_TextBoxEnter, this, kGuiCallback(InputCallback));
	vPos.x = fPadding;
	vPos.y += mpInputMaxLimitMaxSpeed->GetSize().y + fPadding;

	pLimitSoundGroup->SetSize(cVector2f(pLimitSoundGroup->GetSize().x, vPos.y));
	vPos.y = pLimitSoundGroup->GetLocalPosition().y + pLimitSoundGroup->GetSize().y + fPadding;

	////////////////////////////////////////////

	fInputWidth = apParentTab->GetSize().x - fTextInputWidthReserve;
	fFileInputWidth = fInputWidth - ((fPadding * 0.5f) + mpInpMoveType->GetInputWidget()->GetSize().y);

	mpLabelBreakSound = mpSet->CreateWidgetLabel(vPos, cVector2f(fInputWidth, fFontY), _W("Break Sound"), apParentTab);
	vPos.y += mpLabelBreakSound->GetSize().y;

	mpInputBreakSound = mpSet->CreateWidgetTextBox(vPos, fFileInputWidth, _W(""), apParentTab);
	mpInputBreakSound->AddCallback(eGuiMessage_TextBoxEnter, this, kGuiCallback(InputCallback));
	mpInputBreakSound->SetToolTip(_W("Sound to play when the joint breaks."));
	vPos.x += mpInputBreakSound->GetSize().x + (fPadding*0.5f);

	mpButtonBreakSoundBrowse = mpSet->CreateWidgetButton(vPos, mpInputBreakSound->GetSize().y, _W("..."), apParentTab);
	mpButtonBreakSoundBrowse->AddCallback(eGuiMessage_ButtonPressed, this, kGuiCallback(BrowseButton_OnPressed));


	////////////////////////////////////////////

	tWidgetVec vTabWidgets = {
		mpInputMoveSound,
		mpInputMinMoveSpeed, mpInputMinMoveFreq, mpInputMinMoveFreqSpeed, mpInputMinMoveVolume,
		mpInputMaxMoveFreq, mpInputMaxMoveFreqSpeed, mpInputMaxMoveVolume,
		mpInputMiddleMoveSpeed, mpInputMiddleMoveVolume,
		mpInputMinLimitSound, mpInputMinLimitMinSpeed, mpInputMinLimitMaxSpeed,
		mpInputMaxLimitSound, mpInputMaxLimitMinSpeed, mpInputMaxLimitMaxSpeed,
		mpInputBreakSound
	};

	for (size_t i = 0; i < vTabWidgets.size(); ++i)
	{
		if (vTabWidgets[i])
			mpSet->AddToTabOrder(vTabWidgets[i]);
	}
}

//----------------------------------------------------------------------------

void cEditorWindowEntityEditBoxJoint::AddPropertySetBall(cWidgetTab* apParentTab)
{
	const float fPadding = mpEditor->GetUserInterfacePadding();
	const float fTextInputWidthReserve = (fPadding * 2) + mpSkin->GetAttribute(eGuiSkinAttribute_SliderButtonSize).x;
	const float fInputWidth = apParentTab->GetSize().x - fTextInputWidthReserve;
	const float fFontY = mpSkin->GetFont(eGuiSkinFont_Default)->mvSize.y;

	/////////////////////////////////////////////////
	
	cVector3f vPos = cVector3f(fPadding, fPadding, 0.1f);
	const tWString sLimitTT = _W(" Values lower than 1.0 disable the limit.");

	mpLabelMaxConeAngle = mpSet->CreateWidgetLabel(vPos, cVector2f(fInputWidth, fFontY), _W("Max. Cone Angle"), apParentTab);
	vPos.y+= mpLabelMaxConeAngle->GetSize().y;

	mpInputMaxConeAngle = mpSet->CreateWidgetTextBox(vPos, fInputWidth, _W(""), apParentTab, eWidgetTextBoxInputType_Numeric);
	mpInputMaxConeAngle->AddCallback(eGuiMessage_TextBoxEnter, this, kGuiCallback(InputCallback));
	mpInputMaxConeAngle->SetDecimals(3);
	mpInputMaxConeAngle->SetToolTip(_W("Maximum allowed swing on the origin.")+sLimitTT);
	mpInputMaxConeAngle->SetUpperBound(true, 180.0f);
	mpInputMaxConeAngle->SetLowerBound(true, 0.0f);
	mpSet->AddToTabOrder(mpInputMaxConeAngle);
	vPos.y += mpInputMaxConeAngle->GetSize().y + fPadding;

	/////////////////////////////////////////////////

	mpLabelMaxTwistAngle = mpSet->CreateWidgetLabel(vPos, cVector2f(fInputWidth, fFontY), _W("Max. Twist Angle"), apParentTab);
	vPos.y+= mpLabelMaxTwistAngle->GetSize().y;

	mpInputMaxTwistAngle = mpSet->CreateWidgetTextBox(vPos, fInputWidth, _W(""), apParentTab, eWidgetTextBoxInputType_Numeric);
	mpInputMaxTwistAngle->AddCallback(eGuiMessage_TextBoxEnter, this, kGuiCallback(InputCallback));
	mpInputMaxTwistAngle->SetDecimals(3);
	mpInputMaxTwistAngle->SetToolTip(_W("Maximum allowed rotation on the origin axis.")+sLimitTT);
	mpInputMaxTwistAngle->SetUpperBound(true, 90.0f);
	mpInputMaxTwistAngle->SetLowerBound(true, 0.0f);
	mpSet->AddToTabOrder(mpInputMaxTwistAngle);
}

//----------------------------------------------------------------------------

void cEditorWindowEntityEditBoxJoint::AddPropertySetHinge(cWidgetTab* apParentTab)
{
	const float fPadding = mpEditor->GetUserInterfacePadding();
	const float fTextInputWidthReserve = (fPadding * 2) + mpSkin->GetAttribute(eGuiSkinAttribute_SliderButtonSize).x;
	const float fInputWidth = apParentTab->GetSize().x - fTextInputWidthReserve;
	const float fFontY = mpSkin->GetFont(eGuiSkinFont_Default)->mvSize.y;

	/////////////////////////////////////////////////

	cVector3f vPos = cVector3f(fPadding,fPadding,0.1f);
	const tWString sLimitTT = _W(" degree the hinge rotates to. To disable the limit, both min. and max. angles must be 0.0.");

	mpLabelMinAngle = mpSet->CreateWidgetLabel(vPos, cVector2f(fInputWidth, fFontY), _W("Min. Angle"), apParentTab);
	vPos.y+=mpLabelMinAngle->GetSize().y;

	mpInputMinAngle = mpSet->CreateWidgetTextBox(vPos, fInputWidth, _W(""), apParentTab, eWidgetTextBoxInputType_Numeric);
	mpInputMinAngle->AddCallback(eGuiMessage_TextBoxEnter, this, kGuiCallback(InputCallback));
	mpInputMinAngle->SetToolTip(_W("Lowest")+sLimitTT);
	mpInputMinAngle->SetUpperBound(true, 180.0f);
	mpInputMinAngle->SetLowerBound(true, -180.0f);
	mpInputMinAngle->SetDecimals(3);
	mpSet->AddToTabOrder(mpInputMinAngle);
	vPos.y += mpInputMinAngle->GetSize().y + fPadding;

	/////////////////////////////////////////////////

	mpLabelMaxAngle = mpSet->CreateWidgetLabel(vPos, cVector2f(fInputWidth, fFontY), _W("Max. Angle"), apParentTab);
	vPos.y += mpLabelMaxAngle->GetSize().y;

	mpInputMaxAngle = mpSet->CreateWidgetTextBox(vPos, fInputWidth, _W(""), apParentTab, eWidgetTextBoxInputType_Numeric);
	mpInputMaxAngle->AddCallback(eGuiMessage_TextBoxEnter, this, kGuiCallback(InputCallback));
	mpInputMaxAngle->SetToolTip(_W("Highest")+sLimitTT);
	mpInputMaxAngle->SetUpperBound(true, 180.0f);
	mpInputMaxAngle->SetLowerBound(true, -180.0f); 
	mpInputMaxAngle->SetDecimals(3);
	mpSet->AddToTabOrder(mpInputMaxAngle);

}

//----------------------------------------------------------------------------

void cEditorWindowEntityEditBoxJoint::AddPropertySetScrewSlider(cWidgetTab* apParentTab)
{
	const float fPadding = mpEditor->GetUserInterfacePadding();
	const float fTextInputWidthReserve = (fPadding * 2) + mpSkin->GetAttribute(eGuiSkinAttribute_SliderButtonSize).x;
	const float fInputWidth = apParentTab->GetSize().x - fTextInputWidthReserve;
	const float fFontY = mpSkin->GetFont(eGuiSkinFont_Default)->mvSize.y;

	/////////////////////////////////////////////////
	
	cVector3f vPos = cVector3f(fPadding, fPadding,0.1f);
	const tWString sLimitTT = _W("To disable the limit, both min. and max. distances must be 0.0.");

	mpLabelMinDistance = mpSet->CreateWidgetLabel(vPos, cVector2f(fInputWidth, fFontY), _W("Min. Distance"), apParentTab);
	vPos.y+= mpLabelMinDistance->GetSize().y;

	mpInputMinDistance = mpSet->CreateWidgetTextBox(vPos, fInputWidth, _W(""), apParentTab, eWidgetTextBoxInputType_Numeric);
	mpInputMinDistance->AddCallback(eGuiMessage_TextBoxEnter, this, kGuiCallback(InputCallback));
	mpInputMinDistance->SetDecimals(3);
	mpInputMinDistance->SetToolTip(sLimitTT);
	mpSet->AddToTabOrder(mpInputMinDistance);
	vPos.y += mpInputMinDistance->GetSize().y + fPadding;

	/////////////////////////////////////////////////

	mpLabelMaxDistance = mpSet->CreateWidgetLabel(vPos, cVector2f(fInputWidth, fFontY), _W("Max. Distance"), apParentTab);
	vPos.y += mpLabelMaxDistance->GetSize().y;

	mpInputMaxDistance = mpSet->CreateWidgetTextBox(vPos, fInputWidth, _W(""), apParentTab, eWidgetTextBoxInputType_Numeric);
	mpInputMaxDistance->AddCallback(eGuiMessage_TextBoxEnter, this, kGuiCallback(InputCallback));
	mpInputMaxDistance->SetToolTip(sLimitTT);
	mpInputMaxDistance->SetDecimals(3);
	mpSet->AddToTabOrder(mpInputMaxDistance);
}


//----------------------------------------------------------------------------

bool cEditorWindowEntityEditBoxJoint::InputCallback(iWidget* apWidget, const cGuiMessageData& aData)
{
	int lID = mpEntity->GetID();
	iEditorWorld* pLevel = mpEditor->GetEditorWorld();
	cResources* pRes = mpEditor->GetEngine()->GetResources();

	tString sFile = cString::To8Char(apWidget->GetText());

	cSoundEntityData* pSound = pRes->GetSoundEntityManager()->CreateSoundEntity(sFile);

	iEditorAction* pAction=NULL;

	//////////////////////////////////
	// Sticky Min Limit
	if(apWidget == mpCheckBoxStickyMinLimit)

	{
		pAction = mpEntity->CreateSetPropertyActionBool(eJointBool_StickyMinLimit, mpCheckBoxStickyMinLimit->IsChecked());
	}
	//////////////////////////////////
	// Sticky Min Limit
	if(apWidget == mpCheckBoxStickyMaxLimit)
	{
		pAction = mpEntity->CreateSetPropertyActionBool(eJointBool_StickyMaxLimit, mpCheckBoxStickyMaxLimit->IsChecked());
	}
	//////////////////////////////////
	// Move Sound
	else if(apWidget == mpInputMoveSound)
	{
		if(pSound==NULL && sFile!="")
		{
			apWidget->SetText(_W(""));
		}
		else
			pAction = mpEntity->CreateSetPropertyActionString(eJointStr_MoveSound, sFile);
	}
	//////////////////////////////////
	// Min Limit Sound
	else if(apWidget == mpInputMinLimitSound)
	{
		if(pSound==NULL && sFile!="")
		{
			apWidget->SetText(_W(""));
		}
		else
			pAction = mpEntity->CreateSetPropertyActionString(eJointStr_MinLimitSound, sFile);
	}
	//////////////////////////////////
	// Max Limit Sound
	else if(apWidget == mpInputMaxLimitSound)
	{
		if(pSound==NULL && sFile!="")
		{
			apWidget->SetText(_W(""));
		}
		else
			pAction = mpEntity->CreateSetPropertyActionString(eJointStr_MaxLimitSound, sFile);
	}
	//////////////////////////////////
	// Min Limit Min Speed
	else if(apWidget == mpInputMinLimitMinSpeed)
	{
		pAction = mpEntity->CreateSetPropertyActionFloat(eJointFloat_MinLimitMinSpeed, mpInputMinLimitMinSpeed->GetNumericValue());
	}
	//////////////////////////////////
	// Min Limit Max Speed
	else if(apWidget == mpInputMinLimitMaxSpeed)
	{
		pAction = mpEntity->CreateSetPropertyActionFloat(eJointFloat_MinLimitMaxSpeed, mpInputMinLimitMaxSpeed->GetNumericValue());
	}
	//////////////////////////////////
	// Max Limit Min Speed
	else if(apWidget == mpInputMaxLimitMinSpeed)
	{
		pAction = mpEntity->CreateSetPropertyActionFloat(eJointFloat_MaxLimitMinSpeed, mpInputMaxLimitMinSpeed->GetNumericValue());
	}
	//////////////////////////////////
	// Max Limit Max Speed
	else if(apWidget == mpInputMaxLimitMaxSpeed)
	{
		pAction = mpEntity->CreateSetPropertyActionFloat(eJointFloat_MaxLimitMaxSpeed, mpInputMaxLimitMaxSpeed->GetNumericValue());
	}
	//////////////////////////////////
	// Min Move Speed
	else if(apWidget == mpInputMinMoveSpeed)
	{
		pAction = mpEntity->CreateSetPropertyActionFloat(eJointFloat_MinMoveSpeed, mpInputMinMoveSpeed->GetNumericValue());
	}
	//////////////////////////////////
	// Min Move Freq
	else if(apWidget == mpInputMinMoveFreq)
	{
		pAction = mpEntity->CreateSetPropertyActionFloat(eJointFloat_MinMoveFreq, mpInputMinMoveFreq->GetNumericValue());
	}
	//////////////////////////////////
	// Min Move Freq Speed
	else if(apWidget == mpInputMinMoveFreqSpeed)
	{
		pAction = mpEntity->CreateSetPropertyActionFloat(eJointFloat_MinMoveFreqSpeed, mpInputMinMoveFreqSpeed->GetNumericValue());
	}
	//////////////////////////////////
	// Min Move Volume
	else if(apWidget == mpInputMinMoveVolume)
	{
		pAction = mpEntity->CreateSetPropertyActionFloat(eJointFloat_MinMoveVolume, mpInputMinMoveVolume->GetNumericValue());
	}
	//////////////////////////////////
	// Max Move Speed
	//else if(apWidget == mpInputMaxMoveSpeed)
	//{
	//	pAction = mpEntity->CreateSetPropertyActionFloat(eJointFloat_MaxMoveSpeed, mpInputMaxMoveSpeed->GetNumericValue());
	//}
	//////////////////////////////////
	// Max Move Freq
	else if(apWidget == mpInputMaxMoveFreq)
	{
		pAction = mpEntity->CreateSetPropertyActionFloat(eJointFloat_MaxMoveFreq, mpInputMaxMoveFreq->GetNumericValue());
	}
	//////////////////////////////////
	// Max Move Freq Speed
	else if(apWidget == mpInputMaxMoveFreqSpeed)
	{
		pAction = mpEntity->CreateSetPropertyActionFloat(eJointFloat_MaxMoveFreqSpeed, mpInputMaxMoveFreqSpeed->GetNumericValue());
	}
	//////////////////////////////////
	// Max Move Volume
	else if(apWidget == mpInputMaxMoveVolume)
	{
		pAction = mpEntity->CreateSetPropertyActionFloat(eJointFloat_MaxMoveVolume, mpInputMaxMoveVolume->GetNumericValue());
	}
	//////////////////////////////////
	// Middle Move Speed
	else if(apWidget == mpInputMiddleMoveSpeed)
	{
		pAction = mpEntity->CreateSetPropertyActionFloat(eJointFloat_MiddleMoveSpeed, mpInputMiddleMoveSpeed->GetNumericValue());
	}
	//////////////////////////////////
	// Middle Move Volume
	else if(apWidget == mpInputMiddleMoveVolume)
	{
		pAction = mpEntity->CreateSetPropertyActionFloat(eJointFloat_MiddleMoveVolume, mpInputMiddleMoveVolume->GetNumericValue());
	}
	//////////////////////////////////
	// Limit Step Count
	else if(apWidget == mpInputLimitStepCount)
	{
		pAction = mpEntity->CreateSetPropertyActionInt(eJointInt_LimitAutoSleepNumSteps, (int)mpInputLimitStepCount->GetNumericValue());
	}
	//////////////////////////////////
	// Collide bodies
	else if(apWidget == mpCheckBoxCollideBodies)
	{
		pAction = mpEntity->CreateSetPropertyActionBool(eJointBool_CollideBodies, mpCheckBoxCollideBodies->IsChecked());
	}
	//////////////////////////////////
	// Breakable
	else if(apWidget == mpCheckBoxBreakable)
	{
		pAction = mpEntity->CreateSetPropertyActionBool(eJointBool_Breakable, mpCheckBoxBreakable->IsChecked());
	}
	//////////////////////////////////
	// Break Force
	else if(apWidget == mpInputBreakForce)
	{
		pAction = mpEntity->CreateSetPropertyActionFloat(eJointFloat_BreakForce, mpInputBreakForce->GetNumericValue());
	}
	//////////////////////////////////
	// Break Sound
	else if(apWidget == mpInputBreakSound)
	{
		if(pSound==NULL && sFile!="")
		{
			apWidget->SetText(_W(""));
		}
		else
			pAction = mpEntity->CreateSetPropertyActionString(eJointStr_BreakSound, sFile);
	}
	//////////////////////////////////
	// Ball : Max Cone Angle
	else if(apWidget == mpInputMaxConeAngle)
	{
		pAction = mpEntity->CreateSetPropertyActionFloat(eJointBallFloat_MaxConeAngle, mpInputMaxConeAngle->GetNumericValue());
	}
	//////////////////////////////////
	// Ball : Max Twist Angle
	else if(apWidget == mpInputMaxTwistAngle)
	{
		pAction = mpEntity->CreateSetPropertyActionFloat(eJointBallFloat_MaxTwistAngle, mpInputMaxTwistAngle->GetNumericValue());
	}
	/*
	//////////////////////////////////
	// Ball : Cone Pin
	else if(apWidget == mvInputConePin[0] || 
			apWidget == mvInputConePin[1] ||
			apWidget == mvInputConePin[2])
	{
		cVector3f vTemp;
		for(int i=0;i<3;++i)
		{
			vTemp.v[i] = mvInputConePin[i]->GetNumericValue();
		}

		pAction = hplNew( cEditorActionJointBallSetVector3Property,(lID, 
															  pLevel, 
															  eEditorJointBallVector3Property_ConePin, 
															  vTemp));
	}*/
	//////////////////////////////////
	// Hinge : Min Angle
	else if(apWidget == mpInputMinAngle)
	{
		pAction = mpEntity->CreateSetPropertyActionFloat(eJointHingeFloat_MinAngle, mpInputMinAngle->GetNumericValue());
	}
	//////////////////////////////////
	// Hinge : Max Angle
	else if(apWidget == mpInputMaxAngle)
	{
		pAction = mpEntity->CreateSetPropertyActionFloat(eJointHingeFloat_MaxAngle, mpInputMaxAngle->GetNumericValue());
	}
	//////////////////////////////////
	// Screw & Slider : Min Distance
	else if(apWidget == mpInputMinDistance)
	{
		int prop = -1;
		if(mpEntity->GetJointType()==eEditorEntityJointType_Screw)
			prop = eJointScrewFloat_MinDistance;
		else
			prop = eJointSliderFloat_MinDistance;

		pAction = mpEntity->CreateSetPropertyActionFloat(prop, mpInputMinDistance->GetNumericValue());
	}
	//////////////////////////////////
	// Screw & Slider : Max Distance
	else if(apWidget == mpInputMaxDistance)
	{
		int prop = -1;
		if(mpEntity->GetJointType()==eEditorEntityJointType_Screw)
			prop = eJointScrewFloat_MaxDistance;
		else
			prop = eJointSliderFloat_MaxDistance;

		pAction = mpEntity->CreateSetPropertyActionFloat(prop, mpInputMaxDistance->GetNumericValue());
	}
	/*
	//////////////////////////////////
	// Screw & Slider : Pin
	else if(apWidget == mvInputPin[0] || 
			apWidget == mvInputPin[1] ||
			apWidget == mvInputPin[2])
	{
		cVector3f vTemp;
		for(int i=0;i<3;++i)
		{
			vTemp.v[i] = mvInputPin[i]->GetNumericValue();
		}

		if(mpEntity->GetJointType()==eEditorEntityJointType_Screw)
		{
			pAction = hplNew( cEditorActionJointScrewSetVector3Property,(lID, 
																		 pLevel,
																		 eEditorJointScrewVector3Property_Pin,
																		 vTemp));
		}
		else
		{
			pAction = hplNew( cEditorActionJointSliderSetVector3Property,(lID, 
																		  pLevel,
																		  eEditorJointSliderVector3Property_Pin,
																		  vTemp));
		}
	}*/

	//////////////////////////////////
	// Execute action
	mpEditor->AddAction(pAction);

	return true;
}
kGuiCallbackDeclaredFuncEnd(cEditorWindowEntityEditBoxJoint, InputCallback);

//----------------------------------------------------------------------------

bool cEditorWindowEntityEditBoxJoint::Button_OnPressed(iWidget* apWidget, const cGuiMessageData& aData)
{
	mpCurrentBodyHighlighter = hplNew( cEntitySelectorHighlighter,(mpEditMode));
	mpCurrentBodyHighlighter->GetFilter()->SetTypeFilter(eEditorEntityType_Body, true);

	if(apWidget == mvButtons[0])
	{
		mpCurrentBodyHighlighter->SetMouseUpCallback(this, kGuiCallback(SetParentBodyCallback));
	}
	else if(apWidget == mvButtons[1])
	{
		mpCurrentBodyHighlighter->SetMouseUpCallback(this, kGuiCallback(SetChildBodyCallback));
	}

	mpEditMode->SetCurrentEntitySelector(mpCurrentBodyHighlighter);

	return true;
}
kGuiCallbackDeclaredFuncEnd(cEditorWindowEntityEditBoxJoint, Button_OnPressed);


//----------------------------------------------------------------------------

bool cEditorWindowEntityEditBoxJoint::BrowseButton_OnPressed(iWidget* apWidget, const cGuiMessageData& aData)
{
	tGuiCallbackFunc pFunc = NULL;

	if(apWidget == mpButtonMoveSoundBrowse)
	{
		pFunc = kGuiCallback(FileMoveSoundCallback);
	}
	else if(apWidget == mpButtonBreakSoundBrowse)
	{
		pFunc = kGuiCallback(FileBreakSoundCallback);
	}
	else if(apWidget == mpButtonMinLimitSoundBrowse)
	{
		pFunc = kGuiCallback(FileMinLimitSoundCallback);
	}
	else if(apWidget == mpButtonMaxLimitSoundBrowse)
	{
		pFunc = kGuiCallback(FileMaxLimitSoundCallback);
	}

	mpEditor->ShowLoadFilePicker(mvLoadedFiles, msLastPath, this, pFunc, _W("Sounds"), tWStringList(1,_W("*.snt")));

	return true;
}
kGuiCallbackDeclaredFuncEnd(cEditorWindowEntityEditBoxJoint, BrowseButton_OnPressed);

//----------------------------------------------------------------------------

bool cEditorWindowEntityEditBoxJoint::SetParentBodyCallback(iWidget* apWidget, const cGuiMessageData& aData)
{
	AttachBodyToJoint(eJointInt_ParentID);
	return true;
}
kGuiCallbackDeclaredFuncEnd(cEditorWindowEntityEditBoxJoint, SetParentBodyCallback);

//----------------------------------------------------------------------------

bool cEditorWindowEntityEditBoxJoint::SetChildBodyCallback(iWidget* apWidget, const cGuiMessageData& aData)
{
	AttachBodyToJoint(eJointInt_ChildID);
	return true;
}
kGuiCallbackDeclaredFuncEnd(cEditorWindowEntityEditBoxJoint, SetChildBodyCallback);

//----------------------------------------------------------------------------

void cEditorWindowEntityEditBoxJoint::AttachBodyToJoint(int alBodyType)
{
	if(mpCurrentBodyHighlighter==NULL)
		return;

	///////////////////////////////////////////////////////////
	// Get old and new bodies
	cEntityWrapperBody* pOldBody = NULL;
	cEntityWrapperBody* pOtherBody = NULL;
	switch(alBodyType)
	{
	case eJointInt_ParentID:
		pOldBody = mpEntity->GetParentBody();
		pOtherBody = mpEntity->GetChildBody();
		break;
	case eJointInt_ChildID:
		pOldBody = mpEntity->GetChildBody();
		pOtherBody = mpEntity->GetParentBody();
		break;
	default:
		break;
	}
	cEntityWrapperBody* pNewBody = (cEntityWrapperBody*)mpCurrentBodyHighlighter->GetPickedEntity();

	///////////////////////////////////////////////////////////
	// If old body and new body are the same, nothing to do
	if(pOldBody==pNewBody)
		return;

	///////////////////////////////////////////////////////////
	// If parent and child bodies are the same, show message and exit
	if(pNewBody!=NULL && pNewBody==pOtherBody)
	{
		mpSet->CreatePopUpMessageBox( _W("Warning"), _W("Parent and child bodies must be different"), _W("Continue"), _W(""), this, NULL );
	}
	else
	{
		int lBodyID = -1;
		if(pNewBody) lBodyID = pNewBody->GetID();
		
		iEditorAction* pAction = mpEntity->CreateSetPropertyActionInt(alBodyType, lBodyID);
		//iEditorAction* pAction = hplNew( cEditorActionJointAttachBody,(mpEntity->GetID(), mpEditMode->GetEditorWorld(), aBody, lBodyID));
		mpEditor->AddAction(pAction);
	}

	hplDelete(mpCurrentBodyHighlighter);
	mpCurrentBodyHighlighter = NULL;

	
	mpEditMode->SetCurrentEntitySelector(NULL);
}

//----------------------------------------------------------------------------

bool cEditorWindowEntityEditBoxJoint::FileMoveSoundCallback(iWidget* apWidget, const cGuiMessageData& aData)
{
	if(aData.mlVal==1)
	{
		msLastPath = cString::GetFilePathW(mvLoadedFiles.front());
		tWString sFilename = cString::GetFileNameW(mvLoadedFiles.front());

		mpInputMoveSound->SetText(sFilename);
		InputCallback(mpInputMoveSound, cGuiMessageData());
	}

	return true;
}
kGuiCallbackDeclaredFuncEnd(cEditorWindowEntityEditBoxJoint, FileMoveSoundCallback);

//----------------------------------------------------------------------------

bool cEditorWindowEntityEditBoxJoint::FileBreakSoundCallback(iWidget* apWidget, const cGuiMessageData& aData)
{
	if(aData.mlVal==1)
	{
		msLastPath = cString::GetFilePathW(mvLoadedFiles.front());
		tWString sFilename = cString::GetFileNameW(mvLoadedFiles.front());

		mpInputBreakSound->SetText(sFilename);
		InputCallback(mpInputBreakSound, cGuiMessageData());
	}

	return true;
}
kGuiCallbackDeclaredFuncEnd(cEditorWindowEntityEditBoxJoint, FileBreakSoundCallback);

//----------------------------------------------------------------------------

bool cEditorWindowEntityEditBoxJoint::FileMinLimitSoundCallback(iWidget* apWidget, const cGuiMessageData& aData)
{
	if(aData.mlVal==1)
	{
		msLastPath = cString::GetFilePathW(mvLoadedFiles.front());
		tWString sFilename = cString::GetFileNameW(mvLoadedFiles.front());

		mpInputMinLimitSound->SetText(sFilename);
		InputCallback(mpInputMinLimitSound, cGuiMessageData());
	}

	return true;
}
kGuiCallbackDeclaredFuncEnd(cEditorWindowEntityEditBoxJoint, FileMinLimitSoundCallback);

//----------------------------------------------------------------------------

bool cEditorWindowEntityEditBoxJoint::FileMaxLimitSoundCallback(iWidget* apWidget, const cGuiMessageData& aData)
{
	if(aData.mlVal==1)
	{
		msLastPath = cString::GetFilePathW(mvLoadedFiles.front());
		tWString sFilename = cString::GetFileNameW(mvLoadedFiles.front());

		mpInputMaxLimitSound->SetText(sFilename);
		InputCallback(mpInputMaxLimitSound, cGuiMessageData());
	}

	return true;
}
kGuiCallbackDeclaredFuncEnd(cEditorWindowEntityEditBoxJoint, FileMaxLimitSoundCallback);

//----------------------------------------------------------------------------

bool cEditorWindowEntityEditBoxJoint::WindowSpecificInputCallback(iEditorInput* apInput)
{
	if(cEditorWindowEntityEditBox::WindowSpecificInputCallback(apInput)==true)
		return true;

	iEditorAction* pAction = NULL;
	int lID = mpEntity->GetID();
	iEditorWorld* pWorld = mpEditor->GetEditorWorld();

	if(apInput==mpInpMoveType)
	{
		pAction = mpEntity->CreateSetPropertyActionString(eJointStr_MoveType, cString::To8Char(mpInpMoveType->GetEnumValue(mpInpMoveType->GetValue())));
		//pAction = hplNew(cEditorActionJointSetStringProperty,(lID, pWorld, eEditorJointStringProperty_MoveType, cString::To8Char(mpInpMoveType->GetEnumValue(mpInpMoveType->GetValue()))));
	}

	mpEditor->AddAction(pAction);

	return true;
}

//----------------------------------------------------------------------------

//----------------------------------------------------------------------------

//----------------------------------------------------------------------------
