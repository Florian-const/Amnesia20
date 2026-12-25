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

#include "EditorWindowPrimitives.h"
#include "EditorEditModePrimitive.h"

#include "EditorTypes.h"
#include "EditorInput.h"
#include "EntityWrapper.h"

//-------------------------------------------------------------------

static tString gsTypeDefaultMaterial[] = 
{
	"editor_primitive_plane",
};
static tString gsPrimitiveMaterial;

//-------------------------------------------------------------------


//-------------------------------------------------------------------

////////////////////////////////////////////////////////////////////
// CONSTRUCTORS
////////////////////////////////////////////////////////////////////

//-------------------------------------------------------------------

cEditorWindowPrimitives::cEditorWindowPrimitives(cEditorEditModePrimitives* apEditMode) : iEditModeObjectCreatorWindow(apEditMode)
{
}

cEditorWindowPrimitives::~cEditorWindowPrimitives()
{
}

//-------------------------------------------------------------------

////////////////////////////////////////////////////////////////////
// PUBLIC METHODS
////////////////////////////////////////////////////////////////////

//-------------------------------------------------------------------

//-------------------------------------------------------------------

//-------------------------------------------------------------------

void cEditorWindowPrimitives::Reset()
{
	ResetInputs();
}

//-------------------------------------------------------------------

const tString& cEditorWindowPrimitives::GetMaterial()
{
	gsPrimitiveMaterial = cString::To8Char(mpInputMaterial->GetValue());
	//if(gsPrimitiveMaterial=="")
	//	gsPrimitiveMaterial = gsTypeDefaultMaterial[GetPrimitiveType()];

	return gsPrimitiveMaterial;
}

//-------------------------------------------------------------------

cVector2f cEditorWindowPrimitives::GetTileAmount()
{
	return mpInputTileAmount->GetValue();
}

//-------------------------------------------------------------------

cVector2f cEditorWindowPrimitives::GetTileOffset()
{
	return mpInputTileOffset->GetValue();
}

//-------------------------------------------------------------------

float cEditorWindowPrimitives::GetTextureAngle()
{
	return mpInpTextureAngle->GetValue();
}

//-------------------------------------------------------------------

bool cEditorWindowPrimitives::GetAlignToWorld()
{
	return mpInputAlignToWorld->GetValue();
}

//-------------------------------------------------------------------

bool cEditorWindowPrimitives::GetCollides()
{
	return mpInpCollides->GetValue();
}

bool cEditorWindowPrimitives::GetCastShadows()
{
	return mpInputCastShadows->GetValue();
}

//-------------------------------------------------------------------
//-------------------------------------------------------------------

////////////////////////////////////////////////////////////////////
// PROTECTED METHODS
////////////////////////////////////////////////////////////////////

//-------------------------------------------------------------------

//-------------------------------------------------------------------

void cEditorWindowPrimitives::OnInitLayout()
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
	mpBGGroup = mpSet->CreateWidgetGroup(cVector3f(fPadding, fPadding, 0.1f), vGroupSize, _W("Primitives"), mpBGFrame);

	/////////////////////
	// Input
	cVector3f vPos = cVector3f(fPadding, fPadding, 0.1f);
	const float fInputWidth = mpBGGroup->GetSize().x - (fPadding * 2);

	mpInpPrimitiveType = CreateInputEnum(vPos, _W("Primitive Type"), "", tWStringList(), mpBGGroup, fInputWidth);
	cEditorEditModePrimitives* pEditMode = (cEditorEditModePrimitives*)mpEditMode;
	
	for(int i=0; i<pEditMode->GetTypeNum(); ++i)
	{
		iEntityWrapperType* pType = pEditMode->GetType(i);
		mpInpPrimitiveType->AddValue(cString::To16Char(pType->GetXmlElementName()));
	}

	vPos.y += mpInpPrimitiveType->GetSize().y + fPadding;

	mpInputMaterial = CreateInputFile(vPos, _W("Primitive Material"), "InputMaterial", mpBGGroup, fInputWidth);
	mpInputMaterial->SetBrowserType(eEditorResourceType_Material);
	vPos.y += mpInputMaterial->GetSize().y + fPadding;

	tWStringList lstNull;
	mpInputTileAmount = CreateInputVec2(vPos, _W("Primitive Texture Tiling"), "InputTileAmount", mpBGGroup, fInputWidth/* * (2.0f / 3.0f)*/, lstNull, eEditorInputLayoutStyle_RowLabelOnTop, 0.01f);
	vPos.y += mpInputTileAmount->GetSize().y + fPadding;

	mpInputTileOffset = CreateInputVec2(vPos, _W("Primitive Texture Offset"), "InputTileOffset", mpBGGroup, fInputWidth/* * (2.0f / 3.0f)*/, lstNull, eEditorInputLayoutStyle_RowLabelOnTop, 0.01f);
	vPos.y += mpInputTileOffset->GetSize().y + fPadding;

	mpInpTextureAngle = CreateInputNumber(vPos, _W("Primitive Texture Angle"), "", mpBGGroup, fInputWidth, 15);
	vPos.y += mpInpTextureAngle->GetSize().y + fPadding;

	mpInputAlignToWorld = CreateInputBool(vPos, _W("Primitive Texture Align to World"), "InputAlignToWorld", mpBGGroup);
	vPos.y += mpInputAlignToWorld->GetSize().y + fPadding;

	mpInputCastShadows = CreateInputBool(vPos, _W("Primitive Cast Shadows"), "InputCastShadows", mpBGGroup);
	vPos.y += mpInputCastShadows->GetSize().y + fPadding;

	mpInpCollides = CreateInputBool(vPos, _W("Primitive Collision"), "", mpBGGroup);
	vPos.y += mpInpCollides->GetSize().y + fPadding;

	mpInpPrimitiveType->SetValue(0);
	mpInputMaterial->SetValue(_W(""),false);
	mpInputTileAmount->SetValue(1,false,true);
	mpInputTileOffset->SetValue(0,false, true);
	mpInpTextureAngle->SetValue(0,false);
	mpInputAlignToWorld->SetValue(false,false,true);
	mpInputCastShadows->SetValue(false,false,true);
	mpInpCollides->SetValue(true,false,true);

	/////////////////////
	// Expand bg
	mpBGGroup->SetSize(cVector2f(mpBGGroup->GetSize().x, vPos.y));
	mpBGFrame->SetSize(cVector2f(mpBGFrame->GetSize().x, mpBGGroup->GetSize().y + mpBGGroup->GetLocalPosition().y + fPadding));
}

void cEditorWindowPrimitives::OnSetActive(bool abX)
{
	if(abX)
		Reset();
}

//-------------------------------------------------------------------

void cEditorWindowPrimitives::ResetInputs()
{
	
}


//-------------------------------------------------------------------

bool cEditorWindowPrimitives::WindowSpecificInputCallback(iEditorInput* apInput)
{
	if(apInput==mpInpPrimitiveType)
		((cEditorEditModePrimitives*)mpEditMode)->SetPrimitiveType(mpInpPrimitiveType->GetValue());

	return true;
}


//-------------------------------------------------------------------

//-------------------------------------------------------------------
//-------------------------------------------------------------------


