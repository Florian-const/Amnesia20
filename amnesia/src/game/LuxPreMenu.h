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

#ifndef LUX_PRE_MENU_H
#define LUX_PRE_MENU_H

//----------------------------------------------

#include "LuxBase.h"

enum eLuxPreMenuState
{
	eLuxPreMenuState_Initial,
	eLuxPreMenuState_FadeIn,
	eLuxPreMenuState_FadeOut,
	eLuxPreMenuState_FastFadeOut,
	eLuxPreMenuState_ShowPremenuSection,
	eLuxPreMenuState_Final,

	eLuxPreMenuState_LastEnum,
};

//----------------------------------------------

class cLuxPreMenuTextElement
{
public:
	bool Load(cXmlElement* apElement, const cVector2f& avGuiSetSize);

	cWidgetLabel* CreateLabel(cGuiSet* apSet);

private:
	iFontData*	mpTextFont;
	tWString	msText;
	cVector3f	mvPos;
	cVector2f	mvFrameSize;
	cVector2f	mvFontSize;
	cColor		mColor;
	tString		msFontFile;
	eFontAlign	mAlign;
	
	float		mfTime;
};

//----------------------------------------------

typedef std::list<cLuxPreMenuTextElement*>	tPreMenuTextList;
typedef tPreMenuTextList::iterator			tPreMenuTextListIt;

//----------------------------------------------

class cLuxPreMenuSection
{
public:
	cLuxPreMenuSection();
	~cLuxPreMenuSection();

	bool Load(cXmlElement* apElement, const cVector2f& avGuiSetSize);

	void AddTextElement(cLuxPreMenuTextElement* apText);
	bool HasTextElements();

	const tPreMenuTextList& GetTextElements() { return mlstTextElements; }

	cGuiGfxElement* CreateBackground(cGui* apGui, cTextureManager* apTexMgr);
	float GetTime() { return mfTime; }

	bool ShowFirstStartOnly(){ return mbShowFirstStartOnly;}
public:
	cColor mBackgroundColor;
	tString msBackgroundFile;
	tPreMenuTextList mlstTextElements;
	float mfTime;
	bool mbShowFirstStartOnly;
	
	tString msMusic;
	float mfMusicVolume;
	float mfMusicFadeTime;
	bool mbAllowSkipping;

	bool mbShowPressToContinueText;
	iFontData* mpContinueTextFont;
	cVector2f mvContinueTextFontSize;
	cColor mContinueTextColor;
};

//----------------------------------------------

class cLuxPreMenu : public iLuxUpdateable
{
public:	
	cLuxPreMenu();
	~cLuxPreMenu();

	void Update(float afTimeStep);

	void OnEnterContainer(const tString& asOldContainer);
	void OnLeaveContainer(const tString& asNewContainer);

	void OnDraw(float afFrameTime);

	void ButtonPressed();

	void AppLostInputFocus();
	void AppGotInputFocus();
	cGuiSet* GetSet() { return mpGuiSet; }
	eLuxPreMenuState GetState() { return mCurrentState; }

private:
	void UpdateActions(float afTimeStep);
	void UpdateState();

	void LoadPreMenuSections();

	bool InputReg_Pressed(iWidget* apWidget, const cGuiMessageData& aData);
	kGuiCallbackDeclarationEnd(InputReg_Pressed);
	bool InputReg_UIPressed(iWidget* apWidget, const cGuiMessageData& aData);
	kGuiCallbackDeclarationEnd(InputReg_UIPressed);

	void BuildContinuePromptText();

	///////////////////////
	// Variables
	cGraphics *mpGraphics;
	
	cGui* mpGui;
	cGuiSet* mpGuiSet;

	cViewport *mpViewport;

	cVector2f mvScreenSize;
	cVector2f mvGuiSetSize;
	cVector2f mvGuiSetCenterSize;
	cVector2f mvGuiSetOffset;
	cVector3f mvGuiSetStartPos;
	
	eLuxPreMenuState mCurrentState;
	int mlCurrentSectionIdx;
	float mfTimer;
	float mfAlphaFade;

	bool mbExitPreMenu;
	
	cGuiGfxElement* mpBlackFade;
	cWidgetDummy* mpWidgetInputReg;

	tWString msContinueText;
	cLinearOscillation mContinueTextOscill;

	cTextInlineGfx mContinueTextGfx;
	bool mbContinueTextHasGfx;

	std::vector<cLuxPreMenuSection*> mvSections;

	cLuxPreMenuSection* mpCurrentSection;
	cGuiGfxElement* mpCurrentBackground;
	std::vector<cWidgetLabel*> mvCurrentLabels;
};

//----------------------------------------------


#endif // LUX_MAIN_MENU_H
