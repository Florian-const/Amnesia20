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

#ifndef HPLEDITOR_EDITOR_MOD_CREATOR_H
#define HPLEDITOR_EDITOR_MOD_CREATOR_H

#include "../common/EditorWindow.h"

//----------------------------------------------------------------------------

class cModCreatorInput
{
public:
	iEditorInput* mpInput;
	bool mbBool;
	bool mbRequired;
	bool mbStripExtension;
};

//----------------------------------------------------------------------------

class cLevelEditorWindowModCreator : public iEditorWindowPopUp
{
public:
	cLevelEditorWindowModCreator(iEditorBase* apEditor);
	~cLevelEditorWindowModCreator();

protected:
	void BuildInputs(cWidgetGroup* apGroup, cVector3f& avPos, float afPadding, float afWidth);
	bool GetInputBool(const tString& asID) const;
	bool GetInputValues();
	tWString ReplaceValueIn(const tWString& asText);

	void OnUpdate(float afTimeStep);
	void OnInitLayout();
	void OnSetActive(bool abX);

	bool WindowSpecificInputCallback(iEditorInput* apInput);

	bool GenerateProjectDirectories(const tWString& asProjectDir);
	bool GenerateProjectFiles(const tWString& asProjectDir);

	bool CreateMod(iWidget* apWidget, const cGuiMessageData& aData);
	kGuiCallbackDeclarationEnd(CreateMod);

	void ShowError(const tWString& asText);

	iEditorBase* mpEditor;

	////////////////////////
	// Layout stuff

	cWidgetButton* mpBCreateMod;

	std::map<tString, cModCreatorInput> mInputs;
	std::map<tString, tWString> mValues;

	tWString msProjectPath;
	tWString msMapToLoad;

private:
	bool CopyProjectFile(const tWString& asProjectDir, TiXmlElement* apCopyDefinition);
};

#endif //HPLEDITOR_EDITOR_MOD_CREATOR_H
