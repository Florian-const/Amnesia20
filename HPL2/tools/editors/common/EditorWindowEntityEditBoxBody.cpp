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

#include "EditorWindowEntityEditBoxBody.h"

#include "EntityWrapperBody.h"

#include "EditorEditModeSelect.h"

#include "EditorActionsBodies.h"
#include "EditorActionEntity.h"
#include "EditorHelper.h"

#include "EditorInput.h"

#include <algorithm>

//----------------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////////
// CONSTRUCTORS
//////////////////////////////////////////////////////////////////////////////

//----------------------------------------------------------------------------

cEditorWindowEntityEditBoxBody::cEditorWindowEntityEditBoxBody(cEditorEditModeSelect* apEditMode, cEntityWrapperBody* apObject) : cEditorWindowEntityEditBox(apEditMode,apObject)
{
	mpEntity = apObject;
}

//----------------------------------------------------------------------------

cEditorWindowEntityEditBoxBody::~cEditorWindowEntityEditBoxBody()
{
}

//----------------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////////
// PUBLIC METHODS
//////////////////////////////////////////////////////////////////////////////

//----------------------------------------------------------------------------

void cEditorWindowEntityEditBoxBody::Create()
{
	const float fPadding = mpEditor->GetUserInterfacePadding();
	const float fTabLabelWidth = (mpTabs->GetSize().x) / 3;

	////////////////////////////////////////
	// Properties in Tab 'General'
	mpTabGeneral = mpTabs->AddTab(_W("General"));
	mpTabGeneral->GetTabLabel()->SetSize(cVector2f(fTabLabelWidth - (fPadding *2), mpTabGeneral->GetTabLabel()->GetSize().y));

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
	mpTabBody = mpTabs->AddTab(_W("Body"));
	mpTabBody->GetTabLabel()->SetSize(cVector2f(fTabLabelWidth - (fPadding * 2), mpTabBody->GetTabLabel()->GetSize().y));
	AddPropertySetBody(mpTabBody);

	////////////////////////////////////////
	// Attachment stuff
	mpTabAttachments = mpTabs->AddTab(_W("Attachments"));
	mpTabAttachments->GetTabLabel()->SetSize(cVector2f(fTabLabelWidth, mpTabAttachments->GetTabLabel()->GetSize().y));
	AddPropertySetAttachments(mpTabAttachments);
}

//----------------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////////
// PROTECTED METHODS
//////////////////////////////////////////////////////////////////////////////

//----------------------------------------------------------------------------

void cEditorWindowEntityEditBoxBody::AddPropertySetBody(cWidgetTab* apParentTab)
{
	const float fPadding = mpEditor->GetUserInterfacePadding();
	const float fTextInputWidthReserve = (fPadding * 2) + mpSkin->GetAttribute(eGuiSkinAttribute_SliderButtonSize).x;
	const float fInputWidth = apParentTab->GetSize().x - fTextInputWidthReserve;
	const float fFontY = mpSkin->GetFont(eGuiSkinFont_Default)->mvSize.y;

	cVector3f vPos = cVector3f(fPadding, fPadding,0.1f);
	
	////////////////////
	// Material
	mpLabelMaterial = mpSet->CreateWidgetLabel(vPos, cVector2f(fInputWidth, fFontY), _W("Body Material"), apParentTab);
	vPos.y += mpLabelMaterial->GetSize().y;

	mpComboBoxMaterial = mpSet->CreateWidgetComboBox(vPos, fInputWidth, _W(""), apParentTab);
	
	cSurfaceDataIterator it = mpEditor->GetEngine()->GetPhysics()->GetSurfaceDataIterator();
	while(it.HasNext())
	{
        cSurfaceData* pSData = (cSurfaceData*)it.Next();
		tString sMaterialName = pSData->GetName();
		mpComboBoxMaterial->AddItem(sMaterialName);
	}

	mpComboBoxMaterial->AddCallback(eGuiMessage_SelectionChange, this, kGuiCallback(InputCallback));
	vPos.y += mpComboBoxMaterial->GetSize().y + (fPadding*0.5f);

	////////////////////
	// Surface Effects
	mpInpUseSurfaceEffects = CreateInputBool(vPos, _W("Has Surface Effects"), "", apParentTab);
	mpInpUseSurfaceEffects->GetInputWidget()->SetToolTip(_W("If false, particles and sounds will not be created on impacts, scrapes, hits."));
	vPos.y += mpInpUseSurfaceEffects->GetSize().y + fPadding;

	////////////////////
	// Mass
	mpLabelMass = mpSet->CreateWidgetLabel(vPos, cVector2f(fInputWidth, fFontY), _W("Mass"), apParentTab);
	vPos.y += mpLabelMass->GetSize().y;
	
	mpInputMass = mpSet->CreateWidgetTextBox(vPos, fInputWidth, _W(""), apParentTab, eWidgetTextBoxInputType_Numeric, 0.5f);
	mpInputMass->AddCallback(eGuiMessage_TextBoxEnter, this, kGuiCallback(InputCallback));
	mpInputMass->SetLowerBound(true, 0.0f);
	mpInputMass->SetToolTip(_W("How heavy the body is. 0: static."));
	vPos.y += mpInputMass->GetSize().y + (fPadding*0.5f);
    
	////////////////////
	// Gravity
	mpInpHasGravity = CreateInputBool(vPos, _W("Has Gravity"), "", apParentTab);
	vPos.y += mpInpUseSurfaceEffects->GetSize().y+fPadding;

	////////////////////
	// Ang. Damping
	mpLabelAngularDamping = mpSet->CreateWidgetLabel(vPos, cVector2f(fInputWidth, fFontY), _W("Angular Damping"), apParentTab);
	vPos.y += mpLabelAngularDamping->GetSize().y;
	
	mpInputAngularDamping = mpSet->CreateWidgetTextBox(vPos, fInputWidth, _W(""), apParentTab, eWidgetTextBoxInputType_Numeric, 0.5f);
	mpInputAngularDamping->AddCallback(eGuiMessage_TextBoxEnter, this, kGuiCallback(InputCallback));
	mpInputAngularDamping->SetLowerBound(true, 0.0f);
	mpInputAngularDamping->SetUpperBound(true, 1.0f);
	mpInputAngularDamping->SetToolTip(_W("How quickly the body's spinning slows down."));
	vPos.y += mpInputAngularDamping->GetSize().y + fPadding;

	////////////////////
	// Lin. Damping
	mpLabelLinearDamping = mpSet->CreateWidgetLabel(vPos, cVector2f(fInputWidth, fFontY), _W("Linear Damping"), apParentTab);
	vPos.y += mpLabelLinearDamping->GetSize().y;
	
	mpInputLinearDamping = mpSet->CreateWidgetTextBox(vPos, fInputWidth, _W(""), apParentTab, eWidgetTextBoxInputType_Numeric, 0.5f);
	mpInputLinearDamping->AddCallback(eGuiMessage_TextBoxEnter, this, kGuiCallback(InputCallback));
	mpInputLinearDamping->SetLowerBound(true, 0.0f);
	mpInputLinearDamping->SetUpperBound(true, 1.0f);
	mpInputLinearDamping->SetToolTip(_W("How quickly the body's movement slows down."));
	vPos.y += mpInputLinearDamping->GetSize().y + fPadding;

	////////////////////
	// Ang. Speed
	mpLabelMaxAngularSpeed = mpSet->CreateWidgetLabel(vPos, cVector2f(fInputWidth, fFontY), _W("Max. Angular Speed"), apParentTab);
	vPos.y += mpLabelMaxAngularSpeed->GetSize().y;
	
	mpInputMaxAngularSpeed = mpSet->CreateWidgetTextBox(vPos, fInputWidth, _W(""), apParentTab, eWidgetTextBoxInputType_Numeric, 0.5f);
	mpInputMaxAngularSpeed->AddCallback(eGuiMessage_TextBoxEnter, this, kGuiCallback(InputCallback));
	mpInputMaxAngularSpeed->SetLowerBound(true, 0.0f);
	mpInputMaxAngularSpeed->SetToolTip(_W("Maximum speed the body can spin."));
	vPos.y += mpInputMaxAngularSpeed->GetSize().y + fPadding;

	////////////////////
	// Lin. Speed
	mpLabelMaxLinearSpeed = mpSet->CreateWidgetLabel(vPos, cVector2f(fInputWidth, fFontY), _W("Max. Linear Speed"), apParentTab);
	vPos.y += mpLabelMaxLinearSpeed->GetSize().y;

	mpInputMaxLinearSpeed = mpSet->CreateWidgetTextBox(vPos, fInputWidth, _W(""), apParentTab, eWidgetTextBoxInputType_Numeric, 0.5f);
	mpInputMaxLinearSpeed->SetLowerBound(true, 0.0f);
	mpInputMaxLinearSpeed->SetToolTip(_W("Maximum speed the body can move."));
	mpInputMaxLinearSpeed->AddCallback(eGuiMessage_TextBoxEnter, this, kGuiCallback(InputCallback));
	vPos.y += mpInputMaxLinearSpeed->GetSize().y + fPadding;

	////////////////////
	// Buoyancy
	mpInpBuoyancyDensityMul = CreateInputNumber(vPos, _W("Buoyancy Multiplier"), "", apParentTab, fInputWidth, 0.1f);
	mpInpBuoyancyDensityMul->SetLowerBound(true, 0.0f);
	mpInpBuoyancyDensityMul->GetInputWidget()->SetToolTip(_W("How well the body floats in liquid."));
	vPos.y += mpInpBuoyancyDensityMul->GetSize().y+fPadding;

	////////////////////
	// Collisions
	mpCheckBoxCollideNonCharacter = mpSet->CreateWidgetCheckBox(vPos, 0, _W("Collides"), apParentTab);
	mpCheckBoxCollideNonCharacter->AddCallback(eGuiMessage_CheckChange, this, kGuiCallback(InputCallback));
	mpCheckBoxCollideNonCharacter->SetToolTip(_W("Applies to non-characters only."));
	vPos.y += mpCheckBoxCollideNonCharacter->GetSize().y + (fPadding*0.5f);
	
	mpCheckBoxCollideCharacter = mpSet->CreateWidgetCheckBox(vPos, 0, _W("Collides (Characters)"), apParentTab);
	mpCheckBoxCollideCharacter->AddCallback(eGuiMessage_CheckChange, this, kGuiCallback(InputCallback));
	mpCheckBoxCollideCharacter->SetToolTip(_W("Applies to characters only."));
	vPos.y += mpCheckBoxCollideCharacter->GetSize().y + (fPadding * 0.5f);

	////////////////////
	// Cont. Collision
	mpCheckBoxContinuousCollision = mpSet->CreateWidgetCheckBox(vPos, 0, _W("Continuous Collision"), apParentTab);
	mpCheckBoxContinuousCollision->AddCallback(eGuiMessage_CheckChange, this, kGuiCallback(InputCallback));
	mpCheckBoxContinuousCollision->SetToolTip(_W("Checks for collision constantly. Can prevent physics bugs on fast/small/complex bodies."));
	vPos.y += mpCheckBoxContinuousCollision->GetSize().y + (fPadding * 0.5f);

	////////////////////
	// Can attach character
	mpCheckBoxCanAttachCharacter = mpSet->CreateWidgetCheckBox(vPos, 0, _W("Attaches Characters"), apParentTab);
	mpCheckBoxCanAttachCharacter->AddCallback(eGuiMessage_CheckChange, this, kGuiCallback(InputCallback));
	mpCheckBoxCanAttachCharacter->SetToolTip(_W("If characters (players, enemies, NPCs) will 'attach' (stick) to the body."));
	vPos.y += mpCheckBoxCanAttachCharacter->GetSize().y + (fPadding * 0.5f);

	////////////////////
	// Pushed by char. grav
	mpCheckBoxPushedByCharacterGravity = mpSet->CreateWidgetCheckBox(vPos, 0, _W("Pushed by Character Gravity"), apParentTab);
	mpCheckBoxPushedByCharacterGravity->AddCallback(eGuiMessage_CheckChange, this, kGuiCallback(InputCallback));
	mpCheckBoxPushedByCharacterGravity->SetToolTip(_W("If the body will be affected when a characters stands on top"));
	vPos.y += mpCheckBoxPushedByCharacterGravity->GetSize().y + (fPadding * 0.5f);

	////////////////////
	// Volatile
	mpCheckBoxVolatile = mpSet->CreateWidgetCheckBox(vPos, 0, _W("Volatile"), apParentTab);
	mpCheckBoxVolatile->AddCallback(eGuiMessage_CheckChange, this, kGuiCallback(InputCallback));
	mpCheckBoxVolatile->SetToolTip(_W("If a static (0 mass) body can disappear if required."));
	vPos.y += mpCheckBoxVolatile->GetSize().y + (fPadding * 0.5f);

	////////////////////
	// Sound Block
	mpCheckBoxBlocksSound = mpSet->CreateWidgetCheckBox(vPos, 0, _W("Blocks Sound"), apParentTab);
	mpCheckBoxBlocksSound->AddCallback(eGuiMessage_CheckChange, this, kGuiCallback(InputCallback));
	mpCheckBoxBlocksSound->SetToolTip(_W("Whether sounds occluded by this body will be muffled."));
	vPos.y += mpCheckBoxBlocksSound->GetSize().y + (fPadding * 0.5f);
}

//----------------------------------------------------------------------------

void cEditorWindowEntityEditBoxBody::OnUpdate(float afTimeStep)
{
	cEditorWindowEntityEditBox::OnUpdate(afTimeStep);

	if(mpComboBoxMaterial)
	{
		int lMaterialIdx = -1;
		tString sMaterial = mpEntity->GetMaterial();
		tString sDefaultMaterial = "Default";
		for(int i=0;i<(int)mpComboBoxMaterial->GetItemNum();++i)
		{
			tString sComboBoxMaterial = cString::To8Char(mpComboBoxMaterial->GetItemText(i));
			if(sComboBoxMaterial==sMaterial ||
			   lMaterialIdx<0 && sComboBoxMaterial==sDefaultMaterial)
			{
				lMaterialIdx = i;
			}
		}
		if(lMaterialIdx<0) lMaterialIdx = 0;
		if(sMaterial=="") mpEntity->SetMaterial(cString::To8Char(mpComboBoxMaterial->GetItemText(lMaterialIdx)));

		mpComboBoxMaterial->SetSelectedItem(lMaterialIdx, false, false);
	}

	float fMass = mpEntity->GetMass();

	if (mpInputMass){
		mpInputMass->SetNumericValue(fMass);
	}
	if (mpInputAngularDamping) {
		mpInputAngularDamping->SetNumericValue(mpEntity->GetAngularDamping());
		mpInputAngularDamping->SetEnabled(fMass > 0.0f);

		if (mpLabelAngularDamping)
			mpLabelAngularDamping->SetEnabled(fMass > 0.0f);
	}
	if (mpInputLinearDamping) {
		mpInputLinearDamping->SetNumericValue(mpEntity->GetLinearDamping());
		mpInputLinearDamping->SetEnabled(fMass > 0.0f);

		if (mpLabelLinearDamping)
			mpLabelLinearDamping->SetEnabled(fMass > 0.0f);
	}
	if (mpInputMaxAngularSpeed) {
		mpInputMaxAngularSpeed->SetNumericValue(mpEntity->GetMaxAngularSpeed());
		mpInputMaxAngularSpeed->SetEnabled(fMass > 0.0f);

		if (mpLabelMaxAngularSpeed)
			mpLabelMaxAngularSpeed->SetEnabled(fMass > 0.0f);
	} 
	if (mpInputMaxLinearSpeed) {
		mpInputMaxLinearSpeed->SetNumericValue(mpEntity->GetMaxLinearSpeed());
		mpInputMaxLinearSpeed->SetEnabled(fMass > 0.0f);

		if (mpLabelMaxLinearSpeed)
			mpLabelMaxLinearSpeed->SetEnabled(fMass > 0.0f);
	} 
	if (mpInpBuoyancyDensityMul) {
		mpInpBuoyancyDensityMul->SetValue(mpEntity->GetBuoyancyDensityMul(), false);
		mpInpBuoyancyDensityMul->SetEnabled(fMass > 0.0f);
	}

	bool bCollidesChar = mpEntity->CollidesCharacter();
	bool bCollidesNonChar = mpEntity->CollidesNonCharacter();

	if (mpCheckBoxCollideCharacter) 
		mpCheckBoxCollideCharacter->SetChecked(bCollidesChar, false);
	
	if (mpCheckBoxCollideNonCharacter) 
		mpCheckBoxCollideNonCharacter->SetChecked(bCollidesNonChar, false);
	
	if (mpCheckBoxContinuousCollision) {
		mpCheckBoxContinuousCollision->SetChecked(mpEntity->HasContinuousCollision(), false);
		mpCheckBoxContinuousCollision->SetEnabled(bCollidesChar || bCollidesNonChar);
	}

	if (mpCheckBoxCanAttachCharacter) {
		mpCheckBoxCanAttachCharacter->SetChecked(mpEntity->CanAttachCharacter(), false);
		mpCheckBoxCanAttachCharacter->SetEnabled(bCollidesChar);
	}
	
	if (mpCheckBoxPushedByCharacterGravity) {
		mpCheckBoxPushedByCharacterGravity->SetChecked(mpEntity->IsPushedByCharacterGravity(), false);
		mpCheckBoxPushedByCharacterGravity->SetEnabled(bCollidesChar);
	}
	
	if(mpCheckBoxBlocksSound) 
		mpCheckBoxBlocksSound->SetChecked(mpEntity->BlocksSound(), false);
	
	if (mpCheckBoxVolatile) {
		mpCheckBoxVolatile->SetChecked(mpEntity->IsVolatile(), false);
		mpCheckBoxVolatile->SetEnabled(fMass <= 0.0f);
	}
	
	if(mpInpUseSurfaceEffects) 
		mpInpUseSurfaceEffects->SetValue(mpEntity->UsesSurfaceEffects(), false);
	
	if (mpInpHasGravity){
		mpInpHasGravity->SetValue(mpEntity->HasGravity(), false);
		mpInpHasGravity->SetEnabled(fMass>0.0f);
	}
}

//----------------------------------------------------------------------------

bool cEditorWindowEntityEditBoxBody::InputCallback(iWidget* apWidget, const cGuiMessageData& aData)
{
	iEditorAction* pAction = NULL;

	int lID = mpEntity->GetID();
	iEditorWorld* pLevel = mpEditor->GetEditorWorld();

    ///////////////////////////////////////////
	// Material
	if(apWidget == mpComboBoxMaterial)
	{
		pAction = mpEntity->CreateSetPropertyActionString(eBodyStr_Material, cString::To8Char(mpComboBoxMaterial->GetText()));
	}
	///////////////////////////////////////////
	// Mass
	else if(apWidget == mpInputMass)
	{
		pAction = mpEntity->CreateSetPropertyActionFloat(eBodyFloat_Mass, mpInputMass->GetNumericValue());
		

	}
	///////////////////////////////////////////
	// Angular Damping
	else if(apWidget == mpInputAngularDamping)
	{
		pAction = mpEntity->CreateSetPropertyActionFloat(eBodyFloat_AngularDamping, mpInputAngularDamping->GetNumericValue());
	}
	///////////////////////////////////////////
	// Linear Damping
	else if(apWidget == mpInputLinearDamping)
	{
		pAction = mpEntity->CreateSetPropertyActionFloat(eBodyFloat_LinearDamping, mpInputLinearDamping->GetNumericValue());
	}
	///////////////////////////////////////////
	// Max Angular Speed
	else if(apWidget == mpInputMaxAngularSpeed)
	{
		pAction = mpEntity->CreateSetPropertyActionFloat(eBodyFloat_MaxAngularSpeed, mpInputMaxAngularSpeed->GetNumericValue());
	}
	///////////////////////////////////////////
	// Max Linear Speed
	else if(apWidget == mpInputMaxLinearSpeed) 
	{
		pAction = mpEntity->CreateSetPropertyActionFloat(eBodyFloat_MaxLinearSpeed, mpInputMaxLinearSpeed->GetNumericValue());
	}
	///////////////////////////////////////////
	// Block sound
	else if(apWidget == mpCheckBoxBlocksSound)
	{
		pAction = mpEntity->CreateSetPropertyActionBool(eBodyBool_BlockSound, mpCheckBoxBlocksSound->IsChecked());
	}
	///////////////////////////////////////////
	// Continuous collision
	else if(apWidget == mpCheckBoxContinuousCollision)
	{
		pAction = mpEntity->CreateSetPropertyActionBool(eBodyBool_ContinuousCollision, mpCheckBoxContinuousCollision->IsChecked());
	}
	///////////////////////////////////////////
	// Can attach character
	else if(apWidget == mpCheckBoxCanAttachCharacter)
	{
		pAction = mpEntity->CreateSetPropertyActionBool(eBodyBool_CanAttachCharacter, mpCheckBoxCanAttachCharacter->IsChecked());
	}
	///////////////////////////////////////////
	// Pushed by character gravity
	else if(apWidget == mpCheckBoxPushedByCharacterGravity)
	{
		pAction = mpEntity->CreateSetPropertyActionBool(eBodyBool_PushedByCharacterGravity, mpCheckBoxPushedByCharacterGravity->IsChecked());
	}
	///////////////////////////////////////////
	// Collide character
	else if(apWidget == mpCheckBoxCollideCharacter)
	{
		pAction = mpEntity->CreateSetPropertyActionBool(eBodyBool_CollideCharacter, mpCheckBoxCollideCharacter->IsChecked());
	}
	///////////////////////////////////////////
	// Collide non character
	else if(apWidget == mpCheckBoxCollideNonCharacter)
	{
		pAction = mpEntity->CreateSetPropertyActionBool(eBodyBool_CollideNonCharacter, mpCheckBoxCollideNonCharacter->IsChecked());
	}
	///////////////////////////////////////////
	// Volatile
	else if(apWidget == mpCheckBoxVolatile)
	{
		pAction = mpEntity->CreateSetPropertyActionBool(eBodyBool_Volatile, mpCheckBoxVolatile->IsChecked());
	}

	///////////////////////////////////////////
	// Execute action
	mpEditor->AddAction(pAction);

	return true;
}
kGuiCallbackDeclaredFuncEnd(cEditorWindowEntityEditBoxBody,InputCallback);


//----------------------------------------------------------------------------


//----------------------------------------------------------------------------

bool cEditorWindowEntityEditBoxBody::WindowSpecificInputCallback(iEditorInput* apInput)
{
	if(cEditorWindowEntityEditBox::WindowSpecificInputCallback(apInput)==true)
		return true;

	iEditorAction* pAction = NULL;
	int lID = mpEntity->GetID();
	iEditorWorld* pWorld = mpEditor->GetEditorWorld();

	if(apInput==mpInpBuoyancyDensityMul)
	{
		pAction = mpEntity->CreateSetPropertyActionFloat(eBodyFloat_BuoyancyDensityMul, mpInpBuoyancyDensityMul->GetValue());
	}
	else if(apInput==mpInpUseSurfaceEffects)
	{
		pAction = mpEntity->CreateSetPropertyActionBool(eBodyBool_UseSurfaceEffects, mpInpUseSurfaceEffects->GetValue());
	}
	else if(apInput==mpInpHasGravity)
	{
		pAction = mpEntity->CreateSetPropertyActionBool(eBodyBool_HasGravity, mpInpHasGravity->GetValue());
	}

	mpEditor->AddAction(pAction);

	return true;
}

//----------------------------------------------------------------------------
