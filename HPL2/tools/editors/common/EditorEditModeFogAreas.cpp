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

#include "EditorEditModeFogAreas.h"

#include "EditorBaseClasses.h"

#include "EditorWindowFogAreas.h"

#include "EntityWrapperFogArea.h"
#include "EditorWorld.h"

//-----------------------------------------------------------------

///////////////////////////////////////////////////////////////////
// CONSTRUCTORS
///////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------

cEditorEditModeFogAreas::cEditorEditModeFogAreas(iEditorBase* apEditor,
										   iEditorWorld* apEditorWorld) : iEditorEditModeObjectCreator(apEditor, "FogAreas", apEditorWorld)
{
}


//-----------------------------------------------------------------

//-----------------------------------------------------------------

///////////////////////////////////////////////////////////////////
// PUBLIC METHODS
///////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------

void cEditorEditModeFogAreas::DrawObjectPreview(cEditorWindowViewport* apViewport, cRendererCallbackFunctions* apFunctions, const cMatrixf& amtxTransform, bool abPreCreationActive)
{
	cEditorEditModeFogAreas* pWin = (cEditorEditModeFogAreas*)mpWindow;

	apFunctions->SetMatrix(NULL);
	apFunctions->SetBlendMode(eMaterialBlendMode_Alpha);
	apFunctions->SetTextureRange(NULL, 0);
	apFunctions->SetProgram(NULL);

	apFunctions->SetDepthTest(true);
	apFunctions->SetDepthWrite(false);

	//SetDrawEditModeRings(!abPreCreationActive);

	cVector3f vMousePos = mpEditor->GetPosOnGridFromMousePos();

	//////////////////////
	//Draw Bounding Volume
	const cVector3f& vBVMin = vMousePos -0.5;
	const cVector3f& vBVMax = vMousePos +0.5;

	cColor colFront = abPreCreationActive ? cColor(1, 1, 1, 0.35f) : cColor(1, 1, 1, 0.8f);
	cColor colBack = abPreCreationActive ? cColor(1, 0.5, 0.5, 0.5f) : cColor(1, 0.9f, 0.9f, 0.3f);

	apFunctions->SetDepthTestFunc(eDepthTestFunc_Greater);
	apFunctions->GetLowLevelGfx()->DrawBoxMinMax(vBVMin, vBVMax, colBack);

	apFunctions->SetDepthTestFunc(eDepthTestFunc_LessOrEqual);
	apFunctions->GetLowLevelGfx()->DrawBoxMinMax(vBVMin, vBVMax, colFront, 2);

	apFunctions->SetBlendMode(eMaterialBlendMode_None);
	apFunctions->SetMatrix(NULL);
}

//-----------------------------------------------------------------

///////////////////////////////////////////////////////////////////
// PROTECTED METHODS
///////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------

iEditorWindow* cEditorEditModeFogAreas::CreateSpecificWindow()
{
	return hplNew(cEditorWindowFogAreas,(this));
}

//-----------------------------------------------------------------

bool cEditorEditModeFogAreas::SetUpCreationData(iEntityWrapperData* apData)
{
	if(iEditorEditModeObjectCreator::SetUpCreationData(apData)==false)
		return false;

	cEditorWindowFogAreas* pWin = (cEditorWindowFogAreas*)mpWindow;
	apData->SetColor(eFogAreaCol_Color, pWin->GetFogAreaColor());

	return true;
}

//-----------------------------------------------------------------

void cEditorEditModeFogAreas::CreateTypes()
{
	mvTypes.push_back(hplNew(cEntityWrapperTypeFogArea,()));
}

//-----------------------------------------------------------------

