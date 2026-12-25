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

#include "EditorWindowTextureBrowser.h"
#include "EditorWindowFactory.h"
#include "EditorWindowLoaderStatus.h"

#include "EditorThumbnailBuilder.h"

#include <algorithm>


//----------------------------------------------------------------------------------------

cEditorObjectIndexEntryTexture::cEditorObjectIndexEntryTexture(cEditorObjectIndexTextures* apIndex) : iEditorObjectIndexEntry(apIndex->GetRootDir())
{

}

//----------------------------------------------------------------------------------------

bool cEditorObjectIndexEntryTexture::CreateFromFile(const tWString& asFilename)
{
	if(iEditorObjectIndexEntry::CreateFromFile(asFilename)==false)
		return false;
	iEditorObjectIndex* pIndex = mpParentDir->GetIndex();

	tWString sPath = pIndex->GetBaseFolderFullPath();

	// Create list entry for each texture
	cResources* pRes = pIndex->GetEditor()->GetEngine()->GetResources();
	cBitmap* pBmp = NULL;
	tString sFile = GetTextureFileFullPath();

	pBmp = pRes->GetBitmapLoaderHandler()->LoadBitmap(cString::To16Char(sFile),0);
	if(pBmp==NULL)
		return false;

	BuildEntryName(msFileName);

	mvSize = pBmp->GetSize();
	if(mvSize.y==1)
		mType = eEditorTextureResourceType_1D;
	else if(pBmp->GetNumOfImages()==6)
		mType = eEditorTextureResourceType_CubeMap;
	else
		mType = eEditorTextureResourceType_2D;

	hplDelete(pBmp);

	return true;
}

//----------------------------------------------------------------------------------------

bool cEditorObjectIndexEntryTexture::CreateFromXmlElement(cXmlElement* apElement)
{
	if(iEditorObjectIndexEntry::CreateFromXmlElement(apElement)==false)
		return false;

	mType = GetTextureTypeFromTypeString(apElement->GetAttributeString("Type"));
	cVector3f vTemp = apElement->GetAttributeVector3f("Size");
	for(int i=0;i<3;++i)
		mvSize.v[i] = (int)vTemp.v[i];

	return true;
}

//----------------------------------------------------------------------------------------

void cEditorObjectIndexEntryTexture::Save(cXmlElement* apElement)
{
	iEditorObjectIndexEntry::Save(apElement);

	apElement->SetAttributeString("Type", cString::To8Char(GetTextureTypeString()));
	cVector3f vTemp;
	for(int i=0;i<3;++i)
		vTemp.v[i] = (float)mvSize.v[i];
	apElement->SetAttributeVector3f("Size", vTemp);
}

//----------------------------------------------------------------------------------------

tWString cEditorObjectIndexEntryTexture::GetTextureTypeString()
{
	tWString sType;
	switch(mType)
	{
	case eEditorTextureResourceType_1D:
		sType = _W("1D texture");
		break;
	case eEditorTextureResourceType_CubeMap:
		sType = _W("CubeMap");
		break;
	default:
		sType = _W("2D texture");
		break;
	}

	return sType;
}

//----------------------------------------------------------------------------------------

void cEditorObjectIndexEntryTexture::BuildEntryName(tString& asEntryName)
{
	msEntryName = cString::GetFileName(asEntryName);
}

//----------------------------------------------------------------------------------------

void cEditorObjectIndexEntryTexture::BuildThumbnail()
{
	bool bIsUpdated = IsUpdated();
	
	iEditorObjectIndex* pIndex = mpParentDir->GetIndex();
	iEditorBase* pEditor = pIndex->GetEditor();
	cEditorThumbnailBuilder* pTmbBuilder = pEditor->GetThumbnailBuilder();
	cResources* pRes = pEditor->GetEngine()->GetResources();
	////////////////////////////////////////////////////////////////
	// Create thumbnail if it doesn't exist or the object was updated
	tWString sFilename = cString::ReplaceCharToW(cString::To16Char(GetFileName()), _W("/"), _W("_"));
	//tString sFilename = GetTextureFile();
	tWString sFilenameFullPath = cString::To16Char(GetTextureFileFullPath());
	tWString sThumbnailFilename = pTmbBuilder->GetThumbnailNameFromFileW(sFilenameFullPath);

	if(bIsUpdated || cPlatform::FileExists(sThumbnailFilename)==false)
	{
		pEditor->GetThumbnailBuilder()->BuildThumbnailFromImage(sFilenameFullPath, _W(""));

		if(bIsUpdated==false)
			pIndex->SetRefreshThumbnails(true);
	}	
}

//----------------------------------------------------------------------------------------

eEditorTextureResourceType cEditorObjectIndexEntryTexture::GetTextureTypeFromTypeString(const tString& asType)
{
	if(asType=="1D texture")
		return eEditorTextureResourceType_1D;
	if(asType=="CubeMap")
		return eEditorTextureResourceType_CubeMap;

	return eEditorTextureResourceType_2D;
}

//----------------------------------------------------------------------------------------

tString cEditorObjectIndexEntryTexture::GetTextureFile()
{
	tString sFile;
	////////////////////////////////////////////////////////////////////
	// Check if file is a material, and get diffuse source from file
	if(cString::GetFileExt(msFileName)=="mat")
	{
		sFile = GetDiffuseFromMatFile(msFileName);
	}
	else
	{
		sFile = msFileName;
	}

	return sFile;
}

//----------------------------------------------------------------------------------------

tString cEditorObjectIndexEntryTexture::GetTextureFileFullPath()
{
	tString sFile;
	cFileSearcher* pSearcher = mpParentDir->GetIndex()->GetEditor()->GetEngine()->GetResources()->GetFileSearcher();
	////////////////////////////////////////////////////////////////////
	// Check if file is a material, and get diffuse source from file
	if(cString::GetFileExt(msFileName)=="mat")
	{
		tWString sWFile = pSearcher->GetFilePath(cString::GetFileName(GetDiffuseFromMatFile(msFileName)));
		sFile = cString::To8Char(sWFile);
	}
	else
	{
		sFile = cString::To8Char(mpParentDir->GetFullPath()) + msFileName;
	}

	return sFile;
}

//----------------------------------------------------------------------------------------

tString cEditorObjectIndexEntryTexture::GetDiffuseFromMatFile(const tString& asFileName)
{
	tString sTexFile;
	iEditorObjectIndex* pIndex = mpParentDir->GetIndex();
	cResources* pRes = pIndex->GetEditor()->GetEngine()->GetResources();
	cBitmapLoaderHandler* pHandler = pRes->GetBitmapLoaderHandler();
	iXmlDocument* pTempMatDoc = pRes->GetLowLevel()->CreateXmlDocument();
	if(pTempMatDoc->CreateFromFile(pRes->GetFileSearcher()->GetFilePath(msFileName)))
	{
		cXmlElement* pXmlUnits = pTempMatDoc->GetFirstElement("TextureUnits");
		cXmlNodeListIterator itUnits = pXmlUnits->GetChildIterator();
		while(itUnits.HasNext())
		{
			cXmlElement* pUnit = itUnits.Next()->ToElement();
			sTexFile = pUnit->GetAttributeString("File");
			if(cString::GetFileExt(sTexFile)=="")
			{
				tStringVec* pvSupportedExts = pHandler->GetSupportedTypes();
				for(int i=0; i<(int)pvSupportedExts->size(); ++i)
				{
					tString sFileExt = cString::SetFileExt(sTexFile, (*pvSupportedExts)[i]);
					if(pRes->GetFileSearcher()->GetFilePath(sFileExt)!=_W(""))
					{
						sTexFile = sFileExt;
					}
				}
			}
			break;
		}
	}
	pRes->DestroyXmlDocument(pTempMatDoc);

	return sTexFile;
}

//----------------------------------------------------------------------------------------

cEditorObjectIndexDirTextures::cEditorObjectIndexDirTextures(cEditorObjectIndexTextures* apIndex) : iEditorObjectIndexDir(apIndex, NULL)
{
}

//----------------------------------------------------------------------------------------

iEditorObjectIndexEntry* cEditorObjectIndexDirTextures::CreateEntry()
{
	return hplNew(cEditorObjectIndexEntryTexture,((cEditorObjectIndexTextures*)mpIndex));
}

//----------------------------------------------------------------------------------------

cEditorObjectIndexTextures::cEditorObjectIndexTextures(iEditorBase* apEditor, const tWString& asBaseDir) : iEditorObjectIndex(apEditor, 
																															  asBaseDir, 
																															  _W("tls"), 
																															  "Textures", 
																															  "Texture",
																															  false)
{
	cBitmapLoaderHandler* pHandler = mpEditor->GetEngine()->GetResources()->GetBitmapLoaderHandler();
	tStringVec* pFilters = pHandler->GetSupportedTypes();
	tWString sWildcard = _W("*.");
	for(int i=0;i<(int)pFilters->size();++i)
		AddFileFilter(sWildcard + cString::To16Char((*pFilters)[i]));

	AddFileFilter(_W("*.mat"));
}


//----------------------------------------------------------------------------------------

iEditorObjectIndexDir* cEditorObjectIndexTextures::CreateDir(iEditorObjectIndexDir* apParent)
{
	return hplNew(cEditorObjectIndexDirTextures,(this));
}

//----------------------------------------------------------------------------------------

//----------------------------------------------------------------------------------------

//----------------------------------------------------------------------------------------
//----------------------------------------------------------------------------------------
//----------------------------------------------------------------------------------------

cTextureBrowserIcon::cTextureBrowserIcon(cEditorWindowTextureBrowser* apBrowser,iWidget* apWidget, 
										 cEditorObjectIndexEntryTexture* apEntry)
{
	iEditorBase* pEditor = apBrowser->GetEditor();
	cResources* pRes = pEditor->GetEngine()->GetResources();
	cGraphics* pGfx = pEditor->GetEngine()->GetGraphics();

	mpBrowser = apBrowser;
	mpEntry = apEntry;
	mpSet = mpBrowser->GetEditor()->GetSet();
	
	const float fPadding = mpBrowser->GetEditor()->GetUserInterfacePadding();
	const float fUIScale = mpBrowser->GetEditor()->GetUserInterfaceScale();
	const float fFontY = mpSet->GetSkin()->GetFont(eGuiSkinFont_Default)->mvSize.y;

	int lWidth = mpEntry->GetTextureSize().x;
	int lHeight = mpEntry->GetTextureSize().y;

	const float fImagePreviewSize = 128 * fUIScale;

	///////////////////////////
	// Background
	cVector2f vSize;
	vSize.x = fImagePreviewSize + (fPadding*2);
	vSize.y = fImagePreviewSize + (fPadding*2) + (fFontY * 3) + fPadding;

    mpIconBG = mpSet->CreateWidgetFrame(cVector3f(fPadding, fPadding,40), vSize, false, apWidget);
	mpIconBG->SetClipActive(false);
	mpIconBG->AddCallback(eGuiMessage_MouseUp, this, kGuiCallback(Frame_OnMouseUp));
	mpIconBG->AddCallback(eGuiMessage_MouseDoubleClick, this, kGuiCallback(Frame_OnDoubleClick));
	mpIconBG->SetBackgroundZ(0);
	mpIconBG->SetBackGroundColor(cColor(1,1));
	
	///////////////////////////
	// File name label
	float fFrameMiddle = mpIconBG->GetSize().x*0.5f;
	cVector3f vPos = cVector3f(fFrameMiddle, fPadding + fImagePreviewSize, 0.1f);
	mpLabelName = mpSet->CreateWidgetLabel(vPos, -1, _W(""), mpIconBG);
	mpLabelName->SetTextAlign(eFontAlign_Center);

	tWString sFullFilename = cString::To16Char(mpEntry->GetEntryName());
	tWString sFilename = cString::RemoveSlashAtEndW(cString::GetPathLevelsW(sFullFilename, 1));
	tWString sShortenedFilename = sFilename;

	const float fMaxNameWidth = mpIconBG->GetSize().x - (fPadding * 2.0f);
	cGuiSkinFont* pFont = mpSet->GetSkin()->GetFont(eGuiSkinFont_Default);

	for (size_t i = 0; i < sFilename.length(); i += 5)
	{
		if (i == 0)
		{
			sShortenedFilename = sFilename;
		}
		else
		{
			const int lStart = (int)i;
			const int lCount = (int)(sFilename.length() - i);

			sShortenedFilename = _W("...") + cString::SubW(sFilename, lStart, lCount);
		}

		float fNameWidth = pFont->mpFont->GetLength(pFont->mvSize, sShortenedFilename.c_str());

		if (fNameWidth <= fMaxNameWidth)
			break;
	}

	mpLabelName->SetText(sShortenedFilename);
	vPos.y += mpLabelName->GetSize().y;

	//////////////////////////
	// Size label
	mpLabelSize = mpSet->CreateWidgetLabel(vPos, -1, _W(""), mpIconBG);
	mpLabelSize->SetTextAlign(eFontAlign_Center);
	mpLabelSize->SetText(cString::ToStringW(lWidth) + _W("x") + cString::ToStringW(lHeight));
	vPos.y += mpLabelSize->GetSize().y;

	/////////////////////////
	// Type label
	mpLabelType = mpSet->CreateWidgetLabel(vPos, -1, _W(""), mpIconBG);
	mpLabelType->SetTextAlign(eFontAlign_Center);
	tWString sLabel = mpEntry->GetTextureTypeString();
	mpLabelType->SetText(sLabel);
	vPos.y += mpLabelType->GetSize().y+fPadding;

	vSize = mpIconBG->GetSize();
	vSize.y = vPos.y;
	mpIconBG->SetSize(vSize);

	//////////////////////////////////////////
	// Texture image

	int lPreviewWidth = lWidth;
	int lPreviewHeight = lHeight;

	// Stretch 1D textures
	if (lPreviewWidth == 1)
		lPreviewWidth = (int)fImagePreviewSize;

	if (lPreviewHeight == 1)
		lPreviewHeight = (int)fImagePreviewSize;

	const float fLargestSide = (float)cMath::Max(lPreviewWidth, lPreviewHeight);
	float fScale = 1.0f;

	// All previews fill the ideal size
	if (fLargestSide > 0.0f)
		fScale = fImagePreviewSize / fLargestSide;

	vPos.x = (fImagePreviewSize - (lPreviewWidth * fScale)) * 0.5f;
	vPos.x += fPadding;
	vPos.y = (fImagePreviewSize - (lPreviewHeight * fScale)) * 0.5f;
	vPos.y += fPadding;
	vPos.z = 0.1f;

	vSize.x = lPreviewWidth * fScale;
	vSize.y = lPreviewHeight * fScale;

	mpTexture = mpSet->CreateWidgetImage("", vPos, vSize, eGuiMaterial_Diffuse, false, mpIconBG);

	cEditorThumbnailBuilder* pThbBuilder = pEditor->GetThumbnailBuilder();
	tWString sThumbFile = pThbBuilder->GetThumbnailNameFromFileW(cString::To16Char(apEntry->GetTextureFileFullPath()));
	iTexture* pTex = pGfx->CreateTexture("", eTextureType_2D, eTextureUsage_Normal);
	cBitmap* pBmp = pRes->GetBitmapLoaderHandler()->LoadBitmap(sThumbFile, 0);

	if(pTex && pBmp && pTex->CreateFromBitmap(pBmp))
	{
		cGuiGfxElement* pGfxElem = mpSet->GetGui()->CreateGfxTexture(pTex, false, eGuiMaterial_Diffuse);
		mpTexture->SetImage(pGfxElem);
	}

	hplDelete(pBmp);

	mpTexture->AddCallback(eGuiMessage_MouseUp, this, kGuiCallback(Frame_OnMouseUp));
	mpTexture->AddCallback(eGuiMessage_MouseDoubleClick, this, kGuiCallback(Frame_OnDoubleClick));

	mpTexture->SetToolTipEnabled(true);
	mpTexture->SetToolTip(sFullFilename);
	mpLabelName->SetToolTipEnabled(true);
	mpLabelName->SetToolTip(sFullFilename);
	mpIconBG->SetToolTipEnabled(true);
	mpIconBG->SetToolTip(sFullFilename);
}

//----------------------------------------------------------------------------------------

cTextureBrowserIcon::~cTextureBrowserIcon()
{
	if(mpSet->IsDestroyingSet()==false)
	{
		if(mpIconBG) mpSet->DestroyWidget(mpIconBG);
		if(mpLabelName) mpSet->DestroyWidget(mpLabelName);
		if(mpLabelSize) mpSet->DestroyWidget(mpLabelSize);
		if(mpLabelType) mpSet->DestroyWidget(mpLabelType);
		if(mpTexture && mpTexture->GetImage())
		{
			mpBrowser->GetEditor()->GetEngine()->GetGraphics()->DestroyTexture(mpTexture->GetImage()->GetTexture(0));
			mpSet->DestroyWidget(mpTexture);
		}

	}
}

//----------------------------------------------------------------------------------------

void cTextureBrowserIcon::SetPosition(const cVector3f& avPos)
{
	mvPos = avPos;
	if(mpIconBG)
		mpIconBG->SetPosition(avPos);
}

//----------------------------------------------------------------------------------------

void cTextureBrowserIcon::SetSliderPosition(const cVector3f& avPos)
{
	if(mpIconBG)
		mpIconBG->SetPosition(mvPos - avPos);
}

//----------------------------------------------------------------------------------------

void cTextureBrowserIcon::SetSelected(bool abX)
{
	mpIconBG->SetDrawBackground(abX);
}

//----------------------------------------------------------------------------------------

bool cTextureBrowserIcon::Frame_OnMouseUp(iWidget* apWidget, const cGuiMessageData& aData)
{
	if(aData.mlVal==1)
		mpBrowser->SetSelectedIcon(this);

	return true;
}
kGuiCallbackDeclaredFuncEnd(cTextureBrowserIcon,Frame_OnMouseUp);

//----------------------------------------------------------------------------------------

bool cTextureBrowserIcon::Frame_OnDoubleClick(iWidget* apWidget, const cGuiMessageData& aData)
{
	if(aData.mlVal==1)
	{
		mpBrowser->Close(true);
	}
	return true;
}
kGuiCallbackDeclaredFuncEnd(cTextureBrowserIcon,Frame_OnDoubleClick);

//----------------------------------------------------------------------------------------
//----------------------------------------------------------------------------------------
///////////////////////////////////////////////////////////////////////////////
// TEXTURE BROWSER
///////////////////////////////////////////////////////////////////////////////
//----------------------------------------------------------------------------------------
//----------------------------------------------------------------------------------------

///////////////////////////////////////////////////////////////////////////////
// CONSTRUCTORS
///////////////////////////////////////////////////////////////////////////////

//----------------------------------------------------------------------------------------

//----------------------------------------------------------------------------------------

cEditorWindowTextureBrowser::cEditorWindowTextureBrowser(iEditorBase* apEditor, 
														 eEditorTextureResourceType aType,
														 const tWString& asStartDir, 
														 tWString& asTextureFilename, 
														 void* apCallbackObject, tGuiCallbackFunc apCallback,
														 const tWStringList& alstFilters) 
	
														: iEditorWindowPopUp(apEditor, "Texture Browser",true,true,true, cVector2f(800,550)),
														iFileBrowser(asTextureFilename.empty() ? asStartDir : (cPlatform::FolderExists(asTextureFilename) ? asTextureFilename: cString::GetFilePathW(asTextureFilename))),
														msTextureFilename(asTextureFilename)
{
	mpSelectedIcon = NULL;
	mpEditor = apEditor;
	mType = aType;

	mpCallbackObject = apCallbackObject;
	mpCallback = apCallback;
	mlstFilters = alstFilters;
}

//----------------------------------------------------------------------------------------

cEditorWindowTextureBrowser::~cEditorWindowTextureBrowser()
{
	STLDeleteAll(mvIcons);
	STLMapDeleteAll(mmapTextureIndices);
}

//----------------------------------------------------------------------------------------

///////////////////////////////////////////////////////////////////////////////
// PUBLIC METHODS
///////////////////////////////////////////////////////////////////////////////

//----------------------------------------------------------------------------------------

void cEditorWindowTextureBrowser::SetSelectedIcon(cTextureBrowserIcon* apIcon)
{
	if(mpSelectedIcon!=apIcon)
	{
		tWString sFile;

		if(mpSelectedIcon)
			mpSelectedIcon->SetSelected(false);
		mpSelectedIcon = apIcon;
		if(mpSelectedIcon)
		{
			sFile = mpSelectedIcon->GetEntry()->GetFileNameFullPath();

			mpSelectedIcon->SetSelected(true);
		}
		else
		{
			sFile = _W("");
		}

		msTextureFilename = sFile;
		mpLabelTextureFilename->SetText(cString::GetFileNameW(sFile));		
	}
}

//----------------------------------------------------------------------------------------

////////////////////////////////////////////////////////////////////////////////////
// PROTECTED METHODS
////////////////////////////////////////////////////////////////////////////////////

//----------------------------------------------------------------------------------------

bool cEditorWindowTextureBrowser::Button_OnPressed(iWidget* apWidget, const cGuiMessageData& aData)
{
	bool bReturnFile = (apWidget==mvButtons[0]);

	Close(bReturnFile);

	return true;
}
kGuiCallbackDeclaredFuncEnd(cEditorWindowTextureBrowser,Button_OnPressed);

//----------------------------------------------------------------------------------------

bool cEditorWindowTextureBrowser::DirList_OnSelectionChange(iWidget* apWidget, const cGuiMessageData& aData)
{
	return true;
}
kGuiCallbackDeclaredFuncEnd(cEditorWindowTextureBrowser,DirList_OnSelectionChange);

//----------------------------------------------------------------------------------------

bool cEditorWindowTextureBrowser::Frame_OnClick(iWidget* apWidget, const cGuiMessageData& aData)
{
	if(aData.mlVal & eGuiMouseButton_Left)
		SetSelectedIcon(NULL);

	return true;
}
kGuiCallbackDeclaredFuncEnd(cEditorWindowTextureBrowser,Frame_OnClick);

//----------------------------------------------------------------------------------------

void cEditorWindowTextureBrowser::OnInitLayout()
{
	const float fScale = mpEditor->GetUserInterfaceScale();
	const float fPadding = mpEditor->GetUserInterfacePadding();
	const float fStartY = 35.0f * fScale;
	iEditorWindowPopUp::OnInitLayout();

	//////////////////////////////////////////////////////
	
	cVector2f vWinSize = cVector2f(800, 550);
	vWinSize.x *= fScale;
	vWinSize.y *= fScale;
	
	mpWindow->SetText(_W("Texture Browser"));
	mpWindow->SetSize(vWinSize);

	cVector3f vPos = cVector3f(fPadding, fStartY, 10);

	float fInputWidth = 200 * fScale;

	cWidgetGroup* pDirGroup = mpSet->CreateWidgetGroup(vPos, -1, _W("Directories"), mpWindow);
	vPos.x = fPadding;
	vPos.y = fPadding;

	mpComboBoxCurrentDirectory = mpSet->CreateWidgetComboBox(vPos, fInputWidth, _W(""), pDirGroup);
	mpComboBoxCurrentDirectory->AddCallback(eGuiMessage_SelectionChange, this, kGuiCallback(CurrentDirectory_OnSelectionChange));
	vPos.y += mpComboBoxCurrentDirectory->GetSize().y + fPadding;
	
	cVector2f vSize;
	vSize.x = mpComboBoxCurrentDirectory->GetSize().x + (fPadding*2);
	vSize.y = vWinSize.y - (pDirGroup->GetLocalPosition().y + fPadding);
	pDirGroup->SetSize(vSize);

	vSize.x = mpComboBoxCurrentDirectory->GetSize().x;
	vSize.y = pDirGroup->GetSize().y - (mpComboBoxCurrentDirectory->GetLocalPosition().y + mpComboBoxCurrentDirectory->GetSize().y + (fPadding*2));

	mpListDirectories = mpSet->CreateWidgetListBox(vPos, vSize, pDirGroup);
	mpListDirectories->AddCallback(eGuiMessage_SelectionDoubleClick, this, kGuiCallback(DirectoryList_OnSelectionDblClick));

	vPos.x = pDirGroup->GetLocalPosition().x + pDirGroup->GetSize().x + fPadding;
	vPos.y = pDirGroup->GetLocalPosition().y;
	vSize.x = ((((128.0f+20.0f) * 3.0f) + (10.0f * 4.0f)) * fScale)+mpSkin->GetAttribute(eGuiSkinAttribute_FrameSliderWidth).x;

	mpFrameTextures = mpSet->CreateWidgetFrame(vPos, vSize, true, mpWindow, false, true);
	mpFrameTextures->SetBackgroundZ(0);

	vWinSize = mpWindow->GetSize();
	vWinSize.x = mpFrameTextures->GetLocalPosition().x + mpFrameTextures->GetSize().x + fPadding;
	mpWindow->SetSize(vWinSize);

	cColor frameCol = mpFrameTextures->GetBackGroundColor();
	frameCol.r *= 0.5f; frameCol.g *= 0.5f;	frameCol.b *= 0.5f;
	mpFrameTextures->SetBackGroundColor(frameCol);
	mpFrameTextures->SetDrawBackground(true);
	mpFrameTextures->AddCallback(eGuiMessage_MouseUp,this,kGuiCallback(Frame_OnClick));

	
	vPos.y = mpFrameTextures->GetLocalPosition().y + mpFrameTextures->GetSize().y + fPadding;
	vPos.x = pDirGroup->GetLocalPosition().x + pDirGroup->GetSize().x + fPadding;

	vSize.y = vWinSize.y - (mpFrameTextures->GetSize().y + mpFrameTextures->GetLocalPosition().y + (fPadding*2));
	vSize.x = vWinSize.x - (pDirGroup->GetLocalPosition().x + pDirGroup->GetSize().x + (fPadding*2));

	cWidgetGroup* pLowerGroup = mpSet->CreateWidgetGroup(vPos, vSize, _W(""), mpWindow);
	
	fInputWidth = 65.0f * fScale;
	const tWStringVec vButtonText = { _W("OK"), _W("Cancel") };

	vPos.y = fPadding;
	vPos.x = pLowerGroup->GetSize().x - (fPadding + fInputWidth + fPadding + fInputWidth);
	for(int i=0;i<2;++i)
	{
		mvButtons[i] = mpSet->CreateWidgetButton(vPos, cVector2f(fInputWidth, mpComboBoxCurrentDirectory->GetSize().y), _W(""), pLowerGroup);
		mvButtons[i]->AddCallback(eGuiMessage_ButtonPressed, this, kGuiCallback(Button_OnPressed));
		mvButtons[i]->SetText(vButtonText[i]);

		vPos.x += fInputWidth + fPadding;
	}

	vPos.x = fPadding;
	fInputWidth = pLowerGroup->GetSize().x - (vPos.x + (fPadding*3) + (fInputWidth * 2));
	mpLabelTextureFilename = mpSet->CreateWidgetTextBox(vPos, fInputWidth, _W(""), pLowerGroup);
}

//----------------------------------------------------------------------------------------

void cEditorWindowTextureBrowser::PopulateDirList()
{
	mpListDirectories->ClearItems();

	tWString sCurrentPath = GetCurrentFullPath();
	if(sCurrentPath==_W(""))
	{
		tWString sCurrentFullPath = GetCurrentFullPath();
		///////////////////////////////////////
		// If we are at the root, set up special folders
		if(sCurrentFullPath==_W(""))
		{
			for(int i=0;i<(int)mvSystemRootFolders.size();++i)
				mpListDirectories->AddItem(mvSystemRootFolders[i]);
		}
		return;
	}

	tWStringList lstDirectories;
	cPlatform::FindFoldersInDir(lstDirectories, sCurrentPath, false, true);

	tWStringListIt it = lstDirectories.begin();
	for(;it!=lstDirectories.end();++it)
	{
		tWString sDirName = *it;

		mpListDirectories->AddItem(sDirName);
	}
}

//----------------------------------------------------------------------------------------

void cEditorWindowTextureBrowser::PopulateTextureList()
{
	const float fPadding = mpEditor->GetUserInterfacePadding();
	const float fScale = mpEditor->GetUserInterfaceScale();

	iEditorObjectIndex* pIndex = CreateIndex(GetCurrentFullPath());

	tWString sThumbnailsDir = mpEditor->GetThumbnailDir();
	iXmlDocument *pDoc = mpEditor->GetEngine()->GetResources()->GetLowLevel()->CreateXmlDocument();

	//////////////////////////////////////////
	// Clear current icons and selection
	STLDeleteAll(mvIcons);
	mpSelectedIcon = NULL;
    
	//////////////////////////////
	// Check if index exists

	cVector3f vPos = cVector3f(fPadding,fPadding,0.1f);
	cVector2f vSelectedIconPos = 0;
	const tIndexEntryMap& mapEntries = pIndex->GetRootDir()->GetEntries();
	tIndexEntryMapConstIt itEntries = mapEntries.begin();
	for(;itEntries!=mapEntries.end();++itEntries)
	{
		cEditorObjectIndexEntryTexture* pEntry = (cEditorObjectIndexEntryTexture*)itEntries->second;
		if(mType!=eEditorTextureResourceType_LastEnum && pEntry->GetTextureType()!=mType)
			continue;
		bool bValid = false;
		if(mlstFilters.empty())
			bValid = true;
		else
		{
			tWStringListIt itFilters = mlstFilters.begin();
			for(;itFilters!=mlstFilters.end();++itFilters)
			{
				if(cString::ToLowerCaseW(cString::GetFileExtW(cString::To16Char(pEntry->GetFileName()))) == *itFilters)
				{
					bValid = true;
					break;
				}
			}
		}

		if(bValid==false)
			continue;

		cTextureBrowserIcon* pIcon = hplNew(cTextureBrowserIcon,(this, mpFrameTextures, (cEditorObjectIndexEntryTexture*)pEntry));
		pIcon->SetPosition(vPos);
		mvIcons.push_back(pIcon);
		if(pIcon->GetEntry()->GetFileNameFullPath()==msTextureFilename)
		{
			vSelectedIconPos = cVector2f(vPos.x,vPos.y);
			SetSelectedIcon(pIcon);
		}

		const cVector2f vEntrySize = pIcon->GetIconBGFrame()->GetSize();

		const float fStepX = vEntrySize.x + fPadding;
		const float fStepY = vEntrySize.y + fPadding;

		vPos.x += fStepX;

		if ((vPos.x + vEntrySize.x + fPadding) > mpFrameTextures->GetSize().x)
		{
			vPos.x = fPadding;
			vPos.y += fStepY;
		}
	}

	mpFrameTextures->ScrollToPosition(vSelectedIconPos);
}

//----------------------------------------------------------------------------------------


//----------------------------------------------------------------------------------------

bool cEditorWindowTextureBrowser::CurrentDirectory_OnSelectionChange(iWidget* apWidget, const cGuiMessageData& aData)
{
	int lNumItems = mpComboBoxCurrentDirectory->GetItemNum();
	int lSelection = mpComboBoxCurrentDirectory->GetSelectedItem();

	tWString sDir;
	
	////////////////////////////////////////
	// If selection is not last item, remove items from selection onwards, then navigate to selection
	if(lSelection != lNumItems-1)
	{
		sDir = mpComboBoxCurrentDirectory->GetItemText(lSelection);

		for(int i=lSelection-1;i<lNumItems-1; ++i)
		{
			mvCurrentDirFullPath.pop_back();
		}

		NavigateTo(sDir);
	}
	
	return true;
}
kGuiCallbackDeclaredFuncEnd(cEditorWindowTextureBrowser, CurrentDirectory_OnSelectionChange);

//----------------------------------------------------------------------------------------

bool cEditorWindowTextureBrowser::DirectoryList_OnSelectionDblClick(iWidget* apWidget, const cGuiMessageData& aData)
{
	/////////////////////////////////////
	// Get path item which got the double click
	tWString sPath = mpListDirectories->GetItemText(mpListDirectories->GetSelectedItem());

	// Try to navigate to path (if folder)
	NavigateTo(sPath);

	UpdateCurrentDirectory();

	return true;
}
kGuiCallbackDeclaredFuncEnd(cEditorWindowTextureBrowser, DirectoryList_OnSelectionDblClick);

//----------------------------------------------------------------------------------------

//----------------------------------------------------------------------------------------

void cEditorWindowTextureBrowser::UpdateCurrentDirectory()
{
	mpComboBoxCurrentDirectory->ClearItems();
	mpComboBoxCurrentDirectory->AddItem(_W("<System Root>"));
	for(int i=0;i<(int)mvCurrentDirFullPath.size();++i)
	{
		mpComboBoxCurrentDirectory->AddItem(mvCurrentDirFullPath[i]);
	}
	mpComboBoxCurrentDirectory->SetSelectedItem(mpComboBoxCurrentDirectory->GetItemNum()-1);

	PopulateDirList();
}

//----------------------------------------------------------------------------------------


//----------------------------------------------------------------------------------------

void cEditorWindowTextureBrowser::OnNavigate()
{
	UpdateCurrentDirectory();
	// and repopulate the file list
	PopulateTextureList();
}

//----------------------------------------------------------------------------------------

void cEditorWindowTextureBrowser::OnSetActive(bool abX)
{
	iEditorWindowPopUp::OnSetActive(abX);

	if(abX)
	{
		InitBrowser();
	}
}

//----------------------------------------------------------------------------------------

void cEditorWindowTextureBrowser::Close(bool abReturnFile)
{
	int lIntMessageData = (int)(abReturnFile);
	if(mpCallback && mpCallbackObject)
		mpCallback(mpCallbackObject, NULL, cGuiMessageData(lIntMessageData));

	SetActive(false);
}

//----------------------------------------------------------------------------------------

iEditorObjectIndex* cEditorWindowTextureBrowser::CreateIndex(const tWString& asFolder)
{
	std::map<tWString, iEditorObjectIndex*>::iterator it = mmapTextureIndices.find(asFolder);
	if(it!=mmapTextureIndices.end())
	{
		iEditorObjectIndex* pIndex = it->second;
		pIndex->Refresh();
		return pIndex;
	}

    // TODO : look up in different object dirs
	/*for(int i=0;i<(int)mvLookupDirs.size(); ++i)
	{

	}*/
	// If folder does not exist, return NULL


	iEditorObjectIndex* pIndex = hplNew(cEditorObjectIndexTextures,(mpEditor, asFolder));
	if(pIndex)
	{
		mmapTextureIndices[asFolder] = pIndex;
		pIndex->Create();
	}

	return pIndex;
}

//----------------------------------------------------------------------------------------


