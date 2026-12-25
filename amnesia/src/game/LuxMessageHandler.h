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

#ifndef LUX_MESSAGE_HANDLER_H
#define LUX_MESSAGE_HANDLER_H

//----------------------------------------------

#include "LuxBase.h"

//----------------------------------------

#define kMAX_VISUAL_MESSAGES	4

enum eLuxItemPickUpStyle
{
	eLuxItemPickUpStyle_Legacy,
	eLuxItemPickUpStyle_Modern,
	 
	eLuxItemPickUpStyle_LastEnum,
};

//----------------------------------------

class cLuxMessageHandler : public iLuxUpdateable
{
friend class cLuxMusicHandler_SaveData;
public:	
	
	cLuxMessageHandler();
	~cLuxMessageHandler();
	
	void LoadFonts();
	void OnStart();
	void Update(float afTimeStep);
	void Reset();

	void LoadUserConfig();
	void SaveUserConfig();

	void OnMapEnter(cLuxMap *apMap);
	void OnMapLeave(cLuxMap *apMap);

	void StarQuestAddedMessage();
	void StartChestMessage(const tWString& asText, bool abYesNo, iLuxMessageCallback *apCallback);
	void StartChestMessage(const tWString& asText, bool abYesNo, const tString& asCallback);
	
	/**
	* if time is <=0 then the life time is calculated based on string length.
	*/
	void SetMessage(const tWString& asText, float afTime);
	void SetVisualMessage(tString& asImage);
	void SetAchievementMessage(cGuiGfxElement* mpIcon);
	bool IsMessageActive(){ return mfMessageTime>0; }

	void SetItemPickUpMessageStyle(eLuxItemPickUpStyle aStyle) { mItemPickUpMessageStyle = aStyle; }
	eLuxItemPickUpStyle GetItemPickUpMessageStyle() { return mItemPickUpMessageStyle; }

	void OnDraw(float afFrameTime);

	void OnChestUIInteraction(int alButton, int alType);

	bool IsChestMessageActive(){ return mbChestMessageActive; }
	void SetChestMessageActive(bool abX);

	bool ShowSubtitles(){ return mbShowSubtitles;}
	void SetShowSubtitles(bool abX){ mbShowSubtitles=abX;}

	bool AnimateSubtitles() { return mbAnimateSubtitles; }
	void SetAnimateSubtitles(bool abX) { mbAnimateSubtitles = abX; }

	bool ShowEffectSubtitles(){ return mbShowEffectSubtitles; }
	void SetShowEffectSubtitles(bool abX){ mbShowEffectSubtitles=abX; }
private:
	void CreateChestInputReg();
	void RemoveChestInputReg();

	void DrawVisualMessage();
	void RemoveVisualMessage(int alIdx);
	void ResetVisualMessageSlot(int alIdx);
	void UpdateVisualMessagePositions();
	bool PopVisualMessageBuffer(tString& asImage);
	void ClearVisualMessageSlot(int alIdx);

	void DrawQuestAdded();
	void DrawMessage();
	void DrawChestMessage();
	void DrawAchievementMessage();
	void ResetAchievementVars();
	void UpdateAchievementQueue();
	void UpdateAchievementMessagePositions();

	//////////////////
	// Data
	cGuiGfxElement *mpBlackGfx;
	iFontData *mpFont;
	iFontData *mpChestFont[3];

	cGuiGfxElement *mpQuestAddedIcon;
	tString msQuestAddedSound;
	cVector2f mvQuestIconPadding;

	cVector2f mvFontSize;
	
	//////////////////
	// Variables
	bool mbShowSubtitles;
	bool mbShowEffectSubtitles;

	bool mbAnimateSubtitles;
	
	//////////////////
	// Chest Message
	bool mbChestMessageActive;
	float mfChestMessageAlpha;
	float mfChestMessageRowWordWrap;
	cVector2f mvChestMessageTextPos;
	cVector2f mvChestChoiceTextPos;
	cVector2f mvChestChoiceTextSep;
	cColor mChestTextColor;
	cColor mChestChoiceColor;
	cColor mChestButtonColor;
	cVector2f mvChestFontSize;
	cVector2f mvChestChoiceFontSize;
	cVector2f mvChestButtonFontSize;
	tString msChestFontAlign;

	tWStringVec mvChestTextLines;
	bool mbChestShowYesNo;
	iLuxMessageCallback* mpChestUICallback;

	tString msChestMessageCallback;

	cWidgetDummy* mpChestWidgetInputReg;

	bool InputChestReg_Pressed(iWidget* apWidget, const cGuiMessageData& aData);
	kGuiCallbackDeclarationEnd(InputChestReg_Pressed);
	bool InputChestReg_UIPressed(iWidget* apWidget, const cGuiMessageData& aData);
	kGuiCallbackDeclarationEnd(InputChestReg_UIPressed);
	bool InputChestReg_KeyPressed(iWidget* apWidget, const cGuiMessageData& aData);
	kGuiCallbackDeclarationEnd(InputChestReg_KeyPressed);

	//////////////////
	// Text Message
	float mfMessageAlpha;
	float mfMessageTime;
	float mfGameMessageMaxWidth;
	float mfGameMessagePadY;
	float mfGameMessageTextStartY;
	cColor mGameMessageTextColor;

	//////////////////
	// Visual Message (item pickup)
	cGuiGfxElement* mpMessageGfx[kMAX_VISUAL_MESSAGES];
	cVector2f		mvMessageGfxPos[kMAX_VISUAL_MESSAGES];
	cVector2f		mvMessageGfxFinalPos[kMAX_VISUAL_MESSAGES];
	float			mfImageAlpha[kMAX_VISUAL_MESSAGES];
	float			mfImageDuration[kMAX_VISUAL_MESSAGES];
	tString			msMessageGfxBuffer[kMAX_VISUAL_MESSAGES];

	int mlMessageGfxBufferCount;
	float mfItemPickupMessageDuration;
	eLuxItemPickUpStyle mItemPickUpMessageStyle;
	cVector2f mvVisualMessageIconPadding;
	
	bool mbVisualMessageOscillate;
	cLinearOscillation mVisualMessageOscill;

	//////////////////
	//Quest Message
	bool mbQuestMessageActive;
	float mfQuestMessageAlpha;
	float mfQuestMessageTime;
	float mfQuestAddedMessageDuration;
	cVector2f mvQuestAddedGfxPos;
	tWStringVec mvMessageRows;
	tWString msQuestMessageButtonText;
	std::vector<cTextInlineGfx> mvQuestMessageButtonGfx;

	cLinearOscillation mQuestOscill;
	bool mbQuestMessageOscillate;

	//////////////////
	// Achievement Message
	cGuiGfxElement* mpAchievementMessageGfx[2];
	cVector3f mvAchievementMessagePos[2];
	float mfAchievementMessageTime[2];
	float mfAchievementMessageDuration[2];
	float mfAchievementMessageAlpha[2];
	bool mbAchievementMessageActive[2];
	float mfAchievementImageSize;
	cVector2f mvAchievementMessageIconPadding;
	std::vector<cGuiGfxElement*> mvAchievementMessageQueue;
	
	cLinearOscillation mvAchievementMessageOscill;
	bool mbAchievementMessageOscillate;
};


//----------------------------------------------


#endif // LUX_MESSAGE_HANDLER_H
