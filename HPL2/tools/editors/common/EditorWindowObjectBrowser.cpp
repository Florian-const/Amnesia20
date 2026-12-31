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

#include "EditorWindowObjectBrowser.h"
#include "EditorThumbnailBuilder.h"
#include "EditorGrid.h"

#include "EditorWorld.h"

#include <algorithm>
#include <functional>

//-------------------------------------------------------------------

iEditorObjectIndexEntryMeshObject::iEditorObjectIndexEntryMeshObject(iEditorObjectIndexDir* apDir) : iEditorObjectIndexEntry(apDir)
{
}

//-------------------------------------------------------------------

tWString& iEditorObjectIndexEntryMeshObject::GetMeshFileName()
{
	if(msMeshFileName==_W(""))
		msMeshFileName = GetFileNameRelPath();
	
	return msMeshFileName;
}

//-------------------------------------------------------------------

bool iEditorObjectIndexEntryMeshObject::CreateFromFile(const tWString& asFilename)
{
	if (iEditorObjectIndexEntry::CreateFromFile(asFilename) == false)
		return false;

	iEditorObjectIndex* pIndex = mpParentDir->GetIndex();
	cWorld* pWorld = pIndex->GetEditor()->GetTempWorld();

	cMeshEntity* pMeshEntity = CreateTempEntity(pWorld);
	if (pMeshEntity == NULL)
		return false;

	mlTriangleCount = pMeshEntity->GetMesh()->GetTriangleCount();

	mvBVMin = 999999999.0f;
	mvBVMax = -999999999.0f;
	for (int i = 0; i < pMeshEntity->GetSubMeshEntityNum(); ++i)
	{
		cSubMeshEntity* pSubMeshEntity = pMeshEntity->GetSubMeshEntity(i);
		cBoundingVolume* pBV = pSubMeshEntity->GetBoundingVolume();
		cMath::ExpandAABB(mvBVMin, mvBVMax, pBV->GetMin(), pBV->GetMax());
	}

	pWorld->DestroyMeshEntity(pMeshEntity);
	return true;
}

//-------------------------------------------------------------------

bool iEditorObjectIndexEntryMeshObject::CreateFromXmlElement(cXmlElement* apElement)
{
	if(iEditorObjectIndexEntry::CreateFromXmlElement(apElement)==false)
		return false;

	mlTriangleCount = apElement->GetAttributeInt("TriCount");
	mvBVMin = apElement->GetAttributeVector3f("BVMin");
	mvBVMax = apElement->GetAttributeVector3f("BVMax");

	return true;
}

//-------------------------------------------------------------------

void iEditorObjectIndexEntryMeshObject::Save(cXmlElement* apElement)
{
	iEditorObjectIndexEntry::Save(apElement);

	apElement->SetAttributeInt("TriCount", mlTriangleCount);
	apElement->SetAttributeVector3f("BVMin", mvBVMin);
	apElement->SetAttributeVector3f("BVMax", mvBVMax);
}

//-------------------------------------------------------------------

bool iEditorObjectIndexEntryMeshObject::LoadFromCache(cXmlElement* apElement)
{
	if (!iEditorObjectIndexEntry::LoadFromCache(apElement))
	{
		return false;
	}

	mlTriangleCount = apElement->GetAttributeInt("TriCount");
	mvBVMin = apElement->GetAttributeVector3f("BVMin");
	mvBVMax = apElement->GetAttributeVector3f("BVMax");

	return true;
}

//-------------------------------------------------------------------

void iEditorObjectIndexEntryMeshObject::BuildThumbnail()
{
	iEditorObjectIndex* pIndex = mpParentDir->GetIndex();
	iEditorBase* pEditor = pIndex->GetEditor();
	cEditorThumbnailBuilder* pTmbBuilder = pEditor->GetThumbnailBuilder();

	bool bIsUpdated = IsUpdated();
	if (bIsUpdated || cPlatform::FileExists(GetThumbnailFilename()) == false)
	{
		cWorld* pWorld = pEditor->GetTempWorld();
		cMeshEntity* pEnt = CreateTempEntity(pWorld);
		if (pEnt == NULL)
			return;

		pTmbBuilder->BuildThumbnailFromMeshEntity(pEnt, _W(""));
		pWorld->DestroyMeshEntity(pEnt);

		if (bIsUpdated == false)
			pIndex->SetRefreshThumbnails(true);
	}
}

//-------------------------------------------------------------------

cMeshEntity* iEditorObjectIndexEntryMeshObject::CreateTempEntity(cWorld* apWorld)
{
	iEditorObjectIndex* pIndex = mpParentDir->GetIndex();
	iEditorBase* pEditor = pIndex->GetEditor();
	cResources* pResources = pEditor->GetEngine()->GetResources();

	tString sSourceFile = cString::To8Char(GetFileNameFullPath());

	cMesh* pMesh = pResources->GetMeshManager()->CreateMesh(sSourceFile);
    if(pMesh==NULL)
		return NULL;

	cMeshEntity* pMeshEntity = apWorld->CreateMeshEntity("TempObject_"+msFileName, pMesh);
	pMeshEntity->SetSourceFile(sSourceFile);
	pMeshEntity->SetActive(false);
	pMeshEntity->SetVisible(false);

	return pMeshEntity;
}

//-------------------------------------------------------------------

////////////////////////////////////////////////////////////////////
// CONSTRUCTORS
////////////////////////////////////////////////////////////////////

//-------------------------------------------------------------------

cEditorWindowObjectBrowser::cEditorWindowObjectBrowser(iEditorEditMode* apEditMode,
													   const tWStringVec& avBaseDirs,
													   bool abAddCategoryHeaders) : iEditModeObjectCreatorWindow(apEditMode)
																						 
{
	mvBaseDirs = avBaseDirs;
	mbAddCategoryHeaders = abAddCategoryHeaders;
	
	mpPreviewEntity = NULL;
	mpCurrentIndex = NULL;

	mbIgnoreSetTextChange = false;
	msSearchText = _W("");

	msIndexedAdditionalResourcesRoot = _W("");
}

cEditorWindowObjectBrowser::~cEditorWindowObjectBrowser()
{
	mpObjectList->ClearItems();
	mvCurrentListedEntries.clear();

	if(mpPreviewEntity)
		mpEditor->GetEditorWorld()->GetWorld()->DestroyMeshEntity(mpPreviewEntity);

	STLMapDeleteAll(mmapObjectIndices);
}

//-------------------------------------------------------------------

////////////////////////////////////////////////////////////////////
// PUBLIC METHODS
////////////////////////////////////////////////////////////////////

//-------------------------------------------------------------------

iEditorObjectIndexEntryMeshObject* cEditorWindowObjectBrowser::GetSelectedObject()
{
	int lIndex = mpObjectList->GetSelectedItem();

	if (lIndex < 0 || lIndex >= (int)mvCurrentListedEntries.size())
		return NULL;

	return mvCurrentListedEntries[lIndex];
}

//-------------------------------------------------------------------

//-------------------------------------------------------------------

void cEditorWindowObjectBrowser::Reset()
{
	mpObjectList->SetSelectedItem(-1);
	UpdateObjectInfo();
}

//-------------------------------------------------------------------

////////////////////////////////////////////////////////////////////
// PROTECTED METHODS
////////////////////////////////////////////////////////////////////

//-------------------------------------------------------------------

bool cEditorWindowObjectBrowser::ObjectSets_OnChange(iWidget* apWidget, const cGuiMessageData& aData)
{
	mbIgnoreSetTextChange = true;
	msSearchText.clear();

	BuildObjectList();

	mbIgnoreSetTextChange = false;
	return true;
}
kGuiCallbackDeclaredFuncEnd(cEditorWindowObjectBrowser,ObjectSets_OnChange);

//-------------------------------------------------------------------

void cEditorWindowObjectBrowser::DisableSearch(bool abDisable)
{
	mpObjectSets->SetCanEdit(!abDisable);
	mbIgnoreSetTextChange = abDisable;
	mpObjectSets->GetSet()->ResetMouseOver();
}

bool cEditorWindowObjectBrowser::ObjectSets_TextChange(iWidget* apWidget, const cGuiMessageData& aData)
{
	if (aData.mKeyPress.mKey != eKey_Return &&
		aData.mKeyPress.mKey != eKey_KP_Enter)
		return true;

	if (mbIgnoreSetTextChange)
	return true;

	msSearchText = mpObjectSets->GetTextBox()->GetText();
	DisableSearch(true);

	if (msSearchText.empty())
	{
		ClearObjectList();
		BuildObjectList();
		DisableSearch(false);
		return true;
	}
	BuildFilteredObjectList();
	DisableSearch(false);
	
	mpSet->SetAttentionWidget(NULL);

	return true;
}
kGuiCallbackDeclaredFuncEnd(cEditorWindowObjectBrowser, ObjectSets_TextChange);

//-------------------------------------------------------------------

bool cEditorWindowObjectBrowser::ObjectList_OnChangeSelection(iWidget* apWidget, const cGuiMessageData& aData)
{
	const int lIdx = aData.mlVal;
	auto it = m_mapHeaderIndexToDir.find(lIdx);
	if (it != m_mapHeaderIndexToDir.end()) 
	{
		iEditorObjectIndexDir* pDir = it->second;
		pDir->SetExpanded(!pDir->IsExpanded());
		UpdateObjectList();
		mpObjectList->SetSelectedItem(-1, false, false);
		return true;
	}

	UpdateObjectInfo();
	return true;
}
kGuiCallbackDeclaredFuncEnd(cEditorWindowObjectBrowser, ObjectList_OnChangeSelection);

//-------------------------------------------------------------------

bool cEditorWindowObjectBrowser::Input_OnTextBoxEnter(iWidget* apWidget, const cGuiMessageData& aData)
{
	return true;
}
kGuiCallbackDeclaredFuncEnd(cEditorWindowObjectBrowser, Input_OnTextBoxEnter);

//-------------------------------------------------------------------

bool cEditorWindowObjectBrowser::Refresh_OnPressed(iWidget* apWidget, const cGuiMessageData& aData)
{
	if (!msSearchText.empty())
	{
		ClearObjectList();

		//////////////////////////////
		// Refresh all indices generated from search
		// show loading popup it if is likely to take long!
		int lIndexCount = 0;

		for (const tWString& sDir : mvDirectories)
		{
			if (mmapObjectIndices.find(sDir) != mmapObjectIndices.end())
				++lIndexCount;
		}

		const bool bShowLoading = (lIndexCount >= 3);

		if (bShowLoading)
			mpEditor->ShowLoadingWindow(_W("Refreshing"), _W("Please wait."));

		for (const tWString& sDir : mvDirectories)
		{
			iEditorObjectIndex* pIndex = CreateIndexFromPathForSearch(sDir);

			if (pIndex)
				pIndex->Refresh();
		}

		BuildFilteredObjectList();

		if (bShowLoading)
			mpEditor->HideLoadingWindow();
	}
	//////////////////////////////
	// Refresh current idnex
	else if (mpCurrentIndex && mpCurrentIndex->Refresh())
	{
		UpdateObjectList();
	}

	return true;
}
kGuiCallbackDeclaredFuncEnd(cEditorWindowObjectBrowser, Refresh_OnPressed);

//-------------------------------------------------------------------

void cEditorWindowObjectBrowser::OnInitLayout()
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
	mpSelectionGroup = mpSet->CreateWidgetGroup(cVector3f(fPadding, fPadding, 0.1f), vGroupSize, _W(""), mpBGFrame);

	cVector3f vPos = cVector3f(fPadding, fPadding, 0.1f);
	
	///////////////////////////////////////////////////
	// Combobox / Search bar
	//Drop-down
	mpObjectSets = mpSet->CreateWidgetComboBox(vPos, cVector2f(vGroupSize.x - (fPadding*2),-1), _W("Type to search..."), mpSelectionGroup);
	mpObjectSets->AddCallback(eGuiMessage_SelectionChange,this, kGuiCallback(ObjectSets_OnChange));
	mpObjectSets->SetCanEdit(true);
	if (cWidgetTextBox* pEdit = mpObjectSets->GetTextBox())
	pEdit->AddCallback(eGuiMessage_KeyPress, this, kGuiCallback(ObjectSets_TextChange));

	vPos.y += mpObjectSets->GetSize().y + fPadding;

	///////////////////////////////////////////////////
	// List of objects
	mpObjectList = mpSet->CreateWidgetListBox(vPos, cVector2f(vGroupSize.x - (fPadding*2), 400*mpEditor->GetUserInterfaceScale()), mpSelectionGroup);
	mpObjectList->SetRowHeight(60 * mpEditor->GetUserInterfaceScale()); // <-- Affects icon size
	mpObjectList->SetScrollAmount(1);
	mpObjectList->SetBackgroundZ(0.001f);
	mpObjectList->AddCallback(eGuiMessage_SelectionChange, this, kGuiCallback(ObjectList_OnChangeSelection));

	vPos.y += mpObjectList->GetSize().y + fPadding;

	///////////////////////////////////////////////////
	// Refresh Button
	const cVector2f vRefreshSize = cVector2f(vGroupSize.x - (fPadding*2), mpSelectionGroup->GetDefaultFontSize().y + (fPadding * 2));
	mpButtonRefresh = mpSet->CreateWidgetButton(vPos, vRefreshSize, _W("Refresh"), mpSelectionGroup);
	mpButtonRefresh->AddCallback(eGuiMessage_ButtonPressed, this, kGuiCallback(Refresh_OnPressed));

	vPos.y += mpButtonRefresh->GetSize().y + fPadding;

	/////////////////////
	// Expand bg
	mpSelectionGroup->SetSize(cVector2f(mpSelectionGroup->GetSize().x, vPos.y));
	mpBGFrame->SetSize(cVector2f(mpBGFrame->GetSize().x, mpSelectionGroup->GetSize().y + mpSelectionGroup->GetLocalPosition().y + fPadding));

	///////////////////////////////////////////////

	BuildObjectSetList();
}

//-------------------------------------------------------------------

void cEditorWindowObjectBrowser::OnMapLoad()
{
	mpCurrentIndex = NULL;
	ClearObjectList();

	ClearAdditionalResourceIndices();

	BuildObjectSetList();
}

//-------------------------------------------------------------------

static tWString GetLastPathDir(const tWString& asPath)
{
	tWString sPath = cString::ReplaceCharToW(asPath, _W("\\"), _W("/"));

	while (sPath.empty() == false && sPath[sPath.length() - 1] == _W('/'))
		sPath = cString::SubW(sPath, 0, (int)sPath.length() - 1);

	int lSlash = cString::GetLastStringPosW(sPath, _W("/"));
	if (lSlash < 0)
		return sPath;

	return cString::SubW(sPath, lSlash + 1);
}

//-------------------------------------------------------------------

void cEditorWindowObjectBrowser::BuildObjectSetList()
{
	mvDirectories.clear();
	mpObjectSets->ClearItems();

	// Base resources
	for (int i = 0; i < (int)mvBaseDirs.size(); ++i)
		BuildObjectSetListHelper(mvBaseDirs[i], 0, false);

	// Additional resources
	const tWString& sRoot = mpEditor->GetActiveAdditionalResourcesRoot();

	msIndexedAdditionalResourcesRoot = sRoot;

	if (sRoot.empty())
		return;

	for (int i = 0; i < (int)mvBaseDirs.size(); ++i)
	{
		const tWString sLeaf = cString::ToLowerCaseW(GetLastPathDir(mvBaseDirs[i]));
		tWStringList lstFolders;
		lstFolders.push_back(sRoot);

		while (!lstFolders.empty())
		{
			const tWString sFolder = cString::AddSlashAtEndW(lstFolders.front());
			lstFolders.pop_front();

			tWStringList lstChildren;
			cPlatform::FindFoldersInDir(lstChildren, sFolder, false);

			for (const tWString& sChild : lstChildren)
			{
				if (cString::ToLowerCaseW(sChild) == sLeaf)
				{
					BuildObjectSetListHelper(sFolder + sChild, 0, true);
				}
				else
				{
					lstFolders.push_back(sFolder + sChild);
				}
			}
		}
	}
}

//-------------------------------------------------------------------

void cEditorWindowObjectBrowser::BuildObjectSetListHelper(const tWString& asFolder, int alLevel, bool abAdditional)
{
	tWStringList lstObjectDirs;

	cPlatform::FindFoldersInDir(lstObjectDirs, asFolder, false);

	tWStringListIt it = lstObjectDirs.begin();

	for (tWStringListIt it = lstObjectDirs.begin(); it != lstObjectDirs.end(); ++it)
	{
		tWString sDir = cString::AddSlashAtEndW(asFolder) + *it;
		tWString sItem = abAdditional ? _W("[EX] ") : _W("");
		sItem.append(alLevel, _W('-'));
		sItem += *it;

		mvDirectories.push_back(sDir);
		mpObjectSets->AddItem(sItem);
	}
}

//-------------------------------------------------------------------

void cEditorWindowObjectBrowser::WriteInvalidFileListToFile(tWString& asFolder, tWStringList& alstInvalidFiles)
{
	/*
	if(alstInvalidFiles.empty())
		return;

	tString sInvalidFileList = cString::To8Char(mpEditor->GetMainLookUpDir(eDir_Home)) + mpEditor->GetInvalidFilesListFilename();
	tString sFolder = cString::ReplaceCharTo(cString::To8Char(asFolder), "/", "\\");

	FILE* pFile = fopen(sInvalidFileList.c_str(), "a");
	tWStringListIt it = alstInvalidFiles.begin();

	fprintf(pFile, "Found %d invalid entries in folder %s :\n", alstInvalidFiles.size(), sFolder.c_str());
	for(;it!=alstInvalidFiles.end();++it)
	{
		tWString& sFilename = *it;

		fprintf(pFile, "\t-%s\n", cString::To8Char(sFilename).c_str());
	}
	fprintf(pFile,"\n");

	fclose(pFile);*/
}

//-------------------------------------------------------------------

void cEditorWindowObjectBrowser::BuildObjectList()
{
	//mpCurrentIndex = CreateIndex(mpObjectSets->GetText());
	mpCurrentIndex = CreateIndexFromSelection();
	UpdateObjectList();
}

//-------------------------------------------------------------------

void cEditorWindowObjectBrowser::BuildFilteredObjectList()
{ 
	ClearObjectList();
	tString sSearch = cString::ToLowerCase(cString::To8Char(msSearchText));

	for (int i = 0; i < (int)mvDirectories.size(); ++i)
	{
		iEditorObjectIndex* pIndex = CreateIndexFromPathForSearch(mvDirectories[i]);
		if (!pIndex) continue;

		iEditorObjectIndexDir* pRoot = pIndex->GetRootDir();
		if (!pRoot) continue;

		std::function<void(iEditorObjectIndexDir*)> ScanDir = [&](iEditorObjectIndexDir* pDir)
		{
			const tIndexEntryMap& map_Entries = pDir->GetEntries();
			for (const auto& it : map_Entries)
			{
				iEditorObjectIndexEntryMeshObject* pMesh = static_cast<iEditorObjectIndexEntryMeshObject*>(it.second);
				if (!pMesh) continue;

				//Match string and add to list
				tString sEntryName = cString::ToLowerCase(pMesh->GetEntryName());
				if (sEntryName.find(sSearch) != tString::npos)
				{
					AddEntryToList(pMesh);
				}
			}

			const tIndexDirMap& map_SubDirs = pDir->GetSubDirs();
			for (const auto& it : map_SubDirs)
			{
				ScanDir(it.second);
			}
		};

		ScanDir(pRoot);
	}

	mpObjectSets->SetText(cString::To16Char("Results for: '" + cString::To8Char(msSearchText) + "'"));
	mpObjectSets->GetTextBox()->SetMarkerPos(100);
}
//-------------------------------------------------------------------

void cEditorWindowObjectBrowser::ClearObjectList()
{
	mvCurrentListedEntries.clear();
	mpObjectList->ClearItems();
	UpdateObjectInfo();
	m_mapHeaderIndexToDir.clear();
}

//-------------------------------------------------------------------

void cEditorWindowObjectBrowser::UpdateObjectList()
{
	ClearObjectList();
	if (!mpCurrentIndex) return;
	AddEntriesInDirToList(mpCurrentIndex->GetRootDir(), mvCurrentListedEntries); 
}

//-------------------------------------------------------------------

void cEditorWindowObjectBrowser::UpdateObjectInfo()
{
	cWorld* pWorld = mpEditor->GetEditorWorld()->GetWorld();

	if (mpPreviewEntity)
	{
		pWorld->DestroyMeshEntity(mpPreviewEntity);
		mpPreviewEntity = NULL;
	}

	iEditorObjectIndexEntryMeshObject* pObj = GetSelectedObject();
	
	if (pObj)
	{
		mpPreviewEntity = pObj->CreateTempEntity(pWorld);
	}
}

//-------------------------------------------------------------------

iEditorObjectIndex* cEditorWindowObjectBrowser::CreateIndex(const tWString& asFolder)
{
	///////////////////////////////////////////////////////////
	// First try to return an already created index
	std::map<tWString, iEditorObjectIndex*>::iterator it = mmapObjectIndices.find(asFolder);
    if(it!=mmapObjectIndices.end())
	{
		iEditorObjectIndex* pIndex = it->second;
		// Should the index be refreshed here?
		pIndex->Refresh();
		return pIndex;
	}

	iEditorObjectIndex* pIndex = NULL;
	for(int i=0;i<(int)mvBaseDirs.size();++i)
	{
		tWString sFolder = cString::AddSlashAtEndW(mvBaseDirs[i]) + asFolder;
		if(cPlatform::FolderExists(sFolder)==false)
			continue;

		pIndex = CreateSpecificIndex(mpEditor, sFolder);
		if(pIndex)
		{
			mmapObjectIndices[asFolder] = pIndex;
			pIndex->Create();
			break;
		}
	}

	return pIndex;
}

//-------------------------------------------------------------------

iEditorObjectIndex* cEditorWindowObjectBrowser::CreateIndexFromSelection()
{
	int lSel = mpObjectSets->GetSelectedItem();
	if (lSel < 0 || lSel >= (int)mvDirectories.size())
		return NULL;

	const tWString& sFolder = mvDirectories[lSel];

	std::map<tWString, iEditorObjectIndex*>::iterator it = mmapObjectIndices.find(sFolder);
	if (it != mmapObjectIndices.end())
	{
		it->second->Refresh();
		return it->second;
	}

	if (cPlatform::FolderExists(sFolder) == false)
		return NULL;

	iEditorObjectIndex* pIndex = CreateSpecificIndex(mpEditor, sFolder);
	if (pIndex)
	{
		mmapObjectIndices[sFolder] = pIndex;
		pIndex->Create();
	}
	return pIndex;
}

//-------------------------------------------------------------------

iEditorObjectIndex* cEditorWindowObjectBrowser::CreateIndexFromPath(const tWString& asFolder)
{
	std::map<tWString, iEditorObjectIndex*>::iterator it = mmapObjectIndices.find(asFolder);
	if (it != mmapObjectIndices.end())
	{
		it->second->Refresh();
		return it->second;
	}

	if (cPlatform::FolderExists(asFolder) == false)
		return NULL;

	iEditorObjectIndex* pIndex = CreateSpecificIndex(mpEditor, asFolder);
	if (pIndex)
	{
		mmapObjectIndices[asFolder] = pIndex;
		pIndex->Create();
	}
	return pIndex;
}

//-------------------------------------------------------------------

iEditorObjectIndex* cEditorWindowObjectBrowser::CreateIndexFromPathForSearch(const tWString& asFolder)
{
	std::map<tWString, iEditorObjectIndex*>::iterator it = mmapObjectIndices.find(asFolder);

	if (it != mmapObjectIndices.end())
	{
		return it->second;
	}

	if (!cPlatform::FolderExists(asFolder))
	{
		return NULL;
	}

	iEditorObjectIndex* pIndex = CreateSpecificIndex(mpEditor, asFolder);

	if (!pIndex)
	{
		return NULL;
	}

	mmapObjectIndices[asFolder] = pIndex;

	// Fast path (.enp/.sop only)
	if (!pIndex->LoadCache())
	{
		mpEditor->ShowLoadingWindow(
			_W("Preparing object browser"),
			_W("Scanning objects...\nRendering thumbnails...\nBuilding cache...\n\n")
			_W("This can take a minute.\n\nThis message will close automatically."));

		// Bad or no cache
		pIndex->Create();

		mpEditor->HideLoadingWindow();
	}

	return pIndex;
}

//-------------------------------------------------------------------

void cEditorWindowObjectBrowser::ClearAdditionalResourceIndices()
{
	if (msIndexedAdditionalResourcesRoot.empty())
		return;

	tWString sRoot = cString::ToLowerCaseW(cString::ReplaceCharToW(msIndexedAdditionalResourcesRoot, _W("\\"), _W("/")));

	sRoot = cString::AddSlashAtEndW(sRoot);

	for (auto it = mmapObjectIndices.begin(); it != mmapObjectIndices.end();)
	{
		tWString sPath = cString::ToLowerCaseW(cString::ReplaceCharToW(it->first, _W("\\"), _W("/")));

		if (sPath.compare(0, sRoot.size(), sRoot) == 0)
		{
			hplDelete(it->second);
			it = mmapObjectIndices.erase(it);
		}
		else
		{
			++it;
		}
	}

	msIndexedAdditionalResourcesRoot.clear();
}

//-------------------------------------------------------------------

void cEditorWindowObjectBrowser::AddEntriesInDirToList(iEditorObjectIndexDir* apDir, std::vector<iEditorObjectIndexEntryMeshObject*>& avEntries)
{
	const tIndexEntryMap& mapEntries = apDir->GetEntries();
	tIndexEntryMapConstIt itEntries = mapEntries.begin();
	
	///////////////
	// Entries
	for (; itEntries != mapEntries.end(); ++itEntries)
	{
		iEditorObjectIndexEntry* pEntry = itEntries->second;

		///////////////
		// Text
		iEditorObjectIndexEntryMeshObject* pMesh = static_cast<iEditorObjectIndexEntryMeshObject*>(itEntries->second);

		// Name
		tWString sName = cString::To16Char(pMesh->GetEntryName());
		cWidgetItem* pItem = mpObjectList->AddItem(sName);

		// Info
		cVector3f vBVSize = pMesh->GetBVMax() - pMesh->GetBVMin();
		tWString sSize = _W(" (") +
			cString::ToStringW(vBVSize.x, 1, true) + _W("|") +
			cString::ToStringW(vBVSize.y, 1, true) + _W("|") +
			cString::ToStringW(vBVSize.z, 1, true) + _W(")");
		tWString sTris = cString::ToStringW(pMesh->GetTriangleCount()) + _W(" tris");
		tWString sSubText = _W("[") + sTris/* + sSize*/ + _W("]");
		pItem->SetSubText(sSubText);

		mpObjectList->SetUseToolTipFromItems(true);
		pItem->SetToolTip(cString::GetPathLevelsW(pMesh->GetFileNameFullPath(), 5));

		avEntries.push_back((iEditorObjectIndexEntryMeshObject*)pEntry);

		///////////////
		// Graphic
		cGuiGfxElement* pIcon = NULL;

		if (pMesh)
		{
			tString sThumbName = cString::To8Char(pMesh->GetThumbnailFilename());
			pIcon = mpEditor->GetEngine()->GetGui()->CreateGfxImage(sThumbName, eGuiMaterial_Diffuse);
		}
		if (!pIcon)
		{
			pIcon = mpEditor->GetEngine()->GetGui()->CreateGfxFilledRect(cColor(0, 1), eGuiMaterial_Diffuse);
		}
		pItem->SetIcon(pIcon);
	}

	tIndexDirMap& mapSubDirs = (tIndexDirMap&)apDir->GetSubDirs();
	tIndexDirMapIt itSubDirs = mapSubDirs.begin();

	///////////////
	// Categories/Headers
	for(;itSubDirs!=mapSubDirs.end();++itSubDirs)
	{
		iEditorObjectIndexDir* pSubDir = itSubDirs->second;

		if(mbAddCategoryHeaders && apDir->GetParentDir()==NULL)
		{
			bool bExpandedSubDir = pSubDir->IsExpanded();
			tWString sSubDirName = pSubDir->GetDirName();

			cWidgetItem* pDirHeader = mpObjectList->AddItem((bExpandedSubDir  ?  _W("   - ") :  _W(" + ")) + sSubDirName);

			pDirHeader->SetSelectable(true);
			pDirHeader->SetRowHeightOverride(mpSkin->GetFont(eGuiSkinFont_Default)->mvSize.y);
			avEntries.push_back(NULL);

			int lRow = mpObjectList->GetItemNum() - 1;
			m_mapHeaderIndexToDir[lRow] = pSubDir;
		}
		if (!mbAddCategoryHeaders || pSubDir->IsExpanded())
		{
			AddEntriesInDirToList(pSubDir, avEntries);
		}
	}
}

//-------------------------------------------------------------------

void cEditorWindowObjectBrowser::AddEntryToList(iEditorObjectIndexEntryMeshObject* pMesh)
{
	tWString sName = cString::To16Char(pMesh->GetEntryName());
	cWidgetItem* pItem = mpObjectList->AddItem(sName);

	tWString sTris = cString::ToStringW(pMesh->GetTriangleCount()) + _W(" tris");
	pItem->SetSubText(_W("[") + sTris + _W("]"));

	mvCurrentListedEntries.push_back(pMesh);

	cGuiGfxElement* pIcon = mpEditor->GetEngine()->GetGui()
		->CreateGfxImage(cString::To8Char(pMesh->GetThumbnailFilename()), eGuiMaterial_Diffuse);
	if (!pIcon)
		pIcon = mpEditor->GetEngine()->GetGui()->CreateGfxFilledRect(cColor(0, 1), eGuiMaterial_Diffuse);

	pItem->SetIcon(pIcon);
}

//-------------------------------------------------------------------


