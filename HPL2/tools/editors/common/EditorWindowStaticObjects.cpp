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

#include "EditorWindowStaticObjects.h"
#include "EditorEditModeStaticObjects.h"

#include "EditorThumbnailBuilder.h"
#include "EditorGrid.h"
#include "EditorWorld.h"

//-------------------------------------------------------------------

cEditorObjectIndexEntryStaticObject::cEditorObjectIndexEntryStaticObject(cEditorObjectIndexDirStaticObjects* apDir) : iEditorObjectIndexEntryMeshObject(apDir)
{
}

//-------------------------------------------------------------------
//-------------------------------------------------------------------

cEditorObjectIndexDirStaticObjects::cEditorObjectIndexDirStaticObjects(cEditorObjectIndexStaticObjects* apIndex, cEditorObjectIndexDirStaticObjects* apParent) : iEditorObjectIndexDir(apIndex, apParent)
{
}

iEditorObjectIndexEntry* cEditorObjectIndexDirStaticObjects::CreateEntry()
{
	return hplNew(cEditorObjectIndexEntryStaticObject,(this));
}

//-------------------------------------------------------------------

//-------------------------------------------------------------------
//-------------------------------------------------------------------

cEditorObjectIndexStaticObjects::cEditorObjectIndexStaticObjects(iEditorBase* apEditor,
																 const tWString& asBaseFolder) : iEditorObjectIndex(apEditor,
																													asBaseFolder,
																													_W("sop"),
																													"StaticObjects",
																													"StaticObject", 
																													true)
{
	AddFileFilter(_W("*.dae"));
	AddFileFilter(_W("*.gltf"));
	AddFileFilter(_W("*.glb"));
}

//-------------------------------------------------------------------

iEditorObjectIndexDir* cEditorObjectIndexStaticObjects::CreateDir(iEditorObjectIndexDir* apParent)
{
    return hplNew(cEditorObjectIndexDirStaticObjects,(this, (cEditorObjectIndexDirStaticObjects*)apParent));
}

//-------------------------------------------------------------------
//-------------------------------------------------------------------
//-------------------------------------------------------------------
//-------------------------------------------------------------------

////////////////////////////////////////////////////////////////////
// CONSTRUCTORS
////////////////////////////////////////////////////////////////////

//-------------------------------------------------------------------

cEditorWindowStaticObjects::cEditorWindowStaticObjects(cEditorEditModeStaticObjects* apEditMode,
													   const tWStringVec& avBaseDirs) : cEditorWindowObjectBrowser(apEditMode,avBaseDirs, true)
{
	mbScaleUpdated = true;
	mbRotateUpdated = true;
}

cEditorWindowStaticObjects::~cEditorWindowStaticObjects()
{
}

//-------------------------------------------------------------------

////////////////////////////////////////////////////////////////////
// PUBLIC METHODS
////////////////////////////////////////////////////////////////////

//-------------------------------------------------------------------



//-------------------------------------------------------------------

////////////////////////////////////////////////////////////////////
// PROTECTED METHODS
////////////////////////////////////////////////////////////////////

//-------------------------------------------------------------------

void cEditorWindowStaticObjects::OnInitLayout()
{
	const float fPadding = mpEditor->GetUserInterfacePadding();

	cEditorWindowObjectBrowser::OnInitLayout();
	mpSelectionGroup->SetText(_W("Static objects"));
	mpObjectList->SetName("Static objects list");

	/////////////////////
	// Frame
	cVector2f vFrameSize = mpBGFrame->GetSize();

	/////////////////////
	// Group
	cVector2f vGroupSize;
	vGroupSize.x = vFrameSize.x - (fPadding * 2);
	vGroupSize.y = vFrameSize.y - (fPadding * 2);
	mpBGGroup = mpSet->CreateWidgetGroup(cVector3f(fPadding, vFrameSize.y, 0.1f), vGroupSize, _W("Pre-creation Properties"), mpBGFrame);
	
	/////////////////////
	// Inputs
	cVector3f vPos = cVector3f(fPadding, fPadding, 0.1f);

	/////////////////////
	// Cast Shadows, Static Physics
	const bool bStaticPhy = false;
	const bool bCollision = true;

	AddMiscVariableSettings(bStaticPhy, bCollision);
	mpGCastsShadows->SetPosition(vPos);
	vPos.y += mpGCastsShadows->GetSize().y + fPadding;

	mpGHasCollision->SetPosition(vPos);
	vPos.y += mpGHasCollision->GetSize().y + fPadding * 2;

	/////////////////////
	// Scale
	AddScaleControls();
	mpGScale->SetPosition(vPos);
	vPos.y+= mpGScale->GetSize().y + fPadding * 2;

	/////////////////////
	// Rotate
	AddRotateControls();
	mpGRotate->SetPosition(vPos);
	vPos.y += mpGRotate->GetSize().y + fPadding;

	/////////////////////
	// Expand bg
	mpBGGroup->SetSize(cVector2f(mpBGGroup->GetSize().x, vPos.y));
	mpBGFrame->SetSize(cVector2f(mpBGFrame->GetSize().x, mpBGGroup->GetSize().y + mpBGGroup->GetLocalPosition().y + fPadding));
}

//-------------------------------------------------------------------

//-------------------------------------------------------------------

void cEditorWindowStaticObjects::ResetInputs()
{
}

//-------------------------------------------------------------------

iEditorObjectIndex* cEditorWindowStaticObjects::CreateSpecificIndex(iEditorBase* apEditor, const tWString& asFolder)
{
	cEditorObjectIndexStaticObjects* pIndex = hplNew( cEditorObjectIndexStaticObjects,(apEditor, asFolder));

	return pIndex;
}

//-------------------------------------------------------------------

cMeshEntity* cEditorWindowStaticObjects::CreatePreviewEntity(iEditorObjectIndexEntryMeshObject* apEntry)
{
	if(apEntry==NULL)
		return NULL;

	cMeshEntity* pEnt = NULL;
	cMesh* pMesh = mpEditor->GetEngine()->GetResources()->GetMeshManager()->CreateMesh(cString::To8Char(apEntry->GetFileNameRelPath()));
	if(pMesh)
		pEnt = mpEditor->GetEditorWorld()->GetWorld()->CreateMeshEntity("PreviewEntity", pMesh);

	return pEnt;
}

//-------------------------------------------------------------------


