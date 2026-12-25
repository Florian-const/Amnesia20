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

#include "LuxPlayerHelpers.h"

#include "LuxPlayer.h"
#include "LuxMapHelper.h"
#include "LuxMapHandler.h"
#include "LuxMap.h"
#include "LuxMoveState_Normal.h"
#include "LuxMusicHandler.h"
#include "LuxHelpFuncs.h"
#include "LuxInventory.h"
#include "LuxEffectHandler.h"
#include "LuxEnemy.h"
#include "LuxProp.h"
#include "LuxProp_CritterBase.h"
#include "LuxHintHandler.h"
#include "LuxCompletionCountHandler.h"
#include "LuxInputHandler.h"
#include "LuxPlayerHands.h"
#include "LuxPostEffects.h"
#include "LuxProgressLogHandler.h"
#include "LuxDebugHandler.h"
#include "LuxConfigHandler.h"
#include "LuxPlayerState.h"
#include "LuxLoadScreenHandler.h"
#include "LuxMainMenu.h"
#include "LuxHandObject_LightSource.h"
#include "LuxSaveHandler.h"
#include "LuxAchievementHandler_Local.h"

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// PLAYER INSANITY COLLAPSE
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

cLuxPlayerInsanityCollapse::cLuxPlayerInsanityCollapse(cLuxPlayer *apPlayer) : iLuxPlayerHelper(apPlayer, "LuxPlayerInsanityCollapse")
{
	mfHeightAddGoal = gpBase->mpGameCfg->GetFloat("Player_General","InsanityCollapse_HeightAddGoal",-0.8f);
	
	mfCollapseEventSpeedMul = gpBase->mpGameCfg->GetFloat("Player_General", "InsanityCollapse_EventSpeedMul", 0.65f);

	mfHeightAddCollapseSpeed = gpBase->mpGameCfg->GetFloat("Player_General","InsanityCollapse_HeightAddCollapseSpeed",0.9f);
	mfHeightAddAwakeSpeed = gpBase->mpGameCfg->GetFloat("Player_General","InsanityCollapse_HeightAddAwakeSpeed",0.4f);
	mfRollCollapseSpeed = gpBase->mpGameCfg->GetFloat("Player_General","InsanityCollapse_RollCollapseSpeed",15);
	mfRollAwakeSpeed = gpBase->mpGameCfg->GetFloat("Player_General","InsanityCollapse_RollAwakeSpeed",10);

	mfSleepTime = gpBase->mpGameCfg->GetFloat("Player_General","InsanityCollapse_SleepTime",12);

	mfSleepSpeedMul = gpBase->mpGameCfg->GetFloat("Player_General","InsanityCollapse_SleepSpeedMul",0.2f);
	mfWakeUpSpeedMul = gpBase->mpGameCfg->GetFloat("Player_General","InsanityCollapse_WakeUpSpeedMul",0.5f);

	msStartSound = gpBase->mpGameCfg->GetString("Player_General","InsanityCollapse_StartSound", "player_bodyfall");
	msAwakenSound = gpBase->mpGameCfg->GetString("Player_General","InsanityCollapse_AwakenSound", "player_stand");
	msSleepLoopSound = gpBase->mpGameCfg->GetString("Player_General","InsanityCollapse_SleepLoopSound", "insanity_ear_ring.ogg");
	mfSleepLoopSoundVolume = gpBase->mpGameCfg->GetFloat("Player_General","InsanityCollapse_SleepLoopSoundVolume", 0.7f);

	msSleepRandomSound = gpBase->mpGameCfg->GetString("Player_General","InsanityCollapse_SleepRandomSound", "step_sneak_rock_rev.snt");
	mfSleepRandomMinTime = gpBase->mpGameCfg->GetFloat("Player_General","InsanityCollapse_SleepRandomMinTime", 1);
	mfSleepRandomMaxTime = gpBase->mpGameCfg->GetFloat("Player_General","InsanityCollapse_SleepRandomMaxTime", 3);

	mfAwakenSanity = gpBase->mpGameCfg->GetFloat("Player_General","InsanityCollapse_AwakenSanity", 37);

	//Init sound var here
	mpLoopSound = NULL;
}

cLuxPlayerInsanityCollapse::~cLuxPlayerInsanityCollapse()
{

}

//-----------------------------------------------------------------------

void cLuxPlayerInsanityCollapse::Reset()
{
	mbActive = false;
	mlState =0;
	mfHeightAdd =0;
	mfRoll =0;
	mfLayRoll = 0;
	mfT=0;
	mfRandomCount=0;
	mbPlayedSound = false;
	mbAllowFade = false;
	mbUpdateView = false;
	mlGlobalSanityCollapseCounter = 0;

	mpPlayer->GetHelperLantern()->SetDisabled(false);

	if(mpLoopSound && gpBase->mpEngine->GetSound()->GetSoundHandler()->IsValid(mpLoopSound, mlLoopSoundID))
	{
		mpLoopSound->Stop();
		mpLoopSound = NULL;
	}
}

//-----------------------------------------------------------------------

void cLuxPlayerInsanityCollapse::Start()
{
	if(mbActive) return;
	
	mpPlayer->ResetRun();

	////////////////
	// Stat
	mlGlobalSanityCollapseCounter++;

	if (!gpBase->mpCustomStory && !gpBase->mbGameFullConversion)
	{
		gpBase->UnlockAchievement("Bedlamite");
	}

	/////////////////
	// Sound
	mbPlayedSound = false;
	
	/////////////////
	// Fade
	mbAllowFade = true;
	
	/////////////////
	// Cam
	mbUpdateView = true;
	mfLayRoll = cMath::RandRectl(1, 2) == 1 ? -35.0f : 35.0f;

	/////////////////
	// Setup player
	mpPlayer->ChangeState(eLuxPlayerState_Normal);
	mpPlayer->ChangeMoveState(eLuxMoveState_Normal);
	mpPlayer->SetInsanityCollapseSpeedMul(mfSleepSpeedMul);
	
	/////////////////
	//Set up sound
	cSoundHandler *pSoundHandler = gpBase->mpEngine->GetSound()->GetSoundHandler();
	pSoundHandler->FadeGlobalVolume(0.75f, 0.15f, eSoundEntryType_World,eLuxGlobalVolumeType_InsanityCollapse, false);
	pSoundHandler->FadeGlobalSpeed(0.5f, 0.125f, eSoundEntryType_World,eLuxGlobalVolumeType_InsanityCollapse, false);

	/////////////////
	//Loop sound
	mpLoopSound = pSoundHandler->PlayGui(msSleepLoopSound, false, true,1.0f);
	if(mpLoopSound)
	{
		mpLoopSound->FadeIn(mfSleepLoopSoundVolume, 0.2f);
		mlLoopSoundID = mpLoopSound->GetId();
	}

	/////////////////
	//Attract enemies
	cLuxMap *pMap = gpBase->mpMapHandler->GetCurrentMap();
	cLuxEnemyIterator enemyIt = pMap->GetEnemyIterator();
	while(enemyIt.HasNext())
	{
		iLuxEnemy *pEnemy = enemyIt.Next();
		if (pEnemy->IsActive()) pEnemy->ForcePlayerAwareness(false);
	}

	/////////////////
	//Setup variables.	
	mbActive = true;

	mlState =0;
	mfHeightAdd =0;
	mfRoll =0;
	mfT=0;
	mfRandomCount=0;
}

//-----------------------------------------------------------------------

void cLuxPlayerInsanityCollapse::Stop()
{
	if(mbActive==false) return;

	cSoundHandler *pSoundHandler = gpBase->mpEngine->GetSound()->GetSoundHandler();
	pSoundHandler->FadeGlobalVolume(1, 0.3f, eSoundEntryType_World,eLuxGlobalVolumeType_InsanityCollapse, false);
	pSoundHandler->FadeGlobalSpeed(1, 0.5f, eSoundEntryType_World,eLuxGlobalVolumeType_InsanityCollapse, false);

	mpPlayer->SetInsanityCollapseSpeedMul(1.0f);
	
	if(mpLoopSound && pSoundHandler->IsValid(mpLoopSound, mlLoopSoundID))
	{
		mpLoopSound->FadeOut(1.0f);
	}

	mbActive = false;
	
	mlState =0;
	mfT =0;
	mfRoll =0;
	mfHeightAdd=0;
	mpPlayer->FadeRollTo(0, 10,10);
	mpPlayer->MoveHeadPosAdd(eLuxHeadPosAdd_InsanityCollapse, cVector3f(0,0,0),1, 0.1f);
	mpPlayer->GetHelperLantern()->SetDisabled(false);
}

//-----------------------------------------------------------------------

void cLuxPlayerInsanityCollapse::Update(float afTimeStep)
{
	if(mbActive==false) return;

	////////////////////////
	// Vars
	const float fInsanityCollapseSpeedMul = mfCollapseEventSpeedMul + kEpsilonf;

	float fTime = 0.0f;
	float fAddCamMul = 0.11f;

	float fHeightAddSpeed = mfHeightAddCollapseSpeed;
	cVector3f vHeadPosGoal = 0;
	float fHeightSlowDownDist = 0;
	
	float fRollSpeed = mfRollCollapseSpeed;
	float fRollMaxSpeed = 0;
	float fRollTo = 0;

	////////////////////////
	// Collapse (1/4)
	if(mlState == 0)
	{
		mfT += afTimeStep;
		fTime = 0.15f / fInsanityCollapseSpeedMul;

		vHeadPosGoal = cVector3f(0.02f, mfHeightAddGoal * 0.95f, -0.03f);
		fHeightSlowDownDist = vHeadPosGoal.y *0.9f;
	
		mpPlayer->GetCamera()->AddPitch(afTimeStep * fAddCamMul);
		mpPlayer->GetCamera()->AddYaw(afTimeStep * fAddCamMul * 2);

		if(mbUpdateView)
		{
			mpPlayer->MoveHeadPosAdd(eLuxHeadPosAdd_InsanityCollapse, vHeadPosGoal, fHeightAddSpeed, fHeightSlowDownDist);
			mbUpdateView = false;
		}
		if(mbAllowFade)
		{
			gpBase->mpEffectHandler->GetFade()->FadeOut(fTime *4.0f);
			mbAllowFade = false;
		}
		if (mfT >= fTime)
		{
			mfT = 0;
			mlState = 1;
			mbAllowFade = true;
			mbUpdateView = true;
		}
	}
	////////////////////////
	// Collapse (2/4)
	if (mlState == 1)
	{
		mfT += afTimeStep;
		fTime = 0.18f / fInsanityCollapseSpeedMul;

		fRollTo = cMath::ToRad(mfLayRoll) * 0.07f;
		fRollSpeed = mfRollCollapseSpeed;
		fRollMaxSpeed = 0.29f;

		mpPlayer->GetCamera()->AddPitch(-afTimeStep * fAddCamMul);
		mpPlayer->GetCamera()->AddYaw(-afTimeStep * fAddCamMul);

		if (mbUpdateView)
		{
			mpPlayer->FadeRollTo(fRollTo, mfRollCollapseSpeed, fRollMaxSpeed);
			mbUpdateView = false;
		}
		if (mfT >= fTime)
		{
			mfT = 0;
			mlState = 2;
			mbUpdateView = true;
		}
	}
	////////////////////////
	// Collapse (3/4)
	if (mlState == 2)
	{
		vHeadPosGoal = cVector3f(0, mfHeightAddGoal, 0);
		fHeightSlowDownDist = mfHeightAddGoal * 0.9f;

		mpPlayer->GetCamera()->AddPitch(afTimeStep * fAddCamMul);
		mpPlayer->GetCamera()->AddYaw(-afTimeStep * fAddCamMul);

		if (mbUpdateView)
		{
			mpPlayer->MoveHeadPosAdd(eLuxHeadPosAdd_InsanityCollapse, vHeadPosGoal, fHeightAddSpeed, fHeightSlowDownDist);
			mbUpdateView = false;
		}
		if (mbAllowFade)
		{
			gpBase->mpEffectHandler->GetFade()->FadeIn(2.0f);
			mbAllowFade = false;
		}
		if (fabs(mpPlayer->GetHeadPosAdd(eLuxHeadPosAdd_InsanityCollapse).y - vHeadPosGoal.y)
			<= (0.25f * fInsanityCollapseSpeedMul) * fabs(vHeadPosGoal.y))
		{
			mlState = 3;
			mbUpdateView = true;
		}
	}
	////////////////////////
	// Collapse (4/4)
	if (mlState == 3 || mlState == 4)
	{
		if(mlState == 3)
		mfT += afTimeStep;

		fTime = 0.25f / fInsanityCollapseSpeedMul;

		fRollTo =  cMath::ToRad(mfLayRoll);
		fRollSpeed = mfRollCollapseSpeed;
		fRollMaxSpeed = 1.35f;

		if (!mbPlayedSound)
		{
			gpBase->mpHelpFuncs->PlayGuiSoundData(msStartSound, eSoundEntryType_World, true);
			mbPlayedSound = true;

			mpPlayer->GetHelperLantern()->SetActive(false, false, false);
			mpPlayer->GetHelperLantern()->SetDisabled(true);
			mpPlayer->SetCurrentHandObjectDrawn(false);
			gpBase->mpEffectHandler->GetScreenShake()->Start(0.01f, fTime, 0, 0.01f);
		}
		if (mbUpdateView)
		{
			mpPlayer->FadeRollTo(fRollTo, mfRollCollapseSpeed, fRollMaxSpeed);
			mbUpdateView = false;
		}
		if(mbAllowFade)
		{
			gpBase->mpEffectHandler->GetFade()->FadeOut(fTime * 1.2f);
			mbAllowFade = false;
		}
		if (mfT >= fTime && mlState == 3)
		{
			mfT = 0;
			mlState = 4;
			mbAllowFade = true;
			mbUpdateView = true;
		}
	}
	////////////////////////
	// Sleep
	if(mlState == 4)
	{
		if (mbAllowFade)
		{
			gpBase->mpEffectHandler->GetFade()->FadeIn(mfSleepTime * 0.5f);
			mbAllowFade = false;
		}

		////////////////////////
		// Sanity collapse damage
		if (gpBase->GetDifficulty() == eLuxDifficultyLevel_Hard)
		{
			const float fDamagePerSecond = 100.0f / cMath::Max(mfSleepTime, kEpsilonf);
			const float fTimeLeft = cMath::Max(mfSleepTime - mfT, 0.0f);
			const float fDamageTime = cMath::Min(afTimeStep, fTimeLeft);

			mpPlayer->AddHealth(-(fDamagePerSecond * fDamageTime));
		}

		mfT += afTimeStep;

		////////////////////////
		// Random sounds
		mfRandomCount -= afTimeStep;
		if(mfRandomCount <0)
		{
			gpBase->mpHelpFuncs->PlayGuiSoundData(msSleepRandomSound, eSoundEntryType_Gui, true);
			mfRandomCount = cMath::RandRectf(mfSleepRandomMinTime, mfSleepRandomMaxTime);
		}

		///////////////////////
		//Wake up
		if(mfT > mfSleepTime)
		{
			cSoundHandler *pSoundHandler = gpBase->mpEngine->GetSound()->GetSoundHandler();
			pSoundHandler->FadeGlobalVolume(1, 0.2f, eSoundEntryType_World,eLuxGlobalVolumeType_InsanityCollapse, false);
			pSoundHandler->FadeGlobalSpeed(1, 0.25f, eSoundEntryType_World,eLuxGlobalVolumeType_InsanityCollapse, false);

			mpPlayer->SetInsanityCollapseSpeedMul(mfWakeUpSpeedMul);

			mpPlayer->FadeRollTo(0, 5, 6);

			if(mpLoopSound && pSoundHandler->IsValid(mpLoopSound, mlLoopSoundID))
			{
				mpLoopSound->FadeOut(0.3f);
			}

			mpPlayer->SetSanity(mfAwakenSanity);

			mpPlayer->GetHelperLantern()->SetDisabled(false);
			gpBase->mpHelpFuncs->PlayGuiSoundData(msAwakenSound, eSoundEntryType_World, true);
			mlState =5;
			mbUpdateView = true;
		}
	}
	////////////////////////
	// Awake
	else if(mlState == 5)
	{
		float fHeightAdd = mpPlayer->GetHeadPosAdd(eLuxHeadPosAdd_InsanityCollapse).y;

		if (fHeightAdd < 0)
		{
			if(mbUpdateView)
			{
				mpPlayer->MoveHeadPosAdd(eLuxHeadPosAdd_InsanityCollapse, cVector3f(0, 0, 0), mfHeightAddAwakeSpeed, fabs(fHeightAdd) * 0.1f);
				mbUpdateView = false;
			}

			fHeightAdd = mpPlayer->GetHeadPosAdd(eLuxHeadPosAdd_InsanityCollapse).y;

			if (fabs(fHeightAdd) <= 0.1f)
			{
				mbActive = false;
				mpPlayer->SetInsanityCollapseSpeedMul(1.0f);
				mpPlayer->SetCrouchDisabled(false);
				mpPlayer->SetJumpDisabled(false);
			}
		}
	}
}


//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// PLAYER SIGHT SWAY
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

cLuxPlayerCamDirEffects::cLuxPlayerCamDirEffects(cLuxPlayer *apPlayer) : iLuxPlayerHelper(apPlayer, "LuxPlayerCamDirEffects")
{
	mfStartSwayMaxSanity =  gpBase->mpGameCfg->GetFloat("Player_Sanity","StartSwayMaxSanity",0);
	mlMaxPositions = gpBase->mpGameCfg->GetInt("Player_Sanity","SwayMaxSavedPositions",0);
}

cLuxPlayerCamDirEffects::~cLuxPlayerCamDirEffects()
{

}

//-----------------------------------------------------------------------

void cLuxPlayerCamDirEffects::Reset()
{
	mbSwayActive = false;

	mlstPrevAdd.clear();
	mvSwayAdd = 0;
	
	mvNextAdd = 0;

	mfSwayAlpha =0;
}

//-----------------------------------------------------------------------


void cLuxPlayerCamDirEffects::Update(float afTimeStep)
{
	////////////////////
	// Check if insane
	if(mbSwayActive==false && mpPlayer->GetSanity() <= mfStartSwayMaxSanity)
	{
		SetSwayActive(true);
	}
	else if(mbSwayActive && mpPlayer->GetSanity() > mfStartSwayMaxSanity)
	{
		SetSwayActive(false);
	}

	////////////////////
	// Alpha
	if(mbSwayActive && mfSwayAlpha<1)
	{
		mfSwayAlpha += afTimeStep *0.1f;
		if(mfSwayAlpha > 1) mfSwayAlpha =1;
	}
	else if(mbSwayActive==false && mfSwayAlpha>0)
	{
		mfSwayAlpha -= afTimeStep *0.2f;
		if(mfSwayAlpha < 0)
		{
			mfSwayAlpha =0;
			mlstPrevAdd.clear();
			mvNextAdd = 0;
			mvSwayAdd = 0;
		}
	}

	////////////////////
	// Check Sane
	UpdateSway(afTimeStep);
}

//-----------------------------------------------------------------------

float cLuxPlayerCamDirEffects::AddAndGetYawAdd(float afX)
{
	float fYaw = afX;
	if(mlstPrevAdd.empty()==false) fYaw = mvSwayAdd.x * mfSwayAlpha + afX *(1-mfSwayAlpha);

	if(mfSwayAlpha>0) mvNextAdd.x  = afX;
	return fYaw;
}

float cLuxPlayerCamDirEffects::AddAndGetPitchAdd(float afX)
{
	float fPitch = afX;
	if(mlstPrevAdd.empty()==false) fPitch = mvSwayAdd.y*mfSwayAlpha + afX *(1-mfSwayAlpha);

	if(mfSwayAlpha>0) mvNextAdd.y  = afX;
	return fPitch;
}

//-----------------------------------------------------------------------

void cLuxPlayerCamDirEffects::SetSwayActive(bool abX)
{
	if(mbSwayActive == abX) return;

	mbSwayActive = abX;
}

//-----------------------------------------------------------------------


void cLuxPlayerCamDirEffects::UpdateSway(float afTimeStep)
{
	if(mbSwayActive==false && mlstPrevAdd.empty() && mfSwayAlpha<=0) return;

	//////////////////////////////////
	//Add Yaw and Pitch and pop front is needed
	mlstPrevAdd.push_back(mvNextAdd);
	mvNextAdd =0;

	if((int)mlstPrevAdd.size() > mlMaxPositions)
	{
		mlstPrevAdd.pop_front();
	}
	
	////////////////////////////
	// Calculate the sway add
	cVector2f vTotal(0);
	tVector2fListIt it = mlstPrevAdd.begin();
	for(; it != mlstPrevAdd.end(); ++it)
	{
		vTotal += *it;
	}

	mvSwayAdd = vTotal/(float)mlstPrevAdd.size();
}

//-----------------------------------------------------------------------


//////////////////////////////////////////////////////////////////////////
// PLAYER SPAWN PS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

cLuxPlayerSpawnPS::cLuxPlayerSpawnPS(cLuxPlayer *apPlayer) : iLuxPlayerHelper(apPlayer, "LuxPlayerSpawnPS")
{

}

cLuxPlayerSpawnPS::~cLuxPlayerSpawnPS()
{

}

//-----------------------------------------------------------------------

void cLuxPlayerSpawnPS::Reset()
{
	mbActive = false;
	msFileName = "";

	cLuxMap *pMap = gpBase->mpMapHandler->GetCurrentMap();
	if(pMap && mvSpawnPos.empty()==false)
	{
		cWorld *pWorld = pMap->GetWorld();
		for(size_t i=0; i<mvSpawnPos.size(); ++i)
		{
			cParticleSystem *pPS = mvSpawnPos[i].mpPS;

			if(pWorld->ParticleSystemExists(pPS))
				pWorld->DestroyParticleSystem(pPS);
		}
	}

	mvSpawnPos.clear();
}

//-----------------------------------------------------------------------

void cLuxPlayerSpawnPS::Start(const tString& asFileName)
{
	if(LoadSpawnPSFile(asFileName)==false)
	{
		return;
	}

	msFileName = asFileName;
	mbActive = true;
	
	RespawnAll();
}

//-----------------------------------------------------------------------

void cLuxPlayerSpawnPS::Stop()
{
	mbActive = false;
	DestroyAllSpawnPoints();
}

//-----------------------------------------------------------------------

void cLuxPlayerSpawnPS::RespawnAll()
{
	DestroyAllSpawnPoints();
	GenerateAllSpawnPos();
}

//-----------------------------------------------------------------------

void cLuxPlayerSpawnPS::Update(float afTimeStep)
{
	if(mbActive==false) return;

	cVector3f vPlayerPos = mpPlayer->GetCharacterBody()->GetFeetPosition();
	cWorld *pWorld = gpBase->mpMapHandler->GetCurrentMap()->GetWorld();

	for(size_t i=0; i<mvSpawnPos.size(); ++i)
	{
		cLuxPlayerSpawnPS_SpawnPos &spawnPos = mvSpawnPos[i];

		cVector3f vCurrentLocal = spawnPos.mvPos - vPlayerPos;

		///////////////////
		// Check if outside of "radius" (really a square)
		if(fabs(vCurrentLocal.x) > mfRadius || fabs(vCurrentLocal.z) > mfRadius)
		{
			////////////////////
			//Kill PS
			cParticleSystem *pPS = spawnPos.mpPS;
			if(pPS && pWorld->ParticleSystemExists(pPS))
			{
				pPS->Kill();
			}

			////////////////////
			//Get new position, opposite of the old
			cVector3f vAdd(0);
			cVector3f vMul(1);
			if(vCurrentLocal.x > mfRadius){			vAdd.x = vCurrentLocal.x - mfRadius;	vMul.x=-1; }
			else if(vCurrentLocal.x < -mfRadius){	vAdd.x = vCurrentLocal.x + mfRadius;	vMul.x=-1; }
			if(vCurrentLocal.z > mfRadius){			vAdd.z = vCurrentLocal.z - mfRadius;	vMul.z=-1; }
			else if(vCurrentLocal.z < -mfRadius){	vAdd.z = vCurrentLocal.z + mfRadius;	vMul.z=-1; }

			cVector3f vTemp = vCurrentLocal;
			vCurrentLocal = vCurrentLocal*vMul + vAdd*2;//*2=first remove the offset and then put it inside.

			//Still do random height!
			vCurrentLocal.y = vPlayerPos.y;
			vCurrentLocal.y += mfHeightFromFeet + cMath::RandRectf(mfHeightAddMin, mfHeightAddMax);

			spawnPos.mvPos = vPlayerPos + vCurrentLocal;

			////////////////////
			//Create Particle System
			spawnPos.mpPS = CreatePS(&spawnPos);
		}
		///////////////////
		// Update the local pos
		else
		{
			spawnPos.mvLastLocalPos = vCurrentLocal;
		}
	}
}

//-----------------------------------------------------------------------

void cLuxPlayerSpawnPS::GenerateAllSpawnPos()
{
	cVector3f vPlayerPos = mpPlayer->GetCharacterBody()->GetFeetPosition();

	cVector3f vStep = cVector3f(1/mfDensity, 0, 1/mfDensity);
	cVector3f vLocalStartPos = cVector3f(-mfRadius, 0, -mfRadius) + vStep*0.5f;
	cVector3f vLocalPos = vLocalStartPos;

	for(; vLocalPos.z < mfRadius; vLocalPos.z += vStep.z)
	{
		vLocalPos.x = vLocalStartPos.x;

		for(; vLocalPos.x < mfRadius; vLocalPos.x += vStep.x)
		{
			cLuxPlayerSpawnPS_SpawnPos spawnPos;

			float fRandRange = (1.0f/mfDensity)*0.2f;
			cVector3f vFinalLocalPos = vLocalPos +	cMath::RandRectVector3f(cVector3f(-fRandRange,0,-fRandRange),
																			cVector3f(fRandRange,0,fRandRange));
			vFinalLocalPos.y += mfHeightFromFeet + cMath::RandRectf(mfHeightAddMin, mfHeightAddMax);

			spawnPos.mvLastLocalPos = vFinalLocalPos;
			spawnPos.mvPos = vPlayerPos + vFinalLocalPos;

			spawnPos.mpPS = CreatePS(&spawnPos);
			if(spawnPos.mpPS)
				mvSpawnPos.push_back(spawnPos);
		}
	}
}

//-----------------------------------------------------------------------

cParticleSystem* cLuxPlayerSpawnPS::CreatePS(cLuxPlayerSpawnPS_SpawnPos *apSpawnPos)
{
	cWorld *pWorld = gpBase->mpMapHandler->GetCurrentMap()->GetWorld();
	cParticleSystem *pPS = pWorld->CreateParticleSystem("SpawnPS", msParticleSystem, 1);
	if(pPS)
	{
		pPS->SetPosition(apSpawnPos->mvPos);
		pPS->SetFadeAtDistance(mbFadePS);
		pPS->SetMinFadeDistanceStart(mfPSMinFadeStart);
		pPS->SetMinFadeDistanceEnd(mfPSMinFadeEnd);
		pPS->SetMaxFadeDistanceStart(mfPSMaxFadeStart);
		pPS->SetMaxFadeDistanceEnd(mfPSMaxFadeEnd);
		pPS->SetColor(mPSColor);
	}
	return pPS;
}

//-----------------------------------------------------------------------

void cLuxPlayerSpawnPS::DestroyAllSpawnPoints()
{
	cWorld *pWorld = gpBase->mpMapHandler->GetCurrentMap()->GetWorld();
	for(size_t i=0; i<mvSpawnPos.size(); ++i)
	{
		//Detroy particle system
		cLuxPlayerSpawnPS_SpawnPos &spawnPos = mvSpawnPos[i];
		cParticleSystem *pPS = spawnPos.mpPS;
		if(pPS && pWorld->ParticleSystemExists(pPS))
		{
			pPS->Kill();
		}		
	}
	mvSpawnPos.clear();
}

//-----------------------------------------------------------------------

bool cLuxPlayerSpawnPS::LoadSpawnPSFile(const tString& asFileName)
{
	tString sFile = cString::SetFileExt(asFileName, "sps");
	cResources *pResources = gpBase->mpEngine->GetResources();

	iXmlDocument *pXmlDoc = pResources->LoadXmlDocument(sFile);
	if(pXmlDoc==NULL)
	{
		Error("Could not load sps file: '%s'\n", sFile.c_str());
		return false;
	}

	msParticleSystem = pXmlDoc->GetAttributeString("ParticleSystem","");
	mfHeightFromFeet = pXmlDoc->GetAttributeFloat("HeightFromFeet",0);
	mfHeightAddMin = pXmlDoc->GetAttributeFloat("HeightAddMin",0);
	mfHeightAddMax = pXmlDoc->GetAttributeFloat("HeightAddMax",0);
	mfDensity = pXmlDoc->GetAttributeFloat("Density",0);
	mfRadius = pXmlDoc->GetAttributeFloat("Radius",0);
	mPSColor = pXmlDoc->GetAttributeColor("PSColor",cColor(0));
	mbFadePS = pXmlDoc->GetAttributeBool("FadePS",true);
	mfPSMinFadeStart = pXmlDoc->GetAttributeFloat("PSMinFadeStart",0);
	mfPSMinFadeEnd = pXmlDoc->GetAttributeFloat("PSMinFadeEnd",0);
	mfPSMaxFadeStart = pXmlDoc->GetAttributeFloat("PSMaxFadeStart",0);
	mfPSMaxFadeEnd = pXmlDoc->GetAttributeFloat("PSMaxFadeEnd",0);
	
	pResources->DestroyXmlDocument(pXmlDoc);

	return true;
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// PLAYER HURT
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

cLuxPlayerHurt::cLuxPlayerHurt(cLuxPlayer* apPlayer) : iLuxPlayerHelper(apPlayer, "LuxPlayerHurt")
{
	mfEffectStartHealth = gpBase->mpGameCfg->GetFloat("Player_General", "Hurt_EffectStartHealth", 0);
	mfMinMoveMul = gpBase->mpGameCfg->GetFloat("Player_General", "Hurt_MinSpeedMul", 0);

	mfMaxPantCount = gpBase->mpGameCfg->GetFloat("Player_General", "Hurt_MaxPantCount", 0);
	mfPantSpeed = gpBase->mpGameCfg->GetFloat("Player_General", "Hurt_PantSpeed", 0);
	mfPantSize = gpBase->mpGameCfg->GetFloat("Player_General", "Hurt_PantSize", 0);

	mfHealthRegainSpeed = gpBase->mpGameCfg->GetFloat("Player_General", "HealthRegainSpeed", 0);
	mfHealthRegainLimit = gpBase->mpGameCfg->GetFloat("Player_General", "HealthRegainLimit", 0);

	mfVignetteStartHealth = gpBase->mpMenuCfg->GetFloat("PlayerHudEffect", "HurtVignetteStartHealth", 55);
	mHurtFinalColor = gpBase->mpMenuCfg->GetColor("PlayerHudEffect", "HurtVignetteFinalColor", cColor(0.5, 0, 0, 1));
	mpHurtGfx = gpBase->mpEngine->GetGui()->CreateGfxImage("hud_corner_demi_vignette.jpg", eGuiMaterial_Additive, cColor(1, 1));

	mHurtOscill.SetUp(0, 1, 0, 0.5f, 0.5f);
}

cLuxPlayerHurt::~cLuxPlayerHurt()
{

}

//-----------------------------------------------------------------------

void cLuxPlayerHurt::Reset()
{
	mfAlpha = 0;
	mfPantCount =0;
	mfPantPosAdd = 0;
	mfPantPosAddVel = 0;
	mfPantPosAddDir = 1.0f;
	mfHurtAlpha = 0;

	cLuxPostEffect_Hurt* pHurtEffect = gpBase->mpPostEffectHandler->GetHurt();
	pHurtEffect->SetIntensity(0.0f);
	pHurtEffect->SetActive(false);
}

//-----------------------------------------------------------------------

void cLuxPlayerHurt::Update(float afTimeStep)
{
	///////////////////////////
	// Health regain
	if(mpPlayer->GetHealth() < mfHealthRegainLimit)
	{
		if( !(gpBase->GetDifficulty() == eLuxDifficultyLevel_Hard && mpPlayer->GetInsanityCollapse()->IsActive()) )
		mpPlayer->AddHealth(mfHealthRegainSpeed * afTimeStep);
	}

	const float fHealth = mpPlayer->GetHealth();

	////////////////////////////
	// Check if update is needed
	if ((mfAlpha <= 0 && fHealth > mfEffectStartHealth) || mpPlayer->IsDead())
	{
		mfHurtAlpha = 0;

		cLuxPostEffect_Hurt* pHurtEffect = gpBase->mpPostEffectHandler->GetHurt();
		pHurtEffect->SetIntensity(0.0f);
		pHurtEffect->SetActive(false);
		return;
	}

	float fWantedAlpha = 1.0f - (fHealth / mfEffectStartHealth);
	fWantedAlpha = cMath::Clamp(fWantedAlpha, 0.0f, 1.0f);

	//////////////////////////////
	// Alpha
	if(mfAlpha < fWantedAlpha)
	{
		mfAlpha += afTimeStep;
		if(mfAlpha > fWantedAlpha) mfAlpha = fWantedAlpha;
	}
	else if(mfAlpha > fWantedAlpha)
	{
		mfAlpha -= afTimeStep;
		if(mfAlpha < fWantedAlpha) mfAlpha = fWantedAlpha;
	}

	mpPlayer->SetHurtMoveSpeedMul(mfMinMoveMul*mfAlpha + (1-mfAlpha) );

	//////////////////////////////
	//Vignette Alpha
	mHurtOscill.Update(afTimeStep);

	if (mHurtOscill.val <= kEpsilonf)
	{
		float fOscil = 0.25f + (fabsf(fHealth - mfEffectStartHealth) / mfEffectStartHealth) * 1.75f;
		mHurtOscill.SetUp(0, 1, 0, fOscil, fOscil * 0.25f);
	}

	if (fHealth >= mfVignetteStartHealth * 0.9f)
	{
		if (mfHurtAlpha > 0.0f) mfHurtAlpha -= afTimeStep;
		else					mfHurtAlpha = 0.0f;
	}
	else
	{
		if (mfHurtAlpha < 1.0f) mfHurtAlpha += afTimeStep * 3.0f;
		else					mfHurtAlpha = 1.0f;
	}

	//////////////////////////////
	// Update pant count
	iCharacterBody *pCharBody =mpPlayer->GetCharacterBody();
	float fSpeed = pCharBody->GetVelocity(afTimeStep).Length();
	if(fSpeed < 0.05f)
	{
		if(mfPantCount > 0)
		{
			mfPantCount -= afTimeStep;
		}
	}
	else
	{
		mfPantCount += afTimeStep;

		float fMax = mfMaxPantCount * mfAlpha;
		if(mfPantCount > fMax) mfPantCount = fMax;
	}


	//////////////////////////////
	// Update panting
	if(mfPantCount > 0 && fSpeed < 0.05f)
	{
		mfPantPosAddVel += mfPantPosAddDir * afTimeStep;
		mfPantPosAddVel = cMath::Clamp(mfPantPosAddVel, -1.0f, 1.0f);

		mfPantPosAdd += afTimeStep * mfPantPosAddVel * mfPantSpeed;
		if(mfPantPosAddDir > 0)
		{
			if(mfPantPosAdd > mfPantSize)
			{
				mfPantPosAddDir = -mfPantPosAddDir;
				gpBase->mpHelpFuncs->PlayGuiSoundData("hurt_pant",eSoundEntryType_Gui, cMath::Min(mfAlpha+0.3f, 1.0f) );
			}
		}
		else
		{
			if(mfPantPosAdd < -mfPantSize*0.5f){
				mfPantPosAddDir = -mfPantPosAddDir;
			}
		}
	}
	else if(mfPantPosAdd != 0)
	{
		float fDir = mfPantPosAdd > 0 ? -1.0f : 1.0f;
		mfPantPosAddVel += fDir * afTimeStep;

		mfPantPosAddDir = 1;

		float fMax = cMath::Abs(mfPantPosAdd / mfPantSize);
		mfPantPosAddVel = cMath::Clamp(mfPantPosAddVel, -fMax, fMax);

		mfPantPosAdd += afTimeStep * mfPantPosAddVel * mfPantSpeed;

		if( (fDir > 0 && mfPantPosAdd >0) || (fDir < 0 && mfPantPosAdd <0) )
		{
			mfPantPosAdd =0;
		}
	}

	mpPlayer->SetHeadPosAdd(eLuxHeadPosAdd_Hurt, cVector3f(0,mfPantPosAdd,0));

	/* New hurt shader
	 */
	cLuxPostEffect_Hurt* pHurtEffect = gpBase->mpPostEffectHandler->GetHurt();

	pHurtEffect->SetIntensity(mfAlpha);
	pHurtEffect->SetActive(mfAlpha > 0.001f);

}

//-----------------------------------------------------------------------

void cLuxPlayerHurt::OnDraw(float afFrameTime)
{
	if (mfAlpha <= 0)
		return;

	if (mpHurtGfx == NULL)
		return;

	cVector3f vPos = gpBase->mvHudVirtualStartPos +cVector3f(0, 0, -1);

	float fAlpha = mHurtOscill.val * mfHurtAlpha;

	cColor color = mHurtFinalColor;
	color.r *= fAlpha;
	color.g *= fAlpha;
	color.b *= fAlpha;
	color.a *= fAlpha;

	gpBase->mpGameHudSet->DrawGfx(mpHurtGfx, vPos, gpBase->mvHudVirtualSize, color);
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// PLAYER FLASHBACK
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

cLuxPlayerFlashback::cLuxPlayerFlashback (cLuxPlayer *apPlayer) : iLuxPlayerHelper(apPlayer, "LuxPlayerFlashback")
{
	mfRadialBlurSize = gpBase->mpGameCfg->GetFloat("Player_General","FlashbackRadialBlurSize", 0.12f);
	mfRadialBlurStartDist = gpBase->mpGameCfg->GetFloat("Player_General","FlashbackRadialBlurStartDist", 0.4f);
	mfWorldSoundVolume = gpBase->mpGameCfg->GetFloat("Player_General","FlashbackWorldSoundVolume", 0.4f);
	mfMoveSpeedMul = gpBase->mpGameCfg->GetFloat("Player_General","FlashbackMoveSpeedMul", 1.0f);
	mfRunSpeedMul = gpBase->mpGameCfg->GetFloat("Player_General","FlashbackRunSpeedMul", 1.0f);

	mFlashColor = gpBase->mpGameCfg->GetColor("Player_General", "FlashbackFlashColor", cColor(1.0f, 1.0f, 0.88f, 0.1f));

	Reset();

}
cLuxPlayerFlashback::~cLuxPlayerFlashback ()
{
}

//-----------------------------------------------------------------------

void cLuxPlayerFlashback::Reset()
{
	mfFlashDelay = 0.0f;
	mfFlashbackStartCount = 0.0f;
	mfQueuedStartDelay = 0.0f;
	mfFlashbackSafeTime = 0.0f;

	mbActive = false;
	mlstFlashbackQueue.clear();
}

//-----------------------------------------------------------------------

void cLuxPlayerFlashback::Start(const tString& asFlashbackFile, const tString& asCallback)
{
	if (gpBase->mpDebugHandler->GetDisableFlashBacks())
		return;

	if (mbActive || !mlstFlashbackQueue.empty() ||
		(GetPlayerInPotentialDanger() && gpBase->GetDifficulty()==eLuxDifficultyLevel_Hard))
	{
		QueueFlashback(asFlashbackFile, asCallback);
		return;
	}

	Begin(asFlashbackFile, asCallback);
}

//-----------------------------------------------------------------------


void cLuxPlayerFlashback::Begin(const tString &asFlashbackFile, const tString &asCallback)
{
	if(gpBase->mpDebugHandler->GetDisableFlashBacks()) return;

	ProgLog(eLuxProgressLogLevel_Medium, "Starting flashback "+ asFlashbackFile);
	
	if(mbActive)
	{
		QueueFlashback(asFlashbackFile, asCallback);
		return;
	}

	gpBase->mpPlayer->GiveSanityBoost(eLuxPlayerSanityBoost_Flashback);
	gpBase->mpMapHandler->GetCurrentMap()->BroadcastEnemyMessage(eLuxEnemyMessage_Reset, false,0,0);
	gpBase->mpHelpFuncs->PlayGuiSoundData("flashback_flash", eSoundEntryType_Gui);

	mfFlashDelay = 1.0f;
	
	cLuxMap *pMap = gpBase->mpMapHandler->GetCurrentMap();
	pMap->AddCompletionAmount(gpBase->mpCompletionCountHandler->mlFlashbackCompletionValue, 2.5f);

	mfFlashbackStartCount = 1.5f;
	msFlashbackFile = asFlashbackFile;
	msCallback = asCallback;

	//World sounds
	gpBase->mpEngine->GetSound()->GetSoundHandler()->FadeGlobalVolume(mfWorldSoundVolume, (1-mfWorldSoundVolume) / 1.5f,eSoundEntryType_World,eLuxGlobalVolumeType_Flashback,false);

	mbActive = true;
}

//-----------------------------------------------------------------------

void cLuxPlayerFlashback::QueueFlashback(const tString& asFlashbackFile, const tString& asCallback)
{
	mlstFlashbackQueue.push_back(cLuxFlashbackData(asFlashbackFile, asCallback));
}

//-----------------------------------------------------------------------

void cLuxPlayerFlashback::Skip()
{
	if (mbActive == false)
		return;
	
	mfFlashDelay = 0.0f;
	mfFlashbackStartCount = 0.0f;
	
	gpBase->mpEffectHandler->GetPlayVoice()->StopVoices();
}

//-----------------------------------------------------------------------

void cLuxPlayerFlashback::Update(float afTimeStep)
{
	if(mbActive==false)
	{
		////////////////////////////////
		// Update spacing between flashbacks
		if (mfQueuedStartDelay > 0.0f)
		{
			mfQueuedStartDelay -= afTimeStep;

			if (mfQueuedStartDelay < 0.0f)
				mfQueuedStartDelay = 0.0f;
		}

		////////////////////////////////
		// Nothing queued
		if (mlstFlashbackQueue.empty())
		{
			mfFlashbackSafeTime = 0.0f;
			return;
		}

		////////////////////////////////
		// Hard behavior
		if (gpBase->GetDifficulty()==eLuxDifficultyLevel_Hard)
		{
			if (GetPlayerInPotentialDanger())
			{
				mfFlashbackSafeTime = 0.0f;
				return;
			}

			mfFlashbackSafeTime += afTimeStep;

			if (mfFlashbackSafeTime < 4.0f)
			{
				return;
			}
		}

		if (mfQueuedStartDelay > 0.0f)
		{
			return;
		}

		cLuxFlashbackData data = mlstFlashbackQueue.front();
		mlstFlashbackQueue.pop_front();

		mfFlashbackSafeTime = 0.0f;
		mfQueuedStartDelay = 0.0f;

		Begin(data.msFile, data.msCallback);

		return;
	}

	////////////////////////////////
	// Start Flash effect (showed after small delay)
	if(mfFlashDelay > 0)
	{
		mfFlashDelay -= afTimeStep;
		if(mfFlashDelay < 0)
		{
			cLuxEffect_Flash* pFlash = gpBase->mpEffectHandler->GetFlash();

			pFlash->DrawVignette(true);
			pFlash->SetColor(mFlashColor);
			pFlash->Start(1.0f, 0.0f, 4.0f);

			gpBase->mpPlayer->SetEventMoveSpeedMul(mfMoveSpeedMul);
			gpBase->mpPlayer->SetEventRunSpeedMul(mfRunSpeedMul);

		}
	}

    ////////////////////////////////
	// Start voices and effects
	if(mfFlashbackStartCount>0)
	{
		mfFlashbackStartCount -= afTimeStep;

		if(mfFlashbackStartCount <= 0)
		{
			//////////////
			//Sepia
			gpBase->mpEffectHandler->GetSepiaColor()->FadeTo(1, 1.0f / 3.5f);

			//////////////
			//Radial blur
			gpBase->mpEffectHandler->GetRadialBlur()->SetBlurStartDist(mfRadialBlurStartDist);
			gpBase->mpEffectHandler->GetRadialBlur()->FadeTo(mfRadialBlurSize, mfRadialBlurSize / 3.5f);
			
			//////////////
			//Play voices
			LoadAndPlayFlashbackFile(msFlashbackFile);
		}
	}
	////////////////////////////////
	// Update effects and check if over
	else
	{
		/////////////////////////////////////
		//Are the voices done playing? (note that effects might still be playing, but flash ends when voceis are done!)
		if(gpBase->mpEffectHandler->GetPlayVoice()->VoiceDonePlaying())
		{
			float fFadeTime = 4.0f;
			
			//////////////
			// Flash at end
			cLuxEffect_Flash* pFlash = gpBase->mpEffectHandler->GetFlash();
			pFlash->DrawVignette(true);
			pFlash->SetColor(mFlashColor);
			pFlash->Start(1.0f, 0.1f, fFadeTime * 0.75f);
			
			//////////////
			// Post effects
			gpBase->mpEffectHandler->GetSepiaColor()->FadeTo(0, 1.0f / fFadeTime);
			gpBase->mpEffectHandler->GetRadialBlur()->FadeTo(0, mfRadialBlurSize / fFadeTime);

			//////////////
			// World sounds
			gpBase->mpEngine->GetSound()->GetSoundHandler()->FadeGlobalVolume(1, 1 / fFadeTime,eSoundEntryType_World,eLuxGlobalVolumeType_Flashback,true);
			
			//////////////
			// Movement
			gpBase->mpPlayer->SetEventMoveSpeedMul(1.0f);
			gpBase->mpPlayer->SetEventRunSpeedMul(1.0f);

			//////////////
			// Queue and delay
			mbActive = false;
			
			mfQueuedStartDelay = mlstFlashbackQueue.empty() ? 0.0f : 6.0f;
			mfFlashbackSafeTime = 0.0f;

			//////////////
			// Callback
			cLuxMap *pMap = gpBase->mpMapHandler->GetCurrentMap();
			if (msCallback != "")
			{
				pMap->RunScript(msCallback + "()");
			}
		}
	}
}

//-----------------------------------------------------------------------

void cLuxPlayerFlashback::OnDraw(float afFrameTime)
{
}

//-----------------------------------------------------------------------

bool cLuxPlayerFlashback::LoadFlashbackFileData(const tString& asFlashbackFile, tLuxFlashbackEntryVec& avEntries)
{
	avEntries.clear();

	tString sFile = cString::SetFileExt(asFlashbackFile, "flash");

	cResources* pResources = gpBase->mpEngine->GetResources();

	iXmlDocument* pXmlDoc = pResources->LoadXmlDocument(sFile);
	if (pXmlDoc == NULL)
	{
		Error("Could not load flashback file: '%s'\n", sFile.c_str());
		return false;
	}

	cXmlElement* pVoicesElem = pXmlDoc->GetFirstElement("Voices");
	if (pVoicesElem == NULL)
	{
		Error("Could not find voice element in flashback file '%s'\n", sFile.c_str());
		pResources->DestroyXmlDocument(pXmlDoc);
		return false;
	}

	cXmlNodeListIterator it = pVoicesElem->GetChildIterator();
	while (it.HasNext())
	{
		cXmlElement* pChildElem = it.Next()->ToElement();
		if (pChildElem == NULL)
			continue;

		avEntries.push_back(cLuxFlashbackEntry(	pChildElem->GetAttributeString("VoiceSound", ""),
												pChildElem->GetAttributeString("EffectSound", ""),
												pChildElem->GetAttributeString("TextCat", ""),
												pChildElem->GetAttributeString("TextEntry", "") ));
	}

	pResources->DestroyXmlDocument(pXmlDoc);
	return true;
}

//-----------------------------------------------------------------------

void cLuxPlayerFlashback::PreloadFlashbackFile(const tString& asFlashbackFile)
{
	const tLuxFlashbackEntryVec* pEntries = GetFlashbackFileData(asFlashbackFile);

	if (pEntries == NULL) return;

	cSoundManager* pSoundManager = gpBase->mpEngine->GetResources()->GetSoundManager();

	for (size_t i = 0; i < pEntries->size(); ++i)
	{
		const cLuxFlashbackEntry& entry = (*pEntries)[i];

		if (!entry.msVoiceFile.empty())
			pSoundManager->PreloadStream(entry.msVoiceFile);

		if (!entry.msEffectFile.empty())
			pSoundManager->PreloadStream(entry.msEffectFile);
	}
}

void cLuxPlayerFlashback::ClearPreloadedFlashbackData()
{
	m_mapFlashbackEntries.clear();
}

//-----------------------------------------------------------------------

void cLuxPlayerFlashback::LoadAndPlayFlashbackFile(const tString& asFlashbackFile)
{
	const tLuxFlashbackEntryVec* pEntries = GetFlashbackFileData(asFlashbackFile);

	if (pEntries == NULL) return;

	for (size_t i = 0; i < pEntries->size(); ++i)
	{
		const cLuxFlashbackEntry& entry = (*pEntries)[i];

		gpBase->mpEffectHandler->GetPlayVoice()->AddVoice(	entry.msVoiceFile,
															entry.msEffectFile,
															entry.msTextCat,
															entry.msTextEntry,
															false, 0, 0, 0);
	}
}

//-----------------------------------------------------------------------

bool cLuxPlayerFlashback::GetPlayerInPotentialDanger()
{
	cLuxMap* pMap = gpBase->mpMapHandler->GetCurrentMap();
	if (pMap == NULL) return false;

	for (iLuxEnemy* pEnemy : pMap->GetEnemyList())
	{
		if (pEnemy == NULL) continue;
		if (!pEnemy->IsActive()) continue;
		//if (pEnemy->GetDisableTriggers()) continue;
		//if (!pEnemy->GetPlayerInRange()) continue;

		if (pEnemy->GetIsSeenByPlayer() || pEnemy->CanSeePlayer() || 
			pEnemy->GetPlayerDetected() || pEnemy->GetAgitation() > 0.75f || 
			cMath::Vector3DistSqr(mpPlayer->GetCharacterBody()->GetFeetPosition(), pEnemy->GetCharacterBody()->GetFeetPosition()) < pEnemy->GetSightRange()*pEnemy->GetSightRange())
			return true;

		switch (pEnemy->GetCurrentEnemyState())
		{
		case eLuxEnemyState_Search:				case eLuxEnemyState_Alert:
		case eLuxEnemyState_Hunt:				case eLuxEnemyState_HuntWander:
		case eLuxEnemyState_AttackMeleeLong:	case eLuxEnemyState_AttackMeleeShort:
		case eLuxEnemyState_Reposition:			//case eLuxEnemyState_Retreat:
		return true;
		default: break;
		}
	}
	return false;
}

const tLuxFlashbackEntryVec* cLuxPlayerFlashback::GetFlashbackFileData(const tString& asFlashbackFile)
{
	tString sFile = cString::SetFileExt(asFlashbackFile, "flash");

	tLuxFlashbackEntryMap::iterator it = m_mapFlashbackEntries.find(sFile);

	if (it != m_mapFlashbackEntries.end())
	{
		//Log("Using cached flashback data '%s'\n", sFile.c_str());
		return &it->second;
	}

	tLuxFlashbackEntryVec vEntries;

	if (LoadFlashbackFileData(sFile, vEntries) == false) return NULL;

	//Log("Cached flashback data '%s' (%d entries)\n", sFile.c_str(), (int)vEntries.size());

	m_mapFlashbackEntries.insert(tLuxFlashbackEntryMap::value_type(sFile, vEntries));

	it = m_mapFlashbackEntries.find(sFile);

	return &it->second;
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// PLAYER HEAD MOVE
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

cLuxPlayerLookAt::cLuxPlayerLookAt(cLuxPlayer *apPlayer) : iLuxPlayerHelper(apPlayer, "LuxPlayerLookAt")
{
	Reset();	
}

//-----------------------------------------------------------------------


cLuxPlayerLookAt::~cLuxPlayerLookAt()
{
}

//-----------------------------------------------------------------------

void cLuxPlayerLookAt::Update(float afTimeStep)
{
	if(mbDisabled)		return;
	if(mbActive==false) return;

	cCamera *pCam = mpPlayer->GetCamera();
	cVector3f vGoalAngle = cMath::GetAngleFromPoints3D(pCam->GetPosition(),mvTargetPos);

	///////////////////////////
	//Get distance to goal
	cVector3f vDist; 
	vDist.x = cMath::GetAngleDistanceRad(pCam->GetPitch(),vGoalAngle.x);
	vDist.y = cMath::GetAngleDistanceRad(pCam->GetYaw(),vGoalAngle.y);

	///////////////////////////
	//Get the Speed
	cVector3f vWantedSpeed;
	vWantedSpeed.x = cMath::Min(vDist.x * mfSpeedMul, mfMaxSpeed);
	vWantedSpeed.y = cMath::Min(vDist.y * mfSpeedMul, mfMaxSpeed);

	cVector3f vSpeedDiff = vWantedSpeed - mvCurrentSpeed;
	mvCurrentSpeed += vSpeedDiff*afTimeStep*10;

	//Add Pitch
	pCam->AddPitch(mvCurrentSpeed.x * afTimeStep);

	//Add yaw
	pCam->AddYaw(mvCurrentSpeed.y * afTimeStep);
	mpPlayer->GetCharacterBody()->SetYaw(pCam->GetYaw()); 

	float fTotalDist = vDist.x*vDist.x + vDist.y*vDist.y;
	if(fTotalDist < 0.01f && msAtTargetCallback != "")
	{
		gpBase->mpMapHandler->GetCurrentMap()->RunScript(msAtTargetCallback+"()");
	}
}

//-----------------------------------------------------------------------

void cLuxPlayerLookAt::Reset()
{
	mbDisabled = false;
	mbActive = false;
	mfMaxSpeed = 9999.0f;
	mfSpeedMul = 1.0f;
	mvTargetPos = cVector3f(0,1,0);
	mvCurrentSpeed =0;

	msAtTargetCallback = "";

	mlPriority = -1;

	mfDestFovMul = 1.0f;
	mfFov = 1.0f;
	mfFovSpeed = 1.0f;
	mfFovMaxSpeed = 1.0f;
}

//-----------------------------------------------------------------------

void cLuxPlayerLookAt::SetTarget(const cVector3f &avTargetPos, float afSpeedMul, float afMaxSpeed, const tString& asAtTargetCallback, int alPriority)
{
	if (mbActive && alPriority < mlPriority) return;

	mvTargetPos = avTargetPos;
	mfSpeedMul = afSpeedMul;
	mfMaxSpeed = afMaxSpeed;

	msAtTargetCallback = asAtTargetCallback;

	mlPriority = alPriority;

}

//-----------------------------------------------------------------------

void cLuxPlayerLookAt::SetActive(bool abX)
{
	mbActive = abX;
	if(mbActive==false)
	{
		mvCurrentSpeed =0;
		mlPriority = -1;
	}
}

//-----------------------------------------------------------------------


//////////////////////////////////////////////////////////////////////////
// PLAYER SANITY
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

cLuxPlayerSanity::cLuxPlayerSanity(cLuxPlayer *apPlayer) : iLuxPlayerHelper(apPlayer, "LuxPlayerSanity")
{
	mfHitZoomInSpeed = gpBase->mpGameCfg->GetFloat("Player_Sanity","HitZoomInSpeed",0);
	mfHitZoomOutSpeed = gpBase->mpGameCfg->GetFloat("Player_Sanity","HitZoomOutSpeed",0);
	mfHitZoomInFOVMul = gpBase->mpGameCfg->GetFloat("Player_Sanity","HitZoomInFOVMul",0);
	mfHitZoomInAspectMul = gpBase->mpGameCfg->GetFloat("Player_Sanity","HitZoomInAspectMul",0);

	mfSanityRegainSpeed = gpBase->mpGameCfg->GetFloat("Player_Sanity","SanityRegainSpeed",0);
	mfSanityRegainLimit = gpBase->mpGameCfg->GetFloat("Player_Sanity","SanityRegainLimit",0);

	mfSanityVeryLowLimit = gpBase->mpGameCfg->GetFloat("Player_Sanity","SanityVeryLowLimit",0);
	mfSanityEffectsStart = gpBase->mpGameCfg->GetFloat("Player_Sanity","SanityEffectsStart",0);

	mfSanityWaveAlphaMul = gpBase->mpGameCfg->GetFloat("Player_Sanity","SanityWaveAlphaMul",0);
	mfSanityWaveSpeedMul = gpBase->mpGameCfg->GetFloat("Player_Sanity","SanityWaveSpeedMul",0);

	mfSanityLowLimit = gpBase->mpGameCfg->GetFloat("Player_Sanity","SanityLowLimit",0);
	mfSanityLowLimitMaxTime = gpBase->mpGameCfg->GetFloat("Player_Sanity","SanityLowLimitMaxTime",0);
	mfSanityLowNewSanityAmount = gpBase->mpGameCfg->GetFloat("Player_Sanity","SanityLowNewSanityAmount",0);

	mfCheckNearEnemyInterval = gpBase->mpGameCfg->GetFloat("Player_Sanity","CheckNearEnemyInterval",0);
	mfNearEnemyDecrease = gpBase->mpGameCfg->GetFloat("Player_Sanity","NearEnemyDecrease",0);
	mfNearCritterDecrease = gpBase->mpGameCfg->GetFloat("Player_Sanity","NearCritterDecrease",0);

	mvSanityAdd[eLuxPlayerSanityBoost_DiaryPickup] = gpBase->mpGameCfg->GetFloat("Player_Sanity", "SanityAddDiaryPickup", 0);
	mvSanityAdd[eLuxPlayerSanityBoost_NotePickup] = gpBase->mpGameCfg->GetFloat("Player_Sanity", "SanityAddNotePickup", 0);
	mvSanityAdd[eLuxPlayerSanityBoost_EnemyDistraction] = gpBase->mpGameCfg->GetFloat("Player_Sanity", "SanityAddEnemyDistraction", 0);
	mvSanityAdd[eLuxPlayerSanityBoost_EnemyEvasion] = gpBase->mpGameCfg->GetFloat("Player_Sanity", "SanityAddEnemyEvasion", 0);
	mvSanityAdd[eLuxPlayerSanityBoost_EnemyFlinch] = gpBase->mpGameCfg->GetFloat("Player_Sanity", "SanityAddEnemyFlinch", 0);
	mvSanityAdd[eLuxPlayerSanityBoost_Flashback] = gpBase->mpGameCfg->GetFloat("Player_Sanity", "SanityAddFlashback", 0);
	mvSanityAdd[eLuxPlayerSanityBoost_Healed] = gpBase->mpGameCfg->GetFloat("Player_Sanity", "SanityAddHealed", 0);
	mvSanityAdd[eLuxPlayerSanityBoost_ItemPickup] = gpBase->mpGameCfg->GetFloat("Player_Sanity", "SanityAddItemPickup", 0);
	mvSanityAdd[eLuxPlayerSanityBoost_ItemUse] = gpBase->mpGameCfg->GetFloat("Player_Sanity", "SanityAddItemUse", 0);
	mvSanityAdd[eLuxPlayerSanityBoost_LanternRefill] = gpBase->mpGameCfg->GetFloat("Player_Sanity", "SanityAddLanternRefill", 0);
	mvSanityAdd[eLuxPlayerSanityBoost_MemoryStone] = gpBase->mpGameCfg->GetFloat("Player_Sanity", "SanityAddMemoryStone", 0);
	mvSanityAdd[eLuxPlayerSanityBoost_TinderboxUse] = gpBase->mpGameCfg->GetFloat("Player_Sanity", "SanityAddTinderboxUse", 0);
	mvSanityAdd[eLuxPlayerSanityBoost_QuestAdd] = gpBase->mpGameCfg->GetFloat("Player_Sanity", "SanityAddQuestAdd", 0);
	mvSanityAdd[eLuxPlayerSanityBoost_QuestComplete] = gpBase->mpGameCfg->GetFloat("Player_Sanity", "SanityAddQuestComplete", 0);
	mfSanityAddEffectThreshold = gpBase->mpGameCfg->GetFloat("Player_Sanity", "SanityAddEffectThreshold", 0);

	Reset();
}

//-----------------------------------------------------------------------

cLuxPlayerSanity::~cLuxPlayerSanity()
{

}

//-----------------------------------------------------------------------

void cLuxPlayerSanity::Reset()
{
	mfHitAlpha =0;
	mbHitActive = false;
	mfSanityLostCount =0;
	mfPantCount =1;
	mfCheckEnemySeenCount =0;

	mfT=0;
	mfInsaneWaveAlpha =0;

	mfSanityDrainCount =0;
	mfSanityDrainVolume =0;
	mfSanityHeartbeatCount =0;

	mfSeenEnemyCount =0;
	mbEnemyIsSeen = false;

	mbSanityEffectUpdated = false;

	mfAtLowSanityCount =0;

	mfShowHintTimer =0;

	mbBroadcastedZero = false;
}

//-----------------------------------------------------------------------

void cLuxPlayerSanity::StartHit()
{
	mbHitActive = true;

	gpBase->mpHelpFuncs->PlayGuiSoundData("sanity_damage", eSoundEntryType_Gui);
}

//-----------------------------------------------------------------------

void cLuxPlayerSanity::SetSanityLost()
{
	mfSanityLostCount = 1.0f;
}

//-----------------------------------------------------------------------

void cLuxPlayerSanity::Update(float afTimeStep)
{
	mfT += afTimeStep;

	mbHitIsUpdated = false;
	mbSanityLostIsUpdated = false;
	//////////////////////
	// Check if player is at low sanity level and update a timer
	if(mpPlayer->GetSanity() < mfSanityLowLimit)
	{
		mfAtLowSanityCount+=afTimeStep;
		if(mfAtLowSanityCount > mfSanityLowLimitMaxTime)
		{
			mfAtLowSanityCount =0;
			mpPlayer->SetSanity(mfSanityLowNewSanityAmount);
		}
	}
	else if(mfAtLowSanityCount >0)
	{
		mfAtLowSanityCount -= afTimeStep;
		if(mfAtLowSanityCount <0) mfAtLowSanityCount =0;
	}

	//////////////////////
	// Broadcast
	if (mpPlayer->GetSanity() <= kEpsilonf &&
		!mbBroadcastedZero &&
		gpBase->GetDifficulty() == eLuxDifficultyLevel_Hard)
	{
		cLuxMap* pMap = gpBase->mpMapHandler->GetCurrentMap();
		if (pMap)
		{
			cVector3f vPlayerPos = mpPlayer->GetCharacterBody()->GetFeetPosition();
			pMap->BroadcastEnemyMessage(eLuxEnemyMessage_PlayerSanityZero, false, 0, 0, 0, false, vPlayerPos);

			mbBroadcastedZero = true;
		}
	}
		
	//////////////////////
	// Update complex stuff
	UpdateCheckEnemySeen(afTimeStep);
	UpdateEnemySeenEffect(afTimeStep);
	UpdateHit(afTimeStep);
	UpdateInsaneEffects(afTimeStep);
}

//-----------------------------------------------------------------------

void cLuxPlayerSanity::OnDraw(float afFrameTime)
{
	
}

//-----------------------------------------------------------------------

void cLuxPlayerSanity::UpdateInsanityVisuals(float afTimeStep)
{
	if(mpPlayer->GetSanity() > mfSanityEffectsStart && mfSanityDrainVolume <=0 && mfInsaneWaveAlpha <=0)
	{
		gpBase->mpPostEffectHandler->GetInsanity()->SetActive(false);
		return;
	}

	gpBase->mpPostEffectHandler->GetInsanity()->SetActive(true);

	float fSanity = mpPlayer->GetSanity();
	float fGoalAlpha = 1 - fSanity / mfSanityEffectsStart;
	if(fGoalAlpha < 0) fGoalAlpha =0;

	////////////////////////////////
	//Update wave alpha
	if(fGoalAlpha < mfInsaneWaveAlpha)
	{
		mfInsaneWaveAlpha -= afTimeStep;
		if(mfInsaneWaveAlpha < fGoalAlpha) mfInsaneWaveAlpha = fGoalAlpha;
	}
	else
	{
		mfInsaneWaveAlpha += afTimeStep;
		if(mfInsaneWaveAlpha > fGoalAlpha) mfInsaneWaveAlpha = fGoalAlpha;
	}

	////////////////////////////////
	//Set up effects
	//Log("Zoom: %f Wave: %f\n", mfSanityDrainVolume, mfInsaneWaveAlpha);
	
	float fZoomMul = (sin(mfT*2)+1)*0.5f*0.4f + 0.6f; 

	gpBase->mpPostEffectHandler->GetInsanity()->SetWaveAlpha(mfInsaneWaveAlpha * mfSanityWaveAlphaMul);//mfInsaneWaveAlpha);
	gpBase->mpPostEffectHandler->GetInsanity()->SetWaveSpeed(mfInsaneWaveAlpha * mfSanityWaveSpeedMul);//*mfInsaneWaveAlpha);
	gpBase->mpPostEffectHandler->GetInsanity()->SetZoomAlpha(mfSanityDrainVolume * fZoomMul);
}

//-----------------------------------------------------------------------

void cLuxPlayerSanity::UpdateInsaneEffects(float afTimeStep)
{
	if(mbHitIsUpdated) return;

	if(mbSanityEffectUpdated)
	{
		gpBase->mpEffectHandler->GetImageTrail()->FadeTo(0, 1);
		mpPlayer->FadeAspectMulTo(1, 1);
		mpPlayer->FadeFOVMulTo(1, 1);

		mbSanityEffectUpdated = false;
	}

	////////////////////////////////
	// Insanity visual effect
	UpdateInsanityVisuals(afTimeStep);

	if(mpPlayer->IsDead()) return;
	////////////////////////////////
	// Player is loosing sanity!
	UpdateLosingSanity(afTimeStep);

	////////////////////////////////
	// Show that sanity is low
	UpdateLowSanity(afTimeStep);

	////////////////////////////////
	// Regain some sanity
	float fSanity = mpPlayer->GetSanity();
	if(fSanity < mfSanityRegainLimit)
	{
		fSanity += afTimeStep * mfSanityRegainSpeed;
		mpPlayer->SetSanity(fSanity);
	}

}

//-----------------------------------------------------------------------

void cLuxPlayerSanity::UpdateCheckEnemySeen(float afTimeStep)
{
	/////////////////////////////////////
	// Check if it is time for a check!
	if(mfCheckEnemySeenCount >0)
	{
		mfCheckEnemySeenCount-=afTimeStep;
		return;
	}
	mfCheckEnemySeenCount = mfCheckNearEnemyInterval;

	/////////////////////////////////////
	// Init vars
	cLuxMap *pMap = gpBase->mpMapHandler->GetCurrentMap();
	float fMaxRange = 35.0f;
	float fMaxRangeSqrt = fMaxRange * fMaxRange;

	cCamera *pCam = mpPlayer->GetCamera();
	cVector3f vPlayerHeadPos = pCam->GetPosition();

	cVector3f vRight = pCam->GetRight();
	cVector3f vUp = pCam->GetUp();
	
	/////////////////////////////////////
	// Iterate critters
	float fMinCritterDistSqrt = 3.0f * 3.0f;
	bool bNearCritter = false;
	cLuxEntityIterator entIt = pMap->GetEntityIterator();
	while(entIt.HasNext())
	{
		iLuxEntity *pEntity = entIt.Next();
		if(pEntity->IsActive()==false)continue;
		if(pEntity->GetEntityType() != eLuxEntityType_Prop) continue;

		iLuxProp *pProp = static_cast<iLuxProp*>(pEntity);
		if(pProp->GetPropType() != eLuxPropType_Critter) continue;

		iLuxProp_CritterBase *pCritter = static_cast<iLuxProp_CritterBase*>(pProp);
		
		if(pCritter->CausesSanityDecrease()==false) continue;
		
		float fDistSqrt = cMath::Vector3DistSqr(pProp->GetBody(0)->GetLocalPosition(), vPlayerHeadPos); 
		if(fDistSqrt > fMinCritterDistSqrt) continue;

		bNearCritter = true;
		break;
	}

	if(bNearCritter)
	{
		mpPlayer->LowerSanity(mfNearCritterDecrease, true);
	}
	
	/////////////////////////////////////
	// Iterate enemies
	bool bSeenEnemySanityDec = false;

	cLuxEnemyIterator it = pMap->GetEnemyIterator();
    while(it.HasNext())
	{
		iLuxEnemy *pEnemy = it.Next();

		pEnemy->SetIsSeenByPlayer(false);
		pEnemy->SetIsVisibleByPlayer(false);

		//////////////////////////////
		//Check so enemy is active
		if (pEnemy->IsActive() == false)
		{
			continue;
		}

		iCharacterBody *pCharBody = pEnemy->GetCharacterBody();

		//////////////////////////////
		//Check so enemy is in FOV
		if (pCam->GetFrustum()->CollideBoundingVolume(pCharBody->GetCurrentBody()->GetBoundingVolume()) == eCollision_Outside)
		{
			continue;
		}

		//////////////////////////////
		//Cast rays
		cVector3f vHalfSize = pCharBody->GetSize() * 0.5f;
		cVector3f vPosAdd[5] = {
			cVector3f(0),
			vRight * vHalfSize.x,
			vRight * vHalfSize.x * -1,
			vUp * vHalfSize.y * 0.8f,
			vUp * vHalfSize.y * -0.8f,
		};

		bool bRayVisible = false;
		int lVisibleRayCount = 0;
		for (int i = 0; i < 5; ++i)
		{
			if (gpBase->mpMapHelper->CheckLineOfSight(vPlayerHeadPos, pCharBody->GetPosition() + vPosAdd[i], false))
			{
				++lVisibleRayCount;

				if (lVisibleRayCount >= 2)
				{
					bRayVisible = true;
					break;
				}
			}

			const int lRemainingRays = 5 - (i + 1);

			if (lVisibleRayCount + lRemainingRays < 2)
			{
				break;
			}
		}

		if (bRayVisible == false)
		{
			continue;
		}

		pEnemy->SetIsVisibleByPlayer(true);

		//////////////////////////////
		//Check so enemy is in range
		if (cMath::Vector3DistSqr(pCharBody->GetPosition(), vPlayerHeadPos) > fMaxRangeSqrt)
		{
			continue;
		}

		//////////////////////////////
		//Check so enemy is not in darkness
		if (pEnemy->GetCurrentLightLevel() < 0.1f)
		{
			const float fEnemyDist = cMath::Vector3Dist(pCharBody->GetPosition(), vPlayerHeadPos);

			if (pEnemy->GetDarknessGlowAmount(fEnemyDist) < 0.1f)
			{
				cWorld* pWorld = pMap->GetWorld();

				if (!pWorld->GetFogActive() || fEnemyDist < pWorld->GetFogStart() || fEnemyDist > pWorld->GetFogEnd())
				{
					continue;
				}
			}
		}

		if (pEnemy->CausesSanityDecrease())
		{
			bSeenEnemySanityDec = true;
		}

		pEnemy->SetIsSeenByPlayer(true);
	}

	/////////////////////////////////////
	// If seen, lower sanity and increase seen count
	if(bSeenEnemySanityDec)
	{
      	mpPlayer->LowerSanity(mfNearEnemyDecrease, true);
		mbEnemyIsSeen = true;
	}
	else
	{
		if(mbEnemyIsSeen)
		{
			mbEnemyIsSeen = false;
			gpBase->mpEffectHandler->GetRadialBlur()->FadeTo(0, 1.0f / 0.5f);
		}
	}
	
}

//-----------------------------------------------------------------------


void cLuxPlayerSanity::UpdateHit(float afTimeStep)
{
	if(mpPlayer->IsDead()) return;
	if(mfHitAlpha<=0 && mbHitActive==false) return;

	mbHitIsUpdated = true;
	
	if(mbHitActive)
	{
		mfHitAlpha += afTimeStep * mfHitZoomInSpeed;
		if(mfHitAlpha >= 1)
		{
			mfHitAlpha =1;
			mbHitActive = false;
		}
	}
	else
	{
		mfHitAlpha -= afTimeStep * mfHitZoomOutSpeed;
		if(mfHitAlpha < 0) mfHitAlpha =0;
	}

	gpBase->mpEffectHandler->GetImageTrail()->FadeTo(mfHitAlpha * 0.9f, 100);
	mpPlayer->FadeAspectMulTo(1 - mfHitAlpha * mfHitZoomInAspectMul, 100);
	mpPlayer->FadeFOVMulTo(1 - mfHitAlpha * mfHitZoomInFOVMul, 100);

	mbSanityEffectUpdated = true;
}

//-----------------------------------------------------------------------

void cLuxPlayerSanity::UpdateEnemySeenEffect(float afTimeStep)
{
	if(mbEnemyIsSeen)
	{
		if(mfSeenEnemyCount <1)
		{
			mfSeenEnemyCount += afTimeStep * 0.3f;
			if(mfSeenEnemyCount>1)
			{
				mfSeenEnemyCount =1;
				gpBase->mpHintHandler->Add("EnemySeen", kTranslate("Hints", "EnemySeen"), 0);
			}
		}
		
		float fPulse = 0.5f + (sin(mfT*2.5f)*0.5f + 0.5f)*0.5f;
		
		gpBase->mpEffectHandler->GetRadialBlur()->SetBlurStartDist(0.2f);
		gpBase->mpEffectHandler->GetRadialBlur()->FadeTo(0.12f * mfSeenEnemyCount*fPulse, 1.0f / 0.33f);
	}
	else
	{
		if(mfSeenEnemyCount > 0)
		{
			mfSeenEnemyCount -= afTimeStep * 0.15f;
			if(mfSeenEnemyCount<0)mfSeenEnemyCount =0;
		}
	}
}

//-----------------------------------------------------------------------

void cLuxPlayerSanity::UpdateLosingSanity(float afTimeStep)
{
	if(mfSanityLostCount <= 0)
	{
		mfSanityDrainCount = 0;
		mfSanityHeartbeatCount =0;
		mfSanityDrainVolume -= afTimeStep*0.5f;
		if(mfSanityDrainVolume < 0) mfSanityDrainVolume =0;
		
		return;
	}
	
	float fSanity = mpPlayer->GetSanity();
	float fNormalizedSanity = fSanity / 100.0f;

	mbSanityLostIsUpdated = true;
	mfSanityLostCount -= afTimeStep;

	mfSanityDrainVolume += afTimeStep * 0.1f;
	if(mfSanityDrainVolume > 1) mfSanityDrainVolume =1;

	float mfSpeedMul = 1 + (1 - fNormalizedSanity) * 2.0f;
	
	mfSanityHeartbeatCount += afTimeStep * mfSpeedMul * 0.1f;
	if(mfSanityHeartbeatCount >= 1)
	{
		mfSanityHeartbeatCount =0;
		
		float fVol = (1.0f - fNormalizedSanity*0.5f) * mfSanityDrainVolume;

		if(mpPlayer->IsDead()==false)
			gpBase->mpHelpFuncs->PlayGuiSoundData("sanity_heartbeat", eSoundEntryType_Gui, fVol);
	}
	
	mfSanityDrainCount += afTimeStep * mfSpeedMul * 0.33f;
	if(mfSanityDrainCount >= 1)
	{
		mfSanityDrainCount =0;
		tString sSoundFile="";
		if(fSanity > 75)
			sSoundFile = "sanity_drain_low";
		else if(fSanity > 50)
			sSoundFile = "sanity_drain_med"; 
		else
			sSoundFile = "sanity_drain_high";
		
		if(mpPlayer->IsDead()==false)
			gpBase->mpHelpFuncs->PlayGuiSoundData(sSoundFile, eSoundEntryType_Gui, mfSanityDrainVolume);
	}
}

//-----------------------------------------------------------------------

void cLuxPlayerSanity::UpdateLowSanity(float afTimeStep)
{
	if(mpPlayer->GetSanity() > mfSanityVeryLowLimit) return;
	
	if(mfShowHintTimer<=0)
	{
		mfShowHintTimer = 3.0f;
        gpBase->mpHintHandler->Add("SanityLow", kTranslate("Hints", "SanityLow"), 0);
	}
	else
	{
		mfShowHintTimer -= afTimeStep;
	}


	if(mbSanityLostIsUpdated==false)
	{
		gpBase->mpEffectHandler->GetImageTrail()->FadeTo(1.6f, 3);
		mbSanityEffectUpdated = true;
	}

	if(mfPantCount < 0)
	{
		mfPantCount = cMath::RandRectf(0.5f, 5.0f);

		//Play pant sound
		if (mpPlayer->IsDead() == false)
			gpBase->mpHelpFuncs->PlayGuiSoundData("sanity_pant", eSoundEntryType_Gui);
	}
	else
	{
		mfPantCount -= afTimeStep;
	}
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// PLAYER LANTERN
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

void cLuxLanternActivationBuffer::Reset()
{
	mbPending = false;
	mfTimeLeft = 0.0f;

	mbActive = false;
	mbUseEffects = false;
	mbCheckForOilAndItems = true;
	mbCheckIfAllowed = true;
}

//-----------------------------------------------------------------------

void cLuxLanternActivationBuffer::Queue(bool abActive, bool abUseEffects, bool abCheckForOilAndItems, bool abCheckIfAllowed)
{
	mbActive = abActive;
	mbUseEffects = abUseEffects;
	mbCheckForOilAndItems = abCheckForOilAndItems;
	mbCheckIfAllowed = abCheckIfAllowed;

	mfTimeLeft = 0.25f;
	mbPending = true;
}

//-----------------------------------------------------------------------

bool cLuxLanternActivationBuffer::Update(float afTimeStep)
{
	if (!mbPending)
		return false;

	mfTimeLeft -= afTimeStep;

	if (mfTimeLeft > 0.0f)
		return false;

	mfTimeLeft = 0.0f;
	mbPending = false;

	return true;
}

//-----------------------------------------------------------------------
//-----------------------------------------------------------------------
//-----------------------------------------------------------------------

cLuxPlayerLantern::cLuxPlayerLantern(cLuxPlayer *apPlayer) : iLuxPlayerHelper(apPlayer, "LuxPlayerLantern")
{
	msHandObjectName = gpBase->mpGameCfg->GetString("Player_Lantern", "HandObjectName", "lantern");

	mDefaultColor = gpBase->mpGameCfg->GetColor("Player_Lantern","Color",cColor(0));
	mfRadius = gpBase->mpGameCfg->GetFloat("Player_Lantern","Radius",0);
	msGobo = gpBase->mpGameCfg->GetString("Player_Lantern","Gobo","");
	mvLocalOffset = gpBase->mpGameCfg->GetVector3f("Player_Lantern","LocalOffset",0);
	//mbCastShadows = gpBase->mpGameCfg->GetBool("Player_Lantern","CastShadows",false);
	mfLowerOilSpeed = gpBase->mpGameCfg->GetFloat("Player_Lantern","LowerOilSpeed",0);

	msOutOfOilSound = gpBase->mpGameCfg->GetString("Player_Lantern","OutOfOilSound","");
	msDisabledSound = gpBase->mpGameCfg->GetString("Player_Lantern","DisabledSound","");
	msTurnOnSound = gpBase->mpGameCfg->GetString("Player_Lantern","TurnOnSound","");
	msTurnOffSound = gpBase->mpGameCfg->GetString("Player_Lantern","TurnOffSound","");

	mfOilPenalty = gpBase->mpGameCfg->GetFloat("DifficultyLevel_Hard", "Player_Lantern_OilPenalty", 0.0f);
	msHandsFlickSound = gpBase->mpGameCfg->GetString("DifficultyLevel_Hard", "Player_Lantern_FlickSound", "");
	mfRunningBrightnessMul = gpBase->mpGameCfg->GetFloat("DifficultyLevel_Hard", "Player_Lantern_RunningBrightnessMul", 0.0f);
	mbLowOilDimBrightness = gpBase->mpGameCfg->GetBool("DifficultyLevel_Hard", "Player_Lantern_LowOilDimBrightness", true);

	mbCastShadows = gpBase->mpConfigHandler->mbPlayerLightSourceCastShadows;
	mbCastShadowsSync = false;

	mfDrawActionRollAmount	= gpBase->mpGameCfg->GetFloat("Player_Lantern","DrawActionRollAmount", 0.3f);
	mfDrawActionRollSpeed	= gpBase->mpGameCfg->GetFloat("Player_Lantern","DrawActionRollSpeed",  40.0f);

	Reset();
}

cLuxPlayerLantern::~cLuxPlayerLantern()
{

}

//-----------------------------------------------------------------------

void cLuxPlayerLantern::OnStart()
{

}
void cLuxPlayerLantern::Reset()
{
	mpHandObject = NULL;
	mfLanternLightBrigthnessMul = 1.0f;

	mBuffer.Reset();
	mbBuffered = false;	

	mbBuffered = false;
	mbDisabled = false;
	mbActive = false;
	mfAlpha =0;
}

//-----------------------------------------------------------------------


void cLuxPlayerLantern::Update(float afTimeStep)
{
	////////////////////////////
	// Buffer
	if (mBuffer.Update(afTimeStep))
	{
		mbBuffered = true;
		SetActive(mBuffer.mbActive, mBuffer.mbUseEffects, mBuffer.mbCheckForOilAndItems, mBuffer.mbCheckIfAllowed);
		mbBuffered = false;
	}

	if(mbActive ==false && mfAlpha <=0)
	{
		return;
	}
	
	////////////////////////////
	// Lower oil
	if (mbActive)
	{
		float fOil = mpPlayer->GetLampOil();
		const float fPrevOil = fOil;

		if (!gpBase->mpEffectHandler->GetEmotionFlash()->IsActive() &&
			!gpBase->mpPlayer->GetHelperFlashback()->IsActive())
		{
			fOil -= mfLowerOilSpeed * afTimeStep;
		}
		
		//No oil
		if (fOil <= 0)
		{
			fOil = 0;
			mpPlayer->SetLampOil(fOil);

			if (fPrevOil > 0)
				gpBase->mpHelpFuncs->PlayGuiSoundData(msOutOfOilSound, eSoundEntryType_Gui);
			
			mBuffer.Reset();
			mbBuffered = true;
			SetActive(false, false);
			mbBuffered = false;
		}
		else
		{
			mpPlayer->SetLampOil(fOil);
		}

		///////////////////////////////////////////
		// Hard specific
		if (gpBase->GetDifficulty() == eLuxDifficultyLevel_Hard && mpHandObject)
		{ 
			float fBrightnessMul = 1.0f;
			
			// Dimmer when low on oil
			if(mbLowOilDimBrightness)
			{
				float fX		= 1.0f - fOil / 100.0f; 
				fBrightnessMul  = cMath::Max(1.0f - (fX*fX*fX*fX*fX), 1.0f/3.0f);
			}

			// Dimmer when running
			if(mpPlayer->GetCurrentMoveState() == eLuxMoveState_Normal)
			{
				cLuxMoveState_Normal* pMoveNormal = static_cast<cLuxMoveState_Normal*>(mpPlayer->GetCurrentMoveStateData());
				if (pMoveNormal->IsRunning() && mpPlayer->GetAvgSpeed() > pMoveNormal->GetMaxFwMoveSpeed() * 0.9f)
				{
					fBrightnessMul *= mfRunningBrightnessMul;
				}
			}
			
			SetLightBrightnessMul(fBrightnessMul, -1);
			mfLanternLightBrigthnessMul = fBrightnessMul;
		}
	}
	
	//Synchronize helper and ho
	if(!mbCastShadowsSync)
	{
		if (cLuxHandObject_LightSource*  pLightSource = static_cast<cLuxHandObject_LightSource*>(mpHandObject))
		{
			pLightSource->SetCastShadows(mbCastShadows);
			mbCastShadowsSync = true;
		}
	}
}

//-----------------------------------------------------------------------
void cLuxPlayerLantern::OnMapEnter(cLuxMap *apMap)
{
	
}

void cLuxPlayerLantern::OnMapLeave(cLuxMap *apMap)
{

}

//-----------------------------------------------------------------------

void cLuxPlayerLantern::CreateWorldEntities(cLuxMap *apMap)
{
	cWorld *pWorld = apMap->GetWorld();

	cCamera *pCam = mpPlayer->GetCamera();

	if(mbActive)
	{
		mbActive=false;
		SetActive(true, false);
	}
}

void cLuxPlayerLantern::DestroyWorldEntities(cLuxMap *apMap)
{
}

//-----------------------------------------------------------------------

void cLuxPlayerLantern::SetActive(bool abX, bool abUseEffects, bool abCheckForOilAndItems, bool abCheckIfAllowed)
{
	if(mbActive == abX) return;
	
	/////////////////
	// Check so anim over
	if (mBuffer.mbPending) return;

	if (!mbBuffered)
	{
		if ((mpPlayer->GetHands()->GetCurrentAnimation() == "Lantern_Holster" ||
			mpPlayer->GetHands()->GetCurrentAnimation() == "Lantern_Draw") &&
			!mpPlayer->GetHands()->AnimOver())
		{
			mBuffer.Queue(abX, abUseEffects, abCheckForOilAndItems, abCheckIfAllowed);
			return;
		}
	}
	else
	{
		mbBuffered = false;
	}

	/////////////////
	// Check so allowed
	if(abCheckIfAllowed && mpPlayer->GetCurrentStateData()->AllowLantern()==false)
	{
		return;
	}

	/////////////////
	// Check so player has the lantern item
    if(abCheckForOilAndItems && gpBase->mpInventory->HasItemOfType(eLuxItemType_Lantern)==false)
	{
		gpBase->mpHintHandler->Add("LanternNoItem", kTranslate("Hints", "LanternNoItem"), 0);
		return;
	}

	/////////////////
	// Check if disabled
	if(abX && mbDisabled)
	{
		return;
	}
	
	/////////////////
	// Check if there is enough oil
    if(abCheckForOilAndItems && abX && mpPlayer->GetLampOil() <=0)
	{
		if(abUseEffects)
		{
			gpBase->mpHintHandler->Add("LanternNoOil", kTranslate("Hints", "LanternNoOil"), 0);
			gpBase->mpHelpFuncs->PlayGuiSoundData(msOutOfOilSound, eSoundEntryType_Gui);
		}
		return;
	}

	/////////////////
	// Turn on / off
	mbActive = abX;

	if(mbActive)
	{
		if (abUseEffects)
		{
			mpPlayer->AddActionRoll(mfDrawActionRollAmount, mfDrawActionRollSpeed);
			gpBase->mpHelpFuncs->PlayGuiSoundData(msTurnOnSound, eSoundEntryType_Gui);
		}
	}
	else
	{
		if (abUseEffects)
		{
			mpPlayer->AddActionRoll(mfDrawActionRollAmount, mfDrawActionRollSpeed);
			gpBase->mpHelpFuncs->PlayGuiSoundData(msTurnOffSound, eSoundEntryType_Gui);
		}
	}

	/////////////////
	// Hand
	if(mbActive)
	{
		mpPlayer->GetHands()->SetActiveHandObject(msHandObjectName);
		mpHandObject = mpPlayer->GetHands()->GetCurrentHandObject();
		mbCastShadowsSync = false;

		// Check if visible to enemy
		if(cLuxHandObject_LightSource* pLightSource = static_cast<cLuxHandObject_LightSource*>(mpHandObject))
		{
			const float fFadeTime = pLightSource->GetFadeInTime();
			cLuxMap* pMap = gpBase->mpMapHandler->GetCurrentMap();
			const cVector3f vLightPos = mpPlayer->GetCharacterBody()->GetPosition();
			pMap->BroadcastEnemyMessage(eLuxEnemyMessage_PlayerLight, true, vLightPos, 20.0f, 0.0f, false, vLightPos, fFadeTime, eLuxEnemyPlayerLightPhase_Start);
		}

		// Hard oil penalty
		if(gpBase->GetDifficulty() == eLuxDifficultyLevel_Hard && gpBase->mpPlayer->GetLampOil() > mfOilPenalty * 2.0f)
		{
			float mfOil = gpBase->mpPlayer->GetLampOil();
			gpBase->mpPlayer->SetLampOil(mfOil - mfOilPenalty);

			/*float fVisual = 1.5f + (2.0f - GetLanternLightBrigthnessMul() * 2);
			SetLightBrightnessMul(fVisual, 3.5f);*/
		}
	}
	else
	{
		mpPlayer->GetHands()->SetActiveHandObject("");
		mpHandObject = NULL;
		mbCastShadowsSync = false;
	}

	/////////////////
	// Callback
	cLuxMap *pMap = gpBase->mpMapHandler->GetCurrentMap();
	if(pMap->GetLanternLitCallback()!="")
	{
		pMap->RunScript(pMap->GetLanternLitCallback()+"(" + (mbActive ? "true" : "false") + ")" );
	}
}

//-----------------------------------------------------------------------

void cLuxPlayerLantern::ForceSetActive(bool abActive)
{
	mBuffer.Reset();

	mbBuffered = true;

	SetActive(abActive, true);

	mbBuffered = false;
}

//-----------------------------------------------------------------------

void cLuxPlayerLantern::SetDisabled(bool abX)
{
	mbDisabled = abX;

	if(mbDisabled)
		SetActive(false, true);
}

//-----------------------------------------------------------------------

void cLuxPlayerLantern::SetCastShadows(bool abX)
{
	mbCastShadows = abX;
	mbCastShadowsSync = false;
}

//-----------------------------------------------------------------------

void cLuxPlayerLantern::SetLightBrightnessMul(float afX, float afTime, bool abPlaySound)
{
	if (!mpHandObject || mbDisabled || !mbActive) return;
	
	if (abPlaySound)
	{
		gpBase->mpHelpFuncs->PlayGuiSoundData(msHandsFlickSound, eSoundEntryType_Gui);
	}

	cLuxHandObject_LightSource* pLightSource = static_cast<cLuxHandObject_LightSource*>(mpHandObject);

	if(pLightSource)
	{
		if (afTime < 0)
		{
			pLightSource->SetLightBrightnessMul(afX);
		}
		else
		{
			pLightSource->SetLightBrightnessMulTemp(afX, afTime);
		}
	}
}

const float cLuxPlayerLantern::GetLanternLightBrigthnessTempMul()
{
	if (!mpHandObject) return 1.0f;

	cLuxHandObject_LightSource* pLightSource = static_cast<cLuxHandObject_LightSource*>(mpHandObject);
	return pLightSource ? pLightSource->GetLightBrightnessMulTemp() : 1.0f;

}

//-----------------------------------------------------------------------


//////////////////////////////////////////////////////////////////////////
// PLAYER DEATH
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

cLuxPlayerDeath::cLuxPlayerDeath(cLuxPlayer *apPlayer) : iLuxPlayerHelper(apPlayer, "PlayerDeath")
{
	cGui *pGui = gpBase->mpEngine->GetGui();

	mpWhiteModGfx = pGui->CreateGfxFilledRect(cColor(1,1),eGuiMaterial_Modulative);
	
	mfHeightAddGoal = gpBase->mpGameCfg->GetFloat("Player_General","Death_HeightAdd",0);
	mfHeightAddGoalCrouch = gpBase->mpGameCfg->GetFloat("Player_General","Death_HeightAddCrouch",0);
	mfFadeOutTime = gpBase->mpGameCfg->GetFloat("Player_General","Death_FadeTime",3);
	
	if(mpPlayer->UsePermaDeath()) mfFadeOutTime *= 0.5f;

	mfMaxSanityGain = gpBase->mpGameCfg->GetFloat("Player_General","Death_MaxSanityGain",0);
	mfMaxHealthGain = gpBase->mpGameCfg->GetFloat("Player_General","Death_MaxHealthGain",0);
	mfMaxOilGain = gpBase->mpGameCfg->GetFloat("Player_General","Death_MaxOilGain",0);

	mfMinSanityGain = gpBase->mpGameCfg->GetFloat("Player_General","Death_MinSanityGain",0);
	mfMinHealthGain = gpBase->mpGameCfg->GetFloat("Player_General","Death_MinHealthGain",0);
	mfMinOilGain = gpBase->mpGameCfg->GetFloat("Player_General","Death_MinOilGain",0);

	mfHeightAddSpeed = gpBase->mpGameCfg->GetFloat("Player_General","Death_HeightAddSpeed",0);
	mfRollSpeed = gpBase->mpGameCfg->GetFloat("Player_General","Death_RollSpeed",0);

	if(mpPlayer->UsePermaDeath()) mfHeightAddSpeed *= 1.2f;
	if(mpPlayer->UsePermaDeath()) mfRollSpeed *= 1.2f;

	msStartSound = gpBase->mpGameCfg->GetString("Player_General","Death_StartSound", "");
	msAwakenSound = gpBase->mpGameCfg->GetString("Player_General","Death_AwakenSound", "");
	
	msDeathSoundHard = gpBase->mpGameCfg->GetString("Player_General", "Death_HardSound", "");
	mfDeathTimeHard = gpBase->mpGameCfg->GetFloat("Player_General", "Death_HardTime", 5.0f);

	mpFont = NULL;
	mvFontSize = 0;

	mFlashOscill.SetUp(0,1,0,0.5f,0.5f);

	mbToMainMenu = false;

	mfTextX				= gpBase->mpMenuCfg->GetFloat("DeathScreen", "TextX", 400);
	mfTextY				= gpBase->mpMenuCfg->GetFloat("DeathScreen", "TextY", 300);
	mfTextZoomStartMul	= gpBase->mpMenuCfg->GetFloat("DeathScreen", "TextZoomStartMul", 0);
	mfTextWrapMaxX = gpBase->mpMenuCfg->GetFloat("DeathScreen", "TextWrapMaxX", 550);
}

cLuxPlayerDeath::~cLuxPlayerDeath()
{
}

//-----------------------------------------------------------------------

void cLuxPlayerDeath::LoadFonts()
{
	tString sFont = gpBase->mpMenuCfg->GetString("DeathScreen", "DefaultFont", "game_default.fnt");
	mpFont = LoadFont(sFont);

	if (mpFont == NULL)
		mpFont = LoadFont("game_default.fnt");

	cVector2f vFontSize = gpBase->mpMenuCfg->GetVector2f("DeathScreen", "DefaultFontSize", 32);
	mvFontSize = vFontSize;
}

//-----------------------------------------------------------------------

void cLuxPlayerDeath::LoadUserConfig()
{
	mbShowHint = gpBase->mpUserConfig->GetBool("Game", "ShowDeathHints", true);
}

void cLuxPlayerDeath::SaveUserConfig()
{
	gpBase->mpUserConfig->SetBool("Game", "ShowDeathHints", mbShowHint);
}

//-----------------------------------------------------------------------

void cLuxPlayerDeath::Reset()
{
	mfHeightAdd =0;
	mfRoll =0;
	mfTextAlpha1 =0;
	mfTextAlpha2 =0;
	mfWhiteCount =0;

	mpVoiceEntry = NULL;

	mbSkipStartSound = false;

	msCurrentHintText = _W("");

	msHintCat = "";
	msHintEntry = "";

	mfFadeAlpha =0;
	mfTextOnScreenCount =0;

	mlState =0;

	mfT =0;

	mbActive = false;
}

//-----------------------------------------------------------------------

void cLuxPlayerDeath::Start(eLuxPlayerDeathType aType)
{
	if(mbActive) return;

	mbActive = true;
	mType = aType;

	//////////////////////////////////
	// Hard
	if (mType != eLuxPlayerDeathType_OutOfBounds && !mpPlayer->UsePermaDeath() && gpBase->GetDifficulty() == eLuxDifficultyLevel_Hard)
	{
		gpBase->mpSaveHandler->HandleHardModeDeath();
	}

	//////////////////////////////////
	//Progress log
	gpBase->mpProgressLogHandler->AddLog(eLuxProgressLogLevel_High, "Player died!");

	//////////////////////////////////
	//Set some player stuff
	gpBase->mpInputHandler->ChangeState(eLuxInputState_Game);

	mpPlayer->ChangeState(eLuxPlayerState_Normal);
	mpPlayer->ChangeMoveState(eLuxMoveState_Normal);
	mpPlayer->GetHelperLantern()->SetActive(false,false, false);
	mpPlayer->SetCurrentHandObjectDrawn(false);
	mpPlayer->GetInsanityCollapse()->Stop();

	//////////////////////////////////
	//Text
	msCurrentHintText = msHintCat != "" ? kTranslate(msHintCat, msHintEntry) : kTranslate("Hints", "DefaultDeath");

	//////////////////////////////////
	//Sound
	for(int i=0; i<=gpBase->mpMusicHandler->GetMaxPrio(); ++i)
	{
		gpBase->mpMusicHandler->Stop(0.2f,i);
	}

	if(mbSkipStartSound == false)
		gpBase->mpHelpFuncs->PlayGuiSoundData(msStartSound, eSoundEntryType_World, true);

	mbSkipStartSound = false;
	
	if (gpBase->GetDifficulty() != eLuxDifficultyLevel_Hard)
	{
		cSoundHandler *pSoundHandler = gpBase->mpEngine->GetSound()->GetSoundHandler();
		pSoundHandler->FadeGlobalVolume(0, 0.15f,eSoundEntryType_World,eLuxGlobalVolumeType_Death,false);
		pSoundHandler->FadeGlobalSpeed(0.5f, 0.125f,eSoundEntryType_World,eLuxGlobalVolumeType_Death,false);
	}
	
	///////////////////////////
	// Broadcast to all enemies
	gpBase->mpMapHandler->GetCurrentMap()->BroadcastEnemyMessage(eLuxEnemyMessage_PlayerDead, false,0,0);

	///////////////////////////
	// Reset variables
	mfHeightAdd =0;
	mfRoll =0;

	mfMinHeightAdd = mfHeightAddGoal;

	if(mpPlayer->GetCurrentMoveState() == eLuxMoveState_Normal)
	{
		cLuxMoveState_Normal *pNormalMove = static_cast<cLuxMoveState_Normal*>(mpPlayer->GetCurrentMoveStateData());
		if(pNormalMove->IsCrouching()) mfMinHeightAdd = mfHeightAddGoalCrouch;
	}

	mlState =0;

	mfFadeAlpha =0;
	mfWhiteCount =0;
}

//-----------------------------------------------------------------------

void cLuxPlayerDeath::Update(float afTimeStep)
{
	if(mbActive==false) return;

	mfT += afTimeStep;
	mFlashOscill.Update(afTimeStep);

	//////////////////////
	// Height add
	if(mlState == 0 || mlState==1)
	{
		if (mlState == 0 && gpBase->GetDifficulty() == eLuxDifficultyLevel_Hard)
			gpBase->mpHelpFuncs->PlayGuiSoundData(msDeathSoundHard, eSoundEntryType_Gui, true);

		if(mfHeightAdd > mfMinHeightAdd)
		{
			mfHeightAdd-= mfHeightAddSpeed*afTimeStep;
			if(mfHeightAdd < mfMinHeightAdd)
			{
				mfHeightAdd = mfMinHeightAdd;
			}
			mpPlayer->SetHeadPosAdd(eLuxHeadPosAdd_Death, cVector3f(0,mfHeightAdd,0));
			mlState = 1;
		}

		//////////////////////
		// Roll
		mfRoll += cMath::ToRad(mfRollSpeed)*afTimeStep;
		if(mfRoll > cMath::ToRad(65.0f)) mfRoll = cMath::ToRad(65.0f);

		mpPlayer->FadeRollTo(mfRoll, 10,10);
	}
	//////////////////////
	// Fade Out
	if(mlState==1)
	{
		mfFadeAlpha += afTimeStep * (1.0f/ mfFadeOutTime);
		if(mfFadeAlpha > 1)
		{
			mfFadeAlpha = 1;

			if (mType != eLuxPlayerDeathType_OutOfBounds && (mpPlayer->UsePermaDeath() || gpBase->GetDifficulty() == eLuxDifficultyLevel_Hard))
			{
				mlState = 4;
				mfT = 0.0f;

				if(mpPlayer->UsePermaDeath())
				{
					cLuxSoundExtraData extraData;
					if(gpBase->mpHelpFuncs->PlayGuiSoundData(mpPlayer->GetCurrentPermaDeathSound(), eSoundEntryType_Gui, true, 1, eSoundEntityType_Main, true, &extraData))
					{
						mpVoiceEntry = extraData.mpSoundEntry;

						if (mpVoiceEntry)
						{
							mpVoiceEntry->SetVoice(true);
							mlVoiceEntryId = mpVoiceEntry->GetId();
						}
					}
				}
				else if (gpBase->GetDifficulty() == eLuxDifficultyLevel_Hard)
				{
					cSoundHandler* pSoundHandler = gpBase->mpEngine->GetSound()->GetSoundHandler();
					pSoundHandler->FadeGlobalSpeed(0.75f, 1.0f/mfDeathTimeHard, eSoundEntryType_World, eLuxGlobalVolumeType_Death, false);
					pSoundHandler->FadeGlobalVolume(0.0f, 1.0f/mfDeathTimeHard, eSoundEntryType_World, eLuxGlobalVolumeType_Death, false);
				}
			}
		}

		if(mfFadeAlpha > 0.75f)
		{
			if(!mpPlayer->UsePermaDeath() || gpBase->GetDifficulty() != eLuxDifficultyLevel_Hard)
			{
				mfTextAlpha1 += (1 - mfTextAlpha1) * 0.5f * afTimeStep;
				if(mfTextAlpha1 > 1) mfTextAlpha1 = 1;
			}
		}
        
		if(mfTextAlpha1>1) mfTextAlpha1 = 1;

		if (mlState == 1 && mfTextAlpha1 > 0.9f && mfFadeAlpha == 1)
		{
			mfTextOnScreenCount += afTimeStep;
			if(mfTextOnScreenCount > 5.5f || mbShowHint==false)
			{
				mlState = 2;

				ResetGame();
				gpBase->mpEffectHandler->GetFlash()->Start(0.7f, 1.2f, 2.5f);
				gpBase->mpHelpFuncs->PlayGuiSoundData(msAwakenSound, eSoundEntryType_Gui, true);
			}
		}
	}
	//////////////////////
	// Fade to white
	if(mlState == 2)
	{
		mfWhiteCount += afTimeStep;
		if(mfWhiteCount >= 0.5f)
		{
			mlState = 3;			
		}
	}
	//////////////////////
	// Fade In
	if(mlState == 3)
	{
		mfTextAlpha1 -= afTimeStep*0.85f;
		mfFadeAlpha -= afTimeStep*0.75f;
		if(mfFadeAlpha < 0)
		{
			mfFadeAlpha = 0;
						
			mbActive = false;

			//Save the current cat and entry.
			tString sTempCat = msHintCat;
			tString sTempEntry = msHintEntry;

			Reset();

			msHintCat = sTempCat;
			msHintEntry = sTempEntry;
		}
	}
	//////////////////////
	// Play voice
	if(mlState == 4)
	{
		if(mpPlayer->UsePermaDeath())
		{
			cSoundHandler *pSoundHandler = gpBase->mpEngine->GetSound()->GetSoundHandler();
			if(mpVoiceEntry==NULL || pSoundHandler->IsValid(mpVoiceEntry, mlVoiceEntryId)==false)
			{
				gpBase->mpEngine->Exit();
			}
		}
		else if(gpBase->GetDifficulty() == eLuxDifficultyLevel_Hard)
		{
			if (mfT >= mfDeathTimeHard)
			{
				mlState = 5;
			}
		}
	}
	else if (mlState == 5 && gpBase->GetDifficulty() == eLuxDifficultyLevel_Hard)
	{
			mbToMainMenu = true;
	}
}

void cLuxPlayerDeath::PostUpdate(float afTimeStep)
{
	///////////////////////////
	// Wants to go to main menu, 
	// cant be in update since the playerclass will go bananas
	if (mbToMainMenu == false) return;
	
	//////////////////////////
	// Set MainMenu container
	gpBase->SetContainer("MainMenu");
	gpBase->mpLoadScreenHandler->DrawMenuScreen();

	//Reset game
	gpBase->mpEngine->GetUpdater()->BroadcastMessageToAll(eUpdateableMessage_Reset);
	gpBase->SetCustomStory(NULL);

	//Start up menu again
	gpBase->mpMainMenu->OnLeaveContainer("");
	gpBase->mpMainMenu->OnEnterContainer("");

	mbToMainMenu = false;
}

//-----------------------------------------------------------------------

void cLuxPlayerDeath::OnDraw(float afFrameTime)
{
	if(mbActive==false) return;

	gpBase->mpGameHudSet->DrawGfx(mpWhiteModGfx, gpBase->mvHudVirtualStartPos + cVector3f(0, 0, 3), gpBase->mvHudVirtualSize, cColor(1 - mfFadeAlpha, 1));

	if(mbShowHint==false) return;
	if (gpBase->GetDifficulty() == eLuxDifficultyLevel_Hard) return;

	float fSizeMulExtra = (1 - mfTextAlpha1) * mfTextZoomStartMul;
	float fMul = 1.0f + fSizeMulExtra;

	tWStringVec vRows;
	mpFont->GetWordWrapRows(mfTextWrapMaxX, mvFontSize.y, mvFontSize, msCurrentHintText, &vRows);

	float fY = mfTextY;
	for (size_t row = 0; row < vRows.size(); ++row)
	{
		tWString& sStr = vRows[row];
		float fSize = mpFont->GetLength(mvFontSize * fMul, sStr.c_str());
		float fX = mfTextX - (fSize / 2.0f);

		for (size_t i = 0; i < sStr.length(); ++i)
		{
			float fTAdd = 0.3f * (float)i;
			float fYAdd = sin(mfT * 0.5f + fTAdd) * 5.0f + cos(mfT * 0.97f - fTAdd * 2.73f) * 3.5f;

			tWString sChar = cString::SubW(sStr, (int)i, 1);
			cVector3f vPos = cVector3f(fX, fY + fYAdd - mvFontSize.y * 0.5f * fMul, 6);
			cVector2f vSize = cVector2f(mvFontSize.x, mvFontSize.y + fabs(fYAdd) * 1.5f) * fMul;

			gpBase->mpGameHudSet->DrawFont(sChar, mpFont, vPos, vSize, cColor(1, mfTextAlpha1), eFontAlign_Left);
			
			float fBlurAlpha = 0;
			if (mfTextAlpha1 < 0.5f)	fBlurAlpha = mfTextAlpha1 / 0.5f;
			else					fBlurAlpha = 1 - (mfTextAlpha1 - 0.5f) / 0.5f;

			gpBase->mpGameHudSet->DrawFont(sChar, mpFont, vPos + cVector3f(vSize.x * 0.05f, vSize.y * 0.05f, -1), vSize * 1.1f, cColor(1, fBlurAlpha * 0.3f), eFontAlign_Right);
			gpBase->mpGameHudSet->DrawFont(sChar, mpFont, vPos + cVector3f(vSize.x * 0.15f, vSize.y * 0.15f, -2), vSize * 1.3f, cColor(1, fBlurAlpha * 0.2f), eFontAlign_Right);

			fX += mpFont->GetLength(mvFontSize * fMul, sChar.c_str());
		}

		fY += mvFontSize.y * 1.35f;
	}
}

//-----------------------------------------------------------------------

void cLuxPlayerDeath::OnPressButton()
{
	if(mbActive==false || mfFadeAlpha < 1) return;

	mfTextOnScreenCount = 100;
}

//-----------------------------------------------------------------------

void cLuxPlayerDeath::SetHint(const tString& asCat, const tString& asEntry)
{
	msHintCat = asCat;
	msHintEntry = asEntry;
}

void cLuxPlayerDeath::ResetGame()
{
	/////////////////////////////////////
	// Player
	mpPlayer->SetRoll(0);
	mpPlayer->GetCamera()->SetRoll(0);
	mpPlayer->GetCamera()->SetPitch(0);
	mpPlayer->SetHeadPosAdd(eLuxHeadPosAdd_Death, cVector3f(0,0,0));
	mpPlayer->SetCurrentHandObjectDrawn(true);
	mpPlayer->GetCharacterBody()->SetForceVelocity(0);
	mpPlayer->GetCharacterBody()->SetMoveSpeed(eCharDir_Forward,0);
	mpPlayer->GetCharacterBody()->SetMoveSpeed(eCharDir_Right,0);
	
	mpPlayer->SetHealth(50.0f);
	if(mpPlayer->GetSanity()<40.0f) mpPlayer->SetSanity(40.0f);

	//////////////////////////////////
	//Sound
	cSoundHandler *pSoundHandler = gpBase->mpEngine->GetSound()->GetSoundHandler();
	pSoundHandler->FadeGlobalVolume(1, 1,eSoundEntryType_World,eLuxGlobalVolumeType_Death,false);
	pSoundHandler->FadeGlobalSpeed(1, 0.5,eSoundEntryType_World,eLuxGlobalVolumeType_Death,false);

	//////////////////////////////////
	//Check point
	gpBase->mpMapHandler->GetCurrentMap()->LoadCheckPoint();	
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// PLAYER LEAN
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

cLuxPlayerLean::cLuxPlayerLean(cLuxPlayer *apPlayer) : iLuxPlayerHelper(apPlayer, "PlayerLean")
{
	mbEnabled = true;
	
	mfMaxMovement = 0.5f;
	mfMaxRotation = cMath::ToRad(15);

	mpHeadShape = NULL;

	Reset();
}

cLuxPlayerLean::~cLuxPlayerLean()
{

}

//-----------------------------------------------------------------------

void cLuxPlayerLean::Reset()
{
	mbEnabled = true;
	
	mfDir = 0;
	mfDirAdd = 0;
	mfMaxTime = 0.8f;
	mfMovement = 0;
	mfRotation =0;

	mfMoveSpeed = 0;

	mbPressed = false;

	mpHeadShape = NULL;
}

//-----------------------------------------------------------------------

void cLuxPlayerLean::CreateWorldEntities(cLuxMap *apMap)
{
	iPhysicsWorld *pPhysicsWorld = apMap->GetPhysicsWorld();

	float fRadius = mpPlayer->GetCharacterBody()->GetSize().x/2 * 0.68f;
	float fHeight = 0.05f * 2;
	if(fHeight < 0)fHeight = fHeight * -1;
	cMatrixf mtxOffset = cMath::MatrixRotateZ(kPi2f);
	mpHeadShape = pPhysicsWorld->CreateCylinderShape(fRadius,fHeight,&mtxOffset);
}

void cLuxPlayerLean::DestroyWorldEntities(cLuxMap *apMap)
{
	iPhysicsWorld *pPhysicsWorld = apMap->GetPhysicsWorld();

	if(mpHeadShape) pPhysicsWorld->DestroyShape(mpHeadShape);
	mpHeadShape = NULL;
}


//-----------------------------------------------------------------------

void cLuxPlayerLean::Update(float afTimeStep)
{
	if (mpPlayer->IsDead()) return;

	if (!mbEnabled) return;

	////////////////////////////////
	//If pressed move in direction
	if (mbPressed)
	{
		float fDir = mfDir + mfDirAdd;

		mbPressed = false;

		float fGoalPos = mfMaxMovement * fDir;
		float fGoalRot = mfMaxRotation * -fDir;

		//////////
		//Position
		mfMovement = fGoalPos;

		//////////
		//Rotation
		mfRotation = fGoalRot;


		////////////////////
		//Check collision
		cCamera* pCam = mpPlayer->GetCamera();
		cLuxMap* pMap = gpBase->mpMapHandler->GetCurrentMap();
		iPhysicsWorld* pPhysicsWorld = pMap->GetPhysicsWorld();

		iCharacterBody* pCharBody = mpPlayer->GetCharacterBody();

		cVector3f vHeadAdd = mpPlayer->GetCameraPosAdd() + mpPlayer->GetHeadPosAddSum() - mpPlayer->GetHeadPosAdd(eLuxHeadPosAdd_Lean);

		cVector3f vForward = pCam->GetForward();
		vForward.y = 0;
		vForward.Normalize();

		cVector3f vRight = pCam->GetRight();
		vRight.y = 0;
		vRight.Normalize();

		cVector3f vStartPos = pCharBody->GetFeetPosition();
		vStartPos.y += pCharBody->GetSize().y + vHeadAdd.y;
		vStartPos += vRight * vHeadAdd.x;
		vStartPos += vForward * vHeadAdd.z;

		cVector3f vPos = vStartPos + vRight * mfMovement;

		int lCount = 0;
		while (pPhysicsWorld->CheckShapeWorldCollision(NULL, mpHeadShape, cMath::MatrixTranslate(vPos), NULL, false, true, NULL, false))
		{
			// Reduce movement and rotation slightly to avoid collision
			const float fDecrement = 0.1f;
			if (mfMovement > 0) mfMovement = cMath::Max(0.0f, mfMovement - fDecrement);
			else				mfMovement = cMath::Min(0.0f, mfMovement + fDecrement);

			float fMovementFrac = (mfMaxMovement != 0) ? mfMovement / mfMaxMovement : 0;

			mfRotation = mfMaxRotation * -fMovementFrac;

			vPos = vStartPos + vRight * mfMovement;

			if (mfMovement == 0)
				break;
		}

		mpPlayer->FadeLeanRollTo(mfRotation, 2.8f, 6.5f);
		mpPlayer->MoveHeadPosAdd(eLuxHeadPosAdd_Lean, cVector3f(mfMovement, -cMath::Abs(mfMovement * .22f), 0), 2.8f, 1);
	}
	////////////////////////////
	// Not pressed move back
	else if (mfMovement != 0 || mfRotation != 0)
	{
		mfRotation = 0;
		mfMovement = 0;
		mfDir = 0;
		mfDirAdd = 0;

		mpPlayer->FadeLeanRollTo(0, 2.8f, 6.5f);
		mpPlayer->MoveHeadPosAdd(eLuxHeadPosAdd_Lean, cVector3f(0, 0, 0), 2.8f, 1);
	}
}

//-----------------------------------------------------------------------


void cLuxPlayerLean::SetLean(float afMul)
{
	mfDir = cMath::Clamp(afMul, -1.0f, 1.0f);
	if (fabsf(afMul) > 0)
	{
		mfDirAdd = 0;
		mbPressed = true;
	}
}

//-----------------------------------------------------------------------

void cLuxPlayerLean::AddLean(float afAdd)
{
	mfDirAdd = cMath::Clamp(mfDirAdd+afAdd, -1.0f, 1.0f);
	mbPressed = fabsf(mfDirAdd) > 0;
}

//-----------------------------------------------------------------------


//////////////////////////////////////////////////////////////////////////
// PLAYER HUD EFFECT
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

cLuxPlayerHudEffect::cLuxPlayerHudEffect(cLuxPlayer *apPlayer) : iLuxPlayerHelper(apPlayer, "LuxPlayerHudEffect")
{
	cGui *pGui = gpBase->mpEngine->GetGui();

	//////////////////////////////////
	// Create damage types
	mvDamageTypes.resize(eLuxDamageType_LastEnum);

	LoadDamageData(&mvDamageTypes[eLuxDamageType_BloodSplat], "bloodsplat");
	LoadDamageData(&mvDamageTypes[eLuxDamageType_Claws], "claws");
	LoadDamageData(&mvDamageTypes[eLuxDamageType_Slash], "slash");
	LoadDamageData(&mvDamageTypes[eLuxDamageType_AcidSplat], "acidsplat");

	//////////////////////////////////
	// Properties per damage type
	mvDamageImgSizes[eLuxDamageType_BloodSplat] = gpBase->mpMenuCfg->GetVector2f("PlayerHudEffect", "DamageSplashSize_BloodSplat", -1);
	mvDamageImgSizes[eLuxDamageType_Claws] = gpBase->mpMenuCfg->GetVector2f("PlayerHudEffect", "DamageSplashSize_Claws", -1);
	mvDamageImgSizes[eLuxDamageType_Slash] = gpBase->mpMenuCfg->GetVector2f("PlayerHudEffect", "DamageSplashSize_Slash", -1);
	mvDamageImgSizes[eLuxDamageType_AcidSplat] = gpBase->mpMenuCfg->GetVector2f("PlayerHudEffect", "DamageSplashSize_AcidSplat", -1);

	mvDamageSmearSpeed[eLuxDamageType_BloodSplat] = gpBase->mpMenuCfg->GetFloat("PlayerHudEffect", "DamageSplashSmearSpeedMul_BloodSplat", 1.0f);
	mvDamageSmearSpeed[eLuxDamageType_Claws] = gpBase->mpMenuCfg->GetFloat("PlayerHudEffect", "DamageSplashSmearSpeedMul_Claws", 1.0f);
	mvDamageSmearSpeed[eLuxDamageType_Slash] = gpBase->mpMenuCfg->GetFloat("PlayerHudEffect", "DamageSplashSmearSpeedMul_Slash", 1.0f);
	mvDamageSmearSpeed[eLuxDamageType_AcidSplat] = gpBase->mpMenuCfg->GetFloat("PlayerHudEffect", "DamageSplashSmearSpeedMul_AcidSplat", 1.0f);

	mvDamageFadeMul[eLuxDamageType_BloodSplat] = gpBase->mpMenuCfg->GetFloat("PlayerHudEffect", "DamageSplashFadeMul_BloodSplat", 1.0f);
	mvDamageFadeMul[eLuxDamageType_Claws] = gpBase->mpMenuCfg->GetFloat("PlayerHudEffect", "DamageSplashFadeMul_Claws", 1.0f);
	mvDamageFadeMul[eLuxDamageType_Slash] = gpBase->mpMenuCfg->GetFloat("PlayerHudEffect", "DamageSplashFadeMul_Slash", 1.0f);
	mvDamageFadeMul[eLuxDamageType_AcidSplat] = gpBase->mpMenuCfg->GetFloat("PlayerHudEffect", "DamageSplashFadeMul_AcidSplat", 1.0f);
	mfDamageFadeMul_HardDifficulty = gpBase->mpMenuCfg->GetFloat("PlayerHudEffect", "DamageSplashFadeMul_HardDifficulty", 5.0f);
	//////////////////////////////////
	// Create flash gfx
	mpFlashGfx = pGui->CreateGfxFilledRect(cColor(1,1),eGuiMaterial_Alpha);
}

cLuxPlayerHudEffect::~cLuxPlayerHudEffect()
{

}
//-----------------------------------------------------------------------

void cLuxPlayerHudEffect::AddDamageSplash(eLuxDamageType aType)
{
	//////////////////////////
	//Pick image to use
	cLuxPlayerDamageData *pDamageData = &mvDamageTypes[aType];
	if(pDamageData->mvImages.empty()) return;
	int lImageNum = cMath::RandRectl(0, (int)pDamageData->mvImages.size()-1);
	
	cGuiGfxElement *pGfxElem = pDamageData->mvImages[lImageNum];
	cVector2f vImageSize = 
		cMath::Vector2Greater(0, mvDamageImgSizes[aType]) ?
		pGfxElem->GetActiveSize():
		mvDamageImgSizes[aType];
	float fScaled = vImageSize.y / pGfxElem->GetActiveSize().y;
	cVector2f vPos = cMath::RandRectVector2f(0, gpBase->mvHudVirtualCenterSize-vImageSize);

	//////////////////////////
	//Set properties
	for(int i=0; i<3; ++i)
	{
		cLuxPlayerHudEffect_Splash splash;

		splash.mpImage = pGfxElem;

		splash.mvPos = cVector3f(vPos.x, vPos.y, 1);
		
		splash.mvSize = vImageSize;
		splash.mfAlpha = 1.0f;

		if(i == 0)
		{
			splash.mfAlphaMul = 0.3f;
			splash.mvPosVel = cVector3f(0, 1.0f, 0);
			splash.mvPosVel.y *= fScaled * mvDamageSmearSpeed[aType];
			splash.mvSizeVel = cVector2f(0, 8.0f);
		}
		else if(i == 1)
		{
			splash.mfAlphaMul = 0.7f;
			splash.mvPosVel = cVector3f(0, 6.0f, 0);
			splash.mvPosVel.y *= fScaled * mvDamageSmearSpeed[aType];
			splash.mvSizeVel = cVector2f(0, 16.0f);
		}
		else
		{
			splash.mfAlphaMul = 1.1f;
			splash.mvPosVel = cVector3f(0, 9.0f, 0);
			splash.mvPosVel.y *= fScaled * mvDamageSmearSpeed[aType];
			splash.mvSizeVel = cVector2f(0, 22.0f);
		}
		
		float fBaseAlphaVel = 0.4f;
		splash.mfAlphaVel = fBaseAlphaVel * mvDamageFadeMul[aType];
		splash.mfAlphaVel *= gpBase->GetDifficulty() == eLuxDifficultyLevel_Hard ? mfDamageFadeMul_HardDifficulty : 1.0f;
		splash.mfAlphaMoveStart = 1.0f - ((1.0f - 0.8f) * (splash.mfAlphaVel / fBaseAlphaVel)); //← scale so it's perceptually the same

		mlstSplashes.push_back(splash);
	}
}

//-----------------------------------------------------------------------

void cLuxPlayerHudEffect::Flash(const cColor& aColor, eGuiMaterial aFlashMaterial, float afInTime, float afOutTime)
{
	mFlashColor = aColor;
	mFlashMaterial = aFlashMaterial;
	mfFlashAlpha = 0.0f;
	mfFlashAlphaSpeed = afInTime==0 ? 100000.0f : 1.0f / afInTime;
	mfFlashAlphaOutSpeed = afOutTime==0 ? -100000.0f : -1.0f / afOutTime;
	mbFlashActive = true;
}

//-----------------------------------------------------------------------

void cLuxPlayerHudEffect::OnDraw(float afFrameTime)
{
	DrawSplashes(afFrameTime);
	DrawFlash(afFrameTime);
}

//-----------------------------------------------------------------------

void cLuxPlayerHudEffect::Update(float afTimeStep)
{
	UpdateSplashes(afTimeStep);
	UpdateFlash(afTimeStep);
}

//-----------------------------------------------------------------------

void cLuxPlayerHudEffect::Reset()
{
	mlstSplashes.clear();
	mfFlashAlpha =0;
	mbFlashActive = false;
}

//-----------------------------------------------------------------------

void cLuxPlayerHudEffect::DrawSplashes(float afFrameTime)
{
	cLuxPlayerHudEffect_SplashListIt it = mlstSplashes.begin();
	for(; it != mlstSplashes.end(); ++it)
	{
		cLuxPlayerHudEffect_Splash *pSplash = &(*it);

        gpBase->mpGameHudSet->DrawGfx(pSplash->mpImage, pSplash->mvPos,pSplash->mvSize, cColor(1, pSplash->mfAlpha * pSplash->mfAlphaMul));
	}
}

void cLuxPlayerHudEffect::UpdateSplashes(float afTimeStep)
{
	cLuxPlayerHudEffect_SplashListIt it = mlstSplashes.begin();
	for(; it != mlstSplashes.end();)
	{
		cLuxPlayerHudEffect_Splash *pSplash = &(*it);

		if(pSplash->mfAlpha < pSplash->mfAlphaMoveStart)
		{
			pSplash->mvPos += pSplash->mvPosVel * afTimeStep;
			pSplash->mvSize += pSplash->mvSizeVel * afTimeStep;
		}
		
		pSplash->mfAlpha -= pSplash->mfAlphaVel * afTimeStep;
		if(pSplash->mfAlpha < 0)
		{
			it = mlstSplashes.erase(it);
			continue;
		}

		++it;
	}
}

//-----------------------------------------------------------------------

void cLuxPlayerHudEffect::DrawFlash(float afFrameTime)
{
	if(mfFlashAlpha <=0 || mbFlashActive==false) return;

	cColor col = mFlashColor;
	
	col.a *= mfFlashAlpha;
	
	gpBase->mpGameHudSet->DrawGfx(mpFlashGfx,gpBase->mvHudVirtualStartPos +cVector3f(0,0,0), gpBase->mvHudVirtualSize, col, mFlashMaterial);
}

//-----------------------------------------------------------------------

void cLuxPlayerHudEffect::UpdateFlash(float afTimeStep)
{
	if(mbFlashActive==false) return;
	
	mfFlashAlpha += mfFlashAlphaSpeed * afTimeStep;

	if(mfFlashAlpha > 1.0f && mfFlashAlphaSpeed > 0)
	{
		mfFlashAlpha = 1.0f;
		mfFlashAlphaSpeed = mfFlashAlphaOutSpeed;
	}
	if(mfFlashAlpha < 0 && mfFlashAlphaSpeed < 0)
	{
		mfFlashAlpha = 0;
		mbFlashActive = false;
	}
}

//-----------------------------------------------------------------------

void cLuxPlayerHudEffect::LoadDamageData(cLuxPlayerDamageData* apData, const tString& asName)
{

	cGui* pGui = gpBase->mpEngine->GetGui();
	cFileSearcher* pFileSearcher = gpBase->mpEngine->GetResources()->GetFileSearcher();

	tString sFileNameBase = "graphics/hud" + gpBase->GetHudFolder() + "damage_" + asName;

	int lCount = 0;
	tString sFile = sFileNameBase + cString::ToString(lCount) + ".tga";
	tWString sFilePath;

	while ((sFilePath = pFileSearcher->GetFilePath(sFile)) != _W(""))
	{
		const bool bIsLegacy = cString::To8Char(sFilePath).find("legacy") != std::string::npos;
		const bool bIsCorrect = (!gpBase->GetHudLegacy() != bIsLegacy);

		/* Avoid loading legacy graphics
		 * when using the 4K canvas & vice versa */
		if (bIsCorrect)
		{
			if (cGuiGfxElement* pGfx = pGui->CreateGfxImage(sFile, eGuiMaterial_Alpha))
				apData->mvImages.push_back(pGfx);
		}

		++lCount;
		sFile = sFileNameBase + cString::ToString(lCount) + ".tga";
	}
}


//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// PLAYER LIGHT LEVEL
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

cLuxPlayerLightLevel::cLuxPlayerLightLevel(cLuxPlayer *apPlayer) : iLuxPlayerHelper(apPlayer, "LuxPlayerLightLevel")
{
	mfRadiusAdd = gpBase->mpGameCfg->GetFloat("Player_Darkness","RadiusAdd",0);
}

cLuxPlayerLightLevel::~cLuxPlayerLightLevel()
{
}

//-----------------------------------------------------------------------

void cLuxPlayerLightLevel::OnStart()
{
	
}

void cLuxPlayerLightLevel::Reset()
{
	mfExtendedLightLevelNoLantern = 1.0f;
	mfNormalLightLevel = 1.0f;
	mfAverageForwardLightLevelNoLantern = 1.0f;

	mfUpdateCount = 0;
}

//-----------------------------------------------------------------------

void cLuxPlayerLightLevel::Update(float afTimeStep)
{
	///////////////////////////////////////
	//If count reaches 0, update light level
	if(mfUpdateCount <=0.0f)
	{
		mfUpdateCount = 1.0f / 2.0f;

		////////////////////////////////
		//Get character body properties
		iCharacterBody *pCharBody = mpPlayer->GetCharacterBody();
		cVector3f vPos = pCharBody->GetPosition();
		cVector3f vSize = pCharBody->GetSize();
		cVector3f vForward = pCharBody->GetForward();

		////////////////////////////////
		//Set up positions to test light level at.
		const int lTestPos =5;
		cVector3f vTestPos[lTestPos] =
		{
			vPos,	 //Center
			vPos + cVector3f(0,vSize.y-0.1f, 0),	//Above feet
			vPos - cVector3f(0,vSize.y-0.1f, 0),	//Head
			vPos + vForward * vSize.z*0.8f,			//In front of center
			vPos - cVector3f(0,vSize.y-0.1f, 0) + vForward * vSize.z*0.8f //In front of feet.
		};

		////////////////////////////////
		//Get lights to skip
		tLightVec vSkipLights;
		vSkipLights.push_back(mpPlayer->GetHelperInDarkness()->GetAmbientLight());

		tLightVec vSkipLightsNoLantern = vSkipLights;
		
		cLuxPlayerLantern* pLantern = mpPlayer->GetHelperLantern();

		if (iLuxHandObject* pHandObject = mpPlayer->GetHands()->GetHandObject(pLantern->GetHandObjectName()))
		{
			cLuxHandObject_LightSource* pLightSource = static_cast<cLuxHandObject_LightSource*>(pHandObject);
			const tLightVec& vLanternLights = pLightSource->GetLights();

			for (size_t i = 0; i < vLanternLights.size(); ++i)
			{
				if (vLanternLights[i])
				{
					vSkipLightsNoLantern.push_back(vLanternLights[i]);
				}
			}
		}

		////////////////////////////////
		// Sample light levels at all test positions
		mfNormalLightLevel = 0.0f;
		mfExtendedLightLevelNoLantern = 0.0f;
		mfAverageForwardLightLevelNoLantern = 0.0f;

		const int lForwardTestPosStart = 3;
		const int lForwardTestPosCount = 2;

		for (int i = 0; i < lTestPos; ++i)
		{
			const float fWithoutLantern =
				gpBase->mpMapHelper->GetLightLevelAtPos(
					vTestPos[i],
					&vSkipLightsNoLantern,
					mfRadiusAdd);

			const float fNormalLight =
				gpBase->mpMapHelper->GetLightLevelAtPos(
					vTestPos[i],
					&vSkipLightsNoLantern,
					0);

			mfExtendedLightLevelNoLantern = cMath::Max(fWithoutLantern, mfExtendedLightLevelNoLantern);
			mfNormalLightLevel = cMath::Max(fNormalLight, mfNormalLightLevel);

			if (i >= lForwardTestPosStart)
			{
				mfAverageForwardLightLevelNoLantern += fWithoutLantern;
			}
		}

		mfAverageForwardLightLevelNoLantern /= (float)lForwardTestPosCount;
	}
	else
	{
		mfUpdateCount -= afTimeStep;
	}
}

//-----------------------------------------------------------------------

void cLuxPlayerLightLevel::OnMapEnter(cLuxMap *apMap)
{
	mfUpdateCount =0;
}

//-----------------------------------------------------------------------


//////////////////////////////////////////////////////////////////////////
// PLAYER IN DARKNESS
//////////////////////////////////////////////////////////////////////////
//-----------------------------------------------------------------------

cLuxPlayerInDarkness::cLuxPlayerInDarkness(cLuxPlayer *apPlayer) : iLuxPlayerHelper(apPlayer, "LuxPlayerInDarkness")
{
	mpSoundHandler = gpBase->mpEngine->GetSound()->GetSoundHandler();

	mfMinDarknessLightLevel = gpBase->mpGameCfg->GetFloat("Player_Darkness","MinLightLevel",0);
	
	mfAmbientLightMinLightLevel = gpBase->mpGameCfg->GetFloat("Player_Darkness","AmbientLightMinLightLevel",0);
	
	const float fBaseRad = gpBase->mpGameCfg->GetFloat("Player_Darkness", "AmbientLightRadius", 8.0f);
	const float fDiffMul = gpBase->mpGameCfg->GetFloat("Player_Darkness", "AmbientLightRadiusDifficultyFactor", 1.2f);
	
	mfAmbientLightRadius[eLuxDifficultyLevel_None]		= fBaseRad;
	mfAmbientLightRadius[eLuxDifficultyLevel_Easy]		= fBaseRad * fDiffMul;
	mfAmbientLightRadius[eLuxDifficultyLevel_Normal]	= fBaseRad;
	mfAmbientLightRadius[eLuxDifficultyLevel_Hard]		= fBaseRad / fDiffMul;

	mfAmbientLightIntensity = gpBase->mpGameCfg->GetFloat("Player_Darkness","AmbientLightIntensity",0);
	mfAmbientLightFadeInTime = gpBase->mpGameCfg->GetFloat("Player_Darkness","AmbientLightFadeInTime",0);
	mfAmbientLightFadeOutTime = gpBase->mpGameCfg->GetFloat("Player_Darkness","AmbientLightFadeOutTime",0);
	mAmbientLightColor = gpBase->mpGameCfg->GetColor("Player_Darkness","AmbientLightColor",cColor(0));
	msAmbientLightFalloffMap = gpBase->mpGameCfg->GetString("Player_Darkness", "AmbientLightFalloffMap", "");

	msLoopSoundFile  = gpBase->mpGameCfg->GetString("Player_Darkness", "LoopSoundFile","");
	mfLoopSoundVolume = gpBase->mpGameCfg->GetFloat("Player_Darkness", "LoopSoundVolume",0);
	mfLoopSoundStartupTime = gpBase->mpGameCfg->GetFloat("Player_Darkness", "LoopSoundStartupTime",0);
	mfLoopSoundFadeInSpeed = gpBase->mpGameCfg->GetFloat("Player_Darkness", "LoopSoundFadeInSpeed",0);
	mfLoopSoundFadeOutSpeed = gpBase->mpGameCfg->GetFloat("Player_Darkness", "LoopSoundFadeOutSpeed",0);

	mfSanityLossPerSecond = gpBase->mpGameCfg->GetFloat("Player_Darkness", "SanityLossPerSecond",0);
}

cLuxPlayerInDarkness::~cLuxPlayerInDarkness()
{
	
}

//-----------------------------------------------------------------------

void cLuxPlayerInDarkness::OnStart()
{

}
void cLuxPlayerInDarkness::Reset()
{
	mbActive = true;

	mpAmbientLight =NULL;

	mbAmbientLightIsOn = false;
	mbInDarkness = false;

	mpLoopSound = NULL;
	mfLoopSoundCount =0;

	mfSanityLossMul =0;

	mfShowHintTimer = 0;
}

//-----------------------------------------------------------------------


void cLuxPlayerInDarkness::Update(float afTimeStep)
{
	if (!mbActive) return;

	///////////////////////
	// Get light level
    float fExtLightLevel = mpPlayer->GetHelperLightLevel()->GetExtendedLightLevel();
	float fNormalLightLevel = mpPlayer->GetHelperLightLevel()->GetNormalLightLevel();

	///////////////////////
	// Update ambient light position.
	cVector3f vCamPos = mpPlayer->GetCamera()->GetPosition();
	mpAmbientLight->SetPosition(vCamPos - cVector3f(0,0.3f,0));


	cLuxPlayerLantern* pLantern = mpPlayer->GetHelperLantern();

	////////////////////////////
	//Turn off ambient light
	if(fNormalLightLevel > mfAmbientLightMinLightLevel || (pLantern->IsActive()/* && pLantern->GetLanternLightBrigthnessMul() >= 0.35f*/))
	{
		if(mbAmbientLightIsOn)
		{
			mbAmbientLightIsOn = false;
			mpAmbientLight->FadeTo(cColor(0.0f, 0.0f),mpAmbientLight->GetRadius(),mfAmbientLightFadeOutTime);
		}
	}
	////////////////////////////
	//Turn on ambient light
	else
	{
		if(mbAmbientLightIsOn==false)
		{
			mbAmbientLightIsOn = true;
			mpAmbientLight->FadeTo(mAmbientLightColor*mfAmbientLightIntensity, mpAmbientLight->GetRadius(), mfAmbientLightFadeInTime);
		}

	}

	///////////////////////
	// Light
    if(fExtLightLevel > mfMinDarknessLightLevel || pLantern->IsActive())
	{
		////////////////////////////
		//Turn off loop sound
		/*if(mpLoopSound)
		{
			if(mfLoopSoundCount <= 0)
			{
				mpLoopSound->FadeOut(mfLoopSoundFadeOutSpeed);
				mpLoopSound = NULL;
			}
		}*/
        
		mfLoopSoundCount-= afTimeStep;
		if(mfLoopSoundCount <= 0) mfLoopSoundCount = 0;

		mbInDarkness = false;
		
		mfSanityLossMul -= afTimeStep*0.3f;
		if(mfSanityLossMul < 0) mfSanityLossMul = 0;
	}
	///////////////////////
	// Darkness
	else
	{
		mfSanityLossMul += afTimeStep*0.1f;
		if(mfSanityLossMul > 1) mfSanityLossMul = 1;

		////////////////////////////
		//Lower sanity
		if(	mpPlayer->GetHelperFlashback()->IsActive()==false && mpPlayer->GetSanityDrainDisabled()==false && 
			gpBase->mpEffectHandler->GetEmotionFlash()->IsActive()==false)
		{
			mpPlayer->LowerSanity(mfSanityLossPerSecond*afTimeStep*mfSanityLossMul, true);

			if(mfShowHintTimer<=0 && mfSanityLossMul > 0.05f)
			{
				mfShowHintTimer = 3.0f;
				gpBase->mpHintHandler->Add("DarknessDecrease", kTranslate("Hints", "DarknessDecrease"), 0);
			}
			else
			{
				mfShowHintTimer -= afTimeStep;
			}
		}
				
		////////////////////////////
		//Check if sound should be played
		/*if(mpLoopSound == NULL)
		{
			if(mfLoopSoundCount >= mfLoopSoundStartupTime)
			{
				mpLoopSound = mpSoundHandler->PlayGuiStream(msLoopSoundFile,true,mfLoopSoundVolume);
				if(mpLoopSound) mpLoopSound->FadeIn(1.0f, mfLoopSoundFadeInSpeed);
			}
		}*/

		mfLoopSoundCount+= afTimeStep;
		if(mfLoopSoundCount >= mfLoopSoundStartupTime) mfLoopSoundCount = mfLoopSoundStartupTime;
		

		mbInDarkness = true;
	}

	if (mbInDarkness && !gpBase->mpCustomStory && !gpBase->mbGameFullConversion)
	{
		mfInDarknessTotalTime += afTimeStep;

		cLuxAchievementHandler_Local* pHandler = gpBase->mpAchievementHandler_Local;
		if (!pHandler) return;

		cLuxAchievement* pAchievement = pHandler->GetAchievement("Tenebrist");

		if (pAchievement && !pHandler->GetAchievementUnlocked(pAchievement))
		{
			const int lKey = pHandler->GetAchievementKey(pAchievement);

			static const float fCondition = 30.0f * 60.0f;

			float fTotal = pHandler->GetAchievementValue(lKey) + afTimeStep;

			if (fTotal > fCondition)
			{
				fTotal = fCondition;
			}

			if (pHandler->SetAchievementValue(lKey, fTotal) && fTotal >= fCondition)
			{
				gpBase->UnlockAchievement("Tenebrist");
			}
		}
	}

}

//-----------------------------------------------------------------------
void cLuxPlayerInDarkness::OnMapEnter(cLuxMap *apMap)
{
	mbAmbientLightIsOn = false;
	mbInDarkness = false;
}

void cLuxPlayerInDarkness::OnMapLeave(cLuxMap *apMap)
{

}

//-----------------------------------------------------------------------

void cLuxPlayerInDarkness::CreateWorldEntities(cLuxMap *apMap)
{
	cWorld *pWorld = apMap->GetWorld();

	mpAmbientLight = pWorld->CreateLightPoint("PlayerDarknessAmbient","",false);
	mpAmbientLight->SetDiffuseColor(cColor(0.0f, 0.0f));

	mpAmbientLight->SetRadius(mfAmbientLightRadius[gpBase->GetDifficulty()]);

	if(msAmbientLightFalloffMap!="")
	{
		if (iTexture* pFalloffMap = gpBase->mpEngine->GetResources()->GetTextureManager()->Create1D(msAmbientLightFalloffMap, true))
		{ 
			mpAmbientLight->SetFalloffMap(pFalloffMap);
		}
		else
		{
			Error("Could not create falloff map texture for In-Darkness ambient light: %s", msAmbientLightFalloffMap.c_str());
		}
	}

	mpAmbientLight->SetCastShadows(false);
	mpAmbientLight->SetIsSaved(false);
}

void cLuxPlayerInDarkness::DestroyWorldEntities(cLuxMap *apMap)
{
	if(mpAmbientLight) apMap->GetWorld()->DestroyLight(mpAmbientLight);
	mpAmbientLight = NULL;
}

//-----------------------------------------------------------------------

bool cLuxPlayerInDarkness::InDarkness(bool abIncludeLanternLight, bool abForward)
{
	if (abIncludeLanternLight && mpPlayer->GetHelperLantern()->IsActive())
		return false;

	float fLightLevel = abForward ?
		mpPlayer->GetHelperLightLevel()->GetAverageForwardLightLevel() : 
		mpPlayer->GetHelperLightLevel()->GetExtendedLightLevel();

	return fLightLevel <= mfMinDarknessLightLevel;
}

//-----------------------------------------------------------------------

void cLuxPlayerInDarkness::SetActive(bool abX)
{
	mbActive = abX;

	if (abX == false)
	{
		if(mbAmbientLightIsOn)
		{
			mbAmbientLightIsOn = false;
			mpAmbientLight->FadeTo(cColor(0.0f, 0.0f),mpAmbientLight->GetRadius(),mfAmbientLightFadeOutTime);
		}
        
		mfLoopSoundCount = 0;
		mbInDarkness = false;
		mfSanityLossMul = 0;
	}
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// PLAYER FEAR
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

iLuxPlayerFearType::~iLuxPlayerFearType()
{
}

//-----------------------------------------------------------------------
//-----------------------------------------------------------------------
//-----------------------------------------------------------------------

iLuxPlayerFear::iLuxPlayerFear(cLuxPlayer* apPlayer) :	mpPlayer(apPlayer), mbActive(true), mbIncrease(false), 
														mfFear(0.0f), mfDecSpeed(0.0f), mfIncSpeed(0.0f), mfLowerLimit(0.0f), mfUpperLimit(1.0f)
{
}

iLuxPlayerFear::~iLuxPlayerFear()
{
}

//-----------------------------------------------------------------------

void iLuxPlayerFear::Reset()
{
	mfFear = 0.0f;
	mbIncrease = false;

	OnReset();
}

//-----------------------------------------------------------------------

void iLuxPlayerFear::SetFear(float afX)
{
	mfFear = cMath::Clamp(afX, mfLowerLimit, mfUpperLimit);
}

//-----------------------------------------------------------------------

void iLuxPlayerFear::SetLowerLimit(float afX)
{
	mfLowerLimit = cMath::Clamp(afX, 0.0f, 1.0f);
}
void iLuxPlayerFear::SetUpperLimit(float afX)
{
	mfUpperLimit = cMath::Clamp(afX, 0.0f, 1.0f);
}

//-----------------------------------------------------------------------

void iLuxPlayerFear::Update(float afTimeStep)
{
	if (!mbActive) return;

	if (mbIncrease)
	{
		mfFear += mfIncSpeed * afTimeStep;

		if (mfFear > mfUpperLimit)
		{
			mfFear = mfUpperLimit;
		}
	}
	else
	{
		mfFear -= mfDecSpeed * afTimeStep;

		if (mfFear < mfLowerLimit)
		{
			mfFear = mfLowerLimit;
		}
	}
}

//////////////////////////////////////////////////////////////////////////
// PLAYER FEAR DARKNESS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

cLuxPlayerFearType_Darkness::cLuxPlayerFearType_Darkness()
{
}

cLuxPlayerFearType_Darkness::~cLuxPlayerFearType_Darkness()
{
}

iLuxPlayerFear* cLuxPlayerFearType_Darkness::CreateFear(cLuxPlayer* apPlayer)
{
	return hplNew(cLuxPlayerFear_Darkness, (apPlayer));
}

//-----------------------------------------------------------------------
//-----------------------------------------------------------------------
//-----------------------------------------------------------------------

cLuxPlayerFear_Darkness::cLuxPlayerFear_Darkness(cLuxPlayer* apPlayer): iLuxPlayerFear(apPlayer), 
	mfLightExposureTime(0.0f), mfMaxLightExposureTime(0.0f)
{
	SetIncSpeed(gpBase->mpGameCfg->GetFloat("Player_Fears", "FearOfDark_IncreaseSpeed", 0.075f));
	SetDecSpeed(gpBase->mpGameCfg->GetFloat("Player_Fears", "FearOfDark_DecreaseSpeed", 0.1f));
	mfMaxLightExposureTime = gpBase->mpGameCfg->GetFloat("Player_Fears", "FearOfDark_MaxLightExposureTime",5.0f);
}

//-----------------------------------------------------------------------

cLuxPlayerFear_Darkness::~cLuxPlayerFear_Darkness()
{
}

//-----------------------------------------------------------------------

void cLuxPlayerFear_Darkness::OnReset()
{
	mfLightExposureTime = 0.0f;
}

//-----------------------------------------------------------------------

void cLuxPlayerFear_Darkness::Update(float afTimeStep)
{
	if (!GetIsActive()) return;

	cLuxPlayerLightLevel* pLightLevel = mpPlayer->GetHelperLightLevel();

	const float fEnvLightLevel = pLightLevel->GetExtendedLightLevel();
	const bool bEnvIsDark = mpPlayer->GetHelperInDarkness()->InDarkness(false, false);

	///////////////////////
	// In bright light
	// * decrease fear and accumulate protection
	if (fEnvLightLevel >= 1.0f)
	{
		mfLightExposureTime += afTimeStep;

		if (mfLightExposureTime > mfMaxLightExposureTime)
		{
			mfLightExposureTime = mfMaxLightExposureTime;
		}

		mbIncrease = false;
		iLuxPlayerFear::Update(afTimeStep);
		return;
	}

	///////////////////////
	// In weak light
	// * keep fear and protection as they are
	if (!bEnvIsDark)
	{
		return;
	}

	///////////////////////
	// In darkness
	// * consume protection
	if (mfLightExposureTime > 0.0f)
	{
		mfLightExposureTime -= afTimeStep;

		if (mfLightExposureTime < 0.0f)
		{
			mfLightExposureTime = 0.0f;
		}

		return;
	}

	///////////////////////
	// No protection
	// * start increasing fear
	mbIncrease = true;
	iLuxPlayerFear::Update(afTimeStep);
}

//-----------------------------------------------------------------------