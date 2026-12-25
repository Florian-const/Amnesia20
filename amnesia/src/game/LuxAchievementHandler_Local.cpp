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

#include "StdAfx.h"
#include "LuxBase.h"
#include "LuxConfigHandler.h"
#include "LuxDebugHandler.h"
#include "LuxAchievementHandler_Local.h"
#include "LuxMessageHandler.h"

 //-----------------------------------------------------------------------

 //////////////////////////////////////////////////////////////////////////
 // CONSTRUCTORS
 //////////////////////////////////////////////////////////////////////////

 //-----------------------------------------------------------------------

cLuxAchievementHandler_Local::cLuxAchievementHandler_Local() : iLuxUpdateable("cLuxAchievementHandler_Local")
{
	mlKeyDigits = 5;

	mpDefinitionsFile = NULL;
	mpProgressFile = NULL;

	ResetAllVariables();
}

//-----------------------------------------------------------------------

cLuxAchievementHandler_Local::~cLuxAchievementHandler_Local()
{
	ResetAllVariables();
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// PUBLIC METHODS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

void cLuxAchievementHandler_Local::Init(const tWString asDefinitionPath, const tWString asProgressPath)
{
	ResetAllVariables();

	cPlatform::CreateDirectories(asDefinitionPath);
	cPlatform::CreateDirectories(asProgressPath);

	const tWString sProgPath = asProgressPath + _W("prog.achiv");
	const tWString sDefPath = asDefinitionPath + _W("def.achiv");

	if (!cPlatform::FileExists(sProgPath)) 
	{
		cConfigFile CFG(sProgPath);
		CFG.SetInt("Progress", "Progress", 0);
		CFG.Save();
	}
	if (!cPlatform::FileExists(sDefPath)) 
	{
		cConfigFile CFG(sDefPath);
		CFG.SetInt("Definitions", "Definitions", 0);
		CFG.Save();
	}

	mpProgressFile = gpBase->LoadConfigFile(sProgPath, sProgPath, false, NULL);
	mpDefinitionsFile = gpBase->LoadConfigFile(sDefPath, sDefPath, false, NULL);

	if (!mpProgressFile || !mpDefinitionsFile) 
	{
		Log("Failed to load files for Achievement handler. Progress: %s Definitions: %s\n",
			cString::To8Char(sProgPath).c_str(),
			cString::To8Char(sDefPath).c_str());
		
		return;
	}

	Load();
}

//-----------------------------------------------------------------------

void cLuxAchievementHandler_Local::CreateAchievement(const tString& asName, bool abSilent)
{
	if (!mpDefinitionsFile) return;

	if(!abSilent)
	Log("  Creating Achievement: %s\n", asName.c_str());

	const tString sName = NormalizeName(asName);

	if (m_mapAchievementByName.count(sName)) return;

	bool bUnlocked = false;
	bool bJustUnlocked = false;
	int lKey =					GenerateAchievementKey();
	tString sIcon =				GenerateIconPath(sName);
	cGuiGfxElement* pIcon =		CreateIcon(sIcon);

	cLuxAchievement Achievement
					{
						sName, 
						bUnlocked, 
						lKey,
						bJustUnlocked,
						sIcon,
						pIcon
					};

	++mlAchievements;
	m_mapAchievementByName[sName] = lKey;
	m_mapAchievementByID[lKey] = Achievement;
	m_setOccupiedKeys.insert(lKey);
	mvAchievements.push_back(&m_mapAchievementByID[lKey]);

	const tString sLev = "Definitions";
	const tString sIdx = cString::ToString(mlAchievements);
	mpDefinitionsFile->SetString(	sLev, "Achievement_" + sIdx + "_Name",	sName);
	mpDefinitionsFile->SetInt(		sLev, "Achievement_" + sIdx + "_Key",	lKey);
	mpDefinitionsFile->SetInt(		sLev, "Definitions",					mlAchievements);
	mpDefinitionsFile->Save();
}

//-----------------------------------------------------------------------

void cLuxAchievementHandler_Local::UnlockAchievement(cLuxAchievement* apAchievement)
{
	if (!apAchievement) return;

	if (gpBase->DeveloperMode()|| gpBase->mpConfigHandler->mbLoadDebugMenu ||
		gpBase->mpDebugHandler->GetScriptDebugOn() || gpBase->mpDebugHandler->GetAllowQuickSave())
	{
		Log("Debugging achievement unlock: %s\n", apAchievement->msName.c_str());
		gpBase->mpMessageHandler->SetAchievementMessage(apAchievement->mpIcon);
		return;
	}

	if (apAchievement->mbUnlocked) return;
	if (!mpProgressFile) return;

	++mlProgress;
	apAchievement->mbUnlocked		= true;
	apAchievement->mbJustUnlocked	= true;
	mlLatestUnlocked = apAchievement->alKey;

	mpProgressFile->SetInt("Progress", "Achievement_" + cString::ToString(mlProgress), apAchievement->alKey);
	mpProgressFile->SetInt("Progress", "Progress", mlProgress);
	SaveProgress(true);

	gpBase->mpMessageHandler->SetAchievementMessage(apAchievement->mpIcon);

	////////////////////////
	// Unlock final
	if (gpBase->mpCustomStory || gpBase->mbGameFullConversion || apAchievement->msName == "insanity") return;

	for (const std::pair<int, cLuxAchievement>& achMap : m_mapAchievementByID)
	{
		const cLuxAchievement& achiv = achMap.second;

		if (achiv.msName == "insanity") continue;
		if (!achiv.mbUnlocked)			return;
	}

	UnlockAchievement(GetAchievement("Insanity"));
}

//////////////////////////////////////////////////////////////////////////
// GETTERS
//////////////////////////////////////////////////////////////////////////

cLuxAchievement* cLuxAchievementHandler_Local::GetAchievement(const tString& asName)
{
	tString s = NormalizeName(asName);
	std::map<tString, int>::iterator it = m_mapAchievementByName.find(s);

	if (it == m_mapAchievementByName.end())
	{
		Error("Achievement '%s' does not exist!\n", s.c_str());
		return NULL;
	}

	return GetAchievementByID(it->second);
}
cLuxAchievement* cLuxAchievementHandler_Local::GetAchievementByID(const int alID)
{
	std::map<int, cLuxAchievement>::iterator it = m_mapAchievementByID.find(alID);

	if (it == m_mapAchievementByID.end()) return NULL;

	return &it->second;
}
tString cLuxAchievementHandler_Local::GetAchievementName(cLuxAchievement* apAchievement)
{
	if (!apAchievement) return "";
	return apAchievement->msName;
}
int cLuxAchievementHandler_Local::GetAchievementKey(cLuxAchievement* apAchievement)
{
	if (!apAchievement) return 0;
	return apAchievement->alKey;
}
bool cLuxAchievementHandler_Local::GetAchievementUnlocked(cLuxAchievement* apAchievement)
{
	if (!apAchievement) return false;
	return apAchievement->mbUnlocked;
}
cGuiGfxElement* cLuxAchievementHandler_Local::GetAchievementIcon(cLuxAchievement* apAchievement)
{
	if (!apAchievement) return NULL;
	return apAchievement->mpIcon;
}

//-----------------------------------------------------------------------

float cLuxAchievementHandler_Local::GetAchievementValue(const int alKey)
{
	if (!mpProgressFile || !GetAchievementByID(alKey))
		return 0.0f;

	auto it = m_mapValues.find(alKey);

	if (it != m_mapValues.end())
		return it->second;

	return mpProgressFile->GetFloat("Values", "Value_" + cString::ToString(alKey), 0.0f);
}

bool cLuxAchievementHandler_Local::SetAchievementValue(const int alKey, float afValue)
{
	if (!mpProgressFile) return false;

	cLuxAchievement* pAchievement = GetAchievementByID(alKey);

	if (!pAchievement || pAchievement->mbUnlocked)
		return false;

	if (gpBase->mpCustomStory || gpBase->mbGameFullConversion)
		return false;

	if (gpBase->DeveloperMode() || gpBase->mpConfigHandler->mbLoadDebugMenu || gpBase->mpDebugHandler->GetScriptDebugOn() || gpBase->mpDebugHandler->GetAllowQuickSave())
		return false;

	m_mapValues[alKey] = afValue;

	return true;
}

void cLuxAchievementHandler_Local::SaveProgress(bool abForce)
{
	if (!mpProgressFile) return;

	if (!abForce && m_mapValues.empty())
		return;

	for (const auto& kv : m_mapValues)
	{
		mpProgressFile->SetFloat("Values", "Value_" + cString::ToString(kv.first), kv.second);
	}

	if (mpProgressFile->Save())
	{
		m_mapValues.clear();
	}
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// PRIVATE METHODS
//////////////////////////////////////////////////////////////////////////

const int cLuxAchievementHandler_Local::GenerateAchievementKey()
{
	int l;
	do 
	{
		l = cMath::RandRectl(
			(int)std::pow(10, mlKeyDigits  - 1),
			(int)std::pow(10, mlKeyDigits) - 1);

	} while (m_setOccupiedKeys.count(l));

	m_setOccupiedKeys.insert(l);
	return l;
}
tString cLuxAchievementHandler_Local::GenerateIconPath(const tString& sIconFileName)
{
	return cString::SetFileExt("achievements/" + sIconFileName, "jpg");
}
cGuiGfxElement* cLuxAchievementHandler_Local::CreateIcon(const tString& sIconFilePath)
{
	return gpBase->mpEngine->GetGui()->CreateGfxImage(sIconFilePath, eGuiMaterial_Diffuse);
}

//-----------------------------------------------------------------------

tString cLuxAchievementHandler_Local::NormalizeName(const tString& sName)
{	
	tString s = cString::ToLowerCase(sName);
	
	size_t i = 0;
	while ((i = s.find(' ', i)) != tString::npos) 
	{
		s[i] = '_';
		++i;
	}

	return s;
}

//-----------------------------------------------------------------------

void cLuxAchievementHandler_Local::Load()
{
	Log("\n -------- Loading local achievements ---------\n");

	mlAchievements = mpDefinitionsFile->GetInt("Definitions", "Definitions", 0);
	Log(" Loading %d achievements...\n", mlAchievements);

	// Load Definitions
	for (int i = 1; i <= mlAchievements; ++i)
	{
		tString sName =			NormalizeName(mpDefinitionsFile->GetString("Definitions", "Achievement_" + cString::ToString(i) + "_Name", ""));
		int lKey =				mpDefinitionsFile->GetInt("Definitions", "Achievement_" + cString::ToString(i) + "_Key", -1);
		tString sIcon =			GenerateIconPath(sName);
		cGuiGfxElement* pIcon = CreateIcon(sIcon);

		if (sName != "" && lKey != -1)
		{
			cLuxAchievement Achievement = 
							{ 
								sName, 
								false, 
								lKey,
								false,
								sIcon,
								pIcon
							};

			m_mapAchievementByID[lKey] = Achievement;
			m_mapAchievementByName[sName] = lKey;
			m_setOccupiedKeys.insert(lKey);
			mvAchievements.push_back(&m_mapAchievementByID[lKey]);
		}

		Log("\t%d. %s\n", i, sName.c_str());
	}

	// Load Progress
	const int lProg = mpProgressFile->GetInt("Progress", "Progress", 0);
	int lMatched = 0;
	mlLatestUnlocked = 0;

	for (int i = 1; i <= lProg; ++i)
	{
		const int lKey = mpProgressFile->GetInt("Progress", "Achievement_" + cString::ToString(i), -1);
		auto it = m_mapAchievementByID.find(lKey);
		if (lKey != -1 && 
			it != m_mapAchievementByID.end() && 
			!it->second.mbUnlocked)
		{
			it->second.mbUnlocked = true;
			mlLatestUnlocked = lKey;
			++lMatched;
		}
	}
	mlProgress = lMatched;

	if (lMatched != lProg)
	{
		int lOutIdx = 1;
		for (const auto& kv : m_mapAchievementByID)
		{
			const cLuxAchievement& a = kv.second;
			if (!a.mbUnlocked) continue;
			mpProgressFile->SetInt("Progress", "Achievement_" + cString::ToString(lOutIdx++), a.alKey);
		}
		mpProgressFile->SetInt("Progress", "Progress", lMatched);
		mpProgressFile->Save();
	}

	Log(" -------- Loading complete ---------\n\n");
}

//-----------------------------------------------------------------------

void cLuxAchievementHandler_Local::ResetAllVariables()
{
	SaveProgress();
	m_mapValues.clear();

	for (cLuxAchievement* Achievement : mvAchievements)
	{
		if (Achievement && Achievement->mpIcon)
		{
			gpBase->mpEngine->GetGui()->DestroyGfx(Achievement->mpIcon);
			Achievement->mpIcon = NULL;
		}
	}

	m_setOccupiedKeys.clear();
	m_mapAchievementByID.clear();
	m_mapAchievementByName.clear();
	mvAchievements.clear();

	mlProgress = 0;
	mlAchievements = 0;
	mlLatestUnlocked = 0;

	if (mpDefinitionsFile)
	{
		hplDelete(mpDefinitionsFile);
		mpDefinitionsFile = NULL;
	}
	if (mpProgressFile)
	{
		hplDelete(mpProgressFile);
		mpProgressFile = NULL;
	}

}

