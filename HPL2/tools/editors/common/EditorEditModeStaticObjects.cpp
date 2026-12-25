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

#include "EditorEditModeStaticObjects.h"

#include "EditorWorld.h"

#include "EditorBaseClasses.h"
#include "EditorActionHandler.h"

#include "EditorWindowFactory.h"
#include "EditorWindowStaticObjects.h"

#include "EditorActionEntity.h"

#include "EntityWrapperStaticObject.h"

#include "../leveleditor/LevelEditor.h"


//-----------------------------------------------------------------

///////////////////////////////////////////////////////////////////
// CONSTRUCTORS
///////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------

cEditorEditModeStaticObjects::cEditorEditModeStaticObjects(iEditorBase* apEditor,
														   iEditorWorld* apEditorWorld) : iEditorEditModeObjectCreator(apEditor,
																													   "Static Objects",
																													   apEditorWorld)
{
}

//-----------------------------------------------------------------

//-----------------------------------------------------------------

///////////////////////////////////////////////////////////////////
// PUBLIC METHODS
///////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------

void cEditorEditModeStaticObjects::DrawObjectPreview(cEditorWindowViewport* apViewport, cRendererCallbackFunctions* apFunctions, const cMatrixf& amtxTransform, bool abPreCreationActive)
{
	cEditorWindowStaticObjects* pWin = (cEditorWindowStaticObjects*)mpWindow;

	apFunctions->SetMatrix(NULL);
	apFunctions->SetBlendMode(eMaterialBlendMode_Alpha);
	apFunctions->SetTextureRange(NULL, 0);
	apFunctions->SetProgram(NULL);

	apFunctions->SetDepthTest(true);
	apFunctions->SetDepthWrite(false);

	iEditorObjectIndexEntryMeshObject* pObj = pWin->GetSelectedObject();
	SetDrawEditModeRings(!pObj);

	if (pObj)
	{
		apFunctions->SetMatrix((cMatrixf*)&amtxTransform);
		cMeshEntity* pEnt = pWin->GetPreviewEntity();
		if (pEnt)
		{
			pEnt->SetMatrix(amtxTransform);
			pEnt->SetVisible(abPreCreationActive);
		}
		//////////////////////
		//Draw an outline
		if(!abPreCreationActive && pEnt)
		{
			for (int i = 0; i < pEnt->GetSubMeshEntityNum(); ++i)
			{
				cSubMeshEntity* pSubMeshEnt = pEnt->GetSubMeshEntity(i);
				if (!pSubMeshEnt) continue;

				cMatrixf& m = pSubMeshEnt->GetWorldMatrix();
				apFunctions->SetMatrix(&m);

				///////////
				//In Front
				float fA = 0.038f;
				apFunctions->SetDepthTest(true);
				apFunctions->SetDepthTestFunc(eDepthTestFunc_LessOrEqual);
				apFunctions->DrawWireFrame(pSubMeshEnt->GetSubMesh()->GetVertexBuffer(), cColor(1, 1, 1, fA));

				apFunctions->SetMatrix(NULL);
			}
		}
		//////////////////////
		//Draw Bounding Volume
		const cVector3f& vBVMin = pObj->GetBVMin();
		const cVector3f& vBVMax = pObj->GetBVMax();

		cColor colFront = abPreCreationActive ? cColor(1, 1, 1, 0.35f) : cColor(1, 1, 1, 0.8f);
		cColor colBack = abPreCreationActive ? cColor(1, 0.5f, 0.5f, 0.5f) : cColor(1, 0.9f, 0.9f, 0.3f);

		apFunctions->SetMatrix((cMatrixf*)&amtxTransform);
		apFunctions->SetDepthTest(true);
		apFunctions->SetDepthWrite(false);

		apFunctions->SetDepthTestFunc(eDepthTestFunc_Greater);
		apFunctions->GetLowLevelGfx()->DrawBoxMinMax(vBVMin, vBVMax, colBack);

		apFunctions->SetDepthTestFunc(eDepthTestFunc_LessOrEqual);
		apFunctions->GetLowLevelGfx()->DrawBoxMinMax(vBVMin, vBVMax, colFront, 2);

	}

	apFunctions->SetBlendMode(eMaterialBlendMode_None);
	apFunctions->SetMatrix(NULL);
}

//-----------------------------------------------------------------

//-----------------------------------------------------------------

///////////////////////////////////////////////////////////////////
// PROTECTED METHODS
///////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------

iEditorWindow* cEditorEditModeStaticObjects::CreateSpecificWindow()
{
	return hplNew(cEditorWindowStaticObjects,(this, mpEditor->GetLookUpDirs(eDir_StaticObjects)));
}

//-----------------------------------------------------------------

bool cEditorEditModeStaticObjects::SetUpCreationData(iEntityWrapperData* apData)
{
	iEditorEditModeObjectCreator::SetUpCreationData(apData);
	cEntityWrapperDataStaticObject* pData = (cEntityWrapperDataStaticObject*)apData;
	cEditorWindowStaticObjects* pWin = (cEditorWindowStaticObjects*)mpWindow;
	
	iEditorObjectIndexEntry* pEntry = pWin->GetSelectedObject();
	if(pEntry==NULL) return false;

	///////////////////////////////////////
	// Build name
	tWString sRelPath = pEntry->GetDir()->GetRelPath();
	if(sRelPath.empty()==false)
		sRelPath = cString::AddSlashAtEndW(sRelPath, _W('_'));
	tString sName = cString::To8Char(sRelPath) + pEntry->GetEntryName();
	pData->SetName(sName);

	///////////////////////////////////////
	// Set up filename
	tString sFilename = cString::To8Char(pEntry->GetFileNameFullPath());
	pData->SetString(eStaticObjectStr_Filename, sFilename);

	///////////////////////////////////////
	// Set up file index
	int lFileIndex = mpEditorWorld->AddFilenameToIndex("StaticObjects", sFilename);
	pData->SetInt(eStaticObjectInt_FileIndex, lFileIndex);

	///////////////////////////////////////
	// Pre-creation vars
	pData->SetBool(eStaticObjectBool_CastShadows,	pWin->GetEditor()->GetEditModePreCreationVar(ePreCreationVariable_CastsShadows));
	pData->SetBool(eStaticObjectBool_Collides,		pWin->GetEditor()->GetEditModePreCreationVar(ePreCreationVariable_Collides));

	return true;
}

//-----------------------------------------------------------------

void cEditorEditModeStaticObjects::OnEditorUpdate(float afTimeStep)
{
}

//-----------------------------------------------------------------

void cEditorEditModeStaticObjects::CreateTypes()
{
	mvTypes.push_back(hplNew(cEntityWrapperTypeStaticObject,()));
}
//-----------------------------------------------------------------

