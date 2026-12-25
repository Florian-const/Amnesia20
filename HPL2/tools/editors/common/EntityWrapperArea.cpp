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

#include "EntityWrapperArea.h"
#include "EditorEditModeAreas.h"

#include "EditorWorld.h"
#include "EditorBaseClasses.h"
#include "EditorHelper.h"

#include "EditorSelection.h"
#include "EntityIcon.h"

#include "EditorWindowViewport.h"

#include "EditorWindowEntityEditBoxArea.h"

//------------------------------------------------------------------------------

cEntityWrapperTypeArea::cEntityWrapperTypeArea(cEditorUserClassSubType* apType) : iEntityWrapperTypeUserDefinedEntity(eEditorEntityType_Area, 
																													  _W("Area"), "Area", 
																													  apType)
{
	AddString(eAreaStr_Mesh, "Mesh", "");
	AddString(eAreaStr_Type, "AreaType", GetAreaType());

	////////////////////////////////////////
	// Set up defaults
	mColor = cColor(1,0,1,1);
	mbShowOrientation = false;
	mbDrawAsSphere = false;
	mvDefaultSize = 1;
	mbCanRotate = true;
	mScaleType = eScaleType_Normal;

	msIcon = "Area";

	/////////////////////////////////////////////////////////////////////
	// Retrieve type characteristics
	tEditorVarVec vEditorSetupVars = apType->GetEditorSetupVars();
	tString sColor, sShowOrientation, sSphere, sDefaultSize, sIcon, sAllowRotate, sAllowScale;

	for (int i = 0; i < (int)vEditorSetupVars.size(); ++i)
	{
		iEditorVar* pVar = vEditorSetupVars[i];
		const tWString& sName = pVar->GetName();
		tString sValue = cString::To8Char(pVar->GetDefaultValue());;

		if (sName == _W("Color"))
			mColor = cString::ToColor(sValue.c_str(), mColor);

		else if (sName == _W("ShowOrientation"))
			mbShowOrientation = cString::ToBool(sValue.c_str(), mbShowOrientation);

		else if (sName == _W("Sphere"))
			mbDrawAsSphere = cString::ToBool(sValue.c_str(), mbDrawAsSphere);

		else if (sName == _W("DefaultSize"))
			mvDefaultSize = cString::ToVector3f(sValue.c_str(), mvDefaultSize);

		else if (sName == _W("AllowRotate"))
			mbCanRotate = cString::ToBool(sValue.c_str(), mbCanRotate);

		else if (sName == _W("AllowScale"))
		{
			bool bAllowScale = cString::ToBool(sValue.c_str(), true);
			mScaleType = bAllowScale ? mScaleType : eScaleType_None;
		}

		else if (sName == _W("Icon"))
			msIcon = sValue == "" ? msIcon : sValue;
	}
}

//------------------------------------------------------------------------------

tString cEntityWrapperTypeArea::ToString()
{
	return iEntityWrapperType::ToString() + " " + GetAreaType();
}

//------------------------------------------------------------------------------

bool cEntityWrapperTypeArea::IsAppropriateType(cXmlElement* apElement)
{
	if(iEntityWrapperType::IsAppropriateType(apElement)==false)
		return false;

	return apElement->GetAttributeString("AreaType")==GetAreaType();
}

//------------------------------------------------------------------------------

const tString& cEntityWrapperTypeArea::GetAreaType()
{
	// Name is contained in parent type
	return mpUserType->GetParent()->GetName();
}

iEntityWrapperData* cEntityWrapperTypeArea::CreateSpecificData()
{
	return hplNew(cEntityWrapperDataArea,(this));
}

//------------------------------------------------------------------------------

iEntityWrapper* cEntityWrapperDataArea::CreateSpecificEntity()
{
	return hplNew( cEntityWrapperArea,(this));
}

//------------------------------------------------------------------------------
//------------------------------------------------------------------------------

cEntityWrapperDataArea::cEntityWrapperDataArea(iEntityWrapperType* apType) : iEntityWrapperDataUserDefinedEntity(apType, eUserClassDefinition_Area)
{
	cEntityWrapperTypeArea* pType = (cEntityWrapperTypeArea*)apType;
	SetName(pType->GetAreaType()+"Area");
}

//------------------------------------------------------------------------------

////////////////////////////////////////////////////////////////////////////////
// CONSTRUCTORS
////////////////////////////////////////////////////////////////////////////////

//------------------------------------------------------------------------------

cEntityWrapperArea::cEntityWrapperArea(iEntityWrapperData* apData) : iEntityWrapperUserDefinedEntity(apData)
{
	mpMesh = NULL;

	mbTypeChanged = false;
}

//------------------------------------------------------------------------------

cEntityWrapperArea::~cEntityWrapperArea()
{
}

//------------------------------------------------------------------------------

////////////////////////////////////////////////////////////////////////////////
// PUBLIC METHODS
////////////////////////////////////////////////////////////////////////////////

//------------------------------------------------------------------------------

bool cEntityWrapperArea::SetProperty(int alPropID, const tString& asX)
{
	if(iEntityWrapper::SetProperty(alPropID, asX))
		return true;

	switch(alPropID)
	{
	case eAreaStr_Mesh:
		SetMeshFile(asX);
		break;
	case eAreaStr_Type:
		break;
	default:
		return false;
	}

	return true;
}

//------------------------------------------------------------------------------

bool cEntityWrapperArea::GetProperty(int alPropID, tString& asX)
{
	if(iEntityWrapper::GetProperty(alPropID, asX))
		return true;

	switch(alPropID)
	{
	case eAreaStr_Mesh:
		asX = GetMeshFile();
		break;
	case eAreaStr_Type:
		break;
	default:
		return false;
	}

	return true;
}

//------------------------------------------------------------------------------

void cEntityWrapperArea::UpdateEntity()
{
	iEntityWrapperUserDefinedEntity::UpdateEntity();
	
	if(mpMesh)
	{
		cMatrixf mtxRT = cMath::MatrixMul(mmtxTranslate,
											mmtxRotate);
		mpMesh->SetMatrix(mtxRT);
	}
}

//------------------------------------------------------------------------------

const tString& cEntityWrapperArea::GetAreaType()
{
	return ((cEntityWrapperTypeArea*)mpType)->GetAreaType();
}

//------------------------------------------------------------------------------

void cEntityWrapperArea::SetAreaType(const tString& asX)
{
	cEditorEditModeAreas* pEditMode = (cEditorEditModeAreas*)GetEditorWorld()->GetEditor()->GetEditMode("Areas");
	
	for(int i=0;i<pEditMode->GetTypeNum(); ++i)
	{
		cEntityWrapperTypeArea* pType = (cEntityWrapperTypeArea*)pEditMode->GetType(i);
		if(pType->GetAreaType()==asX)
		{
			mpType = pType;
			iEntityWrapperData* pData = mpType->CreateData();
			pData->CopyToEntity(this, ePropCopyStep_PostEnt);
			hplDelete(pData);

			mbTypeChanged = true;

			break;
		}
	}
}

//------------------------------------------------------------------------------

void cEntityWrapperArea::SetMeshFile(const tString& asX)
{
	////////////////////////////////////////////
	// Try to load a mesh for the area
	cResources* pRes = GetEditorWorld()->GetEditor()->GetEngine()->GetResources();
	cMesh* pMesh = NULL;
	if(asX!="")
		pMesh = pRes->GetMeshManager()->CreateMesh(asX);

	if(pMesh==NULL && asX!="")
		return;

	////////////////////////////////////////////
	// Destroy previous entity
	msMeshFile = asX;

	cWorld* pWorld = GetEditorWorld()->GetWorld();
	if(mpMesh)
	{
		pWorld->DestroyMeshEntity(mpMesh);
		mpMesh = NULL;
	}

	if(pMesh==NULL)
		return;

	////////////////////////////////////////////
	// Create a new one using the new mesh and 
	// set it up with a custom material
	cMaterialManager* pMatMgr = pRes->GetMaterialManager();

	mpMesh = pWorld->CreateMeshEntity(msName, pMesh, false);
	mpMesh->SetVisible(false);
	for(int i=0;i<mpMesh->GetSubMeshEntityNum();++i)
	{
		cSubMeshEntity* pSubMeshEnt = mpMesh->GetSubMeshEntity(i);
		pSubMeshEnt->SetCustomMaterial(pMatMgr->CreateMaterial("editor_area_mesh.mat"));
	}

	mbEntityUpdated=true;
	UpdateEntity();
}

//------------------------------------------------------------------------------

void cEntityWrapperArea::DrawImpl(cEditorWindowViewport* apViewport, cRendererCallbackFunctions* apFunctions, iEditorEditMode* apEditMode,
								bool abIsSelected, const cColor& aHighlightCol, const cColor& aDisabledCol)
{
	//////////////
	//Get Area Type
	cEntityWrapperTypeArea* pType = (cEntityWrapperTypeArea*)mpType;

	//////////////
	//Color
	cColor colTypeColor = pType->GetColor();
	float fSelectColBoost = 0.75f;
	cColor colAreaSelectedColor = cColor(
		cMath::Max(fSelectColBoost, colTypeColor.r),
		cMath::Max(fSelectColBoost, colTypeColor.g),
		cMath::Max(fSelectColBoost, colTypeColor.b), 1.0f);
	cColor colFinalColor = colTypeColor;

	const bool bIsActive = mbActive && mpType->IsActive();

	const float fDisabledMul = 0.45f;

	if (!bIsActive)
	{
		colFinalColor.r *= fDisabledMul;
		colFinalColor.g *= fDisabledMul;
		colFinalColor.b *= fDisabledMul;
	}

	if (abIsSelected)
	{
		const float fBoost = bIsActive
			? fSelectColBoost
			: fDisabledMul * 1.5f;

		colFinalColor.r = cMath::Max(fBoost, colFinalColor.r);
		colFinalColor.g = cMath::Max(fBoost, colFinalColor.g);
		colFinalColor.b = cMath::Max(fBoost, colFinalColor.b);
	}

	float fAlphaFactorMul = 0.5f;
	float fAlphaOrig = colFinalColor.a;
	const float fLineScale = apViewport->GetEditor()->GetUserInterfaceScale();
	float fLineThickness = abIsSelected ? 3.0f : 2.0f;
	fLineThickness *= fLineScale;

	/////////////////
	//Draw area icon
	iEntityWrapper::DrawImpl(apViewport, apFunctions, apEditMode, abIsSelected, aHighlightCol, aDisabledCol);
	
	/////////////////
	//Draw
	cMatrixf mtxRT = cMath::MatrixMul(cMath::MatrixTranslate(mvPosition), cMath::MatrixRotate(mvRotation, eEulerRotationOrder_XYZ));
	bool bLimitRender = apViewport->GetOverMaxDepthTestRenders();

	apFunctions->SetMatrix(&mtxRT);
	apFunctions->SetTextureRange(NULL, 0);
	apFunctions->SetDepthTest(true);
	apFunctions->SetBlendMode(eMaterialBlendMode_Alpha);

	cVector3f vHalfScale;
	if(pType->IsScalable())
		vHalfScale = mvScale*0.5f;
	else
		vHalfScale = pType->GetDefaultSize()*0.5f;

	//////////////////////////
	//Cross
	apFunctions->SetDepthTestFunc(eDepthTestFunc_LessOrEqual);
	apFunctions->GetLowLevelGfx()->DrawLine(cVector3f(-0.05f, 0, 0), cVector3f(0.05f, 0, 0), colFinalColor, fLineThickness);
	apFunctions->GetLowLevelGfx()->DrawLine(cVector3f(0, -0.05f, 0), cVector3f(0, 0.05f, 0), colFinalColor, fLineThickness);
	apFunctions->GetLowLevelGfx()->DrawLine(cVector3f(0, 0, -0.05f), cVector3f(0, 0, 0.05f), colFinalColor, fLineThickness);

	if (abIsSelected && !bLimitRender)
	{
		colFinalColor.a *= fAlphaFactorMul;
		apFunctions->SetDepthTestFunc(eDepthTestFunc_Greater);
		apFunctions->GetLowLevelGfx()->DrawLine(cVector3f(-0.05f, 0, 0), cVector3f(0.05f, 0, 0), colFinalColor, 1*fLineScale);
		apFunctions->GetLowLevelGfx()->DrawLine(cVector3f(0, -0.05f, 0), cVector3f(0, 0.05f, 0), colFinalColor, 1*fLineScale);
		apFunctions->GetLowLevelGfx()->DrawLine(cVector3f(0, 0, -0.05f), cVector3f(0, 0, 0.05f), colFinalColor, 1*fLineScale);
		colFinalColor.a = fAlphaOrig;
	}

	//////////////////////////
	//Sphere (nodes)
	if(pType->GetDrawAsSphere())
	{
		vHalfScale = vHalfScale*0.5f;
		
		//Cicle
		apFunctions->SetDepthTestFunc(eDepthTestFunc_LessOrEqual);
		apFunctions->GetLowLevelGfx()->DrawCircleBillboard(0, vHalfScale.x, apFunctions->GetFrustum()->GetForward(), colFinalColor, 32, fLineThickness);

		if (abIsSelected && !bLimitRender)
		{
			colFinalColor.a *= fAlphaFactorMul;
			apFunctions->SetDepthTestFunc(eDepthTestFunc_Greater);
			apFunctions->GetLowLevelGfx()->DrawCircleBillboard(0, vHalfScale.x, apFunctions->GetFrustum()->GetForward(), colFinalColor, 32, 1* fLineScale);
			colFinalColor.a = fAlphaOrig;
		}
	
	}
	//////////////////////////
	//Box(areas)
	else
	{
		apFunctions->SetDepthTestFunc(eDepthTestFunc_LessOrEqual);
		apFunctions->GetLowLevelGfx()->DrawBoxMinMax(vHalfScale*-1, vHalfScale, colFinalColor, fLineThickness);
		if (abIsSelected && !bLimitRender)
		{
			colFinalColor.a *= fAlphaFactorMul;
			apFunctions->SetDepthTestFunc(eDepthTestFunc_Greater);
			apFunctions->GetLowLevelGfx()->DrawBoxMinMax(vHalfScale * -1, vHalfScale, colFinalColor, 1* fLineScale);
			colFinalColor.a = fAlphaOrig;
		}
	}

	//////////////////////////
	//Orientation Arrows
	if (pType->GetShowOrientation() && abIsSelected)
	{
		const float fSize = 1.5f;
		const float fLineLenght			= 0.1f * fSize;
		const float fPyramidExtension	= 0.1f * fSize;
		const float fPyramidHalfWidth	= 0.02f * fSize;

		cVector3f vLength(fLineLenght);

		const float fBrightness = 0.6f;

		for (int i = 0; i < 3; ++i)
		{
			cVector3f vDir = 0;
			cColor col = 0;

			vDir.v[i] = 1;

			vDir = vDir * vLength.v[i];

			col.v[i] = fBrightness;

			apFunctions->SetDepthTestFunc(eDepthTestFunc_LessOrEqual);
			col.a = 1.0f;
			apFunctions->GetLowLevelGfx()->DrawLine(0, vDir, col, 4 * fLineScale);
			cEditorHelper::DrawPyramid(
				apFunctions,vDir,vDir + vDir * (fPyramidExtension / fLineLenght), fPyramidHalfWidth,col, true);

			if(!bLimitRender)
			{
				col.a *= fAlphaFactorMul;
				apFunctions->SetDepthTestFunc(eDepthTestFunc_Greater);
				apFunctions->GetLowLevelGfx()->DrawLine(0, vDir, col, 1 * fLineScale);
				cEditorHelper::DrawPyramid(
					apFunctions, vDir, vDir + vDir * (fPyramidExtension / fLineLenght), fPyramidHalfWidth, col, true);
			}

		}
	}

	if(mpMesh)
		mpMesh->SetVisible(mbSelected);

	apFunctions->SetBlendMode(eMaterialBlendMode_None);
	apFunctions->SetDepthTest(false);
	apFunctions->SetMatrix(NULL);
}

//------------------------------------------------------------------------------

cEditorWindowEntityEditBox* cEntityWrapperArea::CreateEditBox(cEditorEditModeSelect* apEditMode)
{
	cEditorWindowEntityEditBox* pEditBox = hplNew(cEditorWindowEntityEditBoxArea,(apEditMode,this));

	return pEditBox;
}

//------------------------------------------------------------------------------

////////////////////////////////////////////////////////////////////////////////
// PROTECTED METHODS
////////////////////////////////////////////////////////////////////////////////

//------------------------------------------------------------------------------

cEntityIcon* cEntityWrapperArea::CreateIcon()
{
	cEntityWrapperTypeArea* pType = (cEntityWrapperTypeArea*)mpType;
	return hplNew( cEntityIcon, (this, pType->GetIcon()));

	return NULL;
}

//------------------------------------------------------------------------------
