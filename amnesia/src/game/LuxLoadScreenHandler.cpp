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

#include "LuxLoadScreenHandler.h"

#include "LuxHelpFuncs.h"
#include "LuxInputHandler.h"

 //-----------------------------------------------------------------------

 //////////////////////////////////////////////////////////////////////////
 // CONSTRUCTORS
 //////////////////////////////////////////////////////////////////////////

 //-----------------------------------------------------------------------

cLuxLoadScreenHandler::cLuxLoadScreenHandler() : iLuxUpdateable("LuxLoadScreenHandler")
{
	///////////////////////////////
	//Get Engine
	mpGui = gpBase->mpEngine->GetGui();
	mpScene = gpBase->mpEngine->GetScene();
	mpGraphics = gpBase->mpEngine->GetGraphics();

	///////////////////////////////
	//Setup GUI stuff
	mpGuiSkin = mpGui->CreateSkin("gui_main_menu.skin", gpBase->GetSkinScaleMul());
	mpGuiSet = mpGui->CreateSet("LoadScreen", mpGuiSkin);

	mvGuiSetCenterSize = gpBase->mvHudVirtualCenterSize;
	LuxCalcGuiSetScreenOffset(mvGuiSetCenterSize, mvGuiSetSize, mvGuiSetOffset);
	mvGuiSetStartPos = cVector3f(-mvGuiSetOffset.x, -mvGuiSetOffset.y, 0);

	mpGuiSet->SetVirtualSize(mvGuiSetSize, -1000, 1000, mvGuiSetOffset);
	mpGuiSet->SetActive(false);

	///////////////////////////////
	//Create Viewport
	mpViewport = mpScene->CreateViewport();
	mpViewport->SetActive(false);
	mpViewport->SetVisible(false);

	mpViewport->AddGuiSet(mpGuiSet);

	///////////////////////////////
	//Load graphics
	mpWhiteGfx = mpGui->CreateGfxFilledRect(cColor(1, 1), eGuiMaterial_Alpha);
	mpCurrentImage = NULL;

	///////////////////////////////
	//Load config
	cConfigFile* pMenuCfg = gpBase->mpMenuCfg;

	mpFontDefault = NULL;
	mpFontLoading = NULL;

	mvLoadingFontSize = gpBase->mpMenuCfg->GetVector2f("LoadScreen", "LoadingFontSize", 17);
	mvTextFontSize = gpBase->mpMenuCfg->GetVector2f("LoadScreen", "TextFontSize", 18);
	mFontLoadColor = gpBase->mpMenuCfg->GetColor("LoadScreen", "FontLoadColor", cColor(1, 1));
	mFontLoadSpecialColor = gpBase->mpMenuCfg->GetColor("LoadScreen", "FontLoadColorSpecial", cColor(1, 0, 0, 1));
	mFontDefaultColor = gpBase->mpMenuCfg->GetColor("LoadScreen", "FontColor", cColor(1, 1));

	mfLoadingY = gpBase->mpMenuCfg->GetFloat("LoadScreen", "LoadingY", 550);

	mfTextPadY = gpBase->mpMenuCfg->GetFloat("LoadScreen", "TextPadY", 2);
	mfTextWithImageY = gpBase->mpMenuCfg->GetFloat("LoadScreen", "TextWithImageY", 375);
	mfTextAloneY = gpBase->mpMenuCfg->GetFloat("LoadScreen", "TextAloneY", 250);
	mfImageY = gpBase->mpMenuCfg->GetFloat("LoadScreen", "ImageY", 5);
	mfTextMaxWidth = gpBase->mpMenuCfg->GetFloat("LoadScreen", "TextMaxWidth", 550);

	mfFadeOutTime = gpBase->mpMenuCfg->GetFloat("LoadScreen", "FadeOutTime", 0.5f);

	///////////////////////////////
	// Variables
	mbOneShotLoadText = false;
}

//-----------------------------------------------------------------------

cLuxLoadScreenHandler::~cLuxLoadScreenHandler()
{
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// PUBLIC METHODS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

void cLuxLoadScreenHandler::LoadFonts()
{
	tString sDefFontFile = gpBase->mpMenuCfg->GetString("LoadScreen", "DefaultFont", "game_default.fnt");
	mpFontDefault = LoadFont(sDefFontFile);

	if(mpFontDefault == NULL)
		mpFontDefault = LoadFont("game_default.fnt");

	tString sLoadFontFile = gpBase->mpMenuCfg->GetString("LoadScreen", "LoadingFont", sDefFontFile);
	mpFontLoading = LoadFont(sLoadFontFile);

	if (mpFontLoading == NULL)
		mpFontLoading = LoadFont("game_default.fnt");
}

//-----------------------------------------------------------------------

void cLuxLoadScreenHandler::OnStart()
{

}

//-----------------------------------------------------------------------

void cLuxLoadScreenHandler::Reset()
{
	msLoadTextCat = "";
	msLoadTextEntry = "";
	msLoadTextImage = "";
	mlTextRandomNum = 0;
	mlPrevTextNumBitFlags = 0;

	mfLoadingAlpha = 1.0f;
	mfLoadTextAlpha = 1.0f;
	mfAlpha = 0;
	mfContinueAlpha = 0;
	mbExitRequested = false;
	mState = eLuxLoadScreenState_LastEnum;

	msCurrentGameScreenTextEntry = "";

	msGameScreenEndSound = "";

	msCurrentGameScreenImage = "";

	if (mpCurrentImage)
	{
		mpGui->DestroyGfx(mpCurrentImage);
		mpCurrentImage = NULL;
		msCurrentImage = "";
	}

	mbOneShotLoadText = false;
	msOneShotLoadTextCat = "";
	msOneShotLoadTextEntry = "";
	msOneShotLoadTextImage = "";

	msCurrentGameScreenTextCat = "";
	msCurrentGameScreenTextEntry = "";
	msCurrentGameScreenImage = "";
}

//-----------------------------------------------------------------------

void cLuxLoadScreenHandler::Update(float afTimeStep)
{
	switch (mState)
	{
	case eLuxLoadScreenState_Game: UpdateGameState(afTimeStep); break;
	}
}

//-----------------------------------------------------------------------

void cLuxLoadScreenHandler::OnEnterContainer(const tString& asOldContainer)
{
	gpBase->mpInputHandler->ChangeState(eLuxInputState_LoadScreen);

	mpViewport->SetActive(true);
	mpViewport->SetVisible(true);
	mpGuiSet->SetActive(true);
}

void cLuxLoadScreenHandler::OnLeaveContainer(const tString& asNewContainer)
{
	mpViewport->SetActive(false);
	mpViewport->SetVisible(false);
	mpGuiSet->SetActive(false);
}

//-----------------------------------------------------------------------

void cLuxLoadScreenHandler::OnDraw(float afFrameTime)
{
	switch (mState)
	{
	case eLuxLoadScreenState_Game: DrawGameState(afFrameTime); break;
	}
}

//-----------------------------------------------------------------------

void cLuxLoadScreenHandler::GameScreenLoadDone(const tString& asEndSound)
{
	/////////////////////////////
	// Init variables
	mfAlpha = 1;
	mfLoadingAlpha = 1.0f;
	mfLoadTextAlpha = 1.0f;
	mfContinueAlpha = 0.0f;
	mbExitRequested = false;
	mContinuePromptOscill.SetUp(1.0f / 4.0f, 1.0f, 0.0f, 0.5f, 0.5f);
	mState = eLuxLoadScreenState_Game;
	msGameScreenEndSound = asEndSound;

	mbOneShotLoadText = false;
	msOneShotLoadTextCat = "";
	msOneShotLoadTextEntry = "";
	msOneShotLoadTextImage = "";

	/////////////////////////////
	// Change State
	gpBase->SetContainer("LoadScreen");

}

//-----------------------------------------------------------------------

void cLuxLoadScreenHandler::SetupLoadText(const tString& asCat, const tString& asEntry, int alRandomNum, const tString& asImage)
{
	if (msLoadTextCat == asCat && msLoadTextEntry == asEntry && msLoadTextImage == asImage && mlTextRandomNum == alRandomNum)
	{
		return;
	}
	msLoadTextCat = asCat;
	msLoadTextEntry = asEntry;
	msLoadTextImage = asImage;
	mlTextRandomNum = alRandomNum;
	mlPrevTextNumBitFlags = 0;
}

//-----------------------------------------------------------------------

void cLuxLoadScreenHandler::DrawGameScreen()
{
	if (mbOneShotLoadText)
	{
		msCurrentGameScreenTextCat = msOneShotLoadTextCat;
		msCurrentGameScreenTextEntry = msOneShotLoadTextEntry;
		msCurrentGameScreenImage = msOneShotLoadTextImage;
	}
	else
	{
		msCurrentGameScreenTextCat = msLoadTextCat;
		msCurrentGameScreenTextEntry = GetGameScreenTextEntry();
		msCurrentGameScreenImage = msLoadTextImage;
	}

	mfLoadingAlpha = 1.0f;
	mfLoadTextAlpha = 1.0f;
	mfContinueAlpha = 0.0f;
	mbExitRequested = false;

	DrawGameScreen(gpBase->mpHelpFuncs->GetSet());
	gpBase->mpHelpFuncs->DrawSetToScreen();
}

//-----------------------------------------------------------------------

void cLuxLoadScreenHandler::DrawMenuScreen()
{
	cGuiSet* pSet = gpBase->mpHelpFuncs->GetSet();

	//////////////////////
	//Load Image
	cGuiGfxElement* pImage = gpBase->GetDifficulty() == eLuxDifficultyLevel_Hard ?
		mpGui->CreateGfxTexture("graphics/general"+gpBase->GetHudFolder()+"menu_loading_screen_hard.jpg", eGuiMaterial_Alpha, eTextureType_Rect):
		mpGui->CreateGfxTexture("graphics/general"+gpBase->GetHudFolder()+"menu_loading_screen.jpg", eGuiMaterial_Alpha, eTextureType_Rect);

	//////////////////////
	//Draw Image (always centered)
	cVector2f vImageSize = GetProperLoadingGraphicSize(pImage->GetImageSize());
	cVector3f vImageCenter = cVector3f(vImageSize.x / 2.0f, vImageSize.y / 2.0f, 0);
	cVector3f vScreenCenter = cVector3f(mvGuiSetCenterSize.x / 2.0f, mvGuiSetCenterSize.y / 2.0f, 0);

	pSet->DrawGfx(pImage, vScreenCenter - vImageCenter, vImageSize);

	//////////////////////
	// Draw Text
	cVector2f vSize(mvLoadingFontSize);
	cVector3f vPos(vScreenCenter.x, mfLoadingY, 1);

	tWString sLoading = gpBase->DeveloperMode() ?	_W("Developer Mode") : 
													kTranslate("General", "Loading");

	pSet->DrawFont(sLoading, mpFontLoading, vPos, vSize, mFontLoadColor, eFontAlign_Center);

	//////////////////////
	// Dev info
	if (gpBase->DeveloperMode())
	{
		const float fScale = gpBase->GetSkinScaleMul();

		tWString sType;

		if (gpBase->mbGameFullConversion)
			sType = _W("Full Conversion");
		else if (gpBase->mpCustomStory)
			sType = _W("Custom Story");
		else
			sType = _W("Base Game");

		tWStringVec vInfo;
		vInfo.push_back(_W("Content: ") + sType);
		vInfo.push_back(_W("Init: ") + gpBase->msInitConfigFile);
		vInfo.push_back(_W("Map: ") + cString::To16Char(gpBase->GetDeveloperMap()));

		if (gpBase->mpCustomStory)
		{
			vInfo.push_back(_W("Root: ") + gpBase->mpCustomStory->msStoryRootFolder);
		}
		else if (gpBase->mbGameFullConversion)
		{
			vInfo.push_back(_W("Root: ") + gpBase->msRootFolder);
		}

		cVector2f vInfoSize = vSize * (0.2f * fScale);

		float fY = 20.0f * fScale;

		for (size_t i = 0; i < vInfo.size(); ++i)
		{
			pSet->DrawFont(vInfo[i], mpFontLoading, cVector3f(20.0f* fScale, fY, 2.0f), vInfoSize, mFontLoadColor, eFontAlign_Left);
			fY += vInfoSize.y * 1.1f;
		}
	}

	gpBase->mpHelpFuncs->DrawSetToScreen();

	//////////////////////
	//Destroy Image
	mpGui->DestroyGfx(pImage);
}

//-----------------------------------------------------------------------

void cLuxLoadScreenHandler::DrawBlankScreen()
{

}

//-----------------------------------------------------------------------

void cLuxLoadScreenHandler::ExitPressed()
{
	if (mState == eLuxLoadScreenState_Game && mfContinueAlpha >= 1.0f)
	{
		mbExitRequested = true;
	}
}

//-----------------------------------------------------------------------

void cLuxLoadScreenHandler::SetupOneShotLoadText(const tString& asCat, const tString& asEntry, const tString& asImage)
{
	mbOneShotLoadText = true;
	msOneShotLoadTextCat = asCat;
	msOneShotLoadTextEntry = asEntry;
	msOneShotLoadTextImage = asImage;
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// PRIVATE METHODS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

void cLuxLoadScreenHandler::Exit()
{
	if (mpCurrentImage)
	{
		mpGui->DestroyGfx(mpCurrentImage);
		mpCurrentImage = NULL;
		msCurrentImage = "";
	}

	gpBase->SetContainer("Default");
	gpBase->mpInputHandler->ChangeState(eLuxInputState_Game);

	if (mState == eLuxLoadScreenState_Game)
	{
		gpBase->mpHelpFuncs->PlayGuiSoundData(msGameScreenEndSound, eSoundEntryType_Gui);
	}
}

//-----------------------------------------------------------------------

tString cLuxLoadScreenHandler::GetGameScreenTextEntry()
{
	if (msLoadTextCat == "" || msLoadTextEntry == "") return "";

	tString sEntry = msLoadTextEntry;
	if (mlTextRandomNum > 1)
	{
		int lNum = -1;
		int lIdx = cMath::RandRectl(0, mlTextRandomNum - 1);
		for (int i = 0; i < mlTextRandomNum; ++i)
		{
			if ((cMath::GetFlagBit(lIdx) & mlPrevTextNumBitFlags) == 0)
			{
				lNum = lIdx;
				break;
			}
			++lIdx;
			if (lIdx >= mlTextRandomNum) lIdx = 0;
		}

		//All area taken, just take random.
		if (lNum < 0)
		{
			mlPrevTextNumBitFlags = 0;
			lNum = cMath::RandRectl(0, mlTextRandomNum - 1);
		}

		mlPrevTextNumBitFlags |= cMath::GetFlagBit(lNum);

		if (lNum < 10)	sEntry += '0' + cString::ToString(lNum + 1);
		else			sEntry += cString::ToString(lNum + 1);
	}
	return sEntry;
}

//-----------------------------------------------------------------------

void cLuxLoadScreenHandler::LoadCurrentImage(const tString& asImage)
{
	tString sImage = "graphics/general" + gpBase->GetHudFolder() + asImage;

	if (mpCurrentImage && msCurrentImage == sImage) return;

	if (mpCurrentImage)
	{
		mpGui->DestroyGfx(mpCurrentImage);
		mpCurrentImage = NULL;
	}

	msCurrentImage = sImage;
	mpCurrentImage = mpGui->CreateGfxTexture(msCurrentImage, eGuiMaterial_Alpha, eTextureType_Rect);
}

//-----------------------------------------------------------------------

void cLuxLoadScreenHandler::UpdateGameState(float afTimeStep)
{
	if (msCurrentGameScreenTextEntry.empty())
	{
		mfAlpha -= afTimeStep * (1.0f / mfFadeOutTime);

		if (mfAlpha <= 0.0f)
		{
			mfAlpha = 0.0f;
			Exit();
		}

		return;
	}

	////////////////////////////
    // Desc & image
	if (mfLoadingAlpha > 0.0f)
	{
		mfLoadingAlpha -= afTimeStep * 0.33f;

		if (mfLoadingAlpha < 0.0f)
			mfLoadingAlpha = 0.0f;
	}

	////////////////////////////
	// Fade out "Loading"
	if (mfLoadTextAlpha > 0.0f)
	{
		mfLoadTextAlpha -= afTimeStep * 3.0f;

		if (mfLoadTextAlpha < 0.0f)
			mfLoadTextAlpha = 0.0f;

		return;
	}

	////////////////////////////
	// Fade in "Press .. to Continue"
	if (mfContinueAlpha < 1.0f)
	{
		mfContinueAlpha += afTimeStep * 4.0f;

		if (mfContinueAlpha > 1.0f)
			mfContinueAlpha = 1.0f;
	}

	////////////////////////////
	// Wait until player presses prompt
	if (!mbExitRequested)
	{
		mContinuePromptOscill.Update(afTimeStep);
		return;
	}

	////////////////////////////
	// Fade out
	mfAlpha -= afTimeStep * (1.0f / mfFadeOutTime);

	if (mfAlpha < 0.0f)
	{
		mfAlpha = 0.0f;
		Exit();
	}
}

//-----------------------------------------------------------------------

void cLuxLoadScreenHandler::DrawGameState(float afFrameTime)
{
	mpGuiSet->DrawGfx(mpWhiteGfx, cVector3f(mvGuiSetStartPos.x, mvGuiSetStartPos.y, -1), mvGuiSetSize, cColor(0, 1));

	DrawGameScreen(mpGuiSet);

	mpGuiSet->DrawGfx(mpWhiteGfx, cVector3f(mvGuiSetStartPos.x, mvGuiSetStartPos.y, 40), mvGuiSetSize, cColor(0, 1.0f - mfAlpha));
}

//-----------------------------------------------------------------------

void cLuxLoadScreenHandler::DrawGameScreen(cGuiSet* apSet)
{
	//////////////////////
	//Load Image
	LoadCurrentImage(msCurrentGameScreenImage);

	//////////////////////
	//Draw Image
	if (mpCurrentImage)
	{
		cVector2f vImageSize = GetProperLoadingGraphicSize(mpCurrentImage->GetImageSize());
		cVector3f vPos(0, mfImageY, 0.5f);
		vPos.x = (mvGuiSetCenterSize.x / 2) - (vImageSize.x / 2.0f);

		apSet->DrawGfx(mpCurrentImage, vPos, vImageSize, cColor(1, 1, 1, mfLoadingAlpha));
	}

	//////////////////////
	// Draw Text
	bool bContinuePrompt = (mfLoadTextAlpha <= 0.0f);

	tWString sLoading;
	std::vector<cTextInlineGfx> vLoadingGfx;

	float fTextAlpha;
	cColor cCol = mFontDefaultColor;

	if (bContinuePrompt)
	{
		gpBase->mpHelpFuncs->ParseStringWithInputGfx(kTranslate("General", "LoadingContinue"), sLoading, vLoadingGfx);
		fTextAlpha = mfContinueAlpha * mContinuePromptOscill.val;
	}
	else
	{
		sLoading = kTranslate("General", "Loading");
		fTextAlpha = mfLoadTextAlpha;
		cCol = mFontLoadSpecialColor;
	}

	if (msCurrentGameScreenTextEntry != "")
	{
		///////////////////
		//Text
		tWStringVec vTextRows;
		mpFontDefault->GetWordWrapRows(mfTextMaxWidth, mvTextFontSize.y, mvTextFontSize, kTranslate(msCurrentGameScreenTextCat, msCurrentGameScreenTextEntry), &vTextRows);

		float fT = cMath::SmoothCurve(mfLoadingAlpha);
		float fY = mfTextWithImageY * fT + mfTextAloneY * (1.0f - fT);

		cVector3f vTextPos( (mvGuiSetCenterSize.x/2) - mfTextMaxWidth / 2, fY, 1);
		for (size_t i = 0; i < vTextRows.size(); ++i)
		{
			apSet->DrawFont(vTextRows[i], mpFontDefault, vTextPos, mvTextFontSize, mFontDefaultColor);
			vTextPos.y += mvTextFontSize.y + mfTextPadY;
		}

		///////////////////
		//Loading
		cVector3f vPos(mvGuiSetCenterSize.x / 2, mfLoadingY, 1);
		cCol.a *= fTextAlpha;
		apSet->DrawFontWithGfx(mpFontLoading, vPos, mvLoadingFontSize, cCol, eFontAlign_Center, eGuiMaterial_FontNormal, sLoading, vLoadingGfx);
	}
	//////////////////////
	//Draw loading only
	else
	{
		tWString sLoading = kTranslate("General", "Loading");
		cVector3f vPos(mvGuiSetCenterSize.x / 2, mvGuiSetCenterSize.y / 2 - mvLoadingFontSize.y / 2, 1);

		apSet->DrawFont(sLoading, mpFontLoading, vPos, mvLoadingFontSize, mFontLoadColor, eFontAlign_Center);
	}
}

//-----------------------------------------------------------------------

cVector2f cLuxLoadScreenHandler::GetProperLoadingGraphicSize(cVector2f avImageSize)
{
	if (avImageSize.y <= kEpsilonf)
		return avImageSize;

	float fTargetY = gpBase->GetHudLegacy() ? 392.0f : 1411.0f;
	float fScale = fTargetY / avImageSize.y;

	return cVector2f(avImageSize.x * fScale, fTargetY);
}

//-----------------------------------------------------------------------