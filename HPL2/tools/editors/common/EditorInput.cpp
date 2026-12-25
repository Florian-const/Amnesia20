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

#include "EditorInput.h"
#include "EditorWindow.h"
#include "EditorHelper.h"

cVector2f iEditorInput::mvFontSize = cVector2f(12);

//--------------------------------------------------------

iEditorInput::iEditorInput(iEditorWindow* apWindow, 
						   const cVector3f& avPos, 
						   const tWString& asLabel,
						   const tString& asName, eEditorInputType aType,
						   iWidget* apParent,
						   eEditorInputLayoutStyle aStyle)
{
	mpWindow = apWindow;
	mpSet = apWindow->GetSet();

	mvFontSize = mpSet->GetSkin()->GetFont(eGuiSkinFont_Default)->mvSize;
		
	mLayoutStyle = aStyle;

	if(apParent==NULL)
		apParent = apWindow->GetBGFrame();
	
	mpHandle = mpSet->CreateWidgetDummy(avPos, apParent, asName);
	mpHandle->SetUserData(this);

	mfTabWidth = 0;

	mpUserData = NULL;

	mType = aType;
}

//--------------------------------------------------------

iEditorInput::~iEditorInput()
{
}

//--------------------------------------------------------

void iEditorInput::SetPosition(const cVector3f& avPos)
{
	mpHandle->SetPosition(avPos);
}

//--------------------------------------------------------

void iEditorInput::SetValue(const tWString& asX, bool abGenerateCallback, bool abCopyToInput)
{
	mpHandle->SetText(asX);

	if(abCopyToInput)
		CopyValueToInput();

	if(abGenerateCallback)
		mpHandle->ProcessMessage(eGuiMessage_TextBoxEnter, cGuiMessageData());
}

//--------------------------------------------------------

void iEditorInput::AddCallback(eEditorInputCallback aCallback, void* apCallbackObject, tGuiCallbackFunc apCallback)
{
	eGuiMessage msg;
	switch(aCallback)
	{
	case eEditorInputCallback_ValueEnter:
		msg = eGuiMessage_TextBoxEnter;
		break;
	case eEditorInputCallback_ValueChange:
		msg = eGuiMessage_TextChange;
		break;
	case eEditorInputCallback_Browse:
		msg = eGuiMessage_ButtonPressed;
		break;
	default:
		return;
	}

	mpHandle->AddCallback(msg, apCallbackObject, apCallback);
}

//--------------------------------------------------------

void iEditorInput::UpdateSize()
{
}

//--------------------------------------------------------

bool iEditorInput::ValueEnter(iWidget* apWidget, const cGuiMessageData& aData)
{
	UpdateValue();
	return mpHandle->ProcessMessage(eGuiMessage_TextBoxEnter, cGuiMessageData());
}
kGuiCallbackDeclaredFuncEnd(iEditorInput, ValueEnter);

//--------------------------------------------------------

iEditorInputLabeled::iEditorInputLabeled(iEditorWindow* apWindow,
										 const cVector3f& avPos,
										 const tWString& asLabel,
										 const tString& asName, eEditorInputType aType,
										 iWidget* apParent,
										 eEditorInputLayoutStyle aStyle) : iEditorInput(apWindow,avPos,asLabel,asName,aType,apParent,aStyle)
{
	mpL = mpSet->CreateWidgetLabel(0,-1,asLabel, mpHandle);
	mpL->SetAutogenerateSize(true);
	mpL->SetDefaultFontSize(mvFontSize);
}

//--------------------------------------------------------

iEditorInputLabeled::~iEditorInputLabeled()
{
}

//--------------------------------------------------------

void iEditorInputLabeled::SetEnabled(bool abX)
{
	if (iWidget* pWidget = GetInputWidget())
		pWidget->SetEnabled(abX);
	
	if(mpL)
		mpL->SetEnabled(abX);
}

//--------------------------------------------------------

void iEditorInputLabeled::SetLabel(const tWString& asLabel)
{
	mpL->SetText(asLabel);
	UpdateLayout();
}

//--------------------------------------------------------

//--------------------------------------------------------
//--------------------------------------------------------

cEditorInputBool::cEditorInputBool(iEditorWindow* apWindow,
								   const cVector3f& avPos,
								   const tWString& asLabel,
								   const tString& asName,
								   iWidget* apParent) : iEditorInput(apWindow,avPos, asLabel, asName, eEditorInputType_Bool, apParent)
{
	mpChB = mpSet->CreateWidgetCheckBox(0, 0, _W(""), mpHandle, asName);
	mpChB->AddCallback(eGuiMessage_CheckChange, (iEditorInput*)this, kGuiCallback(ValueEnter));
	mpChB->SetDefaultFontSize(mvFontSize);
	mpChB->SetText(asLabel);
}

//--------------------------------------------------------

cEditorInputBool::~cEditorInputBool()
{
}

//--------------------------------------------------------

void cEditorInputBool::SetEnabled(bool abX)
{
	if (mpChB)
		mpChB->SetEnabled(abX);
}

//--------------------------------------------------------

void cEditorInputBool::SetLabel(const tWString& asLabel)
{
	mpChB->SetText(asLabel);
	UpdateLayout();
}

//--------------------------------------------------------

void cEditorInputBool::UpdateValue()
{
	SetValue(mpChB->IsChecked(),false,false);
}

//--------------------------------------------------------

void cEditorInputBool::CopyValueToInput()
{
	bool bChecked = GetValue();
	mpChB->SetChecked(bChecked,false);
}

//--------------------------------------------------------

void cEditorInputBool::SetValue(bool abX, bool abGenerateCallback, bool abCopyToInput)
{
	tWString sValue = abX?_W("true"):_W("false");
	iEditorInput::SetValue(sValue, abGenerateCallback, abCopyToInput);
}

//--------------------------------------------------------

bool cEditorInputBool::GetValue()
{
	bool bChecked = cString::ToBool(cString::To8Char(iEditorInput::GetValue()).c_str(),0);
	return bChecked;
}

//--------------------------------------------------------

cEditorInputText::cEditorInputText(iEditorWindow* apWindow,
								   const cVector3f& avPos, 
								   const tWString& asLabel,
								   const tString& asName,
								   float afTextBoxWidth,
								   int alAmount,
								   bool abNumeric, 
                                   float afNumericAdd, eEditorInputType aType,
								   iWidget* apParent,
								   const tWStringList& alstInputLabels) : iEditorInputLabeled(apWindow, avPos, asLabel, asName, aType, apParent)
{
	mpCopyButton = NULL;
	mbCopyButtonEnabled = false;
	msCopyText = _W("");

	tWStringList::const_iterator itLabels = alstInputLabels.begin();
	for(int i=0;i<alAmount;++i)
	{
		// Setup Label
		tWString sLabel;
		if (itLabels != alstInputLabels.end()) {
			sLabel = *itLabels++;
		}
		cWidgetLabel* pL = mpSet->CreateWidgetLabel(0,0,sLabel, mpHandle);
		mvL.push_back(pL);
		pL->SetSize(cVector2f(pL->GetDefaultFontType()->GetLength(mvFontSize, sLabel.c_str()), mvFontSize.y));
		pL->SetDefaultFontSize(mvFontSize);

		// Setup TextBox control
		cWidgetTextBox* pTB = mpSet->CreateWidgetTextBox(0,
														 cVector2f(afTextBoxWidth,25),
														 _W(""), 
														 mpHandle, 
														 abNumeric?eWidgetTextBoxInputType_Numeric:eWidgetTextBoxInputType_Normal, 
														 afNumericAdd,
														 afNumericAdd!=0);

		mfTextBoxWidth = afTextBoxWidth;

		mvTB.push_back(pTB);
		pTB->SetDefaultFontSize(mvFontSize);
		pTB->AddCallback(eGuiMessage_TextBoxEnter, (iEditorInput*)this, kGuiCallback(TBIdCheckerCallback));
		pTB->AddCallback(eGuiMessage_TextBoxEnter, (iEditorInput*)this, kGuiCallback(ValueEnter));
		mpSet->AddToTabOrder(pTB);
	}
	mlCallbackTBId = -1;
	/////////////////////////////
	// Default decimals to 3
	mlDecimals = -1;
	SetDecimals(3);
}

//--------------------------------------------------------

cEditorInputText::~cEditorInputText()
{
}

//--------------------------------------------------------

void cEditorInputText::SetEnabled(bool abX)
{
	for (int i = 0; i < (int)mvTB.size(); ++i)
	{
		if (cWidgetTextBox* pTb = mvTB[i])
			pTb->SetEnabled(abX);
	}
	for (int i = 0; i < (int)mvL.size(); ++i)
	{
		if (cWidgetLabel* pL = mvL[i])
			pL->SetEnabled(abX);
	}
	if (mpCopyButton)
	{
		mpCopyButton->SetEnabled(abX);
	}

	iEditorInputLabeled::SetEnabled(abX);
}

//--------------------------------------------------------

void cEditorInputText::SetLowerBound(bool abX, float afX)
{
	for (int i = 0; i < (int)mvTB.size(); ++i)
	SetLowerBound(i, abX, afX);
}
void cEditorInputText::SetLowerBound(int alIdx, bool abX, float afX)
{
	if(cWidgetTextBox* pTb = mvTB[alIdx]) 
	pTb->SetLowerBound(abX, afX);
}

//--------------------------------------------------------

void cEditorInputText::SetUpperBound(bool abX, float afX)
{
	for (int i = 0; i < (int)mvTB.size(); ++i)
	SetUpperBound(i, abX, afX);
}
void cEditorInputText::SetUpperBound(int alIdx, bool abX, float afX)
{
	if (cWidgetTextBox* pTb = mvTB[alIdx])
	pTb->SetUpperBound(abX, afX);
}

//--------------------------------------------------------

void cEditorInputText::SetDecimals(int alX)
{
	mlDecimals = alX;
	for(int i=0;i<(int)mvTB.size();++i)
		mvTB[i]->SetDecimals(alX);
}

//--------------------------------------------------------

void cEditorInputText::SetCanEdit(bool abX)
{
	for(int i=0;i<(int)mvTB.size();++i)
		mvTB[i]->SetCanEdit(abX);
}

//--------------------------------------------------------

void cEditorInputText::UpdateValue()
{
	tWString sValue = mvTB[0]->GetText();
	for(int i=1;i<(int)mvTB.size();++i)
	{
		sValue += _W(" ") + mvTB[i]->GetText();
	}
	SetValue(sValue,false,false);
}

//--------------------------------------------------------

void cEditorInputText::CopyValueToInput()
{
	if(mvTB.size()==1)
		mvTB[0]->SetText(GetValue());
	else
	{
		tWStringVec vStrings;
		tWString vSeparator = _W(" ");
		vStrings = cString::GetStringVecW(GetValue(), vStrings, &vSeparator);

		for(int i=0;i<(int)vStrings.size() && i<(int)mvTB.size();++i)
		{
			mvTB[i]->SetText(vStrings[i]);
		}
	}
}

//--------------------------------------------------------

void cEditorInputText::UpdateLayout()
{
	const float fPadding = mpWindow->GetEditor()->GetUserInterfacePadding();
	cVector3f vPos = 0;
	cVector2f vLabelSize = mpL->GetSize();
	cVector2f vInputSize = mvTB[0]->GetSize();

	if (mLayoutStyle == eEditorInputLayoutStyle_RowLabelOnLeft ||
		mLayoutStyle == eEditorInputLayoutStyle_ColumnLabelOnLeft)
	{
		mpL->SetPosition(cVector3f(0, (vInputSize.y - vLabelSize.y) * 0.5f, 0));
		vPos.x += vLabelSize.x + fPadding * 0.5f;

		if (mfTabWidth > 0)
		{
			for (int i = 0;; ++i)
			{
				float fTab = i * mfTabWidth;
				if (vPos.x < fTab)
				{
					vPos.x = fTab;
					break;
				}
			}
		}
	}
	else
	{
		mpL->SetPosition(0);
		vPos.y += vLabelSize.y;
	}

	const bool bRowLayout =
		mLayoutStyle == eEditorInputLayoutStyle_RowLabelOnLeft ||
		mLayoutStyle == eEditorInputLayoutStyle_RowLabelOnTop;

	const int lBoxCount = (int)mvTB.size();

	bool bHasNumericButtons = false;
	for (int i = 0; i < lBoxCount; ++i)
	{
		if (mvTB[i]->GetNumericAdd() != 0)
		{
			bHasNumericButtons = true;
			break;
		}
	}

	const float fComponentPad =
		(bRowLayout && lBoxCount > 1 && !bHasNumericButtons) ?  (fPadding*0.1f) : 0.0f;

	float fSlotWidth = mfTextBoxWidth;

	if (bRowLayout && lBoxCount > 1)
	{
		const float fTotalComponentPad = fComponentPad * (float)(lBoxCount - 1);
		fSlotWidth = cMath::Max(0.0f, mfTextBoxWidth - fTotalComponentPad) / (float)lBoxCount;
	}

	for (int i = 0; i < lBoxCount; ++i)
	{
		cWidgetTextBox* pTB = mvTB[i];

		float fNumericButtonWidth = 0.0f;
		if (pTB->GetNumericAdd() != 0)
			fNumericButtonWidth = pTB->GetSize().y * 2 + ((fPadding * 0.1f) *2);

		float fCopyButtonWidth = 0.0f;
		if (i == 0 && mpCopyButton && mbCopyButtonEnabled)
			fCopyButtonWidth = mpCopyButton->GetSize().x + (fPadding * 0.1f);

		cVector2f vSize = pTB->GetSize();

		// Width includes:
		// [textbox body][+/- buttons][copy button]
		vSize.x = cMath::Max(
			0.0f,
			fSlotWidth - fNumericButtonWidth - fCopyButtonWidth
		);

		pTB->SetSize(vSize);
	}

	float fMaxLabelLength = 0;
	for (int i = 0; i < (int)mvL.size(); ++i)
		if (fMaxLabelLength < mvL[i]->GetSize().x)
			fMaxLabelLength = mvL[i]->GetSize().x;

	for (int i = 0; i < (int)mvL.size(); ++i)
	{
		cVector3f vLabelPos = vPos + cVector3f(0, (vInputSize.y - vLabelSize.y) * 0.5f, 0);
		cVector3f vInputPos;

		iWidget* pL = mvL[i];
		cWidgetTextBox* pTB = mvTB[i];

		float fNumericButtonWidth = 0.0f;
		if (pTB->GetNumericAdd() != 0)
			fNumericButtonWidth = pTB->GetSize().y * 2 + ((fPadding * 0.1f) *2);

		float fCopyButtonWidth = 0.0f;
		if (i == 0 && mpCopyButton && mbCopyButtonEnabled)
			fCopyButtonWidth = mpCopyButton->GetSize().x + (fPadding * 0.1f);

		const float fPadding = mpWindow->GetEditor()->GetUserInterfacePadding();
		
		switch (mLayoutStyle)
		{
		case eEditorInputLayoutStyle_RowLabelOnLeft:
		case eEditorInputLayoutStyle_RowLabelOnTop:
		{
			vInputPos = vPos + cVector3f(pL->GetSize().x, 0, 0);

			vPos = vInputPos + cVector3f(
				pTB->GetSize().x + fNumericButtonWidth + fCopyButtonWidth,
				0,
				0);

			if (fComponentPad > 0.0f && i < lBoxCount - 1)
				vPos.x += fComponentPad;

			break;
		}


		case eEditorInputLayoutStyle_ColumnLabelOnLeft:
		case eEditorInputLayoutStyle_ColumnLabelOnTop:
		{
			vInputPos = vPos + cVector3f(fMaxLabelLength, 0, 0);
			vPos.y = vInputPos.y + pTB->GetSize().y + (fPadding * 0.1f);
			break;
		}
		}

		if (i == 0 && mpCopyButton && mbCopyButtonEnabled)
		{
			const cVector2f vButtonSize = mpCopyButton->GetSize();
			const cVector2f vTextBoxSize = pTB->GetSize();

			mpCopyButton->SetPosition(
				vInputPos + cVector3f(
					vTextBoxSize.x + fNumericButtonWidth + (fPadding * 0.1f),
					(vTextBoxSize.y - vButtonSize.y) * 0.5f,
					0.0f));
		}

		pL->SetPosition(vLabelPos);
		pTB->SetPosition(vInputPos);
	}

	UpdateSize();
}

//--------------------------------------------------------

void cEditorInputText::SetTextBoxWidth(float afWidth)
{
	mfTextBoxWidth = afWidth;
	UpdateLayout();
}

//--------------------------------------------------------

void cEditorInputText::SetCopyButtonEnabled(bool abX)
{
	if (mvTB.empty()) return;

	const bool bVisible = abX;
	if (bVisible) 
	{
		if (!mpCopyButton) 
		{
			mpCopyButton = mpSet->CreateWidgetButton(0, cVector2f(mvTB[0]->GetSize().y*2, mvTB[0]->GetSize().y), _W("COPY"), mpHandle);
			mpCopyButton->SetToolTip(_W("Copy code snippet to clipboard."));
			mpCopyButton->AddCallback(eGuiMessage_ButtonPressed, this, kGuiCallback(OnCopyButtonPressed));
		}
		mpCopyButton->SetVisible(true);
		mpCopyButton->SetEnabled(!msCopyText.empty());
	}
	else if (mpCopyButton) 
	{
		mpCopyButton->SetVisible(false);
		mpCopyButton->SetEnabled(false);
	}

	mbCopyButtonEnabled = bVisible;
	UpdateLayout();
}

//--------------------------------------------------------

bool cEditorInputText::TBIdCheckerCallback(iWidget* apWidget, const cGuiMessageData& aData)
{
	for(int i=0;i<(int)mvTB.size();++i)
	{
		if(apWidget==mvTB[i])
		{
			mlCallbackTBId = i;
			break;
		}
	}

	return true;
}
kGuiCallbackDeclaredFuncEnd(cEditorInputText, TBIdCheckerCallback);

//--------------------------------------------------------

static tWString ReplaceAllW(tWString aS, const tWString& asFrom, const tWString& asTo)
{
	///////////////////
	//Helper to parse
	if (asFrom.empty()) return aS;
	size_t pos = 0;
	while ((pos = aS.find(asFrom, pos)) != tWString::npos) 
	{
		aS.replace(pos, asFrom.size(), asTo);
		pos += asTo.size();
	}
	return aS;
}
bool cEditorInputText::OnCopyButtonPressed(iWidget* apWidget, const cGuiMessageData& aData)
{
	if (msCopyText.empty())
		return true;

	tWString sFinalCopyText = msCopyText;

	tWString sUserText = (!mvTB.empty()) ? mvTB[0]->GetText() : _W("");

	tWString sFunc = sUserText;
	tWString sEntry = sUserText;
	if (sUserText.empty()) 
	{
		if (sFinalCopyText.find(_W("[$]")) != tWString::npos)
		{
			sFunc = _W("YourFunctionName");
			mvTB[0]->SetText(sFunc);
		}
		if (sFinalCopyText.find(_W("[#]")) != tWString::npos)
		{
			sEntry = _W("YourEntryName");
			mvTB[0]->SetText(sEntry);
		}
		UpdateLayout();
	}

	// Substitutions
	sFinalCopyText = ReplaceAllW(sFinalCopyText, _W("[$]"), sFunc);
	sFinalCopyText = ReplaceAllW(sFinalCopyText, _W("[#]"), sEntry);
	sFinalCopyText = ReplaceAllW(sFinalCopyText, _W("[br]"), _W("\n"));
	sFinalCopyText = ReplaceAllW(sFinalCopyText, _W("[tab]"), _W("\t"));
	sFinalCopyText = ReplaceAllW(sFinalCopyText, _W("[q]"), _W("\""));
	sFinalCopyText = ReplaceAllW(sFinalCopyText, _W("[amp]"), _W("&"));
	sFinalCopyText = ReplaceAllW(sFinalCopyText, _W("[lesser]"), _W("<"));
	sFinalCopyText = ReplaceAllW(sFinalCopyText, _W("[greater]"), _W(">"));

	cPlatform::CopyTextToClipboard(sFinalCopyText);

	return true;
}
kGuiCallbackDeclaredFuncEnd(cEditorInputText, OnCopyButtonPressed);

//--------------------------------------------------------
//--------------------------------------------------------
//--------------------------------------------------------

cEditorInputFile::cEditorInputFile(iEditorWindow* apWindow,
								   const cVector3f& avPos, 
								   const tWString& asLabel, 
								   const tString& asName,
								   float afTextBoxWidth,
								   iWidget* apParent) : cEditorInputText(apWindow, avPos, asLabel, asName, afTextBoxWidth, 1, false, 0, eEditorInputType_File, apParent)
{
	
	iWidget* pTB = mvTB.back();
	const cVector3f& vPos = pTB->GetLocalPosition();
	const cVector2f& vSize = pTB->GetSize();
	mfTextBoxWidth = afTextBoxWidth;
	
	mpBBrowse = mpSet->CreateWidgetButton(0, vSize.y, _W("..."), mpHandle, false, asName+"Browse");
	mpBNew = mpSet->CreateWidgetButton(0, vSize.y, _W("+"), mpHandle, false, asName+"New");

	mpBBrowse->AddCallback(eGuiMessage_ButtonPressed, this, kGuiCallback(BrowseButton_OnPressed));
	mpBNew->AddCallback(eGuiMessage_ButtonPressed, this, kGuiCallback(NewButton_OnPressed));

	mbShowPath = false;

	SetBrowserType(eEditorResourceType_Texture);
	mlBrowserSubtype = eEditorTextureResourceType_LastEnum;

	SetInitialPath(apWindow->GetEditor()->GetWorkingDir());
}

//--------------------------------------------------------

cEditorInputFile::~cEditorInputFile()
{
}

//--------------------------------------------------------

void cEditorInputFile::SetBrowserType(eEditorResourceType aType)
{
	mBrowserType = aType;
	bool bEnabled = false;

	switch (aType)
	{
	case eEditorResourceType_Material:
	case eEditorResourceType_ParticleSystem:
	case eEditorResourceType_EntityFile:
		bEnabled = true;
	}

	mpBNew->SetEnabled(bEnabled);
	mpBNew->SetVisible(bEnabled);

	UpdateLayout();
}

//--------------------------------------------------------

void cEditorInputFile::UpdateLayout()
{
	cEditorInputText::UpdateLayout();
	UpdateFileInputLayout();
}

//--------------------------------------------------------

void cEditorInputFile::UpdateFileInputLayout()
{
	iWidget* pTB = mvTB.back();

	const cVector3f& vPos = pTB->GetLocalPosition();
	const cVector2f& vSize = pTB->GetSize();

	const float fPadding = mpWindow->GetEditor()->GetUserInterfacePadding();
	const float fButtonPadding = fPadding / 2.0f;

	const float fBrowseWidth = mpBBrowse->GetSize().x;
	const float fNewWidth = mpBNew->GetSize().x;

	float fCursor = vPos.x + mfTextBoxWidth;

	if (GetDrawNewButton())
	{
		fCursor -= fNewWidth;
		mpBNew->SetPosition(cVector3f(fCursor, vPos.y, vPos.z));

		fCursor -= fButtonPadding;
	}

	fCursor -= fBrowseWidth;
	mpBBrowse->SetPosition(cVector3f(fCursor, vPos.y, vPos.z));

	fCursor -= fButtonPadding;

	float fNewTextBoxWidth = fCursor - vPos.x;
	if (fNewTextBoxWidth < 0)
		fNewTextBoxWidth = 0;

	pTB->SetSize(cVector2f(fNewTextBoxWidth, vSize.y));

	UpdateSize();
}

//--------------------------------------------------------

void cEditorInputFile::SetShowPath(bool abX)
{
	if(mbShowPath==abX)
		return;

	mbShowPath = abX;
	
	CopyValueToInput();
}

//--------------------------------------------------------

void cEditorInputFile::SetValue(const tWString& asX, bool abGenerateCallback, bool abCopyToInput)
{
	msFilename = asX;
	msFullPath = mpWindow->GetEditor()->GetEngine()->GetResources()->GetFileSearcher()->GetFilePath(cString::To8Char(asX));
	iEditorInput::SetValue(asX, abGenerateCallback, abCopyToInput);
}

void cEditorInputFile::SetInitialPath(const tWString& asPath)
{
	//Log("Setting EditorInputFile Initial path: %ls\n", asPath.c_str());
	msInitialPath = cString::GetFilePathW(asPath);
	//Log("\tPath string is: %ls, checking if exists...", msInitialPath.c_str());
	if(cPlatform::FolderExists(msInitialPath)==false)
	{
		msInitialPath = cString::GetFilePathW(mpWindow->GetEditor()->GetWorkingDir());
	//	Log("Does not exist, setting %ls instead\n", msInitialPath.c_str());
	}
	//else
	//	Log("Yup\n");
}

void cEditorInputFile::AddCustomFileType(const tWString& asType)
{
	 mlstCustomFileTypes.push_back(_W("*.") + asType);
}

//--------------------------------------------------------

void cEditorInputFile::SetTextBoxWidth(float afWidth)
{
	mfTextBoxWidth = afWidth;
	UpdateLayout();
}

//--------------------------------------------------------

void cEditorInputFile::SetEnabled(bool abX)
{
	if (mpBBrowse)
		mpBBrowse->SetEnabled(abX);

	if (mpBNew)
		mpBNew->SetEnabled(abX);

	cEditorInputText::SetEnabled(abX);
}

//--------------------------------------------------------
//--------------------------------------------------------
//--------------------------------------------------------

void cEditorInputFile::CopyValueToInput()
{
	tWString sText;
	if(mbShowPath)
		sText = msFilename;
	else
		sText = cString::GetFileNameW(msFilename);

	mvTB[0]->SetText(sText);
}

//--------------------------------------------------------

void cEditorInputFile::SetTextBoxPosX(float afX, bool abKeepWidth)
{
	iWidget* pTB = mvTB.back();
	if (!pTB) return;

	cVector3f vPos = pTB->GetLocalPosition();

	const float fOldRight = vPos.x + mfTextBoxWidth;

	vPos.x = afX;
	pTB->SetPosition(vPos);

	if(!abKeepWidth)
	{
		mfTextBoxWidth = fOldRight - afX;
		if (mfTextBoxWidth < 0)
			mfTextBoxWidth = 0;
	}

	UpdateFileInputLayout();
}

//--------------------------------------------------------

bool cEditorInputFile::BrowseButton_OnPressed(iWidget* apWidget, const cGuiMessageData& aData)
{
	tWString sCatName;
	tWStringList lstCatString;
	iEditorBase* pEditor = mpWindow->GetEditor();

	mvTempLoadedFiles.clear();
	if(msFilename==_W(""))
		msTempLoadedFile=msInitialPath;
	else
	{
		msTempLoadedFile = mpWindow->GetEditor()->GetPathRelToWD(msFilename);
		if(cPlatform::FileExists(msTempLoadedFile)==false && cPlatform::FolderExists(msTempLoadedFile)==false)
		{
			if (cPlatform::FileExists(msFilename) || cPlatform::FolderExists(msFilename))
			{
				msTempLoadedFile = msFilename;
			}
			else
			{
				//Log("TempLoadedFile does not exist:%ls\n", msTempLoadedFile.c_str());
				msTempLoadedFile = msInitialPath;
			}
		}
	}

	//Log("Browser initial path: %ls\n", msTempLoadedFile.c_str());

	if(mlstCustomFileTypes.empty()==false)
	{
		pEditor->ShowLoadFilePicker(mvTempLoadedFiles, cString::GetFilePathW(msTempLoadedFile), this, kGuiCallback(Browser_OnOkay), _W("Custom"), mlstCustomFileTypes);
	}
	else
	{
		//////////////////////////////////////////
		// TODO: Texture browser please
		switch(mBrowserType)
		{
		case eEditorResourceType_Material:
			lstCatString.push_back(_W("mat"));
			pEditor->ShowTextureBrowser((eEditorTextureResourceType)mlBrowserSubtype, _W(""), msTempLoadedFile, this, kGuiCallback(Browser_OnOkay), lstCatString);
			break;
		case eEditorResourceType_Texture:
		{
			lstCatString.push_back(_W("jpg"));
			lstCatString.push_back(_W("bmp"));
			lstCatString.push_back(_W("png"));
			lstCatString.push_back(_W("gif"));
			lstCatString.push_back(_W("dds"));
			lstCatString.push_back(_W("tga"));
			pEditor->ShowTextureBrowser((eEditorTextureResourceType)mlBrowserSubtype, _W(""), msTempLoadedFile, this, kGuiCallback(Browser_OnOkay), lstCatString);
			break;
		}
		case eEditorResourceType_ParticleSystem:
			sCatName = _W("Particle Systems");
			lstCatString.push_back(_W("*.ps"));
			pEditor->ShowLoadFilePicker(mvTempLoadedFiles, cString::GetFilePathW(msTempLoadedFile), this, kGuiCallback(Browser_OnOkay), sCatName, lstCatString);
			break;
		case eEditorResourceType_Model:
			sCatName = _W("Models");
			lstCatString.push_back(_W("*.dae"));
			lstCatString.push_back(_W("*.gltf"));
			lstCatString.push_back(_W("*.glb"));
			pEditor->ShowLoadFilePicker(mvTempLoadedFiles, cString::GetFilePathW(msTempLoadedFile), this, kGuiCallback(Browser_OnOkay), sCatName, lstCatString);
			break;
		case eEditorResourceType_ModelAnim:
			sCatName = _W("Animations");
			lstCatString.push_back(_W("*.dae_anim"));
			//lstCatString.push_back(_W("*.fbx"));
			pEditor->ShowLoadFilePicker(mvTempLoadedFiles, cString::GetFilePathW(msTempLoadedFile), this, kGuiCallback(Browser_OnOkay), sCatName, lstCatString);
			break;
		case eEditorResourceType_Sound:
			pEditor->ShowSoundBrowser(cString::GetFilePathW(msTempLoadedFile), msTempLoadedFile, this, kGuiCallback(Browser_OnOkay));
			break;
		case eEditorResourceType_EntityFile:
			sCatName = _W("Entities");
			lstCatString.push_back(_W("*.ent"));
			pEditor->ShowLoadFilePicker(mvTempLoadedFiles, cString::GetFilePathW(msTempLoadedFile), this, kGuiCallback(Browser_OnOkay), sCatName, lstCatString);
			break;
		case eEditorResourceType_Skin:
			sCatName = _W("Skins");
			lstCatString.push_back(_W("*.skin"));
			pEditor->ShowLoadFilePicker(mvTempLoadedFiles, cString::GetFilePathW(msTempLoadedFile), this, kGuiCallback(Browser_OnOkay), sCatName, lstCatString);
			break;
		}
	}

	return true;
}
kGuiCallbackDeclaredFuncEnd(cEditorInputFile, BrowseButton_OnPressed);

//--------------------------------------------------------

bool cEditorInputFile::Browser_OnOkay(iWidget* apWidget, const cGuiMessageData& aData)
{
	if(aData.mlVal==1)
	{
		tWString sFile;
		if(mvTempLoadedFiles.empty()==false)
			sFile = mvTempLoadedFiles.front();
		else
			sFile = msTempLoadedFile;
		
		msFilename = sFile;
		msFullPath = sFile;

		SetValue(sFile, true, true);
		return true;
	}
	return true;
}
kGuiCallbackDeclaredFuncEnd(cEditorInputFile, Browser_OnOkay);

//--------------------------------------------------------

bool cEditorInputFile::NewButton_OnPressed(iWidget* apWidget, const cGuiMessageData& aData)
{
	tWString sPath = msFullPath.empty() ? msFilename : msFullPath;

	switch (mBrowserType)
	{
	case eEditorResourceType_Material:
		cEditorHelper::OpenEditor(eEditor_Material, sPath);
		break;
	case eEditorResourceType_ParticleSystem:
		cEditorHelper::OpenEditor(eEditor_Particle,	sPath);
		break;
	case eEditorResourceType_EntityFile:
		cEditorHelper::OpenEditor(eEditor_Entity,	sPath);
		break;
	}

	return true;
}
kGuiCallbackDeclaredFuncEnd(cEditorInputFile, NewButton_OnPressed);

//--------------------------------------------------------

bool cEditorInputFile::GetDrawNewButton()
{
	return	(mBrowserType == eEditorResourceType_Material)		||
			(mBrowserType == eEditorResourceType_ParticleSystem)||
			(mBrowserType == eEditorResourceType_EntityFile)	;
}

//--------------------------------------------------------

void cEditorInputNumber::SetValue(float afX, bool abGenerateCallback, bool abCopyToInput)
{
	tWString sValue = cString::ToStringW(afX,mlDecimals,true);
	iEditorInput::SetValue(sValue, abGenerateCallback, abCopyToInput);
}

//--------------------------------------------------------

float cEditorInputNumber::GetValue()
{
	return mvTB[0]->GetNumericValue();
}

//--------------------------------------------------------

void cEditorInputVec2::SetValue(const cVector2f& avX, bool abGenerateCallback, bool abCopyToInput)
{
	tWString sValue;

	for(int i=0;i<2;++i)
	{
		sValue += cString::ToStringW(avX.v[i],mlDecimals,true) + _W(" ");
	}
	iEditorInput::SetValue(sValue, abGenerateCallback, abCopyToInput);
}

//--------------------------------------------------------

cVector2f cEditorInputVec2::GetValue()
{
	cVector2f vTemp;
	for(int i=0;i<2;++i)
	{
        vTemp.v[i] = mvTB[i]->GetNumericValue();
	}

	return vTemp;
}

//--------------------------------------------------------

void cEditorInputVec3::SetValue(const cVector3f& avX, bool abGenerateCallback , bool abCopyToInput)
{
	tWString sValue;

	for(int i=0;i<3;++i)
	{
		sValue += cString::ToStringW(avX.v[i],mlDecimals,true) + _W(" ");
	}
	iEditorInput::SetValue(sValue, abGenerateCallback, abCopyToInput);
}

//--------------------------------------------------------

cVector3f cEditorInputVec3::GetValue()
{
	cVector3f vTemp;
	for(int i=0;i<3;++i)
	{
        vTemp.v[i] = mvTB[i]->GetNumericValue();
	}

	return vTemp;
}

//--------------------------------------------------------
//--------------------------------------------------------
/*
void cEditorInputColor::SetValue(const cColor& aX, bool abGenerateCallback, bool abCopyToInput)
{
	tWString sValue;

	for(int i=0;i<4;++i)
	{
		sValue += cString::ToStringW(aX.v[i],-1,true) + _W(" ");
	}
	iEditorInput::SetValue(sValue, abGenerateCallback, abCopyToInput);
}

//--------------------------------------------------------

cColor cEditorInputColor::GetValue()
{
	cColor value;
	for(int i=0;i<4;++i)
	{
        value.v[i] = mvTB[i]->GetNumericValue();
	}
    
	return value;
}

//--------------------------------------------------------
//--------------------------------------------------------
*/
//--------------------------------------------------------

cEditorInputEnum::cEditorInputEnum(iEditorWindow* apWindow,
								   const cVector3f& avPos,
								   const tWString& asLabel,
								   const tString& asName,
								   float afComboBoxWidth,
								   iWidget* apParent) : iEditorInputLabeled(apWindow, avPos, asLabel, asName, eEditorInputType_Enum, apParent)
{
	mpCB = mpSet->CreateWidgetComboBox(0, cVector2f(afComboBoxWidth,25), _W(""), mpHandle);
	mpCB->AddCallback(eGuiMessage_SelectionChange, (iEditorInput*)this, kGuiCallback(ValueEnter));
	mpCB->SetDefaultFontSize(mvFontSize);
	mpCB->SetClipActive(false);
}

//--------------------------------------------------------

void cEditorInputEnum::AddValue(const tWString& asX)
{
	mpCB->AddItem(asX);
}

//--------------------------------------------------------

void cEditorInputEnum::RemoveValue(int alIndex)
{
	mpCB->RemoveItem(alIndex);
}

//--------------------------------------------------------

void cEditorInputEnum::ClearValues()
{
	mpCB->ClearItems();
	UpdateValue();
}

//--------------------------------------------------------

void cEditorInputEnum::SetMaxShownItems(int alNum)
{
	mpCB->SetMaxShownItems(alNum);
}

//--------------------------------------------------------
//--------------------------------------------------------

//--------------------------------------------------------

void cEditorInputEnum::UpdateValue()
{
	SetValue(mpCB->GetSelectedItem(),false,false);
}
//--------------------------------------------------------

void cEditorInputEnum::CopyValueToInput()
{
	tWString sValue = cString::ToLowerCaseW(iEditorInput::GetValue());
	int lIndex=-1;
	for(int i=0;i<mpCB->GetItemNum();++i)
	{
		if(sValue==cString::ToLowerCaseW(mpCB->GetItemText(i)))
		{
			lIndex=i;
			break;
		}
	}
	
	mpCB->SetSelectedItem(lIndex,false,false);
}

//--------------------------------------------------------

void cEditorInputEnum::UpdateLayout()
{
	cVector3f vPos = 0;
	cVector2f vLabelSize = mpL->GetSize();
	cVector2f vInputSize = mpCB->GetSize();

	if(mLayoutStyle==eEditorInputLayoutStyle_RowLabelOnLeft ||
		mLayoutStyle==eEditorInputLayoutStyle_ColumnLabelOnLeft)
	{
		mpL->SetPosition(cVector3f(0,(vInputSize.y-vLabelSize.y)*0.5f,0));
        vPos.x += vLabelSize.x + 5;
		if(mfTabWidth>0)
		{
			for(int i=0;;++i)
			{
				float fTab = i*mfTabWidth;
				if(vPos.x<fTab)
				{
					vPos.x = fTab;
					break;
				}
			}
		}
	}
	else
	{
		mpL->SetPosition(0);
		vPos.y += vLabelSize.y;
	}
	
	mpCB->SetPosition(vPos);

	UpdateSize();
}

//--------------------------------------------------------

void cEditorInputEnum::SetEnabled(bool abX)
{
	if (mpCB)
		mpCB->SetEnabled(abX);

	iEditorInputLabeled::SetEnabled(abX);
}

//--------------------------------------------------------

void cEditorInputEnum::SetComboBoxWidth(float afWidth)
{
	if (!mpCB) return;

	cVector2f vSize = mpCB->GetSize();
	vSize.x = afWidth;
	mpCB->SetSize(vSize);

	UpdateLayout();
	UpdateSize();
}

//--------------------------------------------------------

int cEditorInputEnum::GetNumValues()
{
	return mpCB->GetItemNum();
}

//--------------------------------------------------------

void cEditorInputEnum::SetValue(int alX, bool abGenerateCallback, bool abCopyToInput)
{
	tWString sValue = mpCB->GetItemText(alX);
	iEditorInput::SetValue(sValue, abGenerateCallback, abCopyToInput);
}

//--------------------------------------------------------

int cEditorInputEnum::GetValue()
{
	return mpCB->GetSelectedItem();
}

//--------------------------------------------------------

const tWString& cEditorInputEnum::GetEnumValue(int alIndex)
{
	return mpCB->GetItemText(alIndex);
}

//--------------------------------------------------------
//--------------------------------------------------------
//--------------------------------------------------------
//--------------------------------------------------------

cEditorInputColorFrame::cEditorInputColorFrame(iEditorWindow* apWindow, 
											   const cVector3f& avPos, 
											   const tWString& asLabel, 
											   const tString& asName, 
											   iWidget* apParent) : iEditorInputLabeled(apWindow, avPos, asLabel, asName, eEditorInputType_Color, apParent, eEditorInputLayoutStyle_RowLabelOnLeft)
{
	mCol = cColor(1,1);

	mpCheckerTex = mpWindow->GetEditor()->GetEngine()->GetGraphics()->GetTextureCreator()->CreateCheckerTexture(
		"EditorInputColorFrameChecker",
		15, 15, 3,
		cColor(0.75f, 1.0f),
		cColor(0.55f, 1.0f));

	mpGfxBGPattern = mpSet->GetGui()->CreateGfxTexture(mpCheckerTex, false, eGuiMaterial_Diffuse);
	mpGfxBG = mpSet->GetGui()->CreateGfxFilledRect(cColor(1.0f, 1.0f), eGuiMaterial_Alpha);

	cVector2f vColorFrameSize = cVector2f(15 * apWindow->GetEditor()->GetUserInterfaceScale());

	mpFColor = mpSet->CreateWidgetFrame(0, vColorFrameSize, true, mpHandle);
	mpFColor->AddCallback(eGuiMessage_MouseUp, this, kGuiCallback(Frame_OnClick));
	mpFColor->AddCallback(eGuiMessage_OnDraw, this, kGuiCallback(Frame_OnDraw));
	mpFColor->SetDrawBackground(true);
	mpFColor->SetBackGroundGfx(mpGfxBG);
	mpFColor->SetBackgroundZ(0);
	mpFColor->SetBackGroundColor(mCol);
}

//--------------------------------------------------------

cEditorInputColorFrame::~cEditorInputColorFrame()
{
	mpSet->GetGui()->DestroyGfx(mpGfxBG);
	mpSet->GetGui()->DestroyGfx(mpGfxBGPattern);
	mpWindow->GetEditor()->GetEngine()->GetGraphics()->DestroyTexture(mpCheckerTex);
}

//--------------------------------------------------------
//--------------------------------------------------------
//--------------------------------------------------------
//--------------------------------------------------------

void cEditorInputColorFrame::UpdateLayout()
{
	cVector2f vSize = mpL->GetSize();
	vSize.x += mpWindow->GetEditor()->GetUserInterfacePadding();
	if(mfTabWidth>0)
	{
		for(int i=0;;++i)
		{
			float fTab = i*mfTabWidth;
			if(vSize.x<fTab)
			{
				vSize.x = fTab;
				break;
			}
		}
	}
	mpFColor->SetPosition(cVector3f(vSize.x,0,0.1f));

	UpdateSize();
}

//--------------------------------------------------------

bool cEditorInputColorFrame::Frame_OnClick(iWidget* apWidget, const cGuiMessageData& aData)
{
	if((aData.mlVal&eGuiMouseButton_Left)==0)
		return false;

	mpSet->CreatePopUpColorPicker(&mCol,apWidget->GetGlobalPosition()+cVector3f(-50,0,20),this,kGuiCallback(ColorPicker_OnOK));

	return true;
}
kGuiCallbackDeclaredFuncEnd(cEditorInputColorFrame, Frame_OnClick);

//--------------------------------------------------------

bool cEditorInputColorFrame::Frame_OnDraw(iWidget* apWidget, const cGuiMessageData& aData)
{
	cWidgetFrame* pFrame = static_cast<cWidgetFrame*>(apWidget);

	/*This should be a helper func
	same as color picker ondraw*/

	cVector3f vPos = pFrame->GetGlobalPosition();
	cVector2f vSize = pFrame->GetSize();

	vPos.z += pFrame->GetBackgroundZ() - 0.1f;

	cColor colAlpha = pFrame->GetBackGroundColor();
	cColor colSolid = colAlpha;
	colSolid.a = 1.0f;

	mpSet->DrawGfx(mpGfxBGPattern, vPos, vSize);
	vPos.z += 0.1f;
	mpSet->DrawGfx(mpGfxBG, vPos, vSize, colAlpha, eGuiMaterial_Alpha);

	const float fDiagonal = sqrt(vSize.x * vSize.x + vSize.y * vSize.y);
	const float fRgbWidth = fDiagonal + 2.0f;
	const float fRgbHeight = cMath::Max(vSize.x, vSize.y) + 2.0f;

	vSize = cVector2f(fRgbWidth, fRgbHeight);
	vPos = vPos + cVector3f(0, vSize.y - fRgbHeight, 0.02f);

	mpSet->DrawGfx(mpGfxBG, vPos, vSize, colSolid, eGuiMaterial_Alpha, cMath::ToRad(-45.0f), true, cVector3f(0, fRgbHeight, 0));

	return true;
}
kGuiCallbackDeclaredFuncEnd(cEditorInputColorFrame, Frame_OnDraw);

//--------------------------------------------------------

bool cEditorInputColorFrame::ColorPicker_OnOK(iWidget* apWidget, const cGuiMessageData& aData)
{
	SetValue(mCol, true, true);
	return true;
}
kGuiCallbackDeclaredFuncEnd(cEditorInputColorFrame, ColorPicker_OnOK);

//--------------------------------------------------------

void cEditorInputColorFrame::SetEnabled(bool abX)
{
	if(mpFColor)
		mpFColor->SetEnabled(abX);

	iEditorInputLabeled::SetEnabled(abX);
}

//--------------------------------------------------------

void cEditorInputColorFrame::UpdateValue()
{
	SetValue(mCol);
}

//--------------------------------------------------------

void cEditorInputColorFrame::CopyValueToInput()
{
	const tWString& sValue = iEditorInput::GetValue();
	mCol = cString::ToColor(cString::To8Char(sValue).c_str(), cColor(1));
	mpFColor->SetBackGroundColor(mCol);
}
//--------------------------------------------------------

const cColor& cEditorInputColorFrame::GetValue()
{
	return mCol;
}

//--------------------------------------------------------

void cEditorInputColorFrame::SetValue(const cColor& aCol, bool abGenerateCallback, bool abCopyToInput)
{
	tWString sValue = cString::ToStringW(aCol.v[0],-1,true);
	for(int i=1;i<4;++i)
	{
		sValue += _W(" ") + cString::ToStringW(aCol.v[i],-1,true);
	}
	iEditorInput::SetValue(sValue, abGenerateCallback, abCopyToInput);
}

//--------------------------------------------------------
