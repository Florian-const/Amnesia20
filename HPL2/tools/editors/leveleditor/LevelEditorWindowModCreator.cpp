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

#include "LevelEditorWindowModCreator.h"
#include "LevelEditor.h"

#include "impl/tinyXML/tinyxml.h"

//---------------------------------------------------------------------

#define CREATOR_SETTINGS_FILE		_W("/shared/ProjectSettings.cfg")

 //---------------------------------------------------------------------

 /////////////////////////////////////////////////////////////////
 // CONSTRUCTOR
 /////////////////////////////////////////////////////////////////

 //---------------------------------------------------------------------

cLevelEditorWindowModCreator::cLevelEditorWindowModCreator(iEditorBase* apEditor) : iEditorWindowPopUp(apEditor,"ModCreator", true, false, true, cVector2f(-1))
{
	mpEditor = apEditor;
	msProjectPath = _W("");
}

cLevelEditorWindowModCreator::~cLevelEditorWindowModCreator(){}

//---------------------------------------------------------------------------------

///////////////////////////////////////////////////////////////////////////////////
// PROTECTED METHODS
///////////////////////////////////////////////////////////////////////////////////

//---------------------------------------------------------------------------------

void cLevelEditorWindowModCreator::BuildInputs(cWidgetGroup* apGroup, cVector3f& avPos, float afPadding, float afWidth)
{
	mInputs.clear();

	tWString sPath = cPlatform::GetWorkingDir() + CREATOR_SETTINGS_FILE;

	FILE* pFile = cPlatform::OpenFile(sPath, _W("rb"));

	if (pFile == NULL)
	{
		Error("Failed to open project template.\n");
		return;
	}

	TiXmlDocument doc;
	bool bLoaded = doc.LoadFile(pFile);

	fclose(pFile);

	if (bLoaded == false)
	{
		Error("Failed to read project template: %s\n", doc.ErrorDesc());
		return;
	}

	TiXmlElement* pRoot = doc.RootElement();

	if (pRoot == NULL)
		return;

	const char* pPath = pRoot->Attribute("Path");

	if (pPath == NULL)
	{
		Error("Project template is missing 'Path'.\n");
		return;
	}

	msProjectPath = cString::To16Char(pPath);

	const char* pLabel = pRoot->Attribute("Label");

	if (pLabel)
	{
		apGroup->SetText(cString::To16Char(pLabel));
	}

	TiXmlElement* apInputs = pRoot->FirstChildElement("Inputs");

	if (apInputs == NULL)
		return;

	for (TiXmlElement* pElement = apInputs->FirstChildElement(); pElement; pElement = pElement->NextSiblingElement())
	{
		tString sType = pElement->Value();

		const char* pID = pElement->Attribute("ID");

		if (!pID || !pID[0]) continue;

		tString sID = pID;

		tWString sLabel = cString::To16Char(pElement->Attribute("Label") ? pElement->Attribute("Label") : pID);
		tWString sDescription = cString::To16Char(pElement->Attribute("Description") ? pElement->Attribute("Description") : "");
		tWString sDefault = cString::To16Char(pElement->Attribute("Default") ? pElement->Attribute("Default") : "");

		iEditorInput* pInput = NULL;

		if (sType == "String")
		{
			cEditorInputText* pString = CreateInputString(avPos, sLabel, "", apGroup, afWidth);

			pString->SetValue(sDefault);

			cWidgetTextBox* pTextBox = static_cast<cWidgetTextBox*>(pString->GetInputWidget());

			if (pTextBox)
			{
				pTextBox->SetIllegalChars(_W("\\/:*?\"<>|&'"));
			}

			pInput = pString;
		}
		else if (sType == "Bool")
		{
			cEditorInputBool* pBool = CreateInputBool(avPos, sLabel, "", apGroup);

			pBool->SetValue(sDefault == _W("true"));
			pInput = pBool;
		}

		if (!pInput) continue;

		pInput->GetInputWidget()->SetToolTip(sDescription);

		cModCreatorInput input;
		input.mpInput = pInput;
		input.mbBool = (sType == "Bool");

		const char* pRequired = pElement->Attribute("Required");
		const char* pStripExtension = pElement->Attribute("StripExtension");

		input.mbRequired = (pRequired && tString(pRequired) == "true");
		input.mbStripExtension = (!input.mbBool && pStripExtension && tString(pStripExtension) == "true");

		mInputs[sID] = input;

		avPos.y += afPadding + pInput->GetSize().y;
	}
}

//---------------------------------------------------------------------------------

bool cLevelEditorWindowModCreator::GetInputBool(const tString& asID) const
{
	std::map<tString, tWString>::const_iterator it = mValues.find(asID);
	if (it == mValues.end()) return false;
	return it->second == _W("true");
}

bool cLevelEditorWindowModCreator::GetInputValues()
{
	mValues.clear();

	for (std::map<tString, cModCreatorInput>::iterator it = mInputs.begin(); it != mInputs.end(); ++it)
	{
		const tString& sID = it->first;
		const cModCreatorInput& input = it->second;

		if (input.mbBool)
		{
			cEditorInputBool* pBool = static_cast<cEditorInputBool*>(input.mpInput);
			mValues[sID] = pBool->GetValue() ? _W("true") : _W("false");
			continue;
		}

		tWString sValue = input.mpInput->GetValue();

		if (input.mbStripExtension)
		{
			sValue = cString::SetFileExtW(sValue, _W(""));
		}

		if (input.mbRequired && sValue.empty())
		{
			ShowError(_W("Required input is empty: ") + cString::To16Char(sID));
			return false;
		}

		mValues[sID] = sValue;
	}

	return true;
}

//---------------------------------------------------------------------------------

tWString cLevelEditorWindowModCreator::ReplaceValueIn(const tWString& asText)
{
	tWString sResult = asText;

	for (std::map<tString, tWString>::const_iterator it = mValues.begin(); it != mValues.end(); ++it)
	{
		tWString sToken = _W("${") + cString::To16Char(it->first) + _W("}");

		size_t lPos = 0;

		while ((lPos = sResult.find(sToken, lPos)) != tWString::npos)
		{
			sResult.replace(lPos, sToken.length(), it->second);
			lPos += it->second.length();
		}
	}

	return sResult;
}

//---------------------------------------------------------------------------------

void cLevelEditorWindowModCreator::OnUpdate(float afTimeStep){}

//---------------------------------------------------------------------------------

void cLevelEditorWindowModCreator::OnInitLayout()
{
	cVector2f vWinSize = cVector2f(600, 350);
	vWinSize.x *= mpEditor->GetUserInterfaceScale();
	vWinSize.y *= mpEditor->GetUserInterfaceScale();
	float fPadding = mpEditor->GetUserInterfacePadding();
	float fTopSize = 35.0f * mpEditor->GetUserInterfaceScale();

	iEditorWindowPopUp::OnInitLayout();
	mpWindow->SetText(_W("Project Creator"));
	mpWindow->SetSize(vWinSize);

	cVector3f vGroupPos = cVector3f(fPadding, fTopSize, 0.1f);
	cVector2f vGroupSize = vWinSize - (fPadding * 2);
	vGroupSize.y -= fTopSize * 0.75f;

	cWidgetGroup* pGroup = mpSet->CreateWidgetGroup(vGroupPos, vGroupSize, _W(""), mpWindow);

	float fTextBoxWidth = pGroup->GetSize().x - (fPadding * 2);
	cVector3f vPos = cVector3f(fPadding, fPadding, 0.1f);

	BuildInputs(pGroup, vPos, fPadding, fTextBoxWidth);

	//////////////////////
	// Create
	cVector2f vButtonSize = cVector2f(fTextBoxWidth * .5f, 40*mpEditor->GetUserInterfaceScale());
	vPos.x = ((vGroupSize.x - vButtonSize.x) / 2);
	vPos.y = vGroupSize.y - vButtonSize.y - fPadding;

	mpBCreateMod = mpSet->CreateWidgetButton(vPos, vButtonSize, _W("Create"), pGroup);
	mpBCreateMod->AddCallback(eGuiMessage_ButtonPressed, this, kGuiCallback(CreateMod));
}

//---------------------------------------------------------------------------------

void cLevelEditorWindowModCreator::OnSetActive(bool abX)
{
	iEditorWindowPopUp::OnSetActive(abX);

	if (abX)
		OnUpdate(0);
}

//---------------------------------------------------------------------------------

bool cLevelEditorWindowModCreator::WindowSpecificInputCallback(iEditorInput* apInput)
{
	return true;
}

//---------------------------------------------------------------------------------

bool cLevelEditorWindowModCreator::CreateMod(iWidget* apWidget, const cGuiMessageData& aData)
{
	msMapToLoad.clear();

	if (GetInputValues() == false)
		return true;

	tWString sWorkingDir = cPlatform::GetWorkingDir();

	if (sWorkingDir.empty())
	{
		ShowError(_W("Failed to obtain game directory."));
		return true;
	}

	tWString sRelativePath = ReplaceValueIn(msProjectPath);

	if (sRelativePath.empty() || sRelativePath.find(_W("${")) != tWString::npos || sRelativePath.find(_W("..")) != tWString::npos ||
		sRelativePath.find(_W(":")) != tWString::npos || sRelativePath[0] == L'/' || sRelativePath[0] == L'\\')
	{
		ShowError(_W("Invalid project path."));
		return true;
	}

	tWString sModDir = sWorkingDir + _W("/") + sRelativePath;
	
	if (cPlatform::FolderExists(sModDir))
	{
		ShowError(_W("Project directory already exists: ") + sRelativePath);
		return true;
	}

	if (GenerateProjectDirectories(sModDir) == false) return true;
	if (GenerateProjectFiles(sModDir) == false) return true;

	Log("Created mod '%s'\n", cString::To8Char(sModDir).c_str());

	tWString sMapToLoad = msMapToLoad;
	iEditorBase* pEditor = mpEditor;

	mpWindow->ProcessMessage(eGuiMessage_WindowClose, cGuiMessageData());

	if (!sMapToLoad.empty())
		pEditor->LoadFromFile(sMapToLoad);

	return true;
}
kGuiCallbackDeclaredFuncEnd(cLevelEditorWindowModCreator, CreateMod);

//---------------------------------------------------------------------------------

bool cLevelEditorWindowModCreator::GenerateProjectDirectories(const tWString& asProjectDir)
{
	tWString sPath = cPlatform::GetWorkingDir() + CREATOR_SETTINGS_FILE;

	FILE* pFile = cPlatform::OpenFile(sPath, _W("rb"));

	if (pFile == NULL)
	{
		ShowError(_W("Failed to open project template."));
		return false;
	}

	TiXmlDocument doc;
	bool bLoaded = doc.LoadFile(pFile);
	fclose(pFile);

	if (bLoaded == false)
	{
		Error("Failed to read project template: %s\n", doc.ErrorDesc());
		return false;
	}

	TiXmlElement* pRoot = doc.RootElement();

	if (pRoot == NULL)
		return false;

	/////////////////////////////////
	// Select directories

	TiXmlElement* pSelection = pRoot->FirstChildElement("DirectorySelection");

	if (pSelection == NULL)
		return false;

	const char* pInput = pSelection->Attribute("Input");
	const char* pTrue  = pSelection->Attribute("True");
	const char* pFalse = pSelection->Attribute("False");

	if (pInput == NULL || pTrue == NULL || pFalse == NULL)
		return false;

	if (mValues.find(pInput) == mValues.end())
		return false;

	const char* pSectionName = GetInputBool(pInput) ? pTrue : pFalse;

	TiXmlElement* pSection = pRoot->FirstChildElement(pSectionName);

	if (pSection == NULL)
		return false;

	/////////////////////////////////
	// Create project root

	cPlatform::CreateDirectories(asProjectDir);

	if (cPlatform::FolderExists(asProjectDir) == false)
	{
		ShowError(_W("Failed to create project directory: ") + asProjectDir);
		return false;
	}

	/////////////////////////////////
	// Create subdirectories

	for (TiXmlElement* pDirectory = pSection->FirstChildElement("Directory");
		pDirectory;
		pDirectory = pDirectory->NextSiblingElement("Directory"))
	{
		const char* pPath = pDirectory->Attribute("Path");

		if (pPath == NULL)
			return false;

		tWString sRelativePath = ReplaceValueIn(cString::To16Char(pPath));

		if (sRelativePath.empty() || sRelativePath.find(_W("..")) != tWString::npos || sRelativePath.find(_W(":")) != tWString::npos ||
			sRelativePath.find(_W("${")) != tWString::npos || sRelativePath[0] == L'/' || sRelativePath[0] == L'\\')
		{
			ShowError(_W("Invalid project directory: ") + sRelativePath);
			return false;
		}

		tWString sFolderPath = asProjectDir + _W("/") + sRelativePath;

		cPlatform::CreateDirectories(sFolderPath);

		if (cPlatform::FolderExists(sFolderPath) == false)
		{
			ShowError(_W("Failed to create project directory: ") + sFolderPath);
			return false;
		}
	}

	return true;
}

//---------------------------------------------------------------------------------

bool cLevelEditorWindowModCreator::GenerateProjectFiles(const tWString& asProjectDir)
{
	tWString sPath = cPlatform::GetWorkingDir() + CREATOR_SETTINGS_FILE;

	//Log("Mod creator settings: %s\n", cString::To8Char(sPath).c_str());

	FILE* pFile = cPlatform::OpenFile(sPath, _W("rb")); 

	if (pFile == NULL)
	{
		Error("Failed to open project template.\n");
		return false;
	}

	TiXmlDocument doc;
	bool bLoaded = doc.LoadFile(pFile);

	fclose(pFile);

	if (bLoaded == false)
	{
		Error("Failed to read project template: %s\n", doc.ErrorDesc());
		return false;
	}

	TiXmlElement* pRoot = doc.RootElement();

	if (pRoot == NULL)
		return false;

	/////////////////////////////////
	// Select file list

	TiXmlElement* pSelection = pRoot->FirstChildElement("FileSelection");

	if (pSelection == NULL)
		return false;

	const char* pInput	= pSelection->Attribute("Input");
	const char* pTrue	= pSelection->Attribute("True");
	const char* pFalse	= pSelection->Attribute("False");

	if (pInput == NULL || pTrue == NULL || pFalse == NULL)
		return false;

	if (mValues.find(pInput) == mValues.end())
		return false;

	const char* pSectionName = GetInputBool(pInput) ? pTrue : pFalse;

	TiXmlElement* pSection = pRoot->FirstChildElement(pSectionName);

	if (pSection == NULL)
		return false;

	/////////////////////////////////
	// Process file operations

	for (TiXmlElement* pElement = pSection->FirstChildElement(); pElement; pElement = pElement->NextSiblingElement())
	{
		tString sType = pElement->Value();

		/* Copies files from the base game or templates.
		 */
		if (sType == "CopyFile")
		{
			if (CopyProjectFile(asProjectDir, pElement) == false)
				return false;
		}

		/* Unknown type
		 */
		else
		{
			ShowError(_W("The editor does not know how to do: ") + cString::To16Char(sType));
			return false;
		}
	}

	return true;
}

//---------------------------------------------------------------------------------

void cLevelEditorWindowModCreator::ShowError(const tWString& asText)
{
	Error("Failed to create mod: %s\n", cString::To8Char(asText).c_str());
	mpSet->CreatePopUpMessageBox(_W("Failed to create mod!"), asText, _W("OK"), _W(""), NULL, NULL);
}

//---------------------------------------------------------------------------------

///////////////////////////////////////////////////////////////////////////////////
// PRIVATE METHODS
///////////////////////////////////////////////////////////////////////////////////

//---------------------------------------------------------------------------------

bool cLevelEditorWindowModCreator::CopyProjectFile(const tWString& asProjectDir, TiXmlElement* apCopyDefinition)
{
	if (apCopyDefinition == NULL)
		return false;

	const char* pSource = apCopyDefinition->Attribute("Source");
	const char* pDestination = apCopyDefinition->Attribute("Destination");

	if (pSource == NULL || pDestination == NULL)
		return false;

	tWString sSource = ReplaceValueIn(cString::To16Char(pSource));
	tWString sDestination = ReplaceValueIn(cString::To16Char(pDestination));

	// Must be relative paths!
	if (sSource.empty() || sDestination.empty() || sSource.find(_W("..")) != tWString::npos || sDestination.find(_W("..")) != tWString::npos ||
		sSource.find(_W("${")) != tWString::npos || sDestination.find(_W("${")) != tWString::npos || sSource.find(_W(":")) != tWString::npos ||
		sDestination.find(_W(":")) != tWString::npos || sSource[0] == L'/' || sSource[0] == L'\\' || sDestination[0] == L'/' || sDestination[0] == L'\\')
	{
		ShowError(_W("Invalid project file path."));
		return false;
	}

	tWString sSourcePath = cPlatform::GetWorkingDir() + _W("/") + sSource;
	tWString sDestPath = asProjectDir + _W("/") + sDestination;

	//////////////////////////////////
	// Copy
	//Log("Copying: %s -> %s\n", cString::To8Char(sSourcePath).c_str(), cString::To8Char(sDestPath).c_str());

	if (cPlatform::CloneFile(sSourcePath, sDestPath, true) == false)
	{
		ShowError(_W("Failed to copy project file: ") + sSource);
		return false;
	}

	/* Editor wants to open its own ext 
	 */
	if (sDestination.length() >= 4 && sDestination.compare(sDestination.length() - 4, 4, _W(".map")) == 0)
	{
		msMapToLoad = sDestPath;
	}

	//////////////////////////////////
	// Read copied file
	FILE* pFile = cPlatform::OpenFile(sDestPath, _W("rb"));

	if (pFile == NULL)
	{
		ShowError(_W("Failed to open copied file: ") + sDestination);
		return false;
	}

	if (fseek(pFile, 0, SEEK_END) != 0)
	{
		fclose(pFile);
		return false;
	}

	long lFileSize = ftell(pFile);

	if (lFileSize < 0 || fseek(pFile, 0, SEEK_SET) != 0)
	{
		fclose(pFile);
		return false;
	}

	tString sContent;
	sContent.resize((size_t)lFileSize);

	if (lFileSize > 0 &&
		fread(&sContent[0], 1, (size_t)lFileSize, pFile) != (size_t)lFileSize)
	{
		fclose(pFile);
		ShowError(_W("Failed to read copied file: ") + sDestination);
		return false;
	}

	fclose(pFile);

	//////////////////////////////////
	// Copy-only if no placeholders
	if (sContent.find("${") == tString::npos)
		return true;

	//////////////////////////////////
	// Replace vars
	for (std::map<tString, tWString>::const_iterator it = mValues.begin(); it != mValues.end(); ++it)
	{
		tString sToken = "${" + it->first + "}";
		tString sValue = cString::To8Char(it->second);

		size_t lPos = 0;

		while ((lPos = sContent.find(sToken, lPos)) != tString::npos)
		{
			sContent.replace(lPos, sToken.length(), sValue);
			lPos += sValue.length();
		}
	}

	//////////////////////////////////
	// Check unresolved placeholders
	if (sContent.find("${") != tString::npos)
	{
		ShowError(_W("Unresolved template variable in: ") + sDestination);
		return false;
	}

	//////////////////////////////////
	// Save modified file
	pFile = cPlatform::OpenFile(sDestPath, _W("wb"));

	if (pFile == NULL)
	{
		ShowError(_W("Failed to write project file: ") + sDestination);
		return false;
	}

	bool bWritten = sContent.empty() ||
		fwrite(sContent.data(), 1, sContent.size(), pFile) == sContent.size();

	bool bClosed = (fclose(pFile) == 0);

	if (!bWritten || !bClosed)
	{
		ShowError(_W("Failed to save project file: ") + sDestination);
		return false;
	}

	return true;
}

//---------------------------------------------------------------------------------