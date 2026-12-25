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

#include "LuxDebugHandler.h"

#include "LuxMap.h"
#include "LuxPlayer.h"
#include "LuxPlayerHands.h"
#include "LuxPlayerHelpers.h"
#include "LuxMapHandler.h"
#include "LuxInputHandler.h"
#include "LuxMoveState_Normal.h"
#include "LuxSaveHandler.h"
#include "LuxPlayerState.h"
#include "LuxEntity.h"
#include "LuxJournal.h"
#include "LuxConfigHandler.h"
#include "LuxSavedGame.h"
#include "LuxInsanityHandler.h"
#include "LuxHelpFuncs.h"
#include "LuxAreaNodes.h"
#include "LuxConfigHandler.h"
#include "LuxGlobalDataHandler.h"
#include "LuxInventory.h"
#include "LuxLoadScreenHandler.h"

#include "scene/RenderableContainer_DynBoxTree.h"
#include "graphics/MaterialType_BasicTranslucent.h"


 //////////////////////////////////////////////////////////////////////////
 // STATIC FUNCTIONS
 //////////////////////////////////////////////////////////////////////////

 //-----------------------------------------------------------------------

static void LogMessageCallback(eLogOutputType aType, const char* asMessage)
{
	if (aType == eLogOutputType_Normal) return;

	gpBase->mpDebugHandler->AddErrorOrWarningMessage(cString::To16Char(asMessage));
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// CONSTRUCTORS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

cLuxDebugHandler::cLuxDebugHandler() : iLuxUpdateable("LuxDebugHandler")
{
	///////////////////////////////
	//Setup GUI stuff
	mpGui = gpBase->mpEngine->GetGui();

	mpGuiSkin = mpGui->CreateSkin(gpBase->mpConfigHandler->msLoadDebugMenuSkin, gpBase->GetSkinScaleMul());

	mpGuiSet = mpGui->CreateSet("DebugHandler", mpGuiSkin);
	mpGuiSet->SetDrawPriority(gpBase->mpGameDebugSet->GetDrawPriority() + 1);
	gpBase->mpGameDebugSet->SetSkin(mpGuiSkin);

	mpInspectMeshEntity = NULL;

	mpCBPlayerStarts = NULL;

	msCurrentFilePath = _W("");
	msScriptFileFullPath = _W("");

	mbWindowActive = false;

	mbFastForward = false;
	mbSlowMotion = false;
	mpCBFastForward = NULL;
	mpCBSlowMotion = NULL;
}

//-----------------------------------------------------------------------

cLuxDebugHandler::~cLuxDebugHandler()
{
	SetLogMessageCallback(NULL);
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// PUBLIC METHODS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

void cLuxDebugHandler::LoadUserConfig()
{
	////////////////////
	// DEBUG!!!
	//cRendererDeferred::SetOcclusionTest(false);

	//////////////////////
	//Load from config
	mbShowFPS = gpBase->mpUserConfig->GetBool("Debug", "ShowFPS", true);
	mbShowSoundPlaying = gpBase->mpUserConfig->GetBool("Debug", "ShowSoundPlaying", true);
	mbShowGameInfo = gpBase->mpUserConfig->GetBool("Debug", "ShowGameInfo", true);
	mbShowPlayerInfo = gpBase->mpUserConfig->GetBool("Debug", "ShowPlayerInfo", true);
	mbShowEntityInfo = gpBase->mpUserConfig->GetBool("Debug", "ShowEntityInfo", true);
	mbShowDebugMessages = gpBase->mpUserConfig->GetBool("Debug", "ShowDebugMessages", true);
	mbShowErrorMessages = gpBase->mpUserConfig->GetBool("Debug", "ShowErrorsAndWarnings", false);
	mbScriptDebugOn = gpBase->mpUserConfig->GetBool("Debug", "ScriptDebugOn", false);
	mbInspectionMode = gpBase->mpUserConfig->GetBool("Debug", "InspectionMode", false);
	mbDisableFlashBacks = gpBase->mpUserConfig->GetBool("Debug", "DisableFlashBacks", false);
	mbDrawPhysics = gpBase->mpUserConfig->GetBool("Debug", "DrawPhysics", false);
	mbResetOnMapLoad = gpBase->mpUserConfig->GetBool("Debug", "ResetGameOnMapReload", true);

	mbReloadFromCurrentPosition = gpBase->mpUserConfig->GetBool("Debug", "ReloadFromCurrentPosition", true);

	mbAllowQuickSave = gpBase->mpUserConfig->GetBool("Debug", "AllowQuickSave", false);

	/////////////////////////////////////////
	// Set callback for message
	SetLogMessageCallback(LogMessageCallback);

	//////////////////////
	//Create the debug window
	CreateGuiWindow();
}

void cLuxDebugHandler::SaveUserConfig()
{
	gpBase->mpUserConfig->SetBool("Debug", "ShowFPS", mbShowFPS);
	gpBase->mpUserConfig->SetBool("Debug", "ShowSoundPlaying", mbShowSoundPlaying);
	gpBase->mpUserConfig->SetBool("Debug", "ShowGameInfo", mbShowGameInfo);
	gpBase->mpUserConfig->SetBool("Debug", "ShowPlayerInfo", mbShowPlayerInfo);
	gpBase->mpUserConfig->SetBool("Debug", "ShowEntityInfo", mbShowEntityInfo);
	gpBase->mpUserConfig->SetBool("Debug", "ShowDebugMessages", mbShowDebugMessages);
	gpBase->mpUserConfig->SetBool("Debug", "ShowErrorsAndWarnings", mbShowErrorMessages);
	gpBase->mpUserConfig->SetBool("Debug", "ScriptDebugOn", mbScriptDebugOn);
	gpBase->mpUserConfig->SetBool("Debug", "InspectionMode", mbInspectionMode);
	gpBase->mpUserConfig->SetBool("Debug", "DisableFlashBacks", mbDisableFlashBacks);
	gpBase->mpUserConfig->SetBool("Debug", "DrawPhysics", mbDrawPhysics);
	gpBase->mpUserConfig->SetBool("Debug", "ResetGameOnMapReload", mbResetOnMapLoad);
	gpBase->mpUserConfig->SetBool("Debug", "ReloadFromCurrentPosition", mbReloadFromCurrentPosition);

	gpBase->mpUserConfig->SetBool("Debug", "AllowQuickSave", mbAllowQuickSave);
}

//-----------------------------------------------------------------------

void cLuxDebugHandler::OnStart()
{
	//////////////////////
	//Init the gui
	gpBase->mpMapHandler->GetViewport()->AddGuiSet(mpGuiSet);
	mpGuiSet->SetActive(false);
}

//-----------------------------------------------------------------------


void cLuxDebugHandler::Reset()
{
	mbFirstUpdateOnMap = false;
	mpInspectMeshEntity = NULL;
}

//-----------------------------------------------------------------------

static tString gsTemp;
static const char* GetSpaces(int alAmount)
{
	gsTemp.resize(alAmount, ' ');
	return gsTemp.c_str();
}

static void PrintContainerNode(iRenderableContainerNode* apNode, int alLevel)
{
	//apNode->UpdateBeforeUse();
	Log("%sNode %d Radius: %f Min: (%s) Max: (%s) Objects: %d\n", GetSpaces(alLevel), apNode, apNode->GetRadius(),
		apNode->GetMin().ToString().c_str(),
		apNode->GetMax().ToString().c_str(),
		apNode->GetObjectNum());

	tRenderableList* pObjList = apNode->GetObjectList();
	tRenderableListIt objIt = pObjList->begin();
	for (; objIt != pObjList->end(); ++objIt)
	{
		iRenderable* pObject = *objIt;

		//Log("%s -> '%s'\n", GetSpaces(alLevel), pObject->GetName().c_str());
	}

	tRenderableContainerNodeList* pList = apNode->GetChildNodeList();
	tRenderableContainerNodeListIt it = pList->begin();
	for (; it != pList->end(); ++it)
	{
		PrintContainerNode(*it, alLevel + 1);
	}
}

//-----------------------------------------------------------------------

void cLuxDebugHandler::Update(float afTimeStep)
{
	iCharacterBody* pCharBody = gpBase->mpPlayer->GetCharacterBody();

	if (mbFirstUpdateOnMap)// && mlTempCount>0)
	{
		mbFirstUpdateOnMap = false;

		//DEBUG:
		//gpBase->mpEngine->GetUpdater()->SetContainer("Journal");
		//gpBase->mpJournal->OpenNote(gpBase->mpJournal->GetNote(0));
		//gpBase->mpEngine->GetUpdater()->SetContainer("Inventory");

		cLuxMap* pMap = gpBase->mpMapHandler->GetCurrentMap();
		if (pMap)
		{
			iRenderableContainer* pContainer = pMap->GetWorld()->GetRenderableContainer(eWorldContainerType_Dynamic);
			//pContainer->UpdateBeforeRendering();
			//pContainer->GetRoot()->UpdateBeforeUse();
			//PrintContainerNode(pContainer->GetRoot(),0);
			//Log("Root objects: %d Root has childs: %d\n",pContainer->GetRoot()->GetObjectNum(), pContainer->GetRoot()->HasChildNodes()?1:0);

			if (pMap->GetScriptCompileFailed())
			{
				SetDebugWindowActive(true);
				ShowScriptOutputWindow(_W("Map"), pMap->GetScriptErrorMessage(), pMap->GetScriptFileFullPath());
				pMap->ClearScriptError();
			}
			else if (gpBase->mpInventory->GetScriptCompileFailed())
			{
				SetDebugWindowActive(true);
				ShowScriptOutputWindow(_W("Inventory"), gpBase->mpInventory->GetScriptErrorMessage(), gpBase->mpInventory->GetScriptFileFullPath());
				gpBase->mpInventory->ClearScriptError();
			}
			else if (gpBase->mpGlobalDataHandler->GetScriptCompileFailed())
			{
				SetDebugWindowActive(true);
				ShowScriptOutputWindow(_W("Global"), gpBase->mpGlobalDataHandler->GetScriptErrorMessage(), gpBase->mpGlobalDataHandler->GetScriptFileFullPath());
				gpBase->mpGlobalDataHandler->ClearScriptError();
			}
		}
	}
	mlTempCount++;

	//////////////////////////////
	if (mlTempCount > 30 && m_lstBatchMaps.empty() == false)
	{
		mlTempCount = 0;

		cLuxModelCache cache;
		cache.Create();

		tString sMap = m_lstBatchMaps.front();
		m_lstBatchMaps.pop_front();

		gpBase->Reset();
		gpBase->StartGame(sMap, "", "");

		cache.Destroy();
	}


	UpdateInspectionMeshEntity(afTimeStep);
	UpdateMessages(afTimeStep);
}

//-----------------------------------------------------------------------

void cLuxDebugHandler::OnMapEnter(cLuxMap* apMap)
{
	mbFirstUpdateOnMap = true;
	mlTempCount = 0;
	mpInspectMeshEntity = NULL;

	if (mpCBPlayerStarts)
	{
		mpCBPlayerStarts->ClearItems();
		mpCBPlayerStarts->SetSelectedItem(-1);
		for (int i = 0; i < apMap->GetPlayerStartNodeNum(); ++i)
		{
			cLuxNode_PlayerStart* pNode = apMap->GetPlayerStartNode(i);

			mpCBPlayerStarts->AddItem(pNode->GetName());
		}
		if (apMap->GetPlayerStartNodeNum() > 0) mpCBPlayerStarts->SetSelectedItem(0);
	}
}

//-----------------------------------------------------------------------

void cLuxDebugHandler::OnMapLeave(cLuxMap* apMap)
{
	mpInspectMeshEntity = NULL;

	if (mpCBPlayerStarts)
	{
		mpCBPlayerStarts->ClearItems();
		mpCBPlayerStarts->SetSelectedItem(-1);
	}
}

//-----------------------------------------------------------------------

void cLuxDebugHandler::SetDebugWindowActive(bool abActive)
{
	if (gpBase->mpConfigHandler->mbLoadDebugMenu == false) return;

	mbWindowActive = abActive;

	//////////////////
	// Active
	if (abActive)
	{
		Log("-------- Debug window open!\n");
		mpGui->SetFocus(mpGuiSet);
		mpGuiSet->SetActive(true);
		gpBase->mpInputHandler->ChangeState(eLuxInputState_Debug);

		gpBase->mpEngine->GetInput()->GetLowLevel()->LockInput(false);
		gpBase->mpEngine->GetInput()->GetLowLevel()->RelativeMouse(false);

	}
	//////////////////
	// Disabled
	else
	{
		Log("-------- Debug window closed!\n");
		mpGui->SetFocus(NULL);

		mpGuiSet->SetActive(false);
		gpBase->mpInputHandler->ChangeState(eLuxInputState_Game);

		gpBase->mpEngine->GetInput()->GetLowLevel()->LockInput(true);
		gpBase->mpEngine->GetInput()->GetLowLevel()->RelativeMouse(true);

	}
}

//-----------------------------------------------------------------------

static tString PixelFormatToString(ePixelFormat aFormat)
{
	switch (aFormat)
	{
	case ePixelFormat_Unknown:			return "Unknown";
	case ePixelFormat_Alpha:			return "Alpha";
	case ePixelFormat_Luminance:		return "Luminance";
	case ePixelFormat_LuminanceAlpha:	return "LuminanceALpha";
	case ePixelFormat_RGB:				return "RGB";
	case ePixelFormat_RGBA:				return "RGBA";
	case ePixelFormat_BGR:				return "BGR";
	case ePixelFormat_BGRA:				return "BGRA";
	case ePixelFormat_DXT1:				return "DXT1";
	case ePixelFormat_DXT2:				return "DXT2";
	case ePixelFormat_DXT3:				return "DXT3";
	case ePixelFormat_DXT4:				return "DXT4";
	case ePixelFormat_DXT5:				return "DXT5";
	case ePixelFormat_Depth16:			return "Depth16";
	case ePixelFormat_Depth24:			return "Depth24";
	case ePixelFormat_Depth32:			return "Depth32";
	case ePixelFormat_Alpha16:			return "Alpha16";
	case ePixelFormat_Luminance16:		return "Luminance16";
	case ePixelFormat_LuminanceAlpha16:	return "LuminanceAlpha16";
	case ePixelFormat_RGB16:			return "RGB16";
	case ePixelFormat_RGBA16:			return "RGBA16";
	case ePixelFormat_Alpha32:			return "Alpha32";
	case ePixelFormat_Luminance32:		return "Luminance32";
	case ePixelFormat_LuminanceAlpha32:	return "LuminanceAlpha32";
	case ePixelFormat_RGB32:			return "RGB32";
	case ePixelFormat_RGBA32:			return "RGBA32";
	}
	return "Unknown";
}

void cLuxDebugHandler::OnDraw(float afFrameTime)
{

	const float fScale = mpGuiSkin->GetScale();
	cVector3f vPos = cVector3f(5 * fScale, 5 * fScale, 10);
	cVector2f vFontSize = cMath::Min(14.0f * fScale, mpGuiSkin->GetFont(eGuiSkinFont_Default)->mvSize.y);
	iFontData* pFont = mpGuiSkin->GetFont(eGuiSkinFont_Default)->mpFont;
	if (!pFont) pFont = gpBase->mpDefaultFont;
	cColor fontColor = cColor(1, 1);

	int lDebugLine = 0;
	auto advanceLine = [&]() 
	{
		vPos.y += (vFontSize.y * 1.05f); 
		lDebugLine++;
		float fCol = (lDebugLine % 2 == 0) ? 1.0f : 0.75f;
		fontColor = cColor(fCol,1);
	};

	////////////////////
	// FPS
	if (mbShowFPS)
	{
		gpBase->mpGameDebugSet->DrawFont(	pFont, vPos, vFontSize, fontColor,
											_W("FrameTime: %.1fms FPS: %.1f StepSize: 1/%d\n"), 
											gpBase->mpEngine->GetAvgFrameTimeInMS(), 
											gpBase->mpEngine->GetFPS(), 
											(int)((1.0f / gpBase->mpEngine->GetStepSize()) + 0.5f));
		
		advanceLine();
	}

	////////////////////
	// Messages
	if (mbShowDebugMessages || mbShowErrorMessages)
	{
		cVector3f vPos;
		vPos.x = 5 * fScale;
		vPos.y = gpBase->mpEngine->GetGraphics()->GetLowLevel()->GetScreenSizeFloat().y - (40 * fScale);
		vPos.z = 10;

		for (tLuxDebugMessageListIt it = mlstMessages.begin(); it != mlstMessages.end(); ++it)
		{
			cLuxDebugMessage& debugMessage = *it;
			gpBase->mpGameDebugSet->DrawFont(debugMessage.msText, pFont, vPos, vFontSize, fontColor);
			vPos.y -= vFontSize.y * 1.05f;
		}
	}

	////////////////////
	// Game Info
	if (mbShowGameInfo)
	{
		const cVector2f vScreenSize = gpBase->mpEngine->GetGraphics()->GetLowLevel()->GetScreenSizeFloat();

		const float fLineSizeY = vFontSize.y * 1.05f;
		const float fColumnSizeX = 220.0f * fScale; // enough?
		const float fVarsY = (5.0f * fScale) + fLineSizeY * 1.25f;

		int lValuesPerColumn = cMath::Max(1, (int)((vScreenSize.y - fVarsY - (10.0f * fScale)) / fLineSizeY) - 1);

		const tLuxScriptVarMap& globalVars = gpBase->mpGlobalDataHandler->GetVars();

		cLuxMap* pMap = gpBase->mpMapHandler->GetCurrentMap();
		const tLuxScriptVarMap* pLocalVars = pMap ? &pMap->GetVars() : NULL;

		////////////////////
		// Columns based on vars num
		auto getColumnCount = [&](const tLuxScriptVarMap& aVars)
		{
			if (aVars.empty()) return 1;
			return ((int)aVars.size() + lValuesPerColumn - 1) / lValuesPerColumn;
		};

		const int lGlobalColumns = getColumnCount(globalVars);
		const int lLocalColumns = pLocalVars ? getColumnCount(*pLocalVars) : 0;
		const int lTotalColumns = lGlobalColumns + lLocalColumns;

		const float fGlobalX = vScreenSize.x - (10.0f * fScale) - (lGlobalColumns * fColumnSizeX);
		const float fLocalX = fGlobalX - (lLocalColumns * fColumnSizeX);

		////////////////////
		// Difficulty
		{
			cColor cCol = cColor(1, 1);
			tWString sDifficulty = _W("N/A");

			switch (gpBase->GetDifficulty())
			{
			case eLuxDifficultyLevel_Easy:
				cCol = cColor(0.3f, 1.0f, 1.0f, 1.0f);
				sDifficulty = _W("Easy");
				break;

			case eLuxDifficultyLevel_Normal:
				cCol = cColor(1.0f, 1.0f, 0.3f, 1.0f);
				sDifficulty = _W("Normal");
				break;

			case eLuxDifficultyLevel_Hard:
				cCol = cColor(1.0f, 0.3f, 0.3f, 1.0f);
				sDifficulty = _W("Hard");
				break;
			}

			cVector3f vGamePos(fGlobalX, (5.0f * fScale), 10);

			gpBase->mpGameDebugSet->DrawFont(	pFont, vGamePos, vFontSize, cCol,
												_W("Difficulty: %ls (%d)"), sDifficulty.c_str(), 
												(int)gpBase->GetDifficulty());
		}

		////////////////////
		// Variable columns
		int lLine = 0;

		auto drawVarColumns = [&](const tLuxScriptVarMap& aVars, float afStartX, const tWString& asTitle, const cColor& aHeaderColor)
		{
			const int lColumnCount = getColumnCount(aVars);
			tLuxScriptVarMap::const_iterator it = aVars.begin();

			for (int lColumn = 0; lColumn < lColumnCount; ++lColumn)
			{
				cVector3f vDrawPos(afStartX + (lColumn * fColumnSizeX), fVarsY, 10);

				if (lColumn == 0)
				{
					gpBase->mpGameDebugSet->DrawFont(	pFont, vDrawPos, vFontSize, aHeaderColor,
														_W("%ls (%d):"), asTitle.c_str(), (int)aVars.size());
				}
				else
				{
					gpBase->mpGameDebugSet->DrawFont(	pFont, vDrawPos, vFontSize, aHeaderColor,
														_W("%ls (cont.):"), asTitle.c_str());
				}

				vDrawPos.y += fLineSizeY;

				for (int lRow = 0; lRow < lValuesPerColumn && it != aVars.end(); ++lRow, ++it)
				{
					const cLuxScriptVar& var = it->second;

					gpBase->mpGameDebugSet->DrawFont(	pFont, vDrawPos, vFontSize, 
														cColor((lLine % 2 == 0) ? 1.0f : 0.75f, 1),
														_W("   %ls = \"%ls\""),
														cString::To16Char(var.msName).c_str(),
														cString::To16Char(var.msVal).c_str());

					vDrawPos.y += fLineSizeY;
					++lLine;
				}
			}
		};

		////////////////////
		// Draw
		if (pLocalVars)
			drawVarColumns(*pLocalVars, fLocalX, _W("Local Vars"), cColor(0.65f, 1.0f, 0.7f, 1.0f));

		drawVarColumns(globalVars, fGlobalX, _W("Global Vars"), cColor(0.65f, 0.8f, 1.0f, 1.0f));
	}

	////////////////////
	// Player Info
	if (mbShowPlayerInfo)
	{
		cLuxPlayer* pPlayer = gpBase->mpPlayer;
		iCharacterBody* pCharBody = pPlayer->GetCharacterBody();

		gpBase->mpGameDebugSet->DrawFont(pFont, vPos, vFontSize, fontColor,
			_W("Position: %ls OnGround: %d Moved: %d Mass: %f ActiveSize: %d\n"), 
			cString::To16Char(pCharBody->GetPosition().ToString()).c_str(),
			pCharBody->IsOnGround(), pCharBody->GetMovedLastUpdate(),
			pCharBody->GetMass(),
			pCharBody->GetActiveSize());
		advanceLine();

		gpBase->mpGameDebugSet->DrawFont(pFont, vPos, vFontSize, fontColor,
			_W("MoveSpeed: %f, %f (%f) Mul: %f AvgSpeed: %f\n"), 
			pCharBody->GetMoveSpeed(eCharDir_Forward), 
			pCharBody->GetMoveSpeed(eCharDir_Right),
			pCharBody->GetVelocity(gpBase->mpEngine->GetStepSize()).Length(),
			pPlayer->GetInteractionMoveSpeedMul(),
			pPlayer->GetAvgSpeed());
		advanceLine();

		gpBase->mpGameDebugSet->DrawFont(pFont, vPos, vFontSize, fontColor,
			_W("Climbing: %d\n"), 
			pCharBody->IsClimbing());
		advanceLine();

		if (pPlayer->GetCurrentMoveState() == eLuxMoveState_Normal)
		{
			cLuxMoveState_Normal* pMoveNormal = static_cast<cLuxMoveState_Normal*>(pPlayer->GetCurrentMoveStateData());
			gpBase->mpGameDebugSet->DrawFont(pFont, vPos, vFontSize, fontColor,
				_W("Crouching: %d Running: %d MoveSpeedMul %f RunSpeedMul %f\n"), pMoveNormal->IsCrouching(), pMoveNormal->IsRunning(),
				pMoveNormal->GetMoveSpeedMul(), pMoveNormal->GetRunSpeedMul());
			advanceLine();
		}

		gpBase->mpGameDebugSet->DrawFont(pFont, vPos, vFontSize, fontColor,
			_W("ForceVel: %ls\n"), cString::To16Char(pCharBody->GetForceVelocity().ToString()).c_str());
		advanceLine();

		gpBase->mpGameDebugSet->DrawFont(	pFont, vPos, vFontSize, fontColor,
											_W("ExtLightLevel: %f FwdLightLevel: %f NormalLightLevel: %f\n"),
											pPlayer->GetHelperLightLevel()->GetExtendedLightLevel(),
											pPlayer->GetHelperLightLevel()->GetAverageForwardLightLevel(),
											pPlayer->GetHelperLightLevel()->GetNormalLightLevel());
		advanceLine();

		gpBase->mpGameDebugSet->DrawFont(pFont, vPos, vFontSize, fontColor,
			_W("Health: %f Sanity: %f FearOfDark: %f Terror: %f\n"), pPlayer->GetHealth(), pPlayer->GetSanity(), pPlayer->GetFear(eLuxPlayerFear_Darkness)->GetFear(), pPlayer->GetTerror());
		advanceLine();

		gpBase->mpGameDebugSet->DrawFont(pFont, vPos, vFontSize, fontColor,
			_W("Oil: %f Tinderboxes: %d"), pPlayer->GetLampOil(), pPlayer->GetTinderboxes());
		advanceLine();

		////////////////////
		// Lantern brightness
		{
			float fMul = pPlayer->GetHelperLantern()->GetLanternLightBrigthnessMul();
			const cColor col = (fMul > 1.0f) ? cColor(1.0f - (2.0f - fMul), fMul, 1.0f - (2.0f - fMul), 1.0f) : cColor(1.0f, fMul, fMul, 1.0f);
			gpBase->mpGameDebugSet->DrawFont(pFont, vPos, vFontSize, col, _W("LightSourceBrigthnessMul: %f"), fMul);
		}
		advanceLine();

		gpBase->mpGameDebugSet->DrawFont(pFont, vPos, vFontSize, fontColor,
			_W("State: %d\n"), pPlayer->GetCurrentState());
		advanceLine();

		tString sHandAnim = pPlayer->GetHands()->GetCurrentAnimation();
		cAnimationState* pAnim = pPlayer->GetHands()->GetHandsEntity()->GetAnimationStateFromName(sHandAnim);
		if (pAnim)
		{
			gpBase->mpGameDebugSet->DrawFont(pFont, vPos, vFontSize, fontColor,
				_W("HandAnim: '%ls' Time: %f/%f\n"), cString::To16Char(sHandAnim).c_str(), pAnim->GetTimePosition(), pAnim->GetRelativeTimePosition());
			advanceLine();
		}


		eLuxMoveState moveState = pPlayer->GetCurrentMoveState();
		if (moveState == eLuxMoveState_Normal)
		{
			cLuxMoveState_Normal* pNormalMoveState = static_cast<cLuxMoveState_Normal*>(pPlayer->GetMoveStateData(moveState));

			float fBob = pNormalMoveState->GetHeadBobCount();
			gpBase->mpGameDebugSet->DrawFont(pFont, vPos, vFontSize, fontColor,
				_W("HeadBob: %f cos: %f sin: %f\n"), fBob, cos(fBob), sin(fBob));
			advanceLine();
		}

		gpBase->mpGameDebugSet->DrawFont(pFont, vPos, vFontSize, fontColor,
			_W("Sanity Between event time: %f AtLowSanityCount: %f\n"), gpBase->mpInsanityHandler->GetNewEventCount(), pPlayer->GetHelperSanity()->GetAtLowSanityCount());
		advanceLine();

		gpBase->mpGameDebugSet->DrawFont(pFont, vPos, vFontSize, fontColor,
			_W("Was detected this playthrough: %s\n"), gpBase->mpPlayer->GetGotDetected() ? _W("TRUE") : _W("FALSE"));

		advanceLine();

		vPos.y = pPlayer->GetStateData(pPlayer->GetCurrentState())->DrawDebug(gpBase->mpGameDebugSet, pFont, vFontSize, fontColor, vPos.y);
	}

	////////////////////
	// Entity Info
	if (mbShowEntityInfo)
	{
		cColor entityInfoColor = cColor(1.0, 0.9f, 0.9f, 1.0f);

		cLuxMap* pMap = gpBase->mpMapHandler->GetCurrentMap();
		cLuxEntityIterator entIt = pMap->GetEntityIterator();
		while (entIt.HasNext())
		{
			iLuxEntity* pEntity = entIt.Next();

			if (pEntity->IsActive())
				vPos.y = pEntity->DrawDebug(gpBase->mpGameDebugSet, pFont, vFontSize, entityInfoColor, vPos.y);
		}
	}

	////////////////////////
	// Sound playing
	if (mbShowSoundPlaying)
	{
		tStringVec vSoundNames;
		std::vector<cSoundEntry*> vEntries;

		cSoundHandler* pSoundHandler = gpBase->mpEngine->GetSound()->GetSoundHandler();
		cMusicHandler* pMusicHandler = gpBase->mpEngine->GetSound()->GetMusicHandler();

		//////////////////////////////
		//Music
		cMusicEntry* pMusic = pMusicHandler->GetCurrentSong();
		if (pMusic)
		{
			advanceLine();
			iSoundChannel* pChannel = pMusic->mpStream;
			gpBase->mpGameDebugSet->DrawFont(pFont, vPos, vFontSize, fontColor,
				_W("Music: '%ls' vol: %.2f playing: %d prio: %d elapsed: %.2f total time: %.2f %ls"),
				cString::To16Char(pChannel->GetData()->GetName()).c_str(),
				pChannel->GetVolume(),
				pChannel->IsPlaying(),
				pChannel->GetPriority(),
				pChannel->GetElapsedTime(),
				pChannel->GetTotalTime(),
				pChannel->IsBufferUnderrun() ? _W("*BUFFER UNDERRUN!!*") : _W("")
			);
			advanceLine();
		}

		//////////////////////////////
		//Sounds

		//Get names and entries
		tSoundEntryList* pEntryList = pSoundHandler->GetEntryList();
		for (tSoundEntryListIt it = pEntryList->begin(); it != pEntryList->end(); ++it)
		{
			cSoundEntry* pEntry = *it;
			iSoundChannel* pSound = pEntry->GetChannel();
			vSoundNames.push_back(pSound->GetData()->GetName());
			vEntries.push_back(pEntry);
		}

		//Draw number of sounds
		gpBase->mpGameDebugSet->DrawFont(pFont, vPos, vFontSize, fontColor, _W("Num of sounds: %d"), vSoundNames.size());
		advanceLine();

		//Iterate sound entries and names
		int lRow = 0, lCol = 0;
		for (int i = 0; i < (int)vSoundNames.size(); i++)
		{
			cSoundEntry* pEntry = vEntries[i];
			if (pEntry == NULL) {
				lRow = 4;
				lCol = 0;
				continue;
			}
			const float fLineHeight = vFontSize.y * 1.05f;
			const float fColumnWidth = 250.0f * fScale;

			cVector3f vSoundPos(
				vPos.x + (float)lCol * fColumnWidth,
				vPos.y + (float)lRow * fLineHeight,
				10
			);

			iSoundChannel* pChannel = pEntry->GetChannel();
			
			gpBase->mpGameDebugSet->DrawFont(
				pFont,
				vSoundPos,
				vFontSize,
				fontColor,
				_W("%ls%ls%ls(%.2f)(%d) (%.2f/%.2f)"),
				cString::To16Char(vSoundNames[i]).c_str(),
				pChannel->GetData()->IsStream() ? _W("*st*") : _W(""),
				pChannel->IsBufferUnderrun() ? _W("BUFFER UNDERRUN!!") : _W(""),
				pChannel->GetVolume(),
				pChannel->GetPriority(),
				pChannel->GetElapsedTime(),
				pChannel->GetTotalTime()
			);

			lCol++;
			if (lCol == 3)
			{
				lCol = 0;
				lRow++;
			}
		}
		if (vSoundNames.empty() == false)
		{
			for (int i = 0; i < lRow + 1; ++i)
				advanceLine();
		}
	}


	////////////////////////
	// InspectMode
	if (mbInspectionMode && mpInspectMeshEntity)
	{
		cGuiSet* pSet = gpBase->mpGameDebugSet;

		/////////////////////////////
		// Add text for the mesh entity
		cMaterial* pMaterial = mpInspectMeshEntity->GetMaterial();

		if (!pMaterial)
		{
			Error("(DEBUG INSPECTION): Material was NULL! Ent: '%ls'", cString::To16Char(mpInspectMeshEntity->GetName()).c_str());
			return;
		}

		pSet->DrawFont(pFont, vPos, vFontSize, fontColor, _W("EntityName: '%ls'"), cString::To16Char(mpInspectMeshEntity->GetName()).c_str());
		advanceLine();

		pSet->DrawFont(pFont, vPos, vFontSize, fontColor, _W("MaterialFile: '%ls'"), pMaterial->GetFullPath().c_str());
		advanceLine();

		pSet->DrawFont(pFont, vPos, vFontSize, fontColor, _W("---------------------"));
		advanceLine();

		if (pMaterial->GetType()->IsTranslucent()) {
			pSet->DrawFont(pFont, vPos, vFontSize, fontColor, _W("TranslucentShadowCaster: %d"), pMaterial->IsTranslucentShadowCaster());
			advanceLine();
		}

		for (int i = 0; i < eMaterialTexture_LastEnum; ++i)
		{
			iTexture* pTex = pMaterial->GetTexture((eMaterialTexture)i);
			if (pTex == NULL) continue;

			float fMemSize = ((float)pTex->GetMemorySize()) / (1024 * 1024);

			pSet->DrawFont(pFont, vPos, vFontSize, fontColor, _W(" %d size: %d x %d x %d mem: %.2fmb type: %ls file: '%ls'"),
				i, pTex->GetSize().x, pTex->GetSize().y, pTex->GetSize().z, fMemSize,
				cString::To16Char(PixelFormatToString(pTex->GetPixelFormat())).c_str(),
				pTex->GetFullPath().c_str());
			advanceLine();
		}
	}
}


//-----------------------------------------------------------------------

void cLuxDebugHandler::RenderSolid(cRendererCallbackFunctions* apFunctions)
{
	if (mbInspectionMode && mpInspectMeshEntity)
	{
		apFunctions->SetBlendMode(eMaterialBlendMode_None);
		apFunctions->SetDepthTest(true);
		apFunctions->SetDepthWrite(false);

		apFunctions->SetMatrix(mpInspectMeshEntity->GetModelMatrix(NULL));
		apFunctions->DrawWireFrame(mpInspectMeshEntity->GetVertexBuffer(), cColor(1, 1, 1, 1));
		apFunctions->SetMatrix(NULL);
	}
	if (mbDrawPhysics)
	{
		gpBase->mpMapHandler->GetCurrentMap()->GetPhysicsWorld()->RenderDebugGeometry(apFunctions->GetLowLevelGfx(), cColor(0.5f), 2, gpBase->mpPlayer->GetCamera()->GetFrustum());
	}
	if (mbShowPlayerInfo)
	{
		gpBase->mpPlayer->GetCharacterBody()->RenderSolid(apFunctions);
	}
	if (mbShowEntityInfo)
	{
		cLuxMap* pMap = gpBase->mpMapHandler->GetCurrentMap();
		cLuxEntityIterator entIt = pMap->GetEntityIterator();
		while (entIt.HasNext())
		{
			iLuxEntity* pEntity = entIt.Next();

			if (pEntity->IsActive())
			{
				if (pEntity->GetBodyNum() > 0)
				{
					iPhysicsBody* pPhysicsBody = pEntity->GetBody(0);

					if (pPhysicsBody)
					{
						iCharacterBody* pBody = pPhysicsBody->GetCharacterBody();

						if (pBody)
							pBody->RenderSolid(apFunctions);
					}
				}
			}
		}
	}
}

//-----------------------------------------------------------------------

void cLuxDebugHandler::AddErrorOrWarningMessage(const tWString& asText)
{
	if (mbShowErrorMessages == false) return;

	/////////////////////////////
	// Check if message exists
	for (tLuxDebugMessageListIt it = mlstMessages.begin(); it != mlstMessages.end(); ++it)
	{
		cLuxDebugMessage& debugMessage = *it;
		if (debugMessage.msText == asText) return;
	}

	/////////////////////////////
	// Add message
	cLuxDebugMessage debugMessage;
	debugMessage.mfCount = 4;
	debugMessage.msText = asText;
	mlstMessages.push_front(debugMessage);

	if (mlstMessages.size() > 100) mlstMessages.pop_back();
}

//-----------------------------------------------------------------------

void cLuxDebugHandler::AddMessage(const tWString& asText, bool abCheckForDuplicates)
{
	if (mbShowDebugMessages == false) return;

	/////////////////////////////
	// Check if message exists
	if (abCheckForDuplicates)
	{
		for (tLuxDebugMessageListIt it = mlstMessages.begin(); it != mlstMessages.end(); ++it)
		{
			cLuxDebugMessage& debugMessage = *it;
			if (debugMessage.msText == asText) return;
		}
	}

	/////////////////////////////
	// Add message
	cLuxDebugMessage debugMessage;
	debugMessage.mfCount = 4;
	debugMessage.msText = asText;
	mlstMessages.push_front(debugMessage);

	if (mlstMessages.size() > 100) mlstMessages.pop_back();
}

//-----------------------------------------------------------------------

void cLuxDebugHandler::SetDisableFlashbacks(bool abX)
{
	if (mbDisableFlashBacks == abX) return;
	mpCheckBoxDisableFlashbacks->SetChecked(abX);
}

//-----------------------------------------------------------------------

void cLuxDebugHandler::SetFastForward(bool abX)
{
	if (abX && mbSlowMotion)
		SetSlowMotion(false);

	if (mpCBFastForward)
		mpCBFastForward->SetChecked(abX, false);

	if (mbFastForward == abX) return;

	mbFastForward = abX;

	gpBase->mpEngine->SetSpeedMul(mbFastForward ? 2.5f : 1.0f);

	gpBase->mpEngine->GetSound()->GetSoundHandler()->SetGlobalSpeed(mbFastForward ? 2.5f : 1.0f, eSoundEntryType_All, eLuxGlobalVolumeType_DebugMenu);
}

void cLuxDebugHandler::SetSlowMotion(bool abX)
{
	if (abX && mbFastForward)
		SetFastForward(false);

	if (mpCBSlowMotion)
		mpCBSlowMotion->SetChecked(abX, false);

	if (mbSlowMotion == abX) return;

	mbSlowMotion = abX;

	gpBase->mpEngine->SetSpeedMul(mbSlowMotion ? 0.6f : 1.0f);

	gpBase->mpEngine->GetSound()->GetSoundHandler()->SetGlobalSpeed(mbSlowMotion ? 0.6f : 1.0f, eSoundEntryType_All, eLuxGlobalVolumeType_DebugMenu);
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// PRIVATE METHODS
//////////////////////////////////////////////////////////////////////////

static float gfMinT = 0;

//-----------------------------------------------------------------------

void cLuxDebugHandler::CheckLineObjectIntersection(iRenderable* apObject, const cVector3f& avStart, const cVector3f& avEnd, cBoundingVolume* apBV)
{
	cBoundingVolume* pObjectBV = apObject->GetBoundingVolume();

	if (cMath::CheckBVIntersection(*pObjectBV, *apBV) == false) return;

	float fT = 0;

	if (cMath::CheckPointInBVIntersection(avStart, *pObjectBV) == false)
	{
		if (cMath::CheckAABBLineIntersection(pObjectBV->GetMin(), pObjectBV->GetMax(), avStart, avEnd, NULL, &fT) == false) return;
		if (fT > gfMinT) return;
	}

	cMatrixf mtxInvModel = cMath::MatrixInverse(apObject->GetWorldMatrix());
	bool bIntersect = cMath::CheckLineTriVertexBufferIntersection(avStart, avEnd, mtxInvModel, apObject->GetVertexBuffer(), NULL, &fT, NULL, true);
	if (bIntersect == false || fT > gfMinT) return;

	gfMinT = fT;
	mpInspectMeshEntity = static_cast<cSubMeshEntity*>(apObject);
}

//-----------------------------------------------------------------------

void cLuxDebugHandler::IterateRenderableNode(iRenderableContainerNode* apNode, const cVector3f& avStart, const cVector3f& avEnd, cBoundingVolume* apBV)
{
	apNode->UpdateBeforeUse();

	if (apNode->GetParent() != NULL)
	{
		if (cMath::CheckAABBIntersection(apNode->GetMin(), apNode->GetMax(), apBV->GetMin(), apBV->GetMax()) == false) return;

		if (cMath::CheckPointInAABBIntersection(avStart, apNode->GetMin(), apNode->GetMax()) == false)
		{
			float fT = 0;
			if (cMath::CheckAABBLineIntersection(apNode->GetMin(), apNode->GetMax(), avStart, avEnd, NULL, &fT) == false) return;
			if (fT > gfMinT) return;
		}
	}

	/////////////////////////////
	//Iterate objects
	if (apNode->HasObjects())
	{
		tRenderableListIt it = apNode->GetObjectList()->begin();
		for (; it != apNode->GetObjectList()->end(); ++it)
		{
			iRenderable* pObject = *it;
			if (pObject->GetRenderType() != eRenderableType_SubMesh) continue;

			CheckLineObjectIntersection(pObject, avStart, avEnd, apBV);
		}
	}

	////////////////////////
	//Iterate children
	if (apNode->HasChildNodes())
	{
		tRenderableContainerNodeListIt childIt = apNode->GetChildNodeList()->begin();
		for (; childIt != apNode->GetChildNodeList()->end(); ++childIt)
		{
			iRenderableContainerNode* pChildNode = *childIt;
			IterateRenderableNode(pChildNode, avStart, avEnd, apBV);
		}
	}
}

//-----------------------------------------------------------------------



void cLuxDebugHandler::UpdateInspectionMeshEntity(float afTimeStep)
{
	if (mbInspectionMode == false) return;

	/////////////////////////////
	// Set up line
	cCamera* pCam = gpBase->mpPlayer->GetCamera();
	cVector3f vStart = pCam->GetPosition();
	cVector3f vEnd = vStart + pCam->GetForward() * 15;

	cBoundingVolume lineBV;
	lineBV.SetLocalMinMax(cMath::Vector3Min(vStart, vEnd), cMath::Vector3Max(vStart, vEnd));

	/////////////////////////////
	// Set up variables
	gfMinT = 9999.0f;
	mpInspectMeshEntity = NULL;

	/////////////////////////////
	// Get Containers
	cWorld* pWorld = gpBase->mpMapHandler->GetCurrentMap()->GetWorld();
	iRenderableContainer* pContainers[2] = {
		pWorld->GetRenderableContainer(eWorldContainerType_Dynamic),
		pWorld->GetRenderableContainer(eWorldContainerType_Static),
	};

	/////////////////////////////
	// Search nodes in containers
	for (int i = 0; i < 2; ++i)
	{
		pContainers[i]->UpdateBeforeRendering();
		IterateRenderableNode(pContainers[i]->GetRoot(), vStart, vEnd, &lineBV);
	}
}

//-----------------------------------------------------------------------

void cLuxDebugHandler::UpdateMessages(float afTimeStep)
{
	for (tLuxDebugMessageListIt it = mlstMessages.begin(); it != mlstMessages.end();)
	{
		cLuxDebugMessage& debugMessage = *it;
		debugMessage.mfCount -= afTimeStep;
		if (debugMessage.mfCount <= 0)
		{
			it = mlstMessages.erase(it);
		}
		else
		{
			++it;
		}
	}
}

//-----------------------------------------------------------------------

void cLuxDebugHandler::CreateScriptOutputWindow()
{
	if (gpBase->mpConfigHandler->mbLoadDebugMenu == false) return;

	const float fScale = mpGuiSkin->GetScale();

	//////////////////////////
	//Set up variables
	cWidgetCheckBox* pCheckBox = NULL;
	cWidgetButton* pButton = NULL;
	cWidgetComboBox* pComboBox = NULL;
	cWidgetLabel* pLabel = NULL;
	cWidgetGroup* pGroup = NULL;
	cWidgetSlider* pSlider = NULL;

	cVector3f vGroupPos = 0;
	cVector2f vGroupSize = 0;

	///////////////////////////
	//Window
	cVector2f vSize = cVector2f(700, 550);
	vSize.x *= fScale;
	vSize.y *= fScale;
	cVector3f vPos = cVector3f(mpGuiSet->GetVirtualSize().x / 2 - vSize.x / 2, 50*fScale, 10);
	mpScriptOutputWindow = mpGuiSet->CreateWidgetWindow(0, vPos, vSize, _W("Script output"));

	///////////////////////////
	// Frame
	mpScriptOutputFrame = mpGuiSet->CreateWidgetFrame(cVector3f(10*fScale, 30* fScale, 1), vSize - cVector2f(20, 80)* fScale, true, mpScriptOutputWindow, true, true);

	///////////////////////////
	// Button
	vGroupSize = cVector2f(110, 30);
	vGroupSize.x *= fScale;
	vGroupSize.y *= fScale;
	vGroupPos = cVector3f(vSize.x / 2 - vGroupSize.x / 2, vSize.y - vGroupSize.y - (10 * fScale), 1);
	const float fButtonSep = 15*fScale;

	//Open button
	vGroupPos = cVector3f(vSize.x/2 - fButtonSep - vGroupSize.x, vSize.y - vGroupSize.y - (10 * fScale), 1);
	pButton = mpGuiSet->CreateWidgetButton(vGroupPos, vGroupSize, _W("Open File"), mpScriptOutputWindow);
	pButton->AddCallback(eGuiMessage_ButtonPressed, this, kGuiCallback(PressOpenScriptFile));

	//Close button
	vGroupPos = cVector3f(vSize.x / 2 + fButtonSep, vSize.y - vGroupSize.y - (10 * fScale), 1);
	pButton = mpGuiSet->CreateWidgetButton(vGroupPos, vGroupSize, _W("Close Window"), mpScriptOutputWindow);
	pButton->AddCallback(eGuiMessage_ButtonPressed, this, kGuiCallback(PressCloseScriptOutput));

	mpScriptOutputWindow->SetVisible(false);
	mpScriptOutputWindow->SetEnabled(false);
}

//-----------------------------------------------------------------------

void cLuxDebugHandler::CreateScriptOutputWindowText(const tWString& asOutput)
{
	if (gpBase->mpConfigHandler->mbLoadDebugMenu == false) return;

	//////////////////////////
	// Destroy all widgets
	if (mlstScriptOutputWidgets.size() > 0)
	{
		tWidgetListIt it = mlstScriptOutputWidgets.begin();
		for (; it != mlstScriptOutputWidgets.end(); ++it)
		{
			iWidget* pWidget = *it;

			mpGuiSet->DestroyWidget(pWidget);
		}
	}
	mlstScriptOutputWidgets.clear();


	//////////////////////////
	// Create text widgets
	cWidgetLabel* pLabel = NULL;
	const float fScale = mpGuiSkin->GetScale();
	cGuiSkinFont* pSkinFont = mpGuiSkin->GetFont(eGuiSkinFont_Default);
	iFontData* pFont = pSkinFont->mpFont;

	cVector3f vGroupPos = cVector3f(5* fScale, 10 * fScale, 1);
	cVector2f vGroupSize = cVector2f(200, 16)*fScale;
	cVector2f vFontSize = pSkinFont->mvSize;

	tWString sText = cString::ReplaceStringToW(asOutput, _W("\t"), _W("    "));

	int lStart = 0;
	while (lStart <= (int)sText.size())
	{
		tWString sRemain = cString::SubW(sText, lStart, -1);
		int lLocalEnd = cString::GetFirstStringPosW(sRemain, _W("\n"));

		tWString sRow = (lLocalEnd == -1) ?
			sRemain :
			cString::SubW(sRemain, 0, lLocalEnd);

		float fWidth = cMath::Max(1.0f, pFont->GetLength(vFontSize, sRow.c_str()));
		pLabel = mpGuiSet->CreateWidgetLabel(vGroupPos, cVector2f(fWidth, vGroupSize.y), sRow, mpScriptOutputFrame);

		cColor col = cColor(1.0f, 1.0f, 1.0f, 1.0f);

		if (cString::GetFirstStringPosW(sRow, _W("ERROR in '")) == 0)
		{
			col = cColor(1.0f, 0.25f, 0.25f, 1.0f);
		}
		else if (cString::GetFirstStringPosW(sRow, _W("WARN in '")) == 0)
		{
			col = cColor(1.0f, 0.85f, 0.2f, 1.0f);
		}
		else if (cString::GetFirstStringPosW(sRow, _W("INFO in '")) == 0)
		{
			col = cColor(0.7f, 0.7f, 0.7f, 1.0f);
		}

		pLabel->SetDefaultFontColor(col);
		pLabel->SetDefaultFontSize(vFontSize);
		mlstScriptOutputWidgets.push_back(pLabel);

		vGroupPos.y += vFontSize.y *1.05f;

		if (lLocalEnd == -1)
			break;

		lStart += lLocalEnd + 1;
	}
}

//-----------------------------------------------------------------------


void cLuxDebugHandler::CreateGuiWindow()
{
	if (gpBase->mpConfigHandler->mbLoadDebugMenu == false) return;

	//////////////////////////
	//Set up variables
	cWidgetCheckBox* pCheckBox = NULL;
	cWidgetButton* pButton = NULL;
	cWidgetComboBox* pComboBox = NULL;
	cWidgetLabel* pLabel = NULL;
	cWidgetGroup* pGroup = NULL;
	cWidgetSlider* pSlider = NULL;

	cVector3f vGroupPos = 0;
	cVector2f vGroupSize = 0;

	const float fScale = mpGuiSkin->GetScale();

	///////////////////////////
	//Window
	cVector2f vSize = cVector2f(250, 1050);
	vSize.x *= fScale;
	vSize.y *= fScale;

	vGroupSize.x = vSize.x - 20 * fScale;
	cVector3f vPos = cVector3f(mpGuiSet->GetVirtualSize().x - vSize.x - 10 * fScale, 10 * fScale, 0);
	mpDebugWindow = mpGuiSet->CreateWidgetWindow(0, vPos, vSize, _W("Debug Toolbar"));

	vSize = cVector2f(vSize.x - 30 * fScale, 18 * fScale);
	vPos = cVector3f(10 * fScale, 30 * fScale, 0.1f);

	//////////////////////////
	//Debug texts
	{
		//Group
		vGroupPos = cVector3f(5 * fScale, 10 * fScale, 0.1f);
		pGroup = mpGuiSet->CreateWidgetGroup(vPos, 100 * fScale, _W("Debug texts"), mpDebugWindow);

		//Show FPS
		pCheckBox = mpGuiSet->CreateWidgetCheckBox(vGroupPos, vSize, _W("Show FPS"), pGroup);
		pCheckBox->SetChecked(mbShowFPS);
		pCheckBox->SetUserValue(0);
		pCheckBox->AddCallback(eGuiMessage_CheckChange, this, kGuiCallback(ChangeDebugText));
		vGroupPos.y += 22 * fScale;

		//Show game info
		pCheckBox = mpGuiSet->CreateWidgetCheckBox(vGroupPos, vSize, _W("Show game info"), pGroup);
		pCheckBox->SetChecked(mbShowGameInfo);
		pCheckBox->SetUserValue(20);
		pCheckBox->AddCallback(eGuiMessage_CheckChange, this, kGuiCallback(ChangeDebugText));
		vGroupPos.y += 22 * fScale;

		//Show player info
		pCheckBox = mpGuiSet->CreateWidgetCheckBox(vGroupPos, vSize, _W("Show player info"), pGroup);
		pCheckBox->SetChecked(mbShowPlayerInfo);
		pCheckBox->SetUserValue(1);
		pCheckBox->AddCallback(eGuiMessage_CheckChange, this, kGuiCallback(ChangeDebugText));
		vGroupPos.y += 22 * fScale;

		//Show entity info
		pCheckBox = mpGuiSet->CreateWidgetCheckBox(vGroupPos, vSize, _W("Show entity info"), pGroup);
		pCheckBox->SetChecked(mbShowEntityInfo);
		pCheckBox->SetUserValue(2);
		pCheckBox->AddCallback(eGuiMessage_CheckChange, this, kGuiCallback(ChangeDebugText));
		vGroupPos.y += 22 * fScale;

		//Show sounds playing
		pCheckBox = mpGuiSet->CreateWidgetCheckBox(vGroupPos, vSize, _W("Show sounds playing"), pGroup);
		pCheckBox->SetChecked(mbShowSoundPlaying);
		pCheckBox->SetUserValue(3);
		pCheckBox->AddCallback(eGuiMessage_CheckChange, this, kGuiCallback(ChangeDebugText));
		vGroupPos.y += 22 * fScale;

		//Show debug messages
		pCheckBox = mpGuiSet->CreateWidgetCheckBox(vGroupPos, vSize, _W("Show debug messages"), pGroup);
		pCheckBox->SetChecked(mbShowDebugMessages);
		pCheckBox->SetUserValue(4);
		pCheckBox->AddCallback(eGuiMessage_CheckChange, this, kGuiCallback(ChangeDebugText));
		vGroupPos.y += 22 * fScale;

		//Show error messages
		pCheckBox = mpGuiSet->CreateWidgetCheckBox(vGroupPos, vSize, _W("Show errors and warnings"), pGroup);
		pCheckBox->SetChecked(mbShowErrorMessages);
		pCheckBox->SetUserValue(12);
		pCheckBox->AddCallback(eGuiMessage_CheckChange, this, kGuiCallback(ChangeDebugText));
		vGroupPos.y += (22 * fScale)*1.5f;

		//Inspection mode
		pCheckBox = mpGuiSet->CreateWidgetCheckBox(vGroupPos, vSize, _W("Inspection mode"), pGroup);
		pCheckBox->SetChecked(mbInspectionMode);
		pCheckBox->SetUserValue(5);
		pCheckBox->AddCallback(eGuiMessage_CheckChange, this, kGuiCallback(ChangeDebugText));
		vGroupPos.y += 22 * fScale;

		//Physics debug drawing
		pCheckBox = mpGuiSet->CreateWidgetCheckBox(vGroupPos, vSize, _W("Draw physics debug"), pGroup);
		pCheckBox->SetChecked(mbDrawPhysics);
		pCheckBox->SetUserValue(11);
		pCheckBox->AddCallback(eGuiMessage_CheckChange, this, kGuiCallback(ChangeDebugText));
		vGroupPos.y += (22 * fScale)*1.5f;

		//Occlusion culling
		pCheckBox = mpGuiSet->CreateWidgetCheckBox(vGroupPos, vSize, _W("Occlusion Culling"), pGroup);
		pCheckBox->SetChecked(gpBase->mpMapHandler->GetViewport()->GetRenderSettings()->mbUseOcclusionCulling);
		pCheckBox->SetUserValue(6);
		pCheckBox->AddCallback(eGuiMessage_CheckChange, this, kGuiCallback(ChangeDebugText));
		vGroupPos.y += 22 * fScale;

		//Resource logging
		pCheckBox = mpGuiSet->CreateWidgetCheckBox(vGroupPos, vSize, _W("Resource Logging"), pGroup);
		pCheckBox->SetChecked(iResourceBase::GetLogCreateAndDelete(), false);
		pCheckBox->SetUserValue(7);
		pCheckBox->AddCallback(eGuiMessage_CheckChange, this, kGuiCallback(ChangeDebugText));
		vGroupPos.y += 22 * fScale;

		//Print Container debug info
		pButton = mpGuiSet->CreateWidgetButton(vGroupPos, vSize, _W("Print Container Debug Info"), pGroup);
		pButton->AddCallback(eGuiMessage_ButtonPressed, this, kGuiCallback(PressPrinfContDebugInfo));
		vGroupPos.y += 22 * fScale;

		//Rebuild dyn contianer
		pButton = mpGuiSet->CreateWidgetButton(vGroupPos, vSize, _W("Rebuild Dyn Container"), pGroup);
		pButton->AddCallback(eGuiMessage_ButtonPressed, this, kGuiCallback(PressRebuildDynCont));
		vGroupPos.y += 22 * fScale;


		//Group end
		vGroupSize.y = vGroupPos.y + 15 * fScale;
		pGroup->SetSize(vGroupSize);
		vPos.y += vGroupSize.y + 15 * fScale;
	}

	//////////////////////////
	//Map
	{
		//Group
		vGroupPos = cVector3f(5 * fScale, 10 * fScale, 0.1f);
		pGroup = mpGuiSet->CreateWidgetGroup(vPos, 100 * fScale, _W("Map"), mpDebugWindow);

		pButton = mpGuiSet->CreateWidgetButton(vGroupPos, vSize, _W("Load Map"), pGroup);
		pButton->AddCallback(eGuiMessage_ButtonPressed, this, kGuiCallback(PressLoadWorld));
		vGroupPos.y += 22 * fScale;

		pCheckBox = mpGuiSet->CreateWidgetCheckBox(vGroupPos, vSize, _W("Reset Game on map load"), pGroup);
		pCheckBox->SetChecked(mbResetOnMapLoad, false);
		pCheckBox->SetUserValue(18);
		pCheckBox->AddCallback(eGuiMessage_CheckChange, this, kGuiCallback(ChangeDebugText));
		vGroupPos.y += 22 * fScale;

		pCheckBox = mpGuiSet->CreateWidgetCheckBox(vGroupPos, vSize, _W("Reload from current pos"), pGroup);
		pCheckBox->SetChecked(mbReloadFromCurrentPosition, false);
		pCheckBox->SetUserValue(8);
		pCheckBox->AddCallback(eGuiMessage_CheckChange, this, kGuiCallback(ChangeDebugText));
		vGroupPos.y += 22 * fScale;

		pCheckBox = mpGuiSet->CreateWidgetCheckBox(vGroupPos, vSize, _W("Fast Physics Load"), pGroup);
		pCheckBox->SetChecked(gpBase->mpConfigHandler->mbFastPhysicsLoad, false);
		pCheckBox->SetUserValue(9);
		pCheckBox->AddCallback(eGuiMessage_CheckChange, this, kGuiCallback(ChangeDebugText));
		vGroupPos.y += 22 * fScale;

		pButton = mpGuiSet->CreateWidgetButton(vGroupPos, vSize, _W("Load Map Batch"), pGroup);
		pButton->AddCallback(eGuiMessage_ButtonPressed, this, kGuiCallback(PressBatchLoad));
		vGroupPos.y += 22 * fScale;

		pButton = mpGuiSet->CreateWidgetButton(vGroupPos, vSize, _W("Recompile Script and Lang"), pGroup);
		pButton->AddCallback(eGuiMessage_ButtonPressed, this, kGuiCallback(PressRecompileScript));
		vGroupPos.y += (22 * fScale) * 2;

		pButton = mpGuiSet->CreateWidgetButton(vGroupPos, vSize, _W("Restart Game"), pGroup);
		pButton->AddCallback(eGuiMessage_ButtonPressed, this, kGuiCallback(PressGameRestart));
		vGroupPos.y += 22 * fScale;

		pButton = mpGuiSet->CreateWidgetButton(vGroupPos, vSize, _W("Reload Map"), pGroup);
		pButton->AddCallback(eGuiMessage_ButtonPressed, this, kGuiCallback(PressLevelReload));
		vGroupPos.y += 22 * fScale;

		pButton = mpGuiSet->CreateWidgetButton(vGroupPos, vSize, _W("Quick Map Reload (F2)"), pGroup);
		pButton->AddCallback(eGuiMessage_ButtonPressed, this, kGuiCallback(PressQuickLevelReload));
		vGroupPos.y += 22 * fScale;

		pButton = mpGuiSet->CreateWidgetButton(vGroupPos, vSize, _W("Test Change Map Save"), pGroup);
		pButton->AddCallback(eGuiMessage_ButtonPressed, this, kGuiCallback(PressTestChangeMapSave));
		vGroupPos.y += (22 * fScale)*2;

		pButton = mpGuiSet->CreateWidgetButton(vGroupPos, vSize, _W("Teleport to Player Start Area"), pGroup);
		pButton->AddCallback(eGuiMessage_ButtonPressed, this, kGuiCallback(PressTelportPlayer));
		vGroupPos.y += 22 * fScale;

		mpCBPlayerStarts = mpGuiSet->CreateWidgetComboBox(vGroupPos, vSize, _W("None"), pGroup);
		mpCBPlayerStarts->SetSelectedItem(-1);
		vGroupPos.y += 22 * fScale;

		//Group end
		vGroupSize.y = vGroupPos.y + 15 * fScale;
		pGroup->SetSize(vGroupSize);
		vPos.y += vGroupSize.y + 15 * fScale;
	}

	//////////////////////////
	//Game
	{
		//Group
		vGroupPos = cVector3f(5*fScale, 10 * fScale, 0.1f);
		pGroup = mpGuiSet->CreateWidgetGroup(vPos, 100 * fScale, _W("Game"), mpDebugWindow);

		mpCBDifficultyLevels = mpGuiSet->CreateWidgetComboBox(vGroupPos, vSize, _W(""), pGroup);
		for (int i = 1; i < (int)eLuxDifficultyLevel_LastEnum; ++i)
		{
			tString sDiff;
			switch ((eLuxDifficultyLevel)i)
			{
			case eLuxDifficultyLevel_Easy:   sDiff = "Easy";   break;
			case eLuxDifficultyLevel_Normal: sDiff = "Normal"; break;
			case eLuxDifficultyLevel_Hard:   sDiff = "Hard";   break;
			default: continue;
			}
			mpCBDifficultyLevels->AddItem(sDiff);
		}
		mpCBDifficultyLevels->SetSelectedItem((int)gpBase->GetDifficulty() - 1);
		mpCBDifficultyLevels->AddCallback(eGuiMessage_SelectionChange, this, kGuiCallback(SelectionChangeDifficulty));
		vGroupPos.y += 22 * fScale;

		pCheckBox = mpGuiSet->CreateWidgetCheckBox(vGroupPos, vSize, _W("Script Debug"), pGroup);
		pCheckBox->SetChecked(mbScriptDebugOn, false);
		pCheckBox->SetUserValue(19);
		pCheckBox->AddCallback(eGuiMessage_CheckChange, this, kGuiCallback(ChangeDebugText));
		vGroupPos.y += 22 * fScale;

		mpCheckBoxDisableFlashbacks = mpGuiSet->CreateWidgetCheckBox(vGroupPos, vSize, _W("Disable Flashbacks"), pGroup);
		mpCheckBoxDisableFlashbacks->SetChecked(mbDisableFlashBacks, false);
		mpCheckBoxDisableFlashbacks->SetUserValue(10);
		mpCheckBoxDisableFlashbacks->AddCallback(eGuiMessage_CheckChange, this, kGuiCallback(ChangeDebugText));
		vGroupPos.y += (22 * fScale)*2;

		pButton = mpGuiSet->CreateWidgetButton(vGroupPos, vSize, _W("Reload Insanity Effects"), pGroup);
		pButton->AddCallback(eGuiMessage_ButtonPressed, this, kGuiCallback(PressReloadInsanityEffect));
		vGroupPos.y += 22 * fScale;

		pButton = mpGuiSet->CreateWidgetButton(vGroupPos, vSize, _W("Start Insanity Effect"), pGroup);
		pButton->AddCallback(eGuiMessage_ButtonPressed, this, kGuiCallback(PressStartInsanityEffect));
		vGroupPos.y += 22 * fScale;

		mpCBInsanityEvents = mpGuiSet->CreateWidgetComboBox(vGroupPos, vSize, _W(""), pGroup);
		for (int i = 0; i < gpBase->mpInsanityHandler->GetEventNum(); ++i)
		{
			iLuxInstanityEvent* pEvent = gpBase->mpInsanityHandler->GetEvent(i);
			mpCBInsanityEvents->AddItem(pEvent->GetName());
		}
		if (gpBase->mpInsanityHandler->GetEventNum() > 0) mpCBInsanityEvents->SetSelectedItem(0);
		vGroupPos.y += (22 * fScale)*2;

		mpCBFastForward = mpGuiSet->CreateWidgetCheckBox(vGroupPos, vSize, _W("Fast Forward (F3)"), pGroup);
		mpCBFastForward->SetChecked(mbFastForward, false);
		mpCBFastForward->AddCallback(eGuiMessage_CheckChange, this, kGuiCallback(ChangeDebugText));
		mpCBFastForward->SetUserValue(17);
		vGroupPos.y += 22 * fScale;

		mpCBSlowMotion = mpGuiSet->CreateWidgetCheckBox(vGroupPos, vSize, _W("Slow Motion (F3)"), pGroup);
		mpCBSlowMotion->SetChecked(false, false);
		mpCBSlowMotion->AddCallback(eGuiMessage_CheckChange, this, kGuiCallback(ChangeDebugText));
		mpCBSlowMotion->SetUserValue(21);
		vGroupPos.y += 22 * fScale;

		//Enable fly camera
		mpCheckBoxFlyCam = mpGuiSet->CreateWidgetCheckBox(vGroupPos, vSize, _W("Fly Camera (V)"), pGroup);
		mpCheckBoxFlyCam->SetChecked(gpBase->mpPlayer->GetFreeCamActive());
		mpCheckBoxFlyCam->SetUserValue(13);
		mpCheckBoxFlyCam->AddCallback(eGuiMessage_CheckChange, this, kGuiCallback(ChangeDebugText));
		vGroupPos.y += 22 * fScale;

		// Set fly camera speed
		pSlider = mpGuiSet->CreateWidgetSlider(eWidgetSliderOrientation_Horizontal, vGroupPos, vSize, 10, pGroup, ("Fly Camera Speed"));
		const int lSliderValue = (int)(gpBase->mpPlayer->GetFreeCamSpeed() / 2.0f + 0.5f);
		pSlider->SetValue(lSliderValue, false);
		pSlider->SetUserValue(14);
		pSlider->AddCallback(eGuiMessage_SliderMove, this, kGuiCallback(ChangeDebugText));

		vGroupPos.y += 22 * fScale;

		//Teleport to Fly Cam pos
		pButton = mpGuiSet->CreateWidgetButton(vGroupPos, vSize, _W("Teleport to Camera (V)"), pGroup);
		pButton->AddCallback(eGuiMessage_ButtonPressed, this, kGuiCallback(PressTeleportToCam));
		vGroupPos.y += 22 * fScale;

		//Group end
		vGroupSize.y = vGroupPos.y + 15 * fScale;
		pGroup->SetSize(vGroupSize);
		vPos.y += vGroupSize.y + 15 * fScale;
	}

	//////////////////////////
	// Script output window
	CreateScriptOutputWindow();
}

//-----------------------------------------------------------------------

void cLuxDebugHandler::ShowScriptOutputWindow(const tWString& asName, const tString& asText, const tWString& asPath)
{
	CreateScriptOutputWindowText(cString::To16Char(asText));

	msScriptFileFullPath = asPath;

	mpScriptOutputWindow->SetText(_W("Script output for ") + asName);
	mpScriptOutputWindow->SetEnabled(true);
	mpScriptOutputWindow->SetVisible(true);
}

//-----------------------------------------------------------------------


bool cLuxDebugHandler::RecompileScript()
{
	cLuxMap* pMap = gpBase->mpMapHandler->GetCurrentMap();

	tString sOutput;
	if (pMap->RecompileScript(&sOutput) == false)
	{
		ShowScriptOutputWindow(_W("Map"), sOutput, pMap->GetScriptFileFullPath());
		return false;
	}
	if (gpBase->mpInventory->RecompileScript(&sOutput) == false)
	{
		ShowScriptOutputWindow(_W("Inventory"), sOutput, gpBase->mpInventory->GetScriptFileFullPath());
		return false;
	}
	if (gpBase->mpGlobalDataHandler->RecompileScript(&sOutput) == false)
	{
		ShowScriptOutputWindow(_W("Global"), sOutput, gpBase->mpGlobalDataHandler->GetScriptFileFullPath());
		return false;
	}

	return true;
}

void cLuxDebugHandler::ReloadTranslations()
{
	gpBase->mpEngine->GetResources()->ClearTranslations();
	gpBase->LoadLanguage(gpBase->mpMainConfig->GetString("Game", "StartLanguage", gpBase->msDefaultGameLanguage), true);
}

//-----------------------------------------------------------------------

void cLuxDebugHandler::RestartGame()
{
	gpBase->Relaunch(cString::To16Char(gpBase->mpMapHandler->GetCurrentMap()->GetFileName()));
}

//-----------------------------------------------------------------------

void cLuxDebugHandler::ReloadMap()
{
	///////////////////
	// Reload all resources
	gpBase->mpEngine->GetResources()->LoadResourceDirsFile(gpBase->msResourceConfigPath);

	///////////////////
	// Reload all lang files
	ReloadTranslations();

	///////////////////
	//Script
	if (RecompileScript() == false)
	{
		return;
	}

	///////////////////
	// Stop music
	gpBase->mpEngine->GetSound()->GetMusicHandler()->Stop(10);

	///////////////////
	//Get char variables
	iCharacterBody* pCharBody = gpBase->mpPlayer->GetCharacterBody();
	cVector3f vPlayerPos = pCharBody->GetPosition();
	cCamera* pCam = gpBase->mpPlayer->GetCamera();
	cVector3f vCameraAngles = cVector3f(pCam->GetPitch(), pCam->GetYaw(), 0);

	///////////////////
	//Reload map
	tString sMapFile = gpBase->mpMapHandler->GetCurrentMap()->GetFileName();
	gpBase->Reset();

	gpBase->mpEngine->GetResources()->GetSoundManager()->DestroyUnused(0);
	gpBase->mpEngine->GetResources()->GetParticleManager()->DestroyUnused(0);
	gpBase->mpEngine->GetResources()->GetSoundEntityManager()->DestroyUnused(0);

	gpBase->StartGame(sMapFile, "", "");

	///////////////////
	//Set char variables
	if (mbReloadFromCurrentPosition)
	{
		pCharBody = gpBase->mpPlayer->GetCharacterBody();
		pCam = gpBase->mpPlayer->GetCamera();

		pCam->SetPitch(vCameraAngles.x);
		pCam->SetYaw(vCameraAngles.y);
		pCam->SetRoll(vCameraAngles.z);
		pCharBody->SetPosition(vPlayerPos);
		pCharBody->SetYaw(pCam->GetYaw());
	}
}

//-----------------------------------------------------------------------

void cLuxDebugHandler::ToggleFlyCam()
{
	cLuxPlayer* pPlayer = gpBase->mpPlayer;
	if (!pPlayer->GetFreeCamActive())
	{
		mpCheckBoxFlyCam->SetChecked(true);
		pPlayer->SetFreeCamActive(true);
	}
	else
	{
		TeleportToCam();
	}
}

void cLuxDebugHandler::TeleportToCam()
{
	cLuxPlayer* pPlayer = gpBase->mpPlayer;
	if (!pPlayer->GetFreeCamActive()) return;
	
	mpCheckBoxFlyCam->SetChecked(false);

	iCharacterBody* pCharBody = pPlayer->GetCharacterBody();
	cCamera* pCam = pPlayer->GetCamera();

	pCharBody->SetPosition(pCam->GetPosition());
	pCharBody->SetYaw(pCam->GetYaw());
	pCharBody->GetCamera()->SetPitch(pCam->GetPitch());

	SetDebugWindowActive(false);
}

//-----------------------------------------------------------------------

void cLuxDebugHandler::QuickReloadMap()
{
	///////////////////
	// Save cache of all entity meshes
	cLuxModelCache cache;
	cache.Create();


	///////////////////
	// Reload
	ReloadMap();

	///////////////////
	// Destroy mesh and animation cache
	cache.Destroy();
}

//-----------------------------------------------------------------------

void cLuxDebugHandler::TestChangeMapSave()
{
	gpBase->mpLoadScreenHandler->DrawMenuScreen();

	///////////////////
	//Get char variables
	iCharacterBody* pCharBody = gpBase->mpPlayer->GetCharacterBody();
	cVector3f vPlayerPos = pCharBody->GetPosition();
	cCamera* pCam = gpBase->mpPlayer->GetCamera();
	cVector3f vCameraAngles = cVector3f(pCam->GetPitch(), pCam->GetYaw(), 0);

	///////////////////
	// Save cache of all entity meshes
	cLuxModelCache cache;
	cache.Create();

	cLuxSavedGameMapCollection* pSavedMaps = gpBase->mpMapHandler->GetSavedMapCollection();
	cLuxMap* pMap = gpBase->mpMapHandler->GetCurrentMap();
	tString sMapFile = pMap->GetFileName();

	pSavedMaps->SaveMap(pMap);

	//No need to call destroy or leave, as this in done in destroy!
	gpBase->mpMapHandler->DestroyMap(pMap, false);

	//Save, reset, and the load the saved maps so the saved data format is tested too!
	tWString sFile = _W("_debug_test_change_map.save");
	cSerializeClass::SaveToFile(pSavedMaps, sFile, "SavedMaps");
	pSavedMaps->Reset();
	cSerializeClass::LoadFromFile(pSavedMaps, sFile);

	pMap = gpBase->mpMapHandler->LoadMap(sMapFile, true);

	gpBase->mpMapHandler->SetCurrentMap(pMap, false, false, "");

	pSavedMaps->LoadMap(pMap);

	pMap->RunScript("OnEnter()");

	///////////////////
	// Destroy mesh and animation cache
	cache.Destroy();

	///////////////////
	//Set char variables
	if (mbReloadFromCurrentPosition)
	{
		pCharBody = gpBase->mpPlayer->GetCharacterBody();
		pCam = gpBase->mpPlayer->GetCamera();

		pCam->SetPitch(vCameraAngles.x);
		pCam->SetYaw(vCameraAngles.y);
		pCam->SetRoll(vCameraAngles.z);
		pCharBody->SetPosition(vPlayerPos);
		pCharBody->SetYaw(pCam->GetYaw());
	}
}

//-----------------------------------------------------------------------

void cLuxDebugHandler::LoadBatchLoadFile(const tWString& asFilePath)
{
	tString sFileData;
	unsigned int lFileSize = cPlatform::GetFileSize(asFilePath);
	sFileData.resize(lFileSize);
	cPlatform::CopyFileToBuffer(asFilePath, &sFileData[0], lFileSize);

	tStringVec vStrings;
	cString::GetStringVec(sFileData, vStrings);

	m_lstBatchMaps.clear();
	for (size_t i = 0; i < vStrings.size(); ++i) m_lstBatchMaps.push_back(vStrings[i]);
}

//-----------------------------------------------------------------------

void cLuxDebugHandler::DrawDynamicContainerDebugInfo()
{
	iRenderableContainer* pDynContainer = gpBase->mpMapHandler->GetCurrentMap()->GetWorld()->GetRenderableContainer(eWorldContainerType_Dynamic);
	pDynContainer->UpdateBeforeRendering();

	////////////////////////////////////////
	// Dynamic container output
	Log("---------- BEGIN DYNAMIC CONTAINER OUTPUT ---------------\n");

	OutputContainerContentsRec(pDynContainer->GetRoot(), 0);

	Log("---------- END DYNAMIC CONTAINER OUTPUT ---------------\n");

	////////////////////////////////////////
	// Dynamic container bugs
	Log("---------- BEGIN CHECK DYNAMIC BUGS ---------------\n");

	CheckDynamicContainerBugsRec(pDynContainer->GetRoot(), 0);

	Log("---------- STOP CHECK DYNAMIC BUGS ---------------\n");
}


//-----------------------------------------------------------------------

static tString GetTab(int alLevel)
{
	tString sOutput = "";
	for (int i = 0; i < alLevel; ++i) sOutput += "\t";
	return sOutput;
}

void cLuxDebugHandler::OutputContainerContentsRec(iRenderableContainerNode* apNode, int alLevel)
{
	///////////////////////////////////////
	//Make sure node is updated
	//apNode->UpdateBeforeUse(); <- skip this as it might remove any bug otherwise (as it changes stuff from how it was rendered)

	Log("%s-- Node %d AABB: (%s)-(%s)  ------\n", GetTab(alLevel).c_str(), apNode, apNode->GetMin().ToString().c_str(), apNode->GetMax().ToString().c_str());

	/////////////////////////////
	//Iterate objects
	if (apNode->HasObjects())
	{
		Log("%sObjects:\n", GetTab(alLevel).c_str());
		tRenderableListIt it = apNode->GetObjectList()->begin();
		for (; it != apNode->GetObjectList()->end(); ++it)
		{
			iRenderable* pObject = *it;
			cBoundingVolume* pBV = pObject->GetBoundingVolume();

			Log("%s %s (%s) AABB: (%s)-(%s)\n", GetTab(alLevel).c_str(), pObject->GetName().c_str(), pObject->GetEntityType().c_str(),
				pBV->GetMin().ToString().c_str(), pBV->GetMax().ToString().c_str());
		}
	}

	////////////////////////
	//Iterate children
	if (apNode->HasChildNodes())
	{
		tRenderableContainerNodeListIt childIt = apNode->GetChildNodeList()->begin();
		for (; childIt != apNode->GetChildNodeList()->end(); ++childIt)
		{
			iRenderableContainerNode* pChildNode = *childIt;
			OutputContainerContentsRec(pChildNode, alLevel + 1);
		}
	}

	Log("%s--------\n", GetTab(alLevel).c_str());
}

//-----------------------------------------------------------------------

static bool CheckEntityInsideBox(iEntity3D* apEntity, const cVector3f& avMin, const cVector3f& avMax)
{
	cBoundingVolume* pBV = apEntity->GetBoundingVolume();
	const cVector3f& vEntMin = pBV->GetMin();
	const cVector3f& vEntMax = pBV->GetMin();

	const float fOffset = 0.001f;

	if (vEntMin.x + fOffset < avMin.x) return false;
	if (vEntMin.y + fOffset < avMin.y) return false;
	if (vEntMin.z + fOffset < avMin.z) return false;

	if (vEntMax.x - fOffset > avMax.x) return false;
	if (vEntMax.y - fOffset > avMax.y) return false;
	if (vEntMax.z - fOffset > avMax.z) return false;

	return true;
}

static cVector3f GetOutSideAmount(iEntity3D* apEntity, const cVector3f& avMin, const cVector3f& avMax)
{
	cBoundingVolume* pBV = apEntity->GetBoundingVolume();
	const cVector3f& vEntMin = pBV->GetMin();
	const cVector3f& vEntMax = pBV->GetMin();

	cVector3f vAmount(0);

	if (vEntMin.x - 0.001f < avMin.x) vAmount.x = vEntMin.x - avMin.x;
	if (vEntMin.y - 0.001f < avMin.y) vAmount.y = vEntMin.y - avMin.y;
	if (vEntMin.z - 0.001f < avMin.z) vAmount.z = vEntMin.z - avMin.z;

	if (vEntMax.x + 0.001f > avMax.x) vAmount.x = vEntMax.x - avMax.x;
	if (vEntMax.y + 0.001f > avMax.y) vAmount.y = vEntMax.y - avMax.y;
	if (vEntMax.z + 0.001f > avMax.z) vAmount.z = vEntMax.z - avMax.z;

	return vAmount;
}

void cLuxDebugHandler::CheckDynamicContainerBugsRec(iRenderableContainerNode* apNode, int alLevel)
{
	///////////////////////////////////////
	//Make sure node is updated
	apNode->UpdateBeforeUse();

	//Log("%s-- Node %d ------\n",GetTab(alLevel).c_str(), apNode);

	cVector3f vBoxMin = 9999999.f;
	cVector3f vBoxMax = -9999999.f;

	/////////////////////////////
	//Iterate objects
	if (apNode->HasObjects())
	{
		tRenderableListIt it = apNode->GetObjectList()->begin();
		for (; it != apNode->GetObjectList()->end(); ++it)
		{
			iRenderable* pObject = *it;
			cBoundingVolume* pBV = pObject->GetBoundingVolume();

			cMath::ExpandAABB(vBoxMin, vBoxMax, pBV->GetMin(), pBV->GetMax());

			iRenderableContainerNode* pCheckNode = apNode;
			int lLevel = 0;
			while (pCheckNode && pCheckNode->GetParent())
			{
				if (CheckEntityInsideBox(pObject, pCheckNode->GetMin(), pCheckNode->GetMax()) == false)
				{
					Log(" Object: '%s' is outside node %d AABB Amount: %s!\n", pObject->GetName().c_str(), lLevel, GetOutSideAmount(pObject, pCheckNode->GetMin(), pCheckNode->GetMax()).ToString().c_str());
					break;
				}
				++lLevel;
				pCheckNode = pCheckNode->GetParent();
			}
		}
	}

	////////////////////////
	//Iterate children
	if (apNode->HasChildNodes())
	{
		tRenderableContainerNodeListIt childIt = apNode->GetChildNodeList()->begin();
		for (; childIt != apNode->GetChildNodeList()->end(); ++childIt)
		{
			iRenderableContainerNode* pChildNode = *childIt;
			CheckDynamicContainerBugsRec(pChildNode, alLevel + 1);
		}
	}
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// GUI CALLBACKS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

bool cLuxDebugHandler::ChangeDebugText(iWidget* apWidget, const cGuiMessageData& aData)
{
	int lNum = apWidget->GetUserValue();
	bool bActive = aData.mlVal == 1;

	if (lNum == 0)			mbShowFPS = bActive;
	else if (lNum == 1)		mbShowPlayerInfo = bActive;
	else if (lNum == 2)		mbShowEntityInfo = bActive;
	else if (lNum == 3)		mbShowSoundPlaying = bActive;
	else if (lNum == 4)		mbShowDebugMessages = bActive;
	else if (lNum == 5)		mbInspectionMode = bActive;
	else if (lNum == 6)		gpBase->mpMapHandler->GetViewport()->GetRenderSettings()->mbUseOcclusionCulling = bActive;
	else if (lNum == 7)		iResourceBase::SetLogCreateAndDelete(bActive);
	else if (lNum == 8)		mbReloadFromCurrentPosition = bActive;
	else if (lNum == 9)		gpBase->mpConfigHandler->mbFastPhysicsLoad = bActive;
	else if (lNum == 10)	mbDisableFlashBacks = bActive;
	else if (lNum == 11)	mbDrawPhysics = bActive;
	else if (lNum == 12)	mbShowErrorMessages = bActive;

	else if (lNum == 13)	gpBase->mpPlayer->SetFreeCamActive(bActive);
	else if (lNum == 14)	gpBase->mpPlayer->SetFreeCamSpeed(cMath::Max((float)aData.mlVal * 2.0f, 0.001f));

	else if (lNum == 17) SetFastForward(bActive);

	else if (lNum == 18)	mbResetOnMapLoad = bActive;
	else if (lNum == 19)	mbScriptDebugOn = bActive;
	else if (lNum == 20)	mbShowGameInfo = bActive;

	else if (lNum == 21) SetSlowMotion(bActive);

	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxDebugHandler, ChangeDebugText);

//-----------------------------------------------------------------------

bool cLuxDebugHandler::PressPrinfContDebugInfo(iWidget* apWidget, const cGuiMessageData& aData)
{
	DrawDynamicContainerDebugInfo();
	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxDebugHandler, PressPrinfContDebugInfo);

bool cLuxDebugHandler::PressRebuildDynCont(iWidget* apWidget, const cGuiMessageData& aData)
{
	Log("---------------- REBUILDING DYNAMIC --------------------\n");
	cWorld* pWorld = gpBase->mpMapHandler->GetCurrentMap()->GetWorld();
	cRenderableContainer_DynBoxTree* pBoxTree = static_cast<cRenderableContainer_DynBoxTree*>(pWorld->GetRenderableContainer(eWorldContainerType_Dynamic));
	pBoxTree->RebuildNodes();

	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxDebugHandler, PressRebuildDynCont);


//-----------------------------------------------------------------------

bool cLuxDebugHandler::PressGameRestart(iWidget* apWidget, const cGuiMessageData& aData)
{
	RestartGame();

	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxDebugHandler, PressGameRestart);

//-----------------------------------------------------------------------

bool cLuxDebugHandler::PressLevelReload(iWidget* apWidget, const cGuiMessageData& aData)
{
	ReloadMap();

	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxDebugHandler, PressLevelReload);

//-----------------------------------------------------------------------

bool cLuxDebugHandler::PressQuickLevelReload(iWidget* apWidget, const cGuiMessageData& aData)
{
	QuickReloadMap();

	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxDebugHandler, PressQuickLevelReload);

//-----------------------------------------------------------------------

bool cLuxDebugHandler::PressTestChangeMapSave(iWidget* apWidget, const cGuiMessageData& aData)
{
	TestChangeMapSave();

	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxDebugHandler, PressTestChangeMapSave);

//-----------------------------------------------------------------------

bool cLuxDebugHandler::PressLoadWorld(iWidget* apWidget, const cGuiMessageData& aData)
{
	mvPickedFiles.clear();

	cGuiPopUpFilePicker* pPicker = mpGuiSet->CreatePopUpLoadFilePicker(mvPickedFiles, false, msCurrentFilePath, false, this, kGuiCallback(LoadWorldFromFilePicker));
	pPicker->AddCategory(_W("Maps"), _W("*.map"));

	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxDebugHandler, PressLoadWorld);


static tWString NormalizeRoot(const tWString& asRoot)
{
	if (asRoot.empty()) 
		return _W("");

	return cString::AddSlashAtEndW(cString::ToLowerCaseW(cString::ReplaceCharToW(asRoot, _W("\\"), _W("/"))));
}

bool cLuxDebugHandler::LoadWorldFromFilePicker(iWidget* apWidget, const cGuiMessageData& aData)
{
	if (mvPickedFiles.empty()) return true;

	tWString& sFilePath = mvPickedFiles[0];

	tWString sTargetRoot = cPlatform::FindParentDirectoryContainingFile(sFilePath, gpBase->GetAdditionalResourceRootIdentifier());
	
	tWString sCurrentRoot;

	if (gpBase->mpCustomStory)
	{
		sCurrentRoot = gpBase->mpCustomStory->msStoryRootFolder;
	}
	else if (gpBase->mbGameFullConversion)
	{
		sCurrentRoot = gpBase->msRootFolder;
	}

	// Restart if config requires it
	if (NormalizeRoot(sTargetRoot) != NormalizeRoot(sCurrentRoot))
	{
		gpBase->Relaunch(_W("\"") + sFilePath + _W("\""));
		return true;
	}

	msCurrentFilePath = cString::GetFilePathW(sFilePath);

	tString sMapFile = cString::To8Char(cString::GetFileNameW(sFilePath));

	if (mbResetOnMapLoad)
	{
		gpBase->Reset();
		gpBase->StartGame(sMapFile, "", "");
		return true;
	}

	gpBase->mpMapHandler->ChangeMap(sMapFile, "", "", "");
	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxDebugHandler, LoadWorldFromFilePicker);

//-----------------------------------------------------------------------

bool cLuxDebugHandler::PressTelportPlayer(iWidget* apWidget, const cGuiMessageData& aData)
{
	if (mpCBPlayerStarts->GetSelectedItem() < 0) return true;

	cLuxMap* pMap = gpBase->mpMapHandler->GetCurrentMap();

	const cWidgetItem* pItem = mpCBPlayerStarts->GetItem(mpCBPlayerStarts->GetSelectedItem());
	pMap->PlacePlayerAtStartPos(cString::To8Char(pItem->GetText()));
	SetDebugWindowActive(false);
	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxDebugHandler, PressTelportPlayer);

bool cLuxDebugHandler::PressTeleportToCam(iWidget* apWidget, const cGuiMessageData& aData)
{
	TeleportToCam();
	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxDebugHandler, PressTeleportToCam);

//-----------------------------------------------------------------------

bool cLuxDebugHandler::SelectionChangeDifficulty(iWidget* apWidget, const cGuiMessageData& aData)
{
	if (mpCBDifficultyLevels->GetSelectedItem() < 0) return true;
	gpBase->SetDifficulty((eLuxDifficultyLevel)(mpCBDifficultyLevels->GetSelectedItem() + 1));
	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxDebugHandler, SelectionChangeDifficulty);

//-----------------------------------------------------------------------

bool cLuxDebugHandler::PressRecompileScript(iWidget* apWidget, const cGuiMessageData& aData)
{
	if (RecompileScript())
	{
		ReloadTranslations();
	}

	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxDebugHandler, PressRecompileScript);

//-----------------------------------------------------------------------

bool cLuxDebugHandler::PressReloadInsanityEffect(iWidget* apWidget, const cGuiMessageData& aData)
{
	mpCBInsanityEvents->ClearItems();
	mpCBInsanityEvents->SetSelectedItem(-1);

	gpBase->mpInsanityHandler->ReloadEvents();

	for (int i = 0; i < gpBase->mpInsanityHandler->GetEventNum(); ++i)
	{
		iLuxInstanityEvent* pEvent = gpBase->mpInsanityHandler->GetEvent(i);
		mpCBInsanityEvents->AddItem(pEvent->GetName());
	}
	if (gpBase->mpInsanityHandler->GetEventNum() > 0)
		mpCBInsanityEvents->SetSelectedItem(0);

	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxDebugHandler, PressReloadInsanityEffect);

//-----------------------------------------------------------------------

bool cLuxDebugHandler::PressStartInsanityEffect(iWidget* apWidget, const cGuiMessageData& aData)
{
	if (mpCBInsanityEvents->GetSelectedItem() < 0) return true;

	gpBase->mpInsanityHandler->StartEvent(mpCBInsanityEvents->GetSelectedItem());

	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxDebugHandler, PressStartInsanityEffect);

//-----------------------------------------------------------------------

bool cLuxDebugHandler::PressCloseScriptOutput(iWidget* apWidget, const cGuiMessageData& aData)
{
	mpScriptOutputWindow->SetVisible(false);
	mpScriptOutputWindow->SetEnabled(false);

	msScriptFileFullPath.clear();

	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxDebugHandler, PressCloseScriptOutput);

bool cLuxDebugHandler::PressOpenScriptFile(iWidget* apWidget, const cGuiMessageData& aData)
{
	const tWString sFile = msScriptFileFullPath;

	Log("Opening Script File from Debug Script Output Window: %s\n", cString::To8Char(sFile).c_str());

	if (sFile.empty()) return true;
	if (!cPlatform::FileExists(sFile)) return true;
	return cPlatform::OpenFileOnShell(sFile, false);
}
kGuiCallbackDeclaredFuncEnd(cLuxDebugHandler, PressOpenScriptFile);

//-----------------------------------------------------------------------

bool cLuxDebugHandler::PressBatchLoad(iWidget* apWidget, const cGuiMessageData& aData)
{
	mvPickedFiles.clear();

	cGuiPopUpFilePicker* pPicker = mpGuiSet->CreatePopUpLoadFilePicker(mvPickedFiles, false, msCurrentFilePath, false, this, kGuiCallback(PressLoadBatchLoadFile));
	pPicker->AddCategory(_W("MapBatch"), _W("*.mapbatch"));

	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxDebugHandler, PressBatchLoad);

bool cLuxDebugHandler::PressLoadBatchLoadFile(iWidget* apWidget, const cGuiMessageData& aData)
{
	if (mvPickedFiles.empty()) return true;

	LoadBatchLoadFile(mvPickedFiles[0]);

	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxDebugHandler, PressLoadBatchLoadFile);


//-----------------------------------------------------------------------