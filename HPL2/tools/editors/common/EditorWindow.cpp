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

#include "EditorWindow.h"

#include "EditorBaseClasses.h"
#include "EditorEditMode.h"
#include "EditorEditModeEntities.h"
#include "EditorWindowEntities.h"
#include "EditorInput.h"
#include "SurfacePicker.h"

#include <algorithm>

//--------------------------------------------------------

//////////////////////////////////////////////////////////////
// CONSTRUCTORS
//////////////////////////////////////////////////////////////

//--------------------------------------------------------

iEditorWindow::iEditorWindow(iEditorBase* apEditor, const tString& asName)
{
	mpSet = apEditor->GetSet();
	mpSkin = apEditor->GetSkin();

	mpBGFrame = NULL;

	mbEnabled = true;
	mbVisible = true;

	mpEditor = apEditor;
	msName = asName;
	mvPos = 0;
}

//--------------------------------------------------------

iEditorWindow::~iEditorWindow()
{
    if (mpBGFrame)
        mpSet->DestroyWidget(mpBGFrame, true);
	STLDeleteAll(mlstInputs);
}

//--------------------------------------------------------

//////////////////////////////////////////////////////////////
// PUBLIC METHODS
//////////////////////////////////////////////////////////////

//--------------------------------------------------------

void iEditorWindow::SetPosition(const cVector3f &avPosition)
{
	mvPos = avPosition;
	
	if(mpBGFrame)
		mpBGFrame->SetPosition(mvPos);
}

const cVector3f& iEditorWindow::GetPosition()
{
	return mvPos;
}

//--------------------------------------------------------

void iEditorWindow::SetSize(const cVector2f &avSize)
{
	mvSize = avSize;
	if(mpBGFrame)
		mpBGFrame->SetSize(mvSize);

	OnChangeSize();
}

const cVector2f& iEditorWindow::GetSize()
{
	if(mpBGFrame)
		mvSize = mpBGFrame->GetSize();

	return mvSize;
}

//--------------------------------------------------------

void iEditorWindow::SetEnabled(bool abX)
{
	mbEnabled = abX;

	if(mpBGFrame)
		mpBGFrame->SetEnabled(mbEnabled);
}

//--------------------------------------------------------

void iEditorWindow::SetVisible(bool abX)
{
	mbVisible = abX;

	if(mpBGFrame)
		mpBGFrame->SetVisible(mbVisible);
}

//--------------------------------------------------------

void iEditorWindow::SetActive(bool abX)
{
	SetEnabled(abX);
	SetVisible(abX);

	OnSetActive(abX);
}

//--------------------------------------------------------

bool iEditorWindow::IsActive()
{
	return mbEnabled && mbVisible;
}

//--------------------------------------------------------

void iEditorWindow::Init()
{
	OnInit();

	InitLayout();
	PostInitLayout();
}

//--------------------------------------------------------

//////////////////////////////////////////////////////////////
// PROTECTED METHODS
//////////////////////////////////////////////////////////////

//--------------------------------------------------------

void iEditorWindow::InitLayout()
{
	mpBGFrame = mpSet->CreateWidgetFrame(mvPos, mvSize);
	mpBGFrame->SetText(cString::To16Char(msName));
	mpBGFrame->SetDrawBackground(true);
	mpBGFrame->SetBackGroundColor(cColor(0.82f, 0.81f, 0.79f,1));
	

	OnInitLayout();
}

//--------------------------------------------------------

bool iEditorWindow::EditorInputCallback(iWidget* apWidget, const cGuiMessageData& aData)
{
	return WindowSpecificInputCallback((iEditorInput*)apWidget->GetUserData());
}
kGuiCallbackDeclaredFuncEnd(iEditorWindow, EditorInputCallback);

//--------------------------------------------------------

//--------------------------------------------------------

cEditorInputBool* iEditorWindow::CreateInputBool(const cVector3f& avPos, const tWString& asLabel, const tString& asName, iWidget* apParent)
{
	cEditorInputBool* pInput = hplNew(cEditorInputBool,(this, avPos, asLabel, asName, apParent));
	SetUpInput(pInput);

	return pInput;
}

//--------------------------------------------------------

cEditorInputEnum* iEditorWindow::CreateInputEnum(const cVector3f& avPos, const tWString& asLabel, const tString& asName, const tWStringList& alstValues, iWidget* apParent, float afBoxWidth)
{
	cEditorInputEnum* pInput = hplNew(cEditorInputEnum,(this, avPos, asLabel, asName, afBoxWidth, apParent));
	tWStringList::const_iterator it = alstValues.begin();
	for(;it!=alstValues.end();++it)
	{
		const tWString& sValue = *it;
		pInput->AddValue(sValue);
	}
	SetUpInput(pInput);

	return pInput;
}

//--------------------------------------------------------

cEditorInputText* iEditorWindow::CreateInputString(const cVector3f& avPos, const tWString& asLabel, const tString& asName, iWidget* apParent, float afBoxWidth)
{
	cEditorInputText* pInput = hplNew(cEditorInputText,(this, avPos, asLabel, asName, afBoxWidth, 1, false, false, eEditorInputType_String, apParent));
	pInput->SetLayoutStyle(eEditorInputLayoutStyle_ColumnLabelOnTop);
	SetUpInput(pInput);

	return pInput;
}

//--------------------------------------------------------

cEditorInputFile* iEditorWindow::CreateInputFile(const cVector3f& avPos, const tWString& asLabel, const tString& asName, iWidget* apParent, float afBoxWidth)
{
	cEditorInputFile* pInput = hplNew(cEditorInputFile,(this, avPos, asLabel, asName, afBoxWidth, apParent));
	pInput->SetLayoutStyle(eEditorInputLayoutStyle_ColumnLabelOnTop);
	SetUpInput(pInput);

	return pInput;
}

//--------------------------------------------------------

cEditorInputNumber* iEditorWindow::CreateInputNumber(const cVector3f& avPos, const tWString& asLabel, const tString& asName, iWidget* apParent, float afBoxWidth, float afNumericAdd)
{
	cEditorInputNumber* pInput = hplNew(cEditorInputNumber,(this, avPos, asLabel, asName, afBoxWidth, apParent, afNumericAdd));
	pInput->SetLayoutStyle(eEditorInputLayoutStyle_ColumnLabelOnTop);
	SetUpInput(pInput);

	return pInput;
}

//--------------------------------------------------------

cEditorInputVec2* iEditorWindow::CreateInputVec2(const cVector3f& avPos, const tWString& asLabel, const tString& asName, iWidget* apParent, float afBoxWidth, const tWStringList& alstLabels, eEditorInputLayoutStyle aStyle, float afNumericAdd)
{
	cEditorInputVec2* pInput = hplNew(cEditorInputVec2,(this, avPos, asLabel, asName, afBoxWidth, alstLabels, apParent, afNumericAdd));
	pInput->SetLayoutStyle(aStyle);
	SetUpInput(pInput);

	return pInput;
}

//--------------------------------------------------------

cEditorInputVec3* iEditorWindow::CreateInputVec3(const cVector3f& avPos, const tWString& asLabel, const tString& asName, iWidget* apParent, float afBoxWidth, const tWStringList& alstLabels, eEditorInputLayoutStyle aStyle, float afNumericAdd)
{
	cEditorInputVec3* pInput = hplNew(cEditorInputVec3,(this, avPos, asLabel, asName, afBoxWidth, alstLabels, apParent,afNumericAdd));
	pInput->SetLayoutStyle(aStyle);
	SetUpInput(pInput);

	return pInput;
}

//--------------------------------------------------------

cEditorInputColorFrame* iEditorWindow::CreateInputColorFrame(const cVector3f& avPos, const tWString& asLabel, const tString& asName, iWidget* apParent)
{
	cEditorInputColorFrame* pInput = hplNew(cEditorInputColorFrame,(this, avPos, asLabel, asName, apParent));
	pInput->SetLayoutStyle(eEditorInputLayoutStyle_RowLabelOnLeft);
	SetUpInput(pInput);

	return pInput;
}

//--------------------------------------------------------

void iEditorWindow::DestroyInput(iEditorInput* apInput)
{
	if(apInput)
	{
		mlstInputs.remove(apInput);
		hplDelete(apInput);
	}
}

//--------------------------------------------------------

void iEditorWindow::SetUpInput(iEditorInput* apInput)
{
	apInput->UpdateLayout();
	apInput->AddCallback(eEditorInputCallback_ValueEnter, this, kGuiCallback(EditorInputCallback));

	mlstInputs.push_back(apInput);
}

//--------------------------------------------------------
//--------------------------------------------------------

iEditModeWindow::iEditModeWindow(iEditorEditMode* apEditMode) : iEditorWindow(apEditMode->GetEditor(),
																				apEditMode->GetName() + " Edit Mode Window")
{
	mpEditMode = apEditMode;
}


//--------------------------------------------------------

iEditModeObjectCreatorWindow::iEditModeObjectCreatorWindow(iEditorEditMode* apEditMode) : iEditModeWindow(apEditMode)
{
	mvRotate = 0;
	mbRotateUpdated=false;

	mvScale = 1;
	mbScaleUpdated=false;

	mpGSurface = NULL;
	mpInpCreateOnSurface = NULL;

	mpGCastsShadows = NULL;
	mpGHasCollision = NULL;
	mpGHasStaticPhysics = NULL;
	mpInpCastsShadows = NULL;
	mpInpHasCollision = NULL;
	mpInpHasStaticPhysics = NULL;

	mpGRotate = NULL;
	mpInpRandRotate = NULL;
	mpInpMinRotate = NULL;
	mpInpMaxRotate = NULL;

	mpGScale = NULL;
	mpInpRandScale = NULL;
	mpInpMinScale = NULL;
	mpInpMaxScale = NULL;

	this->mvPos = 0;
	this->mvRotate = 0;
	this->mvScale = 1;
}

//--------------------------------------------------------

const cVector3f& iEditModeObjectCreatorWindow::GetRotate()
{
	UpdateRotate();

	return mvRotate;
}

void iEditModeObjectCreatorWindow::UpdateRotate()
{
	if(mbRotateUpdated==false && (mpGRotate==NULL || mpInpRandRotate->GetValue()==false))
		return;

	mbRotateUpdated=false;

	cVector3f vDegRotate;
	if(mpInpRandRotate->GetValue())
        vDegRotate = cMath::RandRectVector3f(mpInpMinRotate->GetValue(), mpInpMaxRotate->GetValue());
	else
		vDegRotate = mpInpMinRotate->GetValue();

	for(int i=0;i<3;++i)
		mvRotate.v[i] = cMath::ToRad(vDegRotate.v[i]);
}

const cVector3f& iEditModeObjectCreatorWindow::GetScale()
{
	UpdateScale();

	return mvScale;
}

void iEditModeObjectCreatorWindow::UpdateScale()
{
	if (mbScaleUpdated == false && mpGRotate == NULL)
		return;

	mbScaleUpdated = false;
	if (mpInpRandScale->GetValue())
	{
		cVector3f vMax(mpInpMaxScale->GetValue());
		cVector3f vMin(mpInpMinScale->GetValue());

		if ((vMax.x == vMax.y && vMax.y == vMax.z) &&
			(vMin.x == vMin.y && vMin.y == vMin.z))
		{
			float fRandomScale = cMath::RandRectf(vMin.x, vMax.x);
			mvScale = cVector3f(fRandomScale);
		}
		else
		{
			cVector3f vRandomScale = 
				cMath::RandRectVector3f
				(
					mpInpMinScale->GetValue(), 
					mpInpMaxScale->GetValue()
				);
			mvScale = vRandomScale;
		}
	}
	else
	{
		mvScale = cVector3f(1.0f);
	}
}

//--------------------------------------------------------

void iEditModeObjectCreatorWindow::AddCreateOnSurfaceControls(bool abAddAverageNormal)
{
	if(mpGSurface) return;
	const float fPadding = mpEditor->GetUserInterfacePadding();
	
	mpGSurface = mpSet->CreateWidgetDummy(0, mpBGGroup); 

	iEditorEditModeObjectCreator* pEditMode = (iEditorEditModeObjectCreator*)mpEditMode;

	cVector3f vPos = cVector3f(0,0,0.1f);

	mpInpCreateOnSurface = CreateInputBool(vPos, _W("Create on Surface"), "", mpGSurface);

	const float fButtonPad = 1 * mpEditor->GetUserInterfaceScale();
	vPos.x = mpInpCreateOnSurface->GetSize().x + fPadding;
	
	tWString vStrings[] = { _W("Static Objects"), _W("Primitives"), _W("Entities") };
	
	cWidgetCheckBox* pChB = static_cast<cWidgetCheckBox*>(mpInpCreateOnSurface->GetInputWidget());
	cVector2f vButtonSize = pChB->GetCheckBoxGraphic(true, true)->GetActiveSize().y * 1.25f;
	vButtonSize.x = (mpBGFrame->GetSize().x - ((fButtonPad * 2 + fPadding * 3)+mpInpCreateOnSurface->GetSize().x + vButtonSize.y)) / 3;

	for(int i=0;i<eSurfaceType_LastEnum;++i) 
	{
		cWidgetButton* pButton = mpSet->CreateWidgetButton(vPos, vButtonSize, _W(""), mpGSurface);
		pButton->SetToggleable(true);
		pButton->SetUserValue(i);
		pButton->SetText(cString::SubW(vStrings[i], 0, 2));
		pButton->SetToolTip(vStrings[i]);
		pButton->AddCallback(eGuiMessage_ButtonPressed, this, kGuiCallback(SurfaceButton_OnPressed));
		pButton->SetPressed(pEditMode->GetAffectSurfaceType(i), false);

		vPos.x += pButton->GetSize().x+fButtonPad;

		mvBSurfaceTypes.push_back(pButton);
	}
	
	mpInpCreateOnSurface->SetPosition(cVector2f(mpInpCreateOnSurface->GetPosition().x, 
		mvBSurfaceTypes[0]->GetLocalPosition().y + ((vButtonSize.y * 0.5f) - mpInpCreateOnSurface->GetInputWidget()->GetDefaultFontSize().y*0.5f)));

	////////////////////
	// Resize
	mpGSurface->SetSize(cVector2f(mpBGGroup->GetSize().x, mpInpCreateOnSurface->GetSize().y + mpInpCreateOnSurface->GetPosition().y));
}

void iEditModeObjectCreatorWindow::AddRotateControls()
{
	const float fPadding = mpEditor->GetUserInterfacePadding() * 0.5f;
	cVector3f vPos = cVector3f(0,0,0.1f);
	mpGRotate = mpSet->CreateWidgetDummy(0, mpBGGroup);
	
	//Checkbox
	mpInpRandRotate = CreateInputBool(0, _W("Random Rotation"), "", mpGRotate);
	vPos.y += mpInpRandRotate->GetSize().y + fPadding;

	//Min Rotate
	float fCharWidth = mpBGGroup->GetDefaultFontType()->GetLength(mpBGGroup->GetDefaultFontSize(), _W("A"));
	const float fInputWidth = mpBGGroup->GetSize().x - ((mpEditor->GetUserInterfacePadding() * 2) + fCharWidth * 3);

	tWStringList sAxis = { _W("X "), _W("Y "), _W("Z ") };

	mpInpMinRotate = CreateInputVec3(vPos, _W("Min. Rotation"), "", mpGRotate, fInputWidth, sAxis, eEditorInputLayoutStyle_RowLabelOnTop, 15);
	vPos.y += mpInpMinRotate->GetSize().y + fPadding;

	//Max Rotate
	mpInpMaxRotate = CreateInputVec3(vPos, _W("Max. Rotation"), "", mpGRotate, fInputWidth, sAxis, eEditorInputLayoutStyle_RowLabelOnTop, 15);
	vPos.y += mpInpMaxRotate->GetSize().y;

	//Default Values
	mpInpMinRotate->SetValue(0, false);
	mpInpMaxRotate->SetValue(cVector3f(0,360.0f,0), false);
	mpInpRandRotate->SetValue(false);

	if(mvShortcuts.empty())
	{
		mvShortcuts.push_back(mpSet->AddGlobalShortcut(0, eKey_Q, mpInpMinRotate->GetInputWidget(1), eGuiMessage_TextBoxValueDown));
		mvShortcuts.push_back(mpSet->AddGlobalShortcut(0, eKey_W, mpInpMinRotate->GetInputWidget(1), eGuiMessage_TextBoxValueUp));
	}

	////////////////////
	// Resize
	mpGRotate->SetSize(cVector2f(mpBGGroup->GetSize().x, vPos.y));
}

void iEditModeObjectCreatorWindow::AddMiscVariableSettings(bool abAddHasStaticPhysicsControls, bool abAddHasCollisionControls)
{
	/////////////////////////
	//Shadows
	mpGCastsShadows = mpSet->CreateWidgetDummy(0, mpBGGroup);
	mpInpCastsShadows = CreateInputBool(0, _W("Casts Shadows"), "", mpGCastsShadows);
	mpInpCastsShadows->SetValue(true);

	/////////////////////////
	//Collision
	mpGHasCollision = mpSet->CreateWidgetDummy(0, mpBGGroup);
	mpInpHasCollision = CreateInputBool(0, _W("Collides"), "", mpGHasCollision);
	mpInpHasCollision->GetInputWidget()->SetVisible(abAddHasCollisionControls);
	mpInpHasCollision->SetValue(true);

	/////////////////////////
	//Physics
	mpGHasStaticPhysics = mpSet->CreateWidgetDummy(0, mpBGGroup);
	mpInpHasStaticPhysics = CreateInputBool(0, _W("Static"), "", mpGHasStaticPhysics);
	mpInpHasStaticPhysics->GetInputWidget()->SetVisible(abAddHasStaticPhysicsControls);
	mpInpHasStaticPhysics->SetValue(false);
}

void iEditModeObjectCreatorWindow::AddScaleControls()
{
	const float fPadding = mpEditor->GetUserInterfacePadding() * 0.5f;
	cVector3f vPos = cVector3f(0, 0, 0.1f);
	mpGScale = mpSet->CreateWidgetDummy(0, mpBGGroup);
	
	//Checkbox
	mpInpRandScale = CreateInputBool(0, _W("Random Scale"), "", mpGScale);
	vPos.y += mpInpRandScale->GetSize().y + fPadding;
	
	//Min scale
	float fCharWidth = mpBGGroup->GetDefaultFontType()->GetLength(mpBGGroup->GetDefaultFontSize(), _W("A"));
	const float fInputWidth = mpBGGroup->GetSize().x - ((mpEditor->GetUserInterfacePadding() * 2) + fCharWidth * 3);

	tWStringList sAxis = { _W("X "), _W("Y "), _W("Z ") };
	mpInpMinScale = CreateInputVec3(vPos, _W("Min. Scale"), "", mpGScale, fInputWidth, sAxis, eEditorInputLayoutStyle_RowLabelOnTop, 0.25f);
	vPos.y += mpInpMinScale->GetSize().y + fPadding;
	
	//Max scale
	mpInpMaxScale = CreateInputVec3(vPos, _W("Max. Scale"), "", mpGScale, fInputWidth, sAxis, eEditorInputLayoutStyle_RowLabelOnTop, 0.25f);
	vPos.y += mpInpMaxScale->GetSize().y;

	//Default values
	mpInpMinScale->SetValue(cVector3f(0.5f), false);
	mpInpMaxScale->SetValue(cVector3f(1.5f), false);
	mpInpRandScale->SetValue(false);

	////////////////////
	// Resize
	mpGScale->SetSize(cVector2f(mpBGGroup->GetSize().x, vPos.y));
}

void iEditModeObjectCreatorWindow::OnSetActive(bool abX)
{
	for(int i=0;i<(int)mvShortcuts.size();++i)
	{
		mvShortcuts[i]->SetEnabled(abX);
	}
}

bool iEditModeObjectCreatorWindow::SurfaceButton_OnPressed(iWidget* apWidget, const cGuiMessageData& aData)
{
	iEditorEditModeObjectCreator* pEditMode = (iEditorEditModeObjectCreator*)mpEditMode;
	for(int i=0;i<(int)mvBSurfaceTypes.size();++i)
	{
		cWidgetButton* pButton = mvBSurfaceTypes[i];
		if(apWidget==pButton)
		{
			pEditMode->SetAffectSurfaceType(pButton->GetUserValue(), pButton->IsPressed());
			break;
		}
	}

	return true;
}
kGuiCallbackDeclaredFuncEnd(iEditModeObjectCreatorWindow, SurfaceButton_OnPressed);


bool iEditModeObjectCreatorWindow::WindowSpecificInputCallback(iEditorInput* apInput)
{
	iEditorEditModeObjectCreator* pEditMode = (iEditorEditModeObjectCreator*)mpEditMode;
	///////////////////////////////
	//Create on surface
	if(apInput==mpInpCreateOnSurface)
	{
		pEditMode->SetCreateOnSurface(mpInpCreateOnSurface->GetValue());
	}
	///////////////////////////////
	//Collision, Physics, Shadows
	else if (	apInput == mpInpHasCollision	||
				apInput == mpInpHasStaticPhysics||
				apInput == mpInpCastsShadows)
	{
		iEditorWindow* pWin = mpEditMode->GetEditorWindow();
		if (apInput == mpInpHasStaticPhysics)
			pWin->GetEditor()->SetEditModePreCreationVar(ePreCreationVariable_StaticPhysics, mpInpHasStaticPhysics->GetValue());
		else if (apInput == mpInpHasCollision)
			pWin->GetEditor()->SetEditModePreCreationVar(ePreCreationVariable_Collides,		 mpInpHasCollision->GetValue());
		else
			pWin->GetEditor()->SetEditModePreCreationVar(ePreCreationVariable_CastsShadows,	 mpInpCastsShadows->GetValue());
	}
	///////////////////////////////
	//Rotate
	else if(apInput==mpInpRandRotate)
	{
		bool bEnabled = mpInpRandRotate->GetValue();
		mpInpMaxRotate->GetHandle()->SetEnabled(bEnabled);

		mpInpMinRotate->SetValue(cVector3f(0));

		pEditMode->UpdateLocalRotation();
	}
	else if(apInput==mpInpMinRotate || apInput==mpInpMaxRotate)
	{
		mbRotateUpdated = true;
		pEditMode->UpdateLocalRotation();
	}
	///////////////////////////////
	//Scale
	else if(apInput==mpInpRandScale)
	{
		mpInpMaxScale->GetHandle()->SetEnabled(mpInpRandScale->GetValue());

		pEditMode->UpdateCreatorScale();
	}
	else if(apInput==mpInpMinScale || apInput==mpInpMaxScale)
	{
		mbScaleUpdated = true;

		pEditMode->UpdateCreatorScale();
	}
	else
		return false;

	return true;
}

//--------------------------------------------------------

//////////////////////////////////////////////////////////////
// POP UP
//////////////////////////////////////////////////////////////

//--------------------------------------------------------

iEditorWindowPopUp::iEditorWindowPopUp(iEditorBase* apEditor, 
									   const tString& asName, 
									   bool abGetEditorAttention, bool abGetGuiAttention, bool abDestroyOnDisable,
									   const cVector2f& avSize) : iEditorWindow(apEditor, asName)
{
	mvSize = avSize;
	mbGetEditorAttention = abGetEditorAttention;
	mbGetGuiAttention = abGetGuiAttention;
	mbDestroyOnDisable = abDestroyOnDisable;
}

//--------------------------------------------------------

void iEditorWindowPopUp::OnInitLayout()
{
	mpBGFrame->SetClipActive(false);
	mpBGFrame->SetSize(0);

	mpWindow = mpSet->CreateWidgetWindow(eWidgetWindowButtonFlag_ButtonClose, 0, mvSize,_W(""), mpBGFrame);
	mpWindow->AddCallback(eGuiMessage_WindowClose, this, kGuiCallback(Window_OnClose));
	mpWindow->SetCloseButtonDisablesWindow(false);
	mpWindow->SetEscapeKeyClosesWindow(true);
}
//--------------------------------------------------------

void iEditorWindowPopUp::OnSetActive(bool abX)
{
	mpEditor->SetFlags(eEditorFlag_PopUpActive, abX);

	if(abX)
	{
		cVector3f vPos = GetPosition();
		vPos.x = mpSet->GetVirtualSize().x  * 0.5f;
		vPos.y = mpSet->GetVirtualSize().y  * 0.5f;
		vPos.x -= mpWindow->GetSize().x		* 0.5f;
		vPos.y -= mpWindow->GetSize().y		* 0.5f;

		SetPosition(vPos);
		mpWindow->SetPosition(0);

		if(mbGetEditorAttention) 
		{
		}
		if(mbGetGuiAttention) 
		{
			mpPrevAttention = mpSet->GetAttentionWidget();
			mpSet->SetAttentionWidget(mpBGFrame);
		}

		mpSet->SetFocusedWidget(mpWindow);
	}
	else
	{
		if(mbGetEditorAttention)
		{
		}
		if(mbGetGuiAttention) 
		{
			if(mpSet->GetAttentionWidget()==mpBGFrame) mpSet->SetAttentionWidget(mpPrevAttention);
		}
		if(mbDestroyOnDisable)
			mpEditor->DestroyPopUpWindow(this);
	}
}

//--------------------------------------------------------

bool iEditorWindowPopUp::Window_OnClose(iWidget* apWidget, const cGuiMessageData& aData)
{
	SetActive(false);

	return true;
}
kGuiCallbackDeclaredFuncEnd(iEditorWindowPopUp,Window_OnClose);

//--------------------------------------------------------
