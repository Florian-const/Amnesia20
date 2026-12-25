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

#ifndef LUX_MAIN_MENU_ACHIEVEMENTS_H
#define LUX_MAIN_MENU_ACHIEVEMENTS_H

//----------------------------------------------

#include "LuxMainMenu.h"
#include "LuxAchievementHandler_Local.h"

//----------------------------------------------

class cLuxMainMenu_Achievements : public iLuxMainMenuWindow
{
public:
	cLuxMainMenu_Achievements(cGuiSet* apGuiSet, cGuiSkin* apGuiSkin);
	~cLuxMainMenu_Achievements();

	void CreateGui();
	void ExitPressed();

private:
	void OnSetActive(bool abX);
	void ResetElements();
	void PopulateAchievementsList();
	void ClearAchievementsList();

	cVector2f mvWindowSize;
	cVector3f mvPosTextDescActive;
	cVector3f mvPosTextNameActive;
	cLuxAchievementHandler_Local* mpAHandler;
	cWidgetImage* mpAchievementIcon;

	////////////////////////
	// Layout
	cWidgetListBox* mpAchievementsListBox;
	cWidgetLabel* mpAchievementsLabel;

	cWidgetLabel* mpAchievementsName;
	cWidgetLabel* mpAchievementsDesc;

	cGuiGfxElement* mpLockedIcon;

	////////////////////////
	// Callbacks
	bool WindowOnUpdate(iWidget* apWidget, const cGuiMessageData& aData);
	kGuiCallbackDeclarationEnd(WindowOnUpdate);

	bool SelectItem(iWidget* apWidget, const cGuiMessageData& aData);
	kGuiCallbackDeclarationEnd(SelectItem);

	bool LockList(iWidget* apWidget, const cGuiMessageData& aData);
	kGuiCallbackDeclarationEnd(LockList);

	bool PressCancel(iWidget* apWidget, const cGuiMessageData& aData);
	kGuiCallbackDeclarationEnd(PressCancel);

	bool UIPressCancel(iWidget* apWidget, const cGuiMessageData& aData);
	kGuiCallbackDeclarationEnd(UIPressCancel);

	bool ExitCallback(iWidget* apWidget, const cGuiMessageData& aData);
	kGuiCallbackDeclarationEnd(ExitCallback);
};

#endif // LUX_MAIN_MENU_ACHIEVEMENTS_H