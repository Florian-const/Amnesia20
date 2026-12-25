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

#ifndef LUX_INPUT_HANDLER_H
#define LUX_INPUT_HANDLER_H

//----------------------------------------------

#include "LuxBase.h"
#include "LuxTypes.h"

//----------------------------------------------

class cLuxAction
{	
public:
	cLuxAction() : msName(""){}
	cLuxAction(const tString& asName, 
			   int alId, 
			   bool abConfigurable, 
			   eLuxActionCategory aCat) : msName(asName), mlId(alId), mbConfigurable(abConfigurable), mCat(aCat){}

	tString msName;
	int mlId;
	bool mbConfigurable;
	eLuxActionCategory mCat;
};

typedef std::vector<cLuxAction*> tLuxActionVec;
typedef tLuxActionVec::iterator tLuxActionVecIt;

//----------------------------------------------

class cLuxInput
{
public:
	cLuxInput() : msInputType(""){}
	cLuxInput(const tString& asInputType, int alValue, int alActionId) : 
				msInputType(asInputType), mlValue(alValue), mlActionId(alActionId){}

	
    tString msInputType;
	int mlValue;
	int mlActionId;
};

typedef std::vector<cLuxInput*> tLuxInputVec;
typedef tLuxInputVec::iterator	tLuxInputVecIt;

//----------------------------------------------

class cLuxPlayer;

//----------------------------------------------

struct cLuxInputStateChangeData
{
	eLuxInputState mOldState;
	eLuxInputState mNewState;
};

//----------------------------------------------

enum eLuxInputGamepadIconStyle
{
	eLuxInputGamepadIconStyle_Default,
	eLuxInputGamepadIconStyle_Alternate,

	eLuxInputGamepadIconStyle_LastEnum
};

//----------------------------------------------

class cLuxInputHandler : public iLuxUpdateable
{
public:	
	cLuxInputHandler();
	~cLuxInputHandler();

	void LoadUserConfig();
	void SaveUserConfig();
	
	void OnStart();
	void Update(float afTimeStep);
	void Reset();
	void OnPostRender(float afFrameTime);

	tWString GetInputName(const tString& asActionName);

	void ChangeState(eLuxInputState aState);
	eLuxInputState GetState(){ return mState; }

	void SetToggleRun(bool abX);
	bool GetToggleRun() {return mbToggleRun;}

	bool GetInvertMouse() const{ return mbInvertMouse;}
	void SetInvertMouse(bool abX) { mbInvertMouse = abX; }

	bool GetSmoothMouse() const { return mbSmoothMouse; }
	void SetSmoothMouse(bool abX);

	float GetSmoothMouseStrength() const { return mfSmoothMouseAmount; }
	void SetSmoothMouseStrength(float afAmount){ mfSmoothMouseAmount = afAmount; }

	float GetMouseSensitivity() const { return mfMouseSensitivity; }
	void SetMouseSensitivity(float afX);

	bool GetInvertGamepadLook() const { return mbGamepadLookInvert; }
	void SetInvertGamepadLook(bool abX) { mbGamepadLookInvert = abX; }

	bool GetSmoothGamepadLook() const { return mbSmoothGamepadLook; }
	void SetSmoothGamepadLook(bool abX);

	float GetSmoothGamepadLookStrength() const { return mfSmoothGamepadLookAmount; }
	void SetSmoothGamepadLookStrength(float afAmount) { mfSmoothGamepadLookAmount = afAmount; }

	float GetGamepadLookSensitivity() const { return mfGamepadLookSensitivity; }
	void SetGamepadLookSensitivity(float afX);

	float GetGamepadDeadzone() const { return mfGamepadDeadzone; }
	void SetGamepadDeadzone(float afX);

	bool GetIsGamepadDpadObjectRotateActive() { return mbGamepadDpadObjectRotateActive; }

	iGamepad* GetGamepad() { return mpPad; }

	cLuxAction*   GetActionByName(const tString& asName);
	cLuxAction*	  GetActionById(int alId);
	tLuxActionVec GetActionsByCategory(eLuxActionCategory aCat);
	float GetActionValue(eLuxAction aAction);

	tLuxInputVec GetDefaultInputsByActionId(int alId);

	cVector2f GetSmoothMousePos(const cVector2f& avRelPosMouse, float afTimeStep);

	void ResetSmoothInput();

	eUserInputType GetLastUserInputType();

	eLuxInputGamepadIconStyle GetGamepadIconStyle() { return mGamepadIconStyle; }
	void SetGamepadIconStyle(eLuxInputGamepadIconStyle aStyle) { mGamepadIconStyle = aStyle; }

	cGuiGfxElement* GetGamepadButtonIcon(eGamepadButton aButton);
	cGuiGfxElement* GetGamepadHatIcon(eGamepadHatState aHatState);
	cGuiGfxElement* GetGamepadAxisIcon(eGamepadAxis aAxis, eGamepadAxisRange aRange);
	cGuiGfxElement* GetMouseButtonIcon(eMouseButton aButton) { return mpMouseButtonIcon[aButton]; }
	cGuiGfxElement* GetKeyboardButtonIcon(eKey aKey);

	bool IsGamepadPresent();

	void AppDeviceWasPlugged();
	void AppDeviceWasRemoved();

private:
	cVector2f GetSmoothInputPos(const cVector2f& avPos, cVector2f& avPrevPos, float afPrevPosMul, float afTimeStep);
	void ResetSmoothMousePos();
	void ResetSmoothGamepadLook();

	void UpdateGlobalInput();
	bool UpdateGamepadUIInput();
	
	void UpdateGameInput(float afTimeStep);
	void UpdateGamePlayerInput(float afTimeStep);
	void UpdateGameMessageInput();
	void UpdateGameEffectInput();
	
	void UpdatePreMenuInput();
	void UpdateMainMenuInput();
	void UpdateInventoryInput();
	void UpdateJournalInput();
	void UpdateDebugInput();
	void UpdateCreditsInput();
	void UpdateDemoEndInput();
	void UpdateLoadScreenInput();

	bool CurrentStateSendsInputToGui();

	void CreateActions();
	
	void CreateIcons();
	void CreateButtonIcon(cGuiGfxElement*& apGfx, tString asFile);
	void ResetAllButtonIcons();

	void CreateSubAction(cAction *apAction,const tStringVec& avType, int alValue);

	tStringVec GetInputValueStrings(const tString& asX);

	bool CreateSubActionFromInputString(cAction* apAction, const tString& asInputString);

	bool ShowMouseOnMouseInput();

	void SetUpGamepad();

	bool IsActionBlockedByGrabDpad(eLuxAction aAction);
	bool PlayerActionIsTriggered(eLuxAction aAction);
	bool PlayerActionBecameTriggered(eLuxAction aAction);


	cGraphics *mpGraphics;
	cInput *mpInput;

	cLuxPlayer *mpPlayer;

	eLuxInputState mState;

	bool mbToggleRun;

	bool mbSmoothMouse;
	bool mbInvertMouse;

	double mfMouseActiveAt;

	float mfMouseSensitivity;

	float mfBaseMouseSmoothStrength;
	cVector2f mvSmoothMousePos;
	cVector2l mvLastAbsMousePos;

	bool mbSmoothGamepadLook;
	float mfBaseGamepadSmoothStrength;
	cVector2f mvSmoothGamepadLook;

	float mfSmoothMouseAmount;
	float mfSmoothGamepadLookAmount;

	float mfGamepadLookSensitivity;
	bool mbGamepadLookInvert;
	float mfGamepadDeadzone;
	iGamepad* mpPad;
	bool mbGamepadUIInput;

	bool mbGamepadDpadObjectRotateActive;

	eLuxInputGamepadIconStyle mGamepadIconStyle;

	cGuiGfxElement* mpGamepadButtonIcon[eGamepadButton_LastEnum];
	cGuiGfxElement* mpGamepadAltButtonIcon[eGamepadButton_LastEnum];

	cGuiGfxElement* mpGamepadHatIcon[4];
	cGuiGfxElement* mpGamepadAltHatIcon[4];

	cGuiGfxElement* mpGamepadAxisIcon[eGamepadAxis_LastEnum * 2];
	cGuiGfxElement* mpGamepadAltAxisIcon[eGamepadAxis_LastEnum * 2];
	cGuiGfxElement* mpMouseButtonIcon[eMouseButton_LastEnum];
	cGuiGfxElement* mpKeyboardButtonIcon[eKey_LastEnum];
};

//----------------------------------------------

#endif // LUX_INPUT_HANDLER_H
