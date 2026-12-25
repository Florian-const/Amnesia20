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

#include "EditorWindowDecals.h"
#include "EditorEditModeDecals.h"

#include "EditorTypes.h"
#include "EditorInput.h"

//-------------------------------------------------------------------


//-------------------------------------------------------------------

////////////////////////////////////////////////////////////////////
// CONSTRUCTORS
////////////////////////////////////////////////////////////////////

//-------------------------------------------------------------------

cEditorWindowDecals::cEditorWindowDecals(cEditorEditModeDecals* apEditMode) : iEditModeObjectCreatorWindow(apEditMode)
{
	mpInpMinShortcutDown	= nullptr;
	mpInpMinShortcutUp		= nullptr;
}

cEditorWindowDecals::~cEditorWindowDecals()
{
}

//-------------------------------------------------------------------

////////////////////////////////////////////////////////////////////
// PUBLIC METHODS
////////////////////////////////////////////////////////////////////

//-------------------------------------------------------------------

//-------------------------------------------------------------------

//-------------------------------------------------------------------

void cEditorWindowDecals::Reset()
{
	ResetInputs();
}

//-------------------------------------------------------------------

const tString& cEditorWindowDecals::GetMaterial()
{
	msMaterial = cString::To8Char(mpInpMaterial->GetValue());
	return msMaterial;
}

//-------------------------------------------------------------------

float cEditorWindowDecals::GetAngle()
{
	if(mpInpRandomizeAngle->GetValue())
		return cMath::ToRad(cMath::RandRectf(mpInpMinAngle->GetValue(), mpInpMaxAngle->GetValue()));
	else
		return cMath::ToRad(mpInpMinAngle->GetValue());
}

//-------------------------------------------------------------------

cVector3f cEditorWindowDecals::GetSize()
{
	cVector2f vSize2D;
	cVector2f vMinSize = mpInpMinSize->GetValue();
	cVector2f vMaxSize = mpInpMaxSize->GetValue();
	if(mpInpRandomizeSize->GetValue())
	{
		vSize2D = cMath::RandRectVector2f(vMinSize, vMaxSize);
		if(mpInpUniformSize->GetValue())
		{
			float fRatio = vMinSize.x/vMinSize.y;
			vSize2D.y = vSize2D.x*fRatio; 
		}
	}
	else
		vSize2D = vMinSize;

	float fDecalDepth = mpInpCustomDepthActive->GetValue()?mpInpCustomDepth->GetValue() : cMath::Max(vSize2D.x, vSize2D.y);

	return cVector3f(vSize2D.x, fDecalDepth, vSize2D.y);
}

//-------------------------------------------------------------------

cColor cEditorWindowDecals::GetColor()
{
	return mpInpColor->GetValue();
}

//-------------------------------------------------------------------

cVector2l cEditorWindowDecals::GetSubDivisions()
{
	cVector2l vSubDivs;
	int lValue = mpInpSubDivisions->GetValue();
	return cVector2l(lValue+1);
}

//-------------------------------------------------------------------

int cEditorWindowDecals::GetCurrentSubDiv()
{
	int lCurrentSubDiv = mpInpCurrentSubDiv->GetValue();
	int lSubDivs = mpInpSubDivisions->GetValue()+1;
	lSubDivs *= lSubDivs;
	if(lCurrentSubDiv==0)
	{
		lCurrentSubDiv = cMath::RandRectl(0, lSubDivs-1);
	}
	else
		--lCurrentSubDiv;

	return lCurrentSubDiv;
}

//-------------------------------------------------------------------

void cEditorWindowDecals::UpdateRotate()
{
	if(mbRotateUpdated==false && mpInpRandomizeAngle->GetValue()==false)
		return;

	mbRotateUpdated=false;

	float fDegRotate;
	if(mpInpRandomizeAngle->GetValue())
        fDegRotate = cMath::RandRectf(mpInpMinAngle->GetValue(), mpInpMaxAngle->GetValue());
	else
		fDegRotate = mpInpMinAngle->GetValue();

	mvRotate.x = 0;
	mvRotate.z = 0;
	mvRotate.y = cMath::ToRad(fDegRotate);
}

void cEditorWindowDecals::UpdateScale()
{
	if(mbScaleUpdated==false && mpInpRandomizeSize->GetValue()==false)
		return;

	cVector2f vSize2D;
	cVector2f vMinSize = mpInpMinSize->GetValue();
	cVector2f vMaxSize = mpInpMaxSize->GetValue();
	if(mpInpRandomizeSize->GetValue())
	{
		vSize2D = cMath::RandRectVector2f(vMinSize, vMaxSize);
		if(mpInpUniformSize->GetValue())
		{
			float fRatio = vMinSize.x/vMinSize.y;
			vSize2D.y = vSize2D.x*fRatio; 
		}
	}
	else
		vSize2D = vMinSize;

	float fDecalDepth = mpInpCustomDepthActive->GetValue()?mpInpCustomDepth->GetValue() : cMath::Max(vSize2D.x, vSize2D.y);

	mvScale = cVector3f(vSize2D.x, fDecalDepth, vSize2D.y);
}

//-------------------------------------------------------------------

eDecalAffectedType cEditorWindowDecals::TranslateTypeToAffectedType(eEditorEntityType aType)
{
	switch(aType)
	{
	case eEditorEntityType_StaticObject:
		return eDecalAffectedType_StaticObject;
	case eEditorEntityType_Entity:
		return eDecalAffectedType_Entity;
	case eEditorEntityType_Primitive:
		return eDecalAffectedType_Primitive;
	}

	return eDecalAffectedType_LastEnum;
}

//-------------------------------------------------------------------
//-------------------------------------------------------------------

////////////////////////////////////////////////////////////////////
// PROTECTED METHODS
////////////////////////////////////////////////////////////////////

//-------------------------------------------------------------------

//-------------------------------------------------------------------

void cEditorWindowDecals::OnInitLayout()
{
	const float fPadding = mpEditor->GetUserInterfacePadding();
	
	/////////////////////
	// Frame
	cVector2f vScreenSize = mpEditor->GetEngine()->GetGraphics()->GetLowLevel()->GetScreenSizeFloat();
	cVector2f vFrameSize;
	vFrameSize.x = vScreenSize.x - (mpEditor->GetLayoutVec3f(eLayoutVec3_ViewportAreaPos).x + mpEditor->GetLayoutVec2f(eLayoutVec2_ViewportAreaSize).x);
	vFrameSize.y = 100;

	mpBGFrame->SetSize(vFrameSize);
	mpBGFrame->SetClipActive(false);

	/////////////////////
	// Group
	cVector2f vGroupSize;
	vGroupSize.x = vFrameSize.x - (fPadding * 2);
	vGroupSize.y = vFrameSize.y - (fPadding * 2);
	mpBGGroup = mpSet->CreateWidgetGroup(cVector3f(fPadding, fPadding, 0.1f), vGroupSize, _W("Decals"), mpBGFrame);

	const float fInputWidth = vGroupSize.x - (fPadding * 2);

	/////////////////////
	// Inputs
	cVector3f vPos = cVector3f(fPadding, fPadding, 0.1f);

	//////////////////////
	//Surface Types Selector
	AddCreateOnSurfaceControls(true);
	mpGSurface->SetPosition(vPos);

	//Disable bool
	mpInpCreateOnSurface->SetValue(true, false);
	mpInpCreateOnSurface->GetHandle()->SetEnabled(false);
	mpInpCreateOnSurface->GetHandle()->SetVisible(false);

	//Reposition buttons
	cVector2f vButtonSize = cVector2f(fInputWidth, mpBGFrame->GetDefaultFontSize().y*2);
	vButtonSize.x -= fPadding * 2;
	vButtonSize.x *= 1.0f / 3.0f;

	cVector3f vSurfacePos(fPadding, fPadding, 0.1f);
	mpGSurface->SetPosition(vSurfacePos);

	cVector3f vButtonPos(0, 0, 0.1f);

	for (int i = 0; i < mvBSurfaceTypes.size(); ++i)
	{
		cWidgetButton* pButton = mvBSurfaceTypes[i];
		pButton->SetSize(vButtonSize);

		vButtonPos.x = (vButtonSize.x * i) + (fPadding * i);
		vButtonPos.y = 0;
		pButton->SetPosition(vButtonPos);
	}

	vPos.y += mpGSurface->GetSize().y + fPadding;

	//////////////////////
	//Material
	mpInpMaterial = CreateInputFile(vPos, _W("Decal Material"), "", mpBGGroup, fInputWidth);
	mpInpMaterial->SetBrowserType(eEditorResourceType_Material);
	mpInpMaterial->SetInitialPath(mpEditor->GetMainLookUpDir(eDir_Decals));

	vPos.y += mpInpMaterial->GetSize().y + (fPadding * 0.5f);

	//////////////////////
	//Color Control
	mpInpColor = CreateInputColorFrame(vPos, _W("Decal Color"), "", mpBGGroup);

	vPos.y += mpInpColor->GetSize().y + fPadding * 2;

	//////////////////////
	//Angle Controls
	mpInpRandomizeAngle = CreateInputBool(vPos, _W("Decal Random Rotation"), "", mpBGGroup);
	vPos.y += mpInpRandomizeAngle->GetSize().y + (fPadding * 0.5f);

	//Minimum angle
	const float fAngleInputWidth = (fInputWidth * 0.5f) - 1;

	mpInpMinAngle = CreateInputNumber(vPos, _W("Min. Rotation"), "", mpBGGroup, fAngleInputWidth, 15);
	mpInpMinAngle->SetValue(0, false);
	mpInpMinShortcutDown = mpInpMinAngle->GetInputWidget(0)->AddShortcut(eKeyModifier_Ctrl, eKey_Q, eGuiMessage_TextBoxValueDown);
	mpInpMinShortcutUp	 = mpInpMinAngle->GetInputWidget(0)->AddShortcut(eKeyModifier_Ctrl, eKey_W, eGuiMessage_TextBoxValueUp);

	mpInpMinAngle->GetInputWidget(0)->SetToolTipEnabled(true);
	mpInpMinAngle->GetInputWidget(0)->SetToolTip(_W("(CTRL+Q / CTRL+W)"));

	vPos.x += fAngleInputWidth + 1;

	//Maximum angle
	mpInpMaxAngle = CreateInputNumber(vPos, _W("Max. Rotation"), "", mpBGGroup, fAngleInputWidth, 15);
	
	vPos.x = fPadding;
	vPos.y += mpInpMinAngle->GetSize().y + fPadding * 2;

	//////////////////////
	//Scale Controls
	mpInpRandomizeSize = CreateInputBool(vPos, _W("Decal Random Scale"), "", mpBGGroup);
	vPos.y += mpInpRandomizeSize->GetSize().y + (fPadding * 0.5f);
	
	mpInpUniformSize = CreateInputBool(vPos, _W("Decal Uniform Scale"), "", mpBGGroup);
	vPos.y += mpInpUniformSize->GetSize().y + (fPadding * 0.5f);

	//Minimum scale
	mpInpMinSize = CreateInputVec2(vPos, _W("Min. Scale"), "", mpBGGroup, fInputWidth,tWStringList(), eEditorInputLayoutStyle_RowLabelOnTop, 0.5f);
	mpInpMinSize->SetLowerBound(true, 0);

	vPos.y += mpInpMinSize->GetSize().y + (fPadding * 0.5f);

	//Maximum scale
	mpInpMaxSize = CreateInputVec2(vPos, _W("Max. Scale"), "", mpBGGroup, fInputWidth,tWStringList(), eEditorInputLayoutStyle_RowLabelOnTop, 0.5f);
	mpInpMaxSize->SetLowerBound(true, 0);

	vPos.y += mpInpMaxSize->GetSize().y + fPadding * 2;

	//////////////////////
	//Depth Control
	mpInpCustomDepthActive = CreateInputBool(vPos, _W("Decal Custom Depth"), "", mpBGGroup);
	vPos.y += mpInpCustomDepthActive->GetSize().y + (fPadding * 0.5f);
	
	float fLabelWidth = mpBGGroup->GetDefaultFontType()->GetLength(mpBGGroup->GetDefaultFontSize(), _W("Depth "));
	mpInpCustomDepth = CreateInputNumber(vPos, _W("Depth"), "", mpBGGroup, fInputWidth - fLabelWidth, 0.5f);
	mpInpCustomDepth->SetLayoutStyle(eEditorInputLayoutStyle_RowLabelOnLeft);
	mpInpCustomDepth->UpdateLayout();
	mpInpCustomDepth->SetLowerBound(true, 0);
	mpInpCustomDepthActive->GetInputWidget()->SetToolTipEnabled(true);
	mpInpCustomDepthActive->GetInputWidget()->SetToolTip(_W("Offset between the surface and the decal."));

	vPos.y += mpInpCustomDepth->GetSize().y + fPadding * 2;
	
	//////////////////////
	//Subdivision
	mpInpSubDivisions = CreateInputEnum(vPos, _W("Decal Subdivision Amount"), "", tWStringList(), mpBGGroup, fInputWidth);
	mpInpSubDivisions->AddValue(_W("1x1"));
	mpInpSubDivisions->AddValue(_W("2x2"));
	mpInpSubDivisions->AddValue(_W("3x3"));
	mpInpSubDivisions->AddValue(_W("4x4"));

	vPos.y += mpInpSubDivisions->GetSize().y + fPadding * 0.5f;

	mpInpCurrentSubDiv = CreateInputEnum(vPos, _W("Decal Subdivision"), "", tWStringList(), mpBGGroup, fInputWidth);
	mpInpCurrentSubDiv->SetMaxShownItems(4*4);

	vPos.y += mpInpCurrentSubDiv->GetSize().y + fPadding;

	//////////////////////
	//Default Values
	mpInpMaterial->SetValue(_W(""),false);
	mpInpMaxAngle->SetValue(0,false);
	mpInpMinSize->SetValue(1,false);
	mpInpMaxSize->SetValue(1,false);
	mpInpCustomDepthActive->SetValue(false);
	mpInpCustomDepth->SetValue(1);
	mpInpRandomizeAngle->SetValue(false);
	mpInpRandomizeSize->SetValue(false);
	mpInpUniformSize->SetValue(true);

	mpInpColor->SetValue(1, false);
	mpInpSubDivisions->SetValue(0,true);

	/////////////////////
	// Expand bg
	mpBGGroup->SetSize(cVector2f(mpBGGroup->GetSize().x, vPos.y));
	mpBGFrame->SetSize(cVector2f(mpBGGroup->GetSize().x + fPadding*2, mpBGGroup->GetSize().y + mpBGGroup->GetLocalPosition().y + fPadding));
}

void cEditorWindowDecals::OnUpdate(float afTimeStep)
{
}

void cEditorWindowDecals::OnSetActive(bool abX)
{
	if(abX)
	{
		Reset();
	}

	//Shortcuts
	mpInpMinShortcutUp->SetEnabled(abX);
	mpInpMinShortcutDown->SetEnabled(abX);
}

//-------------------------------------------------------------------

void cEditorWindowDecals::ResetInputs()
{
}

//-------------------------------------------------------------------

bool cEditorWindowDecals::InputCallback(iWidget* apWidget, const cGuiMessageData& aData)
{
	return true;
}
kGuiCallbackDeclaredFuncEnd(cEditorWindowDecals, InputCallback);

//-------------------------------------------------------------------

bool cEditorWindowDecals::WindowSpecificInputCallback(iEditorInput* apInput)
{
	cEditorEditModeDecals* pEditMode = (cEditorEditModeDecals*)mpEditMode;

	if(apInput==mpInpRandomizeAngle)
	{
		bool bRandomizeEnabled = mpInpRandomizeAngle->GetValue();

		mpInpMaxAngle->GetHandle()->SetEnabled(bRandomizeEnabled);

		pEditMode->UpdateLocalRotation();
	}
	else if(apInput==mpInpRandomizeSize)
	{
		bool bRandomizeEnabled = mpInpRandomizeSize->GetValue();

		mpInpUniformSize->GetHandle()->SetEnabled(bRandomizeEnabled);
		mpInpMaxSize->GetHandle()->SetEnabled(bRandomizeEnabled);

		pEditMode->UpdateCreatorScale();
	}
	else if(apInput==mpInpCustomDepthActive)
	{
		mbScaleUpdated = true;
		mpInpCustomDepth->GetHandle()->SetEnabled(mpInpCustomDepthActive->GetValue());

		pEditMode->UpdateCreatorScale();
	}
	else if(apInput==mpInpMinSize)
	{
		mbScaleUpdated = true;
		cVector2f vMinSize = mpInpMinSize->GetValue();
		cVector2f vMaxSize = mpInpMaxSize->GetValue();
		if(vMinSize.x>vMaxSize.x)
		{
			if(vMinSize.y>vMaxSize.y)
				mpInpMaxSize->SetValue(vMinSize, false);
			else
				mpInpMaxSize->SetValue(cVector2f(vMinSize.x, vMaxSize.y), false);
		}
		else
		{
			if(vMinSize.y>vMaxSize.y)
				mpInpMaxSize->SetValue(cVector2f(vMaxSize.x, vMinSize.y), false);
		}

		pEditMode->UpdateCreatorScale();
	}
	else if(apInput==mpInpMaxSize)
	{
		mbScaleUpdated = true;

		cVector2f vMinSize = mpInpMinSize->GetValue();
		cVector2f vMaxSize = mpInpMaxSize->GetValue();
		if(vMinSize.x>vMaxSize.x)
		{
			if(vMinSize.y>vMaxSize.y)
				mpInpMinSize->SetValue(vMaxSize, false);
			else
				mpInpMinSize->SetValue(cVector2f(vMaxSize.x, vMinSize.y), false);
		}
		else
		{
			if(vMinSize.y>vMaxSize.y)
				mpInpMinSize->SetValue(cVector2f(vMinSize.x, vMaxSize.y), false);
		}

		pEditMode->UpdateCreatorScale();
	}
	else if(apInput==mpInpMinAngle)
	{
		mbRotateUpdated = true;
		float fMinAngle = mpInpMinAngle->GetValue();
		float fMaxAngle = mpInpMaxAngle->GetValue();
		if(fMinAngle>fMaxAngle)
			mpInpMaxAngle->SetValue(fMinAngle, false);

		pEditMode->UpdateLocalRotation();
	}
	else if(apInput==mpInpMaxAngle)
	{
		mbRotateUpdated = true;
		float fMinAngle = mpInpMinAngle->GetValue();
		float fMaxAngle = mpInpMaxAngle->GetValue();
		if(fMinAngle>fMaxAngle)
			mpInpMinAngle->SetValue(fMaxAngle, false);

		pEditMode->UpdateLocalRotation();
	}
	else if(apInput==mpInpSubDivisions)
	{
		int lValue = mpInpSubDivisions->GetValue()+1;
		int lSubDivAmount = lValue*lValue;
		mpInpCurrentSubDiv->ClearValues();
		for(int i=0;i<lSubDivAmount+1;++i)
		{
			tWString sValue;
			if(i==0)
				sValue = _W("Random");
			else
				sValue = cString::ToStringW(i-1);

			mpInpCurrentSubDiv->AddValue(sValue);
		}

		mpInpCurrentSubDiv->SetValue(0);
	}
	else if(apInput==mpInpCurrentSubDiv)
	{
		((cEditorEditModeDecals*)mpEditMode)->SetCurrentSubDiv(GetCurrentSubDiv());
	}

	mpEditMode->Reset();

	return true;
}

//-------------------------------------------------------------------
//-------------------------------------------------------------------


