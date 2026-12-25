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

#include "LuxScriptHandler.h"

#include "LuxMap.h"
#include "LuxPlayer.h"
#include "LuxPlayerHelpers.h"
#include "LuxMapHandler.h"
#include "LuxInputHandler.h"
#include "LuxInventory.h"
#include "LuxMoveState_Normal.h"
#include "LuxSaveHandler.h"
#include "LuxConfigHandler.h"
#include "LuxSavedGameTypes.h"
#include "LuxPlayerState.h"
#include "LuxMusicHandler.h"
#include "LuxDebugHandler.h"
#include "LuxJournal.h"
#include "LuxEffectHandler.h"
#include "LuxHelpFuncs.h"
#include "LuxMessageHandler.h"
#include "LuxCompletionCountHandler.h"
#include "LuxGlobalDataHandler.h"
#include "LuxHintHandler.h"
#include "LuxProgressLogHandler.h"
#include "LuxLoadScreenHandler.h"
#include "LuxInsanityHandler.h"
#include "LuxCredits.h"
#include "LuxDemoEnd.h"
#include "LuxPlayTimeTracker.h"

#include "LuxProp_Object.h"
#include "LuxProp_SwingDoor.h"
#include "LuxProp_Lamp.h"
#include "LuxProp_Lever.h"
#include "LuxProp_Wheel.h"
#include "LuxProp_MoveObject.h"
#include "LuxProp_Item.h"
#include "LuxProp_LevelDoor.h"
#include "LuxProp_Button.h"
#include "LuxProp_NPC.h"
#include "LuxProp_MultiSlider.h"
#include "LuxEnemy_ManPig.h"

#include "LuxArea_Sticky.h"

#include "LuxEnemy.h"
#include "LuxEnemyPathfinder.h"
#include "LuxItemType.h"

#include "LuxInteractConnections.h"

#include "LuxAchievementHandler_Local.h"



//////////////////////////////////////////////////////////////////////////
// CONSTRUCTORS
//////////////////////////////////////////////////////////////////////////

int cLuxScriptHandler::mlRopeIdCount =0;


string gsScriptNull="";
string gsHexCol = "";

//-----------------------------------------------------------------------

cLuxScriptHandler::cLuxScriptHandler() : iLuxUpdateable("LuxScriptHandler")
{
	mpLowLevelSystem = gpBase->mpEngine->GetSystem()->GetLowLevel();
	
	InitScriptFunctions();
}

//-----------------------------------------------------------------------

cLuxScriptHandler::~cLuxScriptHandler()
{
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// PUBLIC METHODS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------


void cLuxScriptHandler::OnStart()
{
	
}

//-----------------------------------------------------------------------


void cLuxScriptHandler::Reset()
{

}

//-----------------------------------------------------------------------

void cLuxScriptHandler::Update(float afTimeStep)
{
}

//-----------------------------------------------------------------------


void cLuxScriptHandler::OnDraw(float afFrameTime)
{
	
}


//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// PRIVATE METHODS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------



//-----------------------------------------------------------------------


//////////////////////////////////////////////////////////////////////////
// SCRIPT FUNCTION HELPERS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

void cLuxScriptHandler::AddFunc(void* apFuncPtr, const cScriptFuncDefinition& aDefinition)
{
	mpLowLevelSystem->AddScriptFunc(aDefinition, apFuncPtr);
}

//-----------------------------------------------------------------------

void cLuxScriptHandler::CreateScriptFiles()
{
	CreateFuncDefinitionFile();
	CreateFuncSnippetFile();
}

//-----------------------------------------------------------------------

static void RemoveGeneratedFile(const tWString& asFilePath)
{
	if (!cPlatform::FileExists(asFilePath))
	{
		return;
	}
	cPlatform::RemoveFile(asFilePath);
}

void cLuxScriptHandler::CreateFuncDefinitionFile()
{
	const tWString sDir = cString::AddSlashAtEndW(cPlatform::GetWorkingDir(), _W('\\')) + _W("scripts");

	const tWString sFilePath = cString::AddSlashAtEndW(sDir, _W('\\')) + _W("as.predefined");

	if (gpBase->mpConfigHandler->mbGenerateAngelScriptPredefined)
	{
		if (!mpLowLevelSystem->WriteScriptPredefined(sDir))
		{
			Error("Failed to generate as.predefined in '%s'\n", cString::To8Char(sDir).c_str());
		}
	}
	else
	{
		RemoveGeneratedFile(sFilePath);
	}
}

void cLuxScriptHandler::CreateFuncSnippetFile()
{
	const tWString sDir = cString::AddSlashAtEndW(cPlatform::GetWorkingDir(), _W('\\')) + _W("scripts");
	const tWString sSnippetPath = cString::AddSlashAtEndW(sDir, _W('\\')) + _W("hpl20.code-snippets");
	const tWString sApiJsonPath = cString::AddSlashAtEndW(sDir, _W('\\')) + _W("hpl20-script-api.json");

	/////////////////////
	// VS Code snippets
	if (gpBase->mpConfigHandler->mbGenerateCodeSnippets)
	{
		if (!mpLowLevelSystem->WriteScriptSnippets(sDir, false))
		{
			Error("Failed to generate code snippets in '%s'\n", cString::To8Char(sDir).c_str());
		}
	}
	else
	{
		RemoveGeneratedFile(sSnippetPath);
	}

	/////////////////////
	// Extension API
	if (gpBase->mpConfigHandler->mbGenerateScriptApiJson)
	{
		if (!mpLowLevelSystem->WriteScriptSnippets(sDir, true))
		{
			Error("Failed to generate script API JSON in '%s'\n", cString::To8Char(sDir).c_str());
		}
	}
	else
	{
		RemoveGeneratedFile(sApiJsonPath);
	}
}

//-----------------------------------------------------------------------

static bool GetWildcardMatch(const tString& asString, const tString& asPattern)
{
	tStringVec vStringSections;
	tString sSeparator = "*";
	cString::GetStringVec(asPattern, vStringSections, &sSeparator);

	int lLastPos = -1;
	for (size_t i = 0; i < vStringSections.size(); ++i)
	{
		int lPos = cString::GetFirstStringPos(asString, vStringSections[i]);
		if (lPos <= lLastPos)
		{
			return false;
		}
		lLastPos = lPos;
	}
	return true;
}

//-----------------------------------------------------------------------

static float WrapHue(float afHue)
{
	while (afHue < 0.0f) afHue += 360.0f;
	while (afHue >= 360.0f) afHue -= 360.0f;
	return afHue;
}

//-----------------------------------------------------------------------

static iLuxArea* ToArea(iLuxEntity *apEntity)
{
	return static_cast<iLuxArea*>(apEntity);
}

static cLuxArea_Sticky* ToStickyArea(iLuxEntity *apEntity)
{
	return static_cast<cLuxArea_Sticky*>(apEntity);
}

static iLuxProp* ToProp(iLuxEntity *apEntity)
{
	return static_cast<iLuxProp*>(apEntity);
}

static cLuxProp_Object* ToObject(iLuxEntity *apEntity)
{
	return static_cast<cLuxProp_Object*>(apEntity);
}

static cLuxProp_Lamp* ToLamp(iLuxEntity *apEntity)
{
	return static_cast<cLuxProp_Lamp*>(apEntity);
}
static cLuxProp_SwingDoor* ToSwingDoor(iLuxEntity *apEntity)
{
	return static_cast<cLuxProp_SwingDoor*>(apEntity);
}
static cLuxProp_Lever* ToLever(iLuxEntity *apEntity)
{
	return static_cast<cLuxProp_Lever*>(apEntity);
}
static cLuxProp_Wheel* ToWheel(iLuxEntity *apEntity)
{
	return static_cast<cLuxProp_Wheel*>(apEntity);
}
static cLuxProp_MoveObject* ToMoveObject(iLuxEntity *apEntity)
{
	return static_cast<cLuxProp_MoveObject*>(apEntity);
}
static iLuxEnemy* ToEnemy(iLuxEntity *apEntity)
{
	return static_cast<iLuxEnemy*>(apEntity);
}
static cLuxEnemy_ManPig* ToManPig(iLuxEntity *apEntity)
{
	return dynamic_cast<cLuxEnemy_ManPig*>(apEntity);
}
static cLuxProp_LevelDoor* ToLevelDoor(iLuxEntity *apEntity)
{
	return static_cast<cLuxProp_LevelDoor*>(apEntity);
}
static cLuxProp_Button* ToButton(iLuxEntity *apEntity)
{
	return static_cast<cLuxProp_Button*>(apEntity);
}

static cLuxProp_NPC* ToNPC(iLuxEntity *apEntity)
{
	return static_cast<cLuxProp_NPC*>(apEntity);
}

static cLuxProp_MultiSlider* ToMultiSlider(iLuxEntity *apEntity)
{
	return static_cast<cLuxProp_MultiSlider*>(apEntity);
}

static cLuxProp_Item* ToItem(iLuxEntity* apEntity)
{
	return static_cast<cLuxProp_Item*>(apEntity);
}

//-----------------------------------------------------------------------

bool cLuxScriptHandler::GetEntities(const tString& asName,tLuxEntityList &alstEntities, eLuxEntityType aType, int alSubType)
{
	cLuxMap *pMap = gpBase->mpMapHandler->GetCurrentMap();
	if(pMap==NULL)
	{
		Error("GetEntities(..) failed! No map was set!\n");
		return false;
	}

	///////////////////
	// Exact match
	if(cString::CountCharsInString(asName,"*")==0)
	{
		iLuxEntity *pEntity = pMap->GetEntityByName(asName,aType, alSubType);
		if(pEntity==NULL)
		{
			Warning("Entity '%s' with type %d and subtype %d does not exist!\n", asName.c_str(), aType, alSubType);
			return false;
		}
		        
		alstEntities.push_back(pEntity);
	}
	///////////////////
	// Wild card
	else
	{
        cLuxEntityIterator it = pMap->GetEntityIterator();
		while(it.HasNext())
		{
			iLuxEntity *pEntity = it.Next();
			if(	LuxIsCorrectType(pEntity,aType, alSubType) && 
				GetWildcardMatch(pEntity->GetName(), asName))
			{
				alstEntities.push_back(pEntity);	
			}
		}

		if(alstEntities.empty())
		{
			Log("GetEntities(..): No entities with string '%s' found.\n", asName.c_str());
			return false;
		}
	}

	return true;
}

//-----------------------------------------------------------------------

iLuxEntity* cLuxScriptHandler::GetEntity(const tString& asName, eLuxEntityType aType, int alSubType)
{
	cLuxMap *pMap = gpBase->mpMapHandler->GetCurrentMap();
	if(pMap==NULL)
	{
		Error("GetEntity(..) failed! No map was set!\n");
		return NULL;
	}


	iLuxEntity *pEntity = pMap->GetEntityByName(asName);
	if(pEntity==NULL)
	{
		Warning("Entity '%s' does not exist!\n", asName.c_str());
		return NULL;
	}

	if(LuxIsCorrectType(pEntity,aType, alSubType)==false)
	{
		Warning("Entity '%s' is not correct type! (%d %d)\n", asName.c_str(), aType, alSubType);
		return NULL;
	}

	return pEntity;
}

//-----------------------------------------------------------------------

iPhysicsBody* cLuxScriptHandler::GetBodyInEntity(iLuxEntity* apEntity, const tString& asName)
{
	if(apEntity == NULL){
		return NULL;
	}
	if(apEntity->GetBodyNum()==0){
		Error("Entity '%s' contains no bodies!\n",apEntity->GetName().c_str());
		return NULL;
	}

	iPhysicsBody *pBody = NULL;
	
	if(asName != "" && apEntity->GetBodyNum()>1)
	{
		for(int i= 0; i < apEntity->GetBodyNum(); ++i)
		{
			tString sBodyName = cString::Sub(apEntity->GetBody(i)->GetName(), (int)apEntity->GetName().size() +1);
			if(sBodyName == asName){
				pBody = apEntity->GetBody(i);
				break;
			}
		}
	}
	else
	{
		pBody = apEntity->GetBody(0);
	}

	if(pBody==NULL)
	{
		Error("Body '%s' could not be found in entity '%s'!\n",asName.c_str(),apEntity->GetName().c_str());
	}

	return pBody;
}

//-----------------------------------------------------------------------

#define BEGIN_SET_PROPERTY(aType, aSubType)\
	tLuxEntityList lstEntities;\
	if(GetEntities(asName, lstEntities,aType, aSubType)==false) return;\
	for(tLuxEntityListIt it = lstEntities.begin(); it != lstEntities.end(); ++it)\
	{\
	iLuxEntity *pEntity = *it;

#define END_SET_PROPERTY }

//-----------------------------------------------------------------------

void cLuxScriptHandler::InitScriptFunctions()
{
	mpLowLevelSystem->ClearScriptPredefinedDeclarations();

	AddFunc((void*)Print, cScriptFuncDefinition(
		"void Print(string &in asString)",
		"Prints a string to the log file (hpl.LOG).",
		{ "The string to print." }));

	AddFunc((void*)AddDebugMessage, cScriptFuncDefinition(
		"void AddDebugMessage(string &in asString, bool abCheckForDuplicates)",
		"Prints a line of text to the debug console at the bottom left of the screen.",
		{ "The string to print.", "If true, same strings won't print twice." }));

	AddFunc((void*)ProgLog, cScriptFuncDefinition(
		"void ProgLog(string &in asLevel, string &in asMessage)",
		"Prints an entry to the ProgLog (progression log).",
			{	"Can be 'Low', 'Medium' or 'High'. It's a tag which appears in each log entry, for event prioritising.",
				"The custom message to be printed to the log." },
					"The messages in the ProgLog file are sorted by time elapsed since a map was loaded.\n"
					"ProgLog is a file created in the MainSaveFolder.\n"
					"It logs certain events and player actions for the purpose of documenting a tester's playstyle."));

	AddFunc((void*)ScriptDebugOn, cScriptFuncDefinition(
		"bool ScriptDebugOn()", "Returns whether the debug mode is enabled.",
			tStringVec(),
				"Requires toggling ScriptDebugOn in user_settings.CFG."));

	AddFunc((void*)CreateAchievement, cScriptFuncDefinition(
		"void CreateAchievement(string &in asAchievement)",
		"Creates an achievement.",
			{ "Name of the achievement.\nUsed for both the image name and language entry." }));

	AddFunc((void*)UnlockAchievement, cScriptFuncDefinition(
		"void UnlockAchievement(string &in asAchievement)",
		"Unlocks a created achievement.",
			{ "Name of the achievement to unlock." }));

	AddFunc((void*)GetAchievementKey, cScriptFuncDefinition(
		"int GetAchievementKey(string &in asAchievement)",
		"Returns the randomly generated key for a created achievement.",
			{ "Name of the achievement to get the key for." }));

	AddFunc((void*)GetAchievementUnlocked, cScriptFuncDefinition(
		"bool GetAchievementUnlocked(string &in asAchievement)",
		"Returns whether an achievement is unlocked.",
			{ "Name of the achievement." }));

	AddFunc((void*)GetDifficulty, cScriptFuncDefinition(
		"int GetDifficulty()",
		"Returns the current difficulty from 1 to 3."));

	AddFunc((void*)GetDifficultyString, cScriptFuncDefinition(
		"string& GetDifficultyString()",
		"Returns the current difficulty from easy, normal, to hard."));

	AddFunc((void*)SetDifficulty, cScriptFuncDefinition(
		"void SetDifficulty(int alDifficulty)",
		"Sets the current difficulty.",
			{ "Difficulty to set from 1 to 3." }));

	AddFunc((void*)SetDifficultyString, cScriptFuncDefinition(
		"void SetDifficultyString(string &in asDifficulty)",
		"Sets the current difficulty.",
			{ "Difficulty to set from 'easy', 'normal', to 'hard'." }));

	AddFunc((void*)RandFloat, cScriptFuncDefinition(
		"float RandFloat(float afMin, float afMax)",
		"Generates a random float.",
			{ "Minimum value.", "Maximum value." }));

	AddFunc((void*)RandInt, cScriptFuncDefinition(
		"int RandInt(int alMin, int alMax)",
		"Generates a random int.",
			{ "Minimum value.", "Maximum value." },
				"The maximum value is inclusive."));

	AddFunc((void*)RandSetSeed, cScriptFuncDefinition(
		"void RandSetSeed(int alSeed)",
		"Sets the seed for rand functions.",
			{ "The seed." }));

	AddFunc((void*)StringContains, cScriptFuncDefinition(
		"bool StringContains(string &in asString, string &in asSubString)",
		"Returns whether a string contains the specified string.",
			{ "The string to check within.", "The string to search for." }));

	AddFunc((void*)StringSub, cScriptFuncDefinition(
		"string& StringSub(string &in asString, int alStart, int alCount)",
		"Returns the substring in a string.",
			{ "The string.", "Starting character of the string, with 0 being the first character.", "Amount of characters." }));

	const tString sParamFuncToCall = "The name of the function to call.";

	AddFunc((void*)AddTimer, cScriptFuncDefinition(
		"void AddTimer(string &in asName, float afTime, string &in asFunction)",
		"Creates a timer which calls a function when it expires.",
			{ "The name of the timer.", "Time in seconds.", sParamFuncToCall },
				"Callback: void YourFunctionName(string &in asTimer)."));

	AddFunc((void*)RemoveTimer, cScriptFuncDefinition(
		"void RemoveTimer(string &in asName)",
		"Removes a running timer.",
			{ "Name of the timer to remove." }));

	AddFunc((void*)GetTimerTimeLeft, cScriptFuncDefinition(
		"float GetTimerTimeLeft(string &in asName)",
		"Returns the time left on a timer.",
			{ "Name of the timer." }));

	//////////////////////////////////////////////////
	// Script Variables

	tStringVec vVarParams = { "Variable name.", "Variable value." };
	const tString sVarRemark = "Local variables can only be accessed by the script file that created them.";

	AddFunc((void*)SetLocalVarInt, cScriptFuncDefinition(
		"void SetLocalVarInt(string &in asName, int alVal)",
		"Sets a local integer variable.", vVarParams, sVarRemark));

	AddFunc((void*)SetLocalVarFloat, cScriptFuncDefinition(
		"void SetLocalVarFloat(string &in asName, float afVal)",
		"Sets a local float variable.", vVarParams, sVarRemark));

	AddFunc((void*)SetLocalVarString, cScriptFuncDefinition(
		"void SetLocalVarString(string &in asName, string &in asVal)",
		"Sets a local string variable.", vVarParams, sVarRemark));

	AddFunc((void*)SetGlobalVarInt, cScriptFuncDefinition(
		"void SetGlobalVarInt(string &in asName, int alVal)",
		"Sets a global integer variable.", vVarParams));
	AddFunc((void*)SetGlobalVarFloat, cScriptFuncDefinition(
		"void SetGlobalVarFloat(string &in asName, float afVal)",
		"Sets a global float variable.", vVarParams));
	AddFunc((void*)SetGlobalVarString, cScriptFuncDefinition(
		"void SetGlobalVarString(string &in asName, string &in asVal)",
		"Sets a global string variable.", vVarParams));

	vVarParams[1] = "Value to add.";

	AddFunc((void*)AddLocalVarInt, cScriptFuncDefinition(
		"void AddLocalVarInt(string &in asName, int alVal)",
		"Adds to a local integer variable.", vVarParams, sVarRemark));

	AddFunc((void*)AddLocalVarFloat, cScriptFuncDefinition(
		"void AddLocalVarFloat(string &in asName, float afVal)",
		"Adds to a local float variable.", vVarParams, sVarRemark));

	AddFunc((void*)AddLocalVarString, cScriptFuncDefinition(
		"void AddLocalVarString(string &in asName, string &in asVal)",
		"Adds to a local string variable.", vVarParams, sVarRemark));

	AddFunc((void*)AddGlobalVarInt, cScriptFuncDefinition(
		"void AddGlobalVarInt(string &in asName, int alVal)",
		"Adds to a global integer variable.", vVarParams));
	AddFunc((void*)AddGlobalVarFloat, cScriptFuncDefinition(
		"void AddGlobalVarFloat(string &in asName, float afVal)",
		"Adds to a global float variable.", vVarParams));
	AddFunc((void*)AddGlobalVarString, cScriptFuncDefinition(
		"void AddGlobalVarString(string &in asName, string &in asVal)",
		"Adds to a global string variable.", vVarParams));

	vVarParams.pop_back();

	AddFunc((void*)GetLocalVarInt, cScriptFuncDefinition(
		"int GetLocalVarInt(string &in asName)",
		"Returns the value of a local integer variable.", vVarParams, sVarRemark));

	AddFunc((void*)GetLocalVarFloat, cScriptFuncDefinition(
		"float GetLocalVarFloat(string &in asName)",
		"Returns the value of a local float variable.", vVarParams, sVarRemark));

	AddFunc((void*)GetLocalVarString, cScriptFuncDefinition(
		"string& GetLocalVarString(string &in asName)",
		"Returns the value of a local string variable.", vVarParams, sVarRemark));

	AddFunc((void*)GetGlobalVarInt, cScriptFuncDefinition(
		"int GetGlobalVarInt(string &in asName)",
		"Returns the value of a global integer variable.", vVarParams));

	AddFunc((void*)GetGlobalVarFloat, cScriptFuncDefinition(
		"float GetGlobalVarFloat(string &in asName)",
		"Returns the value of a global float variable.", vVarParams));

	AddFunc((void*)GetGlobalVarString, cScriptFuncDefinition(
		"string& GetGlobalVarString(string &in asName)",
		"Returns the value of a global string variable.", vVarParams));


	AddFunc((void*)StartCredits, cScriptFuncDefinition(
		"void StartCredits(string &in asMusic, bool abLoopMusic, string &in asTextCat, string &in asTextEntry, int alEndNum)",
		"Starts the end credits screen.",
		{ "The music to play including the file extension.",
			"Whether the music should loop.", "Language category.",
			"Language entry.",
			"Values 0-2 will display secret codes." }));

	AddFunc((void*)AddKeyPart, cScriptFuncDefinition(
		"void AddKeyPart(int alKeyPart)", 
		"Sets the secret key displayed to the player after the credits.", 
		{ "Decimal number that will be displayed as a Base36 key." }, 
		"Call right before starting credits. "));

	AddFunc((void*)StartDemoEnd, cScriptFuncDefinition(
		"void StartDemoEnd()",
		"Shows the demo end screen.",
			tStringVec(),
				"Properties are defined inside 'demo.CFG'. Language entries use the 'Demo' category."));

	AddFunc((void*)AutoSave, cScriptFuncDefinition("void AutoSave()", "Creates an auto save file."));

	AddFunc((void*)CheckPoint, cScriptFuncDefinition(
		"void CheckPoint(string &in asName, string &in asStartPos, string &in asCallback, string &in asDeathHintCat, string &in asDeathHintEntry)",
		"Sets a checkpoint.",
		{ "The internal name.",
			"PlayerStart area to respawn the player at.",
			sParamFuncToCall,
			"Language category for the death hint.",
			"Language entry for the death hint." },
		"Callback: void YourFunctionName(string &in asName, int alCount).\nCount is 0 on the first checkpoint load."));

	AddFunc((void*)ChangeMap, cScriptFuncDefinition(
		"void ChangeMap(string &in asMapName, string &in asStartPos, string &in asStartSound, string &in asEndSound)",
		"Changes the map after a fade out.",
		{ "Map file to load.",
			"PlayerStart area to place the player at on load.",
			"The sound that is played when the change starts.",
			"The sound that is played when the new map is loaded." }));

	AddFunc((void*)ClearSavedMaps, cScriptFuncDefinition(
		"void ClearSavedMaps()",
		"Clears save information about previous maps and makes the next save file smaller.",
			tStringVec(),
				"To be used when the player cannot return to previous maps."));

	AddFunc((void*)GetCurrentMapName, cScriptFuncDefinition(
		"string& GetCurrentMapName()",
		"Returns the file name of the current map.",
			tStringVec(),
				"Does not include the file extension."));

	AddFunc((void*)CreateDataCache, cScriptFuncDefinition(
		"void CreateDataCache()",
		"Caches textures and models for faster reload times.",
			tStringVec(),
				"Pair with DestroyDataCache()."));

	AddFunc((void*)DestroyDataCache, cScriptFuncDefinition(
		"void DestroyDataCache()",
		"Destroys textures and models cache when no longer needed."));

	AddFunc((void*)SetMapDisplayNameEntry, cScriptFuncDefinition(
		"void SetMapDisplayNameEntry(string &in asNameEntry)",
		"Sets the map name shown in save file names.",
			{ "The language entry. Category is 'Levels'." }));

	const tString sParamActiveInactive	= "True: active. False: inactive.";
	const tString sParamEnableDisable	= "True: enabled. False: disabled.";
	const tString sParamDisableEnable	= "True: disabled. False: enabled.";
	const tString sParamFadeDur			= "The duration of the fade.";

	AddFunc((void*)SetSkyBoxActive, cScriptFuncDefinition(
		"void SetSkyBoxActive(bool abActive)",
		"Toggles skybox.",
			{ sParamActiveInactive }));

	AddFunc((void*)SetSkyBoxTexture, cScriptFuncDefinition(
		"void SetSkyBoxTexture(string &in asTexture)",
		"Sets a skybox texture.",
			{ "The texture file." }));

	const tStringVec vParamRGBA = { "Red value.", "Green value.", "Blue value.", "Alpha value." };
	const tString sParamHex = "Hexadecimal color code.";

	AddFunc((void*)SetSkyBoxColor, cScriptFuncDefinition(
		"void SetSkyBoxColor(float afR, float afG, float afB, float afA)",
		"Sets the skybox color.", vParamRGBA));

	AddFunc((void*)SetSkyBoxColorHex, cScriptFuncDefinition(
		"void SetSkyBoxColorHex(string &in asHexColor)",
		"Sets the skybox color.",
			{ sParamHex }));

	AddFunc((void*)FadeSkyBoxColor, cScriptFuncDefinition(
		"void FadeSkyBoxColor(float afR, float afG, float afB, float afA, float afDuration)",
		"Fades the skybox color.",
			{ vParamRGBA[0], vParamRGBA[1], vParamRGBA[2], vParamRGBA[3], sParamFadeDur }));

	AddFunc((void*)FadeSkyBoxColorHex, cScriptFuncDefinition(
		"void FadeSkyBoxColorHex(string &in asHexColor, float afDuration)",
		"Fades the skybox color.",
			{ sParamHex, "The duration of the fade." }));

	AddFunc((void*)GetSkyboxColorA, cScriptFuncDefinition("float GetSkyboxColorA()", "Returns the Alpha in skybox color."));
	AddFunc((void*)GetSkyboxColorR, cScriptFuncDefinition("float GetSkyboxColorR()", "Returns the Red in skybox color."));
	AddFunc((void*)GetSkyboxColorG, cScriptFuncDefinition("float GetSkyboxColorG()", "Returns the Green in skybox color."));
	AddFunc((void*)GetSkyboxColorB, cScriptFuncDefinition("float GetSkyboxColorB()", "Returns the Blue in skybox color."));

	AddFunc((void*)SetFogActive, cScriptFuncDefinition(
		"void SetFogActive(bool abActive)",
		"Toggles global fog.",
			{ sParamActiveInactive }));

	AddFunc((void*)SetFogColor, cScriptFuncDefinition(
		"void SetFogColor(float afR, float afG, float afB, float afA)",
		"Sets global fog color.", vParamRGBA));

	AddFunc((void*)SetFogColorHex, cScriptFuncDefinition(
		"void SetFogColorHex(string &in asHexColor)",
		"Sets global fog color.",
			{ sParamHex }));

	AddFunc((void*)FadeFogColor, cScriptFuncDefinition(
		"void FadeFogColor(float afR, float afG, float afB, float afA, float afDuration)",
		"Fades global fog color.",
			{ vParamRGBA[0], vParamRGBA[1], vParamRGBA[2], vParamRGBA[3], sParamFadeDur }));

	AddFunc((void*)FadeFogColorHex, cScriptFuncDefinition(
		"void FadeFogColorHex(string &in asHexColor, float afDuration)",
		"Fades global fog color.",
			{ sParamHex, "The duration of the fade." }));

	const tStringVec vHSBParams = { "The hue. -1.0f preserves the current hue. " ,
								"The saturation amount. -1.0f preserves the current saturation." ,
								"The brightness. -1.0f preserves the current brightness." };

	AddFunc((void*)SetFogColorHSB, cScriptFuncDefinition(
		"void SetFogColorHSB(float afHue, float afSaturation, float afBrightness)",
		"Sets global fog color.",
			{ vHSBParams[0], vHSBParams[1] ,vHSBParams[2]}));

	AddFunc((void*)FadeFogColorHSB, cScriptFuncDefinition(
		"void FadeFogColorHSB(float afHue, float afSaturation, float afBrightness, float afDuration)",
		"Fades global fog color.",
			{ vHSBParams[0], vHSBParams[1] ,vHSBParams[2],  "The duration of the fade."}));

	const tStringVec vFogPropsParams =
	{
		"How many meters from the camera should the fog begin.",
		"How many meters from the camera should the fog reach full thickness.",
		"The amount by which the thickness increases.",
		"Whether to skip rendering objects occluded by thick fog."
	};

	AddFunc((void*)SetFogProperties, cScriptFuncDefinition(
		"void SetFogProperties(float afStart, float afEnd, float afFalloffExp, bool abCulling)",
		"Sets global fog properties.", vFogPropsParams));

	AddFunc((void*)FadeFogProperties, cScriptFuncDefinition(
		"void FadeFogProperties(float afStart, float afEnd, float afFalloffExp, float afDuration)",
		"Fades global fog properties.",
			{ vFogPropsParams[0],vFogPropsParams[1], vFogPropsParams[2], sParamFadeDur }));

	AddFunc((void*)GetFogStart, cScriptFuncDefinition("float GetFogStart()", "Returns the Start in global fog properties."));
	AddFunc((void*)GetFogEnd, cScriptFuncDefinition("float GetFogEnd()", "Returns the End in global fog properties."));
	AddFunc((void*)GetFogFalloffExp, cScriptFuncDefinition("float GetFogFalloffExp()", "Returns the FalloffExp in global fog properties."));
	AddFunc((void*)GetFogColorA, cScriptFuncDefinition("float GetFogColorA()", "Returns the Alpha in global fog color."));
	AddFunc((void*)GetFogColorR, cScriptFuncDefinition("float GetFogColorR()", "Returns the Red in global fog color."));
	AddFunc((void*)GetFogColorG, cScriptFuncDefinition("float GetFogColorG()", "Returns the Green in global fog color."));
	AddFunc((void*)GetFogColorB, cScriptFuncDefinition("float GetFogColorB()", "Returns the Blue in global fog color."));
	AddFunc((void*)GetFogHue, cScriptFuncDefinition("float GetFogHue()", "Returns the Hue in global fog color."));
	AddFunc((void*)GetFogSaturation, cScriptFuncDefinition("float GetFogSaturation()", "Returns the Saturation in global fog color."));
	AddFunc((void*)GetFogBrightness, cScriptFuncDefinition("float GetFogBrightness()", "Returns the Brightness in global fog color."));

	const tString sParamEffectStr = "The intensity of the effect.";
	const tString sParamEffectSpd = "The speed of the fade.";

	AddFunc((void*)FadeColorBalance, cScriptFuncDefinition(
		"void FadeColorBalance(string &in asTexture1D, float afStrength, float afDuration)",
		"Fades global color balance.",
			{ "The texture file.", sParamEffectStr, sParamFadeDur }));

	AddFunc((void*)SetupLoadScreen, cScriptFuncDefinition(
		"void SetupLoadScreen(string &in asTextCat, string &in asTextEntry, int alRandomNum, string &in asImageFile)",
		"Sets loading screen shown when changing maps.",
		{ "The language category of the loading text.",
			"The language entry.",
			"Values above 1, add a suffix to the entry randomized between 1 and alRandomNum.",
			"The image to be shown." }));
	
	AddFunc((void*)SetupOneShotLoadScreen, cScriptFuncDefinition(
		"void SetupOneShotLoadScreen(string &in asTextCat, string &in asTextEntry, string &in asImageFile)",
		"Forces the next load screen without affecting the ordering of properly set up load screens.",
		{ "The language category of the loading text.",
			"The language entry.",
			"The image to be shown." }));

	AddFunc((void*)FadeIn, cScriptFuncDefinition(
		"void FadeIn(float afTime)",
		"Fades screen from black.",
			{ sParamFadeDur }));

	AddFunc((void*)FadeOut, cScriptFuncDefinition(
		"void FadeOut(float afTime)",
		"Fades screen to black.",
			{ sParamFadeDur }));

	AddFunc((void*)FadeImageTrailTo, cScriptFuncDefinition(
		"void FadeImageTrailTo(float afAmount, float afSpeed)",
		"Fades the image trail post effect.",
			{ sParamEffectStr, sParamEffectSpd }));

	AddFunc((void*)FadeSepiaColorTo, cScriptFuncDefinition(
		"void FadeSepiaColorTo(float afAmount, float afSpeed)",
		"Fades the sepia post effect.",
			{ sParamEffectStr, sParamEffectSpd }));

	AddFunc((void*)FadeRadialBlurTo, cScriptFuncDefinition(
		"void FadeRadialBlurTo(float afSize, float afSpeed)",
		"Fades the radial blur post effect.",
			{ sParamEffectStr, sParamEffectSpd }));

	AddFunc((void*)SetRadialBlurStartDist, cScriptFuncDefinition(
		"void SetRadialBlurStartDist(float afStartDist)",
		"Sets the start distance for the radial blur post effect.",
			{ "Distance from the center of the screen at which the blur begins." },
				"0.0 is the center. 1.0 is the left/right screen edge."));

	AddFunc((void*)StartEffectFlash, cScriptFuncDefinition(
		"void StartEffectFlash(float afFadeIn, float afWhite, float afFadeOut)",
		"Fades screen to white.",
		{ "The duration of the fade to white.",
			"1.0f is fully white.",
			"The duration of the fade from white." }));

	AddFunc((void*)StartEffectEmotionFlash, cScriptFuncDefinition(
		"void StartEffectEmotionFlash(string &in asTextCat, string &in asTextEntry, string &in asSound)",
		"Starts the emotion flash effect.",
		{ "The language category.",
			"The language entry.",
			"Sound to play on start." }));

	AddFunc((void*)SetInDarknessEffectsActive, cScriptFuncDefinition(
		"void SetInDarknessEffectsActive(bool abX)",
		"Toggles the presence of night vision and sanity drain while in darkness.",
			{ sParamActiveInactive }));

	AddFunc((void*)GetPlayerInDarkness, cScriptFuncDefinition("bool GetPlayerInDarkness()", "Returns whether the player is in darkness."));

	AddFunc((void*)AddEffectVoice, cScriptFuncDefinition(
		"void AddEffectVoice(string &in asVoiceFile, string &in asEffectFile, string &in asTextCat, string &in asTextEntry, bool abUsePosition, string &in asPosEntity, float afMinDistance, float afMaxDistance)",
		"Adds a voice and a sound effect to play in sequence.",
		{ "The voice sound file.",
			"The sound effect sound file.",
			"The language category.",
			"The language entry.",
			"Whether to play the sound in 3D (emit from an entity).",
			"The entity that emits the voice and effect sound. Can be empty.",
			"Distance at which the voice and effect sounds are heard at maximum volume.",
			"Distance beyond which the voice and effect sounds are no longer audible." },
				"The EffectVoiceOverCallback is not called until all EffectVoices have finished playing."));

	AddFunc((void*)StopAllEffectVoices, cScriptFuncDefinition(
		"void StopAllEffectVoices(float afFadeOutTime)",
		"Stops all voices and calls the EffectVoiceOverCallback.",
			{ "The duration of the volume fade-out." }));

	AddFunc((void*)GetEffectVoiceActive, cScriptFuncDefinition("bool GetEffectVoiceActive()", "Returns whether EffectVoices are still active."));

	AddFunc((void*)SetEffectVoiceOverCallback, cScriptFuncDefinition(
		"void SetEffectVoiceOverCallback(string &in asFunc)",
		"Sets a function that will be called when all EffectVoices finish playing.",
			{ "The name of the callback function." },
				"Callback: void YourFunctionName()."));

	AddFunc((void*)StartScreenShake, cScriptFuncDefinition(
		"void StartScreenShake(float afAmount, float afTime, float afFadeInTime, float afFadeOutTime)",
		"Shakes the screen.",
		{ sParamEffectStr,
			"Duration of the shake effect.",
			"Effect intensity fade-in duration.",
			"Effect intensity fade-out duration." }));

	AddFunc((void*)ShowScreenImage, cScriptFuncDefinition(
		"void ShowScreenImage(string &in asImageName, float afX, float afY, float afScale, bool abUseRelativeCoordinates, float afDuration, float afFadeIn, float afFadeOut)",
		"Shows an image on screen.",
		{ "Image file name.",
			"Horizontal position of the image.", "Vertical position of the image.",
			"The size of the image in pixels. -1.0f preserves scale.",
			"False: values are offset from screen center in pixels.\nTrue: 1.0 full dimension, 0.5 0.5 bottom-right corner, -0.5 -0.5 top-left corner.",
			"How long the image stays visible. Excludes fade in/out.",
			"Image opacity fade-in duration.",
			"Image opacity fade-out duration." }));

	AddFunc((void*)GetFlashbackIsActive, cScriptFuncDefinition("bool GetFlashbackIsActive()", "Returns whether a flashback is active."));
	AddFunc((void*)GetDebugFlashbacksDisabled, cScriptFuncDefinition("bool GetDebugFlashbacksDisabled()", "Returns whether flashbacks are disabled through debug."));

	AddFunc((void*)SetInsanitySetEnabled, cScriptFuncDefinition(
		"void SetInsanitySetEnabled(string &in asSet, bool abX)",
		"Toggles insanity sets. Only enabled sets will play in Insanity areas or at random.",
			{ "The name of the set.", sParamEnableDisable }));

	AddFunc((void*)StartRandomInsanityEvent, cScriptFuncDefinition("void StartRandomInsanityEvent()", "Starts a random insanity event from enabled insanity sets."));

	AddFunc((void*)StartInsanityEvent, cScriptFuncDefinition(
		"void StartInsanityEvent(string &in asEventName)",
		"Starts a specific insanity event.",
			{ "Name of the insanity event to start." }));

	AddFunc((void*)StopCurrentInsanityEvent, cScriptFuncDefinition("void StopCurrentInsanityEvent()", "Stops the current insanity event."));
	AddFunc((void*)InsanityEventIsActive, cScriptFuncDefinition("bool InsanityEventIsActive()", "Returns whether an insanity event is active."));

	AddFunc((void*)StartPlayerSpawnPS, cScriptFuncDefinition(
		"void StartPlayerSpawnPS(string &in asSPSFile)",
		"Starts spawning particle systems around the player.",
			{ "The SpawnParticleSystem file name (.SPS)." }));

	AddFunc((void*)StopPlayerSpawnPS, cScriptFuncDefinition("void StopPlayerSpawnPS()", "Stops spawning particle systems around the player."));

	AddFunc((void*)PlayGuiSound, cScriptFuncDefinition(
		"void PlayGuiSound(string &in asSoundFile, float afVolume)",
		"Plays a non-3D sound.",
			{ "The sound file name to play. Can be .SNT.", "The volume to play the sound at." }));

	AddFunc((void*)SetPlayerActive, cScriptFuncDefinition(
		"void SetPlayerActive(bool abActive)",
		"Toggles the player.",
			{ sParamActiveInactive }));

	AddFunc((void*)ChangePlayerStateToNormal, cScriptFuncDefinition("void ChangePlayerStateToNormal()", "Changes player state to normal."));
	AddFunc((void*)SetPlayerCrouching, cScriptFuncDefinition("void SetPlayerCrouching(bool abCrouch)", "Toggles the player crouching.", { "True: crouch. False: stand up." }));

	AddFunc((void*)AddPlayerBodyForce, cScriptFuncDefinition(
		"void AddPlayerBodyForce(float afX, float afY, float afZ, bool abUseLocalCoords)",
		"Applies force to the player's body.",
			{	"Force amount along the x-axis.", "Force amount along the y-axis.", "Force amount along the z-axis.",
				"True: Local coordinates. False: World coordinates." },
					"Local +X = right. Local +Z = forward."));

	AddFunc((void*)ShowPlayerCrossHairIcons, cScriptFuncDefinition(
		"void ShowPlayerCrossHairIcons(bool abX)",
		"Toggles crosshair icons.",
			{ "True: Show crosshair. False: Hide crosshair." }));

	AddFunc((void*)GetPlayerCrouching, cScriptFuncDefinition("bool GetPlayerCrouching()", "Returns whether the player is crouching."));
	AddFunc((void*)GetPlayerRunning, cScriptFuncDefinition("bool GetPlayerRunning()", "Returns whether the player is running."));
	AddFunc((void*)GetPlayerLeaning, cScriptFuncDefinition("bool GetPlayerLeaning()", "Returns whether the player is leaning."));
	AddFunc((void*)GetPlayerJumping, cScriptFuncDefinition("bool GetPlayerJumping()", "Returns whether the player is jumping."));

	const tStringVec vParamsWorldPosXYZ = { "World position on the x-axis.", "World position on the y-axis.", "World position on the z-axis." };
	const tStringVec vParamsRotXYZ = { "Rotation on the x-axis.", "Rotation on the y-axis.", "Rotation on the z-axis." };

	AddFunc((void*)SetPlayerPos, cScriptFuncDefinition(
		"void SetPlayerPos(float afX, float afY, float afZ)",
		"Teleports the player to specified XYZ map coordinates.",
			vParamsWorldPosXYZ));

	AddFunc((void*)GetPlayerPosX, cScriptFuncDefinition("float GetPlayerPosX()", "Returns the X in player world position."));
	AddFunc((void*)GetPlayerPosY, cScriptFuncDefinition("float GetPlayerPosY()", "Returns the Y in player world position."));
	AddFunc((void*)GetPlayerPosZ, cScriptFuncDefinition("float GetPlayerPosZ()", "Returns the Z in player world position."));

	AddFunc((void*)GetPlayerYaw, cScriptFuncDefinition("float GetPlayerYaw()", "Returns the player's yaw."));
	AddFunc((void*)GetPlayerPitch, cScriptFuncDefinition("float GetPlayerPitch()", "Returns the player's pitch."));

	AddFunc((void*)GetPlayerYawWithinRange, cScriptFuncDefinition(
		"bool GetPlayerYawWithinRange(float afCenter, float afMaxRange)", 
		"Returns whether the player is facing a certain direction.",
			{	"Degrees that represent the center.",
				"Maximum degrees allowed from center in either direction."}));

	AddFunc((void*)SetPlayerSanity, cScriptFuncDefinition(
		"void SetPlayerSanity(float afSanity)",
		"Sets the player's sanity.",
			{ "New value for the player's sanity." }));

	AddFunc((void*)AddPlayerSanity, cScriptFuncDefinition(
		"void AddPlayerSanity(float afSanity)",
		"Adds to the player's sanity.",
			{ "Value to add to the player's sanity." }));

	AddFunc((void*)GetPlayerSanity, cScriptFuncDefinition("float GetPlayerSanity()", "Returns the player's sanity."));
	AddFunc((void*)GetPlayerSanityCollapseCount, cScriptFuncDefinition("int GetPlayerSanityCollapseCount()", "Returns low-sanity-collapse count."));

	AddFunc((void*)SetPlayerHealth, cScriptFuncDefinition(
		"void SetPlayerHealth(float afHealth)",
		"Sets the player's health.",
			{ "New value for the player's health." }));

	AddFunc((void*)AddPlayerHealth, cScriptFuncDefinition(
		"void AddPlayerHealth(float afHealth)",
		"Adds to the player's health.",
			{ "Value to add to the player's health." }));

	AddFunc((void*)GetPlayerHealth, cScriptFuncDefinition("float GetPlayerHealth()", "Returns the player's health."));

	AddFunc((void*)SetPlayerLampOil, cScriptFuncDefinition(
		"void SetPlayerLampOil(float afOil)",
		"Sets the player's lamp oil.",
			{ "New value for the player's lamp oil." }));

	AddFunc((void*)AddPlayerLampOil, cScriptFuncDefinition(
		"void AddPlayerLampOil(float afOil)",
		"Adds to the player's lamp oil.",
			{ "Value to add to the player's lamp oil." }));

	AddFunc((void*)GetPlayerLampOil, cScriptFuncDefinition("float GetPlayerLampOil()", "Returns the player's lamp oil amount."));

	AddFunc((void*)GetPlayerSpeed, cScriptFuncDefinition("float GetPlayerSpeed()", "Returns the player's speed."));
	AddFunc((void*)GetPlayerYSpeed, cScriptFuncDefinition("float GetPlayerYSpeed()", "Returns the Y in the player's speed."));

	const tString sMovePlayerRemark = "Continuous movement requires this function to be called every frame.\n"
		"Values with an absolute value below 1.0 are treated as analog input and used to determine a target speed.\n"
		"Values with an absolute value of 1.0 or greater are added directly to the movement acceleration.";

	AddFunc((void*)MovePlayerForward, cScriptFuncDefinition(
		"void MovePlayerForward(float afAmount)",
		"Moves the player forward for one frame.",
			{ "Movement input amount. Positive: forward. Negative: backward." },
		sMovePlayerRemark));

	AddFunc((void*)MovePlayerRight, cScriptFuncDefinition(
		"void MovePlayerRight(float afAmount)",
		"Moves the player right for one frame.",
		{ "Movement input amount. Positive: right. Negative: left." },
		sMovePlayerRemark));

	AddFunc((void*)SetPlayerPermaDeathSound, cScriptFuncDefinition(
		"void SetPlayerPermaDeathSound(string &in asSound)",
		"Sets the sound played after death when permadeath is active.",
		{ "Sound to play on permadeath." }));

	AddFunc((void*)SetPermaDeathActive, cScriptFuncDefinition(
		"void SetPermaDeathActive(bool abX)",
		"Toggles permadeath.",
		{ sParamActiveInactive }));

	AddFunc((void*)GetPermaDeathActive, cScriptFuncDefinition("bool GetPermaDeathActive()", "Returns whether permadeath is active."));

	AddFunc((void*)SetSanityDrainDisabled, cScriptFuncDefinition(
		"void SetSanityDrainDisabled(bool abX)",
		"Toggles sanity drain.",
		{ sParamDisableEnable }));

	AddFunc((void*)GiveSanityBoost, cScriptFuncDefinition("void GiveSanityBoost()", "Gives sanity boost."));
	AddFunc((void*)GiveSanityBoostSmall, cScriptFuncDefinition("void GiveSanityBoostSmall()", "Gives small sanity boost."));

	AddFunc((void*)GiveSanityDamage, cScriptFuncDefinition(
		"void GiveSanityDamage(float afAmount, bool abUseEffect)",
		"Gives sanity damage.",
		{ "Amount of damage given.", "Whether to play visual and audio effects." }));

	AddFunc((void*)GivePlayerDamage, cScriptFuncDefinition(
		"void GivePlayerDamage(float afAmount, string &in asType, bool abSpinHead, bool abLethal)",
		"Gives health damage.",
		{ "Amount of damage given.",
			"Screen effect. Can be BloodSplat, Slash, Claw, or Acid. Can be empty.",
			"Whether to rotate the player's camera when the damage is dealt.",
			"Whether the damage can kill the player." },
		"When set as not lethal and the damage would have left the player with less than 10.0 health, health is set to 10.0."));

	AddFunc((void*)FadePlayerFOVMulTo, cScriptFuncDefinition(
		"void FadePlayerFOVMulTo(float afX, float afSpeed)",
		"Fades camera field of view multiplier.",
		{ "The field of view multiplier.",
			"The speed of the change." }));

	AddFunc((void*)FadePlayerAspectMulTo, cScriptFuncDefinition(
		"void FadePlayerAspectMulTo(float afX, float afSpeed)",
		"Fades camera aspect multiplier.",
		{ "The camera aspect multiplier.",
			"The speed of the change." }));

	AddFunc((void*)FadePlayerRollTo, cScriptFuncDefinition(
		"void FadePlayerRollTo(float afX, float afSpeedMul, float afMaxSpeed)",
		"Rolls the camera.",
		{ "The roll amount. Positive values rotate the camera to the left.",
			"Rotation speed multiplier.",
			"Maximum allowed rotation speed." }));

	const tStringVec vParamsOffsetXYZ = { "Offset along the x-axis.", "Offset along the y-axis.", "Offset along the z-axis." };
	const tStringVec vParamsOffsetRotXYZ = { "Rotational offset along the x-axis.", "Rotational offset along the y-axis.", "Rotational offset along the z-axis." };

	AddFunc((void*)MovePlayerHeadPos, cScriptFuncDefinition(
		"void MovePlayerHeadPos(float afX, float afY, float afZ, float afSpeed, float afSlowDownDist)",
		"Offsets the camera from the player's body.",
		{ vParamsOffsetXYZ[0], vParamsOffsetXYZ[1], vParamsOffsetXYZ[2],
			"The move speed.",
			"Distance from the goal at which the movement speed gradually decreases." }));

	AddFunc((void*)StartPlayerLookAt, cScriptFuncDefinition(
		"void StartPlayerLookAt(string &in asEntityName, float afSpeedMul, float afMaxSpeed, string &in asAtTargetCallback)",
		"Forces the player to look at an entity.",
		{ "The name of the entity to look at.",
			"Look at speed multiplier.",
			"Maximum allowed look-at speed.",
			sParamFuncToCall },
		"Callback: void YourFunctionName(string &in asEntity, int alState).\nPair with StopPlayerLookAt()."));

	AddFunc((void*)StopPlayerLookAt, cScriptFuncDefinition("void StopPlayerLookAt()", "Stops StartPlayerLookAt(...)."));

	AddFunc((void*)SetPlayerLookAtDisabled, cScriptFuncDefinition(
		"void SetPlayerLookAtDisabled(bool abX)",
		"Toggles StartPlayerLookAt(...) calls.",
		{ "True: ignore all StartPlayerLookAt calls." }));

	AddFunc((void*)SetPlayerMoveSpeedMul, cScriptFuncDefinition(
		"void SetPlayerMoveSpeedMul(float afMul)",
		"Sets the player's move speed multiplier.",
		{ "The move speed multiplier." }));

	AddFunc((void*)SetPlayerRunSpeedMul, cScriptFuncDefinition(
		"void SetPlayerRunSpeedMul(float afMul)",
		"Sets the player's run speed multiplier.",
		{ "The run speed multiplier." }));

	AddFunc((void*)SetPlayerLookSpeedMul, cScriptFuncDefinition(
		"void SetPlayerLookSpeedMul(float afMul)",
		"Sets the player's look speed multiplier.",
		{ "The look speed multiplier." },
		"Look speed here refers to the look (mouse/stick) sensitivity."));

	AddFunc((void*)SetPlayerJumpForceMul, cScriptFuncDefinition(
		"void SetPlayerJumpForceMul(float afMul)",
		"Sets the player's jump force multiplier.",
		{ "The jump force multiplier." }));

	AddFunc((void*)SetPlayerJumpDisabled, cScriptFuncDefinition(
		"void SetPlayerJumpDisabled(bool abX)",
		"Toggles player's ability to jump.",
		{ sParamDisableEnable }));

	AddFunc((void*)SetPlayerCrouchDisabled, cScriptFuncDefinition(
		"void SetPlayerCrouchDisabled(bool abX)",
		"Toggles player's ability to crouch.",
		{ sParamDisableEnable }));

	AddFunc((void*)SetPlayerLeanDisabled, cScriptFuncDefinition(
		"void SetPlayerLeanDisabled(bool abX)",
		"Toggles player's ability to lean.",
		{ sParamDisableEnable }));

	AddFunc((void*)SetPlayerRunDisabled, cScriptFuncDefinition(
		"void SetPlayerRunDisabled(bool abX)",
		"Toggles player's ability to run.",
		{ sParamDisableEnable }));

	AddFunc((void*)SetPlayerFallDamageDisabled, cScriptFuncDefinition(
		"void SetPlayerFallDamageDisabled(bool abX)",
		"Toggles fall damage.",
		{ sParamDisableEnable }));

	AddFunc((void*)TeleportPlayer, cScriptFuncDefinition(
		"void TeleportPlayer(string &in asStartPosName)",
		"Teleports the player to a PlayerStart area.",
		{ "The name of the PlayerStart area." }));

	AddFunc((void*)SetLanternActive, cScriptFuncDefinition(
		"void SetLanternActive(bool abX, bool abUseEffects)",
		"Toggles the player's lantern.",
		{ "True: draw. False: holster.", "False skips playing the on/off sound." }));

	AddFunc((void*)GetLanternActive, cScriptFuncDefinition("bool GetLanternActive()", "Returns whether the player's lantern is active."));

	AddFunc((void*)SetLanternDisabled, cScriptFuncDefinition(
		"void SetLanternDisabled(bool abX)",
		"Toggles player's ability to use the lantern.",
		{ sParamDisableEnable }));

	AddFunc((void*)SetLanternLitCallback, cScriptFuncDefinition(
		"void SetLanternLitCallback(string &in asCallback)",
		"Player activates their lantern.",
		{ sParamFuncToCall },
		"Callback: void YourFunctionName(bool abLit)."));

	AddFunc((void*)SetMessage, cScriptFuncDefinition(
		"void SetMessage(string &in asTextCategory, string &in asTextEntry, float afTime)",
		"Shows a message.",
		{ "The language category.",
			"The language entry.",
			"Duration of the text. -1.0f to auto-calculate." }));

	AddFunc((void*)StartChestMessage, cScriptFuncDefinition(
		"void StartChestMessage(string &in asTextCategory, string &in asTextEntry, bool abShowYesNo, string &in asCallback)",
		"Starts a chest message.",
		{ "The language category.",
			"The language entry.",
			"If true, the player can choose between 'Yes' and 'No' options.",
			sParamFuncToCall },
		"Callback: void YourFunctionName(bool abYes)."));

	AddFunc((void*)SetDeathHint, cScriptFuncDefinition(
		"void SetDeathHint(string &in asTextCategory, string &in asTextEntry)",
		"Sets the death hint.",
		{ "The language category.",
			"The language entry." }));

	AddFunc((void*)DisableDeathStartSound, cScriptFuncDefinition("void DisableDeathStartSound()", "Disables death start sound when called immediately upon death."));

	const tString sRemarkWildCardSupported = "Supports '*' wildcard.";

	AddFunc((void*)GetPlayerSeenByEnemy, cScriptFuncDefinition(
		"bool GetPlayerSeenByEnemy(string &in asName)",
		"Returns whether an enemy/enemies see the player.",
		{ "The name of the enemy to check." },
		sRemarkWildCardSupported+" Passing an empty string for the enemy name checks every enemy."));

	AddFunc((void*)GetPlayerWasDetected, cScriptFuncDefinition(
		"bool GetPlayerWasDetected()",
		"Returns whether the player got detected excluding scripted chases.",
		tStringVec(),
		"Scripted chases are determined by the user calling ShowEnemyPlayerPosition(...)."));

	AddFunc((void*)ResetPlayerWasDetected, cScriptFuncDefinition("void ResetPlayerWasDetected()", "Resets whether the player got detected."));

	AddFunc((void*)AddNote, cScriptFuncDefinition(
		"void AddNote(string &in asNameAndTextEntry, string &in asImage)",
		"Adds a note to the journal.",
		{ "The language entry.", "The background image file." },
		"The note's name and text language entries are generated by appending '_Name' and '_Text' to the passed language entry.\n"
		"The language category is always 'Journal'."));

	AddFunc((void*)OpenNote, cScriptFuncDefinition(
		"void OpenNote(string &in asNameAndTextEntry)",
		"Opens a note from within the player's current journal entries based on its language entry.",
		{ "The language entry of the note to open." }));

	AddFunc((void*)RemoveNote, cScriptFuncDefinition(
		"void RemoveNote(string &in asNameAndTextEntry)",
		"Removes a note from the journal.",
		{ "The language entry of the note to remove." }));

	AddFunc((void*)RemoveAllNotes, cScriptFuncDefinition("void RemoveAllNotes()", "Removes all notes from the journal."));

	AddFunc((void*)AddDiary, cScriptFuncDefinition(
		"void AddDiary(string &in asNameAndTextEntry, string &in asImage)",
		"Adds a diary entry to the journal.",
		{ "The language entry.", "The background image file." },
		"The diary's name and text language entries are generated by appending '_Name', '_Text', and a number index (e.g. _name1 and _text1) to the passed language entry.\n"
		"The language category is always 'Journal'."));

	AddFunc((void*)OpenDiary, cScriptFuncDefinition(
		"void OpenDiary(string &in asNameAndTextEntry, int alEntryIdx)",
		"Opens a diary entry from within the player's current journal entries based on its language entry and entry index.",
		{ "The language entry of the diary to open.", "The diary entry index to open." }));

	AddFunc((void*)RemoveDiary, cScriptFuncDefinition(
		"void RemoveDiary(string &in asNameAndTextEntry, int alIndex)",
		"Removes a diary entry from the journal and keeps its progress.",
		{ "The language entry of the diary to remove.", "The specific diary number (index) to remove." }));

	AddFunc((void*)ResetDiary, cScriptFuncDefinition(
		"void ResetDiary(string &in asNameAndTextEntry, int alIndex)",
		"Resets a diary entry.",
		{ "The language entry of the diary to reset.", "The specific diary number (index) to reset." }));

	AddFunc((void*)RemoveAllDiaries, cScriptFuncDefinition("void RemoveAllDiaries()", "Removes all diaries and keeps the progress."));
	AddFunc((void*)ResetAllDiaries, cScriptFuncDefinition("void ResetAllDiaries()", "Resets all diaries and their progress."));

	AddFunc((void*)HasNote, cScriptFuncDefinition(
		"bool HasNote(string &in asNameAndTextEntry)", 
		"Returns whether the player has a note.",
		{"The language entry of the note to check."},
			"Accepts entries with or without the prefix or suffix."));

	AddFunc((void*)HasDiary, cScriptFuncDefinition(
		"bool HasDiary(string &in asNameAndTextEntry)",
		"Returns whether the player has a specific diary or at least one of diary.",
		{ "The language entry of the diary to check (no index means any)." },
			"Accepts entries with or without the prefix or suffix."));

	AddFunc((void*)ReturnOpenJournal, cScriptFuncDefinition(
		"void ReturnOpenJournal(bool abOpenJournal)",
		"Displays the diary entry when called inside the pickup diary callback.",
		{ "If true the journal displays the entry." }));

	const tStringVec vQuestParams = { "The internal name of the quest.", "The language entry." };
	const tString sQuestRemark = "The quest's text language entry is generated by prepending 'Quest_' then appending '_Text' to the passed language entry.";

	AddFunc((void*)AddQuest, cScriptFuncDefinition(
		"void AddQuest(string &in asName, string &in asTextEntry)",
		"Adds a quest.", vQuestParams, sQuestRemark));

	AddFunc((void*)CompleteQuest, cScriptFuncDefinition(
		"void CompleteQuest(string &in asName, string &in asTextEntry)",
		"Completes a quest.", vQuestParams, sQuestRemark));

	AddFunc((void*)CompleteAllQuests, cScriptFuncDefinition("void CompleteAllQuests()", "Removes all quests."));
	AddFunc((void*)QuestIsCompleted, cScriptFuncDefinition("bool QuestIsCompleted(string &in asName)", "Returns whether a quest is completed.", {vQuestParams[0]}));
	AddFunc((void*)QuestIsAdded, cScriptFuncDefinition("bool QuestIsAdded(string &in asName)", "Returns whether a quest was added.", { vQuestParams[0] }));
	AddFunc((void*)SetNumberOfQuestsInMap, cScriptFuncDefinition("void SetNumberOfQuestsInMap(int alNumberOfQuests)", "", tStringVec(), "Not in use."));

	const tString sHintNameParam = "The internal name of the hint.";
	const tString sHintRemark = "Basic game hints use the same name as their respective lang entries.\nHowever, indexed hints such as 'EntityGrab' reenable all sub-hints (e.g. 'EntityGrab01' and 'EntityGrab02').";

	AddFunc((void*)GiveHint, cScriptFuncDefinition(
		"void GiveHint(string &in asName, string &in asMessageCat, string &in asMessageEntry, float afTimeShown)",
		"Displays a hint.",
			{	sHintNameParam, 
				"The language category.", "The language entry.", 
				"Duration of the hint. -1.0f to auto-calculate." }));

	AddFunc((void*)RemoveHint, cScriptFuncDefinition(
		"void RemoveHint(string &in asName)",
		"Allows the hint to display again. This function removes it from an internal list of displayed hints.",
			{ sHintNameParam }, sHintRemark));

	AddFunc((void*)BlockHint, cScriptFuncDefinition(
		"void BlockHint(string &in asName)",
		"Blocks a hint from displaying.",
			{ sHintNameParam }, sHintRemark));

	AddFunc((void*)UnBlockHint, cScriptFuncDefinition(
		"void UnBlockHint(string &in asName)",
		"Unblocks a hint from displaying.",
			{sHintNameParam}, sHintRemark));
			
	AddFunc((void*)ExitInventory, cScriptFuncDefinition("void ExitInventory()","Exits the inventory."));
	AddFunc((void*)SetInventoryDisabled, cScriptFuncDefinition(
		"void SetInventoryDisabled(bool abX)",
		"Toggles the player's ability to open the inventory.",
			{ sParamDisableEnable }));

	AddFunc((void*)SetInventoryMessage, cScriptFuncDefinition(
		"void SetInventoryMessage(string &in asTextCategory, string &in asTextEntry, float afTime)",
		"Shows a message inside the inventory.",
			{	"The language category.",
				"The language entry.",
				"Duration of the message. -1.0f to auto-calculate."},
					"Pair with item combine callbacks."));
	
	const string sParamItemName = "The internal name of the item.";

	AddFunc((void*)GiveItem, cScriptFuncDefinition(
		"void GiveItem(string &in asName, string &in asType, string &in asSubTypeName, string &in asImageName, float afPropertyAmount)",
		"Gives an item.",	
			{	sParamItemName,
				"The item type. Puzzle, Lantern, Health, Sanity, LampOil, Tinderbox.",
				"The item name for the language entry.",
				"Inventory image file name.",
				"Specific property amount. LampOil refills by this amount. Health items heal by this amount, etc."}));

	AddFunc((void*)GiveItemFromFile, cScriptFuncDefinition(
		"void GiveItemFromFile(string &in asName, string &in asFileName)", 
		"Gives item.",
			{sParamItemName, "The item entity file name (.ENT)."}));

	AddFunc((void*)RemoveItem, cScriptFuncDefinition(
		"void RemoveItem(string &in asName)",
		"Removes item.",
			{sParamItemName}));

	AddFunc((void*)RemoveAllItems, cScriptFuncDefinition("void RemoveAllItems()","Removes all items."));
	AddFunc((void*)HasItem, cScriptFuncDefinition("bool HasItem(string &in asName)", "Returns whether the player has an item.", { sParamItemName }));
			
	const tString sParamSetValue="The new value." ;
	const tString sParamAddValue="The value to add.";

	AddFunc((void*)SetTinderboxes, cScriptFuncDefinition("void SetTinderboxes(int alAmount)","Sets the player's tinderboxes.", {sParamSetValue}));
	AddFunc((void*)AddTinderboxes, cScriptFuncDefinition("void AddTinderboxes(int alAmount)", "Adds to the player's tinderboxes.", {sParamAddValue}));
	AddFunc((void*)GetTinderboxes, cScriptFuncDefinition("int GetTinderboxes()", "Returns the player's number of tinderboxes."));

	AddFunc((void*)GetOilPotions, cScriptFuncDefinition("int GetOilPotions()", "Returns the player's number of oil potions."));
	AddFunc((void*)GetSanityPotions, cScriptFuncDefinition("int GetSanityPotions()","Returns the player's number of sanity potions."));
	AddFunc((void*)GetHealthPotions, cScriptFuncDefinition("int GetHealthPotions()","Returns the player's number of health potions."));

	AddFunc((void*)SetCoins, cScriptFuncDefinition("void SetCoins(int alAmount)", "Sets the player's coins.", {sParamSetValue}));
	AddFunc((void*)AddCoins, cScriptFuncDefinition("void AddCoins(int alAmount)", "Adds to the player's coins.", {sParamAddValue}));
	AddFunc((void*)GetCoins, cScriptFuncDefinition("int GetCoins()","Returns the player's number of coins."));
		
	const tString sParamCBAutoDestroy = "Whether to destroy this callback once it runs.";

	AddFunc((void*)AddCombineCallback, cScriptFuncDefinition(
		"void AddCombineCallback(string &in asName, string &in asItemA, string &in asItemB, string &in asFunction, bool abAutoDestroy)",
		"Calls a function when the player combines two items inside the inventory.",
			{	"The internal name for the combine event.",
				"The internal name of item A.",
				"The internal name of item B.",
				sParamFuncToCall,
				sParamCBAutoDestroy },
					"Callback: void YourFunctionName(string &in asItemA, string &in asItemB)."));

	AddFunc((void*)RemoveCombineCallback, cScriptFuncDefinition(
		"void RemoveCombineCallback(string &in asName)",
		"Removes a combine callback.",
			{"The internal name of the combine event."}));
			
	AddFunc((void*)AddUseItemCallback, cScriptFuncDefinition(
		"void AddUseItemCallback(string &in asName, string &in asItem, string &in asEntity, string &in asFunction, bool abAutoDestroy)",
		"Calls a function when the player uses a Puzzle item on an entity.",
			{	"The internal name for the item-use event.",
				"The internal name for the item.",
				"The name of the entity to use the item on.",
				sParamFuncToCall,
				sParamCBAutoDestroy },
					"Callback: void YourFunctionName(string &in asItem, string &in asEntity)."));

	AddFunc((void*)RemoveUseItemCallback, cScriptFuncDefinition(
		"void RemoveUseItemCallback(string &in asName)",
		"Removes a use item callback.",
			{"The internal name of the item-use event."}));
			
	const tString sParamPSFile = "The particle system file name (.PS).";
	const tString sParamPSName = "The internal name of the particle system.";

	AddFunc((void*)PreloadParticleSystem, cScriptFuncDefinition(
		"void PreloadParticleSystem(string &in asPSFile)",
		"Preloads a particle system.",
			{ sParamPSFile }));

	AddFunc((void*)PreloadSound, cScriptFuncDefinition(
		"void PreloadSound(string &in asSoundFile)",
		"Preloads a sound.",
			{"The sound file name (.SNT)."}));
			
	AddFunc((void*)CreateParticleSystemAtEntity, cScriptFuncDefinition(
		"void CreateParticleSystemAtEntity(string &in asPSName, string &in asPSFile, string &in asEntity, bool abSavePS)",
		"Creates a particle system at entity.",
			{	sParamPSName,
				sParamPSFile,
				"The name of the entity to create the particle system at.",
				"Whether to persist the particle system's state across saves."}));

	AddFunc((void*)CreateParticleSystemAtEntityExt, cScriptFuncDefinition(
		"void CreateParticleSystemAtEntityExt(string &in asPSName, string &in asPSFile, string &in asEntity, bool abSavePS, "
		"float afR, float afG, float afB, float afA, bool abFadeAtDistance, float afFadeMinEnd, float afFadeMinStart, float afFadeMaxStart, float afFadeMaxEnd)", 
		"Creates a particle system at entity.",
			{	sParamPSName,
				sParamPSFile,
				"The name of the entity to create the particle system at.",
				"Whether to persist the particle system's state across saves.",
				vParamRGBA[0], vParamRGBA[1], vParamRGBA[2], vParamRGBA[3],
				"Whether to fade out the particle system when too far from the camera.",
				"Distance below which the particle system is no longer visible.",
				"Distance below which the particle system is fading.",
				"Distance above which the particle system is fading.",
				"Distance above which the particle system is no longer visible."}));
			
	AddFunc((void*)SetParticleSystemColor, cScriptFuncDefinition(
		"void SetParticleSystemColor(string &in asPSName, float afR, float afG, float afB, float afA)",
		"Sets the color of a particle system.",
			{ sParamPSName, vParamRGBA[0], vParamRGBA[1], vParamRGBA[2], vParamRGBA[3] }));

	AddFunc((void*)SetParticleSystemColorHex, cScriptFuncDefinition(
		"void SetParticleSystemColorHex(string &in asPSName, string &in asHexColor)",
		"Sets the color of a particle system.",
			{ sParamPSName, sParamHex }));

	AddFunc((void*)GetParticleSystemColorR, cScriptFuncDefinition("float GetParticleSystemColorR(string &in asPSName)", "Returns the Red in particle system color.", {sParamPSName}));
	AddFunc((void*)GetParticleSystemColorG, cScriptFuncDefinition("float GetParticleSystemColorG(string &in asPSName)","Returns the Green in particle system color.", { sParamPSName }));
	AddFunc((void*)GetParticleSystemColorB, cScriptFuncDefinition("float GetParticleSystemColorB(string &in asPSName)","Returns the Blue in particle system color.", { sParamPSName }));
	AddFunc((void*)GetParticleSystemColorA, cScriptFuncDefinition("float GetParticleSystemColorA(string &in asPSName)","Returns the Alpha in particle system color.", { sParamPSName }));
	AddFunc((void*)GetParticleSystemColorHex, cScriptFuncDefinition("string& GetParticleSystemColorHex(string &in asPSName)","Returns the hex color of a particle system.", { sParamPSName }));
			
	AddFunc((void*)SetParticleSystemPosition, cScriptFuncDefinition(
		"void SetParticleSystemPos(string &in asPSName, float afX, float afY, float afZ)",
		"Sets the position of a particle system.",
			{ sParamPSName, vParamsWorldPosXYZ[0],vParamsWorldPosXYZ[1],vParamsWorldPosXYZ[2] }));

	AddFunc((void*)GetParticleSystemPositionX, cScriptFuncDefinition("float GetParticleSystemPosX(string &in asPSName)","Returns the X in particle system position.", { sParamPSName }));
	AddFunc((void*)GetParticleSystemPositionY, cScriptFuncDefinition("float GetParticleSystemPosY(string &in asPSName)","Returns the Y in particle system position.", { sParamPSName }));
	AddFunc((void*)GetParticleSystemPositionZ, cScriptFuncDefinition("float GetParticleSystemPosZ(string &in asPSName)","Returns the Z in particle system position.", { sParamPSName }));
			
	AddFunc((void*)SetParticleSystemAffectedByLightsDisabled, cScriptFuncDefinition(
		"void SetParticleSystemAffectedByLightsDisabled(string &in asPSName, bool abDisabled)",
		"Disables the Particle System's ability to be affected by light.",
		{ sParamPSName, sParamDisableEnable }));

	AddFunc((void*)DestroyParticleSystem, cScriptFuncDefinition("void DestroyParticleSystem(string &in asName)","Stops a particle system from spawning new particles.", { sParamPSName }));
	AddFunc((void*)DestroyParticleSystemInstantly, cScriptFuncDefinition("void DestroyParticleSystemInstantly(string &in asName)","Destroys a particle system.", { sParamPSName }));
			
	const tString sParamSoundName = "The internal name of the sound.";
	const tString sParamSoundFade = "The speed at which the sound reaches full volume.";

	AddFunc((void*)PlaySoundAtEntity, cScriptFuncDefinition(
		"void PlaySoundAtEntity(string &in asSoundName, string &in asSoundFile, string &in asEntity, float afFadeSpeed, bool abSaveSound)",
		"Plays a sound at entity.",
			{	sParamSoundName,
				"The sound file name to play. Can be .SNT.",
				"The name of the entity to play the sound at.",
				sParamSoundFade,
				"Whether to persist the sound's state across saves." }));

	AddFunc((void*)FadeInSound, cScriptFuncDefinition(
		"void FadeInSound(string &in asSoundName, float afFadeTime, bool abPlayStart)",
		"Fades a sound's volume.",
			{	sParamSoundName,
				sParamSoundFade,
				"Whether to play the sound defined in the 'Start' section of the .SNT file."}));

	AddFunc((void*)StopSound, cScriptFuncDefinition(
		"void StopSound(string &in asSoundName, float afFadeTime)",
		"Stops a sound.",
			{	sParamSoundName,
				"The speed at which the sound reaches 0.0 volume."}));

	AddFunc((void*)PlayMusic, cScriptFuncDefinition(
		"void PlayMusic(string &in asMusicFile, bool abLoop, float afVolume, float afFadeTime, int alPrio, bool abResume)",
		"Plays music.",
			{	"The music file name.",
				"Whether to loop the music.",
				"The volume the music plays at.",
				"The speed at which the music reaches full volume.",
				"The priority value for the music.",
				"False: the music track will restart from the beginning if interrupted."}));

	AddFunc((void*)StopMusic, cScriptFuncDefinition(
		"void StopMusic(float afFadeTime, int alPrio)",
		"Stops music.",
			{	"The speed at which the music reaches 0.0 volume.",
				"The priority value of the music to stop."}));

	AddFunc((void*)FadeGlobalSoundVolume, cScriptFuncDefinition(
		"void FadeGlobalSoundVolume(float afDestVolume, float afTime)",
		"Fades volume of all sounds.",
			{	"The volume to fade all sounds to.",
				"The speed of the transition." }));

	AddFunc((void*)FadeGlobalSoundSpeed, cScriptFuncDefinition(
		"void FadeGlobalSoundSpeed(float afDestSpeed, float afTime)",
		"Fades pitch of all sounds.",
			{	"The pitch to fade all sounds to.",
				"The speed of the transition." }));
			
	const tString sParamLightEntName = "The name of the light entity.";

	AddFunc((void*)SetLightPos, cScriptFuncDefinition(
		"void SetLightPos(string &in asLightName, float afX, float afY, float afZ)", 
		"Sets the world positon of the supplied light.", 
			{	sParamLightEntName,
				vParamsWorldPosXYZ[0], vParamsWorldPosXYZ[1], vParamsWorldPosXYZ[2] }, 
					sRemarkWildCardSupported));

	AddFunc((void*)GetLightPosX, cScriptFuncDefinition("float GetLightPosX(string &in asLightName)", "Returns the X in light world position.", {sParamLightEntName}));
	AddFunc((void*)GetLightPosY, cScriptFuncDefinition("float GetLightPosY(string &in asLightName)", "Returns the Y in light world position.", {sParamLightEntName}));
	AddFunc((void*)GetLightPosZ, cScriptFuncDefinition("float GetLightPosZ(string &in asLightName)", "Returns the Z in light world position.", {sParamLightEntName}));

	AddFunc((void*)GetLightVisible, cScriptFuncDefinition(
		"bool GetLightVisible(string &in asLightName)",
		"Returns whether a light is visible.",
			{sParamLightEntName}));

	AddFunc((void*)SetLightVisible, cScriptFuncDefinition(
		"void SetLightVisible(string &in asLightName, bool abVisible)",
		"Toggles light visibility.",
			{sParamLightEntName, "Whether the light should become visible or not."}, 
				sRemarkWildCardSupported));

	AddFunc((void*)GetLightColorHex, cScriptFuncDefinition("string& GetLightColorHex(string &in asLightName)", "Returns the hex color of a light.", {sParamLightEntName}));
	AddFunc((void*)GetLightColorR, cScriptFuncDefinition("float GetLightColorR(string &in asLightName)","Returns the Red in light color.", { sParamLightEntName }));
	AddFunc((void*)GetLightColorG, cScriptFuncDefinition("float GetLightColorG(string &in asLightName)","Returns the Green in light color.", { sParamLightEntName }));
	AddFunc((void*)GetLightColorB, cScriptFuncDefinition("float GetLightColorB(string &in asLightName)","Returns the Blue in light color.", { sParamLightEntName }));
	AddFunc((void*)GetLightColorA, cScriptFuncDefinition("float GetLightColorA(string &in asLightName)","Returns the Alpha in light color.", { sParamLightEntName }));
	AddFunc((void*)GetLightRadius, cScriptFuncDefinition("float GetLightRadius(string &in asLightName)","Returns the Radius in light properties.", { sParamLightEntName }));
	AddFunc((void*)GetLightHue, cScriptFuncDefinition("float GetLightHue(string &in asLightName)","Returns the Hue in light color.", { sParamLightEntName }));
	AddFunc((void*)GetLightSaturation, cScriptFuncDefinition("float GetLightSaturation(string &in asLightName)","Returns the Saturation in light color.", { sParamLightEntName }));
	AddFunc((void*)GetLightBrightness, cScriptFuncDefinition("float GetLightBrightness(string &in asLightName)","Returns the Brightness in light color.", { sParamLightEntName }));
			
	AddFunc((void*)FadeLightTo, cScriptFuncDefinition(
		"void FadeLightTo(string &in asLightName, float afR, float afG, float afB, float afA, float afRadius, float afTime)",
		"Fades light color and radius.",
			{	sParamLightEntName, vParamRGBA[0], vParamRGBA[1], vParamRGBA[2], vParamRGBA[3],
				"The radius. -1.0f preserves the current radius.", 
				"The transition speed."},
					sRemarkWildCardSupported));

	AddFunc((void*)FadeLightToHex, cScriptFuncDefinition(
		"void FadeLightToHex(string &in asLightName, string &in asHexColor, float afRadius, float afTime)",
		"Fades light hex color and radius.",
			{sParamLightEntName, sParamHex, "The radius. -1.0f preserves the current radius.", "The transition speed."},
					sRemarkWildCardSupported));

	AddFunc((void*)FadeLightToHSB, cScriptFuncDefinition(
		"void FadeLightToHSB(string &in asLightName, float afHue, float afSaturation, float afBrightness, float afRadius, float afTime)",
		"Fades light hue, saturation, brightness, and radius.",	
			{	sParamLightEntName, 
				vHSBParams[0], vHSBParams[1], vHSBParams[2],
				"The radius. -1.0f preserves the current radius.", 
				"The transition speed."},
					sRemarkWildCardSupported));

	AddFunc((void*)SetLightFlickerActive, cScriptFuncDefinition(
		"void SetLightFlickerActive(string &in asLightName, bool abActive)",
		"Toggles light flicker.",
			{	sParamLightEntName, sParamActiveInactive }));

	AddFunc((void*)SetLightGobo, cScriptFuncDefinition(
		"void SetLightGobo(string &in asLightName, string &in asTexture)",
		"Sets light gobo texture.",
			{	sParamLightEntName,
				"The file name of the gobo texture."}));
			
	const tString sParamEntName = "The name of the entity.";
	const tString sParamEntFile = "The entity file name (.ENT).";

	AddFunc((void*)SetEntityActive, cScriptFuncDefinition(
		"void SetEntityActive(string &in asName, bool abActive)",
		"Toggles entity active.",
			{ sParamEntName, sParamActiveInactive}, sRemarkWildCardSupported));

	AddFunc((void*)GetEntityActive, cScriptFuncDefinition("bool GetEntityActive(string &in asName)", "Returns whether an entity is active.", { sParamEntName }));

	AddFunc((void*)SetEntityVisible, cScriptFuncDefinition(
		"void SetEntityVisible(string &in asName, bool abVisible)",
		"Toggles entity visibility.",
			{ sParamEntName, "True: visible. False: invisible."}, sRemarkWildCardSupported));

	AddFunc((void*)GetEntityVisible, cScriptFuncDefinition("bool GetEntityVisible(string &in asName)","Returns whether an entity is visible.", { sParamEntName }));
	AddFunc((void*)GetEntityExists, cScriptFuncDefinition("bool GetEntityExists(string &in asName)","Returns whether an entity exists.", { sParamEntName }));

	AddFunc((void*)GetEntityCount, cScriptFuncDefinition(
		"int GetEntityCount(string &in asFile, bool abCheckActive)",
		"Returns how many entities use a specific .ENT file in the map.",
			{	sParamEntFile,
				"Whether to only count active entities."}));

	AddFunc((void*)GetEntitySeenByPlayer, cScriptFuncDefinition(
		"bool GetEntitySeenByPlayer(string &in asName)",
		"Returns if a specific entity is seen by the player.",
			{	sParamEntName	}));

	AddFunc((void*)SetEntityPos, cScriptFuncDefinition(
		"void SetEntityPos(string &in asName, float afX, float afY, float afZ)",
		"Sets entity position.",
			{	sParamEntName,
				vParamsWorldPosXYZ[0], vParamsWorldPosXYZ[1], vParamsWorldPosXYZ[2] }, 
					sRemarkWildCardSupported));

	AddFunc((void*)SetEntityRot, cScriptFuncDefinition(
		"void SetEntityRot(string &in asName, float afX, float afY, float afZ)",
		"Sets entity rotation.",
			{	sParamEntName,
				vParamsRotXYZ[0], vParamsRotXYZ[1], vParamsRotXYZ[2]}, 
					sRemarkWildCardSupported));

	AddFunc((void*)GetEntityPosX, cScriptFuncDefinition("float GetEntityPosX(string &in asName)","Returns the X in entity world position.", {sParamEntName}));
	AddFunc((void*)GetEntityPosY, cScriptFuncDefinition("float GetEntityPosY(string &in asName)","Returns the Y in entity world position.", {sParamEntName}));
	AddFunc((void*)GetEntityPosZ, cScriptFuncDefinition("float GetEntityPosZ(string &in asName)","Returns the Z in entity world position.", {sParamEntName}));
	AddFunc((void*)GetEntityRotX, cScriptFuncDefinition("float GetEntityRotX(string &in asName)","Returns the X in entity rotation.", {sParamEntName}));
	AddFunc((void*)GetEntityRotY, cScriptFuncDefinition("float GetEntityRotY(string &in asName)","Returns the Y in entity rotation.", {sParamEntName}));
	AddFunc((void*)GetEntityRotZ, cScriptFuncDefinition("float GetEntityRotZ(string &in asName)","Returns the Z in entity rotation.", {sParamEntName}));

	AddFunc((void*)SetEntityCustomFocusCrossHair, cScriptFuncDefinition(
		"void SetEntityCustomFocusCrossHair(string &in asName, string &in asCrossHair)",
		"Sets a custom entity crosshair.",
			{ sParamEntName, "The name of the crosshair type. Default, Grab, Push, Ignite, Pick, LevelDoor, Ladder."}, 
				sRemarkWildCardSupported));

	AddFunc((void*)CreateEntityAtArea, cScriptFuncDefinition(
		"void CreateEntityAtArea(string &in asEntityName, string &in asEntityFile, string &in asAreaName, bool abFullGameSave)",
		"Creates an entity at area.",
			 {	"The name for the newly created entity.",
				sParamEntFile,
				"The name of the area to create the entity at.",
				"Whether to persist the entity's state across saves."},
					"Enemies created using this function cannot pathfind properly."));

	AddFunc((void*)ReplaceEntity, cScriptFuncDefinition(
		"void ReplaceEntity(string &in asName, string &in asBodyName, string &in asNewEntityName, string &in asNewEntityFile, bool abFullGameSave)",
		"Replaces an entity.",
			{	"The name of the entity to replace.",
				"The name of the entity's body to place the new entity at. Can be empty.",
				"The name of the newly created entity.",
				sParamEntFile,
				"Whether to persist the entity's state across saves."}));

	AddFunc((void*)PlaceEntityAtEntity, cScriptFuncDefinition(
		"void PlaceEntityAtEntity(string &in asName, string &in asTargetEntity, string &in asTargetBodyName, bool abUseRotation)",
		"Places an entity on another entity.",
			{	"The name of the entity to place.",
				"The name of the entity to place the entity at.",
				"The name of the entity's body to place the new entity at. Can be empty.",
				"Whether to rotate the newly placed entity."}));

	AddFunc((void*)PlaceEntityAtEntityRelative, cScriptFuncDefinition(
		"void PlaceEntityAtEntityRelative(string &in asName, string& asRelativeEntity, string &in asRelativeBodyName, string &in asTargetEntity, string &in asTargetBodyName, bool abUseRotation)",
		"Places an entity on another entity relative to it.",
			{	"The name of the entity to move.",
				"The name of the entity it is currently positioned relative to.",
				"The name of the body of the entity it is currently positioned relative to. Can be empty.",
				"The name of the entity to move relative to.",
				"The name of the body of the entity to move relative to. Can be empty.",
				"Whether to rotate the newly placed entity."}));

	AddFunc((void*)SetEntityPlayerLookAtCallback, cScriptFuncDefinition(
		"void SetEntityPlayerLookAtCallback(string &in asName, string &in asCallback, bool abRemoveWhenLookedAt)",
		"Calls a function when the player looks at an entity.",
			{	sParamEntName,
				sParamFuncToCall,
				sParamCBAutoDestroy },
					"Callback: void YourFunctionName(string &in asEntity, int alState).\nalState 1: looking.\nalState -1: not looking.\n"
					+ sRemarkWildCardSupported));
	
	AddFunc((void*)RemoveEntityPlayerLookAtCallback, cScriptFuncDefinition("void RemoveEntityPlayerLookAtCallback(string& asName)", "Removes a LookAt callback from the supplied entity.",
			{sParamEntName}, sRemarkWildCardSupported));
			
	AddFunc((void*)SetEntityPlayerInteractCallback, cScriptFuncDefinition(
		"void SetEntityPlayerInteractCallback(string &in asName, string &in asCallback, bool abRemoveOnInteraction)",
		"Calls a function when the player interacts with an entity.",
			{	sParamEntName,
				sParamFuncToCall,
				sParamCBAutoDestroy },
					"Callback: void YourFunctionName(string &in asEntity).\nThis function replaces all other interact callbacks this entity has.\n"
					+ sRemarkWildCardSupported));

	AddFunc((void*)AddEntityPlayerInteractCallback, cScriptFuncDefinition(
		"void AddEntityPlayerInteractCallback(string &in asName, string &in asCallback, bool abRemoveOnInteraction)",
		"Player interacts with an entity. | void MyFunc(string &in asEntity).",
			{	sParamEntName,
				sParamFuncToCall,
				sParamCBAutoDestroy },
					"Callback: void YourFunctionName(string &in asEntity).\nUnlike SetEntityPlayerInteractCallback(...), this adds an additional interact callback to the entity.\n"
					+ sRemarkWildCardSupported));

	AddFunc((void*)RemoveEntityPlayerInteractCallbacks, cScriptFuncDefinition(
		"void RemoveEntityPlayerInteractCallbacks(string &in asName)",
		"Removes all interact callbacks from an entity.",
			{	sParamEntName },
					sRemarkWildCardSupported));
			
	AddFunc((void*)SetEntityCallbackFunc, cScriptFuncDefinition(
		"void SetEntityCallbackFunc(string &in asName, string &in asCallback)",
		"Calls a function when an entity event occurs.",
			{	sParamEntName,
				sParamFuncToCall },
					"Callback: void YourFunctionName(string &in asEntity, string &in asType).\n"
					"Object: 'Break'.\nLamp: 'OnIgnite'.\nItem: 'OnPickup'.\nEnemy: 'OnDeath'.\nEnemy_Grunt: 'OnAutoDisabled'.\n"
					+ sRemarkWildCardSupported));

	AddFunc((void*)SetEntityConnectionStateChangeCallback, cScriptFuncDefinition(
		"void SetEntityConnectionStateChangeCallback(string &in asName, string &in asCallback)",
		"Calls a function when an entity connection state changes.",
			{	sParamEntName,
				sParamFuncToCall},
					"Callback: void YourFunctionName(string &in asEntity, int alState).\n"
					"alState -1: off.\nalState 0: between.\nalState 1: on.\n"
					+ sRemarkWildCardSupported));

	AddFunc((void*)SetEntityInteractionDisabled, cScriptFuncDefinition(
		"void SetEntityInteractionDisabled(string &in asName, bool abDisabled)",
		"Toggles player's ability to interact with an entity.",
			{	sParamEntName,
				sParamDisableEnable},
					sRemarkWildCardSupported));

	AddFunc((void*)GetEntitiesCollide, cScriptFuncDefinition(
		"bool GetEntitiesCollide(string &in asEntityA, string &in asEntityB)",
		"Returns whether two entities collide.",
			{	"The name of entity A.",
				"The name of entity B."},
					"Supports 'Player' as the entity name."
					"Supports '*' wildcard for both parameters, but is use it sparingly."));
	
	AddFunc((void*)GetPropNameCollidingWithEntity, cScriptFuncDefinition(
		"string& GetPropNameCollidingWithEntity(string &in asEntityName)",
		"Returns the name of the first prop that is colliding with the supplied entity.",
			{ "The name of the entity to check against." }));
			
	const tString sParamPropName = "The name of the prop.";

	AddFunc((void*)SetPropEffectActive, cScriptFuncDefinition(
		"void SetPropEffectActive(string &in asName, bool abActive, bool abFadeAndPlaySounds)",
		"Sets prop effect active.",
			{	sParamPropName,
				sParamActiveInactive,
				"Whether to fade the effect and sounds."},
					sRemarkWildCardSupported));

	AddFunc((void*)SetPropActiveAndFade, cScriptFuncDefinition(
		"void SetPropActiveAndFade(string &in asName, bool abActive, float afFadeTime)",
		"Toggles and fades a prop.",
			{	sParamPropName,
				sParamActiveInactive,
				"Speed of the fade in or fade out." },
					sRemarkWildCardSupported));

	AddFunc((void*)SetPropStaticPhysics, cScriptFuncDefinition(
		"void SetPropStaticPhysics(string &in asName, bool abX)",
		"Toggles prop physics.",
			{	sParamPropName,
				"True: static. False: dynamic."},
					"It is required that the prop has non-static physics in the first place for this function to have an effect.\n"
					+ sRemarkWildCardSupported));

	AddFunc((void*)GetPropIsInteractedWith, cScriptFuncDefinition("bool GetPropIsInteractedWith(string &in asName)", "Returns whether the prop is interacted with.", {sParamPropName}));

	AddFunc((void*)RotatePropToSpeed, cScriptFuncDefinition(
		"void RotatePropToSpeed(string &in asName, float afAcc, float afGoalSpeed, float afAxisX, float afAxisY, float afAxisZ, bool abResetSpeed, string &in asOffsetArea)",
		"Rotates prop to speed.",
			{	sParamPropName,
				"The rotation acceleration amount.",
				"The desired rotation speed.",
				vParamsRotXYZ[0], vParamsRotXYZ[1], vParamsRotXYZ[2],
				"Whether to reset the rotation speed when the speed goal is met.",
				"The name of the area that acts as a pivot. Can be empty."},
					"The rotated entity must be of type 'StaticObject'.\n"
					+ sRemarkWildCardSupported));

	AddFunc((void*)StopPropMovement, cScriptFuncDefinition("void StopPropMovement(string &in asName)", "Stops prop movement.", {sParamPropName}));
		
	AddFunc((void*)AddAttachedPropToProp, cScriptFuncDefinition(
		"void AddAttachedPropToProp(string &in asPropName, string &in asAttachName, string &in asAttachFile, float fPosX, float fPosY, float fPosZ, float fRotX, float fRotY, float fRotZ)",
		"Attaches a prop to another prop.",
			{	"The name of the prop to attach at.",
				"The name of the prop to attach.",
				sParamEntFile,
				vParamsOffsetXYZ[0], vParamsOffsetXYZ[1], vParamsOffsetXYZ[2],
				vParamsOffsetRotXYZ[0],vParamsOffsetRotXYZ[1],vParamsOffsetRotXYZ[2]},
					"Attached props will not trigger an entity collide callback if they collide with 'StaticObject' or 'StaticProp' entity types."));

	AddFunc((void*)AttachPropToProp, cScriptFuncDefinition(
		"void AttachPropToProp(string &in asPropName, string &in asAttachName, string &in asAttachFile, float fPosX, float fPosY, float fPosZ, float fRotX, float fRotY, float fRotZ)",
		"Attaches a prop to another prop.",
			{	"The name of the prop to attach at.",
				"The name of the prop to attach.", 
				sParamEntFile,
				vParamsOffsetXYZ[0], vParamsOffsetXYZ[1], vParamsOffsetXYZ[2],
				vParamsOffsetRotXYZ[0],vParamsOffsetRotXYZ[1],vParamsOffsetRotXYZ[2]},
					"Attached props will not trigger an entity collide callback if they collide with 'StaticObject' or 'StaticProp' entity types.\n"
					+ sRemarkWildCardSupported));

	AddFunc((void*)RemoveAttachedPropFromProp, cScriptFuncDefinition(
		"void RemoveAttachedPropFromProp(string &in asPropName, string &in asAttachName)",
		"Detaches a prop from a prop.",
			{	"The name of the attached-at prop.",
				"The name of the attached prop." },
					sRemarkWildCardSupported));
			
	const tString sParamUseEffects = "Whether to use effects.";

	AddFunc((void*)SetSubItemTypeName, cScriptFuncDefinition(
		"void SetSubItemTypeName(string &in asName, string &in asTextEntry)",
		"Sets SubItemTypeName for the supplied item prop.",
			{	"The name of the item prop.",
				"The language entry."	},
					sRemarkWildCardSupported));
	
	AddFunc((void*)SetNoteDiaryText, cScriptFuncDefinition(
		"void SetNoteDiaryText(string &in asName, string &in asTextEntry)",
		"Sets DiaryText or NoteText for diaries or notes.",
			{	"The name of the diary or note item prop.",
				"The language entry."	}));
	
	AddFunc((void*)SetLampLit, cScriptFuncDefinition(
		"void SetLampLit(string &in asName, bool abLit, bool abEffects)",
		"Toggles a lamp lit.",
			{	"The name of the lamp prop.",
				"True: lit. False: unlit.",
				sParamUseEffects },
					sRemarkWildCardSupported));

	const tString sParamDoorName = "The name of the SwingDoor entity.";

	AddFunc((void*)SetSwingDoorLocked, cScriptFuncDefinition(
		"void SetSwingDoorLocked(string &in asName, bool abLocked, bool abEffects)",
		"Toggles a door locked.",
			{	sParamDoorName,
				"True: locked. False: unlocked.",
				sParamUseEffects },
					sRemarkWildCardSupported));

	AddFunc((void*)SetSwingDoorClosed, cScriptFuncDefinition(
		"void SetSwingDoorClosed(string &in asName, bool abClosed, bool abEffects)",
		"Toggles a door closed.",
			{	sParamDoorName,
				"True: closed. False: opened.",
				sParamUseEffects },
					sRemarkWildCardSupported));

	AddFunc((void*)SetSwingDoorDisableAutoClose, cScriptFuncDefinition(
		"void SetSwingDoorDisableAutoClose(string &in asName, bool abDisableAutoClose)",
		"Temporarily toggles a door's auto-close.",
			{	sParamDoorName,
				sParamDisableEnable },
					sRemarkWildCardSupported));

	const tString sParamLvlDoor = "The name of the LevelDoor entity.";

	AddFunc((void*)SetLevelDoorLocked, cScriptFuncDefinition(
		"void SetLevelDoorLocked(string &in asName, bool abLocked)",
		"Toggles a level door locked.",
			{	sParamLvlDoor,
				"True: locked. False: unlocked." },
					sRemarkWildCardSupported));

	AddFunc((void*)SetLevelDoorLockedSound, cScriptFuncDefinition(
		"void SetLevelDoorLockedSound(string &in asName, string &in asSound)",
		"Sets a level door locked sound.",
			{	sParamLvlDoor,
				"The locked sound file name (.SNT)." },
					sRemarkWildCardSupported));

	AddFunc((void*)SetLevelDoorLockedText, cScriptFuncDefinition(
		"void SetLevelDoorLockedText(string &in asName, string &in asTextCat, string &in asTextEntry)",
		"Sets a level door locked text.",
			{	sParamLvlDoor,
				"The language category.",
				"The language entry." },
					sRemarkWildCardSupported));

	AddFunc((void*)GetSwingDoorLocked, cScriptFuncDefinition("bool GetSwingDoorLocked(string &in asName)","Returns whether a door is locked.",{ sParamDoorName }));
	AddFunc((void*)GetSwingDoorClosed, cScriptFuncDefinition("bool GetSwingDoorClosed(string &in asName)","Returns whether a door is closed.", { sParamDoorName }));

	AddFunc((void*)GetSwingDoorState, cScriptFuncDefinition(
		"int GetSwingDoorState(string &in asName)",
		"Returns a door's state.",
			{sParamDoorName},
				"Returns -1 when fully closed.\nReturns 1 when fully open.\nReturns 0 when partially open."));
	
	AddFunc((void*)GetSwingDoorOpenAmount, cScriptFuncDefinition(
		"float GetSwingDoorOpenAmount(string &in asName)",
		"Returns the current open amount of the swing door based on its main hinge angle.",
			{sParamDoorName},
				"0.0f: closed. 0.5f: half open. 1.0: fully open."));	

	AddFunc((void*)SetSwingDoorOpenAmount, cScriptFuncDefinition(
		"void SetSwingDoorOpenAmount(string &in asName, float afOpenAmount)",
		"Sets the door open a specific amount instantly.",
			{sParamDoorName,
			"The amount the door is opened."},
				"0.0f: closed. 0.5f: half open. 1.0: fully open.\n"+sRemarkWildCardSupported));

	const tString sParamPropStuckState = "1: at max. 0: not stuck. -1: at min.";

	AddFunc((void*)SetPropObjectStuckState, cScriptFuncDefinition(
		"void SetPropObjectStuckState(string &in asName, int alState)",
		"Toggles a prop stuck state.",
			{	sParamPropName,
				sParamPropStuckState },
					sRemarkWildCardSupported));
			
	const tString sParamWheelName = "The name of the Wheel entity.";

	AddFunc((void*)SetWheelAngle, cScriptFuncDefinition(
		"void SetWheelAngle(string &in asName, float afAngle, bool abAutoMove)",
		"Sets wheel angle.",
			{	sParamWheelName, 
				"The desired angle.",
				"Whether to physically rotate the wheel, or just update the internal angle value." },
					sRemarkWildCardSupported));

	AddFunc((void*)GetWheelAngle, cScriptFuncDefinition("float GetWheelAngle(string &in asName)", "Returns the current wheel angle.", {sParamWheelName}));
	AddFunc((void*)GetWheelMinLimit, cScriptFuncDefinition("float GetWheelMinLimit(string &in asName)","Returns wheel min. limit.", { sParamWheelName }));
	AddFunc((void*)GetWheelMaxLimit, cScriptFuncDefinition("float GetWheelMaxLimit(string &in asName)","Returns wheel max. limit.", { sParamWheelName }));
	AddFunc((void*)GetWheelStuckState, cScriptFuncDefinition("int GetWheelStuckState(string &in asName)","Returns the wheel's stuck state.", { sParamWheelName }));
	
	AddFunc((void*)SetWheelMinLimit, cScriptFuncDefinition(
		"void SetWheelMinLimit(string& asName, float afMinLimit)",
		"Sets the minimum limit for the wheel.",
			{	sParamWheelName,
				"The amount for the minimum limit."} ));

	AddFunc((void*)SetWheelMaxLimit, cScriptFuncDefinition(
		"void SetWheelMaxLimit(string& asName, float afMaxLimit)",
		"Sets the maximum limit for the wheel.",
		{ sParamWheelName,
			"The amount for the maximum limit." }));

	AddFunc((void*)SetWheelStuckState, cScriptFuncDefinition(
		"void SetWheelStuckState(string &in asName, int alState, bool abEffects)",
		"Toggles a wheel stuck state.",
			{	sParamWheelName,
				sParamPropStuckState,
				sParamUseEffects },
					sRemarkWildCardSupported));
			
	const tString sParamLeverName = "The name of the Lever entity.";

	AddFunc((void*)SetLeverStuckState, cScriptFuncDefinition(
		"void SetLeverStuckState(string &in asName, int alState, bool abEffects)",
		"Toggles a lever stuck state.",
			{	sParamLeverName,
				sParamPropStuckState,
				sParamUseEffects },
					sRemarkWildCardSupported));

	const tString sParamDisables="True: disables. False: Does not disable.";

	AddFunc((void*)SetWheelInteractionDisablesStuck, cScriptFuncDefinition(
		"void SetWheelInteractionDisablesStuck(string &in asName, bool abX)",
		"Toggles whether interaction with a wheel unstucks it.",
			{	sParamWheelName,
				sParamDisables },
					sRemarkWildCardSupported));

	AddFunc((void*)SetLeverInteractionDisablesStuck, cScriptFuncDefinition(
		"void SetLeverInteractionDisablesStuck(string &in asName, bool abX)",
		"Toggles whether interaction with a lever unstucks it.",
			{	sParamLeverName,
				sParamDisables },
					sRemarkWildCardSupported));

	AddFunc((void*)GetLeverState, cScriptFuncDefinition("int GetLeverState(string &in asName)", "Returns a lever's state.", {sParamLeverName}));
			
	AddFunc((void*)MoveLeverToState, cScriptFuncDefinition(
		"void MoveLeverToState(string &in asName, int alState, bool abStickAtGoal, bool abEffects)",
		"Physically moves a lever to state.",
		{	sParamLeverName,
			sParamPropStuckState,
			"Whether to stick once moved.",
			sParamUseEffects },
				"This function also changes the actual internal state as it's physically moved to it."
				+sRemarkWildCardSupported));

	const tString sParamMulSliderName = "The name of the MultiSlider entity.";

	AddFunc((void*)SetMultiSliderStuckState, cScriptFuncDefinition(
		"void SetMultiSliderStuckState(string &in asName, int alStuckState, bool abEffects)",
		"Toggles a MultiSlider stuck state.",
			{	sParamMulSliderName,
				sParamPropStuckState,
				sParamUseEffects },
					sRemarkWildCardSupported));

	AddFunc((void*)SetMultiSliderCallback, cScriptFuncDefinition(
		"void SetMultiSliderCallback(string &in asName, string &in asCallback)",
		"Calls a function when the MultiSlider changes state.",
			{	sParamMulSliderName,
				sParamFuncToCall },
					sRemarkWildCardSupported));
			
	AddFunc((void*)SetButtonSwitchedOn, cScriptFuncDefinition(
		"void SetButtonSwitchedOn(string &in asName, bool abSwitchedOn, bool abEffects)",
		"Toggles a button switched.",
			{	"The name of the Button entity.",
				"True: on. False: off.",
				sParamUseEffects },
					sRemarkWildCardSupported));

	AddFunc((void*)SetAllowStickyAreaAttachment, cScriptFuncDefinition(
		"void SetAllowStickyAreaAttachment(bool abX)",
		"Allows entities to stick to a Sticky areas.",
			{"True: allow. False: disallow."}));

	const tString sParamStickyArName = "The name of the Sticky area.";

	AddFunc((void*)AttachPropToStickyArea, cScriptFuncDefinition(
		"void AttachPropToStickyArea(string &in asAreaName, string &in asProp)",
		"Attaches prop to Sticky area.",
			{ sParamStickyArName, sParamPropName }));

	const tString sParamBodyName = "The name of the body.";

	AddFunc((void*)AttachBodyToStickyArea, cScriptFuncDefinition(
		"void AttachBodyToStickyArea(string &in asAreaName, string &in asBody)", 
		"Attaches body to Sticky area.",
			{ sParamStickyArName, sParamBodyName }));

	AddFunc((void*)DetachFromStickyArea, cScriptFuncDefinition("void DetachFromStickyArea(string &in asAreaName)", "Detaches everything from Sticky area.", { sParamStickyArName }));

	const tString sParamNPCName = "The name of the NPC entity.";

	AddFunc((void*)SetNPCAwake, cScriptFuncDefinition(
		"void SetNPCAwake(string &in asName, bool abAwake, bool abEffects)",
		"Toggles an NPC awake.",
			{	sParamNPCName,
				"True: awake. False: asleep.",
				sParamUseEffects },
					sRemarkWildCardSupported));
	
	AddFunc((void*)SetNPCFollowPlayer, cScriptFuncDefinition(
		"void SetNPCFollowPlayer(string &in asName, bool abX)",
		"Toggles NPC's head to follow player.",
			{	sParamNPCName,
				"True: follow. False: don't follow." },
					sRemarkWildCardSupported));
			
	const tString sParamEnemyName = "The name of the Enemy entity.";

	AddFunc((void*)SetEnemyAgitation, cScriptFuncDefinition(
		"void SetEnemyAgitation(string &in asName, float afX)",
		"Sets enemy's agitation amount to the specified value instantly.",
			{	sParamEnemyName,
				sParamSetValue,},
					sRemarkWildCardSupported));
	
	AddFunc((void*)GetEnemyAgitation, cScriptFuncDefinition(
		"float GetEnemyAgitation(string &in asName)",
		"Returns the enemy's current agitation value.",
			{ sParamEnemyName } ));
	
	AddFunc((void*)SetEnemyMapLeaveDespawnDisabled, cScriptFuncDefinition(
		"void SetEnemyMapLeaveDespawnDisabled(string &in asName, bool abDisabled, bool abFullGameSave)",
		"Toggles enemy despawn at map leave.",
			{	sParamEnemyName,
				sParamDisableEnable,
				"Whether to persist exact state across saves and map loads." },
					sRemarkWildCardSupported));
	
	AddFunc((void*)SetEnemyAutoRemoveAtPathEndDisabled, cScriptFuncDefinition(
		"void SetEnemyAutoRemoveAtPathEndDisabled(string& asName, bool abDisabled)",
		"Disables automatical removal of the enemy when at path's end.",
			{	sParamEnemyName,
				sParamDisableEnable },
					sRemarkWildCardSupported));	
	
	AddFunc((void*)SetEnemyAutoRemoveOutOfRangeDisabled, cScriptFuncDefinition(
		"void SetEnemyAutoRemoveOutOfRangeDisabled(string& asName, bool abDisabled)",
		"Disables automatical removal of the enemy when too far from the player.",
			{	sParamEnemyName,
				sParamDisableEnable },
					sRemarkWildCardSupported));
	
	AddFunc((void*)SetEnemyActivationDistance, cScriptFuncDefinition(
		"void SetEnemyActivationDistance(string &in asName, float afDistance)",
		"Sets the distance at which an enemy activates.",
			{	sParamEnemyName,
				"The distance at which the enemy activates." },
					sRemarkWildCardSupported));

	AddFunc((void*)SetEnemyDisabled, cScriptFuncDefinition(
		"void SetEnemyDisabled(string &in asName, bool abDisabled)",
		"Disables an enemy.",
			{	sParamEnemyName,
				sParamDisableEnable },
					sRemarkWildCardSupported));
	
	AddFunc((void*)SetEnemyActive, cScriptFuncDefinition(
		"void SetEnemyActive(string &in asName, bool abActive, bool abEnabledSound)",
		"Equivalent to using SetEntityActive(...) but allows skipping the enabled sound.",
			{	sParamEnemyName,
				sParamActiveInactive,
				"Whether the enemy plays the enabled sound." },
					sRemarkWildCardSupported));

	AddFunc((void*)SetEnemyActiveExt, cScriptFuncDefinition(
		"void SetEnemyActiveExt(string& asName, bool abActive, bool abTriggers,"
		"bool abHallucination, bool abEnabledSound, float afEnabledSoundMinDist,"
		"float afEnabledSoundMaxDist, bool abDespawnAtPathEnd, bool abDespawnOutOfRange,"
		"bool abDespawnOnMapLeave, bool abTerrorSound, bool abSearchMusic, bool abHuntMusic, bool abDangerMusic)",
		"Equivalent to using SetEntityActive(...) but with additional enemy parameters.",
			{	sParamEnemyName,
				sParamActiveInactive,
				"Whether the enemy will react to the player.",
				"Whether the enemy will be a hallucination.",
				"Whether the enemy plays the enabled sound.",
				"Distance below which the enabled sound will be heard at max. volume.",
				"Distance above which the enabled sound will fade out.",
				"Whether to despawn the enemy when it completes its patrol path.",
				"Whether to despawn the enemy when too far from player.",
				"Whether to despawn the enemy when leaving the map.",
				"Whether to use the terror sound.",
				"Whether to play search music.",
				"Whether to play hunt/attack music.",
				"Whether to play danger music."},
					sRemarkWildCardSupported));

	AddFunc((void*)SetEnemyEnabledSoundDisabled, cScriptFuncDefinition("void SetEnemyEnabledSoundDisabled(string &in asName, bool abDisabled)","Whether the enemy plays an enabled sound when activated.", { sParamEnemyName , sParamDisableEnable }, sRemarkWildCardSupported));
	AddFunc((void*)SetEnemyEnabledSoundMinMaxDist, cScriptFuncDefinition("void SetEnemyEnabledSoundMinMaxDist(string &in asName, float afMin, float afMax)","Set enemy enabled sound min/max audible distances.", { sParamEnemyName , "Distance below which the enabled sound will be heard at max. volume.",
				"Distance above which the enabled sound will fade out." }, sRemarkWildCardSupported));
	AddFunc((void*)SetEnemyHuntMusicDisabled, cScriptFuncDefinition("void SetEnemyHuntMusicDisabled(string &in asName, bool abDisabled)","Whether the enemy plays hunt music when hunting/attacking the player.", { sParamEnemyName , sParamDisableEnable }, sRemarkWildCardSupported));
	AddFunc((void*)SetEnemySearchMusicDisabled, cScriptFuncDefinition("void SetEnemySearchMusicDisabled(string &in asName, bool abDisabled)","Whether the enemy plays search music when looking for the player.", { sParamEnemyName , sParamDisableEnable }, sRemarkWildCardSupported));
	AddFunc((void*)SetEnemyDangerMusicDisabled, cScriptFuncDefinition("void SetEnemyDangerMusicDisabled(string &in asName, bool abDisabled)","Whether the enemy plays danger music when active.", { sParamEnemyName , sParamDisableEnable }, sRemarkWildCardSupported));
	AddFunc((void*)SetEnemyTerrorSoundDisabled, cScriptFuncDefinition("void SetEnemyTerrorSoundDisabled(string &in asName, bool abDisabled)","Whether the player hears the terror sound when terrorized by this enemy.", { sParamEnemyName , sParamDisableEnable }, sRemarkWildCardSupported));

	AddFunc((void*)SetEnemyIsHallucination, cScriptFuncDefinition(
		"void SetEnemyIsHallucination(string &in asName, bool abX)",
		"Toggles enemy as hallucination.", 
			{	sParamEnemyName,
				"True: set hallucination. False: unset hallucination." },
					sRemarkWildCardSupported));

	AddFunc((void*)FadeEnemyToSmoke, cScriptFuncDefinition(
		"void FadeEnemyToSmoke(string &in asName, bool abPlaySound)",
		"Fades enemy to smoke.",
			{	sParamEnemyName,
				"Whether to play a sound." },
					sRemarkWildCardSupported));

	AddFunc((void*)SetEnemyDisableTriggers, cScriptFuncDefinition(
		"void SetEnemyDisableTriggers(string &in asName, bool abX)",
		"Toggles enemy triggers.",
			{	sParamEnemyName,
				sParamDisableEnable },
					sRemarkWildCardSupported));

	AddFunc((void*)ShowEnemyPlayerPosition, cScriptFuncDefinition("void ShowEnemyPlayerPosition(string &in asName)", "Triggers a chase.", {	sParamEnemyName },sRemarkWildCardSupported ));
	AddFunc((void*)AlertEnemyOfPlayerPresence, cScriptFuncDefinition("void AlertEnemyOfPlayerPresence(string &in asName)","Triggers a search.", { sParamEnemyName },sRemarkWildCardSupported ));

	AddFunc((void*)AddEnemyPatrolNode, cScriptFuncDefinition(
		"void AddEnemyPatrolNode(string &in asEnemyName, string &in asNodeName, float afWaitTime, string &in asAnimation)",
		"Adds a PathNode area to enemy patrol node list.",
		{ sParamEnemyName,
			"The name of the PathNode area.",
			"Wait time at the PathNode area.",
			"The name of the animation to play when at the PathNode area." },
				"Wait time values of 0.0f or below choose a random wait time between 1 and 3. For no wait time, use a tiny value above 0.0f.\n"
				+ sRemarkWildCardSupported));

	AddFunc((void*)ClearEnemyPatrolNodes, cScriptFuncDefinition("void ClearEnemyPatrolNodes(string &in asEnemyName)", "Clears PathNode areas in enemy patrol node list.", {sParamEnemyName}, sRemarkWildCardSupported));
	AddFunc((void*)SetEnemySanityDecreaseActive, cScriptFuncDefinition(
		"void SetEnemySanityDecreaseActive(string &in asName, bool abX)",
		"Toggles enemy sanity drain.",
			{	sParamEnemyName,
				sParamActiveInactive },
					sRemarkWildCardSupported));

	AddFunc((void*)ClearEnemyMemory, cScriptFuncDefinition("void ClearEnemyMemory(string& asEnemyName)", "Clears remembered player positions.", { sParamEnemyName }, sRemarkWildCardSupported));

	AddFunc((void*)TeleportEnemyToNode, cScriptFuncDefinition(
		"void TeleportEnemyToNode(string &in asEnemyName, string &in asNodeName, bool abChangeY)",
		"Teleport enemy to node.",
			{	sParamEnemyName,
				"The name of the PathNode area.",
				"Whether to use the PathNode's y-axis world position into consideration." },
					sRemarkWildCardSupported));

	AddFunc((void*)TeleportEnemyToEntity, cScriptFuncDefinition(
		"void TeleportEnemyToEntity(string &in asEnemyName, string &in asTargetEntity, string &in asTargetBody, bool abChangeY)",
		"Teleport enemy to entity.",
			{	sParamEnemyName,
				"The name of the entity to teleport the enemy to.",
				"The name of the entity's body to teleport the enemy to. Can be empty.",
				"Whether to use the entity's y-axis world position into consideration." },
					sRemarkWildCardSupported));
	
	AddFunc((void*)StartEnemyLookAt, cScriptFuncDefinition(
		"void StartEnemyLookAt(string &in asName, string &in asEntityName, float afMaxDistance, float afDuration)",
		"Makes the enemy turn its head towards an entity.",
			{	sParamEnemyName,
				"The name of the entity to look at.",
				"Maximum distance the entity can be. -1: any distance.",
				"How long to look at. -1: no limit." },
					"This feature may not be supported depending on the enemy .ENT file setup.\n"
					"Not recommended to call every frame."
					+ sRemarkWildCardSupported));

	AddFunc((void*)StopEnemyLookAt, cScriptFuncDefinition(
		"void StopEnemyLookAt(string &in asName)",
		"Stops StartEnemyLookAt(...) prematurely.",
		{ sParamEnemyName },
		sRemarkWildCardSupported));
			
	AddFunc((void*)ChangeManPigPose, cScriptFuncDefinition("void ChangeManPigPose(string&in asName, string&in asPoseType)",""));
	AddFunc((void*)SetTeslaPigFadeDisabled, cScriptFuncDefinition("void SetTeslaPigFadeDisabled(string&in asName, bool abX)", ""));
	AddFunc((void*)SetTeslaPigSoundDisabled, cScriptFuncDefinition("void SetTeslaPigSoundDisabled(string&in asName, bool abX)", ""));
	AddFunc((void*)SetTeslaPigEasyEscapeDisabled, cScriptFuncDefinition("void SetTeslaPigEasyEscapeDisabled(string&in asName, bool abX)", ""));
	AddFunc((void*)ForceTeslaPigSighting, cScriptFuncDefinition("void ForceTeslaPigSighting(string&in asName)", ""));
			
	AddFunc((void*)GetEnemyStateName, cScriptFuncDefinition(
		"string& GetEnemyStateName(string &in asName)",
		"Returns enemy state.",
			{ sParamEnemyName },
				"States: Idle, GoHome, Wait, Patrol, Investigate, Alert, Search, Eat,\n"
				"Hurt, Hunt, HuntPause, HuntWander, AttackMeleeShort, AttackMeleeLong,\n"
				"AttackRange, BreakDoor, Dead, Retreat, Re-position, Flee, Stalk, Track."));

	AddFunc((void*)GetEnemySeenByPlayer, cScriptFuncDefinition(
		"bool GetEnemySeenByPlayer(string &in asName, bool abRawVisibility)", 
		"Returns whether an enemy is seen by the player.", 
			{	sParamEnemyName,
				"Whether to disregard light level and distance."},
				"Passing in an empty string checks all enemies.\n"
				+sRemarkWildCardSupported));
			
	AddFunc((void*)SetPropHealth, cScriptFuncDefinition(
		"void SetPropHealth(string &in asName, float afHealth)",
		"Sets prop health.",
			{	sParamPropName,
				sParamSetValue },
					sRemarkWildCardSupported));

	AddFunc((void*)AddPropHealth, cScriptFuncDefinition(
		"void AddPropHealth(string &in asName, float afHealth)",
		"Adds to prop health.",
			{	sParamPropName,
				sParamAddValue },
					sRemarkWildCardSupported));

	AddFunc((void*)GetPropHealth, cScriptFuncDefinition("float GetPropHealth(string &in asName)", "Returns prop health.", {sParamPropName}));
	AddFunc((void*)ResetProp, cScriptFuncDefinition("void ResetProp(string &in asName)","Resets prop to map start state.", { sParamPropName }, sRemarkWildCardSupported));
	
	AddFunc((void*)PlayPropAnimation, cScriptFuncDefinition(
		"void PlayPropAnimation(string &in asProp, string &in asAnimation, float afFadeTime, bool abLoop, string &in asCallback)",
		"Makes prop play an animation. Calls a function when the animation ends.",
			{	sParamPropName,
				"The name of the animation to play.",
				"The fade speed between current and new animations.",
				"Whether to loop the animation.",
				sParamFuncToCall},
					"Callback: void YourFunctionName(string &in asProp).\n"
					+ sRemarkWildCardSupported));
	
	const tString sParamMoveObjName = "The name of the MoveObject entity.";
	const tString sParamMoveObjState = "1: open. 0: between. -1: closed.";

	AddFunc((void*)SetMoveObjectState, cScriptFuncDefinition(
		"void SetMoveObjectState(string &in asName, float afState)",
		"Toggles MoveObject entity state.",
			{	sParamMoveObjName,
				sParamMoveObjState},
					sRemarkWildCardSupported));

	AddFunc((void*)SetMoveObjectStateExt, cScriptFuncDefinition(
		"void SetMoveObjectStateExt(string &in asName, float afState, float afAcc, float afMaxSpeed, float afSlowdownDist, bool abResetSpeed)",
		"Toggles MoveObject entity state.",
			{	sParamMoveObjName,
				sParamMoveObjState,
				"The acceleration amount.",
				"Maximum allowed speed.",
				"Distance from goal when deceleration kicks in.",
				"Whether to reset speed before the movement occurs."},
					sRemarkWildCardSupported));
			
	const tStringVec vParamAmountXYZ = { "The amount on the x-axis.", "The amount on the y-axis.", "The amount on the z-axis." };
	const tString sParamCoords = "The name of the coordinate system. 'Local' or 'World'.";
	const tString sRemarkCoords = "For the coordinate system, only 'local' (case insensitive) determines if the coordinates are local. Any other value uses world coords.";

	AddFunc((void*)AddPropForce, cScriptFuncDefinition(
		"void AddPropForce(string &in asName, float afX, float afY, float afZ, string &in asCoordSystem)",
		"Adds force to prop.",
			{	sParamPropName,
				vParamAmountXYZ[0], vParamAmountXYZ[1], vParamAmountXYZ[2],
				sParamCoords },
					sRemarkCoords));

	AddFunc((void*)AddPropImpulse, cScriptFuncDefinition(
		"void AddPropImpulse(string &in asName, float afX, float afY, float afZ, string &in asCoordSystem)",
		"Adds impulse to prop.",
			{	sParamPropName,
				vParamAmountXYZ[0], vParamAmountXYZ[1], vParamAmountXYZ[2],
				sParamCoords },
					sRemarkCoords));

	AddFunc((void*)AddBodyForce, cScriptFuncDefinition(
		"void AddBodyForce(string &in asName, float afX, float afY, float afZ, string &in asCoordSystem)",
		"Adds force to body.",
		{	sParamBodyName,
			vParamAmountXYZ[0], vParamAmountXYZ[1], vParamAmountXYZ[2],
			sParamCoords },
				sRemarkCoords));

	AddFunc((void*)AddBodyImpulse, cScriptFuncDefinition(
		"void AddBodyImpulse(string &in asName, float afX, float afY, float afZ, string &in asCoordSystem)",
		"Adds impulse to body.",
		{	sParamBodyName,
			vParamAmountXYZ[0], vParamAmountXYZ[1], vParamAmountXYZ[2],
			sParamCoords },
				sRemarkCoords));

	AddFunc((void*)BreakJoint, cScriptFuncDefinition(
		"void BreakJoint(string &in asName)", 
		"Breaks a joint.",
			{"The name of the joint to break."},
				"Not to be used on joints in SwingDoors, Levers, Wheels, where the joint is part of an interaction."));

	AddFunc((void*)SetBodyMass, cScriptFuncDefinition(
		"void SetBodyMass(string &in asName, float afMass)", 
		"Sets mass of a body.",
			{	sParamBodyName,
				"The value to set the body's mass to." }));

	AddFunc((void*)GetBodyMass, cScriptFuncDefinition("float GetBodyMass(string &in asName)", "Returns mass of a body.", {sParamBodyName,}));

	AddFunc((void*)SetBodyRot, cScriptFuncDefinition(
		"void SetBodyRot(string &in asName, float afX, float afY, float afZ)",
		"Sets body rotation.",
			{	sParamBodyName, vParamsRotXYZ[0], vParamsRotXYZ[1], vParamsRotXYZ[2] }));

	AddFunc((void*)GetBodyRotX, cScriptFuncDefinition("float GetBodyRotX(string &in asName)", "Returns X in body rotation.", {sParamBodyName}));
	AddFunc((void*)GetBodyRotY, cScriptFuncDefinition("float GetBodyRotY(string &in asName)", "Returns Y in body rotation.", {sParamBodyName}));
	AddFunc((void*)GetBodyRotZ, cScriptFuncDefinition("float GetBodyRotZ(string &in asName)", "Returns Z in body rotation.", {sParamBodyName}));

	AddFunc((void*)SetBodyPos, cScriptFuncDefinition(
		"void SetBodyPos(string &in asName, float afX, float afY, float afZ)",
		"Sets body position.",
		{ sParamBodyName, vParamsWorldPosXYZ[0], vParamsWorldPosXYZ[1], vParamsWorldPosXYZ[2] }));

	AddFunc((void*)GetBodyPosX, cScriptFuncDefinition("float GetBodyPosX(string &in asName)", "Returns X in body position.", {sParamBodyName}));
	AddFunc((void*)GetBodyPosY, cScriptFuncDefinition("float GetBodyPosY(string &in asName)", "Returns Y in body position.", {sParamBodyName}));
	AddFunc((void*)GetBodyPosZ, cScriptFuncDefinition("float GetBodyPosZ(string &in asName)", "Returns Z in body position.", {sParamBodyName}));

	const tString sParamParentEnt = "The name of the main entity. " + sRemarkWildCardSupported;
	const tString sParamChildEnt = "The name of the secondary entity.";

	AddFunc((void*)AddEntityCollideCallback, cScriptFuncDefinition(
		"void AddEntityCollideCallback(string &in asParentName, string &in asChildName, string &in asFunction, bool abDeleteOnCollide, int alStates)",
		"Calls a function when two entities collide.",
		{	sParamParentEnt,
			sParamChildEnt,
			sParamFuncToCall,
			sParamCBAutoDestroy,
			"What state triggers the callback. 1: enter-only. -1: leave-only. 0: both."},
				"Callback: void YourFunctionName(string &in asParent, string &in asChild, int alState)."));

	AddFunc((void*)RemoveEntityCollideCallback, cScriptFuncDefinition(
			"void RemoveEntityCollideCallback(string &in asParentName, string &in asChildName)",
			"Removes an entity collide callback.",
				{	sParamParentEnt,
					sParamChildEnt }));
			
	const tString sRopeName = "The name of the rope.";

	AddFunc((void*)MoveRopeToLength, cScriptFuncDefinition(
		"void MoveRopeToLength(string &in asRopeName, float afLength, float afSpeedMul, float afMinSpeed, float afMaxSpeed)",
		"Moves rope to a specified length.",
			{	sRopeName, 
				"The target length of the rope.",
				"Movement speed multiplier.",
				"Minimum movement speed.",
				"Maximum movement speed."}));

	AddFunc((void*)MoveRopeToState, cScriptFuncDefinition(
		"void MoveRopeToState(string &in asRopeName, float afState, float afSpeedMul, float afMinSpeed, float afMaxSpeed)",
		"Moves rope to a specified state.",
		{	sRopeName,
			"The target state of the rope.\n0: min. length. 1: max. length.",
			"Movement speed multiplier.",
			"Minimum movement speed.",
			"Maximum movement speed." }));

	const tString sParamConnectionName = "The internal name of the connection.";
	const tString sParamUsedStates = "The state to use. 1: max only. -1: min only. 0: both.";

	AddFunc((void*)InteractConnectPropWithRope, cScriptFuncDefinition(
		"void InteractConnectPropWithRope(string &in asName, string &in asPropName, string &in asRopeName, bool abInteractOnly, float afSpeedMul,float afMinSpeed, float afMaxSpeed, bool abInvert, int alStatesUsed)",
		"Connects a prop with the movement of a rope.",
			{	sParamConnectionName,
				sParamPropName,
				sRopeName,
				"Whether the connection is only affected by interacting with the prop.",
				"Speed multiplier for rope movement.",
				"Minimum rope movement speed.",
				"Maximum rope movement speed.",
				"Whether to invert rope movement direction.",
				sParamUsedStates },
					"For Levers, the rope only moves when the Lever is at the min, max, or middle."));

	AddFunc((void*)InteractConnectPropWithMoveObject, cScriptFuncDefinition(
		"void InteractConnectPropWithMoveObject(string &in asName, string &in asPropName, string &in asMoveObjectName, bool abInteractOnly, bool abInvert, int alStatesUsed)",
		"Connects a prop with MoveObject amount.",
			{	sParamConnectionName,
				sParamPropName,
				"The name of the MoveObject entity to move.",
				"Whether the connection is only affected by interacting with the prop.",
				"Whether to invert the MoveObject's movement direction.",
				sParamUsedStates },
					"Should only be used if there must be an exact correspondence to prop 'amount' and the MoveObject open amount.\n"
					"It is best used for Wheel-door connections, where the MoveObject moves continuously along with the Wheel.\n"
					"For Levers, the MoveObject only moves when the Lever is at the min, max, or middle."));

	AddFunc((void*)ConnectEntities, cScriptFuncDefinition(
		"void ConnectEntities(string &in asName, string &in asMainEntity, string &in asConnectEntity, bool abInvertStateSent, int alStatesUsed, string &in asCallbackFunc)",
		"Makes two entities share states.",
			{	sParamConnectionName,
				"The name of the entity that triggers the connection.",
				"The name of the entity affected by the connection change.",
				"Whether to invert the forwarded state.",
				sParamUsedStates,
				sParamFuncToCall},
					"Callback: void YourFunctionName(string &in asConnectionName, string &in asMainEntity, string &in asConnectEntity, int alState).\n"
					"Lamp: Max: lit. Min: unlit.\n"
					"MoveObject: Max: open. Min: close.\n"
					"SwingDoor: Max: locked. Min: unlocked.\n"
					"Chest: Max: locked. Min: unlocked.\n"
					"Button: Max: on. Min: off.\n"
					"Lever: Max: unstuck. Min: stuck.\n"
					"Wheel: Max: unstuck. Min: stuck.\n"));
	
	const tString sParamMathValue = "Value.";

	AddFunc((void*)ScriptSin, cScriptFuncDefinition("float MathSin(float afX)", "Returns the sine of the specified value.", { sParamMathValue }));
	AddFunc((void*)ScriptCos, cScriptFuncDefinition("float MathCos(float afX)","Returns the cosine of the specified value.", {sParamMathValue}));
	AddFunc((void*)ScriptTan, cScriptFuncDefinition("float MathTan(float afX)","Returns the tangent of the specified value.", {sParamMathValue}));
	AddFunc((void*)ScriptAsin, cScriptFuncDefinition("float MathAsin(float afX)","Returns the arc sine of the specified value.", {sParamMathValue}));
	AddFunc((void*)ScriptAcos, cScriptFuncDefinition("float MathAcos(float afX)","Returns the arc cosine of the specified value.", {sParamMathValue}));
	AddFunc((void*)ScriptAtan, cScriptFuncDefinition("float MathAtan(float afX)","Returns the arc tangent of the specified value.", {sParamMathValue}));
	AddFunc((void*)ScriptAtan2, cScriptFuncDefinition("float MathAtan2(float afX, float afY)", "Calculates and returns the arc tangent of the specified values.", { sParamMathValue ,sParamMathValue }));
	AddFunc((void*)ScriptSqrt, cScriptFuncDefinition("float MathSqrt(float afX)", "Returns the square root of the specified value.", { sParamMathValue }));
	AddFunc((void*)ScriptPow, cScriptFuncDefinition("float MathPow(float afBase, float afExp)", "Returns the value of afBase raised to the power of afExp.", {sParamMathValue, "Exponent."}));
	AddFunc((void*)ScriptMin, cScriptFuncDefinition("float MathMin(float afA, float afB)","Returns the lower value.", { sParamMathValue ,sParamMathValue }));
	AddFunc((void*)ScriptMax, cScriptFuncDefinition("float MathMax(float afA, float afB)", "Returns the higher value.", { sParamMathValue ,sParamMathValue }));
	AddFunc((void*)ScriptClamp, cScriptFuncDefinition("float MathClamp(float afX, float afMin, float afMax)", "Returns the value clamped between afMin and afMax.", { sParamMathValue, "Minimum.", "Maximum."}));
	AddFunc((void*)ScriptAbs, cScriptFuncDefinition("float MathAbs(float afX)","Returns the absolute value.", { sParamMathValue }));

	const tStringVec vParamMath3DPos = { "Position on the first axis.", "Position on the second axis.", "Position on the third axis." };
	const tStringVec vParamMath3DPos2 = { "Second position on the first axis.", "Second position on the second axis.", "Second position on the third axis." };

	AddFunc((void*)ScriptDist3D, cScriptFuncDefinition(
		"float MathDist3D(float afX1, float afY1, float afZ1, float afX2, float afY2, float afZ2)",
		"Returns the distance between two points.",
		{	vParamMath3DPos[0], vParamMath3DPos[1], vParamMath3DPos[2] ,
			vParamMath3DPos2[0], vParamMath3DPos2[1], vParamMath3DPos2[2] }));

	AddFunc((void*)ScriptDist2D, cScriptFuncDefinition(
		"float MathDist2D(float afX1, float afY1, float afX2, float afY2)", 
		"Returns the distance between two points in 2D space.",
		{	vParamMath3DPos[0], vParamMath3DPos[1],
			vParamMath3DPos2[0], vParamMath3DPos2[1]}));

	AddFunc((void*)ScriptDist3DSqr, cScriptFuncDefinition(
		"float MathDist3DSqr(float afX1, float afY1, float afZ1, float afX2, float afY2, float afZ2)", 
		"Returns the squared distance between two points.",
		{ vParamMath3DPos[0], vParamMath3DPos[1], vParamMath3DPos[2] ,
			vParamMath3DPos2[0], vParamMath3DPos2[1], vParamMath3DPos2[2] }));

	AddFunc((void*)ScriptDist2DSqr, cScriptFuncDefinition(
		"float MathDist2DSqr(float afX1, float afY1, float afX2, float afY2)", 
		"Returns the squared distance between two points in 2D space.",
		{ vParamMath3DPos[0], vParamMath3DPos[1],
			vParamMath3DPos2[0], vParamMath3DPos2[1] }));
	
	AddFunc((void*)ScriptDegToRad, cScriptFuncDefinition(
		"float MathDegToRad(float afX)", 
		"Converts degrees to radians.",
		{ sParamMathValue }));	
	
	AddFunc((void*)ScriptRadToDeg, cScriptFuncDefinition(
		"float MathRadToDeg(float afX)", 
		"Converts radians to degrees.",
		{ sParamMathValue }));

	AddFunc((void*)GetYawFromTwoPoints, cScriptFuncDefinition(
		"float MathYawFrom2D(float afStartX, float afStartZ, float afTargetX, float afTargetZ)",
		"Returns yaw in degrees from two 2D points.",
			{ vParamMath3DPos[0], vParamMath3DPos[1],
				vParamMath3DPos2[0], vParamMath3DPos2[1]}));

	AddFunc((void*)GetPitchFromTwoPoints, cScriptFuncDefinition(
		"float MathPitchFromTwoPoints(float afStartX, float afStartY, float afStartZ, float afTargetX, float afTargetY, float afTargetZ)",
		"Returns pitch in degrees from two 3D points.",
			{	vParamMath3DPos[0], vParamMath3DPos[1], vParamMath3DPos[2],
				vParamMath3DPos2[0], vParamMath3DPos2[1], vParamMath3DPos2[2] }));

	const tString sString2Conv = "The string to convert.";

	AddFunc((void*)ScriptStringToInt, cScriptFuncDefinition(
		"int StringToInt(string &in asString)", 
		"Converts a string into an integer. Invalid returns 0.",
			{ sString2Conv }));

	AddFunc((void*)ScriptStringToFloat, cScriptFuncDefinition(
		"float StringToFloat(string &in asString)", 
		"Converts a string into a float. Invalid returns 0.0f.",
		{ sString2Conv }));

	AddFunc((void*)ScriptStringToBool, cScriptFuncDefinition(
		"bool StringToBool(string &in asString)", 
		"Converts a string into a boolean. Invalid returns false.",
		{ sString2Conv }));
			
	AddFunc((void*)IsKeyDown, cScriptFuncDefinition(
		"bool IsKeyDown(string &in asKey)",
		"Returns whether a key is pressed.",
			{"The internal name of the key/button."}));

	AddFunc((void*)GetPlayTime, cScriptFuncDefinition("float GetPlayTime()","Returns play time for the current save file."));
	AddFunc((void*)GetLocalTimeSeconds,cScriptFuncDefinition("int GetLocalTimeSeconds()","Returns the seconds component of the current local time."));
	AddFunc((void*)GetLocalTimeMinutes, cScriptFuncDefinition("int GetLocalTimeMinutes()", "Returns the minutes component of the current local time."));
	AddFunc((void*)GetLocalTimeHours, cScriptFuncDefinition("int GetLocalTimeHours()", "Returns the hours component of the current local time."));
			
	AddFunc((void*)ColorHexToRed, cScriptFuncDefinition("float ColorHexToRed(string &in asHexColor)", "Returns the red value of a hex color.", {sParamHex}));
	AddFunc((void*)ColorHexToGreen, cScriptFuncDefinition("float ColorHexToGreen(string &in asHexColor)", "Returns the green value of a hex color.", { sParamHex }));
	AddFunc((void*)ColorHexToBlue, cScriptFuncDefinition("float ColorHexToBlue(string &in asHexColor)", "Returns the blue value of a hex color.", { sParamHex }));
	AddFunc((void*)ColorHexToAlpha, cScriptFuncDefinition("float ColorHexToAlpha(string &in asHexColor)", "Returns the alpha value of a hex color.", { sParamHex }));
	AddFunc((void*)ColorToHexRGBA, cScriptFuncDefinition("string& ColorToHexRGBA(float afR, float afG, float afB, float afA)", "Converts color values to hex.", vParamRGBA));
	AddFunc((void*)ColorToHexRGB, cScriptFuncDefinition(
		"string& ColorToHexRGB(float afR, float afG, float afB)", 
		"Converts color values to hex.",
			{ vParamRGBA[0] ,vParamRGBA[1] ,vParamRGBA[2]}));

	AddFunc((void*)FloatToHexRGBA, cScriptFuncDefinition("string& FloatToHexRGBA(float afX)", "Converts float to hex.", {sParamMathValue}));
	AddFunc((void*)FloatToHexRGB, cScriptFuncDefinition("string& FloatToHexRGB(float afX)", "Converts float to hex.", {sParamMathValue}));

	CreateScriptFiles();
}
//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// SCRIPT FUNCTION ENTITY PROPERTIES
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::Print(string& asString)
{
	Log("%s", asString.c_str());
}

void __stdcall cLuxScriptHandler::AddDebugMessage(string& asString, bool abCheckForDuplicates)
{
	gpBase->mpDebugHandler->AddMessage(cString::To16Char(asString),abCheckForDuplicates);
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::ProgLog(string& asLevel, string& asMessage)
{
	tString sLowType = cString::ToLowerCase(asLevel);
	eLuxProgressLogLevel level = eLuxProgressLogLevel_Low;
	if(sLowType == "medium") level = eLuxProgressLogLevel_Medium;
	if(sLowType == "high") level = eLuxProgressLogLevel_High;

    gpBase->mpProgressLogHandler->AddLog(level, asMessage);	
}

//-----------------------------------------------------------------------

bool __stdcall cLuxScriptHandler::ScriptDebugOn()
{
	return gpBase->mpDebugHandler->GetScriptDebugOn();
}

//-----------------------------------------------------------------------

int __stdcall cLuxScriptHandler::GetDifficulty()
{
	int l = (int)gpBase->GetDifficulty();
	return l;
}

//-----------------------------------------------------------------------

string gsDifficulty="";
string& __stdcall cLuxScriptHandler::GetDifficultyString()
{
	switch (gpBase->GetDifficulty())
	{
	case eLuxDifficultyLevel_Easy:
		gsDifficulty = "easy";
		break;
	case eLuxDifficultyLevel_Normal:
		gsDifficulty = "normal";
		break;
	case eLuxDifficultyLevel_Hard:
		gsDifficulty = "hard";
		break;
	default:
		gsDifficulty = "none";
		break;
	}

	return gsDifficulty;
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::SetDifficulty(int alDifficulty)
{
	int l = alDifficulty < 0 ? -alDifficulty : alDifficulty;
	
	if(l > eLuxDifficultyLevel_LastEnum || l < eLuxDifficultyLevel_Easy)
	{
		Error("Difficulty at index '%d' does not exist!\n", alDifficulty);
		return;
	}

	gpBase->SetDifficulty(eLuxDifficultyLevel(l));
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::SetDifficultyString(string& asDifficulty)
{
	tString s = cString::ToLowerCase(asDifficulty);
	int l = 0;

	if		(s == "easy")
		l = eLuxDifficultyLevel_Easy;
	else if (s == "normal")
		l = eLuxDifficultyLevel_Normal;
	else if (s == "hard")
		l = eLuxDifficultyLevel_Hard;
	else
	{
		Error("Difficulty: '%s' does not exist!\n", s.c_str());
		return;
	}

	gpBase->SetDifficulty(eLuxDifficultyLevel(l));
}

//-----------------------------------------------------------------------

float __stdcall cLuxScriptHandler::RandFloat(float afMin, float afMax)
{
	return cMath::RandRectf(afMin, afMax);
}

int __stdcall cLuxScriptHandler::RandInt(int alMin, int alMax)
{
	return cMath::RandRectl(alMin, alMax);
}

void __stdcall cLuxScriptHandler::RandSetSeed(int alSeed)
{
	cMath::Randomize(alSeed);
}

//-----------------------------------------------------------------------

bool __stdcall cLuxScriptHandler::StringContains(string& asString, string& asSubString)
{
	return cString::GetFirstStringPos(asString, asSubString)>=0;
}

//-----------------------------------------------------------------------

string gsGlobalTemp="";

string& __stdcall cLuxScriptHandler::StringSub(string& asString, int alStart, int alCount)
{
	gsGlobalTemp = cString::Sub(asString, alStart, alCount);
	return gsGlobalTemp;
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::AddTimer(string& asName, float afTime, string& asFunction)
{
	cLuxMap *pMap = gpBase->mpMapHandler->GetCurrentMap();
	if(pMap==NULL) return;

	pMap->AddTimer(asName,afTime, asFunction);
}
//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::RemoveTimer(string& asName)
{
	cLuxMap *pMap = gpBase->mpMapHandler->GetCurrentMap();
	if(pMap==NULL) return;

	pMap->RemoveTimer(asName);
}

//-----------------------------------------------------------------------

float __stdcall cLuxScriptHandler::GetTimerTimeLeft(string& asName)
{
	cLuxMap *pMap = gpBase->mpMapHandler->GetCurrentMap();
	if(pMap==NULL) return 0;

	cLuxEventTimer *pTimer = pMap->GetTimer(asName);
	if(pTimer)
		return pTimer->mfCount;
	else
		return 0;
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::SetLocalVarInt(string& asName, int alVal)
{
	SetLocalVarString(asName, cString::ToString(alVal));
}

void __stdcall cLuxScriptHandler::SetLocalVarFloat(string& asName, float afVal)
{
	SetLocalVarString(asName, cString::ToString(afVal));
}

void __stdcall cLuxScriptHandler::SetLocalVarString(string& asName, const string& asVal)
{
	cLuxMap *pMap = gpBase->mpMapHandler->GetCurrentMap();
	if(pMap==NULL) return;

	cLuxScriptVar* pVar = pMap->GetVar(asName);
	if(pVar==NULL)
	{
		Error("Couldn't find local var '%s'\n",asName.c_str());
		return;
	}
	pVar->msVal = asVal;
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::AddLocalVarInt(string& asName, int alVal)
{
	cLuxMap *pMap = gpBase->mpMapHandler->GetCurrentMap();
	if(pMap==NULL) return;

	cLuxScriptVar* pVar = pMap->GetVar(asName);
	if(pVar==NULL) {
		Error("Couldn't find local var '%s'\n",asName.c_str());
		return;
	}

	pVar->msVal = cString::ToString(cString::ToInt(pVar->msVal.c_str(),0)+alVal);
}

void __stdcall cLuxScriptHandler::AddLocalVarFloat(string& asName, float afVal)
{
	cLuxMap *pMap = gpBase->mpMapHandler->GetCurrentMap();
	if(pMap==NULL) return;

	cLuxScriptVar* pVar = pMap->GetVar(asName);
	if(pVar==NULL) {
		Error("Couldn't find local var '%s'\n",asName.c_str());
		return;
	}

	pVar->msVal = cString::ToString(cString::ToFloat(pVar->msVal.c_str(),0)+afVal);
}

void __stdcall cLuxScriptHandler::AddLocalVarString(string& asName, string& asVal)
{
	cLuxMap *pMap = gpBase->mpMapHandler->GetCurrentMap();
	if(pMap==NULL) return;

	cLuxScriptVar* pVar = pMap->GetVar(asName);
	if(pVar==NULL)
	{
		Error("Couldn't find local var '%s'\n",asName.c_str());
		return;
	}
	pVar->msVal += asVal;
}

//-----------------------------------------------------------------------

int __stdcall cLuxScriptHandler::GetLocalVarInt(string& asName)
{
	string sVal = GetLocalVarString(asName);
	if(sVal=="") return 0;

	return cString::ToInt(sVal.c_str(),0);
}

float __stdcall cLuxScriptHandler::GetLocalVarFloat(string& asName)
{
	string sVal = GetLocalVarString(asName);
	if(sVal=="") return 0;

	return cString::ToFloat(sVal.c_str(),0);
}

string gsGetLocalVarNullString = "";
string& __stdcall cLuxScriptHandler::GetLocalVarString(string& asName)
{
	cLuxMap *pMap = gpBase->mpMapHandler->GetCurrentMap();
	if(pMap==NULL) return gsGetLocalVarNullString;

	cLuxScriptVar* pVar = pMap->GetVar(asName);
	if(pVar==NULL)
	{
		Error("Couldn't find local var '%s'\n",asName.c_str());
		return gsScriptNull;
	}
	return pVar->msVal;
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::SetGlobalVarInt(string& asName, int alVal)
{
	SetGlobalVarString(asName, cString::ToString(alVal));
}

void __stdcall cLuxScriptHandler::SetGlobalVarFloat(string& asName, float afVal)
{
	string t =  cString::ToString(afVal);
	SetGlobalVarString(asName, t);
}

void __stdcall cLuxScriptHandler::SetGlobalVarString(string& asName, const string& asVal)
{
	cLuxScriptVar* pVar = gpBase->mpGlobalDataHandler->GetVar(asName);
	if(pVar==NULL)
	{
		Error("Couldn't find Global var '%s'\n",asName.c_str());
		return;
	}
	pVar->msVal = asVal;
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::AddGlobalVarInt(string& asName, int alVal)
{
	cLuxScriptVar* pVar = gpBase->mpGlobalDataHandler->GetVar(asName);
	if(pVar==NULL) {
		Error("Couldn't find Global var '%s'\n",asName.c_str());
		return;
	}

	pVar->msVal = cString::ToString(cString::ToInt(pVar->msVal.c_str(),0)+alVal);
}

void __stdcall cLuxScriptHandler::AddGlobalVarFloat(string& asName, float afVal)
{
	cLuxScriptVar* pVar = gpBase->mpGlobalDataHandler->GetVar(asName);
	if(pVar==NULL) {
		Error("Couldn't find Global var '%s'\n",asName.c_str());
		return;
	}

	pVar->msVal = cString::ToString(cString::ToFloat(pVar->msVal.c_str(),0)+afVal);
}

void __stdcall cLuxScriptHandler::AddGlobalVarString(string& asName, string& asVal)
{
	cLuxScriptVar* pVar = gpBase->mpGlobalDataHandler->GetVar(asName);
	if(pVar==NULL)
	{
		Error("Couldn't find global var '%s'\n",asName.c_str());
		return;
	}
	pVar->msVal += asVal;
}

//-----------------------------------------------------------------------

int __stdcall cLuxScriptHandler::GetGlobalVarInt(string& asName)
{
	string sVal = GetGlobalVarString(asName);
	if(sVal=="") return 0;

	return cString::ToInt(sVal.c_str(),0);
}

float __stdcall cLuxScriptHandler::GetGlobalVarFloat(string& asName)
{
	string sVal = GetGlobalVarString(asName);
	if(sVal=="") return 0;

	return cString::ToFloat(sVal.c_str(),0);
}

string& __stdcall cLuxScriptHandler::GetGlobalVarString(string& asName)
{
	cLuxScriptVar* pVar = gpBase->mpGlobalDataHandler->GetVar(asName);
	if(pVar==NULL)
	{
		Error("Couldn't find global var '%s'\n",asName.c_str());
		return gsScriptNull;
	}
	return pVar->msVal;
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::StartCredits(string& asMusic, bool abLoopMusic, string& asTextCat, string& asTextEntry, int alEndNum)
{
	gpBase->mpCredits->Setup(asMusic, abLoopMusic, asTextCat, asTextEntry, alEndNum);
	gpBase->SetContainer("Credits");
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::AddKeyPart(int alKeyPart)
{
	gpBase->mpCredits->AddKeyPart(alKeyPart);
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::StartDemoEnd()
{
	if(gpBase->mpDemoEnd)
	{
		gpBase->SetContainer("DemoEnd");
	}
	else
	{
		Error("Failed to start demo end screen. Check %s.\n", cString::To8Char(gpBase->msDemoConfigPath).c_str());
	}
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::AutoSave()
{
	gpBase->mpSaveHandler->AutoSave();
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::CheckPoint(string& asName,string& asStartPos ,string& asCallback, string &asDeathHintCat, string &asDeathHintEntry)
{
	gpBase->mpMapHandler->GetCurrentMap()->SetCheckPoint(asName, asStartPos, asCallback);
	gpBase->mpPlayer->GetHelperDeath()->SetHint(asDeathHintCat, asDeathHintEntry);
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::ChangeMap(string& asMapName, string& asStartPos, string& asStartSound, string& asEndSound)
{
	gpBase->mpMapHandler->ChangeMap(asMapName, asStartPos, asStartSound, asEndSound);
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::ClearSavedMaps()
{
	gpBase->mpMapHandler->ClearSaveMapCollection();
}

//-----------------------------------------------------------------------

string gsMapName;
string& __stdcall cLuxScriptHandler::GetCurrentMapName()
{
	gsMapName = gpBase->mpMapHandler->GetCurrentMap()->GetName();
	return gsMapName;
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::CreateDataCache()
{
	gpBase->mpMapHandler->CreateDataCache();
}

void __stdcall cLuxScriptHandler::DestroyDataCache()
{
	gpBase->mpMapHandler->DestroyDataCache();
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::SetMapDisplayNameEntry(string& asNameEntry)
{
	cLuxMap *pMap = gpBase->mpMapHandler->GetCurrentMap();
	if(pMap)	pMap->SetDisplayNameEntry(asNameEntry);
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::SetSkyBoxActive(bool abActive)
{
	cWorld *pWorld = gpBase->mpMapHandler->GetCurrentMap()->GetWorld();
	pWorld->SetSkyBoxActive(abActive);
}

void __stdcall cLuxScriptHandler::SetSkyBoxTexture(string& asTexture)
{
	cWorld *pWorld = gpBase->mpMapHandler->GetCurrentMap()->GetWorld();

    iTexture *pTexture;
	if(asTexture != "")
		pTexture = gpBase->mpEngine->GetResources()->GetTextureManager()->CreateCubeMap(asTexture,true);
	else
		pTexture = NULL;
    
	pWorld->SetSkyBox(pTexture, true);
}

void __stdcall cLuxScriptHandler::SetSkyBoxColor(float afR, float afG, float afB, float afA)
{
	cWorld *pWorld = gpBase->mpMapHandler->GetCurrentMap()->GetWorld();
	pWorld->SetSkyBoxColor(cColor(afR, afG, afB, afA));
}
void __stdcall cLuxScriptHandler::SetSkyBoxColorHex(string& asHexColor)
{
	cColor cC = cColor::FromHex(asHexColor);
	SetSkyBoxColor(cC.r, cC.g, cC.b, cC.a);
}

void __stdcall cLuxScriptHandler::FadeSkyBoxColor(float afR, float afG, float afB, float afA, float afDuration)
{
	cWorld* pWorld = gpBase->mpMapHandler->GetCurrentMap()->GetWorld();
	pWorld->FadeSkyBoxColor(cColor(afR, afG, afB, afA), afDuration);
}
void __stdcall cLuxScriptHandler::FadeSkyBoxColorHex(string& asHexColor, float afDuration)
{
	cColor cC = cColor::FromHex(asHexColor);
	FadeSkyBoxColor(cC.r, cC.g, cC.b, cC.a, afDuration);
}

float __stdcall cLuxScriptHandler::GetSkyboxColorA() {
	return gpBase->mpMapHandler->GetCurrentMap()->GetWorld()->GetSkyBoxColor().a;
}
float __stdcall cLuxScriptHandler::GetSkyboxColorR() {
	return gpBase->mpMapHandler->GetCurrentMap()->GetWorld()->GetSkyBoxColor().r;
}
float __stdcall cLuxScriptHandler::GetSkyboxColorG() {
	return gpBase->mpMapHandler->GetCurrentMap()->GetWorld()->GetSkyBoxColor().g;
}
float __stdcall cLuxScriptHandler::GetSkyboxColorB() {
	return gpBase->mpMapHandler->GetCurrentMap()->GetWorld()->GetSkyBoxColor().b;
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::SetFogActive(bool abActive)
{
	cWorld *pWorld = gpBase->mpMapHandler->GetCurrentMap()->GetWorld();

	pWorld->SetFogActive(abActive);
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::SetFogColor(float afR, float afG, float afB, float afA)
{
	cWorld *pWorld = gpBase->mpMapHandler->GetCurrentMap()->GetWorld();

	pWorld->SetFogColor(cColor(afR, afG, afB, afA));
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::SetFogColorHex(string& asHexColor)
{
	cWorld* pWorld = gpBase->mpMapHandler->GetCurrentMap()->GetWorld();
	pWorld->SetFogColor(cColor::FromHex(asHexColor));
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::FadeFogColor(float afR, float afG, float afB, float afA, float afDuration)
{
	cWorld* pWorld = gpBase->mpMapHandler->GetCurrentMap()->GetWorld();
	pWorld->FadeFogColor(cColor(afR, afG, afB, afA), afDuration);
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::FadeFogColorHex(string& asHexColor, float afDuration)
{
	cColor cC = cColor::FromHex(asHexColor);
	FadeFogColor(cC.r, cC.g, cC.b, cC.a, afDuration);
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::SetFogColorHSB(float afHue, float afSaturation, float afBrightness)
{
	cLuxMap* pMap = gpBase->mpMapHandler->GetCurrentMap();
	if (!pMap) return;

	cWorld* pWorld = pMap->GetWorld();
	if (!pWorld) return;

	const cColor& cCurrentColor = pWorld->GetFogColor();

	cVector3f vHSB = cMath::RGBToHSB(cCurrentColor);

	if (afHue >= 0.0f) vHSB.x = WrapHue(afHue);
	if (afSaturation >= 0.0f) vHSB.y = cMath::Clamp(afSaturation, 0.0f, 1.0f);
	if (afBrightness >= 0.0f) vHSB.z = afBrightness;

	cColor cNewColor = cMath::HSBToRGB(vHSB);
	cNewColor.a = cCurrentColor.a;
	pWorld->SetFogColor(cNewColor);
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::FadeFogColorHSB(float afHue, float afSaturation, float afBrightness, float afDuration)
{
	cLuxMap* pMap = gpBase->mpMapHandler->GetCurrentMap();
	if (!pMap) return;

	cWorld* pWorld = pMap->GetWorld();
	if (!pWorld) return;

	const cColor& cCurrentColor = pWorld->GetFogColor();

	cVector3f vHSB = cMath::RGBToHSB(cCurrentColor);

	if (afHue >= 0.0f) vHSB.x = WrapHue(afHue);
	if (afSaturation >= 0.0f) vHSB.y = cMath::Clamp(afSaturation, 0.0f, 1.0f);
	if (afBrightness >= 0.0f) vHSB.z = afBrightness;

	cColor cNewColor = cMath::HSBToRGB(vHSB);
	cNewColor.a = cCurrentColor.a;
	pWorld->FadeFogColor(cNewColor, afDuration);
}

//-----------------------------------------------------------------------

static bool GetFogHSBHelper(cVector3f& avHSB)
{
	cLuxMap* pMap = gpBase->mpMapHandler->GetCurrentMap();
	if (!pMap) return false;

	cWorld* pWorld = pMap->GetWorld();
	if (!pWorld) return false;

	avHSB = cMath::RGBToHSB(pWorld->GetFogColor());
	return true;
}

float __stdcall cLuxScriptHandler::GetFogHue()
{
	cVector3f vHSB;
	if (!GetFogHSBHelper(vHSB)) return -1.0f;

	return vHSB.x;
}

float __stdcall cLuxScriptHandler::GetFogSaturation()
{
	cVector3f vHSB;
	if (!GetFogHSBHelper(vHSB)) return -1.0f;

	return vHSB.y;
}

float __stdcall cLuxScriptHandler::GetFogBrightness()
{
	cVector3f vHSB;
	if (!GetFogHSBHelper(vHSB)) return -1.0f;

	return vHSB.z;
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::SetFogProperties(float afStart, float afEnd, float afFalloffExp, bool abCulling)
{
	cWorld *pWorld = gpBase->mpMapHandler->GetCurrentMap()->GetWorld();

	pWorld->SetFogStart(afStart);
	pWorld->SetFogEnd(afEnd);
	pWorld->SetFogFalloffExp(afFalloffExp);
	pWorld->SetFogCulling(abCulling);
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::FadeFogProperties(float afStart, float afEnd, float afFalloffExp, float afDuration)
{
	cWorld* pWorld = gpBase->mpMapHandler->GetCurrentMap()->GetWorld();
	pWorld->FadeFogProperties(afStart, afEnd, afFalloffExp, afDuration);
}

//-----------------------------------------------------------------------

float __stdcall cLuxScriptHandler::GetFogStart(){
	return gpBase->mpMapHandler->GetCurrentMap()->GetWorld()->GetFogStart();
}
float __stdcall cLuxScriptHandler::GetFogEnd() {
	return gpBase->mpMapHandler->GetCurrentMap()->GetWorld()->GetFogEnd();
}
float __stdcall cLuxScriptHandler::GetFogFalloffExp() {
	return gpBase->mpMapHandler->GetCurrentMap()->GetWorld()->GetFogFalloffExp();
}
float __stdcall cLuxScriptHandler::GetFogColorA() {
	return gpBase->mpMapHandler->GetCurrentMap()->GetWorld()->GetFogColor().a;
}
float __stdcall cLuxScriptHandler::GetFogColorR() {
	return gpBase->mpMapHandler->GetCurrentMap()->GetWorld()->GetFogColor().r;
}
float __stdcall cLuxScriptHandler::GetFogColorG() {
	return gpBase->mpMapHandler->GetCurrentMap()->GetWorld()->GetFogColor().g;
}
float __stdcall cLuxScriptHandler::GetFogColorB() {
	return gpBase->mpMapHandler->GetCurrentMap()->GetWorld()->GetFogColor().b;
}
//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::FadeColorBalance(string& asTexture1D, float afStrength, float afDuration)
{
	cWorld* pWorld = gpBase->mpMapHandler->GetCurrentMap()->GetWorld();
	pWorld->FadeColorBalanceTo(asTexture1D, afStrength, afDuration);
	gpBase->mpMapHandler->UpdatePostEffectColorBalance();
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::SetupLoadScreen(string &asTextCat, string &asTextEntry, int alRandomNum, string &asImageFile)
{
	gpBase->mpLoadScreenHandler->SetupLoadText(asTextCat, asTextEntry, alRandomNum, asImageFile);
}

void __stdcall cLuxScriptHandler::SetupOneShotLoadScreen(string& asTextCat, string& asTextEntry, string& asImageFile)
{
	gpBase->mpLoadScreenHandler->SetupOneShotLoadText(asTextCat, asTextEntry, asImageFile);
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::FadeIn(float afTime)
{
	gpBase->mpEffectHandler->GetFade()->FadeIn(afTime);
}

void __stdcall cLuxScriptHandler::FadeOut(float afTime)
{
	gpBase->mpEffectHandler->GetFade()->FadeOut(afTime);
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::FadeImageTrailTo(float afAmount, float afSpeed)
{
	gpBase->mpEffectHandler->GetImageTrail()->FadeTo(afAmount, afSpeed);
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::FadeSepiaColorTo(float afAmount, float afSpeed)
{
	gpBase->mpEffectHandler->GetSepiaColor()->FadeTo(afAmount, afSpeed);
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::FadeRadialBlurTo(float afSize, float afSpeed)
{
	gpBase->mpEffectHandler->GetRadialBlur()->FadeTo(afSize, afSpeed);
}

void __stdcall cLuxScriptHandler::SetRadialBlurStartDist(float afStartDist)
{
	gpBase->mpEffectHandler->GetRadialBlur()->SetBlurStartDist(afStartDist);
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::StartEffectFlash(float afFadeIn, float afWhite, float afFadeOut)
{
	gpBase->mpEffectHandler->GetFlash()->Start(afFadeOut, afWhite, afFadeOut);
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::StartEffectEmotionFlash(string &asTextCat, string &asTextEntry, string &asSound)
{
	gpBase->mpEffectHandler->GetEmotionFlash()->Start(asTextCat, asTextEntry, asSound);
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::SetInDarknessEffectsActive(bool abX)
{
	gpBase->mpPlayer->GetHelperInDarkness()->SetActive(abX);
}

//-----------------------------------------------------------------------

bool __stdcall cLuxScriptHandler::GetPlayerInDarkness()
{
	if (!gpBase->mpPlayer) return false;
	return gpBase->mpPlayer->GetHelperInDarkness()->InDarkness();
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::AddEffectVoice(string& asVoiceFile, string& asEffectFile,
												string& asTextCat, string& asTextEntry, bool abUsePostion, 
												string& asPosEntity, float afMinDistance, float afMaxDistance)
{
	cVector3f vPos(0);
	if(abUsePostion)
	{
		iLuxEntity *pEntity = GetEntity(asPosEntity,eLuxEntityType_LastEnum,-1);
		if(pEntity && pEntity->GetBodyNum()>0)
		{
			vPos = pEntity->GetBody(0)->GetLocalPosition();
		}
	}
    
	gpBase->mpEffectHandler->GetPlayVoice()->AddVoice(asVoiceFile, asEffectFile, asTextCat, asTextEntry, abUsePostion, vPos, afMinDistance, afMaxDistance);
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::StopAllEffectVoices(float afFadeOutTime)
{
	gpBase->mpEffectHandler->GetPlayVoice()->StopVoices(1.0f/afFadeOutTime);
}

//-----------------------------------------------------------------------

bool __stdcall cLuxScriptHandler::GetEffectVoiceActive()
{
	return gpBase->mpEffectHandler->GetPlayVoice()->IsActive();
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::StartPlayerSpawnPS(string& asSPSFile)
{
	gpBase->mpPlayer->GetHelperSpawnPS()->Start(asSPSFile);
}

void __stdcall cLuxScriptHandler::StopPlayerSpawnPS()
{
	gpBase->mpPlayer->GetHelperSpawnPS()->Stop();
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::SetEffectVoiceOverCallback(string& asFunc)
{
	gpBase->mpEffectHandler->GetPlayVoice()->SetOverCallback(asFunc);
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::StartScreenShake(float afAmount, float afTime, float afFadeInTime,float afFadeOutTime)
{
	gpBase->mpEffectHandler->GetScreenShake()->Start(afAmount, afTime, afFadeInTime, afFadeOutTime);
}

//-----------------------------------------------------------------------

void cLuxScriptHandler::ShowScreenImage(string& asImageName, 
	float afX, float afY, float afScale, bool abUseRelativeCoordinates, 
	float afDuration, float afFadeIn, float afFadeOut)
{
	gpBase->mpEffectHandler->GetScreenImage()->Start(asImageName, afX, afY, afScale, abUseRelativeCoordinates, afDuration, afFadeIn, afFadeOut);
}

//-----------------------------------------------------------------------

bool __stdcall cLuxScriptHandler::GetFlashbackIsActive()
{
	return gpBase->mpPlayer->GetHelperFlashback()->IsActive();
}

//void __stdcall cLuxScriptHandler::SetFlashbacksDisabled(bool abX)
//{
//	gpBase->mpDebugHandler->SetDisableFlashbacks(abX);
//}

bool __stdcall cLuxScriptHandler::GetDebugFlashbacksDisabled()
{
	return gpBase->mpDebugHandler->GetDisableFlashBacks();
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::SetInsanitySetEnabled(string& asSet, bool abX)
{
	if(abX)	gpBase->mpInsanityHandler->EnableSet(asSet);
	else	gpBase->mpInsanityHandler->DisableSet(asSet);

}

void __stdcall cLuxScriptHandler::StartRandomInsanityEvent()
{
	gpBase->mpInsanityHandler->StartEvent();
}

void __stdcall cLuxScriptHandler::StartInsanityEvent(string& asEventName)
{
	gpBase->mpInsanityHandler->StartEvent(asEventName);
}

void __stdcall cLuxScriptHandler::StopCurrentInsanityEvent()
{
	gpBase->mpInsanityHandler->StopCurrentEvent();
}

bool __stdcall cLuxScriptHandler::InsanityEventIsActive()
{
	return gpBase->mpInsanityHandler->GetCurrentEvent() >= 0;
}

bool __stdcall cLuxScriptHandler::GetAchievementUnlocked(string& asAchievement)
{
	cLuxAchievementHandler_Local* pA = GetAchievementHandler();
	if (!pA) return false;
	return pA->GetAchievementUnlocked(
		pA->GetAchievement(asAchievement));
}

int __stdcall cLuxScriptHandler::GetAchievementKey(string& asAchievement)
{
	cLuxAchievementHandler_Local* pA = GetAchievementHandler();
	if (!pA) return false;

	return pA->GetAchievementKey(
		pA->GetAchievement(asAchievement));
}

void __stdcall cLuxScriptHandler::CreateAchievement(string& asAchievement)
{
	cLuxAchievementHandler_Local* pA = GetAchievementHandler();
	if (!pA) return;

	pA->CreateAchievement(asAchievement);
}

void __stdcall cLuxScriptHandler::UnlockAchievement(string& asName)
{
	cLuxAchievementHandler_Local* pA = GetAchievementHandler();
	if (!pA) return;

	pA->UnlockAchievement(pA->GetAchievement(asName));
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::PlayGuiSound(string& asSoundEntFile, float afVolume)
{
	tString sExt = cString::GetFileExt(asSoundEntFile);

	//Sound entity!
	if(sExt == "" || sExt == "snt")
	{
		gpBase->mpHelpFuncs->PlayGuiSoundData(asSoundEntFile, eSoundEntryType_Gui, true, afVolume);
	}
	//Normal sound
	else
	{
		cSoundHandler *pSoundHandler = gpBase->mpEngine->GetSound()->GetSoundHandler();
		pSoundHandler->PlayGui(asSoundEntFile, true, false, afVolume);
	}
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::SetPlayerActive(bool abActive)
{
	gpBase->mpPlayer->SetActive(abActive);
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::ChangePlayerStateToNormal()
{
	gpBase->mpPlayer->ChangeState(eLuxPlayerState_Normal);
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::SetPlayerCrouching(bool abCrouch)
{
	gpBase->mpPlayer->ChangeMoveState(eLuxMoveState_Normal);

	cLuxMoveState_Normal *pState = static_cast<cLuxMoveState_Normal*>(gpBase->mpPlayer->GetMoveStateData(eLuxMoveState_Normal));
	pState->SetCrouch(abCrouch);
}

bool __stdcall cLuxScriptHandler::GetPlayerCrouching()
{
	if (cLuxMoveState_Normal* pState = static_cast<cLuxMoveState_Normal*>(gpBase->mpPlayer->GetMoveStateData(eLuxMoveState_Normal)))
		return pState->IsCrouching();
	else
		return false;
}

bool __stdcall cLuxScriptHandler::GetPlayerRunning()
{
	if (cLuxMoveState_Normal* pState = static_cast<cLuxMoveState_Normal*>(gpBase->mpPlayer->GetMoveStateData(eLuxMoveState_Normal)))
		return pState->IsRunning();
	else
		return false;
}

bool __stdcall cLuxScriptHandler::GetPlayerLeaning()
{
	return gpBase->mpPlayer->GetLean()->IsLeaning();
}

bool __stdcall cLuxScriptHandler::GetPlayerJumping()
{
	if (cLuxMoveState_Normal* pState = static_cast<cLuxMoveState_Normal*>(gpBase->mpPlayer->GetMoveStateData(eLuxMoveState_Normal)))
		return pState->IsJumping();
	else
		return false;
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::AddPlayerBodyForce(float afX, float afY, float afZ, bool abUseLocalCoords)
{
	iCharacterBody *pBody = gpBase->mpPlayer->GetCharacterBody();

	cVector3f vForce;
	if(abUseLocalCoords)
	{
		vForce = pBody->GetRight() * afX + pBody->GetUp() * afY + pBody->GetForward() * afZ;
	}
	else
	{
		vForce = cVector3f(afX, afY, afZ);
	}

	pBody->AddForce(vForce * ((1.0f / 60.0f) / gpBase->mpEngine->GetStepSize()));
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::ShowPlayerCrossHairIcons(bool abX)
{
	gpBase->mpPlayer->SetScriptShowFocusIconAndCrossHair(abX);
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::SetPlayerPos(float afX, float afY, float afZ)
{
	return gpBase->mpPlayer->GetCharacterBody()->SetFeetPosition(cVector3f(afX, afY, afZ));
}

//-----------------------------------------------------------------------

float __stdcall cLuxScriptHandler::GetPlayerPosX()
{
	return gpBase->mpPlayer->GetCharacterBody()->GetFeetPosition().x;
}

//-----------------------------------------------------------------------

float __stdcall cLuxScriptHandler::GetPlayerPosY()
{
	return gpBase->mpPlayer->GetCharacterBody()->GetFeetPosition().y;
}

//-----------------------------------------------------------------------

float __stdcall cLuxScriptHandler::GetPlayerPosZ()
{
	return gpBase->mpPlayer->GetCharacterBody()->GetFeetPosition().z;
}

//-----------------------------------------------------------------------

float __stdcall cLuxScriptHandler::GetPlayerYaw()
{
	if (cCamera* pCam = gpBase->mpPlayer->GetCharacterBody()->GetCamera())
	{
		return cMath::ToDeg(cMath::GetAngleDistanceRad(0.0f, pCam->GetYaw()));
	}

	return 0.0f;
}

float __stdcall cLuxScriptHandler::GetPlayerPitch()
{
	if (cCamera* pCam = gpBase->mpPlayer->GetCharacterBody()->GetCamera())
	{
		return cMath::ToDeg(pCam->GetPitch());
	}
	else
	{
		return 0.0f;
	}
}

//-----------------------------------------------------------------------

bool __stdcall cLuxScriptHandler::GetPlayerYawWithinRange(float afCenter, float afMaxRange)
{
	cCamera* pCam = gpBase->mpPlayer->GetCharacterBody()->GetCamera();

	if (pCam == NULL) return false;

	const float fPlayerYaw = cMath::ToDeg(pCam->GetYaw());
	const float fDiff = cMath::GetAngleDistanceDeg(fPlayerYaw, afCenter);

	return cMath::Abs(fDiff) <= cMath::Abs(afMaxRange);
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::SetPlayerSanity(float afSanity)
{
	gpBase->mpPlayer->SetSanity(afSanity);
}

void __stdcall cLuxScriptHandler::AddPlayerSanity(float afSanity)
{
	gpBase->mpPlayer->AddSanity(afSanity);
}

float __stdcall cLuxScriptHandler::GetPlayerSanity()
{
	return gpBase->mpPlayer->GetSanity();
}

int __stdcall cLuxScriptHandler::GetPlayerSanityCollapseCount()
{
	return gpBase->mpPlayer->GetInsanityCollapse()->GetTotalCollapseCount();
}

void __stdcall cLuxScriptHandler::SetPlayerHealth(float afHealth)
{
	gpBase->mpPlayer->SetHealth(afHealth);
}

void __stdcall cLuxScriptHandler::AddPlayerHealth(float afHealth)
{
	gpBase->mpPlayer->AddHealth(afHealth);
}

float __stdcall cLuxScriptHandler::GetPlayerHealth()
{
	return gpBase->mpPlayer->GetHealth();
}

void __stdcall cLuxScriptHandler::SetPlayerLampOil(float afOil)
{
	gpBase->mpPlayer->SetLampOil(afOil);
}

void __stdcall cLuxScriptHandler::AddPlayerLampOil(float afOil)
{
	gpBase->mpPlayer->AddLampOil(afOil);
}

float __stdcall cLuxScriptHandler::GetPlayerLampOil()
{
	return gpBase->mpPlayer->GetLampOil();
}

//-----------------------------------------------------------------------

float __stdcall cLuxScriptHandler::GetPlayerSpeed()
{
	return gpBase->mpPlayer->GetCharacterBody()->GetVelocity(gpBase->mpEngine->GetFrameTime()).Length();
}

//-----------------------------------------------------------------------

float __stdcall cLuxScriptHandler::GetPlayerYSpeed()
{
	return gpBase->mpPlayer->GetCharacterBody()->GetVelocity(gpBase->mpEngine->GetFrameTime()).y;
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::MovePlayerForward(float afAmount)
{
	//gpBase->mpPlayer->GetCharacterBody()->Move(eCharDir_Forward, afAmount);
	gpBase->mpPlayer->GetCharacterBody()->MoveFor(eCharDir_Forward, afAmount, 1.0f / 60.0f);
}

void __stdcall cLuxScriptHandler::MovePlayerRight(float afAmount)
{
	//gpBase->mpPlayer->GetCharacterBody()->Move(eCharDir_Right, afAmount);
	gpBase->mpPlayer->GetCharacterBody()->MoveFor(eCharDir_Right, afAmount, 1.0f / 60.0f);
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::SetPlayerPermaDeathSound(string& asSound)
{
	gpBase->mpPlayer->SetCurrentPermaDeathSound(asSound);
}

void __stdcall cLuxScriptHandler::SetPermaDeathActive(bool abX)
{
	gpBase->mpPlayer->SetUsePermaDeath(abX);
}

bool __stdcall cLuxScriptHandler::GetPermaDeathActive()
{
	return gpBase->mpPlayer->UsePermaDeath();
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::SetSanityDrainDisabled(bool abX)
{
	gpBase->mpPlayer->SetSanityDrainDisabled(abX);
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::GiveSanityBoost()
{
	gpBase->mpPlayer->GiveSanityBoost(eLuxPlayerSanityBoost_Default);
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::GiveSanityBoostSmall()
{
	gpBase->mpPlayer->GiveSanityBoost(eLuxPlayerSanityBoost_DefaultSmall);
}

//-----------------------------------------------------------------------

 void __stdcall cLuxScriptHandler::GiveSanityDamage(float afAmount, bool abUseEffect)
{
	if(abUseEffect)
		gpBase->mpPlayer->GiveSanityDamage(afAmount);
	else
		gpBase->mpPlayer->LowerSanity(afAmount, false);
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::GivePlayerDamage(float afAmount, string& asType, bool abSpinHead, bool abLethal)
{
	tString sLowType = cString::ToLowerCase(asType);
	eLuxDamageType type = eLuxDamageType_BloodSplat;

	if(cString::GetFirstStringPos(sLowType, "claw") >= 0) 
		type = eLuxDamageType_Claws;

	if(cString::GetFirstStringPos(sLowType, "slash") >= 0) 
		type = eLuxDamageType_Slash;

	if(cString::GetFirstStringPos(sLowType, "acid") >= 0) 
		type = eLuxDamageType_AcidSplat;

	gpBase->mpPlayer->GiveDamage(afAmount, 1, type, abSpinHead,abLethal);
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::FadePlayerFOVMulTo(float afX, float afSpeed)
{
	gpBase->mpPlayer->FadeFOVMulTo(afX, afSpeed);
}

void __stdcall cLuxScriptHandler::FadePlayerAspectMulTo(float afX, float afSpeed)
{
	gpBase->mpPlayer->FadeAspectMulTo(afX, afSpeed);
}

void __stdcall cLuxScriptHandler::FadePlayerRollTo(float afX, float afSpeedMul, float afMaxSpeed)
{
	gpBase->mpPlayer->FadeRollTo(cMath::ToRad(afX), afSpeedMul, cMath::ToRad(afMaxSpeed));
}

void __stdcall cLuxScriptHandler::MovePlayerHeadPos(float afX, float afY, float afZ, float afSpeed, float afSlowDownDist)
{
	gpBase->mpPlayer->MoveHeadPosAdd(eLuxHeadPosAdd_Script, cVector3f(afX, afY, afZ), afSpeed, afSlowDownDist);
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::StartPlayerLookAt(string& asEntityName, float afSpeedMul, float afMaxSpeed, string & asAtTargetCallback)
{
	iLuxEntity *pEntity = GetEntity(asEntityName, eLuxEntityType_LastEnum, -1);
	if(pEntity==NULL) return;

	cVector3f vPos =0;
	if(pEntity->GetBodyNum()>0)
		vPos = pEntity->GetBody(0)->GetLocalPosition();
	else if(pEntity->GetMeshEntity())
		vPos = pEntity->GetMeshEntity()->GetBoundingVolume()->GetWorldCenter();
	else
	{
		Error("Entity %s does not have body or mesh entity! Cannot make player look at it!", asEntityName.c_str());
		return;
	}

	gpBase->mpPlayer->GetHelperLookAt()->SetTarget(vPos, afSpeedMul, afMaxSpeed, asAtTargetCallback);
	gpBase->mpPlayer->GetHelperLookAt()->SetActive(true);
}

void __stdcall cLuxScriptHandler::StopPlayerLookAt()
{
	gpBase->mpPlayer->GetHelperLookAt()->SetActive(false);
}

void __stdcall cLuxScriptHandler::SetPlayerLookAtDisabled(bool abX)
{
	gpBase->mpPlayer->GetHelperLookAt()->SetDisabled(abX);
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::SetPlayerMoveSpeedMul(float afMul)
{
	gpBase->mpPlayer->SetScriptMoveSpeedMul(afMul);
}

void __stdcall cLuxScriptHandler::SetPlayerRunSpeedMul(float afMul)
{
	gpBase->mpPlayer->SetScriptRunSpeedMul(afMul);
}

void __stdcall cLuxScriptHandler::SetPlayerLookSpeedMul(float afMul)
{
	gpBase->mpPlayer->SetLookSpeedMul(eLuxPlayerLookSpeedMul_Script, afMul);
}

void __stdcall cLuxScriptHandler::SetPlayerJumpForceMul(float afMul)
{
	gpBase->mpPlayer->SetScriptJumpForceMul(afMul);
}

void __stdcall cLuxScriptHandler::SetPlayerJumpDisabled(bool abX)
{
	gpBase->mpPlayer->SetJumpDisabled(abX);
}

void __stdcall cLuxScriptHandler::SetPlayerCrouchDisabled(bool abX)
{
	gpBase->mpPlayer->SetCrouchDisabled(abX);
}

void __stdcall cLuxScriptHandler::SetPlayerLeanDisabled(bool abX)
{
	gpBase->mpPlayer->SetLeanDisabled(abX);
}

void __stdcall cLuxScriptHandler::SetPlayerRunDisabled(bool abX)
{
	gpBase->mpPlayer->SetRunDisabled(abX);
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::SetPlayerFallDamageDisabled(bool abX)
{
	gpBase->mpPlayer->SetNoFallDamage(abX);
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::TeleportPlayer(string &asStartPosName)
{
	cLuxNode_PlayerStart *pNode = gpBase->mpMapHandler->GetCurrentMap()->GetPlayerStart(asStartPosName);
	if(pNode==NULL)
	{
		Error("Start pos '%s' could not be found!\n", asStartPosName.c_str());
		return;
	}

    gpBase->mpPlayer->PlaceAtStartNode(pNode);
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::SetLanternActive(bool abX, bool abUseEffects)
{
	gpBase->mpPlayer->GetHelperLantern()->SetActive(abX, abUseEffects);
}

//-----------------------------------------------------------------------

bool __stdcall cLuxScriptHandler::GetLanternActive()
{
	return gpBase->mpPlayer->GetHelperLantern()->IsActive();
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::SetLanternDisabled(bool abX)
{
	gpBase->mpPlayer->GetHelperLantern()->SetDisabled(abX);
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::SetLanternLitCallback(string &asCallback)
{
	cLuxMap *pMap = gpBase->mpMapHandler->GetCurrentMap();

	pMap->SetLanternLitCallback(asCallback);
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::SetMessage(string &asTextCategory, string &asTextEntry, float afTime)
{
	gpBase->mpMessageHandler->SetMessage(kTranslate(asTextCategory, asTextEntry), afTime);
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::StartChestMessage(string &asCat, string& asEnt, bool abShowYesNo, string& asCallback)
{
	gpBase->mpMessageHandler->StartChestMessage(kTranslate(asCat, asEnt), abShowYesNo, asCallback);
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::SetDeathHint(string &asTextCategory, string &asTextEntry)
{
	gpBase->mpPlayer->GetHelperDeath()->SetHint(asTextCategory, asTextEntry);
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::DisableDeathStartSound()
{
	gpBase->mpPlayer->GetHelperDeath()->DisableStartSound();
}

//-----------------------------------------------------------------------

bool __stdcall cLuxScriptHandler::GetPlayerSeenByEnemy(string& asName)
{
	cLuxMap* pMap = gpBase->mpMapHandler->GetCurrentMap();
	if (pMap == NULL)
	{
		Error("GetPlayerSeenByEnemy failed! No map was set!\n");
		return false;
	}

	bool bSeen = false;

	if (cString::CountCharsInString(asName, "*") > 0 ||
		asName == "")
	{
		cLuxEntityIterator it = pMap->GetEntityIterator();
		while (it.HasNext())
		{
			iLuxEntity* pEnt = it.Next();
			if (pEnt->GetEntityType() != eLuxEntityType_Enemy) continue;
			if (asName != "" && !GetWildcardMatch(pEnt->GetName(), asName)) continue;
			if (!static_cast<iLuxEnemy*>(pEnt)->CanSeePlayer()) continue;

			bSeen = true;
			break;
		}
	}
	else
	{
		if (iLuxEnemy* pEnemy = ToEnemy(GetEntity(asName, eLuxEntityType_Enemy, -1)))
			bSeen = pEnemy->CanSeePlayer();
		else
			Error("Can't find enemy '%s'!\n", asName.c_str());
	}

	return bSeen;
}

//-----------------------------------------------------------------------

bool __stdcall cLuxScriptHandler::GetPlayerWasDetected()
{
	return gpBase->mpPlayer->GetGotDetected();
}
void __stdcall cLuxScriptHandler::ResetPlayerWasDetected()
{
	return gpBase->mpPlayer->ResetGotDetected();
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::AddNote(string& asNameAndTextEntry, string& asImage)
{
	gpBase->mpJournal->AddNote(asNameAndTextEntry, asImage);
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::OpenNote(string& asNameAndTextEntry)
{
	gpBase->mpJournal->OpenNoteEntry(asNameAndTextEntry);
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::RemoveNote(string& asNameAndTextEntry)
{
	if (!gpBase->mpJournal->RemoveNote(asNameAndTextEntry))
		Error("Could not remove note '%s'\n", asNameAndTextEntry.c_str());
}
void __stdcall cLuxScriptHandler::RemoveAllNotes()
{
	if (!gpBase->mpJournal->RemoveAllNotes())
		Error("Could not remove notes\n");
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::AddDiary(string& asNameAndTextEntry, string& asImage)
{
	int lReturnNum=0;
	gpBase->mpJournal->AddDiary(asNameAndTextEntry, asImage,lReturnNum);
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::OpenDiary(string& asNameAndTextEntry, int alEntryIdx)
{
	gpBase->mpJournal->OpenDiaryEntry(asNameAndTextEntry, alEntryIdx);
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::RemoveDiary(string& asNameAndTextEntry, int alIndex)
{
	if(!gpBase->mpJournal->RemoveDiary(asNameAndTextEntry, alIndex, true))
		Error("Could not remove diary '%s'\n", asNameAndTextEntry.c_str());
}
void __stdcall cLuxScriptHandler::ResetDiary(string& asNameAndTextEntry, int alIndex)
{
	if (!gpBase->mpJournal->RemoveDiary(asNameAndTextEntry, alIndex, false))
		Error("Could not remove diary '%s'\n", asNameAndTextEntry.c_str());
}
void __stdcall cLuxScriptHandler::RemoveAllDiaries()
{
	if (!gpBase->mpJournal->RemoveAllDiaries(true))
		Error("Could not remove diaries!\n");
}
void __stdcall cLuxScriptHandler::ResetAllDiaries()
{
	if (!gpBase->mpJournal->RemoveAllDiaries(false))
		Error("Could not remove diaries!\n");
}

//-----------------------------------------------------------------------

bool cLuxScriptHandler::HasNote(string& asNameAndTextEntry)
{
	return gpBase->mpJournal->HasNote(asNameAndTextEntry);
}
bool cLuxScriptHandler::HasDiary(string& asNameAndTextEntry)
{
	return gpBase->mpJournal->HasDiary(asNameAndTextEntry);
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::ReturnOpenJournal(bool abOpenJournal)
{
	cLuxItemType_Diary::mbShowJournalOnPickup = abOpenJournal;
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::AddQuest(string& asName, string& asNameAndTextEntry)
{
	tString sTextEntry = "Quest_"+asNameAndTextEntry+"_Text";

	if(gpBase->mpJournal->AddQuestNote(asName, asNameAndTextEntry))
	{
		gpBase->mpProgressLogHandler->AddLog(eLuxProgressLogLevel_High, "Added Memento "+ asName);
		
		gpBase->mpHintHandler->Add("QuestAdded", kTranslate("Hints", "QuestAdded"), 0);
		
		gpBase->mpMessageHandler->StarQuestAddedMessage();
		
		//tWString sMess = kTranslate("Quest", "QuestAdded") + _W("\n") + kTranslate("Journal", sTextEntry);
		//gpBase->mpMessageHandler->SetMessage(sMess, 0);	
		//gpBase->mpHelpFuncs->PlayGuiSoundData("quest_added", eSoundEntryType_Gui);
	}
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::CompleteQuest(string& asName, string& asNameAndTextEntry)
{
	tString sTextEntry = "Quest_"+asNameAndTextEntry+"_Text";

	gpBase->mpJournal->AddQuestNote(asName, asNameAndTextEntry);
	if(gpBase->mpJournal->DisableQuestNote(asName))
	{
		gpBase->mpProgressLogHandler->AddLog(eLuxProgressLogLevel_High, "Completed Quest "+ asName);
		
		cLuxMap *pMap = gpBase->mpMapHandler->GetCurrentMap();
		if(pMap) pMap->AddCompletionAmount(gpBase->mpCompletionCountHandler->mlQuestCompletionValue, 6.0f);
	}
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::CompleteAllQuests()
{
	gpBase->mpJournal->DisableAllQuestNotes();
}

//-----------------------------------------------------------------------

bool __stdcall cLuxScriptHandler::QuestIsCompleted(string& asName)
{
	cLuxQuestNote *pQuest = gpBase->mpJournal->GetQuestNote(asName);
	if(pQuest==NULL) return false;

	return pQuest->mbActive==false;
}

bool __stdcall cLuxScriptHandler::QuestIsAdded(string& asName)
{
	cLuxQuestNote *pQuest = gpBase->mpJournal->GetQuestNote(asName);
	if(pQuest==NULL) return false;
	return true;
}

void __stdcall cLuxScriptHandler::SetNumberOfQuestsInMap(int alNumberOfQuests)
{
	cLuxMap *pMap = gpBase->mpMapHandler->GetCurrentMap();
	if(pMap==NULL) return;

	pMap->SetNumberOfQuests(alNumberOfQuests);
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::GiveHint(string& asName, string& asMessageCat, string& asMessageEntry, float afTimeShown)
{
	gpBase->mpHintHandler->Add(asName, kTranslate(asMessageCat, asMessageEntry), afTimeShown);
}


void __stdcall cLuxScriptHandler::RemoveHint(string &asName)
{
	gpBase->mpHintHandler->Remove(asName);
}

void __stdcall cLuxScriptHandler::BlockHint(string& asName)
{
	gpBase->mpHintHandler->Block(asName);
}

void __stdcall cLuxScriptHandler::UnBlockHint(string& asName)
{
	gpBase->mpHintHandler->UnBlock(asName);
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::ExitInventory()
{
	if(gpBase->mpInputHandler->GetState() != eLuxInputState_Inventory) return;

	gpBase->mpInventory->ExitPressed();
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::SetInventoryDisabled(bool abX)
{
	gpBase->mpInventory->SetDisabled(abX);
}

void __stdcall cLuxScriptHandler::SetInventoryMessage(string &asTextCategory, string &asTextEntry, float afTime)
{
	gpBase->mpInventory->SetMessageText(kTranslate(asTextCategory, asTextEntry), afTime);
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::GiveItem(string& asName, string& asType, string& asSubTypeName, string& asImageName, float afAmount)
{
	eLuxItemType type = gpBase->mpInventory->GetItemTypeFromString(asType);
	if(gpBase->mpInventory->AddItem(asName, type, asSubTypeName, asImageName, afAmount, "", ""))
	{
		if(gpBase->mpMessageHandler->GetItemPickUpMessageStyle() == eLuxItemPickUpStyle_Modern)
			gpBase->mpMessageHandler->SetVisualMessage(asImageName);
	}
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::GiveItemFromFile(string& asName, string& asFileName)
{
	cLuxMap *pMap = gpBase->mpMapHandler->GetCurrentMap();
	if(pMap==NULL) return;

	pMap->ResetLatestEntity();
	pMap->CreateEntity(asName,asFileName, cMatrixf::Identity,1);
	iLuxEntity *pEntity = pMap->GetLatestEntity();
	if(pEntity)
	{
		if(pEntity->GetEntityType() == eLuxEntityType_Prop)
		{
			iLuxProp *pProp = static_cast<iLuxProp*>(pEntity);
			if(pProp->GetPropType() == eLuxPropType_Item)
			{
				cLuxProp_Item *pItem = static_cast<cLuxProp_Item*>(pProp);
				tString sItemImage = pItem->GetImageFile();

				if (gpBase->mpInventory->AddItem(asName, pItem->GetItemType(), pItem->GetSubItemTypeName(), sItemImage, pItem->GetAmount(), "", ""))
				{
					if (gpBase->mpMessageHandler->GetItemPickUpMessageStyle() == eLuxItemPickUpStyle_Modern)
						gpBase->mpMessageHandler->SetVisualMessage(sItemImage);
				}
			}
		}
		
		pMap->DestroyEntity(pEntity);
	}
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::RemoveItem(string& asName)
{
	gpBase->mpInventory->RemoveItem(asName);
}

void __stdcall cLuxScriptHandler::RemoveAllItems()
{
	gpBase->mpInventory->RemoveAllItems();
}

bool __stdcall cLuxScriptHandler::HasItem(string& asName)
{
	return gpBase->mpInventory->GetItem(asName)!=NULL;
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::SetTinderboxes(int alAmount)
{
	gpBase->mpPlayer->SetTinderboxes(alAmount);
}

void __stdcall cLuxScriptHandler::AddTinderboxes(int alAmount)
{
	gpBase->mpPlayer->AddTinderboxes(alAmount);
}

int __stdcall cLuxScriptHandler::GetTinderboxes()
{
	return gpBase->mpPlayer->GetTinderboxes();
}

int __stdcall cLuxScriptHandler::GetOilPotions()
{
	return gpBase->mpInventory->GetItemsOfTypeCount(eLuxItemType_LampOil);
}

int __stdcall cLuxScriptHandler::GetSanityPotions()
{
	return gpBase->mpInventory->GetItemsOfTypeCount(eLuxItemType_Sanity);
}

int __stdcall cLuxScriptHandler::GetHealthPotions()
{
	return gpBase->mpInventory->GetItemsOfTypeCount(eLuxItemType_Health);
}

void __stdcall cLuxScriptHandler::SetCoins(int alAmount)
{
	gpBase->mpPlayer->SetCoins(alAmount);
}

void __stdcall cLuxScriptHandler::AddCoins(int alAmount)
{
	gpBase->mpPlayer->AddCoins(alAmount);
}

int __stdcall cLuxScriptHandler::GetCoins()
{
	return gpBase->mpPlayer->GetCoins();
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::AddCombineCallback(string& asName, string& asItemA, string& asItemB, string& asFunction, bool abAutoDestroy)
{
	gpBase->mpInventory->AddCombineCallback(asName, asItemA, asItemB, asFunction, abAutoDestroy);
}

void __stdcall cLuxScriptHandler::RemoveCombineCallback(string& asName)
{
	gpBase->mpInventory->RemoveCombineCallback(asName);
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::AddUseItemCallback(string& asName, string& asItem, string& asEntity, string& asFunction, bool abAutoDestroy)
{
	cLuxMap *pMap = gpBase->mpMapHandler->GetCurrentMap();
	if(pMap==NULL) return;

    pMap->AddUseItemCallback(asName, asItem, asEntity, asFunction, abAutoDestroy);
}

void __stdcall cLuxScriptHandler::RemoveUseItemCallback(string& asName)
{
	cLuxMap *pMap = gpBase->mpMapHandler->GetCurrentMap();
	if(pMap==NULL) return;

	pMap->RemoveUseItemCallback(asName);
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::PreloadParticleSystem(string& asPSFile)
{
	cResources *pResources = gpBase->mpEngine->GetResources();
	pResources->GetParticleManager()->Preload(asPSFile);	
}

void __stdcall cLuxScriptHandler::PreloadSound(string& asSoundFile)
{
	cResources *pResources = gpBase->mpEngine->GetResources();
	pResources->GetSoundEntityManager()->Preload(asSoundFile);
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::CreateParticleSystemAtEntity(string& asPSName, string& asPSFile, string& asEntity, bool abSavePS)
{
	CreateParticleSystemAtEntityExt(asPSName, asPSFile, asEntity, abSavePS, 1,1,1,1, false, 1,2,100,110);
}

void __stdcall cLuxScriptHandler::CreateParticleSystemAtEntityExt(	string& asPSName, string& asPSFile, string& asEntity, bool abSavePS, 
																	float afR, float afG, float afB, float afA,
																	bool abFadeAtDistance, float afFadeMinEnd, float afFadeMinStart, 
																	float afFadeMaxStart, float afFadeMaxEnd)
{
	cLuxMap *pMap = gpBase->mpMapHandler->GetCurrentMap();
	if(pMap==NULL) return;

	cParticleSystem *pPS=NULL;

	//////////////////////////
	// Player
	if(asEntity == "Player")
	{
		pPS = pMap->GetWorld()->CreateParticleSystem(asPSName,asPSFile,1.0f);
		if(pPS)
		{
			pPS->SetPosition(gpBase->mpPlayer->GetCharacterBody()->GetPosition());
			pPS->SetIsSaved(abSavePS);
		}
	}
	//////////////////////////
	// Normal entity
	else
	{
		iLuxEntity* pEntity = GetEntity(asEntity, eLuxEntityType_LastEnum, -1);
		if(pEntity==NULL) return;	

		pPS = pMap->GetWorld()->CreateParticleSystem(asPSName,asPSFile,1.0f);
		if(pPS)
		{
			if(abSavePS==false) pEntity->GetAttachEntity()->AddChild(pPS);
			else				pPS->SetMatrix(pEntity->GetAttachEntity()->GetWorldMatrix());
			pPS->SetIsSaved(abSavePS);
		}
	}

	//////////////////////////
	// Settings
	if(pPS)
	{
		pPS->SetColor(cColor(afR, afG, afB, afA));
		pPS->SetFadeAtDistance(abFadeAtDistance);
		pPS->SetMinFadeDistanceEnd(afFadeMinEnd);
		pPS->SetMinFadeDistanceStart(afFadeMinStart);
		pPS->SetMaxFadeDistanceStart(afFadeMaxStart);
		pPS->SetMaxFadeDistanceEnd(afFadeMaxEnd);
	}
}

//-----------------------------------------------------------------------

static cParticleSystem* GetParticleSystemByName(tString& asName)
{
	cLuxMap* pMap = gpBase->mpMapHandler->GetCurrentMap();
	if (pMap == NULL) return NULL;

	cParticleSystemIterator it = pMap->GetWorld()->GetParticleSystemIterator();
	while (it.HasNext())
	{
		cParticleSystem* pPS = it.Next();
		if (pPS->GetName() == asName)
		{
			return pPS;
		}
	}
	return NULL;
}

void __stdcall cLuxScriptHandler::SetParticleSystemColor(string& asPSName, float afR, float afG, float afB, float afA)
{
	if (cParticleSystem* pPS = GetParticleSystemByName(asPSName))
		pPS->SetColor(cColor(afR, afG, afB, afA));
	else
		Error("Could not find particle system '%s'\n", asPSName.c_str());
}

void __stdcall cLuxScriptHandler::SetParticleSystemColorHex(string& asPSName, string& asHexColor)
{
	cColor col = cColor::FromHex(asHexColor);
	SetParticleSystemColor(asPSName, col.r, col.g, col.b, col.a);
}

float __stdcall cLuxScriptHandler::GetParticleSystemColorR(string& asPSName)
{
	if (cParticleSystem* pPS = GetParticleSystemByName(asPSName))
		return pPS->GetColor().r;

	Error("Could not find particle system '%s'\n", asPSName.c_str());
	return 0.0f;
}

float __stdcall cLuxScriptHandler::GetParticleSystemColorG(string& asPSName)
{
	if (cParticleSystem* pPS = GetParticleSystemByName(asPSName))
		return pPS->GetColor().g;

	Error("Could not find particle system '%s'\n", asPSName.c_str());
	return 0.0f;
}

float __stdcall cLuxScriptHandler::GetParticleSystemColorB(string& asPSName)
{
	if (cParticleSystem* pPS = GetParticleSystemByName(asPSName))
		return pPS->GetColor().b;

	Error("Could not find particle system '%s'\n", asPSName.c_str());
	return 0.0f;
}

float __stdcall cLuxScriptHandler::GetParticleSystemColorA(string& asPSName)
{
	if (cParticleSystem* pPS = GetParticleSystemByName(asPSName))
		return pPS->GetColor().a;

	Error("Could not find particle system '%s'\n", asPSName.c_str());
	return 0.0f;
}

string& __stdcall cLuxScriptHandler::GetParticleSystemColorHex(string& asPSName)
{
	if (cParticleSystem* pPS = GetParticleSystemByName(asPSName))
	{
		gsHexCol = cColor::ToHex(pPS->GetColor());
		return gsHexCol;
	}

	Error("Could not find particle system '%s'\n", asPSName.c_str());
	return gsScriptNull;
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::SetParticleSystemPosition(string& asPSName, float afX, float afY, float afZ)
{
	if (cParticleSystem* pPS = GetParticleSystemByName(asPSName))
		pPS->SetWorldPosition(cVector3f(afX, afY, afZ));
	else
		Error("Could not find particle system '%s'\n", asPSName.c_str());
}

float __stdcall cLuxScriptHandler::GetParticleSystemPositionX(string& asPSName)
{
	if (cParticleSystem* pPS = GetParticleSystemByName(asPSName))
		return pPS->GetWorldPosition().x;

	Error("Could not find particle system '%s'\n", asPSName.c_str());
	return 0.0f;
}

float __stdcall cLuxScriptHandler::GetParticleSystemPositionY(string& asPSName)
{
	if (cParticleSystem* pPS = GetParticleSystemByName(asPSName))
		return pPS->GetWorldPosition().y;
	
	Error("Could not find particle system '%s'\n", asPSName.c_str());
	return 0.0f;
}

float __stdcall cLuxScriptHandler::GetParticleSystemPositionZ(string& asPSName)
{
	if (cParticleSystem* pPS = GetParticleSystemByName(asPSName))
		return pPS->GetWorldPosition().z;

	Error("Could not find particle system '%s'\n", asPSName.c_str());
	return 0.0f;
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::SetParticleSystemAffectedByLightsDisabled(string& asPSName, bool abDisabled)
{
	if (cParticleSystem* pPS = GetParticleSystemByName(asPSName))
	{
		pPS->SetAffectedByLightLevel(!abDisabled);
		return;
	}

	Error("Could not find particle system '%s'\n", asPSName.c_str());
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::DestroyParticleSystem(tString& asName)
{
	cLuxMap* pMap = gpBase->mpMapHandler->GetCurrentMap();
	
	if (pMap == NULL) return;

	bool bFound = false;

	cParticleSystemIterator it = pMap->GetWorld()->GetParticleSystemIterator();

	while (it.HasNext())
	{
		cParticleSystem* pPS = it.Next();

		if (pPS->GetName() == asName && !pPS->IsDying())
		{
			pPS->Kill();
			bFound = true;
		}
	}

	if (!bFound) Error("Could not find active particle system '%s'\n", asName.c_str());
}

void __stdcall cLuxScriptHandler::DestroyParticleSystemInstantly(tString& asName)
{
	cLuxMap* pMap = gpBase->mpMapHandler->GetCurrentMap();

	if (pMap == NULL) return;

	bool bFound = false;

	cParticleSystemIterator it = pMap->GetWorld()->GetParticleSystemIterator();

	while (it.HasNext())
	{
		cParticleSystem* pPS = it.Next();

		if (pPS->GetName() == asName && !pPS->IsDying())
		{
			pPS->KillInstantly();
			bFound = true;
		}
	}

	if (!bFound) Error("Could not find active particle system '%s'\n", asName.c_str());
}

//-----------------------------------------------------------------------


void __stdcall cLuxScriptHandler::PlaySoundAtEntity(string& asSoundName, string& asSoundFile, string& asEntity, float afFadeTime, bool abSaveSound)
{
	float fFadeSpeed = afFadeTime ==0 ? 0 : 1.0f/afFadeTime;

	bool bRemoveWhenOver = true;//abSaveSound ? false : true;

	//////////////////////////
	// Player
	if(asEntity == "Player")
	{
		cLuxMap *pMap = gpBase->mpMapHandler->GetCurrentMap();
		if(pMap==NULL) return;

		cSoundEntity *pSound= pMap->GetWorld()->CreateSoundEntity(asSoundName, asSoundFile,bRemoveWhenOver);
		if(pSound)
		{
			pSound->SetForcePlayAsGUISound(true);
			
			pSound->SetIsSaved(abSaveSound);
			if(afFadeTime >0) pSound->FadeIn(fFadeSpeed);
		}
	}
	//////////////////////////
	// Normal entity
	else
	{
		iLuxEntity* pEntity = GetEntity(asEntity, eLuxEntityType_LastEnum, -1);
		if(pEntity==NULL) return;

		cLuxMap *pMap = gpBase->mpMapHandler->GetCurrentMap();
		if(pMap==NULL) return;

		cSoundEntity *pSound= pMap->GetWorld()->CreateSoundEntity(asSoundName, asSoundFile,bRemoveWhenOver);
		if(pSound)
		{
			if(abSaveSound==false)
			{
				pEntity->GetAttachEntity()->AddChild(pSound);
			}
			else
			{
				pSound->SetPosition(pEntity->GetAttachEntity()->GetWorldPosition());
			}
			
			pSound->SetIsSaved(abSaveSound);
			if(afFadeTime >0) pSound->FadeIn(fFadeSpeed);
		}
	}
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::FadeInSound(string& asSoundName, float afFadeTime, bool abPlayStart)
{
	cLuxMap *pMap = gpBase->mpMapHandler->GetCurrentMap();
	if(pMap==NULL) return;

	float fFadeSpeed = afFadeTime ==0 ? 0 : 1.0f/afFadeTime;
	
	cSoundEntity *pSound = pMap->GetWorld()->GetSoundEntity(asSoundName);
	if(pSound)
	{
		if(fFadeSpeed <=0)	pSound->Play(abPlayStart);
		else				pSound->FadeIn(fFadeSpeed);
	}
	else
	{
		Error("Could not find sound entity '%s'\n", asSoundName.c_str());
	}
}

//-----------------------------------------------------------------------


void __stdcall cLuxScriptHandler::StopSound(string& asSoundName, float afFadeTime)
{
	cLuxMap *pMap = gpBase->mpMapHandler->GetCurrentMap();
	if(pMap==NULL) return;

	float fFadeSpeed = afFadeTime ==0 ? 0 : 1.0f/afFadeTime;
	bool bFound = false;

	cSoundEntityIterator it = pMap->GetWorld()->GetSoundEntityIterator();
    while(it.HasNext())
	{
		cSoundEntity *pSound = it.Next();
        if(pSound->GetName() == asSoundName)
		{
			if(fFadeSpeed <=0)	pSound->Stop(true);
			else				pSound->FadeOut(fFadeSpeed);

			bFound = true;
		}
	}
	if(bFound==false) Error("Could not find sound entity '%s'\n", asSoundName.c_str());
}


//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::SetLightPos(string& asLightName, float afX, float afY, float afZ)
{
	cLuxMap* pMap = gpBase->mpMapHandler->GetCurrentMap();
	if (pMap == NULL) return;

	cWorld* pWorld = pMap->GetWorld();
	cVector3f vPos(afX, afY, afZ);

	/* Wildcard */
	if (cString::CountCharsInString(asLightName, "*") > 0)
	{
		cLightListIterator it = pWorld->GetLightIterator();
		while (it.HasNext())
		{
			iLight* pLight = it.Next();

			if (GetWildcardMatch(pLight->GetName(), asLightName))
			{
				if (pLight->IsStatic())
				{
					pWorld->SetRenderableStatic(pLight, false);
				}

				pLight->SetWorldPosition(vPos);
			}
		}
		return;
	}

	/* Exact string */
	iLight* pLight = pWorld->GetLight(asLightName);
	if (pLight == NULL)
	{
		Error("Could not find light '%s'\n", asLightName.c_str());
		return;
	}

	if (pLight->IsStatic())
	{
		pWorld->SetRenderableStatic(pLight, false);
	}

	pLight->SetWorldPosition(vPos);
}

//-----------------------------------------------------------------------

static cVector3f GetLightPos(string& asLightName)
{
	cLuxMap* pMap = gpBase->mpMapHandler->GetCurrentMap();
	if (pMap == NULL) return cVector3f(0);

	iLight* pLight = pMap->GetWorld()->GetLight(asLightName);
	if (pLight == NULL)
	{
		Error("Could not find light '%s'\n", asLightName.c_str());
		return cVector3f(0);
	}

	return pLight->GetWorldPosition();
}

float __stdcall cLuxScriptHandler::GetLightPosX(string& asLightName)
{
	return GetLightPos(asLightName).x;
}
float __stdcall cLuxScriptHandler::GetLightPosY(string& asLightName)
{
	return GetLightPos(asLightName).y;
}
float __stdcall cLuxScriptHandler::GetLightPosZ(string& asLightName)
{
	return GetLightPos(asLightName).z;
}

//-----------------------------------------------------------------------

bool __stdcall cLuxScriptHandler::GetLightVisible(string& asLightName)
{
	cLuxMap* pMap = gpBase->mpMapHandler->GetCurrentMap();
	if (pMap == NULL) return false;

	iLight* pLight = pMap->GetWorld()->GetLight(asLightName);
	if (pLight == NULL)
	{
		Error("Could not find light '%s'\n", asLightName.c_str());
		return false;
	}

	

	return pLight->IsVisible();
}
void __stdcall cLuxScriptHandler::SetLightVisible(string& asLightName, bool abVisible)
{
	cLuxMap* pMap = gpBase->mpMapHandler->GetCurrentMap();
	if (pMap == NULL) return;

	/* Wildcard
		*/
	if (cString::CountCharsInString(asLightName, "*") > 0)
	{
		cLightListIterator it = pMap->GetWorld()->GetLightIterator();
		while (it.HasNext())
		{
			iLight* pLight = it.Next();
			if (GetWildcardMatch(pLight->GetName(), asLightName))
				pLight->SetVisible(abVisible);
		}
		return;
	}

	/* Exact string
		*/
	iLight* pLight = pMap->GetWorld()->GetLight(asLightName);
	if (pLight == NULL)
	{
		Error("Could not find light '%s'\n", asLightName.c_str());
		return;
	}

	pLight->SetVisible(abVisible);
}

//-----------------------------------------------------------------------

string& __stdcall cLuxScriptHandler::GetLightColorHex(string& asLightName)
{
	cLuxMap* pMap = gpBase->mpMapHandler->GetCurrentMap();
	if (pMap == NULL) return gsScriptNull;

	iLight* pLight = pMap->GetWorld()->GetLight(asLightName);
	if (pLight == NULL)
	{
		Error("Could not find light '%s'\n", asLightName.c_str());
		return gsScriptNull;
	}
	gsHexCol = cColor::ToHex(pLight->GetDiffuseColor());
	return gsHexCol;
}

//-----------------------------------------------------------------------

float __stdcall cLuxScriptHandler::GetLightColorR(string& asLightName)
{
	cLuxMap* pMap = gpBase->mpMapHandler->GetCurrentMap();
	if (pMap == NULL) return false;

	iLight* pLight = pMap->GetWorld()->GetLight(asLightName);
	if (pLight == NULL)
	{
		Error("Could not find light '%s'\n", asLightName.c_str());
		return false;
	}

	return pLight->GetDiffuseColor().r;
}
float __stdcall cLuxScriptHandler::GetLightColorG(string& asLightName)
{
	cLuxMap* pMap = gpBase->mpMapHandler->GetCurrentMap();
	if (pMap == NULL) return false;

	iLight* pLight = pMap->GetWorld()->GetLight(asLightName);
	if (pLight == NULL)
	{
		Error("Could not find light '%s'\n", asLightName.c_str());
		return false;
	}

	return pLight->GetDiffuseColor().g;
}
float __stdcall cLuxScriptHandler::GetLightColorB(string& asLightName)
{
	cLuxMap* pMap = gpBase->mpMapHandler->GetCurrentMap();
	if (pMap == NULL) return false;

	iLight* pLight = pMap->GetWorld()->GetLight(asLightName);
	if (pLight == NULL)
	{
		Error("Could not find light '%s'\n", asLightName.c_str());
		return false;
	}

	return pLight->GetDiffuseColor().b;
}
float __stdcall cLuxScriptHandler::GetLightColorA(string& asLightName)
{
	cLuxMap* pMap = gpBase->mpMapHandler->GetCurrentMap();
	if (pMap == NULL) return false;

	iLight* pLight = pMap->GetWorld()->GetLight(asLightName);
	if (pLight == NULL)
	{
		Error("Could not find light '%s'\n", asLightName.c_str());
		return false;
	}

	return pLight->GetDiffuseColor().a;
}
float __stdcall cLuxScriptHandler::GetLightRadius(string& asLightName)
{
	cLuxMap* pMap = gpBase->mpMapHandler->GetCurrentMap();
	if (pMap == NULL) return false;

	iLight* pLight = pMap->GetWorld()->GetLight(asLightName);
	if (pLight == NULL)
	{
		Error("Could not find light '%s'\n", asLightName.c_str());
		return false;
	}

	return pLight->GetRadius();
}

//-----------------------------------------------------------------------

static bool GetLightHSBHelper(string& asLightName, cVector3f& avHSB)
{
	cLuxMap* pMap = gpBase->mpMapHandler->GetCurrentMap();
	if (!pMap) return false;

	iLight* pLight = pMap->GetWorld()->GetLight(asLightName);
	if (!pLight)
	{
		Error("Could not find light '%s'\n", asLightName.c_str());
		return false;
	}

	avHSB = cMath::RGBToHSB(pLight->GetDiffuseColor());
	return true;
}

float __stdcall cLuxScriptHandler::GetLightHue(string& asLightName)
{
	cVector3f vHSB;
	if (!GetLightHSBHelper(asLightName, vHSB)) return -1.0f;
	return vHSB.x;
}
float __stdcall cLuxScriptHandler::GetLightSaturation(string& asLightName)
{
	cVector3f vHSB;
	if (!GetLightHSBHelper(asLightName, vHSB))	return -1.0f;
	return vHSB.y;
}
float __stdcall cLuxScriptHandler::GetLightBrightness(string& asLightName)
{
	cVector3f vHSB;
	if (!GetLightHSBHelper(asLightName, vHSB)) return -1.0f;
	return vHSB.z;
}

//-----------------------------------------------------------------------

static void FadeLightToHelper(string& asLightName, float afR, float afG, float afB, float afA, float afRadius, float afTime)
{
	cLuxMap* pMap = gpBase->mpMapHandler->GetCurrentMap();
	if (!pMap) return;

	std::vector<iLight*> vAffectedLights;

	/* Wildcard
		*/
	if (cString::CountCharsInString(asLightName, "*") > 0)
	{
		cLightListIterator it = pMap->GetWorld()->GetLightIterator();
		while (it.HasNext())
		{
			iLight* pLight = it.Next();
			if (GetWildcardMatch(pLight->GetName(), asLightName))
				vAffectedLights.push_back(pLight);
		}
		if (vAffectedLights.empty())
		{
			Error("Could not find lights matching '%s'\n", asLightName.c_str());
			return;
		}
	}
	/* Exact string
		*/
	else
	{
		iLight* pLight = pMap->GetWorld()->GetLight(asLightName);
		if (!pLight)
		{
			Error("Could not find light '%s'\n", asLightName.c_str());
			return;
		}
		vAffectedLights.push_back(pLight);
	}


	for (iLight* pLight : vAffectedLights)
	{
		pLight->SetFlickerActive(false);

		const cColor& cCurrentColor = pLight->GetDiffuseColor();
		cColor newColor(
			afR >= 0 ? afR : cCurrentColor.r,
			afG >= 0 ? afG : cCurrentColor.g,
			afB >= 0 ? afB : cCurrentColor.b,
			afA >= 0 ? afA : cCurrentColor.a);

		float fNewRadius = afRadius >= 0 ? afRadius : pLight->GetRadius();

		pLight->SetVisible(true);
		pLight->FadeTo(newColor, fNewRadius, afTime);
	}
}

void __stdcall cLuxScriptHandler::FadeLightTo(string& asLightName, float afR, float afG, float afB, float afA, float afRadius, float afTime)
{
	FadeLightToHelper(asLightName, afR, afG, afB, afA, afRadius, afTime);
}

void __stdcall cLuxScriptHandler::FadeLightToHex(string& asLightName, string& asHexColor, float afRadius, float afTime)
{
	cColor cC = cColor::FromHex(asHexColor);
	FadeLightToHelper(asLightName, cC.r, cC.g, cC.b, cC.a, afRadius, afTime);
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::FadeLightToHSB(string& asLightName, float afHue, float afSaturation, float afBrightness, float afRadius, float afTime)
{
	cLuxMap* pMap = gpBase->mpMapHandler->GetCurrentMap();
	if (!pMap) return;

	std::vector<iLight*> vAffectedLights;

	if (cString::CountCharsInString(asLightName, "*") > 0)
	{
		cLightListIterator it = pMap->GetWorld()->GetLightIterator();

		while (it.HasNext())
		{
			iLight* pLight = it.Next();

			if (GetWildcardMatch(pLight->GetName(), asLightName))
				vAffectedLights.push_back(pLight);
		}

		if (vAffectedLights.empty())
		{
			Error("Could not find lights matching '%s'\n", asLightName.c_str());
			return;
		}
	}
	else
	{
		iLight* pLight = pMap->GetWorld()->GetLight(asLightName);

		if (!pLight)
		{
			Error("Could not find light '%s'\n", asLightName.c_str());
			return;
		}

		vAffectedLights.push_back(pLight);
	}

	for (iLight* pLight : vAffectedLights)
	{
		pLight->SetFlickerActive(false);

		const cColor& cCurrentColor = pLight->GetDiffuseColor();

		cVector3f vHSB = cMath::RGBToHSB(cCurrentColor);

		if (afHue >= 0.0f)
			vHSB.x = WrapHue(afHue);

		if (afSaturation >= 0.0f)
			vHSB.y = cMath::Clamp(afSaturation, 0.0f, 1.0f);

		if (afBrightness >= 0.0f)
			vHSB.z = afBrightness;

		cColor cNewColor = cMath::HSBToRGB(vHSB);
		cNewColor.a = cCurrentColor.a;

		float fNewRadius = afRadius >= 0.0f ? afRadius : pLight->GetRadius();

		pLight->SetVisible(true);
		pLight->FadeTo(cNewColor, fNewRadius, afTime);
	}
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::SetLightFlickerActive(string& asLightName, bool abActive)
{
	cLuxMap *pMap = gpBase->mpMapHandler->GetCurrentMap();
	if(pMap==NULL) return;

	iLight *pLight = pMap->GetWorld()->GetLight(asLightName);
	if(pLight==NULL)
	{
		Error("Could not find light '%s'\n", asLightName.c_str());
		return;
	}

	pLight->SetFlickerActive(abActive);
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::SetLightGobo(string& asLightName, string& asTexture)
{
	cLuxMap* pMap = gpBase->mpMapHandler->GetCurrentMap();
	if (pMap == NULL) return;

	iLight* pLight = pMap->GetWorld()->GetLight(asLightName);
	if (pLight == NULL)
	{
		Error("Could not find light '%s'\n", asLightName.c_str());
		return;
	}
	
	iTexture* pGobo = gpBase->mpEngine->GetResources()->GetTextureManager()->Create2D(asTexture, true);
	if (pGobo == NULL)
	{
		Error("Could not create gobo texture '%s' for '%s'\n", asTexture.c_str(), asLightName.c_str());
		return;
	}

	pLight->SetGoboTexture(pGobo);
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::PlayMusic(string& asMusicFile, bool abLoop, float afVolume, float afFadeTime, int alPrio, bool abResume)
{
	gpBase->mpMusicHandler->Play(asMusicFile, abLoop, afVolume, afFadeTime,alPrio,abResume, false);
}

void __stdcall cLuxScriptHandler::StopMusic(float afFadeTime, int alPrio)
{
	gpBase->mpMusicHandler->Stop(afFadeTime, alPrio);
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::FadeGlobalSoundVolume(float afDestVolume, float afTime)
{
	bool abDestroy = afDestVolume==1;
	cSoundHandler *pSoundHandler = gpBase->mpEngine->GetSound()->GetSoundHandler();

	cMultipleSettingsHandler* pHandler = pSoundHandler->GetGlobalVolumeSettingsHandler();
	cMultipleSettingsHandler::cGSEntry* pEntry = pHandler->GetEntry(eLuxGlobalVolumeType_Script, true);

	float fSpeed = 1000.0f;
	if(afTime > 0) fSpeed = fabs(afDestVolume-pEntry->GetVal()) / afTime;

	pSoundHandler->FadeGlobalVolume(afDestVolume, fSpeed, eSoundEntryType_World, eLuxGlobalVolumeType_Script, abDestroy);
}

void __stdcall cLuxScriptHandler::FadeGlobalSoundSpeed(float afDestSpeed, float afTime)
{
	bool abDestroy = afDestSpeed==1;
	cSoundHandler *pSoundHandler = gpBase->mpEngine->GetSound()->GetSoundHandler();

	cMultipleSettingsHandler* pHandler = pSoundHandler->GetGlobalSpeedSettingsHandler();
	cMultipleSettingsHandler::cGSEntry* pEntry = pHandler->GetEntry(eLuxGlobalVolumeType_Script, true);

	float fSpeed = 1000.0f;
	if(afTime > 0) fSpeed = fabs(afDestSpeed-pEntry->GetVal()) / afTime;
	pSoundHandler->FadeGlobalSpeed(afDestSpeed, fSpeed, eSoundEntryType_World, eLuxGlobalVolumeType_Script, abDestroy);
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::SetEntityActive(string& asName, bool abActive)
{
	BEGIN_SET_PROPERTY(eLuxEntityType_LastEnum,-1)

		pEntity->SetActive(abActive);

	END_SET_PROPERTY
}
bool __stdcall cLuxScriptHandler::GetEntityActive(string& asName)
{
	tLuxEntityList lstEntities;
	if (GetEntities(asName, lstEntities, eLuxEntityType_LastEnum, -1) == false)
		return false;

	for (tLuxEntityListIt it = lstEntities.begin(); it != lstEntities.end(); ++it)
	{
		iLuxEntity* pEntity = *it;
		return pEntity->IsActive();
	}

	return false;
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::SetEntityVisible(string& asName, bool abVisible)
{
	BEGIN_SET_PROPERTY(eLuxEntityType_LastEnum,-1)
		if (pEntity->GetMeshEntity() == NULL) continue;

		pEntity->GetMeshEntity()->SetVisible(abVisible);

	END_SET_PROPERTY
}
bool __stdcall cLuxScriptHandler::GetEntityVisible(string& asName)
{
	tLuxEntityList lstEntities;
	if (GetEntities(asName, lstEntities, eLuxEntityType_LastEnum, -1) == false)
		return false;

	for (tLuxEntityListIt it = lstEntities.begin(); it != lstEntities.end(); ++it)
	{
		iLuxEntity* pEntity = *it;
		if (pEntity->GetMeshEntity() == NULL) continue;

		return pEntity->GetMeshEntity()->IsVisible();
	}

	return false;
}

//-----------------------------------------------------------------------

bool __stdcall cLuxScriptHandler::GetEntityExists(string& asName)
{
	return gpBase->mpMapHandler->GetCurrentMap()->GetEntityByName(asName)!=NULL;
}

//-----------------------------------------------------------------------

int __stdcall cLuxScriptHandler::GetEntityCount(string& asFile, bool abCheckActive)
{
	return gpBase->mpMapHandler->GetCurrentMap()->GetEntityCountFromFile(asFile, abCheckActive);
}

//-----------------------------------------------------------------------

bool __stdcall cLuxScriptHandler::GetEntitySeenByPlayer(string& asName)
{
	iLuxEntity* pEntity = GetEntity(asName, eLuxEntityType_LastEnum, -1);

	if (pEntity == NULL) return false;

	if (pEntity->GetEntityType() == eLuxEntityType_Enemy)
	{
		iLuxEnemy* pEnemy = ToEnemy(pEntity);
		return pEnemy->GetIsVisibleByPlayer();
	}
	else
	{
		return gpBase->mpPlayer->CanSeeEntity(pEntity);
	}
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::SetEntityPos(string& asName, float afX, float afY, float afZ)
{
	BEGIN_SET_PROPERTY(eLuxEntityType_LastEnum,-1)
		
		if (pEntity->GetEntityType() == eLuxEntityType_Enemy)
		{
			iLuxEnemy *pEnemy = ToEnemy(pEntity);
			pEnemy->GetCharacterBody()->SetFeetPosition(cVector3f(afX, afY, afZ));
		}
		else
		{
			if(pEntity->GetBodyNum() == 0) continue;
		
			pEntity->GetBody(0)->SetWorldPosition(cVector3f(afX, afY, afZ));
		}

	END_SET_PROPERTY
}

void __stdcall cLuxScriptHandler::SetEntityRot(string& asName, float afX, float afY, float afZ)
{
	BEGIN_SET_PROPERTY(eLuxEntityType_LastEnum, -1)

		if (pEntity->GetEntityType() == eLuxEntityType_Enemy)
		{
			ToEnemy(pEntity)->GetCharacterBody()->SetYaw(cMath::ToRad(afY));
		}
		else
		{
			if (pEntity->GetBodyNum() == 0) continue;

			iPhysicsBody* pBody = NULL;

			// Joint parent
			for (int i = 0; i < pEntity->GetBodyNum() && pBody == NULL; ++i)
			{
				iPhysicsBody* pTestBody = pEntity->GetBody(i);

				for (int j = 0; j < pTestBody->GetJointNum(); ++j)
				{
					iPhysicsJoint* pJoint = pTestBody->GetJoint(j);

					if (pJoint->GetType() == ePhysicsJointType_Hinge)
					{
						iPhysicsBody* pParent = pJoint->GetParentBody();

						if (pParent)
						{
							pBody = pParent;
							break;
						}
					}
				}
			}

			// Static body
			if (pBody == NULL)
			{
				for (int i = 0; i < pEntity->GetBodyNum(); ++i)
				{
					iPhysicsBody* pTestBody = pEntity->GetBody(i);

					if (pTestBody->GetMass() == 0.0f)
					{
						pBody = pTestBody;
						break;
					}
				}
			}

			// First body
			if (pBody == NULL) pBody = pEntity->GetBody(0);
			
			cMatrixf mtx = cMath::MatrixRotate( cVector3f(cMath::ToRad(afX), cMath::ToRad(afY), cMath::ToRad(afZ)), eEulerRotationOrder_XYZ);
			mtx.SetTranslation(pBody->GetWorldMatrix().GetTranslation());
			pBody->SetMatrix(mtx);
		}

	END_SET_PROPERTY
}

//-----------------------------------------------------------------------

float __stdcall cLuxScriptHandler::GetEntityPosX(string& asName)
{
	iLuxEntity* pEntity = GetEntity(asName, eLuxEntityType_LastEnum, -1);
	if (pEntity==NULL) return 0;

	if (pEntity->GetEntityType() == eLuxEntityType_Enemy)
	{
		iLuxEnemy *pEnemy = ToEnemy(pEntity);
		return pEnemy->GetCharacterBody()->GetFeetPosition().x;
	}
	else
	{
		if (pEntity->GetBodyNum() == 0)
		{
			Error("Could not get position of entity '%s' because it has no physics body!\n", asName.c_str());
			return 0;
		}
		return pEntity->GetBody(0)->GetWorldPosition().x;
	}
}

float __stdcall cLuxScriptHandler::GetEntityRotX(string& asName)
{
	iLuxEntity* pEntity = GetEntity(asName, eLuxEntityType_LastEnum, -1);
	if (pEntity == NULL) return 0;

	if (pEntity->GetEntityType() == eLuxEntityType_Enemy)
	{
		Error("'%s' does not support rotation on X axis!\n", asName.c_str());
		return 0;
	}
	else
	{
		if (pEntity->GetBodyNum() == 0)
		{
			Error("Could not get rotation of entity '%s' because it has no physics body!\n", asName.c_str());
			return 0;
		}
		return cMath::ToDeg(cMath::MatrixToEulerAngles(pEntity->GetBody(0)->GetWorldMatrix(), eEulerRotationOrder_XYZ).x);
	}
}

//-----------------------------------------------------------------------

float __stdcall cLuxScriptHandler::GetEntityPosY(string& asName)
{
	iLuxEntity* pEntity = GetEntity(asName, eLuxEntityType_LastEnum, -1);
	if (pEntity==NULL) return 0;

	if (pEntity->GetEntityType() == eLuxEntityType_Enemy)
	{
		iLuxEnemy *pEnemy = ToEnemy(pEntity);
		return pEnemy->GetCharacterBody()->GetFeetPosition().y;
	}
	else
	{
		if (pEntity->GetBodyNum() == 0)
		{
			Error("Could not get position of entity '%s' because it has no physics body!\n", asName.c_str());
			return 0;
		}
		return pEntity->GetBody(0)->GetWorldPosition().y;
	}
}

float __stdcall cLuxScriptHandler::GetEntityRotY(string& asName)
{
	iLuxEntity* pEntity = GetEntity(asName, eLuxEntityType_LastEnum, -1);
	if (pEntity == NULL) return 0;

	if (pEntity->GetEntityType() == eLuxEntityType_Enemy)
	{
		return cMath::ToDeg(ToEnemy(pEntity)->GetCharacterBody()->GetYaw());
	}
	else
	{
		if (pEntity->GetBodyNum() == 0)
		{
			Error("Could not get rotation of entity '%s' because it has no physics body!\n", asName.c_str());
			return 0;
		}
		return cMath::ToDeg(cMath::MatrixToEulerAngles(pEntity->GetBody(0)->GetWorldMatrix(), eEulerRotationOrder_XYZ).y);
	}
}

//-----------------------------------------------------------------------

float __stdcall cLuxScriptHandler::GetEntityPosZ(string& asName)
{
	iLuxEntity* pEntity = GetEntity(asName, eLuxEntityType_LastEnum, -1);
	if (pEntity==NULL) return 0;

	if (pEntity->GetEntityType() == eLuxEntityType_Enemy)
	{
		iLuxEnemy *pEnemy = ToEnemy(pEntity);
		return pEnemy->GetCharacterBody()->GetFeetPosition().z;
	}
	else
	{
		if (pEntity->GetBodyNum() == 0)
		{
			Error("Could not get position of entity '%s' because it has no physics body!\n", asName.c_str());
			return 0;
		}
		return pEntity->GetBody(0)->GetWorldPosition().z;
	}
}

float __stdcall cLuxScriptHandler::GetEntityRotZ(string& asName)
{
	iLuxEntity* pEntity = GetEntity(asName, eLuxEntityType_LastEnum, -1);
	if (pEntity == NULL) return 0;

	if (pEntity->GetEntityType() == eLuxEntityType_Enemy)
	{
		Error("'%s' does not support rotation on Z axis!\n", asName.c_str());
		return 0;
	}
	else
	{
		if (pEntity->GetBodyNum() == 0)
		{
			Error("Could not get rotation of entity '%s' because it has no physics body!\n", asName.c_str());
			return 0;
		}
		return cMath::ToDeg(cMath::MatrixToEulerAngles(pEntity->GetBody(0)->GetWorldMatrix(),eEulerRotationOrder_XYZ).z);
	}
}

//-----------------------------------------------------------------------

static eLuxFocusCrosshair StringToCrossHair(const tString &asCrossHair)
{
	tString sLowCross = cString::ToLowerCase(asCrossHair);
	
	if(sLowCross=="default")	return eLuxFocusCrosshair_Default;
	if(sLowCross=="grab")		return eLuxFocusCrosshair_Grab;
	if(sLowCross=="push")		return eLuxFocusCrosshair_Push;
	if(sLowCross=="ignite")		return eLuxFocusCrosshair_Ignite;
	if(sLowCross=="pick")		return eLuxFocusCrosshair_Pick;
	if(sLowCross=="leveldoor")	return eLuxFocusCrosshair_LevelDoor;
	if(sLowCross=="ladder")		return eLuxFocusCrosshair_Ladder;

    Error("CrossHair type '%s' does not exist!\n", asCrossHair.c_str());
	return eLuxFocusCrosshair_Default;
}

void __stdcall cLuxScriptHandler::SetEntityCustomFocusCrossHair(string& asName, string &asCrossHair)
{
	BEGIN_SET_PROPERTY(eLuxEntityType_LastEnum,-1)

		pEntity->SetCustomFocusCrossHair(StringToCrossHair(asCrossHair));

	END_SET_PROPERTY
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::CreateEntityAtArea(string& asEntityName, string& asEntityFile, string& asAreaName, bool abFullGameSave)
{
	cLuxMap *pMap = gpBase->mpMapHandler->GetCurrentMap();

	iLuxArea *pArea = ToArea(GetEntity(asAreaName,eLuxEntityType_Area, -1));
	if(pArea == NULL) return;

	pMap->ResetLatestEntity();
	pMap->CreateEntity(asEntityName, asEntityFile, pArea->GetBody()->GetWorldMatrix(),1);

	iLuxEntity *pEntity = pMap->GetLatestEntity();
	if(pEntity && pEntity->GetName() == asEntityName)
	{
		pEntity->SetFullGameSave(abFullGameSave);	
	}
	else
	{
		Error("Could not create entity '%s' from file '%s'!\n", asEntityName.c_str(), asEntityFile.c_str());
	}
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::ReplaceEntity(string& asName, string& asBodyName, string& asNewEntityName, string& asNewEntityFile, bool abFullGameSave)
{
	cLuxMap *pMap = gpBase->mpMapHandler->GetCurrentMap();

	iLuxEntity *pEntity = GetEntity(asName,eLuxEntityType_LastEnum, -1);
	if(pEntity == NULL) return;

	iPhysicsBody *pBody = GetBodyInEntity(pEntity, asBodyName);
	if(pBody == NULL) return;

	cMatrixf mtxTransform = pBody->GetWorldMatrix();

	pMap->DestroyEntity(pEntity);

	pMap->ResetLatestEntity();
	pMap->CreateEntity(asNewEntityName, asNewEntityFile, mtxTransform,1);

	iLuxEntity *pNewEntity = pMap->GetLatestEntity();
	if(pNewEntity && pNewEntity->GetName() == asNewEntityName)
	{
		pNewEntity->SetFullGameSave(abFullGameSave);	
	}
	else
	{
		Error("Could not create entity '%s' from file '%s'!\n", asNewEntityName.c_str(), asNewEntityFile.c_str());
	}
}

void __stdcall cLuxScriptHandler::PlaceEntityAtEntity(string& asName, string& asTargetEntity, string& asTargetBodyName, bool abUseRotation)
{
	cLuxMap *pMap = gpBase->mpMapHandler->GetCurrentMap();

	iLuxEntity *pEntity = GetEntity(asName,eLuxEntityType_LastEnum, -1);
	if(pEntity == NULL) return;
	if(pEntity->GetBodyNum() == 0)
	{
		Error("Entity '%s' has no body that can be placed at '%s'!\n", asName.c_str(), asTargetEntity.c_str());
		return;
	}

	iPhysicsBody *pBody = GetBodyInEntity(pEntity, "");
	if(pBody == NULL) return;

	iLuxEntity *pTargetEntity = GetEntity(asTargetEntity,eLuxEntityType_LastEnum, -1);
	if(pEntity == NULL) return;

	iPhysicsBody *pTargetBody = GetBodyInEntity(pTargetEntity, asTargetBodyName);
	if(pTargetBody == NULL) return;

	cMatrixf mtxTransform;
	if (abUseRotation)
	{
		mtxTransform = pTargetBody->GetWorldMatrix();
	}
	else
	{
		mtxTransform = pBody->GetWorldMatrix();
		mtxTransform.SetTranslation(pTargetBody->GetWorldPosition());
	}

	pBody->SetWorldMatrix(mtxTransform);
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::PlaceEntityAtEntityRelative(string& asName, string& asRelativeEntity, string& asRelativeBodyName, string& asTargetEntity, string& asTargetBodyName, bool abUseRotation)
{
	// Entity to move
	iLuxEntity* pEntity = GetEntity(asName, eLuxEntityType_LastEnum, -1);

	if (pEntity == NULL) return;

	if (pEntity->GetBodyNum() == 0)
	{
		Error("Entity '%s' has no body!\n", asName.c_str());
		return;
	}

	iPhysicsBody* pBody = GetBodyInEntity(pEntity, "");

	if (pBody == NULL) return;

	// Entity relative to
	iLuxEntity* pRelativeEntity = GetEntity(asRelativeEntity, eLuxEntityType_LastEnum, -1);

	if (pRelativeEntity == NULL) return;

	iPhysicsBody* pRelativeBody = GetBodyInEntity(pRelativeEntity, asRelativeBodyName);

	if (pRelativeBody == NULL) return;

	// Entity to move to
	iLuxEntity* pTargetEntity = GetEntity(asTargetEntity, eLuxEntityType_LastEnum, -1);

	if (pTargetEntity == NULL) return;

	iPhysicsBody* pTargetBody = GetBodyInEntity(pTargetEntity, asTargetBodyName);

	if (pTargetBody == NULL) return;

	const cMatrixf mtxOriginal = pBody->GetWorldMatrix();

	// Get and apply local transform
	const cMatrixf mtxRelative = cMath::MatrixMul(cMath::MatrixInverse(pRelativeBody->GetWorldMatrix()), mtxOriginal);

	cMatrixf mtxNewWorld = cMath::MatrixMul(pTargetBody->GetWorldMatrix(), mtxRelative);

	if (abUseRotation == false)
	{
		const cVector3f vNewPosition = mtxNewWorld.GetTranslation();

		mtxNewWorld = mtxOriginal;
		mtxNewWorld.SetTranslation(vNewPosition);
	}

	pBody->SetWorldMatrix(mtxNewWorld);
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::SetEntityPlayerLookAtCallback(string& asName, string& asCallback, bool abRemoveWhenLookedAt)
{
	BEGIN_SET_PROPERTY(eLuxEntityType_LastEnum,-1)

		pEntity->SetPlayerLookAtCallback(asCallback, abRemoveWhenLookedAt);

	END_SET_PROPERTY
}

void __stdcall cLuxScriptHandler::RemoveEntityPlayerLookAtCallback(string& asName)
{
	BEGIN_SET_PROPERTY(eLuxEntityType_LastEnum, -1)
		pEntity->RemovePlayerLookAtCallback();
	END_SET_PROPERTY
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::SetEntityPlayerInteractCallback(string& asName, string& asCallback, bool abRemoveOnInteraction)
{
	BEGIN_SET_PROPERTY(eLuxEntityType_LastEnum,-1)
		pEntity->SetPlayerInteractCallback(asCallback, abRemoveOnInteraction);
	END_SET_PROPERTY
}
void __stdcall cLuxScriptHandler::AddEntityPlayerInteractCallback(string& asName, string& asCallback, bool abRemoveOnInteraction)
{
	BEGIN_SET_PROPERTY(eLuxEntityType_LastEnum, -1)
		pEntity->AddPlayerInteractCallback(asCallback, abRemoveOnInteraction);
	END_SET_PROPERTY
}
void __stdcall cLuxScriptHandler::RemoveEntityPlayerInteractCallbacks(string& asName)
{
	BEGIN_SET_PROPERTY(eLuxEntityType_LastEnum, -1)
		pEntity->RemovePlayerInteractCallbacks();
	END_SET_PROPERTY
}
//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::SetEntityCallbackFunc(string& asName, string& asCallback)
{
	BEGIN_SET_PROPERTY(eLuxEntityType_LastEnum,-1)

		pEntity->SetCallbackFunc(asCallback);

	END_SET_PROPERTY
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::SetEntityConnectionStateChangeCallback(string& asName, string& asCallback)
{
	BEGIN_SET_PROPERTY(eLuxEntityType_LastEnum,-1)

		pEntity->SetConnectionStateChangeCallback(asCallback);

	END_SET_PROPERTY
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::SetEntityInteractionDisabled(string& asName, bool abDisabled)
{
	BEGIN_SET_PROPERTY(eLuxEntityType_Prop,-1)

		iLuxProp *pProp = ToProp(pEntity);
		pProp->SetInteractionDisabled(abDisabled);
	
	END_SET_PROPERTY
}

//-----------------------------------------------------------------------

bool __stdcall cLuxScriptHandler::GetEntitiesCollide(string& asEntityA, string& asEntityB)
{
	const bool bEntityAIsPlayer = (asEntityA == "Player");
	const bool bEntityBIsPlayer = (asEntityB == "Player");

	if (bEntityAIsPlayer && bEntityBIsPlayer)
		return false;

	cLuxMap* pMap = gpBase->mpMapHandler->GetCurrentMap();
	if (pMap == NULL)
	{
		Error("GetEntitiesCollide(...) failed! No map was set!\n");
		return false;
	}
	
	if (bEntityAIsPlayer || bEntityBIsPlayer)
	{
		const string& sEntityName = bEntityAIsPlayer ? asEntityB : asEntityA;

		tLuxEntityList lstEntities;

		if (GetEntities(sEntityName, lstEntities, eLuxEntityType_LastEnum, -1) == false)
		{
			return false;
		}

		for (tLuxEntityListIt it = lstEntities.begin(); it != lstEntities.end(); ++it)
		{
			iLuxEntity* pEntity = *it;

			if (gpBase->mpPlayer->CheckEntityCollision(pEntity, pMap))
				return true;
		}

		return false;
	}
	
	tLuxEntityList lstEntitiesA;
	tLuxEntityList lstEntitiesB;

	if (GetEntities(asEntityA, lstEntitiesA, eLuxEntityType_LastEnum, -1) == false)
	{
		return false;
	}

	if (GetEntities(asEntityB, lstEntitiesB, eLuxEntityType_LastEnum, -1) == false)
	{
		return false;
	}

	for (tLuxEntityListIt itA = lstEntitiesA.begin(); itA != lstEntitiesA.end(); ++itA)
	{
		iLuxEntity* pEntityA = *itA;

		for (tLuxEntityListIt itB = lstEntitiesB.begin(); itB != lstEntitiesB.end(); ++itB)
		{
			iLuxEntity* pEntityB = *itB;

			if (pEntityA == pEntityB)
				continue;

			if (pEntityA->CheckEntityCollision(pEntityB, pMap))
				return true;
		}
	}

	return false;
}

string gsCollidingProp="";
string& cLuxScriptHandler::GetPropNameCollidingWithEntity(string& asName)
{
	cLuxMap* pMap = gpBase->mpMapHandler->GetCurrentMap();
	if (pMap == NULL)
	{
		Error("GetPropNameCollidingWithEntity(...) failed! No map was set!\n");
		return gsScriptNull;
	}

	iLuxEntity* pEntity = GetEntity(asName, eLuxEntityType_LastEnum,-1);

	if (pEntity == NULL)
		return gsScriptNull;

	cLuxEntityIterator it = pMap->GetEntityIterator();

	while (it.HasNext())
	{
		iLuxEntity* pProp = it.Next();

		if (pProp == NULL || pProp == pEntity)
			continue;

		if (!LuxIsCorrectType(pProp, eLuxEntityType_Prop, -1))
			continue;

		if (pEntity->CheckEntityCollision(pProp, pMap))
		{
			gsCollidingProp = pProp->GetName();
			return gsCollidingProp;
		}
	}

	return gsScriptNull;
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::SetPropEffectActive(string& asName, bool abActive, bool abFadeAndPlaySounds)
{
	BEGIN_SET_PROPERTY(eLuxEntityType_Prop,-1)

		iLuxProp *pProp = ToProp(pEntity);
		pProp->SetEffectsActive(abActive, abFadeAndPlaySounds);
	
	END_SET_PROPERTY
}

//-----------------------------------------------------------------------


void __stdcall cLuxScriptHandler::SetPropActiveAndFade(string& asName, bool abActive, float afFadeTime)
{
	BEGIN_SET_PROPERTY(eLuxEntityType_Prop,-1)

		iLuxProp *pProp = ToProp(pEntity);
		pProp->SetActive(abActive);
		if(abActive)
		{
			pProp->FadeInMeshEntity(afFadeTime);
		}
		else if(pProp->GetMeshEntity())
		{
			gpBase->mpMapHandler->GetCurrentMap()->AddDissolveEntity(pProp->GetMeshEntity(), afFadeTime);
		}
			

	END_SET_PROPERTY
}

void __stdcall cLuxScriptHandler::SetPropStaticPhysics(string& asName, bool abX)
{
	BEGIN_SET_PROPERTY(eLuxEntityType_Prop,-1)

		iLuxProp *pProp = ToProp(pEntity);
		pProp->SetStaticPhysics(abX);

	END_SET_PROPERTY
}

//-----------------------------------------------------------------------

bool __stdcall cLuxScriptHandler::GetPropIsInteractedWith(string& asName)
{
	iLuxProp *pProp = ToProp(GetEntity(asName, eLuxEntityType_Prop, -1));
	if(pProp==NULL) return false;

    return pProp->IsInteractedWith();
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::RotatePropToSpeed(string& asName, float afAcc, float afGoalSpeed, float afAxisX, float afAxisY, float afAxisZ, bool abResetSpeed, string& asOffsetArea)
{
	iLuxArea *pArea = NULL;
	if(asOffsetArea != "")
	{
		pArea = ToArea(GetEntity(asOffsetArea,eLuxEntityType_Area, -1));
	}


	BEGIN_SET_PROPERTY(eLuxEntityType_Prop,-1)

		iLuxProp *pProp = ToProp(pEntity);
		pProp->SetFullGameSave(true);
		if(pArea)
		{
			cMatrixf mtxInvLoad = cMath::MatrixInverse(pProp->GetMainBody()->GetWorldMatrix());
			cVector3f vLocalOffset = cMath::MatrixMul(mtxInvLoad, pArea->GetPosition());

			pProp->RotateAtSpeed(afAcc, afGoalSpeed, cVector3f(afAxisX, afAxisY, afAxisZ), abResetSpeed, true, 
								pArea->GetPosition(), vLocalOffset);
		}
		else
		{
			pProp->RotateAtSpeed(afAcc, afGoalSpeed, cVector3f(afAxisX, afAxisY, afAxisZ), abResetSpeed, false, 0,0);
		}

	END_SET_PROPERTY
}

//-----------------------------------------------------------------------

void __stdcall  cLuxScriptHandler::StopPropMovement(string& asName)
{
	BEGIN_SET_PROPERTY(eLuxEntityType_Prop,-1)

		iLuxProp *pProp = ToProp(pEntity);
		pProp->StopMove();
		

	END_SET_PROPERTY
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::AttachPropToProp(string& asPropName, string& asAttachName, string& asAttachFile, float afPosX, float afPosY, float afPosZ, float afRotX, float afRotY, float afRotZ)
{
	tString asName = asPropName;

	cMatrixf mtxTransform = cMath::MatrixRotate(cMath::Vector3ToRad(cVector3f(afRotX, afRotY, afRotZ)), eEulerRotationOrder_XYZ);
	mtxTransform.SetTranslation(cVector3f(afPosX, afPosY, afPosZ));

	BEGIN_SET_PROPERTY(eLuxEntityType_Prop,-1)

		iLuxProp *pProp = ToProp(pEntity);
		pProp->AddAndAttachProp(asAttachName, asAttachFile, mtxTransform);

	END_SET_PROPERTY
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::AddAttachedPropToProp(string& asPropName, string& asAttachName, string& asAttachFile, float afPosX, float afPosY, float afPosZ, float afRotX, float afRotY, float afRotZ)
{
	Warning("AddAttachedPropToProp is deprectated, use AttachPropToProp instead!\n");
	AttachPropToProp(asPropName, asAttachName, asAttachFile, afPosX, afPosY, afPosZ, afRotX, afRotY, afRotZ);
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::RemoveAttachedPropFromProp(string& asPropName, string& asAttachName)
{
	tString asName = asPropName;

	BEGIN_SET_PROPERTY(eLuxEntityType_Prop,-1)

		iLuxProp *pProp = ToProp(pEntity);
		if(pProp->DestroyAttachedProp(asAttachName)==false)
		{
			Error("Could not find attached prop '%s' in '%s'\n", asPropName.c_str(), asAttachName.c_str());
		}

	END_SET_PROPERTY
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::SetSubItemTypeName(string& asName, string& asTextEntry)
{
	BEGIN_SET_PROPERTY(eLuxEntityType_Prop, eLuxPropType_Item)
		ToItem(pEntity)->SetSubItemTypeName(asTextEntry);
	END_SET_PROPERTY
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::SetNoteDiaryText(string& asName, string& asTextEntry)
{
	cLuxMap* pMap = gpBase->mpMapHandler->GetCurrentMap();
	if (pMap == NULL) return;

	cLuxEntityIterator it = pMap->GetEntityIterator();
	while (it.HasNext())
	{
		iLuxEntity* pEntity = it.Next();

		if (pEntity->GetName() != asName) continue;
		if (pEntity->GetEntityType() != eLuxEntityType_Prop) continue;
		iLuxProp* pProp = static_cast<iLuxProp*>(pEntity);
		if (pProp->GetPropType() != eLuxPropType_Item) continue;
		cLuxProp_Item* pItem = static_cast<cLuxProp_Item*>(pProp);
		if (pItem->GetItemType() != eLuxItemType_Note &&
			pItem->GetItemType() != eLuxItemType_Diary)
		{
			continue;
		}
		
		pItem->SetStringVal(asTextEntry);
		return;
	}

	Warning("Could not find diary or note '%s'\n", asName.c_str());
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::SetLampLit(string& asName, bool abLit, bool abEffects)
{
	BEGIN_SET_PROPERTY(eLuxEntityType_Prop,eLuxPropType_Lamp)

		cLuxProp_Lamp *pLamp = ToLamp(pEntity);
		pLamp->SetLit(abLit, abEffects);

	END_SET_PROPERTY
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::SetSwingDoorLocked(string& asName, bool abLocked, bool abEffects)
{
	BEGIN_SET_PROPERTY(eLuxEntityType_Prop,eLuxPropType_SwingDoor)
    
		cLuxProp_SwingDoor *pSwingDoor = ToSwingDoor(pEntity);
		pSwingDoor->SetLocked(abLocked, abEffects);

	END_SET_PROPERTY
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::SetSwingDoorClosed(string& asName, bool abClosed, bool abEffects)
{
	BEGIN_SET_PROPERTY(eLuxEntityType_Prop,eLuxPropType_SwingDoor)

		cLuxProp_SwingDoor *pSwingDoor = ToSwingDoor(pEntity);
		pSwingDoor->SetClosed(abClosed, abEffects);

	END_SET_PROPERTY
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::SetSwingDoorDisableAutoClose(string& asName, bool abDisableAutoClose)
{
	BEGIN_SET_PROPERTY(eLuxEntityType_Prop,eLuxPropType_SwingDoor)

		cLuxProp_SwingDoor *pSwingDoor = ToSwingDoor(pEntity);
		pSwingDoor->SetDisableAutoClose(abDisableAutoClose);

	END_SET_PROPERTY
}

//-----------------------------------------------------------------------

bool __stdcall cLuxScriptHandler::GetSwingDoorLocked(string &asName)
{
	cLuxProp_SwingDoor *pSwingDoor = ToSwingDoor(GetEntity(asName,eLuxEntityType_Prop,eLuxPropType_SwingDoor));
	if(pSwingDoor==NULL) return false;

    return pSwingDoor->GetLocked();
}

bool __stdcall cLuxScriptHandler::GetSwingDoorClosed(string &asName)
{
	cLuxProp_SwingDoor *pSwingDoor = ToSwingDoor(GetEntity(asName,eLuxEntityType_Prop,eLuxPropType_SwingDoor));
	if(pSwingDoor==NULL) return false;

	return pSwingDoor->GetClosed();
}

int __stdcall cLuxScriptHandler::GetSwingDoorState(string &asName)
{
	cLuxProp_SwingDoor *pSwingDoor = ToSwingDoor(GetEntity(asName,eLuxEntityType_Prop,eLuxPropType_SwingDoor));
	if(pSwingDoor==NULL) return 0;
	
	return pSwingDoor->GetDoorState();
}

//-----------------------------------------------------------------------

float __stdcall cLuxScriptHandler::GetSwingDoorOpenAmount(string& asName)
{
	cLuxProp_SwingDoor* pSwingDoor = ToSwingDoor(GetEntity(asName, eLuxEntityType_Prop, eLuxPropType_SwingDoor));
	if (pSwingDoor == NULL) return 0.0f;

	return pSwingDoor->GetOpenAmount();
}

void __stdcall cLuxScriptHandler::SetSwingDoorOpenAmount(string& asName, float afOpenAmount)
{
	BEGIN_SET_PROPERTY(eLuxEntityType_Prop, eLuxPropType_SwingDoor)
		
		cLuxProp_SwingDoor* pDoor = ToSwingDoor(pEntity);

		if (pDoor->GetLocked() && afOpenAmount > 0.0f)
		{
			Warning("SetSwingDoorOpenAmount(..): Skipping opening a locked swing door '%s'!\n", asName.c_str());
			continue;
		}

		if (afOpenAmount > 0.0f)
			pDoor->SetClosed(false, false);

		pDoor->SetDoorOpenAmount(afOpenAmount);

	END_SET_PROPERTY
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::SetLevelDoorLocked(string& asName, bool abLocked)
{
	BEGIN_SET_PROPERTY(eLuxEntityType_Prop,eLuxPropType_LevelDoor)

		cLuxProp_LevelDoor *pLevelDoor = ToLevelDoor(pEntity);
		pLevelDoor->SetLocked(abLocked);

	END_SET_PROPERTY
}

void __stdcall cLuxScriptHandler::SetLevelDoorLockedSound(string& asName, string& asSound)
{
	BEGIN_SET_PROPERTY(eLuxEntityType_Prop,eLuxPropType_LevelDoor)

		cLuxProp_LevelDoor *pLevelDoor = ToLevelDoor(pEntity);
		pLevelDoor->SetLockedSound(asSound);

	END_SET_PROPERTY
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::SetLevelDoorLockedText(string& asName, string& asTextCat, string& asTextEntry)
{
	BEGIN_SET_PROPERTY(eLuxEntityType_Prop,eLuxPropType_LevelDoor)

		cLuxProp_LevelDoor *pLevelDoor = ToLevelDoor(pEntity);
		pLevelDoor->SetLockedText(asTextCat, asTextEntry);

	END_SET_PROPERTY
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::SetPropObjectStuckState(string& asName, int alState)
{
	BEGIN_SET_PROPERTY(eLuxEntityType_Prop,eLuxPropType_Object)

		cLuxProp_Object *pObject = ToObject(pEntity);
		pObject->SetStuckState(alState);

	END_SET_PROPERTY
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::SetWheelAngle(string& asName, float afAngle, bool abAutoMove)
{
	BEGIN_SET_PROPERTY(eLuxEntityType_Prop,eLuxPropType_Wheel)

		cLuxProp_Wheel *pWheel = ToWheel(pEntity);
		pWheel->SetAngle(cMath::ToRad(afAngle), abAutoMove);

	END_SET_PROPERTY
}

//-----------------------------------------------------------------------

float __stdcall cLuxScriptHandler::GetWheelAngle(string& asName)
{
	cLuxProp_Wheel* pWheel = ToWheel(GetEntity(asName, eLuxEntityType_Prop, eLuxPropType_Wheel));
	if (pWheel == NULL) return -9999;

	return cMath::ToDeg(pWheel->GetAngle());
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::SetWheelMaxLimit(string& asName, float afMaxLimit)
{
	BEGIN_SET_PROPERTY(eLuxEntityType_Prop, eLuxPropType_Wheel)

		cLuxProp_Wheel* pWheel = ToWheel(pEntity);
		pWheel->SetMaxLimit(cMath::ToRad(afMaxLimit));

	END_SET_PROPERTY
}

float __stdcall cLuxScriptHandler::GetWheelMaxLimit(string& asName)
{
	cLuxProp_Wheel* pWheel = ToWheel(GetEntity(asName, eLuxEntityType_Prop, eLuxPropType_Wheel));
	if (pWheel == NULL) return -9999;

	return cMath::ToDeg(pWheel->GetMaxLimit());
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::SetWheelMinLimit(string& asName, float afMinLimit)
{
	BEGIN_SET_PROPERTY(eLuxEntityType_Prop, eLuxPropType_Wheel)

		cLuxProp_Wheel* pWheel = ToWheel(pEntity);
		pWheel->SetMinLimit(cMath::ToRad(afMinLimit));

	END_SET_PROPERTY
}

float __stdcall cLuxScriptHandler::GetWheelMinLimit(string& asName)
{
	cLuxProp_Wheel* pWheel = ToWheel(GetEntity(asName, eLuxEntityType_Prop, eLuxPropType_Wheel));
	if (pWheel == NULL) return -9999;

	return cMath::ToDeg(pWheel->GetMinLimit());
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::SetWheelStuckState(string& asName, int alState, bool afEffects)
{
	BEGIN_SET_PROPERTY(eLuxEntityType_Prop,eLuxPropType_Wheel)

		cLuxProp_Wheel *pWheel = ToWheel(pEntity);
		pWheel->SetStuckState(alState, afEffects);

	END_SET_PROPERTY
}

int __stdcall cLuxScriptHandler::GetWheelStuckState(string& asName)
{
	cLuxProp_Wheel* pWheel = ToWheel(GetEntity(asName, eLuxEntityType_Prop, eLuxPropType_Wheel));
	if (pWheel == NULL) return 0;

	return pWheel->GetStuckState();
}

//-----------------------------------------------------------------------


void __stdcall cLuxScriptHandler::SetLeverStuckState(string& asName, int alState, bool afEffects)
{
	BEGIN_SET_PROPERTY(eLuxEntityType_Prop,eLuxPropType_Lever)

		cLuxProp_Lever *pLever = ToLever(pEntity);
		pLever->SetStuckState(alState, afEffects);

	END_SET_PROPERTY
}
//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::SetWheelInteractionDisablesStuck(string& asName, bool abX)
{
	BEGIN_SET_PROPERTY(eLuxEntityType_Prop,eLuxPropType_Wheel)

		cLuxProp_Wheel *pWheel = ToWheel(pEntity);
		pWheel->SetInteractionDisablesStuck(abX);

	END_SET_PROPERTY
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::SetLeverInteractionDisablesStuck(string& asName, bool abX)
{
	BEGIN_SET_PROPERTY(eLuxEntityType_Prop,eLuxPropType_Lever)

		cLuxProp_Lever *pLever = ToLever(pEntity);
		pLever->SetInteractionDisablesStuck(abX);

	END_SET_PROPERTY
}

//-----------------------------------------------------------------------

int __stdcall cLuxScriptHandler::GetLeverState(string& asName)
{
	cLuxProp_Lever *pLever = ToLever(GetEntity(asName, eLuxEntityType_Prop, eLuxPropType_Lever));
	if(pLever==NULL) return 0;

	return pLever->GetLeverState();
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::MoveLeverToState(string& asName, int alState, bool abStickAtGoal, bool abEffects)
{
	BEGIN_SET_PROPERTY(eLuxEntityType_Prop, eLuxPropType_Lever)

		ToLever(pEntity)->MoveToState(alState, abStickAtGoal, abEffects);

	END_SET_PROPERTY
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::SetMultiSliderStuckState(string& asName, int alStuckState, bool abEffects)
{
	BEGIN_SET_PROPERTY(eLuxEntityType_Prop,eLuxPropType_MultiSlider)

		cLuxProp_MultiSlider *pSlider = ToMultiSlider(pEntity);
		pSlider->SetStuckState(alStuckState, abEffects);

	END_SET_PROPERTY
}

void __stdcall cLuxScriptHandler::SetMultiSliderCallback(string& asName, string& asCallback)
{
	BEGIN_SET_PROPERTY(eLuxEntityType_Prop,eLuxPropType_MultiSlider)

		cLuxProp_MultiSlider *pSlider = ToMultiSlider(pEntity);
		pSlider->SetChangeStateCallback(asCallback);

	END_SET_PROPERTY
}


//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::SetButtonSwitchedOn(string& asName, bool abSwitchedOn, bool abEffects)
{
	BEGIN_SET_PROPERTY(eLuxEntityType_Prop,eLuxPropType_Button)

		cLuxProp_Button *pButton = ToButton(pEntity);
		pButton->SetSwitchedOn(abSwitchedOn, abEffects);

	END_SET_PROPERTY
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::SetAllowStickyAreaAttachment(bool abX)
{
	cLuxArea_Sticky::SetAllowAttachment(abX);
}

void __stdcall cLuxScriptHandler::AttachPropToStickyArea(string& asAreaName, string& asProp)
{
	cLuxArea_Sticky *pStickyArea = ToStickyArea(GetEntity(asAreaName,eLuxEntityType_Area,eLuxAreaType_Sticky));
	iLuxProp *pProp = ToProp(GetEntity(asProp,eLuxEntityType_Prop,-1));
	
	if(pProp==NULL || pStickyArea==NULL) return;

	pStickyArea->AttachBody(pProp->GetMainBody() ? pProp->GetMainBody() : pProp->GetBody(0));	
}

void __stdcall cLuxScriptHandler::AttachBodyToStickyArea(string& asAreaName, string& asBody)
{
	cLuxArea_Sticky *pStickyArea = ToStickyArea(GetEntity(asAreaName,eLuxEntityType_Area,eLuxAreaType_Sticky));
	if(pStickyArea==NULL) return;
	
	cLuxMap *pMap = gpBase->mpMapHandler->GetCurrentMap();
	iPhysicsBody *pBody = pMap->GetPhysicsWorld()->GetBody(asBody);
	if(pBody==NULL)
	{
		Error("Could not find body '%s'\n", asBody.c_str());
		return;
	}

	pStickyArea->AttachBody(pBody);
}

void __stdcall cLuxScriptHandler::DetachFromStickyArea(string& asAreaName)
{
	cLuxArea_Sticky *pStickyArea = ToStickyArea(GetEntity(asAreaName,eLuxEntityType_Area,eLuxAreaType_Sticky));
	
	if(pStickyArea) pStickyArea->DetachBody();
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::SetNPCAwake(string& asName, bool abAwake, bool abEffects)
{
	BEGIN_SET_PROPERTY(eLuxEntityType_Prop,eLuxPropType_NPC)

		cLuxProp_NPC *pNPC = ToNPC(pEntity);
		pNPC->SetAwake(abAwake, abEffects);

	END_SET_PROPERTY
}

void __stdcall cLuxScriptHandler::SetNPCFollowPlayer(string& asName, bool abX)
{
	BEGIN_SET_PROPERTY(eLuxEntityType_Prop,eLuxPropType_NPC)

		cLuxProp_NPC *pNPC = ToNPC(pEntity);
		pNPC->SetFollowPlayer(abX);

	END_SET_PROPERTY
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::SetEnemyAgitation(string& asName, float afX)
{
	BEGIN_SET_PROPERTY(eLuxEntityType_Enemy, -1)

		iLuxEnemy* pEnemy = ToEnemy(pEntity);
		pEnemy->SetAgitation(cMath::Max(afX,0.0f));

	END_SET_PROPERTY
}

float __stdcall cLuxScriptHandler::GetEnemyAgitation(string& asName)
{
	iLuxEnemy* pEnemy = ToEnemy(GetEntity(asName, eLuxEntityType_Enemy, -1));
	if (pEnemy == NULL)
	{
		Error("Can't find enemy '%s'!\n", asName.c_str());
		return -1.0f;
	}

	return pEnemy->GetAgitation();
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::SetEnemyMapLeaveDespawnDisabled(string& asName, bool abDisabled, bool abFullGameSave)
{
	BEGIN_SET_PROPERTY(eLuxEntityType_Enemy, -1)
	
		iLuxEnemy* pEnemy = ToEnemy(pEntity);
		pEnemy->SetRemoveOnMapLeave(!abDisabled);
		pEnemy->SetFullGameSave(abFullGameSave);

	END_SET_PROPERTY
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::SetEnemyAutoRemoveAtPathEndDisabled(string& asName, bool abDisabled)
{
	BEGIN_SET_PROPERTY(eLuxEntityType_Enemy, -1)
		ToEnemy(pEntity)->SetAutoRemoveAtPathEnd(!abDisabled);
	END_SET_PROPERTY
}

void __stdcall cLuxScriptHandler::SetEnemyAutoRemoveOutOfRangeDisabled(string& asName, bool abDisabled)
{
	BEGIN_SET_PROPERTY(eLuxEntityType_Enemy, -1)
		ToEnemy(pEntity)->SetAutoRemoveOutOfRange(!abDisabled);
	END_SET_PROPERTY
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::SetEnemyActivationDistance(string& asName, float afDistance)
{
	BEGIN_SET_PROPERTY(eLuxEntityType_Enemy, -1)
		ToEnemy(pEntity)->SetActivationDistance(afDistance);
	END_SET_PROPERTY
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::SetEnemyDisabled(string& asName, bool abDisabled)
{
	BEGIN_SET_PROPERTY(eLuxEntityType_Enemy,-1)

		iLuxEnemy *pEnemy = ToEnemy(pEntity);
		pEnemy->SetDisabled(abDisabled);
	
	END_SET_PROPERTY
}

void __stdcall cLuxScriptHandler::SetEnemyActive(string& asName, bool abActive, bool abEnabledSound)
{
	BEGIN_SET_PROPERTY(eLuxEntityType_Enemy, -1)

		iLuxEnemy* pEnemy = ToEnemy(pEntity);
		pEnemy->SetEnabledSoundEnabled(abEnabledSound);
		pEnemy->SetActive(abActive);

	END_SET_PROPERTY
}

void __stdcall cLuxScriptHandler::SetEnemyActiveExt(string& asName, bool abActive, bool abTriggers,
													bool abHallucination, bool abEnabledSound, float afEnabledSoundMinDist,
													float afEnabledSoundMaxDist, bool abDespawnAtPathEnd, bool abDespawnOutOfRange,
													bool abDespawnOnMapLeave, bool abTerrorSound, bool abSearchMusic, bool abHuntMusic, bool abDangerMusic)
{
	BEGIN_SET_PROPERTY(eLuxEntityType_Enemy, -1)

		iLuxEnemy* pEnemy = ToEnemy(pEntity);

		pEnemy->SetDisableTriggers(!abTriggers);
		pEnemy->SetHallucination(abHallucination);

		pEnemy->SetEnabledSoundEnabled(abEnabledSound);
		pEnemy->SetEnabledSoundDistMinMax(cVector2f(afEnabledSoundMinDist, afEnabledSoundMaxDist));

		pEnemy->SetAutoRemoveAtPathEnd(abDespawnAtPathEnd);
		pEnemy->SetAutoRemoveOutOfRange(abDespawnOutOfRange);
		pEnemy->SetRemoveOnMapLeave(abDespawnOnMapLeave);
		if (abDespawnOnMapLeave) pEnemy->SetFullGameSave(true);

		pEnemy->SetTerrorEnabled(abTerrorSound);
		pEnemy->SetMusicEnabled(eLuxEnemyMusic_Search, abSearchMusic);
		pEnemy->SetMusicEnabled(eLuxEnemyMusic_Attack, abHuntMusic);
		pEnemy->SetDangerMusicEnabled(abDangerMusic);

		pEnemy->SetActive(abActive);

	END_SET_PROPERTY
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::SetEnemyEnabledSoundDisabled(string& asName, bool abDisabled)
{
	BEGIN_SET_PROPERTY(eLuxEntityType_Enemy, -1)
		ToEnemy(pEntity)->SetEnabledSoundEnabled(!abDisabled);
	END_SET_PROPERTY
}
void __stdcall cLuxScriptHandler::SetEnemyEnabledSoundMinMaxDist(string& asName, float afMin, float afMax)
{
	BEGIN_SET_PROPERTY(eLuxEntityType_Enemy, -1)
		ToEnemy(pEntity)->SetEnabledSoundDistMinMax(cVector2f(afMin, afMax));
	END_SET_PROPERTY
}
void __stdcall cLuxScriptHandler::SetEnemyHuntMusicDisabled(string& asName, bool abDisabled)
{
	BEGIN_SET_PROPERTY(eLuxEntityType_Enemy, -1)
		ToEnemy(pEntity)->SetMusicEnabled(eLuxEnemyMusic_Attack, !abDisabled);
	END_SET_PROPERTY
}
void __stdcall cLuxScriptHandler::SetEnemySearchMusicDisabled(string& asName, bool abDisabled)
{
	BEGIN_SET_PROPERTY(eLuxEntityType_Enemy, -1)
		ToEnemy(pEntity)->SetMusicEnabled(eLuxEnemyMusic_Search, !abDisabled);
	END_SET_PROPERTY
}
void __stdcall cLuxScriptHandler::SetEnemyDangerMusicDisabled(string& asName, bool abDisabled)
{
	BEGIN_SET_PROPERTY(eLuxEntityType_Enemy, -1)
		ToEnemy(pEntity)->SetDangerMusicEnabled(!abDisabled);
	END_SET_PROPERTY
}
void __stdcall cLuxScriptHandler::SetEnemyTerrorSoundDisabled(string& asName, bool abDisabled)
{
	BEGIN_SET_PROPERTY(eLuxEntityType_Enemy, -1)
		ToEnemy(pEntity)->SetTerrorEnabled(!abDisabled);
	END_SET_PROPERTY
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::SetEnemyIsHallucination(string& asName, bool abX)
{
	BEGIN_SET_PROPERTY(eLuxEntityType_Enemy,-1)

		iLuxEnemy *pEnemy = ToEnemy(pEntity);
		pEnemy->SetHallucination(abX);

	END_SET_PROPERTY
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::FadeEnemyToSmoke(string& asName, bool abPlaySound)
{
	BEGIN_SET_PROPERTY(eLuxEntityType_Enemy,-1)

		iLuxEnemy *pEnemy = ToEnemy(pEntity);
		pEnemy->FadeToSmoke(abPlaySound);

	END_SET_PROPERTY
}

void __stdcall cLuxScriptHandler::ShowEnemyPlayerPosition(string& asName)
{
	BEGIN_SET_PROPERTY(eLuxEntityType_Enemy, -1)
		ToEnemy(pEntity)->ForcePlayerAwareness(true);
	END_SET_PROPERTY
}

void __stdcall cLuxScriptHandler::AlertEnemyOfPlayerPresence(string& asName)
{
	BEGIN_SET_PROPERTY(eLuxEntityType_Enemy,-1)
		ToEnemy(pEntity)->ForcePlayerAwareness(false);
	END_SET_PROPERTY
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::SetEnemyDisableTriggers(string& asName, bool abX)
{
	BEGIN_SET_PROPERTY(eLuxEntityType_Enemy,-1)

		iLuxEnemy *pEnemy = ToEnemy(pEntity);
		pEnemy->SetDisableTriggers(abX);

	END_SET_PROPERTY
}


//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::AddEnemyPatrolNode(string& asName, string& asNodeName, float afWaitTime, string& asAnimation)
{
	BEGIN_SET_PROPERTY(eLuxEntityType_Enemy,-1)
		
		iLuxEnemy *pEnemy = ToEnemy(pEntity);
		cAINodeContainer *pAINodeCont = pEnemy->GetPathFinder()->GetNodeContainer();
		if(pAINodeCont==NULL)
		{
			Error("There is no node container in enemy '%s'! (probably no nodes in map!)\n", pEnemy->GetName().c_str());
			continue;
		}

		cAINode *pNode = pAINodeCont->GetNodeFromName(asNodeName);
		
		if(pNode==NULL)
		{
			Error("Could not find node '%s' for enemy '%s'\n", asNodeName.c_str(), pEntity->GetName().c_str());
			continue;
		}

		pEnemy->AddPatrolNode(pNode, afWaitTime, asAnimation);
	
	END_SET_PROPERTY
}

void __stdcall cLuxScriptHandler::ClearEnemyMemory(string& asName)
{
	BEGIN_SET_PROPERTY(eLuxEntityType_Enemy, -1)

		iLuxEnemy* pEnemy = ToEnemy(pEntity);
		pEnemy->ClearMemory();

	END_SET_PROPERTY
}

void __stdcall cLuxScriptHandler::ClearEnemyPatrolNodes(string& asName)
{
	BEGIN_SET_PROPERTY(eLuxEntityType_Enemy,-1)
		
		iLuxEnemy *pEnemy = ToEnemy(pEntity);
		pEnemy->ClearPatrolNodes();

	END_SET_PROPERTY
}

void __stdcall cLuxScriptHandler::SetEnemySanityDecreaseActive(string& asName, bool abX)
{
	BEGIN_SET_PROPERTY(eLuxEntityType_Enemy,-1)
		
		iLuxEnemy *pEnemy = ToEnemy(pEntity);
		pEnemy->SetSanityDecreaseActive(abX);

	END_SET_PROPERTY
}

void __stdcall cLuxScriptHandler::TeleportEnemyToNode(string & asName, string & asNodeName, bool abChangeY)
{
	BEGIN_SET_PROPERTY(eLuxEntityType_Enemy,-1)

		iLuxEnemy *pEnemy = ToEnemy(pEntity);
		cAINode *pNode = pEnemy->GetPathFinder()->GetNodeContainer()->GetNodeFromName(asNodeName);
		if(pNode==NULL){
			Error("Could not find node '%s' for enemy '%s'\n", asNodeName.c_str(), pEnemy->GetName().c_str());
			continue;
		}
		
		cVector3f vNodePos = pNode->GetPosition();
		if(abChangeY==false) vNodePos.y = pEnemy->GetCharacterBody()->GetFeetPosition().y;

		pEnemy->GetCharacterBody()->SetFeetPosition(vNodePos);

	END_SET_PROPERTY
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::TeleportEnemyToEntity(string & asName, string & asTargetEntity, string & asTargetBody, bool abChangeY)
{
	BEGIN_SET_PROPERTY(eLuxEntityType_Enemy,-1)

		iLuxEnemy *pEnemy = ToEnemy(pEntity);
		iLuxEntity *pTargetEntity = GetEntity(asTargetEntity, eLuxEntityType_LastEnum, -1);
		if(pTargetEntity==NULL){
			Error("Could not find entity '%s' for enemy '%s' to be teleported to.\n", asTargetEntity.c_str(), pEnemy->GetName().c_str());
			continue;
		}
		
		cVector3f vTargetPos;
		if (pTargetEntity->GetEntityType() == eLuxEntityType_Enemy)
		{
			vTargetPos = ToEnemy(pTargetEntity)->GetCharacterBody()->GetFeetPosition();
		}
		else
		{
			iPhysicsBody* pTargetBody = GetBodyInEntity(pTargetEntity, asTargetBody);
			if (pTargetBody == NULL) return;

			vTargetPos = pTargetBody->GetWorldPosition();
		}
		if(abChangeY==false) vTargetPos.y = pEnemy->GetCharacterBody()->GetFeetPosition().y;

		pEnemy->GetCharacterBody()->SetFeetPosition(vTargetPos);

	END_SET_PROPERTY
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::StartEnemyLookAt(string& asName, string& asEntityName, float afMaxDistance, float afDuration)
{
	iLuxEntity* pEntity = GetEntity(asEntityName, eLuxEntityType_LastEnum, -1);
	if (pEntity == NULL) return;

	cVector3f vPos = 0;
	if (pEntity->GetBodyNum() > 0)
		vPos = pEntity->GetBody(0)->GetLocalPosition();
	else if (pEntity->GetMeshEntity())
		vPos = pEntity->GetMeshEntity()->GetBoundingVolume()->GetWorldCenter();
	else
	{
		Error("Entity %s does not have body or mesh entity! Cannot make enemy look at it!", asEntityName.c_str());
		return;
	}

	BEGIN_SET_PROPERTY(eLuxEntityType_Enemy, -1)

		ToEnemy(pEntity)->StartEnemyLookAt(vPos, afMaxDistance, afDuration);

	END_SET_PROPERTY
}
void __stdcall cLuxScriptHandler::StopEnemyLookAt(string& asName)
{
	BEGIN_SET_PROPERTY(eLuxEntityType_Enemy, -1)

		ToEnemy(pEntity)->StopEnemyLookAt();

	END_SET_PROPERTY
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::ChangeManPigPose(string& asName, string& asPoseType)
{
	eLuxEnemyPoseType pose = eLuxEnemyPoseType_LastEnum;
	if(asPoseType == "Biped")			pose =eLuxEnemyPoseType_Biped;
	else if(asPoseType == "Quadruped")	pose =eLuxEnemyPoseType_Quadruped;

	if(pose == eLuxEnemyPoseType_LastEnum)
	{
		Error("Could not set pose '%s' for enemy '%s'. Pose does not exist!\n", asPoseType.c_str(), asName.c_str());
		return;
	}

	BEGIN_SET_PROPERTY(eLuxEntityType_Enemy,-1)

		cLuxEnemy_ManPig *pEnemy = ToManPig(pEntity);
		if (!pEnemy) continue;
		pEnemy->ChangePose(pose);

	END_SET_PROPERTY
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::SetTeslaPigFadeDisabled(string& asName, bool abX)
{
	BEGIN_SET_PROPERTY(eLuxEntityType_Enemy,-1)

		cLuxEnemy_ManPig *pEnemy = ToManPig(pEntity);
		if (!pEnemy) continue;
		pEnemy->SetTeslaFadeDisabled(abX);
	
	END_SET_PROPERTY
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::SetTeslaPigSoundDisabled(string& asName, bool abX)
{
	BEGIN_SET_PROPERTY(eLuxEntityType_Enemy,-1)

		cLuxEnemy_ManPig *pEnemy = ToManPig(pEntity);
		if (!pEnemy) continue;
		pEnemy->SetTeslaSoundDisabled(abX);
	
	END_SET_PROPERTY
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::SetTeslaPigEasyEscapeDisabled(string& asName, bool abX)
{
	BEGIN_SET_PROPERTY(eLuxEntityType_Enemy,-1)

		cLuxEnemy_ManPig *pEnemy = ToManPig(pEntity);
		if (!pEnemy) continue;
		pEnemy->SetTeslaEasyEscapeDisabled(abX);
	
	END_SET_PROPERTY
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::ForceTeslaPigSighting(string& asName)
{
	BEGIN_SET_PROPERTY(eLuxEntityType_Enemy,-1)

		cLuxEnemy_ManPig *pEnemy = ToManPig(pEntity);
		if (!pEnemy) continue;
		pEnemy->ForceTeslaSighting();
	
	END_SET_PROPERTY
}

//-----------------------------------------------------------------------

string& __stdcall cLuxScriptHandler::GetEnemyStateName(string& asName)
{
	iLuxEnemy *pEnemy = ToEnemy(GetEntity(asName, eLuxEntityType_Enemy, -1));
	if( pEnemy==NULL )
	{
		Error("Can't find enemy '%s'!\n", asName.c_str());
		return gsScriptNull;
	}

	return pEnemy->GetCurrentEnemyStateName();
}

//-----------------------------------------------------------------------

bool __stdcall cLuxScriptHandler::GetEnemySeenByPlayer(string& asName, bool abRawVisibility)
{
	cLuxMap* pMap = gpBase->mpMapHandler->GetCurrentMap();
	if (pMap == NULL)
	{
		Error("GetEnemySeenByPlayer failed! No map was set!\n");
		return false;
	}
	
	bool bSeen = false;

	if (cString::CountCharsInString(asName, "*") > 0 ||
		asName == "")
	{
		cLuxEntityIterator it = pMap->GetEntityIterator();
		while (it.HasNext())
		{
			iLuxEntity* pEnt = it.Next();
			if (pEnt->GetEntityType() != eLuxEntityType_Enemy) continue;
			if (asName!="" && !GetWildcardMatch(pEnt->GetName(), asName)) continue;

			iLuxEnemy* pEnemy = static_cast<iLuxEnemy*>(pEnt);

			if (abRawVisibility)
			{
				if (!pEnemy->GetIsVisibleByPlayer()) continue;
			}
			else
			{
				if (!pEnemy->GetIsSeenByPlayer()) continue;
			}

			bSeen = true;
			break;
		}
	}
	else
	{
		if(iLuxEnemy* pEnemy = ToEnemy(GetEntity(asName, eLuxEntityType_Enemy, -1)))
		{
			if (abRawVisibility)
				bSeen = pEnemy->GetIsVisibleByPlayer();
			else
				bSeen = pEnemy->GetIsSeenByPlayer();
		}
		else
		{
			Error("Can't find enemy '%s'!\n", asName.c_str());
		}
	}

	return bSeen;
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::SetMoveObjectState(string& asName, float afState)
{
	BEGIN_SET_PROPERTY(eLuxEntityType_Prop, eLuxPropType_MoveObject)

		cLuxProp_MoveObject *pMoveObj = ToMoveObject(pEntity);
		pMoveObj->MoveToState(afState);

	END_SET_PROPERTY
}

void __stdcall cLuxScriptHandler::SetMoveObjectStateExt(string& asName, float afState, float afAcc, float afMaxSpeed, float afSlowdownDist, bool abResetSpeed)
{
	BEGIN_SET_PROPERTY(eLuxEntityType_Prop, eLuxPropType_MoveObject)

		cLuxProp_MoveObject *pMoveObj = ToMoveObject(pEntity);
		pMoveObj->MoveToState(afState, afAcc, afMaxSpeed, afSlowdownDist, abResetSpeed);

	END_SET_PROPERTY
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::SetPropHealth(string& asName, float afHealth)
{
	BEGIN_SET_PROPERTY(eLuxEntityType_Prop, -1)

		iLuxProp *pProp = ToProp(pEntity);
		pProp->SetHealth(afHealth);	

	END_SET_PROPERTY
}

void __stdcall cLuxScriptHandler::AddPropHealth(string& asName, float afHealth)
{
	BEGIN_SET_PROPERTY(eLuxEntityType_Prop, -1)

		iLuxProp *pProp = ToProp(pEntity);
		pProp->SetHealth(pProp->GetHealth() + afHealth);	

	END_SET_PROPERTY
}

float __stdcall cLuxScriptHandler::GetPropHealth(string& asName)
{
	iLuxProp *pProp = ToProp(GetEntity(asName, eLuxEntityType_Prop, -1));
	if(pProp==NULL) return 0;

	return pProp->GetHealth();
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::ResetProp(string& asName)
{
	BEGIN_SET_PROPERTY(eLuxEntityType_Prop, -1)

		iLuxProp *pProp = ToProp(pEntity);
		pProp->ResetProperties();	

	END_SET_PROPERTY
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::PlayPropAnimation(string& asProp, string& asAnimation, float afFadeTime, bool abLoop, string &asCallback)
{
	tString asName = asProp;
	BEGIN_SET_PROPERTY(eLuxEntityType_Prop, -1)

		iLuxProp *pProp = ToProp(pEntity);
		pProp->PlayAnimation(asAnimation, afFadeTime, abLoop, asCallback);

	END_SET_PROPERTY
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::AddEntityCollideCallback(string& asName, string& asChildName, string& asFunction, bool abDeleteOnCollide, int alStates)
{
	iLuxEntity* pChild = GetEntity(asChildName, eLuxEntityType_LastEnum, -1);
	if(pChild==NULL) return;
	if(asName == "Player")
	{
		gpBase->mpPlayer->AddCollideCallback(pChild, asFunction, abDeleteOnCollide,alStates);	
	}
	else
	{
		BEGIN_SET_PROPERTY(eLuxEntityType_LastEnum, -1)

			pEntity->AddCollideCallback(pChild, asFunction, abDeleteOnCollide, alStates);
		
		END_SET_PROPERTY
	}
}

void __stdcall cLuxScriptHandler::RemoveEntityCollideCallback(string& asName, string& asChildName)
{
	//Just to check so entity exist!
	GetEntity(asChildName, eLuxEntityType_LastEnum, -1);
	
	if(asName == "Player")
	{
		gpBase->mpPlayer->RemoveCollideCallback(asChildName);
	}
	else
	{
		BEGIN_SET_PROPERTY(eLuxEntityType_LastEnum, -1)

			pEntity->RemoveCollideCallback(asChildName);

		END_SET_PROPERTY
	}
}

//-----------------------------------------------------------------------

cVector3f VecToCoordSystem(iPhysicsBody *apBody, const cVector3f& avVec, const tString& asCoordSystem)
{
	if(cString::ToLowerCase(asCoordSystem)=="local")
	{
		return cMath::MatrixMul(apBody->GetLocalMatrix().GetRotation(),avVec);
	}
	else
	{
		return avVec;
	}
}

/////////////////////////////
// You can't determine if this func is used as a "one-shot" or as continous force.
// The trade-off is: you either get the same one-shot behavior and physically inaccurate accumulation or vice versa.
// The implied design seems to be for AddForce to be applied continuously while using AddImpulse as the consistent one-shot.

void __stdcall cLuxScriptHandler::AddPropForce(string& asName, float afX, float afY, float afZ, string& asCoordSystem)
{
	iLuxProp* pProp = ToProp(GetEntity(asName, eLuxEntityType_Prop, -1));
	if(pProp==NULL) return;
    
	const float fForceScale = (1.0f / 60.0f) / gpBase->mpEngine->GetStepSize();

	cVector3f vVec(afX* fForceScale, afY* fForceScale, afZ* fForceScale);

	for(int i=0; i<pProp->GetBodyNum(); ++i)
	{
		iPhysicsBody *pBody = pProp->GetBody(i);
        pBody->AddForce(VecToCoordSystem(pBody, vVec, asCoordSystem));
	}
}


void __stdcall cLuxScriptHandler::AddPropImpulse(string& asName, float afX, float afY, float afZ, string& asCoordSystem)
{
	iLuxProp* pProp = ToProp(GetEntity(asName, eLuxEntityType_Prop, -1));
	if (pProp == NULL) return;
	cVector3f vVec(afX, afY, afZ);

	for (int i = 0; i < pProp->GetBodyNum(); ++i)
	{
		iPhysicsBody* pBody = pProp->GetBody(i);
		pBody->AddImpulse(VecToCoordSystem(pBody, vVec, asCoordSystem));
	}

}

void __stdcall cLuxScriptHandler::AddBodyForce(string& asName, float afX, float afY, float afZ, string& asCoordSystem)
{
	cLuxMap *pMap = gpBase->mpMapHandler->GetCurrentMap();
	iPhysicsBody *pBody = pMap->GetPhysicsWorld()->GetBody(asName);
	
	if(pBody==NULL){
		Error("Could not find body '%s'!\n", asName.c_str());
		return;
	}

	const float fForceScale = (1.0f / 60.0f) / gpBase->mpEngine->GetStepSize();
	cVector3f vVec(afX * fForceScale, afY * fForceScale, afZ * fForceScale);

	pBody->AddForce(VecToCoordSystem(pBody, vVec, asCoordSystem));
}

void __stdcall cLuxScriptHandler::AddBodyImpulse(string& asName, float afX, float afY, float afZ, string& asCoordSystem)
{
	cLuxMap *pMap = gpBase->mpMapHandler->GetCurrentMap();
	iPhysicsBody *pBody = pMap->GetPhysicsWorld()->GetBody(asName);
	if(pBody==NULL){
		Error("Could not find body '%s'!\n", asName.c_str());
		return;
	}
	cVector3f vVec(afX, afY, afZ);
	cVector3f vImp = cVector3f(vVec /** cVector3f(2)*/);
	pBody->AddImpulse(VecToCoordSystem(pBody, vImp, asCoordSystem));
}

void __stdcall cLuxScriptHandler::BreakJoint(string& asName)
{
	cLuxMap *pMap = gpBase->mpMapHandler->GetCurrentMap();
	iPhysicsJoint *pJoint = pMap->GetPhysicsWorld()->GetJoint(asName);
	if(pJoint == NULL)
	{
		Error("Could not find joint '%s'!\n", asName.c_str());
		return;
	}

	pJoint->Break();
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::SetBodyMass(string& asName, float afMass)
{
	cLuxMap *pMap = gpBase->mpMapHandler->GetCurrentMap();
	iPhysicsBody *pBody = pMap->GetPhysicsWorld()->GetBody(asName);
	if(pBody==NULL){
		Error("Could not find body '%s'!\n", asName.c_str());
		return;
	}

	pBody->SetMass(afMass);
}

//-----------------------------------------------------------------------

float __stdcall cLuxScriptHandler::GetBodyMass(string& asName)
{
	cLuxMap *pMap = gpBase->mpMapHandler->GetCurrentMap();
	iPhysicsBody *pBody = pMap->GetPhysicsWorld()->GetBody(asName);
	if(pBody==NULL){
		Error("Could not find body '%s'!\n", asName.c_str());
		return 0;
	}

	return pBody->GetMass();
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::SetBodyRot(string& asName, float afX, float afY, float afZ)
{
	cLuxMap* pMap = gpBase->mpMapHandler->GetCurrentMap();
	iPhysicsBody* pBody = pMap->GetPhysicsWorld()->GetBody(asName);

	if (pBody == NULL) {
		Error("Could not find body '%s'!\n", asName.c_str());
		return;
	}

	cMatrixf mtx = cMath::MatrixRotate(cVector3f(cMath::ToRad(afX), cMath::ToRad(afY), cMath::ToRad(afZ)), eEulerRotationOrder_XYZ);
	mtx.SetTranslation(pBody->GetWorldMatrix().GetTranslation());
	pBody->SetMatrix(mtx);
}

float __stdcall cLuxScriptHandler::GetBodyRotX(string& asName)
{
	cLuxMap* pMap = gpBase->mpMapHandler->GetCurrentMap();
	iPhysicsBody* pBody = pMap->GetPhysicsWorld()->GetBody(asName);
	if (pBody == NULL) {
		Error("Could not find body '%s'!\n", asName.c_str());
		return 0;
	}
	return cMath::ToDeg(cMath::MatrixToEulerAngles(pBody->GetWorldMatrix(), eEulerRotationOrder_XYZ).x);
}
float __stdcall cLuxScriptHandler::GetBodyRotY(string& asName)
{
	cLuxMap* pMap = gpBase->mpMapHandler->GetCurrentMap();
	iPhysicsBody* pBody = pMap->GetPhysicsWorld()->GetBody(asName);
	if (pBody == NULL) {
		Error("Could not find body '%s'!\n", asName.c_str());
		return 0;
	}
	return cMath::ToDeg(cMath::MatrixToEulerAngles(pBody->GetWorldMatrix(), eEulerRotationOrder_XYZ).y);
}
float __stdcall cLuxScriptHandler::GetBodyRotZ(string& asName)
{
	cLuxMap* pMap = gpBase->mpMapHandler->GetCurrentMap();
	iPhysicsBody* pBody = pMap->GetPhysicsWorld()->GetBody(asName);
	if (pBody == NULL) {
		Error("Could not find body '%s'!\n", asName.c_str());
		return 0;
	}
	return cMath::ToDeg(cMath::MatrixToEulerAngles(pBody->GetWorldMatrix(), eEulerRotationOrder_XYZ).z);
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::SetBodyPos(string& asName, float afX, float afY, float afZ)
{
	cLuxMap* pMap = gpBase->mpMapHandler->GetCurrentMap();
	iPhysicsBody* pBody = pMap->GetPhysicsWorld()->GetBody(asName);
	if (pBody == NULL) {
		Error("Could not find body '%s'!\n", asName.c_str());
		return;
	}
	pBody->SetWorldPosition(cVector3f(afX, afY, afZ));
}

float __stdcall cLuxScriptHandler::GetBodyPosX(string& asName)
{
	cLuxMap* pMap = gpBase->mpMapHandler->GetCurrentMap();
	iPhysicsBody* pBody = pMap->GetPhysicsWorld()->GetBody(asName);
	if (pBody == NULL) {
		Error("Could not find body '%s'!\n", asName.c_str());
		return 0;
	}
	return pBody->GetWorldPosition().x;
}
float __stdcall cLuxScriptHandler::GetBodyPosY(string& asName)
{
	cLuxMap* pMap = gpBase->mpMapHandler->GetCurrentMap();
	iPhysicsBody* pBody = pMap->GetPhysicsWorld()->GetBody(asName);
	if (pBody == NULL) {
		Error("Could not find body '%s'!\n", asName.c_str());
		return 0;
	}
	return pBody->GetWorldPosition().y;
}
float __stdcall cLuxScriptHandler::GetBodyPosZ(string& asName)
{
	cLuxMap* pMap = gpBase->mpMapHandler->GetCurrentMap();
	iPhysicsBody* pBody = pMap->GetPhysicsWorld()->GetBody(asName);
	if (pBody == NULL) {
		Error("Could not find body '%s'!\n", asName.c_str());
		return 0;
	}
	return pBody->GetWorldPosition().z;
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::MoveRopeToLength(string& asRopeName, float afLength, float afSpeedMul, float afMinSpeed, float afMaxSpeed)
{
	cLuxMap* pMap = gpBase->mpMapHandler->GetCurrentMap();
	iPhysicsWorld* pPhysicsWorld = pMap->GetPhysicsWorld();

	iPhysicsRope* pRope = pPhysicsWorld->GetRope(asRopeName);
	if (pRope == NULL)
	{
		Error("Could not find rope '%s'!\n", asRopeName.c_str());
		return;
	}

	pRope->SetMotorWantedLength( cMath::Clamp( afLength, pRope->GetMinTotalLength(), pRope->GetMaxTotalLength() ) );
	pRope->SetMotorSpeedMul(afSpeedMul);
	pRope->SetMotorMinSpeed(-cMath::Abs(afMinSpeed));
	pRope->SetMotorMaxSpeed(cMath::Abs(afMaxSpeed));
	pRope->SetMotorActive(true);
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::MoveRopeToState(string& asRopeName, float afState, float afSpeedMul, float afMinSpeed, float afMaxSpeed)
{
	cLuxMap* pMap = gpBase->mpMapHandler->GetCurrentMap();
	iPhysicsWorld* pPhysicsWorld = pMap->GetPhysicsWorld();

	iPhysicsRope* pRope = pPhysicsWorld->GetRope(asRopeName);
	if (pRope == NULL)
	{
		Error("Could not find rope '%s'!\n", asRopeName.c_str());
		return;
	}

	afState = cMath::Clamp(afState, 0.0f, 1.0f);

	const float fMin = pRope->GetMinTotalLength();
	const float fMax = pRope->GetMaxTotalLength();
	const float fWantedLength = fMin + (fMax - fMin) * afState;

	pRope->SetMotorWantedLength(fWantedLength);
	pRope->SetMotorSpeedMul(afSpeedMul);
	pRope->SetMotorMinSpeed(-cMath::Abs(afMinSpeed));
	pRope->SetMotorMaxSpeed(cMath::Abs(afMaxSpeed));
	pRope->SetMotorActive(true);
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::InteractConnectPropWithRope(	string& asName, string& asPropName, string& asRopeName, bool abInteractOnly, 
																float afSpeedMul,float afMinSpeed, float afMaxSpeed,
																bool abInvert, int alStatesUsed)
{
	cLuxMap *pMap = gpBase->mpMapHandler->GetCurrentMap();
	iPhysicsWorld *pPhysicsWorld = pMap->GetPhysicsWorld();

	iLuxProp *pProp = ToProp(GetEntity(asPropName, eLuxEntityType_Prop, -1));
	if(pProp==NULL) return;
	
    iPhysicsRope *pRope = pPhysicsWorld->GetRope(asRopeName);
	if(pRope == NULL)
	{
		Error("Could not find rope '%s'!\n", asRopeName.c_str());
		return;
	}
	
	cLuxInteractConnection_Rope *pConnection = hplNew(cLuxInteractConnection_Rope, (asName, pProp,pRope, afSpeedMul,
														-cMath::Abs(afMinSpeed), cMath::Abs(afMaxSpeed),
														abInvert, alStatesUsed));
	pConnection->SetInteractionOnly(abInteractOnly);

	pProp->AddInteractConnection(pConnection);
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::InteractConnectPropWithMoveObject(	string& asName, string& asPropName, string& asMoveObjectName, bool abInteractOnly,
																		bool abInvert, int alStatesUsed)
{
	iLuxProp *pProp = ToProp(GetEntity(asPropName, eLuxEntityType_Prop, -1));
	if(pProp==NULL) return;

	cLuxProp_MoveObject *pSwingDoor = ToMoveObject(GetEntity(asMoveObjectName, eLuxEntityType_Prop, eLuxPropType_MoveObject));
	if(pSwingDoor==NULL) return;

	cLuxInteractConnection_MoveObject *pConnection = hplNew(cLuxInteractConnection_MoveObject, (asName, pProp, pSwingDoor, abInvert, alStatesUsed));
	pConnection->SetInteractionOnly(abInteractOnly);

	pProp->AddInteractConnection(pConnection);
}

//-----------------------------------------------------------------------

void __stdcall cLuxScriptHandler::ConnectEntities(string& asName, string& asMainEntity, string& asConnectEntity, bool abInvertStateSent, int alStatesUsed, string& asCallbackFunc)
{
	iLuxEntity *pMainEntity = GetEntity(asMainEntity, eLuxEntityType_LastEnum, -1);
	if(pMainEntity==NULL) return;	

	iLuxEntity *pConnectEntity = GetEntity(asConnectEntity, eLuxEntityType_LastEnum, -1);
	if(pConnectEntity==NULL) return;

	pMainEntity->AddConnection(asName,pConnectEntity, abInvertStateSent, alStatesUsed, asCallbackFunc);
}

//-----------------------------------------------------------------------

/*void __stdcall cLuxScriptHandler::CreateRope(string& asName, 
											string& asStartArea, string& asEndArea, 
											string& asStartBody, string& asEndBody,
											float afMinTotalLength, float afMaxTotalLength,
											float afSegmentLength, float afDamping,
											float afStrength, float afStiffness,
											string& asMaterial, float afRadius,
											float afLengthTileAmount, float afLengthTileSize,
											string& asSound,
											float afSoundStartSpeed, float afSoundStopSpeed,
											bool abAutoMove, float afAutoMoveAcc, float afAutoMoveMaxSpeed)
{
	iLuxArea *pStartArea =	ToArea(GetEntity(asStartArea, eLuxEntityType_Area, -1));
	iLuxArea *pEndArea =	ToArea(GetEntity(asEndArea, eLuxEntityType_Area, -1));

	if(pStartArea==NULL || pEndArea==NULL) return;

	cLuxMap *pMap = gpBase->mpMapHandler->GetCurrentMap();
	iPhysicsWorld *pPhysicsWorld = pMap->GetPhysicsWorld();
	cResources *pResources = gpBase->mpEngine->GetResources();

	iPhysicsRope *pRope = pPhysicsWorld->CreateRope(asName, pStartArea->GetPosition(), pEndArea->GetPosition());

	pRope->SetMinTotalLength(afMinTotalLength);
	pRope->SetMaxTotalLength(afMaxTotalLength);
	pRope->SetSegmentLength(afSegmentLength);
	pRope->SetDamping(afDamping);
	pRope->SetStrength(afStrength);
	pRope->SetStiffness(afStiffness);
	pRope->SetMotorSound(asSound);
	pRope->SetMotorSoundStartSpeed(afSoundStartSpeed);
	pRope->SetMotorSoundStopSpeed(afSoundStopSpeed);
	pRope->SetAutoMoveActive(abAutoMove);
	pRope->SetAutoMoveAcc(afAutoMoveAcc);
	pRope->SetAutoMoveMaxSpeed(afAutoMoveMaxSpeed);

	pRope->SetUniqueID(mlRopeIdCount++);

	//Log("Total Length: %f\n", pRope->GetTotalLength());
	
	//////////////////////////
	//Create graphical entity

	int lMaxSegments = (int)(afMaxTotalLength / afSegmentLength)+4;
	cRopeEntity *pRopeGfx = pMap->GetWorld()->CreateRopeEntity(asName, pRope, lMaxSegments);

	pRopeGfx->SetMaterial(pResources->GetMaterialManager()->CreateMaterial(asMaterial));
	pRopeGfx->SetRadius(afRadius);
	pRopeGfx->SetLengthTileAmount(afLengthTileAmount);
	pRopeGfx->SetLengthTileSize(afLengthTileSize);

	pRopeGfx->SetUniqueID(mlRopeIdCount++);

	//////////////////////////
	//Start body attachment
	if(asStartBody != "")
	{
		iPhysicsBody *pBody = pPhysicsWorld->GetBody(asStartBody);
		if(pBody!=NULL)
		{
			pRope->SetAttachedStartBody(pBody);
			pRope->GetStartParticle()->SetInvMass(1.0f);
		}
		else
		{
			Warning("Could not find body '%s'", asStartBody.c_str());
		}
	}

	//////////////////////////
	//End body attachment
	if(asEndBody != "")
	{
		iPhysicsBody *pBody = pPhysicsWorld->GetBody(asEndBody);
		if(pBody!=NULL)
		{
			pRope->SetAttachedEndBody(pBody);
		}
		else
		{
			Warning("Could not find body '%s'", asEndBody.c_str());
		}
	}

	
}*/

//-----------------------------------------------------------------------

float __stdcall cLuxScriptHandler::ScriptSin(float afX)
{
	return sinf(afX);
}

float __stdcall cLuxScriptHandler::ScriptCos(float afX)
{
	return cosf(afX);
}

float __stdcall cLuxScriptHandler::ScriptTan(float afX)
{
	return tanf(afX);
}

float __stdcall cLuxScriptHandler::ScriptAsin(float afX)
{
	return asinf(afX);
}

float __stdcall cLuxScriptHandler::ScriptAcos(float afX)
{
	return acosf(afX);
}

float __stdcall cLuxScriptHandler::ScriptAtan(float afX)
{
	return atanf(afX);
}

float __stdcall cLuxScriptHandler::ScriptAtan2(float afX, float afY)
{
	return atan2f(afX, afY);
}

float __stdcall cLuxScriptHandler::ScriptSqrt(float afX)
{
	return sqrtf(afX);
}

float __stdcall cLuxScriptHandler::ScriptPow(float afBase, float afExp)
{
	return powf(afBase, afExp);
}

float __stdcall cLuxScriptHandler::ScriptMin(float afA, float afB)
{
	return cMath::Min(afA, afB);
}

float __stdcall cLuxScriptHandler::ScriptMax(float afA, float afB)
{
	return cMath::Max(afA, afB);
}

float __stdcall cLuxScriptHandler::ScriptClamp(float afX, float afMin, float afMax)
{
	return cMath::Clamp(afX, afMin, afMax);
}

float __stdcall cLuxScriptHandler::ScriptAbs(float afX)
{
	return cMath::Abs(afX);
}

float __stdcall cLuxScriptHandler::ScriptDist3D(float afX1, float afY1, float afZ1, float afX2, float afY2, float afZ2)
{
	return cMath::Vector3Dist(cVector3f(afX1, afY1, afZ1), cVector3f(afX2, afY2, afZ2));
}
float __stdcall cLuxScriptHandler::ScriptDist2D(float afX1, float afY1, float afX2, float afY2)
{
	return cMath::Vector2Dist(cVector2f(afX1, afY1), cVector2f(afX2, afY2));
}
float __stdcall cLuxScriptHandler::ScriptDist3DSqr(float afX1, float afY1, float afZ1, float afX2, float afY2, float afZ2)
{
	return cMath::Vector3DistSqr(cVector3f(afX1, afY1, afZ1), cVector3f(afX2, afY2, afZ2));
}
float __stdcall cLuxScriptHandler::ScriptDist2DSqr(float afX1, float afY1, float afX2, float afY2)
{
	return cMath::Vector2DistSqr(cVector2f(afX1, afY1), cVector2f(afX2, afY2));
}

//-----------------------------------------------------------------------

float __stdcall cLuxScriptHandler::ScriptDegToRad(float afX)
{
	return cMath::ToRad(afX);
}
float __stdcall cLuxScriptHandler::ScriptRadToDeg(float afX)
{
	return cMath::ToDeg(afX);
}

//-----------------------------------------------------------------------

float __stdcall cLuxScriptHandler::GetYawFromTwoPoints(	float afStartX, float afStartZ,
														float afTargetX, float afTargetZ)
{
	const cVector3f vStart(afStartX, 0, afStartZ);
	const cVector3f vTarget(afTargetX, 0, afTargetZ);

	if ((vTarget - vStart).SqrLength() <= kEpsilonf * kEpsilonf)
		return 0.0f;

	const cVector3f vAngles = cMath::GetAngleFromPoints3D(vStart, vTarget);

	return cMath::ToDeg(cMath::GetAngleDistanceRad(0.0f, vAngles.y));
}

float __stdcall cLuxScriptHandler::GetPitchFromTwoPoints(	float afStartX, float afStartY, float afStartZ,
															float afTargetX, float afTargetY, float afTargetZ)
{
	const cVector3f vStart(afStartX, afStartY, afStartZ);
	const cVector3f vTarget(afTargetX, afTargetY, afTargetZ);

	if ((vTarget - vStart).SqrLength() <= kEpsilonf * kEpsilonf)
		return 0.0f;

	const cVector3f vAngles = cMath::GetAngleFromPoints3D(vStart, vTarget);

	return cMath::ToDeg(cMath::GetAngleDistanceRad(0.0f, vAngles.x));
}

//-----------------------------------------------------------------------

int __stdcall cLuxScriptHandler::ScriptStringToInt(string& asString)
{
	return cString::ToInt(asString.c_str(), 0);
}

float __stdcall cLuxScriptHandler::ScriptStringToFloat(string& asString)
{
	return cString::ToFloat(asString.c_str(), 0);
}

bool __stdcall cLuxScriptHandler::ScriptStringToBool(string& asString)
{
	return cString::ToBool(asString.c_str(), false);
}

//-----------------------------------------------------------------------

bool __stdcall cLuxScriptHandler::IsKeyDown(string& asKey)
{
	cInput* pInp = gpBase->mpEngine->GetInput();

	if (pInp->GetKeyboard())
	{
		eKey key = pInp->GetKeyboard()->StringToKey(asKey);
		if (key != eKey_LastEnum)
			return pInp->GetKeyboard()->KeyIsDown(key);
	}

	if (pInp->GetMouse())
	{
		eMouseButton button = pInp->GetMouse()->StringToButton(asKey);
		if (button != eMouseButton_LastEnum)
			return pInp->GetMouse()->ButtonIsDown(button);
	}

	eGamepadButton padButton = iGamepad::StringToButton(asKey);
	if (padButton != eGamepadButton_LastEnum)
	{
		for (int j = 0; j < pInp->GetGamepadNum(); ++j)
		{
			iGamepad* pPad = pInp->GetGamepad(j);
			if (pPad && pPad->ButtonIsDown(padButton))
				return true;
		}
	}

	return false;
}

//-----------------------------------------------------------------------

float __stdcall cLuxScriptHandler::GetPlayTime()
{
	return gpBase->mpPlayTimeTracker->GetPlayTime();
}

//-----------------------------------------------------------------------

int __stdcall cLuxScriptHandler::GetLocalTimeSeconds()
{
	return cPlatform::GetDate().seconds;
}
int __stdcall cLuxScriptHandler::GetLocalTimeMinutes()
{
	return cPlatform::GetDate().minutes;
}
int __stdcall cLuxScriptHandler::GetLocalTimeHours()
{
	return cPlatform::GetDate().hours;
}

//-----------------------------------------------------------------------

float __stdcall cLuxScriptHandler::ColorHexToRed(string& asHexColor) {
	return cColor::FromHex(asHexColor).r;
}
float __stdcall cLuxScriptHandler::ColorHexToGreen(string& asHexColor) {
	return cColor::FromHex(asHexColor).g;
}
float __stdcall cLuxScriptHandler::ColorHexToBlue(string& asHexColor) {
	return cColor::FromHex(asHexColor).b;
}
float __stdcall cLuxScriptHandler::ColorHexToAlpha(string& asHexColor) {
	return cColor::FromHex(asHexColor).a;
}

string gsCol;
string& __stdcall cLuxScriptHandler::ColorToHexRGBA(float afR, float afG, float afB, float afA){
	gsCol = cColor::ToHex(cColor(afR, afG, afB, afA));
	return gsCol;
}
string& __stdcall cLuxScriptHandler::ColorToHexRGB(float afR, float afG, float afB) {
	gsCol = cColor::ToHex(cColor(afR, afG, afB, 1.0f));
	return gsCol;
}
string& __stdcall cLuxScriptHandler::FloatToHexRGBA(float afX) {
	gsCol = cColor::ToHex(cColor(afX, afX, afX, afX));
	return gsCol;
}
string& __stdcall cLuxScriptHandler::FloatToHexRGB(float afX) {
	gsCol = cColor::ToHex(cColor(afX, afX, afX, 1.0f));
	return gsCol;
}
//-----------------------------------------------------------------------


