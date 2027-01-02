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

#include "LuxPlayerState_Ladder.h"

#include "LuxPlayer.h"
#include "LuxArea_Ladder.h"
#include "LuxMoveState_Normal.h"
#include "LuxHelpFuncs.h"
#include "LuxMapHandler.h"
#include "LuxMap.h"
#include "LuxPlayerHelpers.h"


//////////////////////////////////////////////////////////////////////////
// CONSTRUCTORS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

cLuxPlayerState_Ladder::cLuxPlayerState_Ladder(cLuxPlayer *apPlayer) : iLuxPlayerState(apPlayer, eLuxPlayerState_Ladder)
{
	mpLadder = NULL;

	mfUpSpeed = gpBase->mpGameCfg->GetFloat("Player_Ladder","UpSpeed",0);
	mfDownSpeed = gpBase->mpGameCfg->GetFloat("Player_Ladder","DownSpeed",0);
	mfUpSpeedAcceleration = gpBase->mpGameCfg->GetFloat("Player_Ladder", "UpSpeedAcceleration", 0);
	mfUpSpeedDeacceleration = gpBase->mpGameCfg->GetFloat("Player_Ladder", "UpSpeedDeceleration", 0);

	mfDownSpeedAcceleration = gpBase->mpGameCfg->GetFloat("Player_Ladder", "DownSpeedAcceleration", 0);
	mfDownSpeedDeacceleration = gpBase->mpGameCfg->GetFloat("Player_Ladder", "DownSpeedDeceleration", 0);

	mfStepLength = gpBase->mpGameCfg->GetFloat("Player_Ladder","StepLength",0);

	mfStepCount =0;

	mfVerticalSpeed =0;

	mfMoveMul = 0;

	mlState =0;

	mfClimbRollCount = 0;

	mvAttachStartPos	= 0;
	mvAttachEndPos		= 0;
	mfAttachTotalTime	= 0;
	mvAttachStartRot	= 0;
	mvAttachEndRot		= 0;
}

//-----------------------------------------------------------------------

cLuxPlayerState_Ladder::~cLuxPlayerState_Ladder()
{
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// PUBLIC METHODS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

void cLuxPlayerState_Ladder::OnEnterState(eLuxPlayerState aPrevState)
{

	/////////////////////////////////////
	// Load the data
	mpLadder = cLuxPlayerStateVars::mpLadder;
	mvStartPosition = cLuxPlayerStateVars::mvLadderStartPos;

	/////////////////////////////////////
	// Get data
	iCharacterBody* pCharBody = mpPlayer->GetCharacterBody();

	/////////////////////////////////////
	// Set up player
	mpPlayer->ChangeMoveState(eLuxMoveState_Normal);
	pCharBody->SetGravityActive(false);
	pCharBody->SetTestCollision(false);
	pCharBody->StopMovement();
	pCharBody->ResetClimbing();

	cLuxMoveState_Normal* pMoveState = static_cast<cLuxMoveState_Normal*>(mpPlayer->GetMoveStateData(eLuxMoveState_Normal));
	pMoveState->SetCrouch(false);
	pMoveState->ResetJumping();

	/////////////////////////////////////
	// Holster lantern
	mbLanternDrawn = mpPlayer->GetHelperLantern()->IsActive();
	mpPlayer->GetHelperLantern()->SetActive(false, true, true, false);

	///////////////////////////////////////
	// Set up variables
	mlState = 0;
	mfStepCount = 0;
	mbPlayedSound = false;
	mfMoveMul = 0;
	mfClimbRollCount = 0;
	mfVerticalSpeed = 0;

	///////////////////////////////////////
	// Save pitch limits
	mfPitchMinLimit = mpPlayer->GetCamera()->GetPitchMinLimit();
	mfPitchMaxLimit = mpPlayer->GetCamera()->GetPitchMaxLimit();

	/////////////////////////////////////		
	//Different time if player is above the ladder.
	float fTime = 0.5f;
	if (mpPlayer->GetCharacterBody()->GetPosition().y > mpLadder->GetMaxY()) fTime = 1.2f;

	mfTimeCount = fTime;

	/////////////////////////////////////
	//Get the goal position and then add used to get there
	mvGoalPos = mvStartPosition;
	mvPosAdd = (mvGoalPos - mpPlayer->GetCharacterBody()->GetPosition()) / fTime; //needed?

	mvCharPosition = mpPlayer->GetCharacterBody()->GetPosition();

	/////////////////////////////////////
	//Get the goal rotation and the add to get there.
	mvGoalRot.x = 0;
	mvGoalRot.y = mpLadder->GetStartRotation().y;

	cVector3f vStartRot;
	vStartRot.x = mpPlayer->GetCamera()->GetPitch();
	vStartRot.y = mpPlayer->GetCamera()->GetYaw();

	mvRotAdd.x = cMath::GetAngleDistance(vStartRot.x, mvGoalRot.x, k2Pif) / fTime;
	mvRotAdd.y = cMath::GetAngleDistance(vStartRot.y, mvGoalRot.y, k2Pif) / fTime;

	/////////////////////////////////////
	// Play attach sound
	PlaySound("attach");

	/////////////////////////////////////
	//For smoothing
	//time
	mfAttachTotalTime = fTime;

	//body
	mvAttachStartPos = mvCharPosition;
	mvAttachEndPos = mvGoalPos;

	//cam
	mvAttachStartRot.x = vStartRot.x;
	mvAttachStartRot.y = vStartRot.y;
	mvAttachEndRot.x = mvAttachStartRot.x + mvRotAdd.x * mfAttachTotalTime;
	mvAttachEndRot.y = mvAttachStartRot.y + mvRotAdd.y * mfAttachTotalTime;
}

//-----------------------------------------------------------------------

void cLuxPlayerState_Ladder::OnLeaveState(eLuxPlayerState aNewState)
{
	//////////////////////////////
	//Reset variables
	// Need to so pointer exists! (as this might be on leave!)
	if (mpPlayer->GetCharacterBody())
	{
		mpPlayer->GetCharacterBody()->SetGravityActive(true);
		mpPlayer->GetCharacterBody()->SetTestCollision(true);
	}

	mpPlayer->GetCamera()->SetPitchLimits(mfPitchMinLimit, mfPitchMaxLimit);
	mpPlayer->GetCamera()->SetYawLimits(0, 0);
	mpPlayer->SetClimbRoll(0);

	mfVerticalSpeed = 0.0f;
	mfClimbRollCount = 0.0f;

	/////////////////////////////////////
	// Draw lantern if it was before
	if(mbLanternDrawn)
		mpPlayer->GetHelperLantern()->SetActive(true, true, true, false);
}

//-----------------------------------------------------------------------

void cLuxPlayerState_Ladder::Update(float afTimeStep)
{
	iCharacterBody* pCharBody = mpPlayer->GetCharacterBody();
	cCamera* pCam = mpPlayer->GetCamera();

	//////////////////////////////////
	// Attach To Ladder
	if (mlState == 0)
	{
		mfTimeCount -= afTimeStep;
		if (mfTimeCount < 0.0f) mfTimeCount = 0.0f;

		//Body
		float fT = 1.0f - (mfTimeCount / mfAttachTotalTime);
		fT = fT < 0.0f ? 0.0f : (fT > 1.0f ? 1.0f : fT);
		float fEase = fT * fT * fT * (fT * (fT * 6 - 15) + 10);
		cVector3f newPos = mvAttachStartPos + (mvAttachEndPos - mvAttachStartPos) * fEase;
		pCharBody->SetPosition(newPos);
		mvCharPosition = pCharBody->GetPosition();

		//Cam
		float fNewPitch = mvAttachStartRot.x + (mvAttachEndRot.x - mvAttachStartRot.x) * fEase;
		float fNewYaw = mvAttachStartRot.y + (mvAttachEndRot.y - mvAttachStartRot.y) * fEase;

		pCam->SetPitch(fNewPitch);
		pCam->SetYaw(fNewYaw);
		pCharBody->SetYaw(fNewYaw);

		if (mfTimeCount <= 0)
		{
			mpPlayer->GetCharacterBody()->SetTestCollision(true);

			////////////////////////////
			//Set turn head limits
			SetupHeadTurnLimits();

			mlState++;
		}
	}
	//////////////////////////////////
	// Move On Ladder
	else if (mlState == 1)
	{
		///////////////////////////////////
		// Update position
		mvCharPosition = pCharBody->GetPosition();

		float fTargetSpeed = 0.0f;

		//Up
		if (mfMoveMul > 0)
		{
			fTargetSpeed = mfMoveMul * mfUpSpeed;

			if (mfStepCount < 0) mfStepCount = 0;
		}
		// Moving down
		else if (mfMoveMul < 0)
		{
			fTargetSpeed = mfMoveMul * mfDownSpeed;

			if (mfStepCount > 0) mfStepCount = 0;
		}
		//Still
		else
		{
			if (!mbPlayedSound)
			{
				if (mfStepCount > 0) PlaySound("up");
				if (mfStepCount < 0) PlaySound("down");
			}

			fTargetSpeed = 0.0f;
			mfStepCount = 0;
			mbPlayedSound = false;
		}


		/////////////////////////////////
		//Check collision
		if (pCharBody->CheckCharacterFits(mvCharPosition, false, 0, NULL, kEpsilonf) == false)
		{
			mfVerticalSpeed = 0.0f;
			mfMoveMul = 0;
			return;
		}

		/////////////////////////////////
		//Check if climb sound should be played.
		if (mfMoveMul > 0)
		{
			mfStepCount += mfMoveMul * mfUpSpeed * afTimeStep;
			if (mfStepCount >= mfStepLength)
			{
				mfStepCount = 0;
				PlaySound("up");
				mbPlayedSound = true;
			}
		}
		else if (mfMoveMul < 0)
		{
			mfStepCount += mfMoveMul * mfDownSpeed * afTimeStep;
			if (mfStepCount <= -mfStepLength)
			{
				mfStepCount = 0;
				PlaySound("down");
				mbPlayedSound = true;
			}
		}

		//////////////////////////////////
		// Oscillate player speed
		float fStepPhase = fabs(mfStepCount) / mfStepLength; // 0.0 to 1.0
		float fSpeedMultiplier = 0.01f + 0.99f * pow(sin(fStepPhase * kPif), 5.0f);
		float fAdjustedVerticalSpeed = mfVerticalSpeed * fSpeedMultiplier;
		mvCharPosition.y += fAdjustedVerticalSpeed * afTimeStep;

		//////////////////////////////////
		// Climb head lean
		float fNormSpeed = fabs(mfVerticalSpeed) / mfUpSpeed;
		const float fClimbFreq = (mfUpSpeed / mfStepLength) * 0.5f;

		mfClimbRollCount += (fabs(mfVerticalSpeed) / mfUpSpeed) * fClimbFreq * afTimeStep * k2Pif;
		mfClimbRollCount = fmodf(mfClimbRollCount, k2Pif);

		mpPlayer->SetClimbRoll(sin(mfClimbRollCount) * 0.05f);

		//////////////////////////////////
		// Acceleration and Deceleration
		float fAcceleration = 0.0f;

		if (fTargetSpeed == 0.0f)
		{
			fAcceleration = (mfVerticalSpeed > 0.0f) ? mfUpSpeedDeacceleration : mfDownSpeedDeacceleration;
		}
		else
		{
			fAcceleration = (fTargetSpeed > mfVerticalSpeed) ? mfUpSpeedAcceleration : mfDownSpeedAcceleration;
		}

		if (mfVerticalSpeed < fTargetSpeed)
		{
			mfVerticalSpeed += fAcceleration * afTimeStep;
			if (mfVerticalSpeed > fTargetSpeed)
				mfVerticalSpeed = fTargetSpeed;
		}
		else if (mfVerticalSpeed > fTargetSpeed)
		{
			mfVerticalSpeed -= fAcceleration * afTimeStep;
			if (mfVerticalSpeed < fTargetSpeed)
				mfVerticalSpeed = fTargetSpeed;
		}

		/////////////////////////////////
		//Update character body
		mvCharPosition.y += mfVerticalSpeed * afTimeStep;
		pCharBody->SetPosition(mvCharPosition);


		/////////////////////////////////
		//Get the rays that will be tested to see if something solid was hit when clibming down.
        cVector3f vGroundRayStart1 = pCharBody->GetFeetPosition() + cVector3f(0,0.05f,0) + 
									mpLadder->GetForward()*pCharBody->GetSize().x*0.7f;
		cVector3f vGroundRayEnd1 = vGroundRayStart1 - cVector3f(0,0.1f,0);

		cVector3f vGroundRayStart2 = pCharBody->GetFeetPosition() + cVector3f(0,0.05f,0);
		cVector3f vGroundRayEnd2 = vGroundRayStart2 - cVector3f(0,0.1f,0);

		///////////////////////////
		//Check if at top
		if (mfMoveMul > 0 && mvCharPosition.y >= mpLadder->GetMaxY())
		{
			cVector3f vExitPos = mvCharPosition;

			vExitPos.y = mpLadder->GetMaxY() + (pCharBody->GetSize().y * 0.5f) + 0.05f;

			if (vExitPos.y < mvCharPosition.y)
			{
				vExitPos.y = mvCharPosition.y;
			}

			// Move toward the platform
			cVector3f vForward = mpLadder->GetForward();
			vForward.y = 0;
			vForward.Normalize();

			const float fMaxDistance = pCharBody->GetSize().x * 3.0f;  // Max forward teleport distance from ladder top
			const float fHalfHeight = pCharBody->GetSize().y * 0.5f;
			const cVector3f vOrigin = vExitPos - vForward * 0.5f;
			bool bExitFound = false;

			for (int i = 0; ; ++i)
			{
				float fDistance = cMath::Min(i * 0.1f, fMaxDistance);
				vExitPos = vOrigin - vForward * fDistance;

				cVector3f vRayStart = vExitPos;
				vRayStart.y = mpPlayer->GetCamera()->GetPosition().y;

				cVector3f vRayEnd = vRayStart;

				if (mpLadder->GetMaxY() - mpLadder->GetMinY() < fHalfHeight + 0.1f)
				{
					vRayEnd.y = mpLadder->GetMinY() - 0.05f;
				}
				else
				{
					vRayEnd.y = vExitPos.y - fHalfHeight - pCharBody->GetMaxStepSize() - 0.05f;
				}

				float fHitDistance = 0.0f;

				if (pCharBody->CheckRayIntersection(vRayStart, vRayEnd, &fHitDistance, NULL))
				{
					vExitPos.y = cMath::Max(vExitPos.y, vRayStart.y - fHitDistance + fHalfHeight + 0.05f);

					// Check whether the char fits at the exit position
					// must be in loop or we skip potential exits!
					if (pCharBody->CheckCharacterFits(vExitPos, false, 0, NULL, kEpsilonf))
					{
						bExitFound = true;
						break;
					}
				}

				if (fDistance >= fMaxDistance)
				{
					break;
				}
			}

			if (bExitFound)
			{
				mvAttachStartPos = mvCharPosition;
				mvAttachEndPos = vExitPos;

				mfLeaveAtTopCount = 0.4f;

				pCharBody->SetTestCollision(false);

				mlState = 2;
				PlaySound("dettach");
			}
			else
			{
				mfVerticalSpeed = 0.0f;
				mvCharPosition.y = cMath::Max(mpLadder->GetMaxY(), mvStartPosition.y);
				pCharBody->SetPosition(mvCharPosition);
			}
		}
		///////////////////////////
		//Check if at bottom
		else if(	mfMoveMul < 0 && 
					(  (mvCharPosition.y - pCharBody->GetSize().y/2) < mpLadder->GetMinY() ||
					    pCharBody->CheckRayIntersection(vGroundRayStart1, vGroundRayEnd1,NULL,NULL) ||
						pCharBody->CheckRayIntersection(vGroundRayStart2, vGroundRayEnd2,NULL,NULL) 
					)
				)
		{
			mpPlayer->ChangeState(eLuxPlayerState_Normal);
		}

		mfMoveMul =0;
	}
	//////////////////////////////////
	// On the top of the ladder
	else if (mlState == 2)
	{
		//////////////////////////////////
		// Interpolate to exit pos
		mfLeaveAtTopCount -= afTimeStep;
		if (mfLeaveAtTopCount < 0.0f) mfLeaveAtTopCount = 0.0f;

		float fT = 1.0f - (mfLeaveAtTopCount / 0.4f);
		fT = fT < 0.0f ? 0.0f : (fT > 1.0f ? 1.0f : fT);
		float fEase = fT * fT * fT * (fT * (fT * 6 - 15) + 10);

		cVector3f vNewPos = mvAttachStartPos +
						 (mvAttachEndPos - mvAttachStartPos) * fEase;

		pCharBody->SetPosition(vNewPos);
		mvCharPosition = pCharBody->GetPosition();

		if (mfLeaveAtTopCount <= 0.0f)
		{
			pCharBody->SetTestCollision(true);
			mpPlayer->ChangeState(eLuxPlayerState_Normal);
		}
	}
}

//-----------------------------------------------------------------------

void cLuxPlayerState_Ladder::PostUpdate(float afTimeStep)
{

}

//-----------------------------------------------------------------------


void cLuxPlayerState_Ladder::OnDraw(cGuiSet *apGuiSet ,float afFrameTime)
{

}

//-----------------------------------------------------------------------


cGuiGfxElement* cLuxPlayerState_Ladder::GetCrosshair()
{
	return NULL;
}

//-----------------------------------------------------------------------

bool cLuxPlayerState_Ladder::OnMove(eCharDir aDir, float afMul)
{
	////////////////////////////////////
	//If in final states, do not move.
	if(mlState==0 || mlState==2) return false;
	if(aDir == eCharDir_Right) return false;

	mfMoveMul = afMul;

	return false;	
}

//-----------------------------------------------------------------------

bool cLuxPlayerState_Ladder::OnAddYaw(float afAmount)
{
	//Do not move camera when attaching
	if(mlState==0) 	return false;
	else			return true;
}

//-----------------------------------------------------------------------

bool cLuxPlayerState_Ladder::OnAddPitch(float afAmount)
{
	//Do not move camera when attaching
	if(mlState==0) 	return false;
	else			return true;
}

//-----------------------------------------------------------------------

bool cLuxPlayerState_Ladder::OnRun(bool abPressed)
{
	return false;
}

//-----------------------------------------------------------------------

bool cLuxPlayerState_Ladder::OnJump(bool abPressed)
{
    if(abPressed)
	{
		mpPlayer->ChangeState(eLuxPlayerState_Normal);
		cLuxMoveState_Normal* pMoveState = static_cast<cLuxMoveState_Normal*>(mpPlayer->GetMoveStateData(eLuxMoveState_Normal));

		iCharacterBody* pCharBody = mpPlayer->GetCharacterBody();
		const float fLadderTop = mpLadder->GetMinY() + (mpLadder->GetMaxY() - mpLadder->GetMinY()) * 0.9f;

		///////////////
		// If at top jump up,
		// otherwise jump off (away from ladder)

		if (pCharBody->GetPosition().y >= fLadderTop)
		{
			cVector3f vExitDir = mpLadder->GetForward() * -1.0f;
			vExitDir.y = 0;
			pMoveState->Jump(&vExitDir);
		}
		else
		{
			cVector3f vBackwards = cVector3f(-pCharBody->GetForward().x, 0.0f, -pCharBody->GetForward().z);
			vBackwards.Normalize();

			pMoveState->Jump(vBackwards);
		}
	}

	return false;
}

//-----------------------------------------------------------------------

bool cLuxPlayerState_Ladder::OnCrouch(bool abPressed)
{
	mpPlayer->ChangeState(eLuxPlayerState_Normal);
	cLuxMoveState_Normal* pMoveState = static_cast<cLuxMoveState_Normal*>(mpPlayer->GetMoveStateData(eLuxMoveState_Normal));

	float fFeetPos = gpBase->mpPlayer->GetCharacterBody()->GetFeetPosition().y;
	float fLadderBot = mpLadder->GetMinY() * 0.9f;

	if(fFeetPos < fLadderBot)
	{
		iCharacterBody* pCharBody = mpPlayer->GetCharacterBody();
		cVector3f vDownwards = cVector3f(0.0f, -1.0f, 0.0f);
		pMoveState->Jump(vDownwards);
	}

	return false;
}

//-----------------------------------------------------------------------

bool cLuxPlayerState_Ladder::OnDoAction(eLuxPlayerAction aAction,bool abPressed)
{
	if(abPressed)
	{
		////////////////////////////////
		//Release grip from ladder
		if(	aAction == eLuxPlayerAction_Interact ||
			aAction == eLuxPlayerAction_Attack)
		{
			mpPlayer->ChangeState(eLuxPlayerState_Normal);
		}
	}

	////////////////////////////////
	//Lantern shall still work!
	if( aAction == eLuxPlayerAction_Lantern)
	{
		return true;
	}
	
	return false;
}

//-----------------------------------------------------------------------


float cLuxPlayerState_Ladder::DrawDebug(cGuiSet* apSet, iFontData* apFont, cVector2f& avFontSize, cColor& aFontColor, float afStartY)
{
	return afStartY;
}

//-----------------------------------------------------------------------


//////////////////////////////////////////////////////////////////////////
// PRIVATE METHODS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

void cLuxPlayerState_Ladder::PlaySound(const tString& asType)
{
		tString sSound = "player_ladder_"+mpLadder->GetMaterial()+"_"+asType;
		gpBase->mpHelpFuncs->PlayGuiSoundData(sSound,eSoundEntryType_World, true);
}

//-----------------------------------------------------------------------

void cLuxPlayerState_Ladder::SetupHeadTurnLimits()
{
	cCamera *pCam = mpPlayer->GetCamera();

	cVector2f vMaxHeadLimits = cVector2f(cMath::ToRad(120),cMath::ToRad(79));
	cVector2f vMinHeadLimits = cVector2f(cMath::ToRad(-120),cMath::ToRad(-60));
	float fXmax = pCam->GetYaw() + vMaxHeadLimits.x;
	float fYmax = pCam->GetPitch() + vMaxHeadLimits.y;

	float fXmin = pCam->GetYaw() + vMinHeadLimits.x;
	float fYmin = pCam->GetPitch() + vMinHeadLimits.y;

	pCam->SetPitchLimits(fYmin, fYmax);
	pCam->SetYawLimits(fXmin, fXmax);
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// SAVE DATA STUFF
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

kBeginSerialize(cLuxPlayerState_Ladder_SaveData, iLuxPlayerState_DefaultBase_SaveData)
kSerializeVar(mlState, eSerializeType_Int32)
kSerializeVar(mvStartPosition, eSerializeType_Vector3f)

kSerializeVar(mlLadderID, eSerializeType_Int32)

kSerializeVar(mfTimeCount, eSerializeType_Float32)

kSerializeVar(mvCharPosition, eSerializeType_Vector3f)

kSerializeVar(mvGoalPos, eSerializeType_Vector3f)
kSerializeVar(mvGoalRot, eSerializeType_Vector3f)

kSerializeVar(mvPosAdd, eSerializeType_Vector3f)
kSerializeVar(mvRotAdd, eSerializeType_Vector3f)

kSerializeVar(mvAttachStartPos, eSerializeType_Vector3f)
kSerializeVar(mvAttachEndPos, eSerializeType_Vector3f)

kSerializeVar(mvAttachStartRot, eSerializeType_Vector2f)
kSerializeVar(mvAttachEndRot, eSerializeType_Vector2f)

kSerializeVar(mfAttachTotalTime, eSerializeType_Float32)

kSerializeVar(mfMoveMul, eSerializeType_Float32)

kSerializeVar(mfUpSpeed, eSerializeType_Float32)
kSerializeVar(mfDownSpeed, eSerializeType_Float32)

kSerializeVar(mfStepLength, eSerializeType_Float32)
kSerializeVar(mfStepCount, eSerializeType_Float32)
kSerializeVar(mbPlayedSound, eSerializeType_Bool)

kSerializeVar(mfPitchMaxLimit, eSerializeType_Float32)
kSerializeVar(mfPitchMinLimit, eSerializeType_Float32)

kSerializeVar(mbLanternDrawn, eSerializeType_Bool)

kEndSerialize()

//-----------------------------------------------------------------------

iLuxPlayerState_SaveData* cLuxPlayerState_Ladder::CreateSaveData()
{
	return hplNew(cLuxPlayerState_Ladder_SaveData, ());
}

//-----------------------------------------------------------------------


void cLuxPlayerState_Ladder::SaveToSaveData(iLuxPlayerState_SaveData* apSaveData)
{
	///////////////////////
	// Init
	super_class::SaveToSaveData(apSaveData);
	cLuxPlayerState_Ladder_SaveData *pData = static_cast<cLuxPlayerState_Ladder_SaveData*>(apSaveData);


	///////////////////////
	// Save vars
	if(mpLadder)
		pData->mlLadderID = mpLadder->GetID();
	else
		pData->mlLadderID = -1;
	
	kCopyToVar(pData, mlState);
	kCopyToVar(pData, mvStartPosition);

	kCopyToVar(pData, mfTimeCount);

	kCopyToVar(pData, mvCharPosition);

	kCopyToVar(pData, mvGoalPos);
	kCopyToVar(pData, mvGoalRot);

	kCopyToVar(pData, mvPosAdd);
	kCopyToVar(pData, mvRotAdd);

	kCopyToVar(pData, mvAttachStartPos);
	kCopyToVar(pData, mvAttachEndPos);
	kCopyToVar(pData, mvAttachStartRot);
	kCopyToVar(pData, mvAttachEndRot);
	kCopyToVar(pData, mfAttachTotalTime);

	kCopyToVar(pData, mfMoveMul);

	kCopyToVar(pData, mfUpSpeed);
	kCopyToVar(pData, mfDownSpeed);

	kCopyToVar(pData, mfStepLength);
	kCopyToVar(pData, mfStepCount);
	kCopyToVar(pData, mbPlayedSound);

	kCopyToVar(pData, mfPitchMaxLimit);
	kCopyToVar(pData, mfPitchMinLimit);

	kCopyToVar(pData, mfLeaveAtTopCount);

	kCopyToVar(pData, mbLanternDrawn);
}

//-----------------------------------------------------------------------

void cLuxPlayerState_Ladder::LoadFromSaveDataBeforeEnter(cLuxMap *apMap, iLuxPlayerState_SaveData* apSaveData)
{
	///////////////////////
	// Init
	super_class::LoadFromSaveDataBeforeEnter(apMap,apSaveData);
	cLuxPlayerState_Ladder_SaveData *pData = static_cast<cLuxPlayerState_Ladder_SaveData*>(apSaveData);

	///////////////////////
	// Load vars
	iLuxEntity *pEntity = gpBase->mpMapHandler->GetCurrentMap()->GetEntityByID(pData->mlLadderID,eLuxEntityType_Area, eLuxAreaType_Ladder);
	if(pEntity)
	{
		mpLadder = static_cast<cLuxArea_Ladder*>(pEntity);
	}
	
	kCopyFromVar(pData, mvStartPosition);

	cLuxPlayerStateVars::SetupLadder(mpLadder, mvStartPosition);
}

//-----------------------------------------------------------------------

void cLuxPlayerState_Ladder::LoadFromSaveDataAfterEnter(cLuxMap *apMap, iLuxPlayerState_SaveData* apSaveData)
{
	///////////////////////
	// Init
	super_class::LoadFromSaveDataAfterEnter(apMap,apSaveData);
	cLuxPlayerState_Ladder_SaveData *pData = static_cast<cLuxPlayerState_Ladder_SaveData*>(apSaveData);

	///////////////////////
	// Load vars
	kCopyFromVar(pData, mlState);
	
	kCopyFromVar(pData, mfTimeCount);

	kCopyFromVar(pData, mvCharPosition);

	kCopyFromVar(pData, mvGoalPos);
	kCopyFromVar(pData, mvGoalRot);

	kCopyFromVar(pData, mvPosAdd);
	kCopyFromVar(pData, mvRotAdd);

	kCopyFromVar(pData, mvAttachStartPos);
	kCopyFromVar(pData, mvAttachEndPos);
	kCopyFromVar(pData, mvAttachStartRot);
	kCopyFromVar(pData, mvAttachEndRot);
	kCopyFromVar(pData, mfAttachTotalTime);

	kCopyFromVar(pData, mfMoveMul);

	kCopyFromVar(pData, mfUpSpeed);
	kCopyFromVar(pData, mfDownSpeed);

	kCopyFromVar(pData, mfStepLength);
	kCopyFromVar(pData, mfStepCount);
	kCopyFromVar(pData, mbPlayedSound);

	kCopyFromVar(pData, mfPitchMaxLimit);
	kCopyFromVar(pData, mfPitchMinLimit);

	kCopyFromVar(pData, mfLeaveAtTopCount);

	kCopyFromVar(pData, mbLanternDrawn);

	if(mlState>0)
	{
		SetupHeadTurnLimits();
	}
}

//-----------------------------------------------------------------------


