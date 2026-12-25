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

#include "LuxEffectHandler.h"

#include "LuxMapHandler.h"
#include "LuxMap.h"
#include "LuxPlayer.h"
#include "LuxHelpFuncs.h"
#include "LuxMessageHandler.h"
#include "LuxCommentaryIcon.h"

//////////////////////////////////////////////////////////////////////////
// CONSTRUCTORS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

cLuxEffectHandler::cLuxEffectHandler() : iLuxUpdateable("LuxEffectHandler")
{
	mpFade = hplNew( cLuxEffect_Fade, () );
	mvEffects.push_back(mpFade);

	mpFlash = hplNew( cLuxEffect_Flash, () );
	mvEffects.push_back(mpFlash);

	mpSanityGainFlash = hplNew( cLuxEffect_SanityGainFlash, () );
	mvEffects.push_back(mpSanityGainFlash);

	mpPlayVoice = hplNew( cLuxEffect_PlayVoice, () );
	mvEffects.push_back(mpPlayVoice);

	mpImageTrail = hplNew( cLuxEffect_ImageTrail, () );
	mvEffects.push_back(mpImageTrail);

	mpScreenShake = hplNew( cLuxEffect_ShakeScreen, () );
	mvEffects.push_back(mpScreenShake);

	mpSepiaColor = hplNew( cLuxEffect_SepiaColor, () );
	mvEffects.push_back(mpSepiaColor);

	mpRadialBlur = hplNew( cLuxEffect_RadialBlur, () );
	mvEffects.push_back(mpRadialBlur);

	mpEmotionFlash = hplNew( cLuxEffect_EmotionFlash, () );
	mvEffects.push_back(mpEmotionFlash);

	mpPlayCommentary = hplNew( cLuxEffect_PlayCommentary, () );
	mvEffects.push_back(mpPlayCommentary);

	mpScreenImage = hplNew(cLuxEffect_ScreenImage, ());
	mvEffects.push_back(mpScreenImage);
}

//-----------------------------------------------------------------------

cLuxEffectHandler::~cLuxEffectHandler()
{
	STLDeleteAll(mvEffects);
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// PLAY COMMENTARY
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------


cLuxEffect_PlayCommentary::cLuxEffect_PlayCommentary()
{
	mpSoundHandler = gpBase->mpEngine->GetSound()->GetSoundHandler();
	mpMusicHandler = gpBase->mpEngine->GetSound()->GetMusicHandler();

	mpSoundEntry = NULL;
	mlSoundEntryID = -1;
	Reset();
}

cLuxEffect_PlayCommentary::~cLuxEffect_PlayCommentary()
{
	Reset();
}

//-----------------------------------------------------------------------

void cLuxEffect_PlayCommentary::Start(const tString &asTalker,const tString &asTopic, const tString &asFile, int alIconId)
{
	if(mpSoundEntry)
	{
		Stop();

		//Set the icon as not playing
		if(gpBase->mpMapHandler->GetCurrentMap())
		{
			iLuxEntity *pEntity = gpBase->mpMapHandler->GetCurrentMap()->GetEntityByID(mlIconID, eLuxEntityType_CommentaryIcon);
			if(pEntity)
			{
				cLuxCommentaryIcon *mpIcon = static_cast<cLuxCommentaryIcon*>(pEntity);
				mpIcon->SetPlayingSound(false);
			}
		}
	}
	
	msTalker = asTalker;
	msTopic  = asTopic;
	mlIconID = alIconId;

	mpSoundEntry = mpSoundHandler->PlayGuiStream(asFile, true, false, 1.0f);
	if(mpSoundEntry)
	{
		mpSoundEntry->SetVoice(true);
		mlSoundEntryID = mpSoundEntry->GetId();
		SetActive(true);
		
		mpSoundHandler->FadeGlobalVolume(0.15f,0.5f,  eSoundEntryType_World, eLuxGlobalVolumeType_Commentary, false);
		mpMusicHandler->FadeVolumeMul(0.15f, 0.5f);
		gpBase->mpEffectHandler->GetPlayVoice()->SetVolumeMul(0.1f);
	}
	
}

//-----------------------------------------------------------------------

void cLuxEffect_PlayCommentary::Stop()
{
	if(mbActive==false) return;

	if(mpSoundHandler->IsValid(mpSoundEntry,mlSoundEntryID)) mpSoundEntry->FadeOut(1);
	mpSoundEntry = NULL;

	mpSoundHandler->FadeGlobalVolume(1.0f,0.5f,  eSoundEntryType_World, eLuxGlobalVolumeType_Commentary, false);
	mpMusicHandler->FadeVolumeMul(1.0f, 0.5f);
	gpBase->mpEffectHandler->GetPlayVoice()->SetVolumeMul(1.0f);

	mbActive = false;
}

//-----------------------------------------------------------------------


void cLuxEffect_PlayCommentary::Update(float afTimeStep)
{
	if(mpSoundHandler->IsValid(mpSoundEntry, mlSoundEntryID)) return;

	//Set the icon as not playing
	if(gpBase->mpMapHandler->GetCurrentMap())
	{
		iLuxEntity *pEntity = gpBase->mpMapHandler->GetCurrentMap()->GetEntityByID(mlIconID, eLuxEntityType_CommentaryIcon);
		if(pEntity)
		{
			cLuxCommentaryIcon *mpIcon = static_cast<cLuxCommentaryIcon*>(pEntity);
			mpIcon->SetPlayingSound(false);
		}
	}

	mpSoundEntry = NULL;

	mpSoundHandler->FadeGlobalVolume(1.0f,0.5f,  eSoundEntryType_World, eLuxGlobalVolumeType_Commentary, false);
	mpMusicHandler->FadeVolumeMul(1.0f, 0.5f);
	gpBase->mpEffectHandler->GetPlayVoice()->SetVolumeMul(1.0f);
	
	mbActive = false;
}

//-----------------------------------------------------------------------

void cLuxEffect_PlayCommentary::OnDraw(float afFrameTime)
{
}
//-----------------------------------------------------------------------

void cLuxEffect_PlayCommentary::Reset()
{
	if(mpSoundEntry != NULL && mpSoundHandler->IsValid(mpSoundEntry,mlSoundEntryID)) mpSoundEntry->Stop();
	mpSoundEntry = NULL;

	mpSoundHandler->SetGlobalVolume(1.0f,eSoundEntryType_World, eLuxGlobalVolumeType_Commentary);
	mpMusicHandler->SetVolumeMul(1.0f);
	
	mlIconID = -1;
	msTalker = "";
	msTopic = "";
}


//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// EMOTION FLASH
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

cLuxEffect_EmotionFlash::cLuxEffect_EmotionFlash()
{
	cColor cCol = gpBase->mpMenuCfg->GetColor("EmotionFlash", "BackgroundColor", cColor(1,1));
	mpWhiteGfx = gpBase->mpEngine->GetGui()->CreateGfxFilledRect(cCol, eGuiMaterial_Alpha);

	mpFont = NULL;
	mvFontSize = 0;
	
	mpSavedFont = NULL;
	mvSavedFontSize = 0;

	mbSaved = false;
	mbCheckPoint = false;

	mfTextStartY = gpBase->mpMenuCfg->GetFloat("EmotionFlash", "TextStartY", 300);
	mfTextSavedStartY = gpBase->mpMenuCfg->GetFloat("EmotionFlash", "TextSavedStartY", 400);
	mfTextPadY = gpBase->mpMenuCfg->GetFloat("EmotionFlash", "TextPadY", 2);
	mfTextMaxWidth = gpBase->mpMenuCfg->GetFloat("EmotionFlash", "TextMaxWidth", 500);

	mFontColor = gpBase->mpMenuCfg->GetColor("EmotionFlash", "TextColorDefault", cColor(0, 1));
	mFontColorSaved = gpBase->mpMenuCfg->GetColor("EmotionFlash", "TextColorSaved", cColor(0,1));
}
cLuxEffect_EmotionFlash::~cLuxEffect_EmotionFlash()
{

}

//-----------------------------------------------------------------------

void cLuxEffect_EmotionFlash::ClearFonts()
{
	if(mpFont)
		gpBase->mpEngine->GetResources()->GetFontManager()->Destroy(mpFont);
	mpFont = NULL;

	if (mpSavedFont)
		gpBase->mpEngine->GetResources()->GetFontManager()->Destroy(mpSavedFont);
	mpSavedFont = NULL;

}

void cLuxEffect_EmotionFlash::LoadFonts()
{
	tString sFontFile = gpBase->mpMenuCfg->GetString("EmotionFlash", "DefaultFont", "game_default.fnt");
	mpFont = gpBase->mpEngine->GetResources()->GetFontManager()->CreateFontData(sFontFile);

	if (mpFont == NULL)
		mpFont = gpBase->mpEngine->GetResources()->GetFontManager()->CreateFontData("game_default.fnt");

	mvFontSize = gpBase->mpMenuCfg->GetVector2f("EmotionFlash", "DefaultFontSize", 20);

	sFontFile = gpBase->mpMenuCfg->GetString("EmotionFlash", "SavedGameFont", "game_default.fnt");
	mpSavedFont = gpBase->mpEngine->GetResources()->GetFontManager()->CreateFontData(sFontFile);

	if (mpSavedFont == NULL)
		mpSavedFont = gpBase->mpEngine->GetResources()->GetFontManager()->CreateFontData("game_default.fnt");

	mvSavedFontSize = gpBase->mpMenuCfg->GetVector2f("EmotionFlash", "SavedGameFontSize", 18);
}

//-----------------------------------------------------------------------

void cLuxEffect_EmotionFlash::Start(const tString &asTextCat, const tString &asTextEntry, const tString &asSound, bool abSaved, bool abCheckPoint)
{
	mbSaved = abSaved;
	mbCheckPoint = abCheckPoint;

	mbActive = true;

	mlStep = 0;

	mfAlpha =0;

	gpBase->mpHelpFuncs->PlayGuiSoundData(asSound, eSoundEntryType_Gui);

	//Normal Text
	tWString sText = kTranslate(asTextCat, asTextEntry);
	mvTextRows.clear();
	mpFont->GetWordWrapRows(mfTextMaxWidth, mvFontSize.y, mvFontSize, sText, &mvTextRows);

	mfTextTime = 3.0f + 0.15f * (float)sText.length();
	mfTextAlpha =0;

	//"Saved" Text
	msSavedText = kTranslate("MainMenu", "Saved");
	msCheckPointText = kTranslate("MainMenu", "SavedCheckPoint");
	mfSaveTextAlpha = 0;
	mfSaveTextT = 0;

	gpBase->mpEffectHandler->SetPlayerIsPaused(true);
	gpBase->mpPlayer->FadeFOVMulTo(0.5f, 0.5f);
	gpBase->mpEffectHandler->GetRadialBlur()->FadeTo(0.15f, 3);
	gpBase->mpEffectHandler->GetRadialBlur()->SetBlurStartDist(0.6f);

	//Disable enemies
	gpBase->mpMapHandler->GetCurrentMap()->BroadcastEnemyMessage(eLuxEnemyMessage_Reset, false, 0, 0);
}

void cLuxEffect_EmotionFlash::Reset()
{

}

//-----------------------------------------------------------------------

void cLuxEffect_EmotionFlash::Update(float afTimeStep)
{
	if(mlStep ==0)
	{
		mfAlpha += 0.5f * afTimeStep;
		if(mfAlpha >= 1.0f)
		{
			mfAlpha = 1.0f;
			mlStep=1;
			mfCount = 1;
		}
	}
	else if(mlStep ==1)
	{
		mfTextAlpha += afTimeStep * 3.0f;
		if(mfTextAlpha > 1) mfTextAlpha =1;

		//Check if text has been displayed long enough.
		mfTextTime -= afTimeStep;
		if(mfTextTime < 0)
		{
			gpBase->mpPlayer->FadeFOVMulTo(1.0f, 0.33f);
			gpBase->mpEffectHandler->SetPlayerIsPaused(false);

			gpBase->mpEffectHandler->GetRadialBlur()->FadeTo(0, 1);
			
			mlStep = 2;
		}
	}
	else if(mlStep ==2)
	{
		mfTextAlpha -= afTimeStep * 1.0f;
		if(mfTextAlpha < 0) mfTextAlpha =0;

		mfAlpha -= 0.33f * afTimeStep;
		if(mfAlpha <= 0.0f)
		{
			mbActive = false;
		}
	}

	mfSaveTextT += afTimeStep;
	if (mfSaveTextT < 1.0f)
	{
		mfSaveTextAlpha += afTimeStep * 2.0f;
	}
	else
	{
		mfSaveTextAlpha -= afTimeStep * 0.5f;
	}
}

//-----------------------------------------------------------------------

void cLuxEffect_EmotionFlash::OnDraw(float afFrameTime)
{
	if(mpWhiteGfx)
	gpBase->mpGameHudSet->DrawGfx(mpWhiteGfx,gpBase->mvHudVirtualStartPos + cVector3f(0,0,3.2f),gpBase->mvHudVirtualSize,cColor(1.0f, mfAlpha));

	float fStartY = mfTextStartY - (mvFontSize.y + mfTextPadY) * 0.5f * (float)mvTextRows.size();
	
	////////////////////////
	// Main text
	if(mfTextAlpha > 0)
	{
		cColor cCol = mFontColor;
		cCol.a = mfTextAlpha;

		if(mvTextRows.size() == 1)
		{
			gpBase->mpGameHudSet->DrawFont(mvTextRows[0], mpFont, cVector3f(gpBase->mvHudVirtualCenterSize.x/2,fStartY, 4), mvFontSize, cCol, eFontAlign_Center);
		}
		else
		{
			float fY = fStartY;
			for(size_t i=0; i<mvTextRows.size(); ++i)
			{
				gpBase->mpGameHudSet->DrawFont(mvTextRows[i], mpFont, cVector3f(gpBase->mvHudVirtualCenterSize.x / 2 - (mfTextMaxWidth / 2),fY, 4), mvFontSize, cCol, eFontAlign_Left);
				fY += mvFontSize.y + mfTextPadY;
			}
		}
	}

	////////////////////////
	// Saved text
	if (mfSaveTextAlpha > 0.0f &&  gpBase->GetDifficulty() == eLuxDifficultyLevel_Hard && mbSaved)
	{
		cColor cCol = mFontColorSaved;
		cCol.a = mfSaveTextAlpha;
		gpBase->mpGameHudSet->DrawFont(mbCheckPoint ? msCheckPointText : msSavedText, mpSavedFont, cVector3f(gpBase->mvHudVirtualCenterSize.x / 2, mfTextSavedStartY, 4), mvSavedFontSize, cCol, eFontAlign_Center);
	}

	////////////////////////
	// Prompt text
	if (mlStep == 1)
	{
		tWString sPrompt;
		std::vector<cTextInlineGfx> vPromptGfx;

		gpBase->mpHelpFuncs->ParseStringWithInputGfx(kTranslate("General", "EmotionExit"), sPrompt, vPromptGfx);

		cColor cCol = mFontColor;
		cCol.a = mfTextAlpha * 0.5f;

		cVector3f vPos = cVector3f(	gpBase->mvHudVirtualCenterSize.x / 2, 
									fStartY + (mvFontSize.y + mfTextPadY) * (float)(mvTextRows.size()+1) + mvFontSize.y, 
									4);

		gpBase->mpGameHudSet->DrawFontWithGfx(mpSavedFont, vPos, mvSavedFontSize, cCol, eFontAlign_Center, eGuiMaterial_FontNormal, sPrompt, vPromptGfx);
	}

}

//-----------------------------------------------------------------------

void cLuxEffect_EmotionFlash::DoAction(eLuxPlayerAction aAction, bool abPressed)
{
	if (!abPressed) return;

	if (aAction == eLuxPlayerAction_Interact && mlStep == 1)
		mfTextTime = 0;
}

//-----------------------------------------------------------------------


//////////////////////////////////////////////////////////////////////////
// RADIAL BLUR
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

cLuxEffect_RadialBlur::cLuxEffect_RadialBlur()
{
	mfSize =0;
	mfSizeGoal =0;
	mfBlurStartDist =0;
}

//-----------------------------------------------------------------------

void cLuxEffect_RadialBlur::SetBlurStartDist(float afDist)
{
	mfBlurStartDist = afDist;

	cPostEffectParams_RadialBlur radialBlurParams;
	radialBlurParams.mfSize = mfSize;
	radialBlurParams.mfBlurStartDist = mfBlurStartDist;
	gpBase->mpMapHandler->GetPostEffect_RadialBlur()->SetParams(&radialBlurParams);

}

//-----------------------------------------------------------------------

void cLuxEffect_RadialBlur::FadeTo(float afSize, float afSpeed)
{
	mfSizeGoal = afSize;
	mfFadeSpeed = afSpeed;
	SetActive(true);
	gpBase->mpMapHandler->GetPostEffect_RadialBlur()->SetActive(true);
}


void cLuxEffect_RadialBlur::FadeToIn(float afSize, float afTime)
{
	if (afTime <= 0.0f) return;
	float fSpeed = fabs(afSize - mfSize) / afTime;
	FadeTo(afSize, fSpeed);
}

//-----------------------------------------------------------------------

void cLuxEffect_RadialBlur::Update(float afTimeStep)
{
	if(mfSizeGoal < mfSize)
	{
		mfSize -= mfFadeSpeed * afTimeStep;
		if(mfSize <= mfSizeGoal)
		{
			mfSize = 	mfSizeGoal;
			SetActive(false);
		}
	}
	else
	{
		mfSize += mfFadeSpeed * afTimeStep;
		if(mfSize >= mfSizeGoal)
		{
			mfSize = mfSizeGoal;
			SetActive(false);
		}
	}

	cPostEffectParams_RadialBlur radialBlurParams;
	radialBlurParams.mfSize = mfSize;
	radialBlurParams.mfBlurStartDist = mfBlurStartDist;
	gpBase->mpMapHandler->GetPostEffect_RadialBlur()->SetParams(&radialBlurParams);

	if(mfSize <=0)
	{
		gpBase->mpMapHandler->GetPostEffect_RadialBlur()->SetActive(false);
	}
}

//-----------------------------------------------------------------------

void cLuxEffect_RadialBlur::Reset()
{
	mfSize =0;
	mfSizeGoal =0;
	mfBlurStartDist =0;

	gpBase->mpMapHandler->GetPostEffect_RadialBlur()->Reset();
	gpBase->mpMapHandler->GetPostEffect_RadialBlur()->SetActive(false);
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// SEPIA COLOR
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

cLuxEffect_SepiaColor::cLuxEffect_SepiaColor()
{
	mfAmount =0;
	mfAmountGoal =0;
}

void cLuxEffect_SepiaColor::FadeTo(float afAmount, float afSpeed)
{
	mfAmountGoal = afAmount;
	mfFadeSpeed = afSpeed;
	SetActive(true);
	gpBase->mpMapHandler->GetPostEffect_Sepia()->SetActive(true);
}

void cLuxEffect_SepiaColor::Update(float afTimeStep)
{
	if(mfAmountGoal < mfAmount)
	{
		mfAmount -= mfFadeSpeed * afTimeStep;
		if(mfAmount <= mfAmountGoal)
		{
			mfAmount = 	mfAmountGoal;
			SetActive(false);
		}
	}
	else
	{
		mfAmount += mfFadeSpeed * afTimeStep;
		if(mfAmount >= mfAmountGoal)
		{
			mfAmount = mfAmountGoal;
			SetActive(false);
		}
	}

	static_cast<cPostEffect_ColorConvTex*>(gpBase->mpMapHandler->GetPostEffect_Sepia())->SetStrength(mfAmount);
	
	if(mfAmount <=0)
	{
		gpBase->mpMapHandler->GetPostEffect_Sepia()->SetActive(false);
	}
}

void cLuxEffect_SepiaColor::Reset()
{
	mfAmount =0;
	mfAmountGoal =0;
	gpBase->mpMapHandler->GetPostEffect_Sepia()->Reset();
	gpBase->mpMapHandler->GetPostEffect_Sepia()->SetActive(false);
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// SCREEN SHAKE
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

cLuxEffect_ShakeScreen::cLuxEffect_ShakeScreen()
{
}

cLuxEffect_ShakeScreen::~cLuxEffect_ShakeScreen()
{
}

//-----------------------------------------------------------------------

void cLuxEffect_ShakeScreen::Start(float afAmount, float afTime,float afFadeInTime,float afFadeOutTime)
{
	cLuxEffect_ShakeScreen_Shake shake;
	shake.mfSize = afAmount;
	shake.mfMaxSize = afAmount;
	shake.mfTime = afTime;
	shake.mfFadeInTime = afFadeInTime;
	shake.mfMaxFadeInTime = afFadeInTime;
	shake.mfFadeOutTime = afFadeOutTime;
	shake.mfMaxFadeOutTime = afFadeOutTime;

	mlstShakes.push_back(shake);

	SetActive(true);
}

//-----------------------------------------------------------------------

void cLuxEffect_ShakeScreen::Update(float afTimeStep)
{
	float fLargest = 0;

	std::list<cLuxEffect_ShakeScreen_Shake>::iterator it = mlstShakes.begin();
	for(; it != mlstShakes.end(); )
	{
		cLuxEffect_ShakeScreen_Shake &shake = *it;

		if(shake.mfFadeInTime >0)
		{
			shake.mfFadeInTime -= afTimeStep; if(shake.mfFadeInTime<0) shake.mfFadeInTime=0;
			float fT = shake.mfFadeInTime / shake.mfMaxFadeInTime;
			shake.mfSize = (1-fT) * shake.mfMaxSize;
		}
		else if(shake.mfTime >0)
		{
			shake.mfTime -= afTimeStep; if(shake.mfTime<0)shake.mfTime=0;
			shake.mfSize = shake.mfMaxSize;
		}
		else
		{
			shake.mfFadeOutTime -= afTimeStep; if(shake.mfFadeOutTime<0) shake.mfFadeOutTime=0;
			float fT = shake.mfFadeOutTime / shake.mfMaxFadeOutTime;
			shake.mfSize =  fT * shake.mfMaxSize;
		}

		//Log("%f, %f, %f size: %f\n",shake.mfFadeInTime,shake.mfTime,shake.mfFadeOutTime,shake.mfSize);

		if(fLargest < shake.mfSize) fLargest = shake.mfSize;

		if(shake.mfTime <= 0 && shake.mfFadeOutTime <= 0 && shake.mfFadeInTime <= 0)
		{
			it = mlstShakes.erase(it);

			//If all shaking is over, set pos add to 0 and return.
			if(mlstShakes.empty())
			{
				SetActive(false);
				gpBase->mpPlayer->SetHeadPosAdd(eLuxHeadPosAdd_ScreenShake,0);
				return;
			}
		}
		else
		{
			++it;
		}
	}

	cVector3f vAdd(0);
	vAdd.x = cMath::RandRectf(-fLargest,fLargest);
	vAdd.y = cMath::RandRectf(-fLargest,fLargest);
	vAdd.z = cMath::RandRectf(-fLargest,fLargest);

	gpBase->mpPlayer->SetHeadPosAdd(eLuxHeadPosAdd_ScreenShake, vAdd);
}

//-----------------------------------------------------------------------

void cLuxEffect_ShakeScreen::Reset()
{
	mlstShakes.clear();
}


//-----------------------------------------------------------------------


//////////////////////////////////////////////////////////////////////////
// IMAGE TRAIL
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

cLuxEffect_ImageTrail::cLuxEffect_ImageTrail()
{
	mfAmount =0;
	mfAmountGoal =0;
}

void cLuxEffect_ImageTrail::FadeTo(float afAmount, float afSpeed)
{
	mfAmountGoal = afAmount;
	mfFadeSpeed = afSpeed;
	SetActive(true);
	gpBase->mpMapHandler->GetPostEffect_ImageTrail()->SetActive(true);
}

void cLuxEffect_ImageTrail::Update(float afTimeStep)
{
	if(mfAmountGoal < mfAmount)
	{
		mfAmount -= mfFadeSpeed * afTimeStep;
		if(mfAmount <= mfAmountGoal)
		{
			mfAmount = 	mfAmountGoal;
			SetActive(false);
		}
	}
	else
	{
		mfAmount += mfFadeSpeed * afTimeStep;
		if(mfAmount >= mfAmountGoal)
		{
			mfAmount = mfAmountGoal;
			SetActive(false);
		}
	}
	
	cPostEffectParams_ImageTrail imageTrailParams;
	imageTrailParams.mfAmount = mfAmount;
	gpBase->mpMapHandler->GetPostEffect_ImageTrail()->SetParams(&imageTrailParams);
	
	if(mfAmount <=0)
	{
		gpBase->mpMapHandler->GetPostEffect_ImageTrail()->SetActive(false);
	}
}

void cLuxEffect_ImageTrail::Reset()
{
	mfAmount =0;
	mfAmountGoal =0;
	gpBase->mpMapHandler->GetPostEffect_ImageTrail()->Reset();
	gpBase->mpMapHandler->GetPostEffect_ImageTrail()->SetActive(false);
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// FADE
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

cLuxEffect_Fade::cLuxEffect_Fade()
{
	mpWhiteGfx = gpBase->mpEngine->GetGui()->CreateGfxFilledRect(cColor(1,1), eGuiMaterial_Modulative);

	Reset();
}

cLuxEffect_Fade::~cLuxEffect_Fade()
{

}

//-----------------------------------------------------------------------

void cLuxEffect_Fade::FadeIn(float afTime)
{
	mfGoalAlpha = 0;
	if(afTime <= 0) mfAlpha = 0;
	else			mfFadeSpeed = 1 / afTime;

	SetActive(true);
}

void cLuxEffect_Fade::FadeOut(float afTime)
{
	mfGoalAlpha = 1;
	if(afTime <= 0) mfAlpha = 1;
	else			mfFadeSpeed = 1 / afTime;

	SetActive(true);
}

//-----------------------------------------------------------------------

void cLuxEffect_Fade::SetDirectAlpha(float afX)
{
	if(afX<=0)	SetActive(false);
	else		SetActive(true);

	mfGoalAlpha = afX;
	mfAlpha = afX;
}

//-----------------------------------------------------------------------

bool cLuxEffect_Fade::IsFading()
{
	if(mfGoalAlpha==0 && mfAlpha>0) return true;
	if(mfGoalAlpha==1 && mfAlpha<1) return true;

	return false;
}

//-----------------------------------------------------------------------

void cLuxEffect_Fade::Update(float afTimeStep)
{
	if(mfGoalAlpha==0 && mfAlpha > 0)
	{
		mfAlpha -= afTimeStep * mfFadeSpeed;
		if(mfAlpha <0)
		{
			mfAlpha =0;
			SetActive(false);
		}
	}
	else if(mfGoalAlpha==1 && mfAlpha < 1)
	{
		mfAlpha += afTimeStep * mfFadeSpeed;
		if(mfAlpha >1)
		{
			mfAlpha =1;
		}
	}
}

//-----------------------------------------------------------------------

void cLuxEffect_Fade::OnDraw(float afFrameTime)
{
	if(mfAlpha <=0) return;

	gpBase->mpGameHudSet->DrawGfx(mpWhiteGfx,gpBase->mvHudVirtualStartPos+cVector3f(0,0,3.2f),gpBase->mvHudVirtualSize,cColor(1-mfAlpha, 1));
}

//-----------------------------------------------------------------------

void cLuxEffect_Fade::Reset()
{
	mfGoalAlpha =0;
	mfAlpha =0;
	mfFadeSpeed = 1;
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// SANITY GAIN FLASH
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

cLuxEffect_SanityGainFlash::cLuxEffect_SanityGainFlash()
{
	mpWhiteGfx = gpBase->mpEngine->GetGui()->CreateGfxFilledRect(cColor(1,1), eGuiMaterial_Additive);
	mpVignetteGfx = gpBase->mpEngine->GetGui()->CreateGfxImage("hud_demi_vignette.jpg", eGuiMaterial_Additive, cColor(1,1));

	mColor = gpBase->mpGameCfg->GetColor("Player_General","SanityGain_Color", 0);
	msSound = gpBase->mpGameCfg->GetString("Player_General","SanityGain_Sound", "");
	mfFadeInTime = gpBase->mpGameCfg->GetFloat("Player_General","SanityGain_FadeInTime", 0);
	mfFadeOutTime = gpBase->mpGameCfg->GetFloat("Player_General","SanityGain_FadeOutTime", 0);

	Reset();
}
cLuxEffect_SanityGainFlash::~cLuxEffect_SanityGainFlash()
{

}

//-----------------------------------------------------------------------

void cLuxEffect_SanityGainFlash::Reset()
{
	mfAlpha =0;
	mlStep = 0;
}

//-----------------------------------------------------------------------

void cLuxEffect_SanityGainFlash::Start(float afLenghtMul)
{
	if (msSound != "")
		gpBase->mpHelpFuncs->PlayGuiSoundData(msSound, eSoundEntryType_Gui);
	
	mbActive = true;

	mlStep = 0;

	mfAlpha =0;

	mfFadeInSpeed = 1 / mfFadeInTime;
	mfWhiteSpeed = 1 / 0.05f;
	mfFadeOutSpeed = 1 / mfFadeOutTime;
	mfFadeOutSpeed *= 1.0f / afLenghtMul;
}

//-----------------------------------------------------------------------

void cLuxEffect_SanityGainFlash::Update(float afTimeStep)
{
	if (!mbActive) return;

	if(mlStep ==0)
	{
		mfAlpha += mfFadeInSpeed * afTimeStep;
		if(mfAlpha >= 1.0f)
		{
			mfAlpha = 1.0f;
			mlStep=1;
			mfCount = 1;
		}
	}
	else if(mlStep ==1)
	{
		mfCount -= mfWhiteSpeed * afTimeStep;
		if(mfCount <= 0)
		{
			mlStep = 2;
		}
	}
	else if(mlStep ==2)
	{
		mfAlpha -= mfFadeOutSpeed * afTimeStep;
		if(mfAlpha <= 0.0f)
		{
			mbActive = false;
			Reset();
		}
	}

}

//-----------------------------------------------------------------------

void cLuxEffect_SanityGainFlash::OnDraw(float afFrameTime)
{
	DrawFlash(gpBase->mpGameHudSet, afFrameTime);
}	

//-----------------------------------------------------------------------

void cLuxEffect_SanityGainFlash::DrawFlash(cGuiSet *apSet ,float afTimeStep)
{
	cColor cCol = mColor;
	cCol.r *= mfAlpha;
	cCol.g *= mfAlpha;
	cCol.b *= mfAlpha;
	cCol.a *= mfAlpha;

	//assumes additive gui material
	cCol.r *= cCol.a;
	cCol.g *= cCol.a;
	cCol.b *= cCol.a;

	cGuiGfxElement* pGFX = mpVignetteGfx ?	mpVignetteGfx	:	
											mpWhiteGfx		;

	apSet->DrawGfx(mpVignetteGfx,gpBase->mvHudVirtualStartPos+cVector3f(0,0,3.2f),gpBase->mvHudVirtualSize, cCol);
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// FLASH
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

cLuxEffect_Flash::cLuxEffect_Flash()
{
	cGui* pGui = gpBase->mpEngine->GetGui();

	mColorDefault = cColor(1,1,1,1);
	mColorCustom = mColorDefault;
	mpWhiteGfx = pGui->CreateGfxFilledRect(mColorDefault, eGuiMaterial_Additive);
	mpVignetteGfx = pGui->CreateGfxImage("hud_vignette.jpg", eGuiMaterial_Additive, mColorDefault);

	mbDrawVignette = false;
	
	Reset();
}
cLuxEffect_Flash::~cLuxEffect_Flash()
{
	
}

//-----------------------------------------------------------------------

void cLuxEffect_Flash::Start(float afFadeIn, float afWhite, float afFadeOut)
{
	mbActive = true;

	mlStep = 0;

	mfAlpha =0;

	if(afFadeIn==0) afFadeIn = 0.000001f;
	if(afWhite==0) afWhite = 0.000001f;
	if(afFadeOut==0) afFadeOut = 0.000001f;


	mfFadeInSpeed = 1 / afFadeIn;
	mfWhiteSpeed = 1 / afWhite;
	mfFadeOutSpeed = 1 / afFadeOut;
}

//-----------------------------------------------------------------------

void cLuxEffect_Flash::Reset()
{
	mColorCustom = mColorDefault;
	mlStep = 0;
	mfAlpha =0;
	mbDrawVignette = false;
}

//-----------------------------------------------------------------------

void cLuxEffect_Flash::Update(float afTimeStep)
{
	if (!mbActive) return;

	if(mlStep ==0)
	{
		mfAlpha += mfFadeInSpeed * afTimeStep;
		if(mfAlpha >= 1.0f)
		{
			mfAlpha = 1.0f;
			mlStep=1;
			mfCount = 1;
		}
	}
	else if(mlStep ==1)
	{
		mfCount -= mfWhiteSpeed * afTimeStep;
		if(mfCount <= 0)
		{
			mlStep = 2;
		}
	}
	else if(mlStep ==2)
	{
		mfAlpha -= mfFadeOutSpeed * afTimeStep;
		if(mfAlpha <= 0.0f)
		{
			mbActive = false;
			Reset();
		}
	}

}

//-----------------------------------------------------------------------

void cLuxEffect_Flash::OnDraw(float afFrameTime)
{
	DrawFlash(gpBase->mpGameHudSet, afFrameTime);
}

//-----------------------------------------------------------------------

void cLuxEffect_Flash::DrawFlash(cGuiSet* apSet, float afFrameTime)
{
	cColor cCol = mColorCustom;
	cCol.r *= mfAlpha;
	cCol.g *= mfAlpha;
	cCol.b *= mfAlpha;
	cCol.a *= mfAlpha;

	//assumes additive gui material
	cCol.r *= cCol.a;
	cCol.g *= cCol.a;
	cCol.b *= cCol.a;

	cGuiGfxElement* pGFX = 
		mbDrawVignette ? 
			mpVignetteGfx ? 
		mpVignetteGfx : mpWhiteGfx : 
			mpWhiteGfx;

	apSet->DrawGfx(pGFX, gpBase->mvHudVirtualStartPos + cVector3f(0, 0, 3.2f), gpBase->mvHudVirtualSize, cCol);
}	

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// PLAY VOICE
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

cLuxEffect_PlayVoice::cLuxEffect_PlayVoice()
{
	mpSoundHandler = gpBase->mpEngine->GetSound()->GetSoundHandler();

	//compatibility
	mvFontSize = gpBase->mpGameCfg->GetVector2f("Effects", "VoiceTextFontSize", 18);
	mfRowWidth = gpBase->mpGameCfg->GetFloat("Effects", "VoiceTextRowWidth", 580);

	//new
	mvFontSize = gpBase->mpMenuCfg->GetVector2f("Subtitles", "DefaultFontSize", mvFontSize);
	mfRowWidth = gpBase->mpMenuCfg->GetFloat("Subtitles", "TextRowWidth", mfRowWidth);

	mfTextY	= gpBase->mpMenuCfg->GetFloat("Subtitles", "TextY", 580);
	mfTextPadY = gpBase->mpMenuCfg->GetFloat("Subtitles", "TextPadY", 2);
	mSubtitleColor = gpBase->mpMenuCfg->GetColor("Subtitles", "TextColor", cColor(1,1));

	mpFont = gpBase->mpSubtitleFont;

	mpVoiceEntry = NULL;
	mlVoiceEntryID = -1;
	mpEffectEntry = NULL;
	mlEffectEntryID = -1;

	mfTextDisplayTime = 0.0f;
	mfCharDisplaySpeed = gpBase->mpMenuCfg->GetFloat("Subtitles", "TextDisplaySpeed", 0.05f);
	mlTotalChars = 0;
	mlCharsToDisplay = 0;

	Reset();
}

cLuxEffect_PlayVoice::~cLuxEffect_PlayVoice()
{
	Reset();
}

//-----------------------------------------------------------------------

void cLuxEffect_PlayVoice::StopVoices(float afFadeOutSpeed)
{
	if (mpSoundHandler->IsValid(mpVoiceEntry, mlVoiceEntryID))
	{
		mpVoiceEntry->FadeOut(afFadeOutSpeed);
	}

	mpVoiceEntry = NULL;
	mlVoiceEntryID = -1;

	if (mpSoundHandler->IsValid(mpEffectEntry, mlEffectEntryID))
	{
		mpEffectEntry->FadeOut(afFadeOutSpeed);
	}

	mpEffectEntry = NULL;
	mlEffectEntryID = -1;

	mbEffectFadeStarted = false;
	mbCurrentVoiceStarted = false;

	mlstVoices.clear();
	mbActive = false;
}
//-----------------------------------------------------------------------

void cLuxEffect_PlayVoice::AddVoice(const tString& asVoiceFile, const tString& asEffectFile,
									const tString& asTextCat, const tString& asTextEntry, bool abUsePostion, 
									const cVector3f& avPosition, float afMinDistance, float afMaxDistance)
{
	cLuxVoiceData voiceData;

	//Log("Adding sounds: '%s' and '%s'\n", asVoiceFile.c_str(), asEffectFile.c_str());
	
    voiceData.msVoiceFile = asVoiceFile;
	voiceData.msEffectFile = asEffectFile;
	if(asTextCat != "" && asTextEntry != "")
		voiceData.msText = kTranslate(asTextCat, asTextEntry);
	else
		voiceData.msText = _W("");
	voiceData.mbUsePosition = abUsePostion;
	voiceData.mvPosition = avPosition;
	voiceData.mfMinDistance = afMinDistance;
	voiceData.mfMaxDistance = afMaxDistance;

	mlstVoices.push_back(voiceData);

	mbActive = true;
}

//-----------------------------------------------------------------------

void cLuxEffect_PlayVoice::PauseCurrentVoices()
{
	if(mbActive==false || mbPaused) return;

	mbPaused = true;
	
	//Voice
	if(mpVoiceEntry && mpSoundHandler->IsValid(mpVoiceEntry, mlVoiceEntryID))
	{
		mpVoiceEntry->SetPaused(true);
	}

	//Effect
	if(mpEffectEntry && mpSoundHandler->IsValid(mpEffectEntry, mlEffectEntryID))
	{
		mpEffectEntry->SetPaused(true);
	}
}

//-----------------------------------------------------------------------

void cLuxEffect_PlayVoice::UnpauseCurrentVoices()
{
	if(mbActive==false || mbPaused==false) return;
	
	mbPaused = false;

	//Voice
	if(mpVoiceEntry && mpSoundHandler->IsValid(mpVoiceEntry, mlVoiceEntryID))
	{
		mpVoiceEntry->SetPaused(false);
	}

	//Effect
	if(mpEffectEntry && mpSoundHandler->IsValid(mpEffectEntry, mlEffectEntryID))
	{
		mpEffectEntry->SetPaused(false);
	}
}

//-----------------------------------------------------------------------


void cLuxEffect_PlayVoice::Update(float afTimeStep)
{
	//do not want to have like this, because then loading save when playing last voice + callback will not work and callback will not be called.
	//if(mpVoiceEntry==NULL && mpEffectEntry==NULL && mlstVoices.empty()) return; 

	if (mfVolumeMul < 1.0f)
	{
		if (mpVoiceEntry && mpSoundHandler->IsValid(mpVoiceEntry, mlVoiceEntryID))
		{
			mpVoiceEntry->SetVolumeMul(mfVolumeMul);
		}

		if (mpEffectEntry && mpSoundHandler->IsValid(mpEffectEntry, mlEffectEntryID))
		{
			mpEffectEntry->SetVolumeMul(mfVolumeMul);
		}
	}

	const bool bValidVoice  = mpSoundHandler->IsValid(mpVoiceEntry, mlVoiceEntryID);
	const bool bValidEffect = mpSoundHandler->IsValid(mpEffectEntry, mlEffectEntryID);

	if (!bValidVoice)
	{
		mpVoiceEntry = NULL;
		mlVoiceEntryID = -1;
	}

	if (!bValidEffect)
	{
		mpEffectEntry = NULL;
		mlEffectEntryID = -1;
		mbEffectFadeStarted = false;
	}

	////////////////////////////////
	// Voice is still playing
	if (bValidVoice)
	{
		return;
	}

	////////////////////////////////
	// No voice, but effect is still playing
	if (mlstVoices.empty() && bValidEffect)
	{
		if (!mbEffectFadeStarted)
		{
			mpEffectEntry->FadeOut(3.0f);
			mbEffectFadeStarted = true;
		}

		return;
	}

	if (mlstVoices.empty())
	{
		//Need to save as it will be reseted otherwise!
		tString sCallback = msOverCallback;

		//Reset before calling so it is possible to start voices from callback!
		float fPreVolMul = mfVolumeMul;
		Reset();
		mfVolumeMul = fPreVolMul;
		SetActive(false);

		if (sCallback != "")
		{
			gpBase->mpMapHandler->GetCurrentMap()->RunScript(sCallback + "()");
		}

		return;
	}

	cLuxVoiceData& voiceData = mlstVoices.front();

	mpVoiceEntry = NULL;
	mlVoiceEntryID = -1;
	mbCurrentVoiceStarted = false;

	//////////////////////
	//GUI sound
	if (voiceData.mbUsePosition == false)
	{
		mpVoiceEntry = mpSoundHandler->PlayGuiStream(voiceData.msVoiceFile, false, false, 1.0f);
		
		if (mpVoiceEntry)
		{
			mpVoiceEntry->SetVoice(true);
			mlVoiceEntryID = mpVoiceEntry->GetId();
			mbCurrentVoiceStarted = true;
		}

		if (voiceData.msEffectFile != "")
		{
			mpEffectEntry = mpSoundHandler->PlayGuiStream(voiceData.msEffectFile, false, false, 1.0f);
			
			if (mpEffectEntry)
			{
				mlEffectEntryID = mpEffectEntry->GetId();
			}
		}
	}
	//////////////////////
	//3D sound with position
	else
	{
		mpVoiceEntry = mpSoundHandler->Play(voiceData.msVoiceFile, false, false, 1.0f, voiceData.mvPosition,
			voiceData.mfMinDistance, voiceData.mfMaxDistance, voiceData.mfMinDistance, voiceData.mfMaxDistance,
			eSoundEntryType_Gui, false, true, 0, true);

		if (mpVoiceEntry)
		{
			mpVoiceEntry->SetVoice(true);
			mbCurrentVoiceStarted = true;
			mlVoiceEntryID = mpVoiceEntry->GetId();
		}

		if (voiceData.msEffectFile != "")
		{
			mpEffectEntry = mpSoundHandler->Play(voiceData.msEffectFile, false, false, 1.0f, voiceData.mvPosition,
				voiceData.mfMinDistance, voiceData.mfMaxDistance, voiceData.mfMinDistance, voiceData.mfMaxDistance,
				eSoundEntryType_Gui, false, true, 0, true);
			if (mpEffectEntry) mlEffectEntryID = mpEffectEntry->GetId();
		}
	}

	//////////////////////
	//Text
	mvCurrentTextRows.clear();
	if (voiceData.msText != _W(""))
	{
		mpFont->GetWordWrapRows(mfRowWidth, mvFontSize.y + 2, mvFontSize, voiceData.msText, &mvCurrentTextRows);

		mlTotalChars = voiceData.msText.size();
		mfTextDisplayTime = 0.0f;  
		mlCharsToDisplay = 0;     
	}

	//////////////////////
	//Pop!
	mlstVoices.pop_front();

	//////////////////////
	//Extra check in case the voices does not load.
	if (mlstVoices.empty() && mpVoiceEntry == NULL && mpEffectEntry == NULL)
	{
		//Reset before calling so it is possible to start voices from callback!
		Reset();
		SetActive(false);

		if (msOverCallback != "")
			gpBase->mpMapHandler->GetCurrentMap()->RunScript(msOverCallback + "()");
	}
}

//-----------------------------------------------------------------------

void cLuxEffect_PlayVoice::OnDraw(float afFrameTime)
{
	if (gpBase->mpMessageHandler->ShowSubtitles() == false) return;
	if (mvCurrentTextRows.empty()) return;
	
	cVector3f vStartPos(
		(gpBase->mvHudVirtualCenterSize.x * 0.5f) - (mfRowWidth * 0.5f), 
		(mfTextY) - (mvCurrentTextRows.size() * (mvFontSize.y + mfTextPadY)),
		4);

	/////////////
	//Animated
	if(gpBase->mpMessageHandler->AnimateSubtitles())
	{
		mfTextDisplayTime += afFrameTime;
		mlCharsToDisplay = (size_t)(mfTextDisplayTime / mfCharDisplaySpeed);

		size_t lTotalDisplayedChars = 0;

		for (size_t i = 0; i < mvCurrentTextRows.size(); ++i)
		{
			const tWString& tRowText = mvCurrentTextRows[i];
			size_t lCharsToShowInRow = std::min(tRowText.size(), mlCharsToDisplay - lTotalDisplayedChars);

			if (lCharsToShowInRow > 0)
			{
				gpBase->mpGameHudSet->DrawFont(tRowText.substr(0, lCharsToShowInRow), mpFont, vStartPos, mvFontSize, mSubtitleColor);
				lTotalDisplayedChars += lCharsToShowInRow;
			}

			vStartPos.y += mvFontSize.y + mfTextPadY;

			if (lTotalDisplayedChars >= mlCharsToDisplay)
				break;
		}
	}
	/////////////
	//Instant
	else
	{
		for (size_t i = 0; i < mvCurrentTextRows.size(); ++i)
		{
			gpBase->mpGameHudSet->DrawFont(mvCurrentTextRows[i], mpFont, vStartPos, mvFontSize, mSubtitleColor);
			vStartPos.y += mvFontSize.y + mfTextPadY;
		}
	}
}
//-----------------------------------------------------------------------

void cLuxEffect_PlayVoice::Reset()
{
	if(mpVoiceEntry != NULL && mpSoundHandler->IsValid(mpVoiceEntry,mlVoiceEntryID)) mpVoiceEntry->Stop();
	mpVoiceEntry = NULL;

	if(mpEffectEntry != NULL && mpSoundHandler->IsValid(mpEffectEntry,mlEffectEntryID)) mpEffectEntry->Stop();
	mpEffectEntry = NULL;
	
	mvCurrentTextRows.clear();

	mlstVoices.clear();
	
	msOverCallback = "";

	mbPaused = false;

	mfVolumeMul = 1.0f;

	mbEffectFadeStarted = false;
	
	mbCurrentVoiceStarted = false;
}

void cLuxEffect_PlayVoice::SetVolumeMul(float afMul)
{
	mfVolumeMul = afMul;

	if (mpVoiceEntry && mpSoundHandler->IsValid(mpVoiceEntry, mlVoiceEntryID))
	{
		mpVoiceEntry->SetVolumeMul(mfVolumeMul);
	}

	if (mpEffectEntry && mpSoundHandler->IsValid(mpEffectEntry, mlEffectEntryID))
	{
		mpEffectEntry->SetVolumeMul(mfVolumeMul);    
	}
}

//-----------------------------------------------------------------------

bool cLuxEffect_PlayVoice::VoiceDonePlaying()
{
	return (mlstVoices.empty() && mpVoiceEntry == NULL && mpEffectEntry == NULL);
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// SCREEN IMAGE
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

cLuxEffect_ScreenImage::cLuxEffect_ScreenImage()
{
	mpImage = NULL;
	Reset();
}

//-----------------------------------------------------------------------

cLuxEffect_ScreenImage::~cLuxEffect_ScreenImage()
{
	Reset();
}

//-----------------------------------------------------------------------

void cLuxEffect_ScreenImage::Reset()
{
	if (mpImage)
	{
		gpBase->mpEngine->GetGui()->DestroyGfx(mpImage);
		mpImage = NULL;
	}

	msImageName.clear();

	mfAlpha = 0;

	mPhase = eLuxEffectScreenImagePhase_LastEnum;

	mfDuration = 0;
	mfFadeIn = 0;
	mfFadeOut = 0;

	mbDraw=false;

	mvImagePos = cVector2f(0, 0);
	mfImageSize = 0;

	SetActive(false);
}

//-----------------------------------------------------------------------

void cLuxEffect_ScreenImage::Start(	const tString& asImageName, float afX, float afY, float afScale, 
									bool abUseRelativeCoordinates, float afDuration, float afFadeIn, float afFadeOut)
{
	Reset();

	msImageName = asImageName;
	mpImage = gpBase->mpEngine->GetGui()->CreateGfxImage(msImageName, eGuiMaterial_Alpha, cColor(1, 1));

	if (mpImage == NULL)
	{
		Error("Effect Screen Image failed! Not able to load image '%s'", msImageName.c_str());
		return;
	}

	cVector2f vPos(afX, afY);

	if (abUseRelativeCoordinates)
	{
		mvImagePos.x = gpBase->mvHudVirtualSize.x * 0.5f + afX * gpBase->mvHudVirtualSize.x;
		mvImagePos.y = gpBase->mvHudVirtualSize.y * 0.5f + afY * gpBase->mvHudVirtualSize.y;
	}
	else
	{
		mvImagePos.x = gpBase->mvHudVirtualSize.x * 0.5f + afX;
		mvImagePos.y = gpBase->mvHudVirtualSize.y * 0.5f + afY;
	}
	mfImageSize = afScale;


	mfDuration = afDuration;
	mfFadeIn = afFadeIn;
	mfFadeOut = afFadeOut;
	mbDraw = true;
	mbActive = true;

	bool bInstant = mfFadeIn <= kEpsilonf;
	mfAlpha = bInstant ? 1.0f : 0.0f;
	mPhase  = bInstant ? eLuxEffectScreenImagePhase_Show : eLuxEffectScreenImagePhase_FadeIn;

	SetActive(true);
}

//-----------------------------------------------------------------------

void cLuxEffect_ScreenImage::Update(float afTimeStep)
{
	if (!mbDraw) return;


	switch (mPhase)
	{
	case eLuxEffectScreenImagePhase_FadeIn:
	{
		if (mfFadeIn <= 0.0f)
		{
			mfAlpha = 1.0f;
			mPhase = eLuxEffectScreenImagePhase_Show;
			break;
		}

		mfAlpha += afTimeStep / mfFadeIn;
		if (mfAlpha >= 1.0f)
		{
			mfAlpha = 1.0f;
			mPhase = eLuxEffectScreenImagePhase_Show;
		}
		break;
	}

	case eLuxEffectScreenImagePhase_Show:
	{
		mfDuration -= afTimeStep;
		if (mfDuration <= 0.0f)
		{
			if (mfFadeOut <= 0.0f)
			{
				Reset();
			}
			else
			{
				mPhase = eLuxEffectScreenImagePhase_FadeOut;
			}
		}
		break;
	}

	case eLuxEffectScreenImagePhase_FadeOut:
	{
		if (mfFadeOut <= 0.0f)
		{
			Reset();
			break;
		}

		mfAlpha -= afTimeStep / mfFadeOut;
		if (mfAlpha <= 0.0f)
		{
			mfAlpha = 0.0f;
			Reset();
		}
		break;
	}

	default:
		break;
	}
}

//-----------------------------------------------------------------------

void cLuxEffect_ScreenImage::OnDraw(float afFrameTime)
{
	if (!mbDraw) return;

	gpBase->mpGameHudSet->DrawGfx(
		mpImage, cVector3f(mvImagePos.x, mvImagePos.y, 5.0f), mfImageSize, cColor(1, 1, 1, mfAlpha), eGuiMaterial_Alpha, 0, false, 0);
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// EFFECT HANDLER
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

void cLuxEffectHandler::OnClearFonts()
{
	mpEmotionFlash->ClearFonts();
}

void cLuxEffectHandler::LoadFonts()
{
	mpEmotionFlash->LoadFonts();
}

void cLuxEffectHandler::OnStart()
{
}

//-----------------------------------------------------------------------


void cLuxEffectHandler::Reset()
{
	/////////////////////////
	// Effects
	for(size_t i=0; i<mvEffects.size(); ++i)
	{
		iLuxEffect *pEffect = mvEffects[i];
		pEffect->Reset();
		pEffect->SetActive(false);
	}

	/////////////////////////
	// World sound mul
    for(int i=0; i<eLuxGlobalVolumeType_LastEnum; ++i)
	{
		gpBase->mpEngine->GetSound()->GetSoundHandler()->SetGlobalSpeed(1, eSoundEntryType_World, i);
		gpBase->mpEngine->GetSound()->GetSoundHandler()->SetGlobalVolume(1, eSoundEntryType_World, i);
	}

	SetPlayerIsPaused(false);
}

//-----------------------------------------------------------------------

void cLuxEffectHandler::Update(float afTimeStep)
{
	for(size_t i=0; i<mvEffects.size(); ++i)
	{
		iLuxEffect *pEffect = mvEffects[i];
		if(pEffect->IsActive()) pEffect->Update(afTimeStep);
	}
}

//-----------------------------------------------------------------------

void cLuxEffectHandler::OnMapEnter(cLuxMap *apMap)
{
	
}

//-----------------------------------------------------------------------

void cLuxEffectHandler::OnMapLeave(cLuxMap *apMap)
{
	//////////////////
	// Reset some effects on map leave
	mpSepiaColor->FadeTo(0, 1);
	mpRadialBlur->FadeTo(0, 1);
	if(mpPlayCommentary->IsActive()) mpPlayCommentary->Stop();
}

//-----------------------------------------------------------------------



void cLuxEffectHandler::OnDraw(float afFrameTime)
{
	for(size_t i=0; i<mvEffects.size(); ++i)
	{
		iLuxEffect *pEffect = mvEffects[i];
		if(pEffect->IsActive()) pEffect->OnDraw(afFrameTime);
	}
}

//-----------------------------------------------------------------------

void cLuxEffectHandler::DoAction(eLuxPlayerAction aAction, bool abPressed)
{
	for(size_t i=0; i<mvEffects.size(); ++i)
	{
		iLuxEffect *pEffect = mvEffects[i];
		if(pEffect->IsActive()) pEffect->DoAction(aAction, abPressed);
	}
}

//-----------------------------------------------------------------------

void cLuxEffectHandler::SetPlayerIsPaused(bool abX)
{
	mbPlayerIsPaused = abX;
	gpBase->mpPlayer->SetActive(!abX);
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// PRIVATE METHODS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------


//-----------------------------------------------------------------------



