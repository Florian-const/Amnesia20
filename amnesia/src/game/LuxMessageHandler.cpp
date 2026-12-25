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

#include "LuxMessageHandler.h"

#include "LuxMapHandler.h"
#include "LuxMap.h"
#include "LuxInputHandler.h"
#include "LuxHelpFuncs.h"
#include "LuxJournal.h"

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// CONSTRUCTORS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

cLuxMessageHandler::cLuxMessageHandler() : iLuxUpdateable("LuxMusicHandler")
{
	cGui *pGui = gpBase->mpEngine->GetGui();

	////////////////////////
	// Chest Message
	CreateChestInputReg();
	for (int i = 0; i < 3; ++i) mpChestFont[i] = NULL;
	mvChestFontSize = gpBase->mpMenuCfg->GetVector2f("Messages", "ChestFontSize", 18);
	mvChestChoiceFontSize = gpBase->mpMenuCfg->GetVector2f("Messages", "ChestTextChoiceFontSize", 17);
	mvChestButtonFontSize = gpBase->mpMenuCfg->GetVector2f("Messages", "ChestTextButtonsFontSize", 12);
	msChestFontAlign = gpBase->mpMenuCfg->GetString("Messages", "ChestFontAlign", "Center");
	mfChestMessageRowWordWrap = gpBase->mpMenuCfg->GetFloat("Messages", "ChestRowWordWrap", 655);
	mvChestMessageTextPos = gpBase->mpMenuCfg->GetVector2f("Messages", "ChestTextPos", cVector2f(400,200));
	mvChestChoiceTextPos = gpBase->mpMenuCfg->GetVector2f("Messages", "ChestTextChoicePos", cVector2f(340,400));
	mvChestChoiceTextSep  = gpBase->mpMenuCfg->GetVector2f("Messages", "ChestTextChoiceSeparation", cVector2f(125, 0));
	mChestTextColor = gpBase->mpMenuCfg->GetColor("Messages", "ChestTextColor", cColor(1, 1));
	mChestChoiceColor = gpBase->mpMenuCfg->GetColor("Messages", "ChestTextChoiceColor", cColor(1.0f, 1.0f, 0.88f, 1.0f));
	mChestButtonColor = gpBase->mpMenuCfg->GetColor("Messages", "ChestTextButtonColor", cColor(1, 1));
	msChestMessageCallback.clear();

	mpBlackGfx = pGui->CreateGfxFilledRect(cColor(0, 1), eGuiMaterial_Alpha);

	////////////////////////
	// Quest Message
	msQuestAddedSound = gpBase->mpMenuCfg->GetString("Messages", "QuestAddedSound", "");

	tString sQuestAddedImage = gpBase->mpMenuCfg->GetString("Messages", "QuestAddedIcon","");
	if(sQuestAddedImage != "")	mpQuestAddedIcon = pGui->CreateGfxImage(gpBase->GetHudFolder() + sQuestAddedImage, eGuiMaterial_Alpha);
	else						mpQuestAddedIcon = NULL;
	mvQuestIconPadding = gpBase->mpMenuCfg->GetVector2f("Messages","QuestAddedIconPadding", cVector2f(20.0f));
	mfQuestAddedMessageDuration = gpBase->mpMenuCfg->GetFloat("Messages", "QuestAddedMessageDuration", 3);
	mbQuestMessageOscillate = gpBase->mpMenuCfg->GetBool("Messages", "QuestAddedMessageOscillate", true);

	////////////////////////
	// Game Message
	mpFont = NULL;

	mvFontSize = gpBase->mpMenuCfg->GetVector2f("Messages", "GameMessageFontSize", 18);
	mfGameMessageMaxWidth = gpBase->mpMenuCfg->GetFloat("Messages", "GameMessageMaxWidth", 700);
	mfGameMessagePadY = gpBase->mpMenuCfg->GetFloat("Messages", "GameMessagePadY", 2);
	mfGameMessageTextStartY = gpBase->mpMenuCfg->GetFloat("Messages", "GameMessageTextStartY", 345);
	mGameMessageTextColor = gpBase->mpMenuCfg->GetColor("Messages", "GameMessageTextColor", cColor(1, 1));

	////////////////////////
	// Item Pick Up Message
	mfItemPickupMessageDuration = gpBase->mpMenuCfg->GetFloat("Messages", "ItemPickupMessageDuration", 4.0);
	mvVisualMessageIconPadding = gpBase->mpMenuCfg->GetVector2f("Messages", "ItemPickupMessageIconPadding", cVector2f(20.0f));
	mbVisualMessageOscillate = gpBase->mpMenuCfg->GetBool("Messages", "ItemPickupMessageOscillate", true);

	for (int i = 0; i < kMAX_VISUAL_MESSAGES; ++i)
		ClearVisualMessageSlot(i);

	mlMessageGfxBufferCount = 0;
	for (int i = 0; i < kMAX_VISUAL_MESSAGES; ++i)
		msMessageGfxBuffer[i] = "";

	////////////////////////
	// Achievement Message

	for (int i = 0; i < 2; ++i)
		mfAchievementMessageDuration[i] = gpBase->mpMenuCfg->GetFloat("Messages", "AchievementMessageDuration", 5);	
	mvAchievementMessageIconPadding = gpBase->mpMenuCfg->GetVector2f("Messages", "AchievementMessageIconPadding", cVector2f(20.0f));
	mbAchievementMessageOscillate = gpBase->mpMenuCfg->GetBool("Messages", "AchievementMessageOscillate", true);

	ResetAchievementVars();
}

//-----------------------------------------------------------------------

cLuxMessageHandler::~cLuxMessageHandler()
{
	ResetAchievementVars();
	RemoveChestInputReg();
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// PUBLIC METHODS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

void cLuxMessageHandler::LoadFonts()
{
	//////////////////
	// Message font
	tString sFontFile = gpBase->mpMenuCfg->GetString("Messages", "DefaultFont", "game_hints.fnt");
	
	mpFont = LoadFont(sFontFile);

	if (mpFont == NULL)
		mpFont = LoadFont("game_hints.fnt");

	//////////////////
	// Chest fonts
	mpChestFont[0] = LoadFont(gpBase->mpMenuCfg->GetString("Messages", "ChestFont",			sFontFile));
	mpChestFont[1] = LoadFont(gpBase->mpMenuCfg->GetString("Messages", "ChestChoiceFont",	sFontFile));
	mpChestFont[2] = LoadFont(gpBase->mpMenuCfg->GetString("Messages", "ChestButtonFont",	sFontFile));

	for (int i = 0; i < 3; i++)
	{
		if (mpChestFont[i] == NULL)
			mpChestFont[i] = LoadFont("game_hints.fnt");
	}
}

void cLuxMessageHandler::OnStart()
{
	
}

//-----------------------------------------------------------------------

void cLuxMessageHandler::Reset()
{
	mbChestMessageActive = false;
	mfChestMessageAlpha =0;

	mbQuestMessageActive = false;
	mfQuestMessageAlpha = 0;
	mfQuestMessageTime = 0;
	msQuestMessageButtonText.clear();

	mQuestOscill.SetUp(0,1,0, 1,1);
	mVisualMessageOscill.SetUp(0, 1, 1, 1, 1);

	mvChestTextLines.clear();
	mpChestUICallback = NULL;
	mbChestShowYesNo = false;

	mfMessageAlpha =0;
	mfMessageTime = 0;
}

//-----------------------------------------------------------------------

void cLuxMessageHandler::LoadUserConfig()
{
	mbShowSubtitles = gpBase->mpUserConfig->GetBool("Game", "ShowSubtitles", true);
	mbShowEffectSubtitles = mbShowSubtitles;
	mbAnimateSubtitles = gpBase->mpUserConfig->GetBool("Game", "AnimateSubtitles", false);
	mItemPickUpMessageStyle = (eLuxItemPickUpStyle)gpBase->mpUserConfig->GetInt("Game", "ItemPickUpStyle", 1);
}

//-----------------------------------------------------------------------

void cLuxMessageHandler::SaveUserConfig()
{
	gpBase->mpUserConfig->SetBool("Game", "ShowSubtitles", mbShowSubtitles);
	gpBase->mpUserConfig->SetBool("Game", "ShowEffectSubtitles", mbShowSubtitles);
	gpBase->mpUserConfig->SetBool("Game", "AnimateSubtitles", mbAnimateSubtitles);
	gpBase->mpUserConfig->SetInt("Game", "ItemPickUpStyle", (int)mItemPickUpMessageStyle);
}

//-----------------------------------------------------------------------

void cLuxMessageHandler::OnMapEnter(cLuxMap *apMap)
{
	Reset();
}

void cLuxMessageHandler::OnMapLeave(cLuxMap *apMap)
{
}

//-----------------------------------------------------------------------

void cLuxMessageHandler::StarQuestAddedMessage()
{
	if(mbQuestMessageActive) return;

	if (!gpBase->mpJournal->CanShowQuestLog()) return;

	mbQuestMessageActive = true;
	mfQuestMessageAlpha =0;
	mfQuestMessageTime =0;
	msQuestMessageButtonText.clear();

	///////////////
	// Get input for easy diff
	if (gpBase->GetDifficulty() != eLuxDifficultyLevel_Easy) return;

	gpBase->mpHelpFuncs->ParseStringWithInputGfx(_W("$ButQuestLog"), msQuestMessageButtonText, mvQuestMessageButtonGfx);
}


//-----------------------------------------------------------------------

void cLuxMessageHandler::StartChestMessage(const tWString& asText, bool abYesNo, iLuxMessageCallback *apCallback)
{
	mvChestTextLines.clear();
	
    mpFont->GetWordWrapRows(mfChestMessageRowWordWrap,mvFontSize.y+2, mvChestFontSize, gpBase->mpHelpFuncs->ParseString(asText),&mvChestTextLines);
	mbChestShowYesNo = abYesNo;
	mpChestUICallback = apCallback;

	SetChestMessageActive(true);
}

void cLuxMessageHandler::StartChestMessage(const tWString& asText, bool abYesNo, const tString& asCallback)
{
	StartChestMessage(asText, abYesNo, NULL);
	msChestMessageCallback = asCallback;
}

//-----------------------------------------------------------------------

void cLuxMessageHandler::SetMessage(const tWString& asText, float afTime)
{
	tWString sParsedText = gpBase->mpHelpFuncs->ParseString(asText);
	mfMessageAlpha =0.0f;
	mfMessageTime = afTime <=0 ? gpBase->mpHelpFuncs->GetStringDuration(sParsedText) : afTime;
	
	mvMessageRows.clear();

	mpFont->GetWordWrapRows(mfGameMessageMaxWidth,mvFontSize.y+ mfGameMessagePadY,mvFontSize, sParsedText, &mvMessageRows);
}

//-----------------------------------------------------------------------

void cLuxMessageHandler::SetVisualMessage(tString& asImage)
{
	int lFreeSlot = -1;

	for (int i = 0; i < kMAX_VISUAL_MESSAGES; ++i)
	{
		if (mpMessageGfx[i] == NULL)
		{
			lFreeSlot = i;
			break;
		}
	}

	if (lFreeSlot < 0)
	{
		if (asImage == "")  return;
		if (mlMessageGfxBufferCount >= kMAX_VISUAL_MESSAGES) return;

		msMessageGfxBuffer[mlMessageGfxBufferCount] = asImage;
		++mlMessageGfxBufferCount;
		mfImageDuration[0] = mfItemPickupMessageDuration;

		return;
	}

	mpMessageGfx[lFreeSlot] = gpBase->mpGameHudSet->GetGui()->CreateGfxImage(asImage, eGuiMaterial_Alpha);
	if (mpMessageGfx[lFreeSlot] == NULL)
	{
		ClearVisualMessageSlot(lFreeSlot);
		return;
	}

	mfImageAlpha[lFreeSlot]		= 0.0f;
	mfImageDuration[lFreeSlot]  = 0.0f;
	mvMessageGfxPos[lFreeSlot]  = gpBase->mvHudVirtualCenterSize / 2;

	UpdateVisualMessagePositions();
}

//-----------------------------------------------------------------------

void cLuxMessageHandler::SetAchievementMessage(cGuiGfxElement* apIcon)
{
	if (!apIcon)
	{
		Error("Can't show Achievement Unlocked Message. Graphic does not exist.\n");
		return;
	}

	for (int i = 0; i < 2; ++i)
	{
		if (mpAchievementMessageGfx[i] == apIcon)
			return;
	}

	for (size_t i = 0; i < mvAchievementMessageQueue.size(); ++i)
	{
		if (mvAchievementMessageQueue[i] == apIcon)
			return;
	}

	int lIdx = -1;

	if (mpAchievementMessageGfx[0] == NULL)
		lIdx = 0;
	else if (mpAchievementMessageGfx[1] == NULL)
		lIdx = 1;

	if (lIdx < 0)
	{
		mvAchievementMessageQueue.push_back(apIcon);
		return;
	}

	mpAchievementMessageGfx[lIdx] = apIcon;
	mbAchievementMessageActive[lIdx] = true;
	mfAchievementMessageTime[lIdx] = 0.0f;
	mfAchievementMessageAlpha[lIdx] = 0.0f;
	mfAchievementMessageDuration[lIdx] = 4.0f;

	cVector2f vPadding = mvAchievementMessageIconPadding;
	float fOffsetX[2] = { 0.0f, mfAchievementImageSize + vPadding.x };

	mvAchievementMessagePos[lIdx] = cVector3f(
		gpBase->mvHudVirtualStartPos.x + vPadding.x + fOffsetX[lIdx],
		gpBase->mvHudVirtualSize.y - mfAchievementImageSize - vPadding.y,
		10.0f
	);
}

//-----------------------------------------------------------------------

void cLuxMessageHandler::Update(float afTimeStep)
{
	////////////////////////////////
	// Message
	if(mfMessageTime > 0)
	{
		mfMessageTime -= afTimeStep;
		
		mfMessageAlpha += afTimeStep* 4.0f;
		if(mfMessageAlpha > 1) mfMessageAlpha =1;
	}
	else if(mfMessageAlpha > 0)
	{
		mfMessageAlpha -= afTimeStep * 8.0f;
		if(mfMessageAlpha < 0) mfMessageAlpha =0;
	}
	// Message
	////////////////////////////////


	////////////////////////////////
	// Quest message
	if(mbQuestMessageActive)
	{
		if(mfQuestMessageAlpha < 0.1)
		{
			mfQuestMessageAlpha += afTimeStep;
			if(mfQuestMessageAlpha >= 0.1)
				gpBase->mpHelpFuncs->PlayGuiSoundData(msQuestAddedSound, eSoundEntryType_Gui, true); //Have it here so that is not played directly!
		}
		else if(mfQuestMessageAlpha < 1)
		{
			mfQuestMessageAlpha += afTimeStep;
			if(mfQuestMessageAlpha > 1)
			{
				mfQuestMessageAlpha =1;
			}
		}
		else
		{
			mfQuestMessageTime += afTimeStep;
			if(mfQuestMessageTime >
				(mfQuestAddedMessageDuration * (gpBase->GetDifficulty() == eLuxDifficultyLevel_Easy ? 2 : 1)))
			{
				mbQuestMessageActive = false;
			}
		}
	}
	else if(mfQuestMessageAlpha > 0)
	{
		mfQuestMessageAlpha -= afTimeStep;
		if(mfQuestMessageAlpha <0) mfQuestMessageAlpha =0;
	}

	if(mfQuestMessageAlpha >0) mQuestOscill.Update(afTimeStep);
	// Quest message
	////////////////////////////////


	////////////////////////////////
	// Chest message
	if(mbChestMessageActive)
	{
		mfChestMessageAlpha += afTimeStep * 2.0f;
		if (mfChestMessageAlpha > 1)mfChestMessageAlpha = 1;
	}
	else
	{
		mfChestMessageAlpha -= afTimeStep * 2.0f;
		if (mfChestMessageAlpha < 0) mfChestMessageAlpha =0;
	}
	// Chest message
	////////////////////////////////


	////////////////////////////////
	// Visual message
	bool bFlashActive = false;

	for (int i = 0; i < kMAX_VISUAL_MESSAGES; ++i)
	{
		if (mpMessageGfx[i] == NULL) continue;

		mfImageDuration[i] += afTimeStep;

		// FADE-IN / HOLD
		if (mfImageDuration[i] < mfItemPickupMessageDuration)
		{
			if (mfImageAlpha[i] < 1.0f)
			{
				mfImageAlpha[i] += afTimeStep * 30.0f;
				if (mfImageAlpha[i] > 1.0f)
					mfImageAlpha[i] = 1.0f;
			}
		}
		// FADE-OUT
		else
		{
			mfImageAlpha[i] -= afTimeStep;
		}

		mvMessageGfxPos[i] = mvMessageGfxPos[i] +
			(mvMessageGfxFinalPos[i] - mvMessageGfxPos[i]) * 3.0f * afTimeStep;

		if (mfImageDuration[i] >= 0.8f)
			bFlashActive = true;
		
		if (mfImageAlpha[i] <= 0.0f)
		{
			RemoveVisualMessage(i);

			tString sBufferedImage;
			if (PopVisualMessageBuffer(sBufferedImage))
			{
				SetVisualMessage(sBufferedImage);
			}

			--i;
		}
	}

	if (bFlashActive)
		mVisualMessageOscill.Update(afTimeStep);

	// Visual message
	////////////////////////////////

	////////////////////////////////
	// Achievement Message
	for (int i = 0; i < 2; ++i)
	{
		if (!mpAchievementMessageGfx[i]) continue;

		if (mbAchievementMessageActive[i])
		{

			//	<--|-------------------->
			if (mfAchievementMessageAlpha[i] < 0.1f)
			{
				mfAchievementMessageAlpha[i] += afTimeStep;
				if (mfAchievementMessageAlpha[i] >= 0.1)
				{
					//Play sound?
				}
					
			}
			//	<----|------------------>
			else if (mfAchievementMessageAlpha[i] < 1)
			{
				mfAchievementMessageAlpha[i] += afTimeStep;
				if (mfAchievementMessageAlpha[i] > 1)
				{
					mfAchievementMessageAlpha[i] = 1;
				}
			}
			//	<-----------|----------->
			else
			{
				mfAchievementMessageTime[i] += afTimeStep;
				if (mfAchievementMessageTime[i] > mfAchievementMessageDuration[i])
				{
					mbAchievementMessageActive[i] = false;
				}
			}
		}
		//		<-------------------|--->
		else if (mfAchievementMessageAlpha[i] > 0)
		{
			mfAchievementMessageAlpha[i] -= afTimeStep;
			
			if (mfAchievementMessageAlpha[i] < 0.0f)
				mfAchievementMessageAlpha[i] = 0.0f;
		}
		//		<----------------------|>
		else
		{
			mfAchievementMessageTime[i] = 0.0f;
			mfAchievementMessageAlpha[i] = 0.0f;
			mfAchievementMessageDuration[i] = 0.0f;
			mpAchievementMessageGfx[i] = NULL;
			mbAchievementMessageActive[i] = false;
		}

	}

	if (mfAchievementMessageAlpha[0] > 0 ||
		mfAchievementMessageAlpha[1] > 0)
	{
		mvAchievementMessageOscill.Update(afTimeStep);
	}

	UpdateAchievementQueue();
	// Achievement Message
	////////////////////////////////


}

//-----------------------------------------------------------------------

void cLuxMessageHandler::OnDraw(float afFrameTime)
{
	DrawVisualMessage();
	DrawMessage();
	DrawChestMessage();
	DrawQuestAdded();
	DrawAchievementMessage();
}
//-----------------------------------------------------------------------

void cLuxMessageHandler::OnChestUIInteraction(int alButton, int alType)
{
	bool bHideMessage = !mbChestShowYesNo;
	bool bYes = false;

	if (mbChestShowYesNo)
	{
		bool bChoiceAction = false;

		switch (alType)
		{
		case 0: bChoiceAction = (alButton == eGuiMouseButton_Left)	|| (alButton == eGuiMouseButton_Right);break; 
		case 1: bChoiceAction = (alButton == eUIButton_Primary)		|| (alButton == eUIButton_Secondary);break;
		case 2: bChoiceAction = (alButton == eKey_Return)			|| (alButton == eKey_Escape);break;
		}

		if (bChoiceAction)
		{
			bYes = false;

			switch (alType)
			{
			case 0: bYes = (alButton == eGuiMouseButton_Left);break;
			case 1: bYes = (alButton == eUIButton_Primary);break;
			case 2: bYes = (alButton == eKey_Return);break;
			}

			if (mpChestUICallback)
				mpChestUICallback->OnPress(bYes);

			bHideMessage = true;
		}
	}

	if (bHideMessage)
	{
		cLuxMap* pMap = gpBase->mpMapHandler->GetCurrentMap();

		if (!msChestMessageCallback.empty())
		{
			pMap->RunScript(msChestMessageCallback + "(" + (bYes ? "true" : "false") + ")");
			msChestMessageCallback.clear();
		}

		SetChestMessageActive(false);
	}
}

//-----------------------------------------------------------------------

void cLuxMessageHandler::SetChestMessageActive(bool abX)
{

	if (mbChestMessageActive == abX) return;

	if (abX)
	{
		gpBase->mpInputHandler->ChangeState(eLuxInputState_Chest);
		gpBase->mpGameHudSet->SetActive(true);
		gpBase->mpEngine->GetGui()->SetFocus(gpBase->mpGameHudSet);

		gpBase->mpGameHudSet->SetDefaultFocusNavWidget(mpChestWidgetInputReg);
		gpBase->mpGameHudSet->SetFocusedWidget(mpChestWidgetInputReg);
	}
	else
	{
		gpBase->mpGameHudSet->SetDefaultFocusNavWidget(NULL);
		gpBase->mpGameHudSet->SetFocusedWidget(NULL);
		gpBase->mpInputHandler->ChangeState(eLuxInputState_Game);
	}

	mbChestMessageActive = abX;

	gpBase->mpMapHandler->SetUpdateActive(mbChestMessageActive? false : true);
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// PRIVATE METHODS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

void cLuxMessageHandler::DrawVisualMessage()
{
	for (int i = 0; i < kMAX_VISUAL_MESSAGES; ++i)
	{
		if (mpMessageGfx[i] == NULL) continue;

		cVector2f vIconSize = mpQuestAddedIcon->GetImageSize();
		cVector2f vMsgSize = mpMessageGfx[i]->GetImageSize();

		float fScale = vIconSize.y / vMsgSize.y;
		cVector2f vImgSize(vMsgSize.x * fScale, vIconSize.y);

		gpBase->mpGameHudSet->DrawGfx(
			mpMessageGfx[i],
			cVector3f(mvMessageGfxPos[i].x, mvMessageGfxPos[i].y, 20.0f),
			vImgSize,cColor(1, mfImageAlpha[i]));

		if (!mbVisualMessageOscillate) continue;

		for (int k = 0; k < 2; ++k)
		{
			gpBase->mpGameHudSet->DrawGfx(
				mpMessageGfx[i],
				cVector3f(mvMessageGfxPos[i].x, mvMessageGfxPos[i].y, 20.0f + (float)k),
				vImgSize,cColor(mfImageAlpha[i] * mVisualMessageOscill.val, 1),eGuiMaterial_Additive);
		}
	}
}

//-----------------------------------------------------------------------

void cLuxMessageHandler::RemoveVisualMessage(int alIdx)
{
	if (mpMessageGfx[alIdx])
	{
		//Log("Destroying Visual Message GFX: %s\n", mpMessageGfx[alIdx]->GetImage()->GetName().c_str());
		gpBase->mpGameHudSet->GetGui()->DestroyGfx(mpMessageGfx[alIdx]);
	}

	for (int i = alIdx; i < kMAX_VISUAL_MESSAGES - 1; ++i)
	{
		mpMessageGfx[i] = mpMessageGfx[i + 1];
		mfImageAlpha[i] = mfImageAlpha[i + 1];
		mfImageDuration[i] = mfImageDuration[i + 1];
		mvMessageGfxPos[i] = mvMessageGfxPos[i + 1];
		mvMessageGfxFinalPos[i] = mvMessageGfxFinalPos[i + 1];
	}

	ResetVisualMessageSlot(kMAX_VISUAL_MESSAGES - 1);
	UpdateVisualMessagePositions();
}

void cLuxMessageHandler::ResetVisualMessageSlot(int alIdx)
{
	mpMessageGfx[alIdx] = NULL;
	mfImageAlpha[alIdx] = 0.0f;
	mfImageDuration[alIdx] = 0.0f;
	mvMessageGfxPos[alIdx] = cVector2f(0, 0);
	mvMessageGfxFinalPos[alIdx] = cVector2f(0, 0);
}

//-----------------------------------------------------------------------

void cLuxMessageHandler::UpdateVisualMessagePositions()
{
	cVector2f vIconSize = mpQuestAddedIcon->GetActiveSize();

	for (int i = 0; i < kMAX_VISUAL_MESSAGES; ++i)
	{
		if (mpMessageGfx[i] == NULL)
			continue;

		cVector2f vPos2D = gpBase->mvHudVirtualCenterSize - vIconSize - mvVisualMessageIconPadding;
		vPos2D.x -= vIconSize.x;
		vPos2D.x -= i * (vIconSize.x + mvVisualMessageIconPadding.x);

		cVector3f vPos(vPos2D.x, vPos2D.y, 10.0f);
		vPos -= gpBase->mvHudVirtualStartPos;

		mvMessageGfxFinalPos[i] = cVector2f(vPos.x, vPos.y);
	}
}

bool cLuxMessageHandler::PopVisualMessageBuffer(tString& asImage)
{
	if (mlMessageGfxBufferCount <= 0) return false;

	asImage = msMessageGfxBuffer[0];

	for (int i = 0; i < mlMessageGfxBufferCount - 1; ++i)
		msMessageGfxBuffer[i] = msMessageGfxBuffer[i + 1];

	msMessageGfxBuffer[mlMessageGfxBufferCount - 1] = "";
	--mlMessageGfxBufferCount;
	return true;
}

void cLuxMessageHandler::ClearVisualMessageSlot(int alIdx)
{
	mpMessageGfx[alIdx] = NULL;
	mfImageAlpha[alIdx] = 0.0f;
	mfImageDuration[alIdx] = 0.0f;
	mvMessageGfxPos[alIdx] = cVector2f(0, 0);
	mvMessageGfxFinalPos[alIdx] = cVector2f(0, 0);
}

//-----------------------------------------------------------------------

void cLuxMessageHandler::DrawQuestAdded()
{
	if(mfQuestMessageAlpha <= 0 || mpQuestAddedIcon==NULL) return;

	cVector2f vPos2D = gpBase->mvHudVirtualCenterSize - mpQuestAddedIcon->GetActiveSize() - mvQuestIconPadding;
	cVector3f vPos(vPos2D.x, vPos2D.y, 10);
	vPos -= gpBase->mvHudVirtualStartPos;//minus since coordinates are negative!

	//////////////////////
	// Draw icon 
	mvQuestAddedGfxPos = cVector2f(vPos.x, vPos.y);
	cColor alphaCol = cColor(1, mfQuestMessageAlpha);
	
	gpBase->mpGameHudSet->DrawGfx(mpQuestAddedIcon, vPos, -1, alphaCol);

	if (mbQuestMessageOscillate)
	{
		for (int i = 0; i < 2; ++i)
			gpBase->mpGameHudSet->DrawGfx(mpQuestAddedIcon, vPos + cVector3f(0, 0, 1), -1, 
				cColor(mfQuestMessageAlpha * mQuestOscill.val, 1), eGuiMaterial_Additive);
	}

	//////////////////////
	// Draw text on easy
	if(!msQuestMessageButtonText.empty() && gpBase->GetDifficulty() == eLuxDifficultyLevel_Easy)
	{
		cVector3f vButtonPos = vPos;
		vButtonPos.x += mpQuestAddedIcon->GetActiveSize().x * 0.5f;
		vButtonPos.y += mpQuestAddedIcon->GetActiveSize().y;
		vButtonPos.y -= mvFontSize.y* 0.5f;
		vButtonPos.z += 1;

		gpBase->mpGameHudSet->DrawFontWithGfx(
			mpFont,
			vButtonPos,
			mvFontSize,
			alphaCol,
			eFontAlign_Center,
			eGuiMaterial_FontNormal,
			msQuestMessageButtonText,
			mvQuestMessageButtonGfx);
	}
}

//-----------------------------------------------------------------------

void cLuxMessageHandler::DrawAchievementMessage()
{
	for (int i = 0; i < 2; ++i)
	{
		if (mfAchievementMessageAlpha[i] <= 0) continue;

		if (mpAchievementMessageGfx[i])
		{
			gpBase->mpGameHudSet->DrawGfx(mpAchievementMessageGfx[i],
				cVector3f(mvAchievementMessagePos[i].x, mvAchievementMessagePos[i].y, 20),
				mfAchievementImageSize, cColor(1, mfAchievementMessageAlpha[i]),
				eGuiMaterial_Alpha);

			if (!mbAchievementMessageOscillate) continue;

			for (int j = 0; j < 2; ++j)
			{
				gpBase->mpGameHudSet->DrawGfx(mpAchievementMessageGfx[i],
					cVector3f(mvAchievementMessagePos[i].x, mvAchievementMessagePos[i].y, 21.0f + (float)j),
					mfAchievementImageSize, cColor(mfAchievementMessageAlpha[i] * mvAchievementMessageOscill.val, 1),
					eGuiMaterial_Additive);
			}
		}
	}
}

//-----------------------------------------------------------------------

void cLuxMessageHandler::DrawMessage()
{
	if(mfMessageAlpha <= 0) return;

	float fAlpha = mfMessageAlpha;
	if(mfChestMessageAlpha > 0)
	{
		fAlpha = mfMessageAlpha * (1-mfChestMessageAlpha);
	}
	
	cVector3f vTextPos = cVector3f(gpBase->mvHudVirtualCenterSize.x/2, mfGameMessageTextStartY, 4);
	for(size_t i=0; i<mvMessageRows.size(); ++i)
	{
		cColor cColor = mGameMessageTextColor;
		cColor.a = fAlpha;
		gpBase->mpGameHudSet->DrawFont(mvMessageRows[i], mpFont,vTextPos,mvFontSize, cColor,eFontAlign_Center);
		vTextPos.y += mvFontSize.y+ mfGameMessagePadY;
	}
}

//-----------------------------------------------------------------------

static void CreateChestButtonPrompt(bool abYes, tWString& asOutText, std::vector<cTextInlineGfx>& avOutGfx)
{
	asOutText = _W("");
	avOutGfx.clear();

	bool bWantGamepad = gpBase->mpInputHandler->IsGamepadPresent() &&
		gpBase->mpInputHandler->GetLastUserInputType() == eUserInputType_Gamepad;

	if (bWantGamepad)
	{
		eGamepadButton button = abYes ? eGamepadButton_A : eGamepadButton_B;
		tString sName = gpBase->mpEngine->GetInput()->GetGamepad(0)->ButtonToString(button);

		cGuiGfxElement* pIcon = gpBase->mpInputHandler->GetGamepadButtonIcon(button);
		if (pIcon)
		{
			asOutText = _W("{gfx}");
			avOutGfx.push_back(cTextInlineGfx(pIcon));
		}
		else
		{
			asOutText = kTranslate("ButtonNames", sName);
		}

		return;
	}

	eMouseButton mouseButton = abYes ? eMouseButton_Left : eMouseButton_Right;
	tString sName = gpBase->mpEngine->GetInput()->GetMouse()->ButtonToString(mouseButton);

	cGuiGfxElement* pIcon = gpBase->mpInputHandler->GetMouseButtonIcon(mouseButton);
	if (pIcon)
	{
		asOutText = _W("{gfx}");
		avOutGfx.push_back(cTextInlineGfx(pIcon));
	}
	else
	{
		asOutText = kTranslate("ButtonNames", sName);
	}
}

void cLuxMessageHandler::DrawChestMessage()
{
	if(mfChestMessageAlpha <= 0) return;

	////////////////////////
	// Black background
	gpBase->mpGameHudSet->DrawGfx(
		mpBlackGfx,
		cVector3f(gpBase->mvHudVirtualStartPos.x, gpBase->mvHudVirtualStartPos.y, 3.0f),
		gpBase->mvHudVirtualSize,
		cColor(1, mfChestMessageAlpha * 0.5f));

	////////////////////////
	// Text
	eFontAlign fontAlign = eFontAlign_Left;
	if (cString::GetFirstStringPos(cString::ToLowerCase(msChestFontAlign), "center") != -1)
		fontAlign = eFontAlign_Center;
	else if (cString::GetFirstStringPos(cString::ToLowerCase(msChestFontAlign), "right") != -1)
		fontAlign = eFontAlign_Right;

	cVector3f vTextPos = cVector3f(mvChestMessageTextPos.x, mvChestMessageTextPos.y, 4.0f);

	for(size_t i=0; i< mvChestTextLines.size(); ++i)
	{
		cColor textCol = mChestTextColor;
		textCol.a *= mfChestMessageAlpha;

		gpBase->mpGameHudSet->DrawFont(mvChestTextLines[i], mpChestFont[0],vTextPos,mvChestFontSize, textCol, fontAlign);

		vTextPos.y += mvFontSize.y+2;
	}

	////////////////////////
	// Yes / No
	cColor choiceCol = mChestChoiceColor;
	choiceCol.a *= mfChestMessageAlpha;

	if(mbChestShowYesNo)
	{
		vTextPos = cVector3f(mvChestChoiceTextPos.x, mvChestChoiceTextPos.y, 4.0f);

		cColor buttCol = mChestButtonColor;
		buttCol.a *= mfChestMessageAlpha;

		float fAdd = mvChestChoiceFontSize.y > mvChestButtonFontSize.y ? mvChestChoiceFontSize.y : mvChestButtonFontSize.y;

		///////////
		// Yes + button
		tWString sChoice = kTranslate("Game", "Chest_Yes");
		gpBase->mpGameHudSet->DrawFont(sChoice, mpChestFont[1], vTextPos, mvChestChoiceFontSize, choiceCol, fontAlign);

		vTextPos.y += fAdd * 1.1f;
		tWString sButton;
		
		std::vector<cTextInlineGfx> vButtonGfx;

		CreateChestButtonPrompt(true, sButton, vButtonGfx);
		
		gpBase->mpGameHudSet->DrawFontWithGfx(
			mpChestFont[2],
			vTextPos,
			mvChestButtonFontSize,
			buttCol,
			fontAlign,
			eGuiMaterial_FontNormal,
			sButton,
			vButtonGfx);

		///////////
		// No + button
		vTextPos = cVector3f(
			mvChestChoiceTextPos.x + mvChestChoiceTextSep.x, 
			mvChestChoiceTextPos.y + mvChestChoiceTextSep.y, 
			4.0f);

		sChoice = kTranslate("Game", "Chest_No");
		gpBase->mpGameHudSet->DrawFont(sChoice, mpChestFont[1], vTextPos, mvChestChoiceFontSize, choiceCol, fontAlign);
		vTextPos.y += fAdd * 1.1f;

		CreateChestButtonPrompt(false, sButton, vButtonGfx);

		gpBase->mpGameHudSet->DrawFontWithGfx(
			mpChestFont[2],
			vTextPos,
			mvChestButtonFontSize,
			buttCol,
			fontAlign,
			eGuiMaterial_FontNormal,
			sButton,
			vButtonGfx);

	}
	else
	{
		vTextPos.y = mvChestChoiceTextPos.y;
		gpBase->mpGameHudSet->DrawFont(kTranslate("Game", "Chest_Continue"), mpChestFont[1], vTextPos, mvChestChoiceFontSize, choiceCol, fontAlign);
	}
}

//-----------------------------------------------------------------------

void cLuxMessageHandler::ResetAchievementVars()
{
	for (int i = 0; i < 2; ++i)
	{
		mpAchievementMessageGfx[i] = NULL;
		mvAchievementMessagePos[i] = 0;
		mfAchievementMessageTime[i] = 0;
		mfAchievementMessageDuration[i] = 0;
		mfAchievementMessageAlpha[i] = 0;
		mbAchievementMessageActive[i] = false;
	}
	mfAchievementImageSize = 256.0f * (gpBase->mpEngine->GetGraphics()->GetLowLevel()->GetScreenSizeFloat().y / 2160.0f);
	mvAchievementMessageOscill.SetUp(0, 1, 1, 1, 1);
}

//-----------------------------------------------------------------------

void cLuxMessageHandler::UpdateAchievementQueue()
{
	while (mvAchievementMessageQueue.empty() == false)
	{
		int lIdx = -1;

		if (mpAchievementMessageGfx[0] == NULL)
			lIdx = 0;
		else if (mpAchievementMessageGfx[1] == NULL)
			lIdx = 1;
		else
			break;

		cGuiGfxElement* pIcon = mvAchievementMessageQueue.front();
		mvAchievementMessageQueue.erase(mvAchievementMessageQueue.begin());

		SetAchievementMessage(pIcon);
	}
}

//-----------------------------------------------------------------------

void cLuxMessageHandler::UpdateAchievementMessagePositions()
{
	cVector2f vPadding = mvAchievementMessageIconPadding;

	for (int i = 0; i < 2; ++i)
	{
		float fOffsetX = (mfAchievementImageSize + vPadding.x) * (float)i;

		mvAchievementMessagePos[i] = cVector3f(
			gpBase->mvHudVirtualStartPos.x + vPadding.x + fOffsetX,
			gpBase->mvHudVirtualSize.y - mfAchievementImageSize - vPadding.y,
			10.0f
		);
	}
}

//-----------------------------------------------------------------------

bool cLuxMessageHandler::InputChestReg_Pressed(iWidget* apWidget, const cGuiMessageData& aData)
{
	OnChestUIInteraction(aData.mlVal, 0);
	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxMessageHandler, InputChestReg_Pressed);

bool cLuxMessageHandler::InputChestReg_UIPressed(iWidget* apWidget, const cGuiMessageData& aData)
{
	OnChestUIInteraction(aData.mlVal, 1);
	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxMessageHandler, InputChestReg_UIPressed);

bool cLuxMessageHandler::InputChestReg_KeyPressed(iWidget* apWidget, const cGuiMessageData& aData)
{
	OnChestUIInteraction(aData.mlVal, 2);
	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxMessageHandler, InputChestReg_KeyPressed);

//-----------------------------------------------------------------------

void cLuxMessageHandler::CreateChestInputReg()
{
	if (mpChestWidgetInputReg) return;

	mpChestWidgetInputReg = gpBase->mpGameHudSet->CreateWidgetDummy(0);
	mpChestWidgetInputReg->SetPosition(cVector3f(0, 0, 10));
	mpChestWidgetInputReg->SetSize(gpBase->mvHudVirtualCenterSize);

	mpChestWidgetInputReg->AddCallback(eGuiMessage_MouseDown, this, kGuiCallback(InputChestReg_Pressed));
	mpChestWidgetInputReg->AddCallback(eGuiMessage_UIButtonPress, this, kGuiCallback(InputChestReg_UIPressed));
	mpChestWidgetInputReg->AddCallback(eGuiMessage_KeyPress, this, kGuiCallback(InputChestReg_KeyPressed));
	mpChestWidgetInputReg->SetGlobalUIInputListener(true);
}
void cLuxMessageHandler::RemoveChestInputReg()
{
	if (!mpChestWidgetInputReg) return;

	gpBase->mpGameHudSet->SetDefaultFocusNavWidget(NULL);
	gpBase->mpGameHudSet->SetFocusedWidget(NULL);

	gpBase->mpGameHudSet->DestroyWidget(mpChestWidgetInputReg);
	mpChestWidgetInputReg = NULL;
}

//-----------------------------------------------------------------------
