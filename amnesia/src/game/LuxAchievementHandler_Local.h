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

#ifndef LUX_ACHIEVEMENT_HANDLER_LOCAL_H
#define LUX_ACHIEVEMENT_HANDLER_LOCAL_H

//----------------------------------------------

#include "LuxBase.h"
#include "LuxTypes.h"

//-------------------------------------------------

struct cLuxAchievement
{
	tString msName			= "";
	bool mbUnlocked			= false;
	int alKey				= 0;

	bool mbJustUnlocked		= false;

	tString msIconPath		= "";
	cGuiGfxElement* mpIcon	= NULL;
};

//-------------------------------------------------

class cLuxAchievementHandler_Local : public iLuxUpdateable
{
public:
	cLuxAchievementHandler_Local();
	~cLuxAchievementHandler_Local();
	
	void Init(const tWString asDefinitionPath, const tWString asProgressPath);

	void CreateAchievement(const tString& asName, bool abSilent = false);
	void UnlockAchievement(cLuxAchievement* apAchievement);
	
	cLuxAchievement* GetAchievement(const tString& asName);
	cLuxAchievement* GetAchievementByID(const int alID);
	const std::vector<cLuxAchievement*>& GetAchievementsVec() { return mvAchievements; }

	tString GetAchievementName(cLuxAchievement* apAchievement);
	int GetAchievementKey(cLuxAchievement* apAchievement);
	bool GetAchievementUnlocked(cLuxAchievement* apAchievement);
	cGuiGfxElement* GetAchievementIcon(cLuxAchievement* apAchievement);

	cLuxAchievement* GetLatestAchievement() { return mlLatestUnlocked > 0 ? GetAchievementByID(mlLatestUnlocked) : NULL; }

	float GetAchievementValue(const int alKey);
	bool SetAchievementValue(const int alKey, float afValue);
	void SaveProgress(bool abForce = false);

private:
	void Load();
	void ResetAllVariables();

	const int GenerateAchievementKey();
	tString GenerateIconPath(const tString& sIconFileName);
	cGuiGfxElement* CreateIcon(const tString& sIconFilePath);
	tString NormalizeName(const tString& sName);
	
	////////////////////
	// Variables
	int mlProgress;
	int mlAchievements;
	int mlKeyDigits;
	std::set<int>					m_setOccupiedKeys;
	std::map<int, cLuxAchievement>	m_mapAchievementByID;
	std::map<tString, int>			m_mapAchievementByName;
	std::vector<cLuxAchievement*>	mvAchievements;
	int mlLatestUnlocked;

	std::map<int, float> m_mapValues;

	////////////////////
	// Files
	cConfigFile* mpDefinitionsFile;
	cConfigFile* mpProgressFile;
};

#endif