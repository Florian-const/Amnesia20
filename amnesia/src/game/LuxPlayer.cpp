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

#include "LuxPlayer.h"

#include "LuxMap.h"
#include "LuxInventory.h"
#include "LuxMessageHandler.h"
#include "LuxMapHelper.h"
#include "LuxMapHandler.h"
#include "LuxHelpFuncs.h"

#include "LuxPlayerState_Normal.h"
#include "LuxPlayerState_HandObject.h"
#include "LuxPlayerState_UseItem.h"
#include "LuxPlayerState_InteractGrab.h"
#include "LuxPlayerState_InteractPush.h"
#include "LuxPlayerState_InteractSlide.h"
#include "LuxPlayerState_InteractSwingDoor.h"
#include "LuxPlayerState_InteractLever.h"
#include "LuxPlayerState_InteractWheel.h"
#include "LuxPlayerState_Ladder.h"
#include "LuxHintHandler.h"
#include "LuxEffectHandler.h"

#include "LuxEntity.h"
#include "LuxEnemy.h"

#include "LuxMoveState_Normal.h"
#include "LuxMoveState_ClimbLedge.h"

#include "LuxPlayerHelpers.h"
#include "LuxPlayerHands.h"

#include "LuxAreaNodes.h"


//////////////////////////////////////////////////////////////////////////
// CONSTRUCTORS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

cLuxPlayer::cLuxPlayer() : iLuxUpdateable("LuxPlayer"), iLuxCollideCallbackContainer()
{
	//////////////////////////////////
	// Init data pointers
	mpCharBody = NULL;
	mpTerrorSound = NULL;

	//////////////////////////////////
	// Create and setup camera
	mpCamera = gpBase->mpEngine->GetScene()->CreateCamera(eCameraMoveMode_Walk);

	mbFreeCameraActive = false;
	mfFreeCameraSpeed = 10.0f;

	mfFreeCamForward = 0.0f;
	mfFreeCamRight = 0.0f;

	//TODO: More setup?
	cVector2f vScreenSize = gpBase->mpEngine->GetGraphics()->GetLowLevel()->GetScreenSizeFloat();
	mfAspect = vScreenSize.x / vScreenSize.y;
	mfFOV = cMath::ToRad(gpBase->mpGameCfg->GetFloat("Player_General","FOV", 0));

	mpCamera->SetFOV(mfFOV);
	mpCamera->SetAspect(mfAspect);
	mpCamera->SetFarClipPlane(gpBase->mpGameCfg->GetFloat("Player_General","FarClipPlane",0));
	mpCamera->SetNearClipPlane(gpBase->mpGameCfg->GetFloat("Player_General","NearClipPlane",0));
	mpCamera->SetPitchLimits(-cMath::ToRad(70), cMath::ToRad(70));

	//////////////////////////////////
	// Init General properties
	mfHeadSpinDamageSpeed = gpBase->mpGameCfg->GetFloat("Player_General","HeadSpinDamageSpeed",0);
	mfHeadSpinDeacc = gpBase->mpGameCfg->GetFloat("Player_General","HeadSpinDeacc",0);

	msTerrorSound = gpBase->mpGameCfg->GetString("Player_General","TerrorSound","");

	mfTerrorIncSpeed = gpBase->mpGameCfg->GetFloat("Player_General","TerrorIncSpeed",0);
	mfTerrorDecSpeed = gpBase->mpGameCfg->GetFloat("Player_General","TerrorDecSpeed",0);

	mlMaxPrevSpeeds = gpBase->mpGameCfg->GetInt("Player_General","MaxPrevSpeedsSaved",0);

	mfAutoKillYPos = gpBase->mpGameCfg->GetFloat("Player_General","AutoKillYPos",-500);

	////////////////////////////
	// Set up fall damage
	mfFallDamageBounceSizeMul = gpBase->mpGameCfg->GetFloat("Player_General", "FallDamageBounceSizeMul", 0);
	mfFallDamageBounceSpeedMul = gpBase->mpGameCfg->GetFloat("Player_General", "FallDamageBounceSpeedMul", 0);

	mfFallDamageSpeed_Min = gpBase->mpGameCfg->GetFloat("Player_General", "FallDamageSpeed_Min", 0);
	mfFallDamage_Min = gpBase->mpGameCfg->GetFloat("Player_General", "FallDamage_Min", 0);
	msFallDamageSound_Min = gpBase->mpGameCfg->GetString("Player_General", "FallDamageSound_Min", "");

	mfFallDamageSpeed_Med = gpBase->mpGameCfg->GetFloat("Player_General", "FallDamageSpeed_Med", 0);
	mfFallDamage_Med = gpBase->mpGameCfg->GetFloat("Player_General", "FallDamage_Med", 0);
	msFallDamageSound_Med = gpBase->mpGameCfg->GetString("Player_General", "FallDamageSound_Med", "");

	mfFallDamageSpeed_Max = gpBase->mpGameCfg->GetFloat("Player_General", "FallSpeed_Max", 0);
	mfFallDamage_Max = gpBase->mpGameCfg->GetFloat("Player_General", "FallDamage_Max", 0);
	msFallDamageSound_Max = gpBase->mpGameCfg->GetString("Player_General", "FallDamageSound_Max", "");

	//////////////////////////////////
	// Init body properties
	mvBodySize = gpBase->mpGameCfg->GetVector3f("Player_Body","Size",0);
	mvBodyCrouchSize = gpBase->mpGameCfg->GetVector3f("Player_Body","CrouchSize",0);
	
	mvCameraPosAdd = gpBase->mpGameCfg->GetVector3f("Player_Body","CameraPosAdd",0);

	mfDefaultMass = gpBase->mpGameCfg->GetFloat("Player_Body","Mass",0);

	//////////////////////////////////
	// Init some other variables
	mbUsePermaDeath = false;
	
	//////////////////////////////////
	// Create states
	mvStates.resize(eLuxPlayerState_LastEnum);

	mvStates[eLuxPlayerState_Normal] = hplNew( cLuxPlayerState_Normal, (this) );
	mvStates[eLuxPlayerState_HandObject] = hplNew( cLuxPlayerState_HandObject, (this) );
	mvStates[eLuxPlayerState_UseItem] = hplNew( cLuxPlayerState_UseItem, (this) );
	mvStates[eLuxPlayerState_InteractGrab] = hplNew( cLuxPlayerState_InteractGrab, (this) );
	mvStates[eLuxPlayerState_InteractPush] = hplNew( cLuxPlayerState_InteractPush, (this) );
	mvStates[eLuxPlayerState_InteractSlide] = hplNew( cLuxPlayerState_InteractSlide, (this) );
	mvStates[eLuxPlayerState_InteractSwingDoor] = hplNew( cLuxPlayerState_InteractSwingDoor, (this) );
	mvStates[eLuxPlayerState_InteractLever] = hplNew( cLuxPlayerState_InteractLever, (this) );
	mvStates[eLuxPlayerState_InteractWheel] = hplNew( cLuxPlayerState_InteractWheel, (this) );
	mvStates[eLuxPlayerState_Ladder] = hplNew( cLuxPlayerState_Ladder, (this) );

	//////////////////////////////////
	// Create move states
	mvMoveStates.resize(eLuxMoveState_LastEnum);

	mvMoveStates[eLuxMoveState_Normal] = hplNew( cLuxMoveState_Normal, (this) );
	mvMoveStates[eLuxMoveState_ClimbLedge] = hplNew( cLuxMoveState_ClimbLedge, (this) );

	//////////////////////////////////
	// Create head pos adds
	mvHeadPosAdds.resize(eLuxHeadPosAdd_LastEnum);
	mvLookSpeedMuls.resize(eLuxPlayerLookSpeedMul_LastEnum);

	//////////////////////////////////
	// Create graphics
	mpFocusFont = NULL;
	mvFocusFontSize = 0;
	
	mfFocusTextY = gpBase->mpMenuCfg->GetFloat("FocusText", "FocusTextY", 375);
	mfFocusTextMaxWidth = gpBase->mpMenuCfg->GetFloat("FocusText", "FocusTextMaxWidth", 500);
	mfFocusTextPadY = gpBase->mpMenuCfg->GetFloat("FocusText", "FocusTextPadY", 2);
	mFocusTextColor = gpBase->mpMenuCfg->GetColor("FocusText", "FocusTextColor", cColor(1, 1));

	//////////////////////////////////
	// Create helpers
	mpHudEffect = hplNew( cLuxPlayerHudEffect, (this) );
	mvHelpers.push_back(mpHudEffect);

	mpHelperLightLevel = hplNew( cLuxPlayerLightLevel, (this) );
	mvHelpers.push_back(mpHelperLightLevel);

	mpHelperInDarkness = hplNew( cLuxPlayerInDarkness, (this) );
	mvHelpers.push_back(mpHelperInDarkness);

	mpLean = hplNew( cLuxPlayerLean, (this) );
	mvHelpers.push_back(mpLean);

	mpDeath = hplNew( cLuxPlayerDeath, (this) );
	mvHelpers.push_back(mpDeath);

	mpHands = hplNew( cLuxPlayerHands, (this) );
	mvHelpers.push_back(mpHands);

	mpLantern = hplNew( cLuxPlayerLantern, (this) );
	mvHelpers.push_back(mpLantern);

	mpSanity = hplNew( cLuxPlayerSanity, (this) );
	mvHelpers.push_back(mpSanity);

	mpLookAt = hplNew( cLuxPlayerLookAt, (this) );
	mvHelpers.push_back(mpLookAt);

	mpFlashback = hplNew( cLuxPlayerFlashback, (this) );
	mvHelpers.push_back(mpFlashback);

	mpHurt = hplNew( cLuxPlayerHurt, (this) );
	mvHelpers.push_back(mpHurt);

	mpSpawnPS = hplNew( cLuxPlayerSpawnPS, (this) );
	mvHelpers.push_back(mpSpawnPS);

	mpCamDirEffects = hplNew( cLuxPlayerCamDirEffects, (this));
	mvHelpers.push_back(mpCamDirEffects);

	mpInsanityCollapse = hplNew( cLuxPlayerInsanityCollapse, (this));
	mvHelpers.push_back(mpInsanityCollapse);

	/////////////////////////
	// Fears
	mfFearOfDarkMinSanityMul = gpBase->mpGameCfg->GetFloat("Player_Fears", "FearOfDark_MinSanityMul", 0.5f);

	mvFears.resize(eLuxPlayerFear_LastEnum, NULL);
	for (int i = 0; i < eLuxPlayerFear_LastEnum; ++i)
		mvFears[i] = CreateFear((eLuxPlayerFear)i);
}

//-----------------------------------------------------------------------

cLuxPlayer::~cLuxPlayer()
{
	DestroyCollideCallbacks();

	STLDeleteAll(mvHelpers);
	STLDeleteAll(mvStates);
	STLDeleteAll(mvMoveStates);
	STLDeleteAll(mvFears);
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// PUBLIC METHODS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

void cLuxPlayer::LoadFonts()
{
	tString sFontFile = gpBase->mpMenuCfg->GetString("FocusText", "DefaultFont", "");

	mpFocusFont = LoadFont(sFontFile);

	if (mpFocusFont == NULL)
	{
		sFontFile = gpBase->mpGameCfg->GetString("Player_General", "FocusTextFont", "game_default.fnt");
		mpFocusFont = LoadFont(sFontFile);
	}

	if (mpFocusFont == NULL)
		mpFocusFont = LoadFont("game_default.fnt");

	mvFocusFontSize = gpBase->mpMenuCfg->GetVector2f("FocusText", "DefaultFontSize", 22);

	RunHelperLuxMessage(eLuxUpdateableMessage_LoadFonts, NULL);
}

//-----------------------------------------------------------------------

void cLuxPlayer::Reset()
{
	////////////////////////
	// Reset variables
	mbActive = true;

	mMoveState = eLuxMoveState_Normal;
	mvMoveStates[mMoveState]->OnEnterState(eLuxMoveState_LastEnum);
	
	mState = eLuxPlayerState_Normal;
	mvStates[mState]->OnEnterState(eLuxPlayerState_LastEnum);
	
	mbPressedMove = false;
	mbPressingRun = false;
	mbPressingJump = false;

	mbJumpDisabled = false;
	mbCrouchDisabled = false;
	mbSanityDrainDisabled = false;
	mbLeanDisabled = false;
	mbRunDisabled = false;

	mbLadderInteractionDisabled = false;

	mbIsInWater = false;
	msWaterStepSound = "";
	mfWaterSpeedMul = 1.0f;

	mbGotDetected = false;

	mvHeadSpeed =0;
	mvHeadSpinSpeed =0;
	mvHeadSpinFwSpeed = 0;
	mvHeadSpinBwSpeed = 0;

	mfInteractionMoveSpeedMul = 1.0f;

	mbHasLastInteractionData = false;
	mvLastPlayerInteractedPropPosition = 0;
	mvLastPlayerInteractionPosition = 0;

	for(int i = 0; i< eLuxPlayerLookSpeedMul_LastEnum; i++)
		mvLookSpeedMuls[i] = 1.0f;

	mbAimAssistActive = false;

	mfEventMoveSpeedMul = 1.0f;
	mfEventRunSpeedMul = 1.0f;

	mfScriptMoveSpeedMul = 1.0f;
	mfScriptRunSpeedMul = 1.0f;

	mfHurtMoveSpeedMul = 1.0f;

	mfInsanityCollapseSpeedMul = 1.0f;

	mfScriptJumpForceMul = 1.0f;

	mfCurrentFocusDistance = 0;
	mpEntityInFocus = NULL;
	mpBodyInFocus = NULL;

	mpCharBody = NULL;

	msCurrentPermaDeathSound = "";

	mlBleedBroadcasted = 0;
	mbBleedBroadcasted = false;

	mfHealTo = 0;
	mfHealSpeed = 1.0f;
	mbHealing = false;

	mfHealth = 100;
	mfSanity = 100;
	mfLampOil = 100;
	mlTinderboxes =0;

	mDeathType = eLuxPlayerDeathType_Normal;

	mvHeadPosAddSum =0;

	mfTerror =0;
	mbTerrorSoundAllowed = false;

	mlCoins =0;

	mfAvgSpeed =0;
	mlstPrevSpeeds.clear();

	msFocusText = _W("");
	msLastFocusText = _W("");
	mfFocusTextAlpha =0;

	cSoundHandler *pSoundHandler = gpBase->mpEngine->GetSound()->GetSoundHandler();
	if(mpTerrorSound && pSoundHandler->IsValid(mpTerrorSound, mlTerrorSoundID)) mpTerrorSound->Stop();
	mpTerrorSound = NULL;
	mlTerrorSoundID = -1;

	mfAspectMul = 1.0f;
	mfMovementAspectMul = 1.0f;

	mfFOVMul = 1.0f;
	mfMovementFOVMul = 1.0f;

	mfAspectMulGoal = 1.0f;
	mfMovementAspectMulGoal = 1.0f;

	mfFOVMulGoal = 1.0f;
	mfMovementFOVMulGoal = 1.0f;

	mfAspectMulSpeed = 0.0f;
	mfMovementAspectMulSpeed = 0.0f;

	mfFOVMulSpeed = 0.0f;
	mfMovementFOVMulSpeed = 0.0f;

	if (gpBase->mpUserConfig)
	{
		mfUserFOVMulGoal = gpBase->mpUserConfig->GetFloat("Game", "UserFOVMul", 1.0f);
		mfUserFOVMul = mfUserFOVMulGoal;
	}
	else
	{
		mfUserFOVMul = 1.0f;
		mfUserFOVMulGoal = 1.0f;
	}

	mfMapTransFOVMul = 1.0f;
	mfMapTransFOVMulGoal = 1.0f;

	mfRoll=0;
	mfRollGoal=0;
	mfRollSpeedMul=0;
	mfRollMaxSpeed=0;

	mfBobRoll=0;
	mfBobRollGoal=0;

	mfClimbRoll=0;
	mfClimbRollGoal=0;

	mfLeanRoll=0;
	mfLeanRollGoal=0;
	mfLeanRollSpeedMul=0;
	mfLeanRollMaxSpeed=0;

	mfActionRoll = 0.0f;
	mfActionRollGoal = 0.0f;
	mfActionRollSpeed = 1.0f;

	mvCamAnimPos =0;
	mvCamAnimPosGoal=0;

	mbNoFallDamage = false;

	mbScriptShowFocusIconAndCrossHair = true;

	for(size_t i=0; i<mvHeadPosAdds.size(); ++i)
	{
		mvHeadPosAdds[i].mbMoving = false;
		mvHeadPosAdds[i].mvAdd = 0;
	}

	DestroyCollideCallbacks();

	m_setTerrorEnemies.clear();

	////////////////////////
	//Reset camera
	mpCamera->SetRoll(0.0f);
	mpCamera->SetPitch(0.0f);
	mpCamera->SetYaw(0.0f);
	mpCamera->SetFOV(mfFOV*mfFOVMul*mfUserFOVMul);
	mpCamera->SetAspect(mfAspect*mfAspectMul);

	////////////////////////
	// Reset Helpers
	RunHelperMessage(eUpdateableMessage_Reset,0);
}

//-----------------------------------------------------------------------

void cLuxPlayer::OnStart()
{
	
}

//-----------------------------------------------------------------------

void cLuxPlayer::Update(float afTimeStep)
{
	////////////////////////
	// Update current move state
	mvMoveStates[mMoveState]->Update(afTimeStep);

	////////////////////////
	// Update current state
	mvStates[mState]->Update(afTimeStep);

	////////////////////////
	// Update fears
	for (size_t i = 0; i < mvFears.size(); ++i)
	{
		if (mvFears[i]) mvFears[i]->Update(afTimeStep);
	}

	////////////////////////
	// Update head
	UpdateHeadPosAdd(afTimeStep);
	UpdateHeadSpin(afTimeStep);

	//mpCamera->AddYaw(afTimeStep * kPif);
	//mpCharBody->AddYaw(afTimeStep * kPif * 0.5f);

	////////////////////////
	// Run Helper message
	RunHelperMessage(eUpdateableMessage_Update,afTimeStep);

	////////////////////////
	//Clear some variables
	mbPressedMove = false;
	mbLadderInteractionDisabled = (mbLadderInteractionDisabled && !mpCharBody->IsOnGround()); // TODO: script func bool?

	////////////////////////
	//Check if too far down
	if (!IsDead() && mpCharBody->GetPosition().y < mfAutoKillYPos)
	{
		mDeathType = eLuxPlayerDeathType_OutOfBounds;
		SetHealth(0);
	}
			
	////////////////////////
	// Update misc
	CheckCollisionCallback("Player", gpBase->mpMapHandler->GetCurrentMap());
	UpdateCamera(afTimeStep);
	UpdateTerror(afTimeStep);
	UpdateHealth(afTimeStep);
	UpdateFocusText(afTimeStep);
	UpdateAvgSpeed(afTimeStep);
}

//-----------------------------------------------------------------------

void cLuxPlayer::PostUpdate(float afTimeStep)
{
	////////////////////////
	// Run Helper message
	RunHelperMessage(eUpdateableMessage_PostUpdate,afTimeStep);

	////////////////////////
	// Post Update current state
	mvStates[mState]->PostUpdate(afTimeStep);
}

//-----------------------------------------------------------------------

void cLuxPlayer::OnDraw(float afFrameTime)
{
	////////////////////////
	// Draw with current move state
	mvMoveStates[mMoveState]->OnDraw(afFrameTime);

	////////////////////////
	// Draw with current state
	mvStates[mState]->OnDraw(gpBase->mpGameHudSet, afFrameTime);

	////////////////////////
	// Run Helper message
	RunHelperMessage(eUpdateableMessage_OnDraw,afFrameTime);

	////////////////////////
	// Draw player HUD
	DrawHud(afFrameTime);
}

//-----------------------------------------------------------------------

void cLuxPlayer::LoadUserConfig()
{
	mbShowCrossHair = gpBase->mpUserConfig->GetBool("Game", "ShowCrossHair", true);
	mbCompensateCrossHair = gpBase->mpUserConfig->GetBool("Game", "CompensateCrossHair", false);
	mFocusIconStyle = StringToFocusIconStyle(gpBase->mpUserConfig->GetString("Game", "FocusIconStyle", "Default"));
	mfUserFOVMulGoal = gpBase->mpUserConfig->GetFloat("Game", "UserFOVMul", 1.0f);
	mfUserFOVMul = mfUserFOVMulGoal;
	
	RunHelperLuxMessage(eLuxUpdateableMessage_LoadUserConfig,0);
}

void cLuxPlayer::SaveUserConfig()
{
	gpBase->mpUserConfig->SetBool("Game", "ShowCrossHair", mbShowCrossHair);
	gpBase->mpUserConfig->SetBool("Game", "CompensateCrossHair", mbCompensateCrossHair);
	gpBase->mpUserConfig->SetString("Game", "FocusIconStyle", FocusIconStyleToString(mFocusIconStyle));
	gpBase->mpUserConfig->SetFloat("Game", "UserFOVMul", mfUserFOVMulGoal);

	RunHelperLuxMessage(eLuxUpdateableMessage_SaveUserConfig,0);
}

//-----------------------------------------------------------------------

void cLuxPlayer::OnMapEnter(cLuxMap *apMap)
{
	////////////////////////////////
	//Init all move states 
	for(int i=0; i<eLuxMoveState_LastEnum; ++i) mvMoveStates[i]->OnMapEnter();

	////////////////////////////////
	//Init current move state
	mvMoveStates[mMoveState]->OnEnterState(mMoveState);

	////////////////////////////////
	//Call current state
	mvStates[mState]->OnMapEnter(apMap);

	////////////////////////
	// Run Helper message
	RunHelperLuxMessage(eLuxUpdateableMessage_OnMapEnter, apMap);
	
	////////////////////////////////
	//Reset focus text
	msFocusText = _W("");
	msLastFocusText = _W("");
	mfFocusTextAlpha =0;

	////////////////////////////////
	//Reset variables
	mbIsInWater = false;
	mpEntityInFocus = NULL;
	mpBodyInFocus = NULL;
}

//-----------------------------------------------------------------------

void cLuxPlayer::OnMapLeave(cLuxMap *apMap)
{
	////////////////////////
	// Set default state
	ChangeState(eLuxPlayerState_Normal);
	
	////////////////////////////////
	//Call current state
	mvStates[mState]->OnMapLeave(apMap);

	////////////////////////
	// Clear collide callbacks
	DestroyCollideCallbacks();

	////////////////////////
	// Run Helper message
	RunHelperLuxMessage(eLuxUpdateableMessage_OnMapLeave, apMap);

	/////////////////////
	// Reset stuff
	mpFlashback->ClearPreloadedFlashbackData();
	m_setTerrorEnemies.clear();

	mbHasLastInteractionData = false;
	mvLastPlayerInteractedPropPosition = 0;
	mvLastPlayerInteractionPosition = 0;

	mfAspectMulGoal = 1.0f;
	mfAspectMul = 1.0f;
	mfFOVMulGoal = 1.0f;
	mfFOVMul = 1.0f;
	mfRollGoal=0;
	mfRoll=0;

	mfLeanRoll=0;
	mfLeanRollGoal=0;
	mfLeanRollSpeedMul=0;
	mfLeanRollMaxSpeed=0;

	mbFreeCameraActive = false;
	mpCamera->SetRoll(0.0f);
	mpCamera->SetFOV(mfFOV*mfFOVMul*mfUserFOVMulGoal);
	mpCamera->SetAspect(mfAspect*mfAspectMul);
}

//-----------------------------------------------------------------------

void cLuxPlayer::CreateWorldEntities(cLuxMap *apMap)
{
	////////////////////////////////
	//Create and Init character body
	CreateCharacterBody(apMap->GetPhysicsWorld());
	
	////////////////////////
	// Run Helper message
	for(size_t i=0; i<mvHelpers.size(); ++i) mvHelpers[i]->CreateWorldEntities(apMap);
}

void cLuxPlayer::DestroyWorldEntities(cLuxMap *apMap)
{
	////////////////////////////////
	//Destroy character body
	if(mpCharBody)
	{
		apMap->GetPhysicsWorld()->DestroyCharacterBody(mpCharBody);
		mpCharBody = NULL;
	}

	////////////////////////
	// Run Helper message
	for(size_t i=0; i<mvHelpers.size(); ++i) mvHelpers[i]->DestroyWorldEntities(apMap);
}
//-----------------------------------------------------------------------

void cLuxPlayer::OnEnterContainer(const tString& asOldContainer)
{
	
}

void cLuxPlayer::OnLeaveContainer(const tString& asNewContainer)
{
	//Reset some variables
	mbPressingRun = false;
	mbPressingJump = false;

	//Do not be in an interaction mode 
	if(	mState == eLuxPlayerState_InteractGrab || 
		mState == eLuxPlayerState_InteractSlide ||
		mState == eLuxPlayerState_InteractPush ||
		mState == eLuxPlayerState_InteractWheel ||
		mState == eLuxPlayerState_InteractLever)
	{
		ChangeState(eLuxPlayerState_Normal);
	}
}

//-----------------------------------------------------------------------

void cLuxPlayer::RenderSolid(cRendererCallbackFunctions* apFunctions)
{
	mvStates[mState]->RenderSolid(apFunctions);

	for(size_t i=0; i<mvHelpers.size(); ++i) mvHelpers[i]->RenderSolid(apFunctions);
}

void cLuxPlayer::RenderTrans(cRendererCallbackFunctions* apFunctions)
{
	mvStates[mState]->RenderTrans(apFunctions);
}


//-----------------------------------------------------------------------

void cLuxPlayer::GiveDamage(float afAmount, int alStrength, eLuxDamageType aType, bool abSpinHead, bool abLethal)
{
	if(mfHealth <=0) return;

	mfHealth -= afAmount;

	mpHudEffect->AddDamageSplash(aType);
	mpHudEffect->Flash(cColor(0.6f,0,0, 0.5f),eGuiMaterial_Alpha,0,0.25f);
	if(abSpinHead) SpinHead(mfHeadSpinDamageSpeed);

	if(abLethal==false && mfHealth < 10)
	{
		mfHealth = 10;
	}

	if(mfHealth <=0)
	{
		StartDeath(mDeathType);
	}
}

//-----------------------------------------------------------------------

void cLuxPlayer::GiveSanityBoost(eLuxPlayerSanityBoost aType)
{
	float fAmount = 0;
	bool bUseEffect = true;

	switch (aType)
	{
		case eLuxPlayerSanityBoost_Default:
			if (GetSanity() < 25.0f)
				fAmount = 100.0f - GetSanity();
			else if (GetSanity() < 50.0f)
				fAmount = 90.0f - GetSanity();
			else if (GetSanity() < 75.0f)
				fAmount = 80.0f - GetSanity();
			else
				fAmount = 5.0f;
			break;

		case eLuxPlayerSanityBoost_DefaultSmall:
			if (GetSanity() < 25.0f)
				fAmount = 20.0f;
			else if (GetSanity() < 50.0f)
				fAmount = 15.0f;
			else if (GetSanity() < 75.0f)
				fAmount = 10.0f;
			else
				fAmount = 5.0f;
			break;

		default:
			float fFullEffectAtHealth = 
				gpBase->GetDifficulty() == eLuxDifficultyLevel_Hard ?	25.0f :
				gpBase->GetDifficulty() == eLuxDifficultyLevel_Easy ?	75.0f :
																		50.0f ;
			float	fScale = (100.0f - GetSanity()) / (100.0f - fFullEffectAtHealth);
					fScale = cMath::Clamp(fScale, 0.0f, 1.0f);

			fAmount = fScale * mpSanity->GetSanityAdd(aType);

			bUseEffect = fabsf(fAmount) >= mpSanity->GetSanityAddEffectThresh();
			break;
	}

	if(fAmount > 0.0f)
	{
		AddSanity(fAmount, bUseEffect);
	}
	else if (fAmount < 0.0f)
	{
		LowerSanity(fabsf(fAmount), bUseEffect);
	}
	else
	{
		return;
	}
}

//-----------------------------------------------------------------------

void cLuxPlayer::GiveSanityDamage(float afAmount)
{
	gpBase->mpHintHandler->Add("SanityHit", kTranslate("Hints", "SanityHit"), 0);

	LowerSanity(afAmount, true);

	mpSanity->StartHit();
}

//-----------------------------------------------------------------------

void cLuxPlayer::LowerSanity(float afAmount, bool abUseEffect)
{
	if(mfHealth <=0) return;

	afAmount *= cMath::Interpolate(mfFearOfDarkMinSanityMul,1.0f, 
		cMath::Clamp(mvFears[eLuxPlayerFear_Darkness]->GetFear(), 0.0f, 1.0f));

	mfSanity -= afAmount;
	if(mfSanity < 0)
	{
		mfSanity =0;
		mpInsanityCollapse->Start();
	}

	if(abUseEffect)
		mpSanity->SetSanityLost();
}

//-----------------------------------------------------------------------

void cLuxPlayer::Move(eCharDir aDir, float afMul)
{	
	if (mbFreeCameraActive)
	{
		if (aDir == eCharDir_Forward)
		{
			mfFreeCamForward += afMul;
		}
		else if (aDir == eCharDir_Right)
		{
			mfFreeCamRight += afMul;
		}

		return;
	}

	mbPressedMove = true;
	if(mvStates[mState]->OnMove(aDir, afMul))
	{
		if(mvMoveStates[mMoveState]->OnMove(aDir, afMul))
		{
			mpCharBody->Move(aDir, afMul);
		}
	}
}

//-----------------------------------------------------------------------

void cLuxPlayer::AddYaw(float afAmount)
{
	if (mbFreeCameraActive)
	{
		mpCamera->AddYaw(mpCamDirEffects->AddAndGetYawAdd(afAmount * 2.0f));
		return;
	}

	for (int i = 0; i < eLuxPlayerLookSpeedMul_LastEnum; i++)
		afAmount *= mvLookSpeedMuls[i];

	if(mvStates[mState]->OnAddYaw(afAmount))
	{
		if(mvMoveStates[mMoveState]->OnAddYaw(afAmount))
		{
			//must do like this or else limits will fail!
			mpCamera->AddYaw( mpCamDirEffects->AddAndGetYawAdd(afAmount * 2.0f) );
			mpCharBody->SetYaw(mpCamera->GetYaw());
		}
	}
}

void cLuxPlayer::AddPitch(float afAmount)
{
	if (mbFreeCameraActive)
	{
		mpCamera->AddPitch(mpCamDirEffects->AddAndGetPitchAdd(afAmount * 2.0f));
		return;
	}

	for (int i = 0; i < eLuxPlayerLookSpeedMul_LastEnum; i++)
		afAmount *= mvLookSpeedMuls[i];

	if(mvStates[mState]->OnAddPitch(afAmount))
	{
		if(mvMoveStates[mMoveState]->OnAddPitch(afAmount))
		{
			mpCamera->AddPitch( mpCamDirEffects->AddAndGetPitchAdd(afAmount * 2.0f) );
		}
	}
}

//-----------------------------------------------------------------------

void cLuxPlayer::SetLean(float afMul)
{
	if (mbLeanDisabled) return;
	mpLean->SetLean(afMul);
}

void cLuxPlayer::AddLean(float afAdd)
{
	mpLean->AddLean(afAdd);
}

//-----------------------------------------------------------------------

void cLuxPlayer::Scroll(float afAmount)
{
	mvStates[mState]->OnScroll(afAmount);
}

//-----------------------------------------------------------------------


void cLuxPlayer::DoAction(eLuxPlayerAction aAction, bool abPressed)
{
	if(mvStates[mState]->OnDoAction(aAction, abPressed))
	{
		if(aAction== eLuxPlayerAction_Lantern && abPressed)
		{
			mpLantern->SetActive(!mpLantern->IsActive(), true);
		}
	}
}

//-----------------------------------------------------------------------


void cLuxPlayer::Run(bool abPressed)
{
	if (abPressed && (mbRunDisabled || mpInsanityCollapse->IsActive())) 
		return;

	mbPressingRun = abPressed;

	if(mvStates[mState]->OnRun(abPressed))
	{
		mvMoveStates[mMoveState]->OnRun(abPressed);
	}
}

void cLuxPlayer::ResetRun()
{
	Run(false);
}

//-----------------------------------------------------------------------

void cLuxPlayer::Jump(bool abPressed)
{
	if(abPressed && (mbJumpDisabled || mpInsanityCollapse->IsActive()) ) return;

	mbPressingJump = abPressed;
	if(mvStates[mState]->OnJump(abPressed))
	{
		mvMoveStates[mMoveState]->OnJump(abPressed);
	}
}

//-----------------------------------------------------------------------

void cLuxPlayer::Crouch(bool abPressed)
{
	if (abPressed && (mbCrouchDisabled || mpInsanityCollapse->IsActive()))
		return;

	if (mvStates[mState]->OnCrouch(abPressed))
	{
		mvMoveStates[mMoveState]->OnCrouch(abPressed);
	}
}

//-----------------------------------------------------------------------

void cLuxPlayer::ChangeState(eLuxPlayerState aState)
{
	if(mState == aState) return;

	mvStates[mState]->OnLeaveState(aState);

	eLuxPlayerState prevState = mState;
	mState = aState;

	mvStates[mState]->SetPreviousState(prevState);
	mvStates[mState]->OnEnterState(prevState);
}

//-----------------------------------------------------------------------

void cLuxPlayer::ChangeMoveState(eLuxMoveState aState)
{
	if(mMoveState == aState) return;

	mvMoveStates[mMoveState]->OnLeaveState(aState);

	eLuxMoveState prevState = mMoveState;
	mMoveState = aState;

	mvMoveStates[mMoveState]->OnEnterState(prevState);
}

//-----------------------------------------------------------------------

void cLuxPlayer::MoveHeadPosAdd(eLuxHeadPosAdd aType, const cVector3f& avGoal, float afSpeed, float afSlowdownDist)
{
	mvHeadPosAdds[aType].mbMoving = true;
	mvHeadPosAdds[aType].mvMoveGoal = avGoal;
	mvHeadPosAdds[aType].mfMoveSpeed = afSpeed;
	mvHeadPosAdds[aType].mfMoveSlowDownDist = afSlowdownDist;
}

//-----------------------------------------------------------------------

void cLuxPlayer::PlaceAtStartNode(cLuxNode_PlayerStart *apNode)
{
	ChangeState(eLuxPlayerState_Normal);

	SetIsInWater(false);//Needs to rest this or else player will spalsh when walking on the ground.
	if(mpSpawnPS->IsActive())
		mpSpawnPS->RespawnAll(); //Needs to respawn all!

	mpCharBody->SetFeetPosition(apNode->GetPosition());
	mpCharBody->SetYaw(apNode->GetAngle());
	mpCamera->SetYaw(apNode->GetAngle());
	mpCamera->SetPitch(0);
	mpCharBody->Update(0.001f);
}

//-----------------------------------------------------------------------

void cLuxPlayer::SetHeadPosAdd(eLuxHeadPosAdd aType, const cVector3f& avVector)
{
	mvHeadPosAdds[aType].mvAdd = avVector;
}

const cVector3f& cLuxPlayer::GetHeadPosAdd(eLuxHeadPosAdd aType)
{
	return mvHeadPosAdds[aType].mvAdd;
}

//-----------------------------------------------------------------------

void cLuxPlayer::SetActive(bool abX)
{
	mbActive = abX;
}

//-----------------------------------------------------------------------

void cLuxPlayer::UpdateHealth(float afTimeStep)
{
	if (gpBase->GetDifficulty() != eLuxDifficultyLevel_Hard) return;
	
	//////////////////
	// Heal
	mbHealing = mfHealTo > mfHealth;
	if(mbHealing)
	{
		const float fT = cMath::Clamp(mfHealth / cMath::Max(mfHealTo, kEpsilonf), 0.0f, 1.0f);
		mfHealth += sinf(fT * kPif * 0.5f) * mfHealSpeed * afTimeStep;

		if (mfHealth >= mfHealTo) 
		{
			mfHealth = mfHealTo;
			gpBase->mpPlayer->GiveSanityBoost(eLuxPlayerSanityBoost_Healed);
		}
	}
	else
	{
		mfHealSpeed = 1.0f;
		mfHealTo = 0.0f;
	}

	//////////////////
	// Bleed TODO: CFG VARS!
	static float fBleedT = 0.0f;

	float fMinBleedHealth = 50.0f;
	if (mfHealth > fMinBleedHealth)
	{
		mlBleedBroadcasted = 0;
		mbBleedBroadcasted = false;
		fBleedT = 0.0f;
		return;
	}

	fBleedT += afTimeStep;

	const float fBleedInterval = 30.0f;
	if (fBleedT > fBleedInterval)
	{
		mbBleedBroadcasted = false;
		fBleedT = 0.0f;
	}

	// Broadcast
	int lMaxBleeds = 4;
	if (mfHealth < fMinBleedHealth &&
		mlBleedBroadcasted < lMaxBleeds &&
		!mbBleedBroadcasted)
	{
		if (cLuxMap* pMap = gpBase->mpMapHandler->GetCurrentMap())
		{
			pMap->BroadcastEnemyMessage(eLuxEnemyMessage_PlayerBleeding, false, 0, 0, 0, false, mpCharBody->GetFeetPosition());

			++mlBleedBroadcasted;
			mbBleedBroadcasted = true;
		}
	}
}

void cLuxPlayer::SetHealth(float afX)
{
	if(mfHealth <=0 && afX <= 0) return;

	mfHealth = afX;

	if(mfHealth <=0)
	{
		StartDeath(mDeathType);
	}
}

void cLuxPlayer::SetSanity(float afX)
{
	mfSanity = afX;
}

void cLuxPlayer::SetLampOil(float afX)
{
	mfLampOil = afX;
}

//-----------------------------------------------------------------------

void cLuxPlayer::AddHealth(float afX)
{
	if( (mfHealth >= 100 && afX>0) || mfHealth<0) return;
	
	mfHealth += afX;
	if(mfHealth > 100) mfHealth = 100;

	if(mfHealth <=0)
	{
		StartDeath(mDeathType);
	}
}

void cLuxPlayer::AddSanity(float afX, bool abShowEffect)
{
	if(mfSanity >= 100 && afX>0) return;

	if (afX > 0 && abShowEffect)
	{
		float fT = 1.0f + (4.0f * (1.0f - mfSanity * 0.01f));
		float fEffectLengthMul = cMath::Clamp(fT, 1.0f, 5.0f);
		gpBase->mpEffectHandler->GetSanityGainFlash()->Start(fEffectLengthMul);
	}

	mfSanity += afX;

	if(mfSanity > 100) mfSanity = 100;

	if(mfSanity < 0)
	{
		mfSanity = 0;
		mpInsanityCollapse->Start();
	}
}

void cLuxPlayer::AddLampOil(float afX)
{
	if(mfLampOil >= 100 && afX>0) return;

	mfLampOil += afX;
	if(mfLampOil > 100) mfLampOil = 100;
	if(mfLampOil < 0) mfLampOil = 0;
}

//-----------------------------------------------------------------------

void cLuxPlayer::AddTerrorEnemy(iLuxEnemy *apEnemy)
{
	m_setTerrorEnemies.insert(apEnemy);
}

void cLuxPlayer::RemoveTerrorEnemy(iLuxEnemy *apEnemy)
{
	m_setTerrorEnemies.erase(apEnemy);
}

void cLuxPlayer::ClearTerrorEnemies()
{
	m_setTerrorEnemies.clear();
}

void cLuxPlayer::StopTerrorSound()
{
	if(mpTerrorSound && gpBase->mpEngine->GetSound()->GetSoundHandler()->IsValid(mpTerrorSound, mlTerrorSoundID))
	{
		mpTerrorSound->Stop();
		mpTerrorSound = NULL;
		mlTerrorSoundID = -1;
	}
}

//-----------------------------------------------------------------------

void cLuxPlayer::SetFocusText(const tWString &asText)
{
	if(msFocusText == asText) return;

	msLastFocusText = msFocusText;
	msFocusText = asText;
}

//-----------------------------------------------------------------------

static const int glAimAssistPrio = 0;

void cLuxPlayer::SetAimAssistTarget(const cVector3f& avTarget)
{
	cLuxPlayerLookAt* pLookAt = GetHelperLookAt();

	if (pLookAt->IsActive() && pLookAt->GetPriority() != glAimAssistPrio)
	{
		ClearAimAssistTarget();
		return;
	}

	cCamera* pCam = GetCamera();

	cVector3f vGoalAngle = cMath::GetAngleFromPoints3D(pCam->GetPosition(), avTarget);
	float fPitchDist = cMath::Abs(cMath::GetAngleDistanceRad(pCam->GetPitch(), vGoalAngle.x));
	float fYawDist = cMath::Abs(cMath::GetAngleDistanceRad(pCam->GetYaw(), vGoalAngle.y));
	
	if (fPitchDist < 0.01f && fYawDist < 0.01f)
	{
		ClearAimAssistTarget();
		return;
	}

	pLookAt->SetTarget(avTarget, 3.0f, 1.5f, "", glAimAssistPrio);
	pLookAt->SetActive(true);

	SetLookSpeedMul(eLuxPlayerLookSpeedMul_AimAssist, 0.4f);

	mbAimAssistActive = true;
}

void cLuxPlayer::ClearAimAssistTarget()
{
	if (!mbAimAssistActive)
		return;

	cLuxPlayerLookAt* pLookAt = GetHelperLookAt();

	if (pLookAt->GetPriority() == glAimAssistPrio)
		pLookAt->SetActive(false);

	SetLookSpeedMul(eLuxPlayerLookSpeedMul_AimAssist, 1.0f);

	mbAimAssistActive = false;
}

//-----------------------------------------------------------------------

void cLuxPlayer::AddCoins(int alX)
{
	mlCoins += alX;
}

//-----------------------------------------------------------------------

void cLuxPlayer::SetRunDisabled(bool abX)
{
	if (mbRunDisabled == abX)
		return;

	mbRunDisabled = abX;

	if (abX) ResetRun();
}

//-----------------------------------------------------------------------

void cLuxPlayer::SetCurrentHandObjectDrawn(bool abX)
{
	cLuxInventory_Item *pItem = gpBase->mpInventory->GetEquippedHandItem();
	if(pItem == NULL) return;

	////////////////
	// Draw
    if(abX)
	{
		mpHands->SetActiveHandObject(pItem->GetSubType());
	}
	////////////////
	// Holster
	else
	{
		mpHands->SetActiveHandObject("");
	}
}

//-----------------------------------------------------------------------

void cLuxPlayer::FadeFOVMulTo(float afX, float afSpeed)
{
	mfFOVMulGoal = afX;
	mfFOVMulSpeed = afSpeed;
}

void cLuxPlayer::FadeMapTransitionFOVMulTo(float afX, float afFadeTime)
{
	mfMapTransFOVMulGoal = afX;
	mfMapTransFOVFadeTime = afFadeTime;
}

void cLuxPlayer::FadeUserFOVMulTo(float afX)
{
	mfUserFOVMulGoal = afX;
}

void cLuxPlayer::FadeMovementFOVMulTo(float afX, float afSpeed)
{
	mfMovementFOVMulGoal = afX;
	mfMovementFOVMulSpeed = afSpeed;
}

void cLuxPlayer::FadeAspectMulTo(float afX, float afSpeed)
{
	mfAspectMulGoal = afX;
	mfAspectMulSpeed = afSpeed;
}

void cLuxPlayer::FadeMovementAspectMulTo(float afX, float afSpeed)
{
	mfMovementAspectMulGoal = afX;
	mfMovementAspectMulSpeed = afSpeed;
}

void cLuxPlayer::FadeRollTo(float afX, float afSpeedMul, float afMaxSpeed)
{
	mfRollGoal = afX;
	mfRollSpeedMul = afSpeedMul;
	mfRollMaxSpeed = afMaxSpeed;
}

void cLuxPlayer::FadeLeanRollTo(float afX, float afSpeedMul, float afMaxSpeed)
{
	mfLeanRollGoal = afX;
	mfLeanRollSpeedMul = afSpeedMul;
	mfLeanRollMaxSpeed = afMaxSpeed;
}

void cLuxPlayer::SetRoll(float afX)
{
	mfRoll = afX;
	mfRollGoal = afX;
}

void cLuxPlayer::SetBobRoll(float afX)
{
	mfBobRollGoal = afX;
}

void cLuxPlayer::SetClimbRoll(float afX)
{
	mfClimbRollGoal = afX;
}

void cLuxPlayer::AddActionRoll(float afAmount, float afSpeed)
{
	mfActionRollGoal += cMath::ToRad(afAmount) * (cMath::RandRectl(1, 2) == 1 ? 1.0f : -1.0f);
	mfActionRollGoal = cMath::Clamp(mfActionRollGoal, -cMath::ToRad(15.0f), cMath::ToRad(15.0f));
	mfActionRollSpeed = afSpeed;
}

//-----------------------------------------------------------------------

bool cLuxPlayer::FallDamage(float afYSpeed, eLuxFallDamageType aType)
{
	if (GetNoFallDamage()) 
		return false;

	tString sSound = "";
	float fDamage = 0.0f;

	//Hard
	if (afYSpeed < -mfFallDamageSpeed_Max)
	{
		sSound = msFallDamageSound_Max;
		fDamage = mfFallDamage_Max;
	}

	//Medium
	else if (afYSpeed < -mfFallDamageSpeed_Med)
	{
		sSound = msFallDamageSound_Med;
		fDamage = mfFallDamage_Med;
	}

	//Light
	else if (afYSpeed < -mfFallDamageSpeed_Min)
	{
		sSound = msFallDamageSound_Min;
		fDamage = mfFallDamage_Min;
	}

	if (fDamage <= 0)
	{
		return false;
	}

	GiveDamage(fDamage, 100, eLuxDamageType_BloodSplat, false, false);
	gpBase->mpHelpFuncs->PlayGuiSoundData(sSound, eSoundEntryType_World, true);

	/* Ground
	 */
	if (aType == eLuxFallDamageType_Ground)
	{
		GetMoveStateData(eLuxMoveState_Normal)->SetBounceSizeMul(mfFallDamageBounceSizeMul);
		GetMoveStateData(eLuxMoveState_Normal)->SetBounceSpeedMul(mfFallDamageBounceSpeedMul);
	}

	/* Ladder
	 */
	else if (aType == eLuxFallDamageType_Ladder)
	{
		if (afYSpeed < -mfFallDamageSpeed_Max)
			return true;
	}

	return false;
}

//-----------------------------------------------------------------------

eLuxFocusIconStyle cLuxPlayer::StringToFocusIconStyle(const tString& asX)
{
	tString sLowCase = cString::ToLowerCase(asX);
	
	if (sLowCase == "default")
		return eLuxFocusIconStyle_Default;
	else if (sLowCase == "simple")
		return eLuxFocusIconStyle_Simple;
	else if (sLowCase == "modern")
		return eLuxFocusIconStyle_Modern;
	else
		Log("Error converting string to FocusIconStyle : '%s'\n", asX.c_str());

	return eLuxFocusIconStyle_Default;
}

tString cLuxPlayer::FocusIconStyleToString(eLuxFocusIconStyle aX)
{
	if (aX == eLuxFocusIconStyle_Default)
		return "Default";
	else if (aX == eLuxFocusIconStyle_Simple)
		return "Simple";
	else if (aX == eLuxFocusIconStyle_Modern)
		return "Modern";

	return "Default";
}

//-----------------------------------------------------------------------

bool cLuxPlayer::CanSeeEntity(iLuxEntity* apEntity)
{
	if (apEntity == NULL || mpCamera == NULL)
		return false;

	//////////////////////////////
	// Check active and render visibility
	if (!apEntity->IsActive())
		return false;

	cMeshEntity* pMeshEntity = apEntity->GetMeshEntity();
	if (pMeshEntity == NULL || !pMeshEntity->IsVisible())
		return false;

	cFrustum* pFrustum = mpCamera->GetFrustum();
	if (pFrustum == NULL)
		return false;

	//////////////////////////////
	// Frustum and rays
	const int lBodyCount = apEntity->GetBodyNum();
	const cVector3f vEye = mpCamera->GetEyePosition();

	const float fStartOffset = mpCharBody->GetSize().x * 0.75f;

	for (int i = 0; i < lBodyCount; ++i)
	{
		iPhysicsBody* pBody = apEntity->GetBody(i);
		if (pBody == NULL)
			continue;

		cBoundingVolume* pBV = pBody->GetBoundingVolume();
		if (pBV == NULL)
			continue;

		const eCollision frCollision = pFrustum->CollideBoundingVolume(pBV);

		if (frCollision == eCollision_Outside)
			continue;

		const cVector3f vTargetCenter = pBV->GetWorldCenter();
		cVector3f vRayDir = vTargetCenter - vEye;

		const float fDistance = vRayDir.Length();

		if (fDistance <= kEpsilonf)
			return true;

		vRayDir /= cVector3f(fDistance);

		////////////////////////////////
		// Offset from player

		const float fActualStartOffset = cMath::Min(fStartOffset, fDistance * 0.9f);
		const cVector3f vRayStart = vEye + vRayDir * fActualStartOffset;

		////////////////////////////////
		// Offset from body

		const cVector3f vHalfSize = pBV->GetSize() * 0.5f;

		const float fTargetRadius =
			cMath::Abs(vRayDir.x) * vHalfSize.x +
			cMath::Abs(vRayDir.y) * vHalfSize.y +
			cMath::Abs(vRayDir.z) * vHalfSize.z;

		const float fEndEpsilon = kEpsilonf*100.0f;

		const float fEndOffset = cMath::Min(fTargetRadius + fEndEpsilon, fDistance * 0.9f);

		const cVector3f vRayEnd = vTargetCenter - vRayDir * fEndOffset;

		/*Log("CanSeeEntity '%s': Body %d ray end=(%.3f, %.3f, %.3f), "
			"target radius=%.3f\n", apEntity->GetName().c_str(), i, vRayEnd.x,
																	vRayEnd.y,
																	vRayEnd.z, fTargetRadius);*/

		if (gpBase->mpMapHelper->CheckLineOfSight(vRayStart, vRayEnd, false))
		{
			return true;
		}
	}

	return false;
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// Free cam
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

void cLuxPlayer::SetFreeCamActive(bool abX)
{
	mbFreeCameraActive = abX;

	if (abX)
	{
		mpCharBody->SetCamera(NULL);
	}
	else
	{
		mpCharBody->SetCamera(mpCamera);
	}
}

//-----------------------------------------------------------------------

void cLuxPlayer::SetFreeCamSpeed(float afSpeed)
{
	Log("SetFreeCamSpeed(%f)\n", afSpeed);
	mfFreeCameraSpeed = afSpeed;
}

//-----------------------------------------------------------------------

void cLuxPlayer::SetLastInteractionData(const cVector3f& avPropPos)
{
	if (!mpCharBody) return;

	mbHasLastInteractionData = true;
	mvLastPlayerInteractedPropPosition = avPropPos;
	mvLastPlayerInteractionPosition = mpCharBody->GetFeetPosition();
}

//-----------------------------------------------------------------------

bool cLuxPlayer::GetIsInDarkness()
{
	if(mpHelperInDarkness)
		return mpHelperInDarkness->InDarkness();

	return false;
}

bool cLuxPlayer::GetHasLanternActive()
{
	if (mpLantern)
		return mpLantern->IsActive();
		
	return false;
}

//-----------------------------------------------------------------------

void cLuxPlayer::StartDeath(eLuxPlayerDeathType aType)
{
	mpDeath->Start(aType);
	mDeathType = eLuxPlayerDeathType_Normal;
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// PRIVATE METHODS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

bool cLuxPlayer::CanDrawCrossHair()
{
	if(gpBase->mpMessageHandler->IsChestMessageActive()) return false;
	if(mbScriptShowFocusIconAndCrossHair==false) return false;
	if(mbShowCrossHair==false && mState != eLuxPlayerState_UseItem)
	{
		if(mpEntityInFocus)
		{
			if(mpEntityInFocus->CanInteract(mpBodyInFocus) && mfCurrentFocusDistance <= mpEntityInFocus->GetMaxFocusDistance()) 
				return true;
			else
				return false;
		}
		else
		{
			return false;
		}
	}
	return true;
}

//-----------------------------------------------------------------------

void cLuxPlayer::DrawHud(float afFrameTime)
{
	cVector2f vSetSize = gpBase->mvHudVirtualCenterSize;

	/////////////////////////////////////////
	// Cross hair
	if(CanDrawCrossHair())
	{
        cGuiGfxElement *pCross	= mvStates[mState]->GetDefaultCrosshair();
        cGuiGfxElement *pGfx	= mvStates[mState]->GetCrosshair();
		
		///////////////////////
		// Scale item img if needed
		bool bCorrectScale = true;
		if (mState == eLuxPlayerState_UseItem)
		{
			bool bImgIsLegacy = cString::To8Char(pGfx->GetImage()->GetFullPath()).find("legacy") != std::string::npos;
			if (!gpBase->GetHudLegacy() && bImgIsLegacy)
				bCorrectScale = false;
		}

		float fCrosshairSizeMul = cMath::Min(1.0f, 2.0f - GetUserFOVMul());

		///////////////////////
		// Center dot
		cVector2f vCrossSize = 0;
		cVector3f vCrossFinalPos = 0;
		if (pCross)
		{
			vCrossSize = pCross->GetImageSize() * fCrosshairSizeMul;
			cVector2f vCrossPos = (vSetSize - vCrossSize) / 2.0f;
			
			vCrossFinalPos = cVector3f(vCrossPos.x, vCrossPos.y, 1);
		}
		
		///////////////////////
		// Additional graphic
		cVector3f vGfxFinalPos = 0;
		cVector2f vGfxSize = 0;
		if(pGfx)
		{
			vGfxSize = pGfx->GetImageSize() * fCrosshairSizeMul;
			if (!bCorrectScale) vGfxSize = vGfxSize * (2160.0f / 600.0f);
			
			cVector2f vGfxPos    = (vSetSize - vGfxSize)/2.0f;
			
			vGfxFinalPos   = cVector3f(vGfxPos.x,   vGfxPos.y,   1);
		}

		///////////////////////
		// Head movement compensation
		if (GetCompensateCrosshair())
		{
			cVector3f vCrossCompensation =
				GetHeadPosAdd(eLuxHeadPosAdd_ScreenShake) +
				GetHeadPosAdd(eLuxHeadPosAdd_Bob) +
				GetHeadPosAdd(eLuxHeadPosAdd_Sway);

			float fX = gpBase->mvHudVirtualCenterSize.x * 0.05f;
			vCrossCompensation.x *= fX;
			vCrossCompensation.y *= fX;

			if (pCross)
			{
				vCrossFinalPos.x -= vCrossCompensation.x;
				vCrossFinalPos.y += vCrossCompensation.y;
			}
			
			if (pGfx)
			{
				vGfxFinalPos.x -= vCrossCompensation.x;
				vGfxFinalPos.y += vCrossCompensation.y;
			}
		}

		///////////////////////
		// Draw
		switch (GetFocusIconStyle())
		{
		//Draw dot & offset graphic
		case eLuxFocusIconStyle_Modern:
		{	
			iLuxPlayerState* pState = mvStates[mState];

			cVector2f vOffset = pState->GetModernCrosshairOffset(pState->GetFocusCrosshairType());
			vGfxFinalPos = cVector3f(vGfxFinalPos.x + vOffset.x, vGfxFinalPos.y + vOffset.y, vGfxFinalPos.z);

			if (pGfx && pState->OnDrawCrossHair(pGfx, vGfxFinalPos, vGfxSize))
			{	
				if(pCross && (pCross != pGfx))
				gpBase->mpGameHudSet->DrawGfx(pCross, vCrossFinalPos, vCrossSize, cColor(1, 1));
				gpBase->mpGameHudSet->DrawGfx(pGfx, vGfxFinalPos, vGfxSize, cColor(1, 1));
			}
			break;
		}
		// Draw graphic only
		default:
			if (pGfx && mvStates[mState]->OnDrawCrossHair(pGfx, vGfxFinalPos, vGfxSize))
			{
				gpBase->mpGameHudSet->DrawGfx(pGfx, vGfxFinalPos, vGfxSize, cColor(1, 1));
			}
			break;
		}

	}
	
	/////////////////////////////////////////
	// Focus text
	float fFocusTextX = gpBase->mvHudVirtualCenterSize.x / 2;
	float fFocusTextY = mfFocusTextY;
	iFontData* pFont = mpFocusFont;
	cColor cCol = mFocusTextColor;
	cCol.a = mfFocusTextAlpha;

	if(msFocusText != _W(""))
	{
		tWStringVec vRows;
		pFont->GetWordWrapRows(mfFocusTextMaxWidth, mvFocusFontSize.x, mvFocusFontSize.y, msFocusText,&vRows);
        
		for(size_t i=0; i<vRows.size(); ++i)
		{
			
			gpBase->mpGameHudSet->DrawFont(vRows[i], pFont,cVector3f(fFocusTextX, fFocusTextY + i * (mvFocusFontSize.y + mfFocusTextPadY) ,1),mvFocusFontSize, cCol, eFontAlign_Center);
		}
	}
	else if(mfFocusTextAlpha >0)
	{
		tWStringVec vRows;
		pFont->GetWordWrapRows(mfFocusTextMaxWidth, mvFocusFontSize.x, mvFocusFontSize.y, msLastFocusText,&vRows);

		for(size_t i=0; i<vRows.size(); ++i)
			gpBase->mpGameHudSet->DrawFont(vRows[i], pFont,cVector3f(fFocusTextX, fFocusTextY + i * (mvFocusFontSize.y + mfFocusTextPadY),1), mvFocusFontSize, cCol, eFontAlign_Center);
	}
}

//-----------------------------------------------------------------------

void cLuxPlayer::RunHelperMessage(eUpdateableMessage aMessage, float afX)
{
	for(size_t i=0; i<mvHelpers.size(); ++i)
	{
		iLuxPlayerHelper *pHelper = mvHelpers[i];
		pHelper->RunMessage(aMessage, afX);
	}
}

//-----------------------------------------------------------------------

void cLuxPlayer::RunHelperLuxMessage(eLuxUpdateableMessage aMessage, void *apData)
{
	for(size_t i=0; i<mvHelpers.size(); ++i)
	{
		iLuxPlayerHelper *pHelper = mvHelpers[i];
		pHelper->LuxRunMessage(aMessage, apData);
	}
}

//-----------------------------------------------------------------------

void cLuxPlayer::UpdateHeadPosAdd(float afTimeStep)
{
	cVector3f vAdd = mvCameraPosAdd;

	for (size_t i = 0; i < mvHeadPosAdds.size(); ++i)
	{
		cLuxHeadPosAdd* pPosAdd = &mvHeadPosAdds[i];

		if (pPosAdd->mbMoving)
		{
			cVector3f vDir = pPosAdd->mvMoveGoal - pPosAdd->mvAdd;
			float fDist = vDir.Length();

			if (fDist < pPosAdd->mfMoveSlowDownDist)
			{
				float t = (pPosAdd->mfMoveSpeed * afTimeStep) / pPosAdd->mfMoveSlowDownDist;
				t = t > 1.0f ? 1.0f : t;

				pPosAdd->mvAdd = pPosAdd->mvAdd * (1.0f - t) + pPosAdd->mvMoveGoal * t;

				if (fDist < 0.0001f)
				{
					pPosAdd->mbMoving = false;
					pPosAdd->mvAdd = pPosAdd->mvMoveGoal;
				}
			}
			else
			{
				vDir = vDir / fDist;
				pPosAdd->mvAdd += vDir * pPosAdd->mfMoveSpeed * afTimeStep;
			}
		}

		vAdd += pPosAdd->mvAdd;
	}

	mvHeadPosAddSum = vAdd - mvCameraPosAdd;

	mpCharBody->SetCameraPosAdd(vAdd);
}
//-----------------------------------------------------------------------

void cLuxPlayer::UpdateCamera(float afTimeStep)
{
	if (mbFreeCameraActive)
	{
		mpCamera->MoveForward(mfFreeCameraSpeed * mfFreeCamForward * afTimeStep);
		mpCamera->MoveRight(mfFreeCameraSpeed * mfFreeCamRight * afTimeStep);

		mfFreeCamForward = 0.0f;
		mfFreeCamRight = 0.0f;
		return;
	}

	////////////////
	// FOV
	if(mfFOVMul != mfFOVMulGoal)
	{
		float fT = 1.0f - expf(-mfFOVMulSpeed * afTimeStep);
		mfFOVMul += (mfFOVMulGoal - mfFOVMul) * fT;
		
		if(cMath::Abs(mfFOVMulGoal - mfFOVMul) < kEpsilonf)
			mfFOVMul = mfFOVMulGoal;

	}

	////////////////
	// FOV (MAP TRANS.)
	if (mfMapTransFOVMul != mfMapTransFOVMulGoal)
	{
		float fT = 1.0f - expf(-afTimeStep / mfMapTransFOVFadeTime);
		mfMapTransFOVMul += (mfMapTransFOVMulGoal - mfMapTransFOVMul) * fT;

		if (cMath::Abs(mfMapTransFOVMulGoal - mfMapTransFOVMul) < kEpsilonf)
		{
			mfMapTransFOVMul = mfMapTransFOVMulGoal;
			mfMapTransFOVMulGoal = 1.0f;
		}

	}

	////////////////
	// FOV (USER)
	if(mfUserFOVMul != mfUserFOVMulGoal)
	{
		float fT = 1.0f - expf(-5.0f * afTimeStep);
		mfUserFOVMul += (mfUserFOVMulGoal - mfUserFOVMul) * fT;

		if (cMath::Abs(mfUserFOVMulGoal - mfUserFOVMul) < kEpsilonf)
			mfUserFOVMul = mfUserFOVMulGoal;
	}

	////////////////
	// FOV (MOVEMENT)
	if (mfMovementFOVMul != mfMovementFOVMulGoal)
	{
		float fT = 1.0f - expf(-mfMovementFOVMulSpeed * afTimeStep);
		mfMovementFOVMul += (mfMovementFOVMulGoal - mfMovementFOVMul) * fT;

		if (cMath::Abs(mfMovementFOVMulGoal - mfMovementFOVMul) < kEpsilonf)
			mfMovementFOVMul = mfMovementFOVMulGoal;
	}

	const float fNewFOV = mfFOV * mfFOVMul * mfMovementFOVMul * mfUserFOVMul * mfMapTransFOVMul;

	if (mpCamera->GetFOV() != fNewFOV)
	{
		mpCamera->SetFOV(fNewFOV);
	}

	////////////////
	// Aspect
	if(mfAspectMul != mfAspectMulGoal)
	{
		float fT = 1.0f - expf(-mfAspectMulSpeed * afTimeStep);
		mfAspectMul += (mfAspectMulGoal - mfAspectMul) * fT;
		
		if(cMath::Abs(mfAspectMulGoal - mfAspectMul) < kEpsilonf) mfAspectMul = mfAspectMulGoal;

		mpCamera->SetAspect(mfAspect * mfAspectMul * mfMovementAspectMul);
	}

	////////////////
	// Aspect (MOVEMENT)
	if (mfMovementAspectMul != mfMovementAspectMulGoal)
	{
		float fT = 1.0f - expf(-mfMovementAspectMulSpeed * afTimeStep);
		mfMovementAspectMul += (mfMovementAspectMulGoal - mfMovementAspectMul) * fT;

		if (cMath::Abs(mfMovementAspectMulGoal - mfMovementAspectMul) < kEpsilonf) mfMovementAspectMul = mfMovementAspectMulGoal;

		mpCamera->SetAspect(mfAspect * mfAspectMul * mfMovementAspectMul);
	}

	bool bUpdatedRoll = false;
	////////////////
	// Roll
	if(mfRoll != mfRollGoal)
	{
		float fDiff = mfRollGoal - mfRoll;
		float fSpeed = fDiff * mfRollSpeedMul;

		if (fSpeed > mfRollMaxSpeed) fSpeed = mfRollMaxSpeed;
		if (fSpeed < -mfRollMaxSpeed) fSpeed = -mfRollMaxSpeed;

		float fMove = fSpeed * afTimeStep;

		if (cMath::Abs(fMove) >= cMath::Abs(fDiff))
			mfRoll = mfRollGoal;
		else
			mfRoll += fMove;

		if (cMath::Abs(mfRollGoal - mfRoll) < kEpsilonf)
			mfRoll = mfRollGoal;

		bUpdatedRoll = true;
	}

	////////////////
	// Lean Roll
	if(mfLeanRoll != mfLeanRollGoal)
	{
		float fDiff = mfLeanRollGoal - mfLeanRoll;
		float fSpeed = fDiff * mfLeanRollSpeedMul;

		fSpeed *= 1.0f - 0.9f * cMath::Abs(fDiff);

		if (fSpeed > mfLeanRollMaxSpeed) fSpeed = mfLeanRollMaxSpeed;
		if (fSpeed < -mfLeanRollMaxSpeed) fSpeed = -mfLeanRollMaxSpeed;

		float fMove = fSpeed * afTimeStep;

		if (cMath::Abs(fMove) >= cMath::Abs(fDiff))
			mfLeanRoll = mfLeanRollGoal;
		else
			mfLeanRoll += fMove;

		if (cMath::Abs(mfLeanRollGoal - mfLeanRoll) < kEpsilonf)
			mfLeanRoll = mfLeanRollGoal;

		bUpdatedRoll = true;
	}

	////////////////
	// Bob Roll
	if (mfBobRoll != mfBobRollGoal)
	{
		float fT = 1.0f - expf(-afTimeStep);
		mfBobRoll += (mfBobRollGoal - mfBobRoll) * fT;

		if (cMath::Abs(mfBobRollGoal - mfBobRoll) < kEpsilonf)
			mfBobRoll = mfBobRollGoal;

		bUpdatedRoll = true;
	}

	////////////////
	// Climb Roll (ladder)
	if (mfClimbRoll != mfClimbRollGoal)
	{
		float fT = 1.0f - expf(-afTimeStep);
		mfClimbRoll += (mfClimbRollGoal - mfClimbRoll) * fT;
		
		if (cMath::Abs(mfClimbRollGoal - mfClimbRoll) < kEpsilonf)
			mfClimbRoll = mfClimbRollGoal;

		bUpdatedRoll = true;
	}

	///////////////
	// Action Roll
	if (cMath::Abs(mfActionRoll) > kEpsilonf || cMath::Abs(mfActionRollGoal) > kEpsilonf)
	{
		const float fMaxRoll = cMath::ToRad(15.0f);

		const float fProgress = cMath::Clamp(cMath::Abs(mfActionRoll) / fMaxRoll, 0.0f, 1.0f);
		float fSpeedMul = 0.01f + 0.99f * (fProgress * (3.0f - 2.0f * fProgress));
		const float fMove = cMath::ToRad(mfActionRollSpeed) * fSpeedMul * afTimeStep;
		const float fDiff = mfActionRollGoal - mfActionRoll;

		if (cMath::Abs(fDiff) <= fMove)
		{
			mfActionRoll = mfActionRollGoal;

			if (cMath::Abs(mfActionRollGoal) > kEpsilonf)
				mfActionRollGoal = 0.0f;
		}
		else
		{
			mfActionRoll += (fDiff > 0.0f ? fMove : -fMove);
		}

		bUpdatedRoll = true;
	}

	if (bUpdatedRoll)
		mpCamera->SetRoll(mfRoll + mfLeanRoll + mfBobRoll + mfClimbRoll + mfActionRoll);

	////////////////
	// Cam pos
	if(mvCamAnimPos != mvCamAnimPosGoal)
	{
		cVector3f vDir = mvCamAnimPosGoal - mvCamAnimPos;
		float fDistance = vDir.Length();

		if (fDistance > 0.0f)
		{
			float fSpeed = fDistance * mfCamAnimPosSpeedMul;
			if (fSpeed > mfCamAnimPosMaxSpeed)
				fSpeed = mfCamAnimPosMaxSpeed;

			vDir.Normalize();

			float fMove = fSpeed * afTimeStep * 60.0f;

			if (fMove > fDistance) fMove = fDistance;

			mvCamAnimPos += vDir * fMove;
		}
	}
}

//-----------------------------------------------------------------------

void cLuxPlayer::UpdateTerror(float afTimeStep)
{
	const bool bTerrorEnemies = !m_setTerrorEnemies.empty();

	/* Gameplay terror
	 */
	if(m_setTerrorEnemies.empty() || IsDead())
	{
		mfTerror -= mfTerrorDecSpeed * afTimeStep;
		if(mfTerror < 0) mfTerror =0;
	}
	else
	{
		mfTerror += mfTerrorIncSpeed * afTimeStep;;
		if(mfTerror > 1) mfTerror = 1;
	}

	/* Check if enemies allow terror sound
	 */
	if (bTerrorEnemies)
	{
		mbTerrorSoundAllowed = false;

		for (tLuxEnemySetIt it = m_setTerrorEnemies.begin();
			it != m_setTerrorEnemies.end(); ++it)
		{
			iLuxEnemy* pEnemy = *it;

			if (pEnemy && pEnemy->GetTerrorEnabled())
			{
				mbTerrorSoundAllowed = true;
				break;
			}
		}
	}

	cSoundHandler *pSoundHandler = gpBase->mpEngine->GetSound()->GetSoundHandler();

	if(mfTerror > 0 && mbTerrorSoundAllowed)
	{
		if(mpTerrorSound == NULL)
		{
			mpTerrorSound = pSoundHandler->PlayGui(msTerrorSound, false, true,1.0f);
			if(mpTerrorSound)
			{
				mpTerrorSound->SetVolumeMul(0.0f);
				mlTerrorSoundID = mpTerrorSound->GetId();
			}
		}
	}
	if(mpTerrorSound && pSoundHandler->IsValid(mpTerrorSound, mlTerrorSoundID))
	{
		if (!mbTerrorSoundAllowed || mfTerror <= 0)
		{
			mpTerrorSound->GetChannel()->Stop();
			mpTerrorSound = NULL;
			mlTerrorSoundID = -1;
		}
		else
		{
			mpTerrorSound->SetVolumeMul(mfTerror);
		}
	}
}

//-----------------------------------------------------------------------

void cLuxPlayer::SpinHead(float afSpeed)
{
	cVector2f vDir(cMath::RandRectf(-1, 1), cMath::RandRectf(0, 0.5f));
	if (vDir.x == 0 && vDir.y == 0) vDir.x = 1;
	else vDir.Normalize();

	mvHeadSpinSpeed = vDir * afSpeed;
	mvHeadSpinFwSpeed = mvHeadSpinSpeed;
	mvHeadSpinBwSpeed = cVector2f(-mvHeadSpinSpeed.x, -mvHeadSpinSpeed.y);
}

void cLuxPlayer::UpdateHeadSpin(float afTimeStep)
{
	const float fDamping = 10.0f;
	const float fHalfLenSq = 0.25f * mvHeadSpinSpeed.SqrLength();

	if (mvHeadSpinFwSpeed.SqrLength() > kEpsilonf)
	{
		mpCamera->AddPitch(mvHeadSpinFwSpeed.y * afTimeStep);
		mpCamera->AddYaw(mvHeadSpinFwSpeed.x * afTimeStep);
		mpCharBody->SetYaw(mpCamera->GetYaw());

		mvHeadSpinFwSpeed *= std::exp(-fDamping * afTimeStep);
		if (mvHeadSpinFwSpeed.SqrLength() <= fHalfLenSq)
			mvHeadSpinFwSpeed = cVector2f(0, 0);
	}
	else if (mvHeadSpinBwSpeed.SqrLength() > kEpsilonf)
	{
		mpCamera->AddPitch(mvHeadSpinBwSpeed.y * afTimeStep);
		mpCamera->AddYaw(mvHeadSpinBwSpeed.x * afTimeStep);
		mpCharBody->SetYaw(mpCamera->GetYaw());

		mvHeadSpinBwSpeed *= std::exp(-fDamping * afTimeStep);
	}
}

//-----------------------------------------------------------------------

iLuxPlayerFear* cLuxPlayer::CreateFear(eLuxPlayerFear aType)
{
	switch (aType)
	{
	case eLuxPlayerFear_Darkness:
		return hplNew(cLuxPlayerFear_Darkness, (this));
	}

	Error("Could not create player fear. Unknown fear type!\n");
	return NULL;
}

//-----------------------------------------------------------------------

void cLuxPlayer::UpdateFocusText(float afTimeStep)
{
	if(	gpBase->mpMessageHandler->IsChestMessageActive() || 
		//gpBase->mpMessageHandler->IsMessageActive() || <- this interfeere with signs and stuff so not a good thing to have!
		msFocusText == _W(""))
	{
		mfFocusTextAlpha -= afTimeStep*2.0f;
		if(mfFocusTextAlpha < 0.0f) mfFocusTextAlpha =0;
	}
	else
	{
		mfFocusTextAlpha += afTimeStep*2.0f;
		if(mfFocusTextAlpha > 1.0f) mfFocusTextAlpha =1;
	}
}

//-----------------------------------------------------------------------

void cLuxPlayer::UpdateAvgSpeed(float afTimeStep)
{
	float fSpeed = mpCharBody->GetVelocity(afTimeStep).Length();
	mlstPrevSpeeds.push_back(fSpeed);
	if((int)mlstPrevSpeeds.size() > mlMaxPrevSpeeds) mlstPrevSpeeds.pop_front();

	mfAvgSpeed = 0;
	std::list<float>::iterator it = mlstPrevSpeeds.begin();
	for(; it != mlstPrevSpeeds.end(); ++it)
	{
		mfAvgSpeed += *it;
	}
	mfAvgSpeed /= (float)mlstPrevSpeeds.size();
}

//-----------------------------------------------------------------------

void cLuxPlayer::CreateCharacterBody(iPhysicsWorld *apPhysicsWorld)
{
	mpCharBody = apPhysicsWorld->CreateCharacterBody("Player",mvBodySize);
	
	//TODO: Use config here.
	mpCharBody->SetCustomGravity(	gpBase->mpGameCfg->GetVector3f("Player_Body","GravityForce",0) );
	mpCharBody->SetCustomGravityActive(true);
	mpCharBody->SetMass(mfDefaultMass);

	mpCharBody->SetMaxNoSlideSlopeAngle(cMath::ToRad(gpBase->mpGameCfg->GetFloat("Player_Body","MaxNoSlideSlopeAngle",0) ) );
	mpCharBody->SetMaxPushMass(			gpBase->mpGameCfg->GetFloat("Player_Body","MaxPushMass",0) );
	mpCharBody->SetPushForce(			gpBase->mpGameCfg->GetFloat("Player_Body","PushForce",0) );
	mpCharBody->SetCharacterMaxPushMass(gpBase->mpGameCfg->GetFloat("Player_Body","CharacterMaxPushMass",0) );
	mpCharBody->SetCharacterPushForce(	gpBase->mpGameCfg->GetFloat("Player_Body","CharacterPushForce",0) );
	mpCharBody->SetMaxStepSize(			gpBase->mpGameCfg->GetFloat("Player_Body","MaxStepSize",0) );
	mpCharBody->SetStepClimbSpeed(		gpBase->mpGameCfg->GetFloat("Player_Body","StepClimbSpeed",0) );
	
	mpCharBody->SetCamera(mpCamera);
	mpCharBody->SetCameraPosAdd(mvCameraPosAdd);

	float fCameraSmoothing = gpBase->mpGameCfg->GetFloat("Player_Body", "CameraSmoothSpeed", -1.0f);
	
	if (fCameraSmoothing < 0)
		fCameraSmoothing = (float)gpBase->mpGameCfg->GetInt("Player_Body", "CameraSmoothPosNum", 0);

	mpCharBody->SetCameraSmoothSpeed(fCameraSmoothing);

	//Create crouch extra
	mpCharBody->AddExtraSize(mvBodyCrouchSize);

	//temp placement!
	mpCharBody->SetFeetPosition(cVector3f(8.5f, 5.2f, 9.25f));
	mpCharBody->Update(0.001f);

	//mpCharBody->SetActive(false);
}


//-----------------------------------------------------------------------



