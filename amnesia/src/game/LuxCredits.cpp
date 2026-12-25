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

#include "LuxCredits.h"

#include "LuxHelpFuncs.h"
#include "LuxDebugHandler.h"
#include "LuxLoadScreenHandler.h"
#include "LuxMusicHandler.h"
#include "LuxInputHandler.h"

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// CONSTRUCTORS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

cLuxCredits::cLuxCredits() : iLuxUpdateable("LuxCredits")
{
	///////////////////////////////
	//Get Engine
	mpGraphics = gpBase->mpEngine->GetGraphics();
	mpGui = gpBase->mpEngine->GetGui();
	mpGuiSet = mpGui->CreateSet("Credits", NULL);

	///////////////////////
	// Load settings
	mvScreenSize = gpBase->mpEngine->GetGraphics()->GetLowLevel()->GetScreenSizeFloat();

	mvGuiSetCenterSize = gpBase->mvHudVirtualCenterSize;
	LuxCalcGuiSetScreenOffset(mvGuiSetCenterSize, mvGuiSetSize, mvGuiSetOffset);
	mvGuiSetStartPos = cVector3f(-mvGuiSetOffset.x, -mvGuiSetOffset.y, 0);

	mpGuiSet->SetVirtualSize(mvGuiSetSize, -1000,1000, mvGuiSetOffset);

	///////////////////////////////
	//Create Viewport
	mpViewport = gpBase->mpEngine->GetScene()->CreateViewport();
	mpViewport->SetActive(false);
	mpViewport->SetVisible(false);
	mpGuiSet->SetActive(false);
	mpGuiSet->SetDrawMouse(false);

	mpViewport->AddGuiSet(mpGuiSet);

	mpFontNormal = NULL;
	mpFontHeader = NULL;

	///////////////////////////////
	//Load Data
	mvNormalFontSize		= gpBase->mpMenuCfg->GetVector2f("Credits","NormalFontSize",cVector2f(17));
	mvHeaderFontSize		= gpBase->mpMenuCfg->GetVector2f("Credits","HeaderFontSize", cVector2f(25));
	mvTheEndFontSize		= gpBase->mpMenuCfg->GetVector2f("Credits","TheEndFontSize", cVector2f(35));
	mvSecretTextFontSize	= gpBase->mpMenuCfg->GetVector2f("Credits","SecretTextFontSize", cVector2f(15));
																			 
	mNormalFontColor		= gpBase->mpMenuCfg->GetColor("Credits", "NormalFontColor", cColor(1,1));
	mHeaderFontColor		= gpBase->mpMenuCfg->GetColor("Credits", "HeaderFontColor", cColor(0.8f, 1));
	mTheEndFontColor		= gpBase->mpMenuCfg->GetColor("Credits", "TheEndFontColor", cColor(1,1));
	mSecretTextFontColor	= gpBase->mpMenuCfg->GetColor("Credits", "SecretTextFontColor", cColor(0.65f, 1));

	mfNormalFontPosX		= gpBase->mpMenuCfg->GetFloat("Credits","NormalFontPosX", 400);
	mfHeaderFontPosX		= gpBase->mpMenuCfg->GetFloat("Credits","HeaderFontPosX", 400);
	mvTheEndTextPos			= gpBase->mpMenuCfg->GetVector2f("Credits","TheEndTextPos", cVector2f(400, 290));
	mvSecretCodeTextPos		= gpBase->mpMenuCfg->GetVector2f("Credits","SecretCodeTextPos", cVector2f(400, 560));

	mfMaxTextWidth			= gpBase->mpMenuCfg->GetFloat("Credits", "MaxTextWidth", 700);
	mfMusicFadeY			= gpBase->mpMenuCfg->GetFloat("Credits", "MusicFadeY", 120);
	mfFadeOutY				= gpBase->mpMenuCfg->GetFloat("Credits", "FadeOutY", 280);
	mfTextAlphaFadeY		= gpBase->mpMenuCfg->GetFloat("Credits", "TextAlphaFadeY", 300);

	mfMusicFadeVolumeSpeed	= gpBase->mpMenuCfg->GetFloat("Credits", "MusicFadeVolumeSpeed", 0.1f);
	mfMusicVolume			= gpBase->mpMenuCfg->GetFloat("Credits", "MusicVolume", 1);
	mfMinSkipTime			= gpBase->mpMenuCfg->GetFloat("Credits", "MinSkipTime", 3);

	mpBlackGfx = mpGui->CreateGfxFilledRect(cColor(0,1), eGuiMaterial_Alpha);

	mfScrollSpeed = gpBase->mpMenuCfg->GetFloat("Credits","ScrollSpeed",30);
	mfFadeSpeed = gpBase->mpMenuCfg->GetFloat("Credits","FadeSpeed",0);

	///////////////////////////////
	//Setup variables
	Reset();
}

//-----------------------------------------------------------------------

cLuxCredits::~cLuxCredits()
{
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// PUBLIC METHODS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

void cLuxCredits::LoadFonts()
{
	tString sFontNormal = gpBase->mpMenuCfg->GetString("Credits", "NormalFont", "game_default.fnt");
	tString sFontHeader = gpBase->mpMenuCfg->GetString("Credits", "HeaderFont", "menu.fnt");

	mpFontNormal = LoadFont(sFontNormal);
	if (mpFontNormal == NULL)
		mpFontNormal = LoadFont("game_default.fnt");

	mpFontHeader = LoadFont(sFontHeader);
	if (mpFontHeader == NULL)
		mpFontHeader = LoadFont("menu.fnt");
}

//-----------------------------------------------------------------------

void cLuxCredits::Reset()
{
	msMusic = "";
	mbLoopMusic = false;
	mvTextRows.clear();

	mbActive = false;

	mfYPos = gpBase->mpMenuCfg->GetFloat("Credits", "YPos", 600);
	mlState =0;
	mfTime =0;
	mfFadeAlpha =0;

	msEndKey.clear();
}

//-----------------------------------------------------------------------

void cLuxCredits::OnEnterContainer(const tString& asOldContainer)
{
	////////////////////////////
	//Set up states and viewport
	gpBase->mpInputHandler->ChangeState(eLuxInputState_Credits);

	mpViewport->SetActive(true);
	mpViewport->SetVisible(true);

	mpGuiSet->SetActive(true);
	mpGui->SetFocus(mpGuiSet);

	///////////////////////////////
	//Play music
	if(msMusic != "")
	{
		cMusicHandler* pMusHandler = gpBase->mpEngine->GetSound()->GetMusicHandler();
		pMusHandler->Play(msMusic, mfMusicVolume, mfMusicFadeVolumeSpeed, mbLoopMusic, false);
	}
}

//-----------------------------------------------------------------------

void cLuxCredits::OnLeaveContainer(const tString& asNewContainer)
{
	//Turn off viewport and sets
    mpViewport->SetActive(false);
	mpViewport->SetVisible(false);

	mpGuiSet->SetActive(false);
}

//-----------------------------------------------------------------------

void cLuxCredits::Update(float afTimeStep)
{
	mfTime += afTimeStep;

	//////////////////////////////////////////////
	// STATE 0
	if(mlState ==0 || mlState ==1)
	{
		mfYPos -= afTimeStep * mfScrollSpeed;
		
		////////////////////////////////
		//Check if the credits are over.
		float fSize[2] = {mvNormalFontSize.y,mvNormalFontSize.y*1.1f};
		float fY = mfYPos;

		//Calculate Y
		for(size_t i=0; i< mvTextRows.size(); ++i)
		{
			int lSize =0;
			if(mvTextRows[i][0] == _W('*')) lSize=1;
			if(mvTextRows[i].size()<=1) fY += fSize[lSize];
			fY += fSize[lSize];
		}
		//Almost done, fade out song.
		if(fY < -mfMusicFadeY)
		{
			cMusicHandler *pMusicHandler = gpBase->mpEngine->GetSound()->GetMusicHandler();
			pMusicHandler->Stop(mfMusicFadeVolumeSpeed);
		}

		//Finished, fade out!
		if(fY < -mfFadeOutY && mlState==0)
		{
			mfTime =0;
			mlState++;
		}
		if(mlState ==0) return;
	}
	//////////////////////////////////////////////
	// STATE 1/4 - FADE OUT
	if(mlState ==1 || mlState==4)
	{
		mfFadeAlpha += afTimeStep * mfFadeSpeed;
		if(mfFadeAlpha > 1)
		{
			mfFadeAlpha = 1;

			//Last fade out, end game
			if(mlState==4)
			{
				gpBase->mpEngine->GetUpdater()->BroadcastMessageToAll(eUpdateableMessage_Reset);

				gpBase->mpLoadScreenHandler->DrawMenuScreen();
				gpBase->SetContainer("MainMenu");
			}
			//Next state
			else
			{
				mlState++;
			}
		}
		return;
	}
	//////////////////////////////////////////////
	// STATE 2 - FADE IN
	if(mlState ==2)
	{
		mfFadeAlpha -= afTimeStep * mfFadeSpeed;
		if(mfFadeAlpha < 0)
		{
			mfFadeAlpha = 0;
			mlState++;			
		}
		return;
	}
}

//-----------------------------------------------------------------------

void cLuxCredits::AddKeyPart(int alKey)
{
	if (alKey < 0) return;
	msEndKey += cString::IntToBase36(alKey);
}

tWString cLuxCredits::GetKeyString() const
{
	return msEndKey;
}

//-----------------------------------------------------------------------

void cLuxCredits::Setup(const tString& asMusic, bool abLoopMusic, const tString& asTextCat, const tString& asTextEntry, int alEndNum)
{
	msMusic = asMusic;
	mbLoopMusic = abLoopMusic;
	mlEndNum = alEndNum;


	tWString sText = kTranslate(asTextCat, asTextEntry);
	mpFontNormal->GetWordWrapRows(mfMaxTextWidth, mvNormalFontSize.y,mvNormalFontSize,sText,&mvTextRows);
}

//-----------------------------------------------------------------------

void cLuxCredits::ExitPressed()
{
	//Only skip forward during text roll or The End
	if(mlState!=0 && mlState!=3) return; 
	
	//Always show for at least 3 sec
	if(mfTime < mfMinSkipTime) return;
	
	mlState++;
	mfTime =0;

	//If start scroll fade out, stop music.
	if(mlState==1)
	{
		cMusicHandler *pMusicHandler = gpBase->mpEngine->GetSound()->GetMusicHandler();
		pMusicHandler->Stop(mfMusicFadeVolumeSpeed);
	}

}

//-----------------------------------------------------------------------

void cLuxCredits::OnDraw(float afFrameTime)
{
	//////////////////////////////////////////////
	// Background
	mpGuiSet->DrawGfx(mpBlackGfx, mvGuiSetStartPos, mvGuiSetSize);

	//////////////////////////////////////////////
	// Fade
	if(mfFadeAlpha > 0)
	{
		mpGuiSet->DrawGfx(mpBlackGfx, mvGuiSetStartPos+cVector3f(0,0,20), mvGuiSetSize, cColor(1, mfFadeAlpha));
	}
	
	//////////////////////////////////////////////
	// STATE 0 - CREDITS
	if(mlState == 0 || mlState==1)
	{
		float fRowAdd[2] = {mvNormalFontSize.y+2, mvHeaderFontSize.y+2};
		float fY = mfYPos;
		for(size_t i=0; i< mvTextRows.size(); ++i)
		{
			int lSize =0;
			
			////////////////////////
			// String is empty row
			if(mvTextRows[i].size()<=1)
			{
				fY += fRowAdd[lSize];
			}
			////////////////////////
			// Text row
			else
			{
				//Check if header
				if(mvTextRows[i][0] == _W('*'))	lSize=1;

				////////////////////////
				//Draw Font
				if(fY >= -fRowAdd[lSize])
				{
					if(fY > mvGuiSetSize.y) continue;

					float fAlpha = fY/mfTextAlphaFadeY;
					if(fAlpha > 1) fAlpha = (2 - fAlpha);

					//Normal
					if(lSize==0)
						mpGuiSet->DrawFont(mvTextRows[i], mpFontNormal, cVector3f(mfNormalFontPosX,fY,10), mvNormalFontSize, 
							cColor(mNormalFontColor.r, mNormalFontColor.g, mNormalFontColor.b, mNormalFontColor.a * fAlpha),eFontAlign_Center);
					//Header
					else
						mpGuiSet->DrawFont(cString::SubW(mvTextRows[i],1), mpFontHeader, cVector3f(mfHeaderFontPosX,fY,10), mvHeaderFontSize, 
							cColor(mHeaderFontColor.r, mHeaderFontColor.g, mHeaderFontColor.b, mHeaderFontColor.a*fAlpha),eFontAlign_Center);
				}
			}

			//Increase row counter
			fY += fRowAdd[lSize];
		}
	}
	//////////////////////////////////////////////
	// STATE 1 - SECRET CODE
	else if(mlState >=2)
	{	
		mpGuiSet->DrawFont(kTranslate("General", "TheEnd"), mpFontHeader, cVector3f(mvTheEndTextPos.x,mvTheEndTextPos.y,10),mvTheEndFontSize,
			mTheEndFontColor,eFontAlign_Center);

		//Secret code
		if(!msEndKey.empty())
		{
			mpGuiSet->DrawFont(GetKeyString(), mpFontNormal, cVector3f(mvSecretCodeTextPos.x, mvSecretCodeTextPos.y,10),mvSecretTextFontSize,mSecretTextFontColor,eFontAlign_Center);
		}
	}
}

//-----------------------------------------------------------------------

void cLuxCredits::AppLostInputFocus()
{
	cMusicHandler* pMusHdlr = gpBase->mpEngine->GetSound()->GetMusicHandler();
	pMusHdlr->Pause();
}

//-----------------------------------------------------------------------

void cLuxCredits::AppGotInputFocus()
{
	cMusicHandler* pMusHdlr = gpBase->mpEngine->GetSound()->GetMusicHandler();
	pMusHdlr->Resume();
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// PRIVATE METHODS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------


//-----------------------------------------------------------------------

