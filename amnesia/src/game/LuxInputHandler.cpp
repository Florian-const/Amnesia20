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

#include "LuxInputHandler.h"

#include "LuxPlayer.h"
#include "LuxPlayerState.h"
#include "LuxPlayerHelpers.h"

#include "LuxPreMenu.h"
#include "LuxMainMenu.h"
#include "LuxCredits.h"
#include "LuxDemoEnd.h"

#include "LuxInventory.h"
#include "LuxJournal.h"
#include "LuxMessageHandler.h"
#include "LuxMapHandler.h"
#include "LuxSaveHandler.h"
#include "LuxEffectHandler.h"
#include "LuxConfigHandler.h"
#include "LuxLoadScreenHandler.h"

#include "LuxDebugHandler.h"
#include "LuxHelpFuncs.h"

//////////////////////////////////////////////////////////////////////////
// ACTION LISTS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

static cLuxAction gvLuxActions[] =
{
	cLuxAction("Exit",eLuxAction_Exit,				false, eLuxActionCategory_System),
	cLuxAction("ExitDirect",eLuxAction_ExitDirect,	false, eLuxActionCategory_System),
	cLuxAction("ScreenShot",eLuxAction_ScreenShot,	false, eLuxActionCategory_System),
	cLuxAction("PrintInfo",eLuxAction_PrintInfo,	false, eLuxActionCategory_System),

	cLuxAction("LeftClick",eLuxAction_LeftClick,	false, eLuxActionCategory_System),
	cLuxAction("MiddleClick",eLuxAction_MiddleClick,false, eLuxActionCategory_System),
	cLuxAction("RightClick",eLuxAction_RightClick,	false, eLuxActionCategory_System),
	cLuxAction("ScrollUp",eLuxAction_ScrollUp,	false, eLuxActionCategory_System),
	cLuxAction("ScrollDown",eLuxAction_ScrollDown,	false, eLuxActionCategory_System),
	cLuxAction("MouseButton6",eLuxAction_MouseButton6Click,	false, eLuxActionCategory_System),
	cLuxAction("MouseButton7",eLuxAction_MouseButton7Click,	false, eLuxActionCategory_System),
	cLuxAction("MouseButton8",eLuxAction_MouseButton8Click,	false, eLuxActionCategory_System),
	cLuxAction("MouseButton9",eLuxAction_MouseButton9Click,	false, eLuxActionCategory_System),

	cLuxAction("UIArrowUp", eLuxAction_UIArrowUp,		false, eLuxActionCategory_System),
	cLuxAction("UIArrowLeft", eLuxAction_UIArrowLeft,		false, eLuxActionCategory_System),
	cLuxAction("UIArrowDown", eLuxAction_UIArrowDown,	false, eLuxActionCategory_System),
	cLuxAction("UIArrowRight", eLuxAction_UIArrowRight,		false, eLuxActionCategory_System),

	cLuxAction("UIPrimary", eLuxAction_UIPrimary,		false, eLuxActionCategory_System),
	cLuxAction("UISecondary", eLuxAction_UISecondary,		false, eLuxActionCategory_System),
	cLuxAction("UIPrevPage", eLuxAction_UIPrevPage,		false, eLuxActionCategory_System),
	cLuxAction("UINextPage", eLuxAction_UINextPage,		false, eLuxActionCategory_System),
	cLuxAction("UIDelete", eLuxAction_UIDelete,		false, eLuxActionCategory_System),
	cLuxAction("UIClear", eLuxAction_UIClear,		false, eLuxActionCategory_System),

	cLuxAction("OpenDebug",		eLuxAction_OpenDebug,		false, eLuxActionCategory_System),
	cLuxAction("ReloadMap",		eLuxAction_ReloadMap,		false, eLuxActionCategory_System),
	cLuxAction("QuickSave",		eLuxAction_QuickSave,		false, eLuxActionCategory_System),
	cLuxAction("QuickLoad",		eLuxAction_QuickLoad,		false, eLuxActionCategory_System),
	cLuxAction("CycleSpeedMul",	eLuxAction_CycleSpeedMul,	false, eLuxActionCategory_System),
	cLuxAction("FlyCam",		eLuxAction_FlyCam,			false, eLuxActionCategory_System),

	cLuxAction("Inventory",eLuxAction_Inventory,	true, eLuxActionCategory_Misc),
	cLuxAction("Journal",eLuxAction_Journal,		true, eLuxActionCategory_Misc),
	cLuxAction("QuestLog",eLuxAction_QuestLog,		true, eLuxActionCategory_Misc),
	cLuxAction("RecentText", eLuxAction_RecentText, true, eLuxActionCategory_Misc),
	cLuxAction("CrosshairToggle", eLuxAction_CrosshairToggle, true, eLuxActionCategory_Misc),
	
	cLuxAction("Forward",eLuxAction_Forward,	true, eLuxActionCategory_Movement),
	cLuxAction("Backward",eLuxAction_Backward,	true, eLuxActionCategory_Movement),
	cLuxAction("Right",eLuxAction_Right,		true, eLuxActionCategory_Movement),
	cLuxAction("Left",eLuxAction_Left,			true, eLuxActionCategory_Movement),

	cLuxAction("LeanRight",eLuxAction_LeanRight,true, eLuxActionCategory_Movement),
	cLuxAction("LeanLeft",eLuxAction_LeanLeft,	true, eLuxActionCategory_Movement),

	cLuxAction("ZoomOut", eLuxAction_ZoomOut, false, eLuxActionCategory_Action),
	cLuxAction("ZoomIn", eLuxAction_ZoomIn, false, eLuxActionCategory_Action),

	cLuxAction("Attack",eLuxAction_Attack,		true, eLuxActionCategory_Action),
	cLuxAction("Interact",eLuxAction_Interact,	true, eLuxActionCategory_Action),
	cLuxAction("Ignite",eLuxAction_Ignite,		false, eLuxActionCategory_Action),
	cLuxAction("Rotate",eLuxAction_Rotate,		true, eLuxActionCategory_Action),
	cLuxAction("Holster",eLuxAction_Holster,	false, eLuxActionCategory_Action),
	cLuxAction("Lantern",eLuxAction_Lantern,	true, eLuxActionCategory_Action),

	cLuxAction("Run",eLuxAction_Run,			true, eLuxActionCategory_Movement),
	cLuxAction("Crouch",eLuxAction_Crouch,		true, eLuxActionCategory_Movement),
	cLuxAction("Jump",eLuxAction_Jump,			true, eLuxActionCategory_Movement),


	cLuxAction()
};

//-----------------------------------------------------------------------

// This is a list of all inputs, note that there can be several inputs per action!! (and this is the reason for having two arrays!!)
// Also note though that the current save/load of actions assume that there are no duplicates, and hence DO NOT add duplicates here
//until the key config load is updated!! (Remove this message then).
static cLuxInput gvLuxInputs[] =
{
	cLuxInput("Keyboard", eKey_Escape, eLuxAction_Exit),
	cLuxInput("Keyboard", eKey_F12, eLuxAction_ExitDirect),
	cLuxInput("Keyboard", eKey_F8, eLuxAction_ScreenShot),
	cLuxInput("Keyboard", eKey_P, eLuxAction_PrintInfo),

	cLuxInput("MouseButton", eMouseButton_Left, eLuxAction_LeftClick),
	cLuxInput("MouseButton", eMouseButton_Middle, eLuxAction_MiddleClick),
	cLuxInput("MouseButton", eMouseButton_Right, eLuxAction_RightClick),
	cLuxInput("MouseButton", eMouseButton_WheelUp, eLuxAction_ScrollUp),
	cLuxInput("MouseButton", eMouseButton_WheelDown, eLuxAction_ScrollDown),
	cLuxInput("MouseButton", eMouseButton_Button6, eLuxAction_MouseButton6Click),
	cLuxInput("MouseButton", eMouseButton_Button7, eLuxAction_MouseButton7Click),
	cLuxInput("MouseButton", eMouseButton_Button8, eLuxAction_MouseButton8Click),
	cLuxInput("MouseButton", eMouseButton_Button9, eLuxAction_MouseButton9Click),

	cLuxInput("GamepadButton", eGamepadButton_DpadUp, eLuxAction_UIArrowUp),
	cLuxInput("GamepadButton", eGamepadButton_DpadDown, eLuxAction_UIArrowDown),
	cLuxInput("GamepadButton", eGamepadButton_DpadLeft, eLuxAction_UIArrowLeft),
	cLuxInput("GamepadButton", eGamepadButton_DpadRight, eLuxAction_UIArrowRight),

	cLuxInput("GamepadAxis.Axis LeftY", eGamepadAxisRange_Negative, eLuxAction_UIArrowUp),
	cLuxInput("GamepadAxis.Axis LeftX", eGamepadAxisRange_Positive, eLuxAction_UIArrowRight),
	cLuxInput("GamepadAxis.Axis LeftY", eGamepadAxisRange_Positive, eLuxAction_UIArrowDown),
	cLuxInput("GamepadAxis.Axis LeftX", eGamepadAxisRange_Negative, eLuxAction_UIArrowLeft),

	cLuxInput("GamepadButton", eGamepadButton_A, eLuxAction_UIPrimary),
	cLuxInput("GamepadButton", eGamepadButton_B, eLuxAction_UISecondary),
	cLuxInput("GamepadButton", eGamepadButton_LeftShoulder, eLuxAction_UIPrevPage),
	cLuxInput("GamepadButton", eGamepadButton_RightShoulder, eLuxAction_UINextPage),
	cLuxInput("GamepadAxis.Axis LeftTrigger", eGamepadAxisRange_Positive, eLuxAction_UIPrevPage),
	cLuxInput("GamepadAxis.Axis RightTrigger", eGamepadAxisRange_Positive, eLuxAction_UINextPage),

	cLuxInput("GamepadButton", eGamepadButton_X, eLuxAction_UIDelete),
	cLuxInput("GamepadButton", eGamepadButton_Y, eLuxAction_UIClear),
	
	cLuxInput("Keyboard", eKey_Return, eLuxAction_UIPrimary),

	cLuxInput("Keyboard", eKey_F1, eLuxAction_OpenDebug),
	cLuxInput("Keyboard", eKey_F2, eLuxAction_ReloadMap),
	cLuxInput("Keyboard", eKey_F4, eLuxAction_QuickSave),
	cLuxInput("Keyboard", eKey_F5, eLuxAction_QuickLoad),
	cLuxInput("Keyboard", eKey_F3, eLuxAction_CycleSpeedMul),
	cLuxInput("Keyboard", eKey_V,  eLuxAction_FlyCam),

	cLuxInput("Keyboard", eKey_Tab, eLuxAction_Inventory),
	cLuxInput("Keyboard", eKey_J, eLuxAction_Journal),
	cLuxInput("Keyboard", eKey_M, eLuxAction_QuestLog),
	cLuxInput("Keyboard", eKey_N, eLuxAction_RecentText),
	cLuxInput("Keyboard", eKey_X, eLuxAction_CrosshairToggle),

	cLuxInput("Keyboard", eKey_W, eLuxAction_Forward),
	cLuxInput("Keyboard", eKey_S, eLuxAction_Backward),
	cLuxInput("Keyboard", eKey_D, eLuxAction_Right),
	cLuxInput("Keyboard", eKey_A, eLuxAction_Left),

	cLuxInput("Keyboard", eKey_E, eLuxAction_LeanRight),
	cLuxInput("Keyboard", eKey_Q, eLuxAction_LeanLeft),

	cLuxInput("MouseButton", eMouseButton_Right, eLuxAction_Attack),
	cLuxInput("MouseButton", eMouseButton_Left, eLuxAction_Interact),
	cLuxInput("Keyboard", eKey_C, eLuxAction_Ignite),
	cLuxInput("Keyboard", eKey_R, eLuxAction_Rotate),
	cLuxInput("Keyboard", eKey_H, eLuxAction_Holster),
	cLuxInput("Keyboard", eKey_F, eLuxAction_Lantern),
	
	cLuxInput("Keyboard", eKey_LeftShift, eLuxAction_Run),
	cLuxInput("Keyboard", eKey_LeftCtrl, eLuxAction_Crouch),
	cLuxInput("Keyboard", eKey_Space, eLuxAction_Jump),

	///////////////////////////////////////////////////////////////////////
	// Gamepad layout
	// ----------Buttons---------
	// 0 --> A
	// 1 --> B
	// 2 --> X
	// 3 --> Y
	// 4 --> LB
	// 5 --> RB
	// 6 --> Back
	// 7 --> Start
	// 8 --> LA
	// 9 --> RA
	// ------------Hat-------------
	// Up --> DPAD-Up
	// Down --> DPAD-Down
	// Left --> DPAD-Left
	// Right --> DPAD-Right
	// ------------Axis-------------
	// 0 --> (-) Left, (+) Right
	// 1 --> (-) Forward, (+) Back
	// 2 --> (-) Look-Down, (+) Look-Up
	// 3 --> (-) Look-Left, (+) Look-Right
	// 4 --> (-) LTrigger, (+) RTrigger

	cLuxInput("GamepadAxis.Axis LeftY", eGamepadAxisRange_Negative, eLuxAction_Forward),
	cLuxInput("GamepadAxis.Axis LeftX", eGamepadAxisRange_Positive, eLuxAction_Right),
	cLuxInput("GamepadAxis.Axis LeftY", eGamepadAxisRange_Positive, eLuxAction_Backward),
	cLuxInput("GamepadAxis.Axis LeftX", eGamepadAxisRange_Negative, eLuxAction_Left),

	cLuxInput("GamepadButton", eGamepadButton_A, eLuxAction_Jump),
	cLuxInput("GamepadButton", eGamepadButton_B, eLuxAction_Crouch),
	cLuxInput("GamepadButton", eGamepadButton_X, eLuxAction_Lantern),
	cLuxInput("GamepadButton", eGamepadButton_Y, eLuxAction_Journal),
	cLuxInput("GamepadButton", eGamepadButton_DpadRight, eLuxAction_QuestLog),
	cLuxInput("GamepadButton", eGamepadButton_DpadLeft, eLuxAction_RecentText),
	cLuxInput("GamepadButton", eGamepadButton_Back, eLuxAction_Inventory),
	cLuxInput("GamepadButton", eGamepadButton_LeftShoulder, eLuxAction_Attack),
	cLuxInput("GamepadButton", eGamepadButton_RightShoulder, eLuxAction_Interact),
	cLuxInput("GamepadButton", eGamepadButton_Start, eLuxAction_Exit),
	cLuxInput("GamepadButton", eGamepadButton_RightStick, eLuxAction_Rotate),
	cLuxInput("GamepadButton", eGamepadButton_LeftStick, eLuxAction_CrosshairToggle),
	cLuxInput("GamepadAxis.Axis LeftTrigger", eGamepadAxisRange_Positive, eLuxAction_Run),

	cLuxInput("GamepadButton", eGamepadButton_DpadUp, eLuxAction_ZoomOut),
	cLuxInput("GamepadButton", eGamepadButton_DpadDown, eLuxAction_ZoomIn),

	cLuxInput()
};

//-----------------------------------------------------------------------

// These are used for the Load/SaveUserConfig, to keep them in one place

static tString gvLuxInputPos[] =
{
	"Primary",
	"Secondary",

	""
};

static tString gsLuxInputStringSeparator = ".";

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// CONSTRUCTORS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

cLuxInputHandler::cLuxInputHandler() : iLuxUpdateable("LuxInputHandler"), mfGamepadDeadzone(0.5f)
{
	////////////////////////////////////
	// Get needed engine modules
	mpInput = gpBase->mpEngine->GetInput();
	mpGraphics = gpBase->mpEngine->GetGraphics();

	////////////////////////////////////
	// Game settings init
	mfBaseMouseSmoothStrength	= gpBase->mpGameCfg->GetFloat("Input", "BaseMouseSmoothStrength",	0.5f);
	mfBaseGamepadSmoothStrength = gpBase->mpGameCfg->GetFloat("Input", "BaseGamepadSmoothStrength", 0.5f);

	////////////////////////////////////
	// Set up gamepad
	SetUpGamepad();

	////////////////////////////////////
	// Create the actions
	CreateActions();

	////////////////////////////////////
	// Create icons
	std::fill(std::begin(mpGamepadButtonIcon),		std::end(mpGamepadButtonIcon),		(cGuiGfxElement*)NULL);
	std::fill(std::begin(mpGamepadAltButtonIcon),	std::end(mpGamepadAltButtonIcon),	(cGuiGfxElement*)NULL);
	std::fill(std::begin(mpGamepadHatIcon),			std::end(mpGamepadHatIcon),			(cGuiGfxElement*)NULL);
	std::fill(std::begin(mpGamepadAltHatIcon),		std::end(mpGamepadAltHatIcon),		(cGuiGfxElement*)NULL);
	std::fill(std::begin(mpGamepadAxisIcon),		std::end(mpGamepadAxisIcon),		(cGuiGfxElement*)NULL);
	std::fill(std::begin(mpGamepadAltAxisIcon),		std::end(mpGamepadAltAxisIcon),		(cGuiGfxElement*)NULL);
	std::fill(std::begin(mpMouseButtonIcon),		std::end(mpMouseButtonIcon),		(cGuiGfxElement*)NULL);
	std::fill(std::begin(mpKeyboardButtonIcon),		std::end(mpKeyboardButtonIcon),		(cGuiGfxElement*)NULL);

	CreateIcons();

	////////////////////////////////////
	// Variable init
	mState = eLuxInputState_Game;
	mfMouseActiveAt = -1;
}

//-----------------------------------------------------------------------

cLuxInputHandler::~cLuxInputHandler()
{
	ResetAllButtonIcons();
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// PUBLIC METHODS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

void cLuxInputHandler::LoadUserConfig()
{
	mbToggleRun = gpBase->mpUserConfig->GetBool("Input", "ToggleRun", false);

	mbInvertMouse = gpBase->mpUserConfig->GetBool("Input", "InvertMouse", false);
	mbSmoothMouse = gpBase->mpUserConfig->GetBool("Input", "SmoothMouse", true);
	mfSmoothMouseAmount = gpBase->mpUserConfig->GetFloat("Input", "SmoothMouseStrength", 0.5f);

	mfMouseSensitivity = gpBase->mpUserConfig->GetFloat("Input", "MouseSensitivity", 1.0f);

	mbSmoothGamepadLook = gpBase->mpUserConfig->GetBool("Input", "SmoothGamepadLook", true);
	mfSmoothGamepadLookAmount = gpBase->mpUserConfig->GetFloat("Input", "SmoothGamepadLookStrength", 0.5f);
	mfGamepadLookSensitivity = gpBase->mpUserConfig->GetFloat("Input", "GamepadLookSensitivity", 1.5f);
	mbGamepadLookInvert = gpBase->mpUserConfig->GetBool("Input", "InvertGamepadLook", false);
	SetGamepadDeadzone(gpBase->mpUserConfig->GetFloat("Input", "GamepadDeadZone", 0.5f));
	mGamepadIconStyle = (eLuxInputGamepadIconStyle)gpBase->mpUserConfig->GetInt("Input", "GamepadIconStyle", 0);

	tString sSep = ".";

	///////////////////////////////////////////////////////////
	// Load user key config, clear configurable keys first
	for(int i=0;gvLuxActions[i].msName!="";++i)
	{
		cLuxAction* pLuxAction = &gvLuxActions[i];
		if(pLuxAction->mbConfigurable==false)
			continue;

		cAction* pAction = mpInput->GetAction(pLuxAction->mlId);
		pAction->ClearSubActions();
		
		////////////////////////////////////////////////////////////////
		// Get user key for primary and secondary
		bool bHasUserDefinedConfig = false;

		for(size_t j=0; gvLuxInputPos[j]!=""; ++j)
		{
			tString sInput = gpBase->mpUserKeyConfig->GetString(pAction->GetName(), gvLuxInputPos[j], "NULL");

			// Entry does not exist
			if (sInput == "NULL") continue;

			bHasUserDefinedConfig = true;

			// The entry exist, intentionally unbound
			if (sInput.empty()) continue;

			CreateSubActionFromInputString(pAction, sInput);
		}

		// Only load defaults when the action has no saved config entries.
		if (bHasUserDefinedConfig == false)
		{
			tLuxInputVec vDefaultInputs = GetDefaultInputsByActionId(pLuxAction->mlId);

			for(size_t j = 0;  j < vDefaultInputs.size(); ++j)
			{
				cLuxInput* pDefaultInput = vDefaultInputs[j];

				tStringVec vInputParts;
				cString::GetStringVec(pDefaultInput->msInputType, vInputParts, &sSep);
				CreateSubAction(pAction, vInputParts, pDefaultInput->mlValue);

#if 0 && defined(__APPLE__)
				// Heinous Kludge to get a default Mac keyboard shortcut without relying on different config files.
				if (pDefaultInput->mlActionId == eLuxAction_Attack) {
					CreateSubAction(pAction, "Keyboard", eKey_LeftMeta);
				}
#endif
			}
		}
	}
}

//-----------------------------------------------------------------------

void cLuxInputHandler::SaveUserConfig()
{
	gpBase->mpUserConfig->SetBool("Input", "ToggleRun", mbToggleRun);

	gpBase->mpUserConfig->SetBool("Input", "InvertMouse", mbInvertMouse);
	gpBase->mpUserConfig->SetBool("Input", "SmoothMouse", mbSmoothMouse);

	gpBase->mpUserConfig->SetFloat("Input", "MouseSensitivity", mfMouseSensitivity);

	gpBase->mpUserConfig->SetFloat("Input", "SmoothMouseStrength", mfSmoothMouseAmount);
	gpBase->mpUserConfig->SetFloat("Input", "SmoothGamepadLookStrength", mfSmoothGamepadLookAmount);

	gpBase->mpUserConfig->SetBool("Input", "SmoothGamepadLook", mbSmoothGamepadLook);
	gpBase->mpUserConfig->SetBool("Input", "InvertGamepadLook", mbGamepadLookInvert);
	
	gpBase->mpUserConfig->SetFloat("Input", "GamepadLookSensitivity", mfGamepadLookSensitivity);
	gpBase->mpUserConfig->SetFloat("Input", "GamepadDeadZone", mfGamepadDeadzone);
	gpBase->mpUserConfig->SetInt("Input", "GamepadIconStyle", (int)mGamepadIconStyle);

	//////////////////////////////////////////////////
	// Save key config
	tStringVec vInputStringFields;
	for(int i=0;gvLuxInputPos[i]!="";++i)
		vInputStringFields.push_back(gvLuxInputPos[i]);

	// Go through all actions and save configurable ones
	for(int i=0;gvLuxActions[i].msName!="";++i)
	{
		cLuxAction* pLuxAction = &gvLuxActions[i];
		if(pLuxAction->mbConfigurable==false)
			continue;

		cAction* pAction = mpInput->GetAction(pLuxAction->mlId);
		size_t j=0;
		////////////////////////////////////////////
		// Save sub actions in action
		for(;j<pAction->GetSubActionNum() && j<vInputStringFields.size();++j)
		{
			iSubAction* pSubAction = pAction->GetSubAction(j);
			const tString& sInputPos = vInputStringFields[j];
			
			tString sInputValue = pSubAction->GetInputType() + gsLuxInputStringSeparator + pSubAction->GetInputName();
			
			gpBase->mpUserKeyConfig->SetString(pAction->GetName(), sInputPos, sInputValue);
		}
		///////////////////////////////////////////////////////////////////
		// Fill up with empty sub actions to fill up
		for(;j<vInputStringFields.size();++j)
			gpBase->mpUserKeyConfig->SetString(pAction->GetName(), vInputStringFields[j], "");
	}
}

//-----------------------------------------------------------------------

void cLuxInputHandler::OnStart()
{
	mpPlayer = gpBase->mpPlayer;
}

//-----------------------------------------------------------------------

void cLuxInputHandler::Update(float afTimeStep)
{
	///////////////////////////////////
	// Update input for current state
	UpdateGlobalInput();

	switch(mState)
	{
	//Game
	case eLuxInputState_Game: UpdateGameInput(afTimeStep); break;
	//Main Menu
	case eLuxInputState_MainMenu: UpdateMainMenuInput(); break;
	//Pre Menu
	case eLuxInputState_PreMenu: UpdatePreMenuInput(); break;
	//Inventory
	case eLuxInputState_Inventory: UpdateInventoryInput(); break;
	//Journal
	case eLuxInputState_Journal: UpdateJournalInput(); break;
	//Debug
	case eLuxInputState_Debug: UpdateDebugInput(); break;
	//Credits
	case eLuxInputState_Credits: UpdateCreditsInput(); break;
	//Demo End
	case eLuxInputState_DemoEnd: UpdateDemoEndInput(); break;
	//Load Screen
	case eLuxInputState_LoadScreen: UpdateLoadScreenInput(); break;
	}
}

//-----------------------------------------------------------------------

void cLuxInputHandler::Reset()
{

}

//-----------------------------------------------------------------------

void cLuxInputHandler::OnPostRender(float afFrameTime)
{
	//Turn of logging so it only happens one frame!
	gpBase->mpMapHandler->GetViewport()->GetRenderSettings()->mbLog = false;
}

//-----------------------------------------------------------------------

tWString gsInvalidActionString = _W("InvalidAction");

tWString cLuxInputHandler::GetInputName(const tString& asActionName)
{
	cAction* pAction = mpInput->GetAction(asActionName);
	if (pAction == NULL) return gsInvalidActionString;
	if (pAction->GetSubActionNum() <= 0) return gsInvalidActionString;

	iSubAction* pSubAction = pAction->GetSubAction(0);

	if (GetLastUserInputType() == eUserInputType_Gamepad && IsGamepadPresent())
	{
		for (int i = 0; i < pAction->GetSubActionNum(); ++i)
		{
			iSubAction* pGamepadSubAction = pAction->GetSubAction(i);
			if (pGamepadSubAction == NULL) continue;

			if (cString::GetFirstStringPos(
				pGamepadSubAction->GetInputType(), "Gamepad") == -1) 
					continue;

			pSubAction = pGamepadSubAction;
			break;
		}
	}

	//Log("RETURNING INPUT: %s\n", pSubAction->GetInputName().c_str());
	return cString::To16Char(pSubAction->GetInputName());
}

//-----------------------------------------------------------------------

void cLuxInputHandler::ChangeState(eLuxInputState aState)
{
	if (mState == aState)
		return;

	cLuxInputStateChangeData inpData;
	inpData.mNewState = aState;
	inpData.mOldState = mState;

	mState = aState;

	gpBase->RunModuleMessage(eLuxUpdateableMessage_OnInputStateChange, &inpData);

	//This rests all actions so changing states does not give unwanted clicks!
	mpInput->ResetActionsToCurrentState();

	//Reset some stuff
	ResetSmoothInput();

	mvLastAbsMousePos = mpInput->GetMouse()->GetAbsPosition();
}

//-----------------------------------------------------------------------

void cLuxInputHandler::SetToggleRun(bool abX)
{
	if (mbToggleRun == abX)
		return;

	mbToggleRun = abX;
	mpPlayer->ResetRun();
}

//-----------------------------------------------------------------------

void cLuxInputHandler::SetMouseSensitivity(float afX)
{
	if(mfMouseSensitivity==afX)
		return;

	mfMouseSensitivity = afX;
}

//-----------------------------------------------------------------------

void cLuxInputHandler::SetSmoothMouse(bool abX)
{
	mbSmoothMouse = abX;
	
	if (!abX)
		ResetSmoothInput();
}

void cLuxInputHandler::SetSmoothGamepadLook(bool abX)
{
	mbSmoothGamepadLook = abX;
	
	if(!abX)
		ResetSmoothInput();
}

//-----------------------------------------------------------------------

void cLuxInputHandler::SetGamepadLookSensitivity(float afX)
{
	if(mfGamepadLookSensitivity==afX) return;
	mfGamepadLookSensitivity = afX;
}

//-----------------------------------------------------------------------

void cLuxInputHandler::SetGamepadDeadzone(float afX)
{
	if (mfGamepadDeadzone == afX) return;
	mfGamepadDeadzone = afX;
	if (IsGamepadPresent())
		mpPad->SetAxisDeadZoneRadiusValue(afX);
}

//-----------------------------------------------------------------------

cLuxAction* cLuxInputHandler::GetActionByName(const tString& asName)
{
	for(int i=0; gvLuxActions[i].msName!=""; ++i)
	{
		cLuxAction* pAction = &gvLuxActions[i];

		if(pAction->msName == asName) return pAction;
	}

	return NULL;
}

//-----------------------------------------------------------------------

cLuxAction* cLuxInputHandler::GetActionById(int alId)
{
	for(int i=0; gvLuxActions[i].msName!=""; ++i)
	{
		cLuxAction* pAction = &gvLuxActions[i];

		if(pAction->mlId==alId)
			return pAction;
	}

	return NULL;
}

//-----------------------------------------------------------------------

tLuxActionVec cLuxInputHandler::GetActionsByCategory(eLuxActionCategory aCat)
{
	bool bAddAll = (aCat==eLuxActionCategory_LastEnum);

	tLuxActionVec vActions;
	for(int i=0; gvLuxActions[i].msName!=""; ++i)
	{
		cLuxAction* pAction = &gvLuxActions[i];

		if(bAddAll || pAction->mCat==aCat)
			vActions.push_back(pAction);
	}

	return vActions;
}

//-----------------------------------------------------------------------

tLuxInputVec cLuxInputHandler::GetDefaultInputsByActionId(int alId)
{
	tLuxInputVec vInputs;
	for(int i=0; gvLuxInputs[i].msInputType!=""; ++i)
	{
		cLuxInput* pInput = &gvLuxInputs[i];

		if(pInput->mlActionId==alId)
			vInputs.push_back(pInput);
	}

	return vInputs;
}

//-----------------------------------------------------------------------

void cLuxInputHandler::ResetSmoothMousePos()
{
	mvSmoothMousePos = 0;
}

void cLuxInputHandler::ResetSmoothGamepadLook()
{
	mvSmoothGamepadLook = 0;
}

//-----------------------------------------------------------------------

void cLuxInputHandler::ResetSmoothInput()
{
	if (GetSmoothMouse() == false)
		ResetSmoothMousePos();

	if (GetSmoothGamepadLook() == false)
		ResetSmoothGamepadLook();
}

//-----------------------------------------------------------------------

cVector2f cLuxInputHandler::GetSmoothMousePos(const cVector2f& avRelPosMouse, float afTimeStep)
{
	if (afTimeStep <= 0) return avRelPosMouse;

	cVector2f vMouseVelocity = avRelPosMouse / afTimeStep;
	
	vMouseVelocity = GetSmoothInputPos(vMouseVelocity, mvSmoothMousePos, mfBaseMouseSmoothStrength * mfSmoothMouseAmount, afTimeStep);

	return vMouseVelocity * afTimeStep;
}

//-----------------------------------------------------------------------
cGuiGfxElement* cLuxInputHandler::GetGamepadButtonIcon(eGamepadButton aButton)
{
	return (mGamepadIconStyle == eLuxInputGamepadIconStyle_Alternate) ? 
		mpGamepadAltButtonIcon[aButton] : mpGamepadButtonIcon[aButton];
}

cGuiGfxElement* cLuxInputHandler::GetGamepadHatIcon(eGamepadHatState aHatState)
{
	return (mGamepadIconStyle == eLuxInputGamepadIconStyle_Alternate) ? 
		mpGamepadAltHatIcon[cMath::Log2ToInt(aHatState)] : mpGamepadHatIcon[cMath::Log2ToInt(aHatState)];
}
cGuiGfxElement* cLuxInputHandler::GetGamepadAxisIcon(eGamepadAxis aAxis, eGamepadAxisRange aRange)
{
	return (mGamepadIconStyle == eLuxInputGamepadIconStyle_Alternate) ? 
		mpGamepadAltAxisIcon[aAxis * 2 + aRange - 1] : mpGamepadAxisIcon[aAxis * 2 + aRange - 1];
}

cGuiGfxElement* cLuxInputHandler::GetKeyboardButtonIcon(eKey aKey)
{
	cGuiGfxElement* pKeyGfx = mpKeyboardButtonIcon[aKey];

	if (!pKeyGfx)
		return mpKeyboardButtonIcon[eKey_None];
	else
		return pKeyGfx;
}

//-----------------------------------------------------------------------

eUserInputType cLuxInputHandler::GetLastUserInputType()
{
	return mpInput->GetLastUserInputType();
}

//-----------------------------------------------------------------------

bool cLuxInputHandler::IsGamepadPresent()
{
	return mpPad!=NULL;
}

//-----------------------------------------------------------------------

void cLuxInputHandler::AppDeviceWasPlugged()
{
	SetUpGamepad();
}

void cLuxInputHandler::AppDeviceWasRemoved()
{
	SetUpGamepad();
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// PRIVATE METHODS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

cVector2f cLuxInputHandler::GetSmoothInputPos(const cVector2f& avPos, cVector2f& avPrevPos, float afPrevPosMul, float afTimeStep)
{
	float fRetention = powf(afPrevPosMul, afTimeStep / 0.03f);

	avPrevPos = avPos * (1.0f - fRetention) + avPrevPos * fRetention;

	return avPrevPos;
}

//-----------------------------------------------------------------------

void cLuxInputHandler::UpdateGlobalInput()
{
	/////////////////
	// ScreenShot
	if(mpInput->BecameTriggerd(eLuxAction_ScreenShot))
	{
		tWString sFileName = _W("");
		tWString sBaseName = _W("Screen_");
#ifndef _WIN32
		tWString sScreenShotDir = cPlatform::GetSystemSpecialPath(eSystemPath_Personal);
		if (cPlatform::FolderExists(cString::AddSlashAtEndW(sScreenShotDir) + _W("Desktop"))) {
			sScreenShotDir = cString::AddSlashAtEndW(sScreenShotDir) + _W("Desktop");
		}
		sBaseName = cString::AddSlashAtEndW(sScreenShotDir) + _W("Amnesia_");
#endif
		int lCount = 0;

		do{
			sFileName = sBaseName+cString::To16Char("Screenshot")+_W("_");
			sFileName += cString::ToStringW(lCount,3);
			/*
			if(lCount >= 100)		sFileName += _W("")+cString::ToStringW(lCount);
			else if(lCount >= 10)	sFileName += _W("0")+cString::ToStringW(lCount);
			else					sFileName += _W("00")+cString::ToStringW(lCount);
			*/

			sFileName += _W(".")+cString::To16Char(gpBase->mpConfigHandler->msScreenShotExt);
			++lCount;

		}
		while(cPlatform::FileExists(sFileName));
		
		cEngine *pEngine = gpBase->mpEngine;
		
		cBitmap *pBmp = pEngine->GetGraphics()->GetLowLevel()->CopyFrameBufferToBitmap();
		pEngine->GetResources()->GetBitmapLoaderHandler()->SaveBitmap(pBmp,sFileName,0);
		hplDelete(pBmp);
	}

	/////////////////
	// Debug output
	if(mpInput->BecameTriggerd(eLuxAction_PrintInfo))
	{
		gpBase->mpMapHandler->GetViewport()->GetRenderSettings()->mbLog = true;
	}

	/////////////////
	// Send to GUI
	if(CurrentStateSendsInputToGui())
	{
		cGui *pGui = gpBase->mpEngine->GetGui();

		//Key presses
		while(mpInput->GetKeyboard()->KeyIsPressed())
		{
			pGui->SendKeyPress(mpInput->GetKeyboard()->GetKey());
		}

		//Mouse movement
		pGui->SendMousePos(mpInput->GetMouse()->GetAbsPosition(), mpInput->GetMouse()->GetRelPosition());

		
		//Mouse click
		if(mpInput->BecameTriggerd(eLuxAction_LeftClick))		pGui->SendMouseClickDown(eGuiMouseButton_Left);
		if(mpInput->WasTriggerd(eLuxAction_LeftClick))			pGui->SendMouseClickUp(eGuiMouseButton_Left);
		if(mpInput->DoubleTriggerd(eLuxAction_LeftClick, 0.3f))	pGui->SendMouseDoubleClick(eGuiMouseButton_Left);

		if(mpInput->BecameTriggerd(eLuxAction_MiddleClick))		
			pGui->SendMouseClickDown(eGuiMouseButton_Middle);
		if(mpInput->WasTriggerd(eLuxAction_MiddleClick))			pGui->SendMouseClickUp(eGuiMouseButton_Middle);
		if(mpInput->DoubleTriggerd(eLuxAction_MiddleClick, 0.3f))	pGui->SendMouseDoubleClick(eGuiMouseButton_Middle);

		if (mpInput->BecameTriggerd(eLuxAction_RightClick))
		{
			if (mState == eLuxInputState_Inventory)
			{
				if (gpBase->mpInventory->GetMessageActive())
					gpBase->mpInventory->ExitPressed();
				else
					gpBase->mpInventory->CancelPickedItem();
			}
			else
			{
				pGui->SendMouseClickDown(eGuiMouseButton_Right);
			}
		}

		if (mpInput->WasTriggerd(eLuxAction_RightClick) &&
			mState != eLuxInputState_Inventory)
		{
			pGui->SendMouseClickUp(eGuiMouseButton_Right);
		}

		if (mpInput->DoubleTriggerd(eLuxAction_RightClick, 0.3f) &&
			mState != eLuxInputState_Inventory)
		{
			pGui->SendMouseDoubleClick(eGuiMouseButton_Right);
		}

		if(mpInput->BecameTriggerd(eLuxAction_ScrollUp))		pGui->SendMouseClickDown(eGuiMouseButton_WheelUp);
		if(mpInput->WasTriggerd(eLuxAction_ScrollUp))		pGui->SendMouseClickUp(eGuiMouseButton_WheelUp);

		if(mpInput->BecameTriggerd(eLuxAction_ScrollDown))		pGui->SendMouseClickDown(eGuiMouseButton_WheelDown);
		if(mpInput->WasTriggerd(eLuxAction_ScrollDown))		pGui->SendMouseClickUp(eGuiMouseButton_WheelDown);

		if(mpInput->BecameTriggerd(eLuxAction_MouseButton6Click))		pGui->SendMouseClickDown(eGuiMouseButton_Button6);
		if(mpInput->WasTriggerd(eLuxAction_MouseButton6Click))		pGui->SendMouseClickUp(eGuiMouseButton_Button6);
		if(mpInput->DoubleTriggerd(eLuxAction_MouseButton6Click, 0.3f))	pGui->SendMouseDoubleClick(eGuiMouseButton_Button6);

		if(mpInput->BecameTriggerd(eLuxAction_MouseButton7Click))		pGui->SendMouseClickDown(eGuiMouseButton_Button7);
		if(mpInput->WasTriggerd(eLuxAction_MouseButton7Click))		pGui->SendMouseClickUp(eGuiMouseButton_Button7);
		if(mpInput->DoubleTriggerd(eLuxAction_MouseButton7Click, 0.3f))	pGui->SendMouseDoubleClick(eGuiMouseButton_Button7);
		
		if(mpInput->BecameTriggerd(eLuxAction_MouseButton8Click))		pGui->SendMouseClickDown(eGuiMouseButton_Button8);
		if(mpInput->WasTriggerd(eLuxAction_MouseButton8Click))		pGui->SendMouseClickUp(eGuiMouseButton_Button8);
		if(mpInput->DoubleTriggerd(eLuxAction_MouseButton8Click, 0.3f))	pGui->SendMouseDoubleClick(eGuiMouseButton_Button8);

		if(mpInput->BecameTriggerd(eLuxAction_MouseButton9Click))		pGui->SendMouseClickDown(eGuiMouseButton_Button9);
		if(mpInput->WasTriggerd(eLuxAction_MouseButton9Click))		pGui->SendMouseClickUp(eGuiMouseButton_Button9);
		if(mpInput->DoubleTriggerd(eLuxAction_MouseButton9Click, 0.3f))	pGui->SendMouseDoubleClick(eGuiMouseButton_Button9);

		mbGamepadUIInput = false;
		mbGamepadUIInput = UpdateGamepadUIInput();
	}
}

bool cLuxInputHandler::UpdateGamepadUIInput()
{
	////////////////////
	// Gamepad Inventory UI Exit
	if (mState == eLuxInputState_Inventory && mpInput->BecameTriggerd(eLuxAction_UISecondary))
	{
		if (gpBase->mpInventory->GetMessageActive())
		{
			gpBase->mpInventory->ExitPressed();
		}
		else if (!gpBase->mpInventory->CancelPickedItem())
		{
			gpBase->mpInventory->ExitPressed();
		}

		return true;
	}

	bool bRet = false;
	cGui* pGui = gpBase->mpEngine->GetGui();

	//Key presses
	if(IsGamepadPresent())
	{
		while(mpPad->HasInputUpdates())
		{
			pGui->SendGamepadInput(mpPad->GetInputUpdate());
		}
	}

	int vActionIDs[] = 
	{
		eLuxAction_UIArrowUp,
		eLuxAction_UIArrowRight,
		eLuxAction_UIArrowDown,
		eLuxAction_UIArrowLeft,

		-1,

		eLuxAction_UIPrimary,
		eLuxAction_UISecondary,
		eLuxAction_UIPrevPage,
		eLuxAction_UINextPage,
		eLuxAction_Interact,
		eLuxAction_UIDelete,
		eLuxAction_UIClear,

		-1
	};

	int vInputIDs[] = 
	{
		eUIArrow_Up,
		eUIArrow_Right,
		eUIArrow_Down,
		eUIArrow_Left,

		-1,

		eUIButton_Primary,
		eUIButton_Secondary,
		eUIButton_PrevPage,
		eUIButton_NextPage,
		eUIButton_Interact,
		eUIButton_Delete,
		eUIButton_Clear,

		-1
	};

	int i=0;
	for(; vActionIDs[i]!=-1; ++i)
	{
		int lAction = vActionIDs[i];
		int lInput = vInputIDs[i];

		if(mpInput->BecameTriggerd(lAction))
		{
			pGui->SendUIArrowPress((eUIArrow)lInput);
			bRet = true;
		}
		if(mpInput->WasTriggerd(lAction))
		{
			pGui->SendUIArrowRelease((eUIArrow)lInput);
			bRet = true;
		}
	}

	++i;

	for(; vActionIDs[i]!=-1; ++i)
	{
		int lAction = vActionIDs[i];
		int lInput = vInputIDs[i];

		if(mpInput->BecameTriggerd(lAction))
		{
			pGui->SendUIButtonPress((eUIButton)lInput);
			bRet = true;
		}
		if(mpInput->WasTriggerd(lAction))
		{
			pGui->SendUIButtonRelease((eUIButton)lInput);
			bRet = true;
		}
		if(mpInput->DoubleTriggerd(lAction, 0.3f))
		{
			pGui->SendUIButtonDoublePress((eUIButton)lInput);
			bRet = true;
		}
	}

	return bRet;
}

//-----------------------------------------------------------------------

void cLuxInputHandler::UpdateGameInput(float afTimeStep)
{
	/////////////////
	// Debug
	if(mpInput->BecameTriggerd(eLuxAction_OpenDebug))
	{
		gpBase->mpDebugHandler->SetDebugWindowActive(true);
	}
	if(mpInput->BecameTriggerd(eLuxAction_ReloadMap) && gpBase->mpConfigHandler->mbLoadDebugMenu)
	{
		gpBase->mpDebugHandler->QuickReloadMap();
	}
	if(mpInput->BecameTriggerd(eLuxAction_CycleSpeedMul) && gpBase->mpConfigHandler->mbLoadDebugMenu)
	{
		cLuxDebugHandler* pDebug = gpBase->mpDebugHandler;

		if (pDebug->GetFastForward())
		{
			// Fast forward to slow motion
			pDebug->SetFastForward(false);
			pDebug->SetSlowMotion(true);
		}
		else if (pDebug->GetSlowMotion())
		{
			// Slow motion to fast forward
			pDebug->SetSlowMotion(false);
		}
		else
		{
			// Normal to fast forward
			pDebug->SetFastForward(true);
		}
	}
	if(mpInput->BecameTriggerd(eLuxAction_FlyCam) && gpBase->mpConfigHandler->mbLoadDebugMenu)
	{
		gpBase->mpDebugHandler->ToggleFlyCam();
	}

	if(mpPlayer->IsDead()==false &&	gpBase->mpDebugHandler->GetAllowQuickSave() && (gpBase->GetDifficulty() != eLuxDifficultyLevel_Hard || gpBase->mpConfigHandler->mbLoadDebugMenu))
	{
		if(mpInput->BecameTriggerd(eLuxAction_QuickSave))
		{
			gpBase->mpSaveHandler->AutoSave(_W("QUICK"));
		}
		if(mpInput->BecameTriggerd(eLuxAction_QuickLoad))
		{
			gpBase->mpSaveHandler->AutoLoad(false);
		}
	}

	////////////////////
	// Exit
	if(mpInput->BecameTriggerd(eLuxAction_Exit))
	{
		gpBase->SetContainer("MainMenu");
	}

	////////////////////
	//Toggle Crosshair
	if(mpInput->BecameTriggerd(eLuxAction_CrosshairToggle))
	{
		mpPlayer->SetShowCrosshair(!mpPlayer->GetShowCrosshair());
	}

	////////////////////
	// Player or other
	if(gpBase->mpMessageHandler->IsChestMessageActive())
	{
		UpdateGameMessageInput();
	}
	else if(gpBase->mpEffectHandler->GetPlayerIsPaused())
	{
		UpdateGameEffectInput();
	}
	else
	{
		UpdateGamePlayerInput(afTimeStep);
	}
	
}

//-----------------------------------------------------------------------

void cLuxInputHandler::UpdateGamePlayerInput(float afTimeStep)
{
	/////////////////
	// Check if player is dead
	if (mpPlayer->IsDead())
	{
		if (PlayerActionBecameTriggered(eLuxAction_Attack) ||
			PlayerActionBecameTriggered(eLuxAction_Interact) ||
			PlayerActionBecameTriggered(eLuxAction_Ignite) ||
			PlayerActionBecameTriggered(eLuxAction_Jump) ||
			PlayerActionBecameTriggered(eLuxAction_Crouch))
		{
			mpPlayer->GetHelperDeath()->OnPressButton();
		}
		return;
	}
	if (mpPlayer->IsActive() == false) return;

	////////////////////
	// High level
	if (mpPlayer->GetCurrentStateData()->AllowPlayerMenus())
	{
		if (PlayerActionBecameTriggered(eLuxAction_Inventory))
		{
			if (gpBase->mpInventory->GetDisabled() == false)
			{
				gpBase->SetContainer("Inventory");
			}
		}
		if (PlayerActionBecameTriggered(eLuxAction_Journal))
		{
			if (gpBase->mpInventory->GetDisabled() == false)
				gpBase->SetContainer("Journal");
		}
		if (PlayerActionBecameTriggered(eLuxAction_QuestLog))
		{
			if (!gpBase->mpInventory->GetDisabled() && gpBase->mpJournal->CanShowQuestLog())
			{
				gpBase->mpJournal->SetForceInstantExit(true);
				gpBase->SetContainer("Journal");
				gpBase->mpJournal->ChangeState(eLuxJournalState_QuestLog);
			}
		}
		if (PlayerActionBecameTriggered(eLuxAction_RecentText))
		{
			if (gpBase->mpInventory->GetDisabled() == false)
			{
				gpBase->mpJournal->OpenLastReadText();
			}
		}
	}

	/////////////////
	// Walk
	bool bMoveInput = false;

	if (PlayerActionIsTriggered(eLuxAction_Forward))
	{
		bMoveInput = true;
		mpPlayer->Move(eCharDir_Forward, 1);
	}
	if (PlayerActionIsTriggered(eLuxAction_Backward))
	{
		bMoveInput = true;
		mpPlayer->Move(eCharDir_Forward, -1);
	}
	if (PlayerActionIsTriggered(eLuxAction_Right))
	{
		bMoveInput = true;
		mpPlayer->Move(eCharDir_Right, 1);
	}
	if (PlayerActionIsTriggered(eLuxAction_Left))
	{
		bMoveInput = true;
		mpPlayer->Move(eCharDir_Right, -1);
	}

	/////////////////
	// Lean
	if (PlayerActionIsTriggered(eLuxAction_LeanRight))
	{
		mpPlayer->SetLean(1);
	}
	if (PlayerActionIsTriggered(eLuxAction_LeanLeft))
	{
		mpPlayer->SetLean(-1);
	}

	/////////////////
	// Actions

	//Attack
	if (PlayerActionBecameTriggered(eLuxAction_Attack))	mpPlayer->DoAction(eLuxPlayerAction_Attack, true);
	if (mpInput->WasTriggerd(eLuxAction_Attack))		mpPlayer->DoAction(eLuxPlayerAction_Attack, false);

	//Interact
	if (PlayerActionBecameTriggered(eLuxAction_Interact))
	{
		PlayerActionBecameTriggered(eLuxAction_LeftClick);
		mpPlayer->DoAction(eLuxPlayerAction_Interact, true);
	}
	if (mpInput->WasTriggerd(eLuxAction_Interact))
	{
		mpInput->WasTriggerd(eLuxAction_LeftClick);
		mpPlayer->DoAction(eLuxPlayerAction_Interact, false);
	}

	//Ignite
	if (PlayerActionBecameTriggered(eLuxAction_Ignite))	mpPlayer->DoAction(eLuxPlayerAction_Ignite, true);
	if (mpInput->WasTriggerd(eLuxAction_Ignite))		mpPlayer->DoAction(eLuxPlayerAction_Ignite, false);

	//Holster
	if (PlayerActionBecameTriggered(eLuxAction_Holster))
	{
		if (gpBase->mpConfigHandler->mbLoadDebugMenu)
		{
			mpPlayer->GiveSanityDamage(10);
			mpPlayer->LowerSanity(3, true);//1.0f / 60.0f);
			mpPlayer->GiveDamage(10, 10, eLuxDamageType_BloodSplat, true, true);
		}
	}
	//mpPlayer->DoAction(eLuxPlayerAction_Holster ,true);
//if(mpInput->WasTriggerd(eLuxAction_Holster))	mpPlayer->DoAction(eLuxPlayerAction_Holster, false);

//Lantern
	if (PlayerActionBecameTriggered(eLuxAction_Lantern))	mpPlayer->DoAction(eLuxPlayerAction_Lantern, true);
	if (mpInput->WasTriggerd(eLuxAction_Lantern))	mpPlayer->DoAction(eLuxPlayerAction_Lantern, false);


	//Scroll
	if (PlayerActionBecameTriggered(eLuxAction_ScrollUp))	mpPlayer->Scroll(1.0f);
	if (PlayerActionBecameTriggered(eLuxAction_ScrollDown))	mpPlayer->Scroll(-1.0f);


	/////////////////
	// Movements

	//Run
	if (mbToggleRun)
	{
		if (PlayerActionBecameTriggered(eLuxAction_Run)) mpPlayer->Run(!mpPlayer->IsPressingRun());
	}
	else
	{
		if (PlayerActionBecameTriggered(eLuxAction_Run))	mpPlayer->Run(true);
		if (mpInput->WasTriggerd(eLuxAction_Run))			mpPlayer->ResetRun();
	}

	//Jump
	if (PlayerActionBecameTriggered(eLuxAction_Jump))mpPlayer->Jump(true);
	if (mpInput->WasTriggerd(eLuxAction_Jump))	mpPlayer->Jump(false);

	//Crouch
	if (PlayerActionBecameTriggered(eLuxAction_Crouch))mpPlayer->Crouch(true);
	if (mpInput->WasTriggerd(eLuxAction_Crouch))	mpPlayer->Crouch(false);

	/////////////////
	// Head

	// Mouse
	cVector2f vMouseRelPos = mpInput->GetMouse()->GetRelPosition();

	cVector2f vRelPos =
		(vMouseRelPos * mfMouseSensitivity) /
		(1.7f * mpGraphics->GetLowLevel()->GetScreenSizeFloat().y);

	cVector2f vFinalPos;

	//Check if position should be smoothed.
	if (mbSmoothMouse)	vFinalPos = GetSmoothMousePos(vRelPos, afTimeStep);
	else				vFinalPos = vRelPos;

	//Invert the Y-axis
	if (mbInvertMouse)
	{
		vFinalPos.y = -vFinalPos.y;
	}

	//////////////////////////////////////////
	// Gamepad movement and look
	if (IsGamepadPresent())
	{
		//////////////////////////////////////////
		// Walk
		cVector2f vAnalogWalkAxis = cVector2f(mpPad->GetAxisValue(eGamepadAxis_0), mpPad->GetAxisValue(eGamepadAxis_1));

		float fAxisSnapFactor = PlayerActionIsTriggered(eLuxAction_Run) ? 1.25f : 1.5f;

		float fDeadZone = mpPad->GetAxisDeadZoneRadiusValue();

		cVector2f vAxialDeadzone = cMath::Vector2Abs(vAnalogWalkAxis) * fAxisSnapFactor;
		if (vAnalogWalkAxis.Length() > fDeadZone)
		{
			bMoveInput = true;

			if (cMath::Abs(vAnalogWalkAxis.x) > vAxialDeadzone.y)
			{
				mpPlayer->Move(eCharDir_Right, vAnalogWalkAxis.x);
			}
			else if (cMath::Abs(vAnalogWalkAxis.y) > vAxialDeadzone.x)
			{
				mpPlayer->Move(eCharDir_Forward, -vAnalogWalkAxis.y);
			}
			else
			{
				mpPlayer->Move(eCharDir_Right, vAnalogWalkAxis.x);
				mpPlayer->Move(eCharDir_Forward, -vAnalogWalkAxis.y);
			}
		}

		//////////////////////////////////////////
		// Look / Lean
		cVector2f vAnalogLookAxis = cVector2f(mpPad->GetAxisValue(eGamepadAxis_RightX), mpPad->GetAxisValue(eGamepadAxis_RightY));
		{
			float fDeadZone = mpPad->GetAxisDeadZoneRadiusValue();
			float fAxisLength = vAnalogLookAxis.Length();

			cVector2f vGamepadAxis = 0;

			if (fAxisLength > fDeadZone)
			{
				cVector2f vAxisDir = vAnalogLookAxis / fAxisLength;

				float fAxisT = (fAxisLength - fDeadZone) / (1.0f - fDeadZone);
				fAxisT = powf(fAxisT, 2.0f);

				vGamepadAxis = vAxisDir * fAxisT;
			}

			if (mbSmoothGamepadLook)
			{
				vGamepadAxis = GetSmoothInputPos(vGamepadAxis, mvSmoothGamepadLook, mfBaseGamepadSmoothStrength * mfSmoothGamepadLookAmount, afTimeStep);
			}

			cVector2f vGamepadPos = vGamepadAxis * mfGamepadLookSensitivity * afTimeStep;

			//Invert the Y-axis
			if (mbGamepadLookInvert)
			{
				vGamepadPos.y = -vGamepadPos.y;
			}

			//////////////////////////////////////////
			// Rotate object
			//if (PlayerActionIsTriggered(eLuxAction_Rotate))
			
			const bool bDpadUp		= mpPad->ButtonIsDown(eGamepadButton_DpadUp);
			const bool bDpadDown	= mpPad->ButtonIsDown(eGamepadButton_DpadDown);
			const bool bDpadRight	= mpPad->ButtonIsDown(eGamepadButton_DpadRight);
			const bool bDpadLeft	= mpPad->ButtonIsDown(eGamepadButton_DpadLeft);
			const bool bDpadRotate  = (bDpadUp || bDpadDown || bDpadRight || bDpadLeft) && mpPlayer->GetCurrentState() == eLuxPlayerState_InteractGrab;

			mbGamepadDpadObjectRotateActive = bDpadRotate;

			if (!bDpadRotate)
			{
				// TODO: allow looking around when object is being rotated?
				vFinalPos += vGamepadPos;
			}

			if(bDpadRotate)
			{
				const float fDpadRotateSpeed = 1.0f * afTimeStep;

				cVector2f vDpadLookInput = 0;

				if (bDpadLeft)	vDpadLookInput.x -= fDpadRotateSpeed;
				if (bDpadRight) vDpadLookInput.x += fDpadRotateSpeed;
				if (bDpadUp)	vDpadLookInput.y += fDpadRotateSpeed;
				if (bDpadDown)	vDpadLookInput.y -= fDpadRotateSpeed;

				if (!mbGamepadLookInvert) vDpadLookInput.y = -vDpadLookInput.y;

				vFinalPos += vDpadLookInput;

				mpPlayer->GetCharacterBody()->StopMovement();
			}

		}

		mpPlayer->AddYaw(-vFinalPos.x);
		mpPlayer->AddPitch(-vFinalPos.y);
	}

	/////////////////////////////
	// Reset run if not moving and toggle run is true
	if (mbToggleRun && !bMoveInput && mpPlayer->IsPressingRun())
	{
		mpPlayer->ResetRun();
	}
}

//-----------------------------------------------------------------------

void cLuxInputHandler::UpdateGameMessageInput()
{

}

//-----------------------------------------------------------------------

void cLuxInputHandler:: UpdateGameEffectInput()
{
	//Attack
	if(mpInput->BecameTriggerd(eLuxAction_Attack))	gpBase->mpEffectHandler->DoAction(eLuxPlayerAction_Attack, true);
	if(mpInput->WasTriggerd(eLuxAction_Attack))		gpBase->mpEffectHandler->DoAction(eLuxPlayerAction_Attack, false);

	//Interact
	if(mpInput->BecameTriggerd(eLuxAction_Interact))gpBase->mpEffectHandler->DoAction(eLuxPlayerAction_Interact ,true);
	if(mpInput->WasTriggerd(eLuxAction_Interact))	gpBase->mpEffectHandler->DoAction(eLuxPlayerAction_Interact, false);

	////////////
	// Use the UI input from the gamepad to do the same thing
	if(mpInput->BecameTriggerd(eLuxAction_UIPrimary))	gpBase->mpEffectHandler->DoAction(eLuxPlayerAction_Interact, true);
	if(mpInput->WasTriggerd(eLuxAction_UIPrimary))		gpBase->mpEffectHandler->DoAction(eLuxPlayerAction_Interact, false);

	if(mpInput->BecameTriggerd(eLuxAction_UISecondary))	gpBase->mpEffectHandler->DoAction(eLuxPlayerAction_Attack, true);
	if(mpInput->WasTriggerd(eLuxAction_UISecondary))	gpBase->mpEffectHandler->DoAction(eLuxPlayerAction_Attack, false);
}

//-----------------------------------------------------------------------

void cLuxInputHandler::UpdateInventoryInput()
{
	////////////////////
	//Cancel
	if (mpInput->BecameTriggerd(eLuxAction_RightClick))
	{
		if (gpBase->mpInventory->GetMessageActive())
			gpBase->mpInventory->ExitPressed();
		else
			gpBase->mpInventory->CancelPickedItem();

		return;
	}

	////////////////////
	//Exit
	if(	mpInput->BecameTriggerd(eLuxAction_Exit) ||
		mpInput->BecameTriggerd(eLuxAction_Inventory))
	{
		gpBase->mpInventory->ExitPressed();
	}

	////////////////////
	//Journal
	if(mpInput->BecameTriggerd(eLuxAction_Journal))
	{
		gpBase->mpInventory->OpenJournal();
	}

	////////////////////
	//If a message is active, we use special input
	if(gpBase->mpInventory->GetMessageActive())
	{
		gpBase->mpEngine->GetGui()->SendMousePos(mpInput->GetMouse()->GetAbsPosition(), mpInput->GetMouse()->GetRelPosition());

		if(	mpInput->BecameTriggerd(eLuxAction_LeftClick) || mpInput->BecameTriggerd(eLuxAction_MiddleClick) ||
			mpInput->BecameTriggerd(eLuxAction_RightClick) ||
			mpInput->BecameTriggerd(eLuxAction_UIPrimary) ||
			mpInput->BecameTriggerd(eLuxAction_UISecondary))
		{
			gpBase->mpInventory->ExitPressed(); //This just exits message!		
		}
	}
}

//-----------------------------------------------------------------------

void cLuxInputHandler::UpdatePreMenuInput()
{
	if(ShowMouseOnMouseInput())
	{
		gpBase->mpPreMenu->GetSet()->SetMouseMovementEnabled(true);
		gpBase->mpPreMenu->GetSet()->SetDrawMouse(true);
	}
}

//-----------------------------------------------------------------------

void cLuxInputHandler::UpdateMainMenuInput()
{
	if(ShowMouseOnMouseInput())
	{
		gpBase->mpMainMenu->GetSet()->SetMouseMovementEnabled(true);
		gpBase->mpMainMenu->GetSet()->SetDrawMouse(true);
	}

	////////////////////
	//Exit
	if(mpInput->BecameTriggerd(eLuxAction_Exit))
	{
		gpBase->mpMainMenu->ExitPressed();
	}
}

//-----------------------------------------------------------------------

void cLuxInputHandler::UpdateJournalInput()
{
	if(ShowMouseOnMouseInput())
	{
		gpBase->mpJournal->GetSet()->SetMouseMovementEnabled(true);
		gpBase->mpJournal->GetSet()->SetDrawMouse(true);
	}

	////////////////////
	//Exit
	if(	mpInput->BecameTriggerd(eLuxAction_Exit))
	{
		gpBase->mpJournal->ExitPressed(false);
	}
	else if(mpInput->BecameTriggerd(eLuxAction_Journal) || 
			mpInput->BecameTriggerd(eLuxAction_QuestLog) || 
			mpInput->BecameTriggerd(eLuxAction_Inventory) ||
			mpInput->BecameTriggerd(eLuxAction_RecentText))
	{
		if(mbGamepadUIInput==false) gpBase->mpJournal->ExitPressed(true);
	}
}

//-----------------------------------------------------------------------

void cLuxInputHandler::UpdateDebugInput()
{
	if(mpInput->BecameTriggerd(eLuxAction_OpenDebug))
	{
		gpBase->mpDebugHandler->SetDebugWindowActive(false);
	}
}

//-----------------------------------------------------------------------

void cLuxInputHandler::UpdateCreditsInput()
{
	if(	mpInput->BecameTriggerd(eLuxAction_Exit) ||
		mpInput->BecameTriggerd(eLuxAction_Jump) ||
		mpInput->BecameTriggerd(eLuxAction_Attack) ||
		mpInput->BecameTriggerd(eLuxAction_Interact) ||
		mpInput->BecameTriggerd(eLuxAction_Inventory))
	{
		gpBase->mpCredits->ExitPressed();
	}
}

//-----------------------------------------------------------------------

void cLuxInputHandler::UpdateDemoEndInput()
{
	if(gpBase->mpDemoEnd)
	{
		if(mpInput->BecameTriggerd(eLuxAction_Exit))
		{
			gpBase->mpDemoEnd->Exit(false);
		}
	}
}

//-----------------------------------------------------------------------


void cLuxInputHandler::UpdateLoadScreenInput()
{
	if(	mpInput->BecameTriggerd(eLuxAction_Exit) ||
		mpInput->BecameTriggerd(eLuxAction_Jump) ||
		mpInput->BecameTriggerd(eLuxAction_Attack) ||
		mpInput->BecameTriggerd(eLuxAction_Interact) ||
		mpInput->BecameTriggerd(eLuxAction_Inventory))
	{
		gpBase->mpLoadScreenHandler->ExitPressed();
	}
}

//-----------------------------------------------------------------------

bool cLuxInputHandler::CurrentStateSendsInputToGui()
{
	switch(mState)
	{
	case eLuxInputState_Inventory:
		{
			//When message is active, do not send anything to GUI.
			if(gpBase->mpInventory->GetMessageActive()) return false;
		}
	case eLuxInputState_Debug: 
	case eLuxInputState_Journal:
	case eLuxInputState_Chest:
	case eLuxInputState_MainMenu: 
	case eLuxInputState_PreMenu:
	case eLuxInputState_DemoEnd:
		return true;	
	}

	return false;
}

//-----------------------------------------------------------------------

void cLuxInputHandler::CreateActions()
{
	//////////////////////////////////
	// Loop through all defined actions and create them
	for(int i=0; gvLuxActions[i].msName != ""; ++i)
	{
		cLuxAction *pLuxAction = &gvLuxActions[i];

        mpInput->CreateAction(pLuxAction->msName, pLuxAction->mlId);
	}

	tString sSep = ".";
	//////////////////////////////////
	// Loop through all defined inputs and bind them to actions
	for(int i=0; gvLuxInputs[i].msInputType != ""; ++i)
	{
		cLuxInput *pLuxInput = &gvLuxInputs[i];

        cAction *pAction = mpInput->GetAction(pLuxInput->mlActionId);

		int lPara = 0;
		if(pLuxInput->mlActionId==eLuxAction_Forward)
			lPara=1;

		tStringVec vInputParts;
		cString::GetStringVec(pLuxInput->msInputType, vInputParts, &sSep);

		CreateSubAction(pAction, 
						vInputParts,
						pLuxInput->mlValue);
	}
    
}

//-----------------------------------------------------------------------

void cLuxInputHandler::CreateSubAction(cAction *apAction, const tStringVec& avType, int alValue)
{
	tString sType = cString::ToLowerCase(avType[0]);
	
    //Keyboard
	if(sType == "keyboard")
	{
		apAction->AddKey((eKey)alValue);
	}
	//Mouse
	else if(sType == "mousebutton")
	{
		apAction->AddMouseButton((eMouseButton)alValue);
	}
	//Gamepad
	else if(cString::GetFirstStringPos(sType, "gamepad")==0)
	{
		if(avType[0]=="GamepadButton")
			apAction->AddGamepadButton(0, (eGamepadButton)alValue);
		else
		{
			eGamepadHat hat = iGamepad::StringToHat(avType[1]);
			eGamepadAxis axis = iGamepad::StringToAxis(avType[1]);

			//////////////////////////////////////////////////
			// Gamepad elements
			if(hat!=eGamepadHat_LastEnum)
			{
				apAction->AddGamepadHat(0, hat, (eGamepadHatState)alValue);
			}
			else if(axis!=eGamepadAxis_LastEnum)
			{
				apAction->AddGamepadAxis(0, axis, (eGamepadAxisRange)alValue, 0.25f);
			}
		}
	}
}

//-----------------------------------------------------------------------

tStringVec cLuxInputHandler::GetInputValueStrings(const tString& asX)
{
	tStringVec vInputStrings;
	cString::GetStringVec(asX, vInputStrings);

	return vInputStrings;
}

//-----------------------------------------------------------------------

bool cLuxInputHandler::CreateSubActionFromInputString(cAction* apAction, const tString& asInputString)
{
	tString sSep = ".";
	tStringVec vInputParts;
	cString::GetStringVec(asInputString, vInputParts, &sSep);

	if(vInputParts.empty()==false)
	{
		int lInputValue = -1;
		tString sInputType = cString::ToLowerCase(vInputParts[0]);
				
		///////////////////////////////////////////////////
		// Now check if the input type - value combo is valid
		if(sInputType=="keyboard")
		{
			lInputValue = mpInput->GetKeyboard()->StringToKey(vInputParts[1]);
			if(lInputValue==eKey_LastEnum) lInputValue=-1;
		}
		else if(sInputType=="mousebutton")
		{
			lInputValue = mpInput->GetMouse()->StringToButton(vInputParts[1]);
			if(lInputValue==eMouseButton_LastEnum) lInputValue=-1;
		}
		else if(cString::GetFirstStringPos(sInputType,"gamepad")!=-1)
		{

			if(vInputParts[0]=="GamepadButton")
			{
				lInputValue = iGamepad::StringToButton(vInputParts[1]);
				if(lInputValue==eGamepadButton_LastEnum) lInputValue=-1;
			}
			else
			{
				eGamepadHat hat = iGamepad::StringToHat(vInputParts[1]);
				eGamepadAxis axis = iGamepad::StringToAxis(vInputParts[1]);
								
				if(hat!=eGamepadHat_LastEnum)
				{
					lInputValue = iGamepad::StringToHatState(vInputParts[2]);
					if(lInputValue==eGamepadHat_LastEnum) lInputValue=-1;
				}
				else if(axis!=eGamepadAxis_LastEnum)
				{
					lInputValue = iGamepad::StringToAxisRange(vInputParts[2]);
					if(lInputValue==eGamepadAxisRange_LastEnum) lInputValue=-1;
				}
			}
		}
		
		////////////////////////////////////////
		// If input is valid, create sub action
		if(vInputParts.empty()==false && lInputValue!=-1)
		{
			CreateSubAction(apAction, vInputParts, lInputValue);

			return true;
		}
	}

	return false;
}

//-----------------------------------------------------------------------

bool cLuxInputHandler::ShowMouseOnMouseInput()
{
	////////////////
	// Checks if there are have been any mouse input since last frame
	bool bMouseActive = false;

	for(int i = 0; i < eMouseButton_LastEnum; ++i)
	{
		bMouseActive = bMouseActive || mpInput->GetMouse()->ButtonIsDown(eMouseButton(i));
	}

	/////////////////
	// Get the relative mouse position, cant use GetRelPosition() when mouse cursor is hidden
	cVector2l vAbsPos = mpInput->GetMouse()->GetAbsPosition();

	bMouseActive = bMouseActive || (mvLastAbsMousePos - vAbsPos).SqrLength() > 0;

	mvLastAbsMousePos = vAbsPos;

	////////////////
	// Show the cursor
	if(bMouseActive)
	{
		if(mfMouseActiveAt != -1)
		{
		//	gpBase->SetDrawOnLiveCursor(true);
		}
		else
		{
			bMouseActive = false;
		}
		mfMouseActiveAt = gpBase->mpEngine->GetGameTime();
	}

	else if(IsGamepadPresent())
	{
		bool bDirPressed = mpInput->IsTriggerd(eLuxAction_UIArrowUp) || 
						   mpInput->IsTriggerd(eLuxAction_UIArrowDown) ||
						   mpInput->IsTriggerd(eLuxAction_UIArrowLeft) ||
						   mpInput->IsTriggerd(eLuxAction_UIArrowRight);

		if(bDirPressed || (mfMouseActiveAt + 5 < gpBase->mpEngine->GetGameTime() && mfMouseActiveAt > 0))
		{
			gpBase->mpInventory->GetSet()->SetDrawMouse(false);
			gpBase->mpInventory->GetSet()->SetMouseMovementEnabled(false);
			gpBase->mpInventory->GetSet()->SetDrawFocus(true);
			gpBase->mpMainMenu->GetSet()->SetMouseMovementEnabled(false);
			gpBase->mpMainMenu->GetSet()->SetDrawMouse(false);
			gpBase->mpJournal->GetSet()->SetMouseMovementEnabled(false);
			gpBase->mpJournal->GetSet()->SetDrawMouse(false);
			gpBase->mpPreMenu->GetSet()->SetMouseMovementEnabled(false);
			gpBase->mpPreMenu->GetSet()->SetDrawMouse(false);

			mvLastAbsMousePos = mpGraphics->GetLowLevel()->GetScreenSizeInt() / 2;
			mfMouseActiveAt = -1;
		}
	}

	return bMouseActive;
}

//-----------------------------------------------------------------------

void cLuxInputHandler::SetUpGamepad()
{
	mpPad = mpInput->GetGamepad(0);
	if(IsGamepadPresent())
	{
		mpPad->SetAxisDeadZoneRadiusValue(mfGamepadDeadzone);
	}
}

//-----------------------------------------------------------------------

void cLuxInputHandler::ResetAllButtonIcons()
{
	cGuiSet* pGuiSet = gpBase->mpGameHudSet;
	if (pGuiSet == NULL) return;

	cGui* pGui = pGuiSet->GetGui();
	if (pGui == NULL) return;

	//////////////////////////////////////////
	// GAMEPAD BUTTONS
	for (int i = 0; i < eGamepadButton_LastEnum; ++i)
	{
		if (mpGamepadButtonIcon[i])
		{
			pGui->DestroyGfx(mpGamepadButtonIcon[i]);
			mpGamepadButtonIcon[i] = NULL;
		}

		if (mpGamepadAltButtonIcon[i])
		{
			pGui->DestroyGfx(mpGamepadAltButtonIcon[i]);
			mpGamepadAltButtonIcon[i] = NULL;
		}
	}

	for (int i = 0; i < eGamepadHatState_LastEnum; ++i)
	{
		if (mpGamepadHatIcon[i])
		{
			pGui->DestroyGfx(mpGamepadHatIcon[i]);
			mpGamepadHatIcon[i] = NULL;
		}

		if (mpGamepadAltHatIcon[i])
		{
			pGui->DestroyGfx(mpGamepadAltHatIcon[i]);
			mpGamepadAltHatIcon[i] = NULL;
		}
	}

	for (int i = 0; i < eGamepadAxis_LastEnum * 2; ++i)
	{
		if (mpGamepadAxisIcon[i])
		{
			pGui->DestroyGfx(mpGamepadAxisIcon[i]);
			mpGamepadAxisIcon[i] = NULL;
		}

		if (mpGamepadAltAxisIcon[i])
		{
			pGui->DestroyGfx(mpGamepadAltAxisIcon[i]);
			mpGamepadAltAxisIcon[i] = NULL;
		}
	}

	//////////////////////////////////////////
	// MOUSE
	for (int i = 0; i < eMouseButton_LastEnum; ++i)
	{
		if (mpMouseButtonIcon[i])
		{
			pGui->DestroyGfx(mpMouseButtonIcon[i]);
			mpMouseButtonIcon[i] = NULL;
		}
	}

	//////////////////////////////////////////
	// KEYBOARD
	for (int i = 0; i < eKey_LastEnum; ++i)
	{
		cGuiGfxElement* pIcon = mpKeyboardButtonIcon[i];
		if (pIcon == NULL) continue;

		bool bDeleted = false;
		for (int j = 0; j < i; ++j)
		{
			if (mpKeyboardButtonIcon[j] == pIcon)
			{
				bDeleted = true;
				break;
			}
		}

		if (bDeleted == false)
			pGui->DestroyGfx(pIcon);

		mpKeyboardButtonIcon[i] = NULL;
	}
}

void cLuxInputHandler::CreateButtonIcon(cGuiGfxElement*& apGfx, tString asFile)
{
	cGuiSet* pGuiSet = gpBase->mpGameHudSet;
	cGui* pGui = pGuiSet->GetGui();
	apGfx = pGui->CreateGfxTexture(asFile, eGuiMaterial_Alpha, eTextureType_2D, cColor(1, 1), false);
}

void cLuxInputHandler::CreateIcons()
{
	ResetAllButtonIcons();

	//////////////////////////////////////////
	// GAMEPAD
	tString sFld = "";
	cGuiGfxElement** pButIcons  = mpGamepadButtonIcon;
	cGuiGfxElement** pHatIcons  = mpGamepadHatIcon;
	cGuiGfxElement** pAxisIcons = mpGamepadAxisIcon;

	for(int i=0; i <2; i++)
	{
		if (i > 0) 
		{
			pButIcons = mpGamepadAltButtonIcon;
			pHatIcons = mpGamepadAltHatIcon;
			pAxisIcons = mpGamepadAltAxisIcon;
			sFld = "alt/";
		}
		
		//////////////
		// Buttons
		CreateButtonIcon(pButIcons[eGamepadButton_A],							sFld + "gamepad_a.tga");
		CreateButtonIcon(pButIcons[eGamepadButton_B],							sFld + "gamepad_b.tga");
		CreateButtonIcon(pButIcons[eGamepadButton_X],							sFld + "gamepad_x.tga");
		CreateButtonIcon(pButIcons[eGamepadButton_Y],							sFld + "gamepad_y.tga");
		CreateButtonIcon(pButIcons[eGamepadButton_LeftShoulder],				sFld + "gamepad_lb.tga");
		CreateButtonIcon(pButIcons[eGamepadButton_RightShoulder],				sFld + "gamepad_rb.tga");
		CreateButtonIcon(pButIcons[eGamepadButton_Back],						sFld + "gamepad_select.tga");
		CreateButtonIcon(pButIcons[eGamepadButton_Start],						sFld + "gamepad_start.tga");
		CreateButtonIcon(pButIcons[eGamepadButton_LeftStick],					sFld + "gamepad_ls.tga");
		CreateButtonIcon(pButIcons[eGamepadButton_RightStick],					sFld + "gamepad_rs.tga");
		CreateButtonIcon(pButIcons[eGamepadButton_DpadUp],						sFld + "gamepad_dpad_u.tga");
		CreateButtonIcon(pButIcons[eGamepadButton_DpadRight],					sFld + "gamepad_dpad_r.tga");
		CreateButtonIcon(pButIcons[eGamepadButton_DpadLeft],					sFld + "gamepad_dpad_l.tga");
		CreateButtonIcon(pButIcons[eGamepadButton_DpadDown],					sFld + "gamepad_dpad_d.tga");

		//////////
		// Dpad
		CreateButtonIcon(pHatIcons[cMath::Log2ToInt(eGamepadHatState_Up)],		sFld + "gamepad_dpad_u.tga");
		CreateButtonIcon(pHatIcons[cMath::Log2ToInt(eGamepadHatState_Right)],	sFld + "gamepad_dpad_r.tga");
		CreateButtonIcon(pHatIcons[cMath::Log2ToInt(eGamepadHatState_Left)],	sFld + "gamepad_dpad_l.tga");
		CreateButtonIcon(pHatIcons[cMath::Log2ToInt(eGamepadHatState_Down)],	sFld + "gamepad_dpad_d.tga");

		//////////////
		// Triggers
		CreateButtonIcon(pAxisIcons[eGamepadAxis_LeftTrigger * 2 + eGamepadAxisRange_Positive - 1],		sFld + "gamepad_lt.tga");
		CreateButtonIcon(pAxisIcons[eGamepadAxis_RightTrigger * 2 + eGamepadAxisRange_Positive - 1],	sFld + "gamepad_rt.tga");
	}

	//////////////////////////////////////////
	// MOUSE
	CreateButtonIcon(mpMouseButtonIcon[eMouseButton_None],		"mouse_move.tga");
	CreateButtonIcon(mpMouseButtonIcon[eMouseButton_Left],		"mouse_left.tga");
	CreateButtonIcon(mpMouseButtonIcon[eMouseButton_Right],		"mouse_right.tga");
	CreateButtonIcon(mpMouseButtonIcon[eMouseButton_Middle],	"mouse_middle.tga");
	CreateButtonIcon(mpMouseButtonIcon[eMouseButton_WheelUp],	"mouse_wheelup.tga");
	CreateButtonIcon(mpMouseButtonIcon[eMouseButton_WheelDown],	"mouse_wheeldown.tga");

	//////////////////////////////////////////
	// KEYBOARD
	CreateButtonIcon(mpKeyboardButtonIcon[eKey_None],		"keyboard_blank.tga");
	
	CreateButtonIcon(mpKeyboardButtonIcon[eKey_LeftCtrl],	"keyboard_ctrl.tga");
	mpKeyboardButtonIcon[eKey_RightCtrl] = mpKeyboardButtonIcon[eKey_LeftCtrl];
	
	CreateButtonIcon(mpKeyboardButtonIcon[eKey_LeftSuper],	"keyboard_win.tga");
	mpKeyboardButtonIcon[eKey_RightSuper] = mpKeyboardButtonIcon[eKey_LeftSuper];
	mpKeyboardButtonIcon[eKey_LeftMeta]   = mpKeyboardButtonIcon[eKey_LeftSuper];
	mpKeyboardButtonIcon[eKey_RightMeta]  = mpKeyboardButtonIcon[eKey_LeftSuper];

	CreateButtonIcon(mpKeyboardButtonIcon[eKey_RightAlt],	"keyboard_alt.tga");
	mpKeyboardButtonIcon[eKey_LeftAlt] = mpKeyboardButtonIcon[eKey_RightAlt];

	CreateButtonIcon(mpKeyboardButtonIcon[eKey_RightShift],	"keyboard_shift.tga");
	mpKeyboardButtonIcon[eKey_LeftShift] = mpKeyboardButtonIcon[eKey_RightShift];

	CreateButtonIcon(mpKeyboardButtonIcon[eKey_Left],		"keyboard_arrow_l.tga");
	CreateButtonIcon(mpKeyboardButtonIcon[eKey_Right],		"keyboard_arrow_r.tga");
	CreateButtonIcon(mpKeyboardButtonIcon[eKey_Up],			"keyboard_arrow_u.tga");
	CreateButtonIcon(mpKeyboardButtonIcon[eKey_Down],		"keyboard_arrow_d.tga");

	CreateButtonIcon(mpKeyboardButtonIcon[eKey_Space],		"keyboard_space.tga");
	CreateButtonIcon(mpKeyboardButtonIcon[eKey_Tab],		"keyboard_tab.tga");
	CreateButtonIcon(mpKeyboardButtonIcon[eKey_Return],		"keyboard_return.tga");
	CreateButtonIcon(mpKeyboardButtonIcon[eKey_KP_Enter],	"keyboard_enter.tga");
	CreateButtonIcon(mpKeyboardButtonIcon[eKey_Escape],		"keyboard_escape.tga");
	CreateButtonIcon(mpKeyboardButtonIcon[eKey_CapsLock],	"keyboard_capslock.tga");
	CreateButtonIcon(mpKeyboardButtonIcon[eKey_NumLock],	"keyboard_numlock.tga");
	CreateButtonIcon(mpKeyboardButtonIcon[eKey_BackSpace],	"keyboard_backspace.tga");
	CreateButtonIcon(mpKeyboardButtonIcon[eKey_Delete],		"keyboard_delete.tga");
	CreateButtonIcon(mpKeyboardButtonIcon[eKey_Print],		"keyboard_printscreen.tga");
	CreateButtonIcon(mpKeyboardButtonIcon[eKey_Insert],		"keyboard_insert.tga");
	CreateButtonIcon(mpKeyboardButtonIcon[eKey_Home],		"keyboard_home.tga");
	CreateButtonIcon(mpKeyboardButtonIcon[eKey_PageUp],		"keyboard_page_u.tga");
	CreateButtonIcon(mpKeyboardButtonIcon[eKey_PageDown],	"keyboard_page_d.tga");
	CreateButtonIcon(mpKeyboardButtonIcon[eKey_End],		"keyboard_end.tga");
}

//-----------------------------------------------------------------------

bool cLuxInputHandler::IsActionBlockedByGrabDpad(eLuxAction aAction)
{
	if (!IsGamepadPresent())
		return false;

	if (mpPlayer->GetCurrentState() != eLuxPlayerState_InteractGrab)
		return false;

	cAction* pAction = gpBase->mpEngine->GetInput()->GetAction(aAction);

	if (pAction == NULL)
		return false;

	for (size_t i = 0; i < pAction->GetSubActionNum(); ++i)
	{
		iSubAction* pSubAction = pAction->GetSubAction(i);

		if (pSubAction->GetInputType() != "GamepadButton")
			continue;

		const eGamepadButton button = iGamepad::StringToButton(pSubAction->GetInputName());

		switch (button)
		{
		case eGamepadButton_DpadUp:
		case eGamepadButton_DpadDown:
		case eGamepadButton_DpadLeft:
		case eGamepadButton_DpadRight:
			if (mpPad->ButtonIsDown(button))
				return true;
			break;

		default:
			break;
		}
	}
	return false;
}

bool cLuxInputHandler::PlayerActionIsTriggered(eLuxAction aAction)
{
	if (IsActionBlockedByGrabDpad(aAction))
		return false;

	return mpInput->IsTriggerd(aAction);
}

bool cLuxInputHandler::PlayerActionBecameTriggered(eLuxAction aAction)
{
	if (IsActionBlockedByGrabDpad(aAction))
		return false;

	return mpInput->BecameTriggerd(aAction);
}

//-----------------------------------------------------------------------
