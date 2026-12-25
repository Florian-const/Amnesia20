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

#ifndef LUX_HINT_HANDLER_H
#define LUX_HINT_HANDLER_H

//----------------------------------------------

#include "LuxBase.h"

//----------------------------------------

class cLuxButtonIcon
{
public:
	cGuiGfxElement* mpGuiIcon;
	cVector3f mvPosition;
	float mfStoredYPos;
	cVector2f mvSize;
	int mlCharacterPosition;
};

//----------------------------------------

class cLuxHintHandler : public iLuxUpdateable
{
friend class cLuxHintHandler_SaveData;
public:	
	cLuxHintHandler();
	~cLuxHintHandler();
	
	void LoadFonts();
	void OnStart();
	void Update(float afTimeStep);
	void LoadUserConfig();
	void SaveUserConfig();
	void Reset();
	void OnDraw(float afFrameTime);

	void DrawHintText(float afFrameTime, cGuiSet *apGuiSet);
	void UpdateHintText(float afTimeStep);

	void SetActive(bool abX);
	bool IsActive() { return mbActive; }

	void SetPlayerInInventory(bool abX);

	/**
	* if time shown is <=0 then the life time is calculated based on string length.
	*/
	bool Add(const tString &asName, const tWString &asMessage, float afTimeShown);
	bool Remove(const tString &asName);

	void Block(const tString &asName);
	void UnBlock(const tString &asName);

	iFontData* GetDefaultFont() { return mpFont; }

private:
	//////////////////
	// Data
	iFontData *mpFont;

	float mfYPos;
	float mfTargetYPos;
	float mfStoredYPos;
	cVector2f mvFontSize;

	float mfTextDurationMul;
	float mfTextMaxWidth;
	float mfTextYieldSpeed;

	//////////////////
	// Variables
	bool mbActive;

	tStringSet m_setHintsGiven;
	tStringSet m_setHintsBlocked;

	bool mbInsideInventory;

	cLinearOscillation mHintOscill;

	float mfAlpha;
	float mfShowTextCount;
	tWString msCurrentText;

	std::vector<cTextInlineGfx> mvHintButtonsGfx;
};

//----------------------------------------------


#endif // LUX_HINT_HANDLER_H
