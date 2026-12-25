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

#include "LuxEnemy_Grunt.h"

#include "LuxEnemyMover.h"
#include "LuxEnemyPathfinder.h"

#include "LuxMap.h"
#include "LuxMapHandler.h"
#include "LuxMusicHandler.h"
#include "LuxDebugHandler.h"
#include "LuxGlobalDataHandler.h"

#include "LuxPlayer.h"
#include "LuxPlayerHelpers.h"

#include "LuxProp.h"


//////////////////////////////////////////////////////////////////////////
// LOADER
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

cLuxEnemyLoader_Grunt::cLuxEnemyLoader_Grunt(const tString& asName) : iLuxEnemyLoader(asName)
{
}

//-----------------------------------------------------------------------

iLuxEnemy *cLuxEnemyLoader_Grunt::CreateEnemy(const tString& asName, int alID, cLuxMap *apMap)
{
	return hplNew(cLuxEnemy_Grunt, (asName, alID,apMap) );
}

//-----------------------------------------------------------------------

void cLuxEnemyLoader_Grunt::LoadVariables(iLuxEnemy *apEnemy, cXmlElement *apRootElem)
{
	cLuxEnemy_Grunt *pGrunt = static_cast<cLuxEnemy_Grunt*>(apEnemy);

	pGrunt->msNoticeSound = GetVarString("NoticeSound");
	pGrunt->msNoticeSoundLong = GetVarString("NoticeSoundLong");
	pGrunt->msGiveUpNoticeSound = GetVarString("GiveUpNoticeSound");
	pGrunt->msEnabledSound = GetVarString("EnabledSound");
	gpBase->PreloadSound(pGrunt->msNoticeSound);
	gpBase->PreloadSound(pGrunt->msNoticeSoundLong);
	gpBase->PreloadSound(pGrunt->msEnabledSound);

	pGrunt->mfGroggyDamageCount = GetVarFloat("GroggyDamageCount", 0);
	pGrunt->mfAlertToHuntDistance = GetVarFloat("AlertToHuntDistance", 0);
	pGrunt->mfAlertToInstantHuntDistance = GetVarFloat("AlertToInstantHuntDistance", 0);
	pGrunt->mfHuntPauseMinTime = GetVarFloat("HuntPauseMinTime", 0);
	pGrunt->mfHuntPauseMaxTime = GetVarFloat("HuntPauseMaxTime", 0);
	pGrunt->mfIncreaseAlertSpeedDistance = GetVarFloat("IncreaseAlertSpeedDistance", 0);
	pGrunt->mfIncreasedAlertSpeedMul = GetVarFloat("IncreasedAlertSpeedMul", 0);
	
	pGrunt->mfAlertRunTowardsToHuntLimit = GetVarFloat("AlertRunTowardsToHuntLimit", 0);
	pGrunt->mfAlertRunTowardsCheckDistance = GetVarFloat("AlertRunTowardsCheckDistance", 0);

	pGrunt->mfIdleExtraTimeMin = GetVarFloat("IdleExtraTimeMin", 2);
	pGrunt->mfIdleExtraTimeMax = GetVarFloat("IdleExtraTimeMax", 6);
	pGrunt->mlIdleExtraNum = GetVarInt("IdleExtraNum", 3);

	pGrunt->mfAgitationMaxPlayerSoundReactionDelayMul = GetVarFloat("AgitationMaxPlayerSoundReactionDelayMul", 1.2f);
	pGrunt->mvPlayerSoundReactionDelay = GetVarVector2f("PlayerSoundReactionDelay", cVector2f(0.2f, 0.6f));
	pGrunt->mfAgitationMaxAlertToHuntDistanceDiv = GetVarFloat("AgitationMaxAlertToHuntDistanceDiv", 1.2f);
	pGrunt->mfAgitationMaxAlertRunTowardsToHuntLimitDiv = GetVarFloat("AgitationMaxAlertRunTowardsToHuntLimitDiv", 1.2f);
	pGrunt->mfAgitationMaxAlertToInstantHuntDistanceMul = GetVarFloat("AgitationMaxAlertToInstantHuntDistanceMul", 1.2f);
	pGrunt->mfAlertPathUpdateInterval = GetVarFloat("AlertPathUpdateInterval", 0.35f);
	pGrunt->mfAgitationMaxAlertPathUpdateIntervalDiv = GetVarFloat("AgitationMaxAlertPathUpdateIntervalDiv", 1.2f);
	pGrunt->mfAgitationMaxLongAttackDistanceMul = GetVarFloat("AgitationMaxLongAttackDistanceMul", 1.2f);
	pGrunt->mfAgitationMaxNormalAttackDistanceMul = GetVarFloat("AgitationMaxNormalAttackDistanceMul", 1.2f);
	pGrunt->mfHuntLostPlayerAdditionalTime = GetVarFloat("HuntLostPlayerAdditionalTime", 1.5f);
	pGrunt->mfAgitationMaxHuntLostPlayerAdditionalTimeMul = GetVarFloat("AgitationMaxHuntLostPlayerAdditionalTimeMul", 1.75f);
	pGrunt->mfAgitationMaxSearchEnterDelayDiv = GetVarFloat("AgitationMaxSearchEnterDelayDiv", 2.0f);
	pGrunt->mfAgitationMaxHuntPauseMoveToPlayerDistanceDiv = GetVarFloat("AgitationMaxHuntPauseMoveToPlayerDistanceDiv", 2.0f);

	pGrunt->mfAgitationAddTookHit = GetVarFloat("AgitationAddTookHit", 50.0f);
	pGrunt->mfAgitationAddFailedInvestigation = GetVarFloat("AgitationAddFailedInvestigation", 25.0f);
	pGrunt->mfAgitationAddSeveralDistractions = GetVarFloat("AgitationAddSeveralDistractions", 30.0f);
	pGrunt->mfAgitationAddCantReachPlayer = GetVarFloat("AgitationAddCantReachPlayer", 25.0f);
	pGrunt->mfAgitationAddLostPlayerAfterHunt = GetVarFloat("AgitationAddLostPlayerAfterHunt", 40.0f);
	pGrunt->mfAgitationAddMissedAttack = GetVarFloat("AgitationAddMissedAttack", 50.0f);
	pGrunt->mfAgitationAddHadToBreakDoor = GetVarFloat("AgitationAddHadToBreakDoor", 15.0f);
	
	pGrunt->mfSearchBacktrackMaxAgitation = GetVarFloat("SearchBacktrackMaxAgitation", 10.0f);
	pGrunt->mfSearchNodeWaitMaxAgitation = GetVarFloat("SearchNodeWaitMaxAgitation", 10.0f);

	pGrunt->mfMaxStuckPatrol = GetVarFloat("MaxStuckPatrol", 1.9f);
	pGrunt->mfMaxStuckInvestigate = GetVarFloat("MaxStuckInvestigate", 1.9f);
	pGrunt->mfMaxStuckAlert = GetVarFloat("MaxStuckAlert", 1.5f);
	pGrunt->mfMaxStuckSearch = GetVarFloat("MaxStuckSearch", 1.5f);
	pGrunt->mfMaxStuckHunt = GetVarFloat("MaxStuckHunt", 1.9f);
	pGrunt->mfMaxStuckReposition = GetVarFloat("MaxStuckReposition", 1.8f);
	pGrunt->mfMaxStuckLongAttack = GetVarFloat("MaxStuckLongAttack", 0.5f);

	pGrunt->mfLastInteractedPropMaxDistance = GetVarFloat("LastInteractedPropMaxDistance", 3.0f);

	pGrunt->mlHuntWanderMaxRetryCount = GetVarInt("HuntWanderMaxRetryCount", 3);
	pGrunt->mlStuckMaxRetryCount = GetVarInt("StuckMaxRetryCount", 3);

	pGrunt->mfPlayerSanityZeroSearchDistance = GetVarFloat("PlayerSanityZeroSearchDistance", 7.0f);
	pGrunt->mvWaitRandWaitTime = GetVarVector2f("WaitRandWaitTime", cVector2f(1.0f, 3.0f));
	pGrunt->mvWaitRandNoNodeWaitTime = GetVarVector2f("WaitRandNoNodeWaitTime", cVector2f(3.0f, 5.0f));
	pGrunt->mvSearchEnterDelay = GetVarVector2f("SearchEnterDelay", cVector2f(1.0f, 3.0f));
	pGrunt->mvSearchNodeWaitTime = GetVarVector2f("SearchNodeWaitTime", cVector2f(2.0f, 4.0f));
	pGrunt->mfHardHuntMusicActivationDistance = GetVarFloat("HardHuntMusicActivationDistance", 5.0f);
	pGrunt->mvHuntWanderNodeDistance = GetVarVector2f("HuntWanderNodeDistance", cVector2f(2.0f, 5.0f));
	pGrunt->mfHuntPauseMoveToPlayerDistance = GetVarFloat("HuntPauseMoveToPlayerDistance", 4.0f);

	pGrunt->mfRepositionOffset = GetVarFloat("RepositionOffset", 2.5f);
	pGrunt->mfRepositionBehindNodeRadius = GetVarFloat("RepositionBehindNodeRadius", 4.0f);
	pGrunt->mfRepositionAroundPlayerNodeRadius = GetVarFloat("RepositionAroundPlayerNodeRadius", 5.0f);
	pGrunt->mfRepositionStuckRetryChance = GetVarFloat("RepositionStuckRetryChance", (1.0f/3.0f));
	
	pGrunt->mfKickDoorOpenImpulse = GetVarFloat("KickDoorOpenImpulse", 20.0f);
	
	pGrunt->mfAutoRemoveAtPathEndMinPlayerDistance = GetVarFloat("AutoRemoveAtPathEndMinPlayerDistance", 10.0f);

	pGrunt->mfSearchMusicDuration = GetVarFloat("SearchMusicDuration", 25.0f);
	pGrunt->mfSearchMusicCooldownTime = GetVarFloat("SearchMusicCooldownTime", 180.0f);
}

//-----------------------------------------------------------------------

void cLuxEnemyLoader_Grunt::LoadInstanceVariables(iLuxEnemy *apEnemy, cResourceVarsObject *apInstanceVars)
{

}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// CONSTRUCTORS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

cLuxEnemy_Grunt::cLuxEnemy_Grunt(const tString &asName, int alID, cLuxMap *apMap) : iLuxEnemy(asName,alID,apMap, eLuxEnemyType_Grunt)
{
	mfWaitTime =0;
	mfAlertRunTowardsCount = 0;

	mbAlignEntityWithGroundRay = true;

	mlStuckRetryCount = 0;
	mlHuntWanderRetryCount = 0;

	mInvestigationInterest = eLuxGruntInvestigationInterest_LastEnum;

	mvPrevSoundPos = 0;

	mfSearchMusicTime = 0.0f;
	mfSearchMusicCooldown = 0.0f;
	mbSearchMusicActive = false;

	mvEnabledSoundMinMaxDist = cVector2f(-1);
	mbUseEnabledSound = true;
	mbEnabledSoundTriggered = false;

	mbIncStuckState=false;
	mfStuckState = 0;
}

//-----------------------------------------------------------------------

cLuxEnemy_Grunt::~cLuxEnemy_Grunt()
{
	
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// PUBLIC METHODS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

void cLuxEnemy_Grunt::OnSetupAfterLoad(cWorld *apWorld)
{
}

//-----------------------------------------------------------------------

void cLuxEnemy_Grunt::OnAfterWorldLoad()
{
}

//-----------------------------------------------------------------------

void cLuxEnemy_Grunt::UpdateEnemySpecific(float afTimeStep)
{
	UpdateStuck(afTimeStep);

	if (mfSearchMusicCooldown > 0.0f)
	{
		mfSearchMusicCooldown -= afTimeStep;

		if (mfSearchMusicCooldown < 0.0f)
			mfSearchMusicCooldown = 0.0f;
	}

	if (mbSearchMusicActive)
	{
		mfSearchMusicTime -= afTimeStep;

		if (mfSearchMusicTime <= 0.0f)
		{
			mfSearchMusicTime = 0.0f;
			mbSearchMusicActive = false;

			mfSearchMusicCooldown = mfSearchMusicCooldownTime;

			RemoveMusic(eLuxEnemyMusic_Search);
		}
	}

	//-----------------------------------------------------------

	if (!gpBase->mpCustomStory && !gpBase->mbGameFullConversion)
	{
		if (mbActive && !TriggersDisabled() && !mbHallucination && GetPlayerCrouching() && !PlayerIsDetected() && !CanSeePlayer() && IsSeenByPlayer() && DistToPlayer() < 3.0f)
		{
			gpBase->UnlockAchievement("Gallant");
		}
	}
}

//-----------------------------------------------------------------------

void cLuxEnemy_Grunt::OnSetActiveEnemySpecific(bool abX)
{
	if (!abX)
	{
		mbEnabledSoundTriggered = false;
		mbPlayerInRange = false;
	}
}

//-----------------------------------------------------------------------

bool cLuxEnemy_Grunt::StateEventImplement(int alState, eLuxEnemyStateEvent aEvent, cLuxStateMessage *apMessage)
{
	kLuxBeginStateMachine

		////////////////////////////////
		// Default
		kLuxOnMessage(eLuxEnemyMessage_Reset)

		RemoveMusic(eLuxEnemyMusic_Attack);
		gpBase->mpPlayer->RemoveTerrorEnemy(this);

		ChangeState(eLuxEnemyState_Wait);

		kLuxOnMessage(eLuxEnemyMessage_PlayerInRange)

			if (!mbActive) return true;

			if (!mbEnabledSoundTriggered)
			{
				mbEnabledSoundTriggered = true;

				if (mbUseEnabledSound && !msEnabledSound.empty())
				{
					if (PlaySound(msEnabledSound, true) == NULL)
					{
						Warning("Failed to play EnabledSound '%s' for enemy '%s'\n",
							msEnabledSound.c_str(), msName.c_str());
					}
				}
			}

		if (mCurrentState == eLuxEnemyState_Idle)
		{
			if (mvPatrolNodes.empty())
				ChangeState(eLuxEnemyState_Wait);
			else
				ChangeState(eLuxEnemyState_Patrol);
		}

	kLuxOnMessage(eLuxEnemyMessage_PlayerDetected)
		ChangeState(eLuxEnemyState_Alert);
		
		if (!mbForcedPlayerHunt && !mbHallucination)
		{
			gpBase->mpPlayer->SetGotDetected();
		}

	kLuxOnMessage(eLuxEnemyMessage_TakeHit)
		mfDamageCount += apMessage->mfCustomValue;
		if (mfDamageCount > mfGroggyDamageCount)
		{
			AddAgitation(mfAgitationAddTookHit);
			ChangeState(eLuxEnemyState_Hurt);
			mfDamageCount =0;
		}

	//If enemy is out of range (having been in, then turn him off)
	kLuxOnMessage(eLuxEnemyMessage_PlayerOutOfRange)
		if (mbAutoRemoveOutOfRange)
		{
			SetActive(false);
		}

	kLuxOnMessage(eLuxEnemyMessage_PlayerDead)
		ChangeState(eLuxEnemyState_Idle);	

	kLuxOnMessage(eLuxEnemyMessage_HelpMe)
		ForcePlayerAwareness(true);

	kLuxOnMessage(eLuxEnemyMessage_PlayerSanityZero)
		RememberPlayerPosition(apMessage->mvCustomValue);
		if(cMath::Vector3Dist(mpCharBody->GetFeetPosition(), apMessage->mvCustomValue) < mfPlayerSanityZeroSearchDistance)
		ChangeState(eLuxEnemyState_Search);

	kLuxOnMessage(eLuxEnemyMessage_PlayerBleeding)
		RememberPlayerPosition(apMessage->mvCustomValue);

	kLuxOnMessage(eLuxEnemyMessage_PlayerLight)
		if (CheckPlayerLightMessage(apMessage))
			SendMessage(eLuxEnemyMessage_PlayerLightSeen, 0.0f, false, apMessage->mvCustomValue);

	////////////////////////////////
	// Idle
	kLuxState(eLuxEnemyState_Idle)
		kLuxOnEnter
			mbPlayerInRange = false; //Reset so new checks are made in case player is near.
			SetMoveSpeed(eLuxEnemyMoveSpeed_Walk);
			SetForwardSpeedMul(1.0f);
			mbForcedPlayerHunt = false;

		kLuxOnMessage(eLuxEnemyMessage_PlayerDetected)
			//Nothing

	////////////////////////////////
	// Go Home
	kLuxState(eLuxEnemyState_GoHome)
		kLuxOnEnter
			UseMoveStateAnimations();
			mpPathfinder->MoveTo(mvStartPosition);

			SetForwardSpeedMul(1.0f);
			SetMoveSpeed(eLuxEnemyMoveSpeed_Walk);
		
		kLuxOnMessage(eLuxEnemyMessage_EndOfPath)
			ChangeState(eLuxEnemyState_Idle);

		kLuxOnMessage(eLuxEnemyMessage_SoundHeard)
			if(apMessage->mfCustomValue > mfHearVolume && 
				!mbPlayerDetected && 
				!mbCanSeePlayer)
			{
				StartInvestigation(apMessage, eLuxGruntInvestigationInterest_Sound);
			}
		kLuxOnMessage(eLuxEnemyMessage_PlayerLightSeen)
			StartInvestigation(apMessage, eLuxGruntInvestigationInterest_LightSource);

		kLuxOnMessage(eLuxEnemyMessage_PlayerHeldObjectSeen)
			StartInvestigation(apMessage, eLuxGruntInvestigationInterest_Object);

	////////////////////////////////
	// Wait
	kLuxState(eLuxEnemyState_Wait)
		kLuxOnEnter
			
			mpMover->ResetStuckCounter();
			mfStuckState = 0.0f;
			mbIncStuckState = false;

			SetForwardSpeedMul(1.0f);

			if(mfWaitTime <= 0)
				SendMessage(eLuxEnemyMessage_TimeOut, cMath::RandRectf(mvWaitRandWaitTime.x, mvWaitRandWaitTime.y), true);
			else
				SendMessage(eLuxEnemyMessage_TimeOut, mfWaitTime, true);
			mfWaitTime =0;

			SendMessage(eLuxEnemyMessage_TimeOut_2, cMath::RandRectf(mfIdleExtraTimeMin, mfIdleExtraTimeMax), true);

			SetMoveSpeed(eLuxEnemyMoveSpeed_Walk);
		
			mbForcedPlayerHunt = false;

		kLuxOnMessage(eLuxEnemyMessage_TimeOut)
			
			if (mpMover->GetOverideMoveState())
			{
				SendMessage(eLuxEnemyMessage_TimeOut, 0.05f, true);
				return true;
			}

			if(mPreviousState == eLuxEnemyState_Search)
			{
				ChangeState(eLuxEnemyState_Search);	
			}
			else
			{
				if(GetPatrolNodeNum()>0)
				{
					if (GetPatrolNodeNum() == 1)
					{
						cLuxEnemyPatrolNode* pNode = GetCurrentPatrolNode();

						if (pNode && pNode->mpNode)
						{
							cVector3f vBodySize = mpCharBody->GetSize();

							cBoundingVolume tempBV;

							// shouold probably standardize this somehow
							tempBV.SetSize(cVector3f(vBodySize.x * 0.25f, vBodySize.y * 1.2f + 0.45f, vBodySize.z * 0.25f));

							tempBV.SetPosition(mpCharBody->GetPosition() - cVector3f(0, vBodySize.y * 0.1f, 0));

							if (cMath::CheckPointInBVIntersection(pNode->mpNode->GetPosition(), tempBV))
							{
								SendMessage(eLuxEnemyMessage_TimeOut, 0.25f, true);
								return true;
							}
						}
					}

					ChangeState(eLuxEnemyState_Patrol);
				}
				else
				{
					SendMessage(eLuxEnemyMessage_TimeOut, cMath::RandRectf(mvWaitRandNoNodeWaitTime.x, mvWaitRandNoNodeWaitTime.y), true);
				}
			}

		kLuxOnMessage(eLuxEnemyMessage_TimeOut_2)
			if(mlIdleExtraNum > 0)
			{
				PlayAnim("IdleExtra"+cString::ToString(cMath::RandRectl(1,mlIdleExtraNum)),false, 0.3f);
			}

		kLuxOnMessage(eLuxEnemyMessage_AnimationOver)
			SendMessage(eLuxEnemyMessage_TimeOut_2, cMath::RandRectf(mfIdleExtraTimeMin*0.5f, mfIdleExtraTimeMax*0.5f), true);
	
		kLuxOnMessage(eLuxEnemyMessage_SoundHeard)
			if(apMessage->mfCustomValue > mfHearVolume)
			{
				StartInvestigation(apMessage, eLuxGruntInvestigationInterest_Sound);
			}
		kLuxOnMessage(eLuxEnemyMessage_PlayerLightSeen)
			StartInvestigation(apMessage, eLuxGruntInvestigationInterest_LightSource);

		kLuxOnMessage(eLuxEnemyMessage_PlayerHeldObjectSeen)
			StartInvestigation(apMessage, eLuxGruntInvestigationInterest_Object);


	////////////////////////////////
	// Patrol
	kLuxState(eLuxEnemyState_Patrol)
		kLuxOnEnter
			ChangeSoundState(eLuxEnemySoundState_Idle);
			SetMoveSpeed(eLuxEnemyMoveSpeed_Walk);
			SetForwardSpeedMul(1.0f);
			mpMover->ResetStuckCounter();
			mfStuckState = 0.0f;
			mbIncStuckState = false;
			PatrolUpdateGoal();
			ResetStuckRetryCount();

			mbForcedPlayerHunt = false;

		kLuxOnUpdate
			CheckIfStuck(mfMaxStuckPatrol);

		kLuxOnMessage(eLuxEnemyMessage_EndOfPath)
			PatrolEndOfPath();

		kLuxOnMessage(eLuxEnemyMessage_AnimationOver)
			ChangeState(eLuxEnemyState_Wait);

		kLuxOnMessage(eLuxEnemyMessage_TimeOut)
			mpMover->UseMoveStateAnimations();
			ChangeState(eLuxEnemyState_Wait);

		kLuxOnMessage(eLuxEnemyMessage_SoundHeard)
			if(apMessage->mfCustomValue > mfHearVolume)
			{
				StartInvestigation(apMessage, eLuxGruntInvestigationInterest_Sound);
			}
		kLuxOnMessage(eLuxEnemyMessage_PlayerLightSeen)
			StartInvestigation(apMessage, eLuxGruntInvestigationInterest_LightSource);

		kLuxOnMessage(eLuxEnemyMessage_PlayerHeldObjectSeen)
			StartInvestigation(apMessage, eLuxGruntInvestigationInterest_Object);

	////////////////////////////////
	// Investigate
	kLuxState(eLuxEnemyState_Investigate)
		kLuxOnEnter	
		SetForwardSpeedMul(1.0f);
		Investigate();

		kLuxOnMessage(eLuxEnemyMessage_TimeOut)
			
			//After a slight delay, turn to sound origin position if it was made by the player
			if(mbTempBool && (mInvestigationInterest == eLuxGruntInvestigationInterest_Sound))
			{
				mpMover->TurnToPos(mvTempPos);
			}

		kLuxOnMessage(eLuxEnemyMessage_AnimationOver)
			MoveToInvestigationInterest();

		kLuxOnMessage(eLuxEnemyMessage_EndOfPath)
			
			SetMoveSpeed(eLuxEnemyMoveSpeed_Walk);

			///////////////////////////////////////////
			// Decide whether to investigate a prior sound:
			// * If mvPrevSoundPos holds a position, it means the enemy heard a sound while investigating another and:
			// * 1) prioritized fresher sound
			// * 2) saved the staler for eLuxEnemyMessage_EndOfPath
			if (mvPrevSoundPos != cVector3f(0.0f))
			{
				cAINode* pNode = mpPathfinder->GetNodeAtPos(mvPrevSoundPos, 0, 10, true, false, false, NULL, 1);
				
				if (pNode)
				{
					mpPathfinder->MoveTo(pNode->GetPosition());
					gpBase->mpDebugHandler->AddMessage(_W("Enemy ") + cString::To16Char(msName) + _W(" backtracks to previous sound at node ") + cString::To16Char(pNode->GetName()), false);
				}
				else
				{
					mpPathfinder->MoveTo(mvPrevSoundPos);
				}

				SetForwardSpeedMul(1.2f);
				mvPrevSoundPos = cVector3f(0.0f); //Free up another bCheckNext in eLuxEnemyMessage_SoundHeard
			}
			/////////////////////////////////
			// Investigated and found nothing
			else
			{
				PlaySound(msGiveUpNoticeSound, true);
				AddAgitation(mfAgitationAddFailedInvestigation);

				if (gpBase->GetDifficulty() == eLuxDifficultyLevel_Hard && !mvLastPlayerPositions.empty())
					ChangeState(eLuxEnemyState_Search);
				else
					ChangeState(eLuxEnemyState_Patrol);
			}
			
		kLuxOnUpdate
			CheckIfStuck(mfMaxStuckInvestigate);

		kLuxOnLeave
			SetFOVMul(1.0f);
			FadeOutCurrentAnim(0.2f);
			SetMoveSpeed(eLuxEnemyMoveSpeed_Walk);
			mbTempBool = false;
			mInvestigationInterest = eLuxGruntInvestigationInterest_Sound;

		///////////////////////////////////////////
		// Handle enemy hearing a sound when already investigating one.
		// * On non-hard difficulties, the enemy will switch the currently-investigated sound for a new one if its louder than the current.
		// * On hard, the enemy switches to any (max. one) newly heard sound but also remembers the original for backtracking.
		kLuxOnMessage(eLuxEnemyMessage_SoundHeard)
			
			///////////////////////////////////////////
			// Handle non-sound investigation
			if (mInvestigationInterest != eLuxGruntInvestigationInterest_Sound)
			{
				if (apMessage->mfCustomValue > mfHearVolume)
				{
					StartInvestigation(apMessage, eLuxGruntInvestigationInterest_Sound);
				}
			}
			///////////////////////////////////////////
			// Handle Sound Investigation
			else
			{
				bool bCheckNext = false;

				if(gpBase->GetDifficulty() == eLuxDifficultyLevel_Hard)
				{
					if (mvPrevSoundPos == 0) 
						bCheckNext = true;
				}
				else
				{
					if (mpPathfinder->IsMoving() && apMessage->mfCustomValue > mfTempVal)
						bCheckNext = true;
				}

				if(bCheckNext)
				{
					if (gpBase->GetDifficulty() == eLuxDifficultyLevel_Hard)
					{
						mvPrevSoundPos = mvTempPos;
						AddAgitation(mfAgitationAddSeveralDistractions);
					}

					mvTempPos = apMessage->mvCustomValue;
					mfTempVal = apMessage->mfCustomValue;
					mlTempVal = apMessage->mlCustomValue;

					// Notice anim can still be playing, so just update target
					// AnimationOver will call MoveToInvestigationInterest() which uses it
					if (!mpMover->GetOverideMoveState())
					{
						if (cAINode* pNode = mpPathfinder->GetNodeAtPos(mvTempPos, 0, 10, true, false, false, NULL, 1))
						{
							mpPathfinder->MoveTo(pNode->GetPosition());
						}
						else
						{
							mpPathfinder->MoveTo(mvTempPos);
						}
					}

					const tStringVec& vSounds = gpBase->mpMapHandler->GetEnemySoundCallback()->GetEnemyHearableSounds();

					tWString sSoundName = _W("<unknown>");

					if (mlTempVal >= 0 && mlTempVal < static_cast<int>(vSounds.size()))
					{
						sSoundName = cString::To16Char(vSounds[mlTempVal]);
					}
					const tWString sMessage = _W("Prioritized sound '") + sSoundName + _W("' heard at ") + cString::ToStringW(mfTempVal) + _W(" volume.");

					mfTempVal = apMessage->mfCustomValue;
					gpBase->mpDebugHandler->AddMessage(sMessage, false);
				}
			
			}

		////////////////////////////////
		// Alert
		kLuxState(eLuxEnemyState_Alert)
			kLuxOnEnter
				ChangeSoundState(eLuxEnemySoundState_Alert);

				SendMessage(eLuxEnemyMessage_TimeOut, 0.3f, true);

				UseMoveStateAnimations();
				mpPathfinder->MoveTo(mvLastKnownPlayerPos);

				mbMusicBool = false;

				if(gpBase->GetDifficulty() != eLuxDifficultyLevel_Hard)
				{
					gpBase->mpPlayer->AddTerrorEnemy(this);
				}

				SetMoveSpeed(eLuxEnemyMoveSpeed_Walk);
				SetForwardSpeedMul(1.2f);
				SetFOVMul(1.2f);

				mfAlertRunTowardsCount = 0;
				ResetStuckRetryCount();

			kLuxOnLeave
				SetFOVMul(1.0f);
				if (mNextState != eLuxEnemyState_BreakDoor)
				{
					SetMoveSpeed(eLuxEnemyMoveSpeed_Walk);
					gpBase->mpPlayer->RemoveTerrorEnemy(this);
				}

			kLuxOnUpdate
				float fDistToPlayer = DistToPlayer();

				if (!mbMusicBool)
				{
					if (gpBase->GetDifficulty() == eLuxDifficultyLevel_Hard)
					{
						if(IsSeenByPlayer() || fDistToPlayer < mfAlertToHuntDistance / GetAlertToHuntDistanceDiv())
						{
							gpBase->mpPlayer->AddTerrorEnemy(this);
							mbMusicBool = true;
						}
					}
				}

				//Check if player is moving towards enemy
				if (fDistToPlayer < mfAlertRunTowardsCheckDistance)
				{
					float fPlayerDirAmount = GetPlayerMovementTowardEnemyAmount();
					mfAlertRunTowardsCount += fPlayerDirAmount;
				}
				else
				{
					mfAlertRunTowardsCount -= 1;
				}
				if (mfAlertRunTowardsCount < 0) mfAlertRunTowardsCount = 0;

				//Update the speed of movement.
				if (fDistToPlayer > mfIncreaseAlertSpeedDistance)
				{
					SetMoveSpeed(eLuxEnemyMoveSpeed_Walk);
					SetForwardSpeedMul(1.2f * mfIncreasedAlertSpeedMul);
				}
				else
				{
					SetMoveSpeed(eLuxEnemyMoveSpeed_Walk);
					SetForwardSpeedMul(1.2f);
				}
				
				if (CheckIfStuck(mfMaxStuckAlert))
					return true;

				/////////////////////////
				// Check if it should go into hunt or not
				if (!PlayerIsDetected())
				{
					ChangeState(eLuxEnemyState_Search);
				}
				else
				{
					const bool bInstantHunt = fDistToPlayer < mfAlertToInstantHuntDistance* GetAlertToInstantHuntDistanceMul();
					const bool bTerrorReady = gpBase->mpPlayer->GetTerror() >= 1.0f-kEpsilonf;
					const bool bNormalHunt = ( fDistToPlayer > mfAlertToHuntDistance / GetAlertToHuntDistanceDiv() ) ||
						( mfAlertRunTowardsCount > mfAlertRunTowardsToHuntLimit / GetAlertRunTowardsToHuntLimitDiv() );

					if (bInstantHunt || (bTerrorReady && bNormalHunt))
					{
						gpBase->mpPlayer->SetTerror(1.0f);
						ChangeState(eLuxEnemyState_Hunt);
					}
				}

		//Reach end of path
		kLuxOnMessage(eLuxEnemyMessage_EndOfPath)
			if (apMessage->mlCustomValue == 1 && !PlayerIsDetected())
			{
				ChangeState(eLuxEnemyState_Search);
			}

		//Update move to
		kLuxOnMessage(eLuxEnemyMessage_TimeOut)
			if (PlayerIsDetected())
				mpPathfinder->MoveTo(mvLastKnownPlayerPos);

			SendMessage(eLuxEnemyMessage_TimeOut, GetAlertPathUpdateInterval(), true);

		kLuxOnMessage(eLuxEnemyMessage_TakeHit)
			ChangeState(eLuxEnemyState_Hurt);
			
			if (gpBase->GetDifficulty() != eLuxDifficultyLevel_Hard)
				RemoveMusic(eLuxEnemyMusic_Search);

	////////////////////////////////
	// Search
	kLuxState(eLuxEnemyState_Search)
		kLuxOnEnter
			ChangeSoundState(eLuxEnemySoundState_Alert);
			SetMoveSpeed(eLuxEnemyMoveSpeed_Walk);
			SetForwardSpeedMul(1.0f);
			ResetStuckRetryCount();

			RemoveMusic(eLuxEnemyMusic_Attack);
			gpBase->mpPlayer->RemoveTerrorEnemy(this);

			if (gpBase->GetDifficulty() == eLuxDifficultyLevel_Hard)
			{
				// Hard
				if (!mbSearchMusicActive && mfSearchMusicCooldown <= 0.0f && DistToPlayer() <= mfSightRange)
				{
					if (AddMusic(eLuxEnemyMusic_Search))
					{
						mbSearchMusicActive = true;
						mfSearchMusicTime = mfSearchMusicDuration;
					}
				}
			}
			else
			{
				// Easy/Normal
				AddMusic(eLuxEnemyMusic_Search);
			}

			mbTempBool = false;
			
			//Decide how much to backtrack when searching
			//non-hard is always one position, the freshest one; limited to 1 in iLuxEnemy::UpdateCheckLastPlayerPos
			int mlKnownPositionsCount = (int)mvLastPlayerPositions.size();
			if (mlKnownPositionsCount > 0)
			{
				mlPlayerSearchTimeDynamic = 0;

				if (mPreviousState == eLuxEnemyState_Investigate && mfAgitation < mfSearchBacktrackMaxAgitation)
				{
					int lBacktrackAmount = cMath::RandRectl(1, mlKnownPositionsCount);
					lBacktrackAmount = cMath::Min(lBacktrackAmount, mlKnownPositionsCount);
					mlPlayerSearchTimeDynamic = mlKnownPositionsCount - lBacktrackAmount;
				}
			}
			SendMessage(eLuxEnemyMessage_TimeOut_2, GetSearchEnterDelay(), true);

		kLuxOnUpdate
			CheckIfStuck(mfMaxStuckSearch);

		//At node
		kLuxOnMessage(eLuxEnemyMessage_EndOfPath)
			
			mpPathfinder->Stop();
			
			/* Increment through the list
				*/
			mlPlayerSearchTimeDynamic++;
			if (mlPlayerSearchTimeDynamic >= mvLastPlayerPositions.size())
			{
				gpBase->mpDebugHandler->AddMessage(_W("Enemy ") + cString::To16Char(msName) + _W(" stopped search. Successfully searched through recalled player positions."), false);
				
				if (gpBase->GetDifficulty() != eLuxDifficultyLevel_Hard)
					RemoveMusic(eLuxEnemyMusic_Search);

				ChangeState(eLuxEnemyState_Patrol);
			}

			/* Go back to patrol if random node searched through
				*/
			if (mbTempBool)
			{
				gpBase->mpDebugHandler->AddMessage(_W("Enemy ") + cString::To16Char(msName) + _W(" stopped search. Successfully searched random node near player."), false);
				
				if (gpBase->GetDifficulty() != eLuxDifficultyLevel_Hard)
					RemoveMusic(eLuxEnemyMusic_Search);

				ChangeState(eLuxEnemyState_Patrol);
			}
			
			float fWaitTime = 0.0f;	

			if (mfAgitation < mfSearchNodeWaitMaxAgitation)
			{
					fWaitTime = cMath::RandRectf(mvSearchNodeWaitTime.x, mvSearchNodeWaitTime.y);
			}
			
			SendMessage(eLuxEnemyMessage_TimeOut_2, fWaitTime, true);
		
		//Wait a few secs
		kLuxOnMessage(eLuxEnemyMessage_TimeOut_2)

			cAINode* pNode = NULL;

			/* Enemy remembers previous player positions.
			 */
			if(!mvLastPlayerPositions.empty())
			{
				pNode = mpPathfinder->GetNodeAtPos(mvLastPlayerPositions.back(), 0.1f * mfPlayerSearchMinDistMul, 15 * mfPlayerSearchMaxDistMul, true, true, false, NULL);

				if(pNode)
				{
					mpPathfinder->MoveTo(pNode->GetPosition());
					mvLastPlayerPositions.insert(mvLastPlayerPositions.begin(), mvLastPlayerPositions.back());
					mvLastPlayerPositions.pop_back();
					gpBase->mpDebugHandler->AddMessage(_W("Enemy ") + cString::To16Char(msName) + _W(" backtracks the player to node ") + cString::To16Char(pNode->GetName()), false);
				}
				else
				{
					gpBase->mpDebugHandler->AddMessage(_W("Enemy ") + cString::To16Char(msName) + _W(" stopped search. No node found near recalled player position."), false);
					
					if (gpBase->GetDifficulty() != eLuxDifficultyLevel_Hard)
						RemoveMusic(eLuxEnemyMusic_Search);

					ChangeState(eLuxEnemyState_Patrol);
				}

			}
			/* If not, end search.
			 */
			else
			{
				gpBase->mpDebugHandler->AddMessage(_W("Enemy ") + cString::To16Char(msName) +_W(" stopped search. No recalled player positions."),false);
				
				if (gpBase->GetDifficulty() != eLuxDifficultyLevel_Hard)
					RemoveMusic(eLuxEnemyMusic_Search);

				ChangeState(eLuxEnemyState_Patrol);
			}

		kLuxOnMessage(eLuxEnemyMessage_SoundHeard)
			if(apMessage->mfCustomValue > mfHearVolume)
			{
				StartInvestigation(apMessage, eLuxGruntInvestigationInterest_Sound);
			}
		kLuxOnMessage(eLuxEnemyMessage_PlayerLightSeen)
			StartInvestigation(apMessage, eLuxGruntInvestigationInterest_LightSource);
		kLuxOnMessage(eLuxEnemyMessage_PlayerHeldObjectSeen)
			StartInvestigation(apMessage, eLuxGruntInvestigationInterest_Object);
		kLuxOnLeave
			SetMoveSpeed(eLuxEnemyMoveSpeed_Walk);
			mbTempBool = false;

	////////////////////////////////
	// Hunt
	kLuxState(eLuxEnemyState_Hunt)
		///////////////////////
		// Enter
		kLuxOnEnter

		SetForwardSpeedMul(1.0f);
		ResetStuckRetryCount();
		mbMusicBool = false;

		if(mlAttackHitCounter >= 1)
		{
			mlAttackHitCounter = 0;
				
			if (gpBase->GetDifficulty() != eLuxDifficultyLevel_Hard)
				RemoveMusic(eLuxEnemyMusic_Search);
				
			ChangeState(eLuxEnemyState_HuntPause);
		}
		else
		{
			ChangeSoundState(eLuxEnemySoundState_Hunt);
			SetMoveSpeed(eLuxEnemyMoveSpeed_Run);
			SendMessage(eLuxEnemyMessage_TimeOut, 0.1f, true);
				
			SetFOVMul(1.35f);
				
			if(gpBase->GetDifficulty() != eLuxDifficultyLevel_Hard)
			{
				RemoveMusic(eLuxEnemyMusic_Search);
				AddMusic(eLuxEnemyMusic_Attack);
				gpBase->mpPlayer->AddTerrorEnemy(this);
			}

			UseMoveStateAnimations();
			mpPathfinder->MoveTo(mvLastKnownPlayerPos);

			SendMessage(eLuxEnemyMessage_TimeOut_2, 0.6f, true);
		}

		/* Reset stuck retry counter
			*/
		if (mPreviousState != eLuxEnemyState_HuntWander)
		{
			mlHuntWanderRetryCount = 0;
		}

		///////////////////////
		// Leave
		kLuxOnLeave
			SetMoveSpeed(eLuxEnemyMoveSpeed_Walk);
			SetFOVMul(1.0f);
		///////////////////////
		// Update
		kLuxOnUpdate
			////////////////////////////
			//Music for HARD difficulty
			if(!mbMusicBool && gpBase->GetDifficulty() == eLuxDifficultyLevel_Hard)
			{
				if (mbForcedPlayerHunt || IsSeenByPlayer() || DistToPlayer() < mfHardHuntMusicActivationDistance)
				{
					RemoveMusic(eLuxEnemyMusic_Search);
					AddMusic(eLuxEnemyMusic_Attack);
					gpBase->mpPlayer->AddTerrorEnemy(this);
					mbMusicBool = true;
				}
			}
			//////////////////////////
			//Short attack
			float fDistToPlayer = DistToPlayer();

			const bool bStuck = CheckIfStuck(mfMaxStuckHunt);

			if (!bStuck && CanSeePlayer() && fDistToPlayer < mfNormalAttackDistance)
			{
				ChangeState(eLuxEnemyState_AttackMeleeShort);
			}
		
		/////////////////////////////
		// Check if close enough for launch attack
		kLuxOnMessage(eLuxEnemyMessage_TimeOut_2)
			//////////////////////////
			//Launch attack
			float fDist = DistToPlayer();
			if(CanSeePlayer())
			{
				if(fDist > mfNormalAttackDistance && fDist < (mfNormalAttackDistance * 2) * GetLongAttackDistanceMul())
				{
					if(mpMover->GetStuckCounter() < mfMaxStuckLongAttack)
					{
						ChangeState(eLuxEnemyState_AttackMeleeLong);
					}
				}
			}
			SendMessage(eLuxEnemyMessage_TimeOut_2, 0.6f, true);

		////////////////////////
		// End of current path
		kLuxOnMessage(eLuxEnemyMessage_EndOfPath)
			float fDistToPlayer = DistToPlayer();
			
			//Check if was end of path because stuck
			if(apMessage->mlCustomValue==1 && fDistToPlayer >= mfNormalAttackDistance)
			{
				if(PlayerIsDetected() == false)
				{
					//Give some extra time to find player!
					SendMessage(eLuxEnemyMessage_TimeOut_3, GetHuntLostPlayerAdditionalTime(), true);
				}
				else 
				{
					if (mlHuntWanderRetryCount < mlHuntWanderMaxRetryCount)
					{
						++mlHuntWanderRetryCount;
						ChangeState(eLuxEnemyState_HuntWander);
					}
					else
					{
						mlHuntWanderRetryCount = 0;
						AddAgitation(mfAgitationAddCantReachPlayer);
						HandleEnemyStuck();
					}
				}
			}
			//Get new path
			else
			{
				mpPathfinder->MoveTo(mvLastKnownPlayerPos);

				if(PlayerIsDetected() == false)
				{
					//When lost player give some extra time to catch up
					SendMessage(eLuxEnemyMessage_TimeOut_3, GetHuntLostPlayerAdditionalTime(), true);
				}
			}
			

		//////////////////
		// Update path and call for help!
		kLuxOnMessage(eLuxEnemyMessage_TimeOut)
			
			mpMap->BroadcastEnemyMessage(eLuxEnemyMessage_HelpMe, true, mpCharBody->GetPosition(), mfActivationDistance*0.5f,
											0,false, mpCharBody->GetFeetPosition());
		
			mpPathfinder->MoveTo(mvLastKnownPlayerPos);
			
			SendMessage(eLuxEnemyMessage_TimeOut, 0.2f, true);	
		
		//////////////////
		//When lost player give some extra time to catch up
		kLuxOnMessage(eLuxEnemyMessage_TimeOut_3)
			if(PlayerIsDetected() == false)
			{
				AddAgitation(mfAgitationAddLostPlayerAfterHunt);

				gpBase->mpPlayer->RemoveTerrorEnemy(this);
				RemoveMusic(eLuxEnemyMusic_Attack);
				ChangeState(eLuxEnemyState_Search);
			}
			else
			{
				SendMessage(eLuxEnemyMessage_TimeOut, 0.2f, true);
			}

		////////////////////////
		// Overload global
		kLuxOnMessage(eLuxEnemyMessage_PlayerDetected)
		kLuxOnMessage(eLuxEnemyMessage_HelpMe)
	
	////////////////////////////////
	// Hunt Wander (Remain in hunt mode but go to nearby reachable node)
	kLuxState(eLuxEnemyState_HuntWander)
		///////////////////////
		// Enter
		kLuxOnEnter
			mpMover->ResetStuckCounter();

			SetMoveSpeed(eLuxEnemyMoveSpeed_Walk);
			SetForwardSpeedMul(1.2f);
			SetFOVMul(4.0f);

			cAINode * pNode = mpPathfinder->GetNodeAtPos(mpCharBody->GetFeetPosition(), mvHuntWanderNodeDistance.x, mvHuntWanderNodeDistance.y, true, true, true, NULL);
			if(pNode)
				mpPathfinder->MoveTo(pNode->GetPosition());
			else
				ChangeState(eLuxEnemyState_Hunt);

		///////////////////////
		// Leave
		kLuxOnLeave
			SetFOVMul(1.0f);

		kLuxOnMessage(eLuxEnemyMessage_EndOfPath)
			ChangeState(eLuxEnemyState_Hunt);

		////////////////////////
		// Overload global
		kLuxOnMessage(eLuxEnemyMessage_PlayerDetected)
		kLuxOnMessage(eLuxEnemyMessage_HelpMe)


	////////////////////////////////
	// Hunt Pause (Walk slowly towards the player)
	kLuxState(eLuxEnemyState_HuntPause)	
		///////////////////////
		// Enter
		kLuxOnEnter	
		SendMessage(eLuxEnemyMessage_TimeOut_2, cMath::RandRectf(mfHuntPauseMinTime, mfHuntPauseMaxTime), true);
			mpPathfinder->Stop();
			
			SetMoveSpeed(eLuxEnemyMoveSpeed_Walk);
			SetForwardSpeedMul(0.6f);
			SetFOVMul(4.0f);

			SendMessage(eLuxEnemyMessage_TimeOut, 0.2f, true);

		///////////////////////
		// Leave
		kLuxOnLeave
			SetFOVMul(1.0f);

		///////////////////////
		// Update
		kLuxOnMessage(eLuxEnemyMessage_TimeOut)
			
			if(DistToPlayer2D() > GetHuntPauseMoveToPlayerDistance())
			{
				mpPathfinder->MoveTo(gpBase->mpPlayer->GetCharacterBody()->GetFeetPosition());
			}

			if(CanSeePlayer())
			{
				SendMessage(eLuxEnemyMessage_TimeOut, 0.2f, true);	
			}
		
		///////////////////////
		// Time out
		kLuxOnMessage(eLuxEnemyMessage_TimeOut_2)	
			ChangeState(eLuxEnemyState_Alert);

		////////////////////////
		// Overload global
		kLuxOnMessage(eLuxEnemyMessage_PlayerDetected)
		kLuxOnMessage(eLuxEnemyMessage_HelpMe)
	
	////////////////////////////////
	// Reposition
	kLuxState(eLuxEnemyState_Reposition)
		kLuxOnEnter

			Reposition();

		kLuxOnUpdate
			//Stuck
			if(GetIsStuck(mfMaxStuckReposition) && mPreviousState != eLuxEnemyState_Patrol)
			{	
				if (cMath::RandRectf(0.0f, 1.0f) < cMath::Clamp(mfRepositionStuckRetryChance,0.0f,1.0f))
				{
					Reposition();
				}
				else
				{
					ChangeState(mPreviousState);
				}
			}
		kLuxOnLeave
			SetFOVMul(1.0f);
			SetMoveSpeed(eLuxEnemyMoveSpeed_Walk);
			mbTempBool = false;

		kLuxOnMessage(eLuxEnemyMessage_EndOfPath)

			if (mPreviousState == eLuxEnemyState_Patrol && !mbTempBool)
			{
				int lNodeCount = static_cast<int>(mvPatrolNodes.size());

				if (mlCurrentPatrolNode > 0)
				{
					mlCurrentPatrolNode--;
				}
				
				else if (mlCurrentPatrolNode + 1 < lNodeCount)
				{
					mlCurrentPatrolNode++;
				}
			}

			ChangeState(mPreviousState);

	////////////////////////////////
	// Break door
	kLuxState(eLuxEnemyState_BreakDoor)
		kLuxOnEnter

			//Avoid indestructible doors
			if (!mpMap->DoorIsBreakable(mlStuckDoorID))
			{
				if (mPreviousState == eLuxEnemyState_Patrol && mlCurrentPatrolNode + 1 < static_cast<int>(mvPatrolNodes.size()))
				{
					mlCurrentPatrolNode++;
					ChangeState(eLuxEnemyState_Patrol);
				}
				else
				{
					ChangeState(mPreviousState);
				}
				return true;
			}
			
			mpPathfinder->Stop();
			PlayAnim("BreakDoor", false, 0.3f);
			SetFOVMul(1.2f);
			
			//Check which way the door opens
			if (gpBase->GetDifficulty() == eLuxDifficultyLevel_Hard)
			{
				cVector3f vDoorOpenDir = mpMap->GetDoorOpenDirection(mlStuckDoorID);
				vDoorOpenDir.Normalize();

				cVector3f vEnemyFacing = GetCharacterBody()->GetForward();
				vEnemyFacing.Normalize();

				float fDotFacing = cMath::Vector3Dot(vDoorOpenDir, vEnemyFacing);
				
				mbTempBool = (vDoorOpenDir.SqrLength() > 0.0f && fDotFacing > kEpsilonf);
			}

		kLuxOnLeave
			mlAttackHitCounter =0; //When returning from door breakage there should be no pause!
			SetFOVMul(1.0f);
			mbTempBool = false;

			mlStuckDoorID = -1;
			mbStuckAtDoor = false;
			mpMover->ResetStuckCounter();

		kLuxOnUpdate
			//Turn towards the door!
			iLuxEntity* pDoorEnt = mpMap->GetEntityByID(mlStuckDoorID);

			if (pDoorEnt && pDoorEnt->GetAttachEntity())
			{
				mpMover->TurnToPos(pDoorEnt->GetAttachEntity()->GetWorldPosition());
			}

		kLuxOnMessage(eLuxEnemyMessage_AnimationOver)
			
			if(PlayerIsDetected())
			{
				ChangeState(eLuxEnemyState_Alert);
			}
			else if(mpMap->DoorIsBroken(mlStuckDoorID) || 
					mpMap->GetDoorState(mlStuckDoorID) > 0 ||
					!mpMap->DoorIsClosed(mlStuckDoorID))
			{
				if(mPreviousState == eLuxEnemyState_Hurt)
					ChangeState(eLuxEnemyState_Hunt);
				else 
					ChangeState(mPreviousState);
			}
			else
			{
				PlayAnim("BreakDoor", false, 0.3f);
			}
		
		kLuxOnMessage(eLuxEnemyMessage_AnimationSpecialEvent)
			Attack(mNormalAttackSize, mBreakDoorAttackDamage);
		
			if (mbTempBool) 
				KickOpenDoor();

		////////////////////////
		// Overload global
		kLuxOnMessage(eLuxEnemyMessage_PlayerDetected)
		kLuxOnMessage(eLuxEnemyMessage_HelpMe)
        		
	////////////////////////////////
	// Attack Short
	kLuxState(eLuxEnemyState_AttackMeleeShort)
		kLuxOnEnter
			mpPathfinder->Stop();
			mpCharBody->ResetMoveInput();
			mpCharBody->SetMoveSpeed(eCharDir_Forward, 0.0f);
			mpCharBody->SetMoveSpeed(eCharDir_Right, 0.0f);
			int lNum = cMath::RandRectl(1, 2);
			PlayAnim("SwingClaws0"+cString::ToString(lNum),false, 0.3f);
			SetFOVMul(4.0f);

		kLuxOnLeave
			SetFOVMul(1.0f);

		kLuxOnMessage(eLuxEnemyMessage_AnimationOver)
			if(mPreviousState == eLuxEnemyState_Hurt)
				ChangeState(eLuxEnemyState_Hunt);
			else 
				ChangeState(mPreviousState);

		kLuxOnMessage(eLuxEnemyMessage_AnimationSpecialEvent)
			if(!Attack(mNormalAttackSize, mNormalAttackDamage))
				AddAgitation(mfAgitationAddMissedAttack);
		
		kLuxOnUpdate
		if (gpBase->GetDifficulty() == eLuxDifficultyLevel_Hard)
		{
			mpMover->TurnToPos(GetPlayerFeetPos());
		}

		////////////////////////
		// Overload global
		kLuxOnMessage(eLuxEnemyMessage_PlayerDetected)
		kLuxOnMessage(eLuxEnemyMessage_HelpMe)
	
	////////////////////////////////
	// Attack Launch
	kLuxState(eLuxEnemyState_AttackMeleeLong)
		kLuxOnEnter
			mpPathfinder->Stop();
			SetMoveSpeed(eLuxEnemyMoveSpeed_Run);
			SetForwardSpeedMul(1.5f);
			PlayAnim("SwingLaunch",false, 0.3f);
			mlTempVal = 0;
			SetFOVMul(1.5f);

		kLuxOnLeave
			SetFOVMul(1.0f);
			SetMoveSpeed(eLuxEnemyMoveSpeed_Run);

		kLuxOnUpdate
			if(mlTempVal==0)
			{
				mpMover->MoveToPos(gpBase->mpPlayer->GetCharacterBody()->GetFeetPosition());
			}

		kLuxOnMessage(eLuxEnemyMessage_AnimationSpecialEvent)
			mlTempVal = 1;
			if (!Attack(mNormalAttackSize, mNormalAttackDamage))
				AddAgitation(mfAgitationAddMissedAttack);
		
		kLuxOnMessage(eLuxEnemyMessage_AnimationOver)
			ChangeState(mPreviousState);

		////////////////////////
		// Overload global
		kLuxOnMessage(eLuxEnemyMessage_PlayerDetected)
		kLuxOnMessage(eLuxEnemyMessage_HelpMe)
	
	////////////////////////////////
	// Hurt
	kLuxState(eLuxEnemyState_Hurt)
		kLuxOnEnter
			mpPathfinder->Stop();
			PlayAnim("Flinch",false, 0.5f);
			SendMessage(eLuxEnemyMessage_TimeOut, 0.2f, true);
			SetFOVMul(gpBase->GetDifficulty() == eLuxDifficultyLevel_Easy ? 0.0f : 4.0f);

			gpBase->mpPlayer->GiveSanityBoost(eLuxPlayerSanityBoost_EnemyFlinch);
			
			if(PlayerIsDetected() && !gpBase->mpCustomStory && !gpBase->mbGameFullConversion)
				gpBase->UnlockAchievement("Daunter");

		kLuxOnLeave
			SetFOVMul(1.0f);

		kLuxOnMessage(eLuxEnemyMessage_AnimationOver)
			if(PlayerIsDetected())
			{
				if(gpBase->GetDifficulty() == eLuxDifficultyLevel_Easy)
					ChangeState(eLuxEnemyState_Alert);
				else
					ChangeState(eLuxEnemyState_Hunt);	
			}
			else
			{
				if (gpBase->GetDifficulty() == eLuxDifficultyLevel_Easy)
					ChangeState(eLuxEnemyState_Search);
				else
					ChangeState(eLuxEnemyState_Alert);	
			}
		
		kLuxOnMessage(eLuxEnemyMessage_TimeOut)
			if(cMath::RandRectl(0,1)==0 && DistToPlayer() < (mfNormalAttackDistance*1.3f) * GetNormalAttackDistanceMul())
			{
				ChangeState(eLuxEnemyState_AttackMeleeShort);
			}

		////////////////////////
		// Overload global
		kLuxOnMessage(eLuxEnemyMessage_PlayerDetected)
		kLuxOnMessage(eLuxEnemyMessage_HelpMe)

	////////////////////////////////
	// Dead (TEMP! USE RAGDOLL)
	kLuxState(eLuxEnemyState_Dead)
		kLuxOnEnter
			mpPathfinder->Stop();
			//PlayAnim("Dead",false, 0.4f);	
			PlayAnim("Dead",false, 0.3f,false,1.0f,false,true,false);	
			gpBase->mpPlayer->RemoveTerrorEnemy(this);
			RemoveMusic(eLuxEnemyMusic_Attack);
			mpCharBody->SetActive(false);

		kLuxOnMessage(eLuxEnemyMessage_AnimationOver)
			//PlayAnim("Dead",false, 0.3f,false,1.0f,false,true,false);	

		////////////////////////
		// Overload global
		kLuxOnMessage(eLuxEnemyMessage_PlayerDetected)
		kLuxOnMessage(eLuxEnemyMessage_HelpMe)

	kLuxEndStateMachine
}


//-----------------------------------------------------------------------

void cLuxEnemy_Grunt::OnRenderSolidImplemented(cRendererCallbackFunctions* apFunctions)
{
	iPhysicsWorld *pPhysicsWorld = mpMap->GetPhysicsWorld();

	if(mCurrentState == eLuxEnemyState_AttackMeleeShort)
	{
		pPhysicsWorld->RenderShapeDebugGeometry(GetAttackShape(0), GetDamageShapeMatrix(cVector3f(0,0,1)), apFunctions->GetLowLevelGfx(),
												cColor(1,0,0,1), 2);
	}
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// PRIVATE METHODS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

bool cLuxEnemy_Grunt::PlayerIsDetected()
{
	if(CanSeePlayer())
	{
		return true;
	}
	else
	{
		return (DistToPlayer() < mpCharBody->GetSize().x && PlayerInFOV());
	}
}

//-----------------------------------------------------------------------

void cLuxEnemy_Grunt::OnDisableTriggers()
{
	if (!IsActive())
		return;

	if (mCurrentState == eLuxEnemyState_Idle || mNextState == eLuxEnemyState_Idle)
		return;

	ChangeState(eLuxEnemyState_Patrol);
}

//-----------------------------------------------------------------------

float cLuxEnemy_Grunt::GetDamageMul(float afAmount, int alStrength)
{
	if(	mCurrentState == eLuxEnemyState_Idle ||
		mCurrentState == eLuxEnemyState_Wait ||
		mCurrentState == eLuxEnemyState_Patrol ||
		mCurrentState == eLuxEnemyState_Investigate) 
	{
		return 1.0f;
	}
	if(mCurrentState == eLuxEnemyState_Hurt) return 0.5f;
	
	return 0.2f;
}

//-----------------------------------------------------------------------

void cLuxEnemy_Grunt::StartInvestigation(cLuxStateMessage* apMessage, eLuxGruntInvestigationInterest aInterest)
{
	mInvestigationInterest = aInterest;

	mvTempPos = apMessage->mvCustomValue;
	mfTempVal = apMessage->mfCustomValue;

	if (aInterest == eLuxGruntInvestigationInterest_Sound)
		mlTempVal = apMessage->mlCustomValue;

	if (mCurrentState == eLuxEnemyState_Investigate)
		Investigate();
	else
		ChangeState(eLuxEnemyState_Investigate);
}

//-----------------------------------------------------------------------

void cLuxEnemy_Grunt::MoveToInvestigationInterest()
{
	UseMoveStateAnimations();
	SetMoveSpeed(eLuxEnemyMoveSpeed_Walk);

	cAINode* pNode = mpPathfinder->GetNodeAtPos(mvTempPos, 0, 10, true, true, false, NULL, 1);

	if (pNode)
	{
		mpPathfinder->MoveTo(pNode->GetPosition());
	}
	else
	{
		switch (mInvestigationInterest)
		{
		case eLuxGruntInvestigationInterest_Sound:
			gpBase->mpDebugHandler->AddMessage(_W("Could not find node near sound!"), false);
			break;
		case eLuxGruntInvestigationInterest_LightSource:
			gpBase->mpDebugHandler->AddMessage(_W("Could not find node near lantern light origin!"), false);
			break;
		case eLuxGruntInvestigationInterest_Object:
			gpBase->mpDebugHandler->AddMessage(_W("Could not find node near held object!"), false);
			break;
		default: 
			break;
		}

		mpPathfinder->MoveTo(mvTempPos);
	}
}

//-----------------------------------------------------------------------

void cLuxEnemy_Grunt::OnChangeStateToPassive()
{
	if (gpBase->GetDifficulty() != eLuxDifficultyLevel_Hard)
	{
		RemoveMusic(eLuxEnemyMusic_Search);
		mbSearchMusicActive = false;
		mfSearchMusicTime = 0.0f;
	}

	RemoveMusic(eLuxEnemyMusic_Attack);
	gpBase->mpPlayer->RemoveTerrorEnemy(this);
}

//-----------------------------------------------------------------------

void cLuxEnemy_Grunt::PatrolUpdateGoal()
{
	if (mvPatrolNodes.empty())
	{
		ChangeState(eLuxEnemyState_Wait);
		return;
	}

	cLuxEnemyPatrolNode* pPatrolNode = GetCurrentPatrolNode();

	if (pPatrolNode == NULL || pPatrolNode->mpNode == NULL)
	{
		Error("Enemy '%s' has an invalid current patrol node!\n", msName.c_str());

		ChangeState(eLuxEnemyState_Wait);
		return;
	}

	UseMoveStateAnimations();
	mpPathfinder->MoveTo(pPatrolNode->mpNode->GetPosition());
}

//-----------------------------------------------------------------------

void cLuxEnemy_Grunt::PatrolEndOfPath()
{
	/////////////////////////
	// Check if no more nodes
	if (IsAtLastPatrolNode())
	{
		if(!mbIsSeenByPlayer && DistToPlayer() > mfAutoRemoveAtPathEndMinPlayerDistance && mbAutoRemoveAtPathEnd)
		{
			SetActive(false);
			RunCallbackFunc("OnAutoDisabled");
			return;
		}
	}

	/////////////////////////
	// Check patrol node animation
	if (cLuxEnemyPatrolNode* pNode = GetCurrentPatrolNode())
	{
		/* No animation provided
		 */
		if (pNode->msAnimation == "")
		{
			mfWaitTime = pNode->mfWaitTime;
			ChangeState(eLuxEnemyState_Wait);
		}
		/* Animation was set for this patrol node
		 */
		else
		{
			PlayAnim(pNode->msAnimation, pNode->mbLoopAnimation, 0.2f);

			/* If looping, loop for provided wait time
			 */
			if (pNode->mbLoopAnimation)
			{
				SendMessage(eLuxEnemyMessage_TimeOut, pNode->mfWaitTime, true);
				mfWaitTime = 0;
			}
			/* Else, play the anim then wait for provided wait time
			 */
			else
			{
				mfWaitTime = pNode->mfWaitTime;
			}
		}
	}
	else
	{
		mfWaitTime = 0;
		ChangeState(eLuxEnemyState_Wait);
	}

	IncCurrentPatrolNode(true);
}

//-----------------------------------------------------------------------

void cLuxEnemy_Grunt::UpdateStuck(float afTimeStep)
{
	UpdateStuckState();

	if (mbIncStuckState)
		mfStuckState += afTimeStep;
	else
		mfStuckState = 0.0f;
}

//-----------------------------------------------------------------------

void cLuxEnemy_Grunt::UpdateStuckState()
{
	mbIncStuckState = false;

	if (mCurrentState == eLuxEnemyState_Patrol)
	{
		cLuxEnemyPatrolNode* pNode = GetCurrentPatrolNode();

		if (pNode && pNode->mpNode)
		{
			cVector3f vDelta = pNode->mpNode->GetPosition() - mpCharBody->GetFeetPosition();

			vDelta.y = 0.0f;

			const bool bAtNode = vDelta.SqrLength() < 0.5f * 0.5f;

			if (!mpPathfinder->IsMoving() && !bAtNode)
			{
				mbIncStuckState = true;
			}
		}
	}
}

//-----------------------------------------------------------------------

bool cLuxEnemy_Grunt::GetIsStuck(float afThreshold) const
{
	return	mbStuckAtDoor ||
			mfStuckState > (afThreshold * 10.0f) ||
			mpMover->GetStuckCounter() > afThreshold;
}

bool cLuxEnemy_Grunt::CheckIfStuck(float afThreshold)
{
	if (!GetIsStuck(afThreshold))
		return false;

	mfStuckState = 0.0f;
	HandleEnemyStuck();
	return true;
}

//-----------------------------------------------------------------------

void cLuxEnemy_Grunt::HandleEnemyStuck()
{
	//////////////////
	// Stuck at door
	if (mbStuckAtDoor)
	{
		iLuxEntity* pDoorEnt = mpMap->GetEntityByID(mlStuckDoorID);

		// Invalid door
		if (!pDoorEnt || !pDoorEnt->GetAttachEntity())
		{
			mbStuckAtDoor = false;
			mlStuckRetryCount = 0;
			ChangeState(eLuxEnemyState_Reposition);
			return;
		}

		// Attempt to not break open doors
		if (mpMap->GetDoorOpenAmount(mlStuckDoorID) >= (1.0f/2.0f) && mlStuckRetryCount < mlStuckMaxRetryCount)
		{
			mlStuckRetryCount++;
			ChangeState(eLuxEnemyState_Reposition);
			return;
		}

		// Break door if else failed
		if(mlStuckRetryCount >= mlStuckMaxRetryCount)
			AddAgitation(mfAgitationAddHadToBreakDoor);

		mlStuckRetryCount = 0;
		ChangeState(eLuxEnemyState_BreakDoor);
		return;
	}

	//////////////////
	// Stuck at obstacle
	if (mlStuckRetryCount < mlStuckMaxRetryCount)
	{
		mlStuckRetryCount++;
		ChangeState(eLuxEnemyState_Reposition);
		return;
	}

	//////////////////
	// Tried to reposition but didn't help;
	// cheat a little bit.
	mlStuckRetryCount = 0;

	if (mCurrentState == eLuxEnemyState_Patrol)
	{
		const int lNodeCount = static_cast<int>(mvPatrolNodes.size());

		// Invalid patrol state
		if (lNodeCount == 0 || mlCurrentPatrolNode < 0 || mlCurrentPatrolNode >= lNodeCount)
		{
			ChangeState(eLuxEnemyState_Wait);
			return;
		}

		const bool bHasNext = (mlCurrentPatrolNode + 1 < lNodeCount);

		if (bHasNext)
		{
			++mlCurrentPatrolNode;
		}
		else if (mlCurrentPatrolNode > 0)
		{
			--mlCurrentPatrolNode;
		}
		else
		{
			ChangeState(eLuxEnemyState_Wait);
			return;
		}

		// Check if node valid
		if (mvPatrolNodes[mlCurrentPatrolNode].mpNode == NULL)
		{
			ChangeState(eLuxEnemyState_Wait);
			return;
		}

		const cVector3f vNextNodePos = mvPatrolNodes[mlCurrentPatrolNode].mpNode->GetPosition();
		
		if (bHasNext)
		{
			cVector3f vPlayerPos = gpBase->mpPlayer->GetCharacterBody()->GetFeetPosition();
			cVector3f vPlayerForward = gpBase->mpPlayer->GetCharacterBody()->GetForward();
			vPlayerForward.y = 0.0f;

			cVector3f vToNode = vNextNodePos - vPlayerPos;
			vToNode.y = 0.0f;

			if (vPlayerForward.SqrLength() > kEpsilonf)
				vPlayerForward.Normalize();

			if (vToNode.SqrLength() > kEpsilonf)
				vToNode.Normalize();

			const float fDot = cMath::Vector3Dot(vPlayerForward, vToNode);

			const bool bNodeInFront = (fDot > 0.0f);

			// Teleport
			if (!IsSeenByPlayer() && !bNodeInFront)
			{
				GetCharacterBody()->SetFeetPosition(vNextNodePos);
			}
		}

		mpPathfinder->MoveTo(vNextNodePos);
		return;
	}
	else if (mCurrentState == eLuxEnemyState_Alert || mCurrentState == eLuxEnemyState_Hunt || mCurrentState == eLuxEnemyState_Investigate)
	{
		ChangeState(eLuxEnemyState_Search);
	}
	else if (mCurrentState == eLuxEnemyState_Search)
	{
		ChangeState(eLuxEnemyState_Patrol);
	}
}

//-----------------------------------------------------------------------

void cLuxEnemy_Grunt::ResetStuckRetryCount()
{
	if(mPreviousState!=eLuxEnemyState_Reposition)
		mlStuckRetryCount = 0;
}

//-----------------------------------------------------------------------

void cLuxEnemy_Grunt::Reposition()
{
	mpMover->ResetStuckCounter();
	mpPathfinder->Stop();
	UseMoveStateAnimations();
	SetForwardSpeedMul(1.5f);
	SetFOVMul(mPreviousState == eLuxEnemyState_Hunt ? 4.0f : 1.35f);

	mbTempBool = mbStuckAtDoor;

	/* Stuck at an open door */
	if (mbTempBool && mPreviousState != eLuxEnemyState_BreakDoor)
	{
		SetMoveSpeed(eLuxEnemyMoveSpeed_Walk);

		cVector3f vFeetPos = mpCharBody->GetFeetPosition();

		cVector3f vForward = mpCharBody->GetForward();
		vForward.y = 0.0f;
		vForward.Normalize();

		cVector3f vBehindEnemy = vFeetPos - vForward * mfRepositionOffset;

		cVector3f vRight(vForward.z, 0.0f, -vForward.x);
		vRight.Normalize();

		cVector3f vOpenDir = mpMap->GetDoorOpenDirection(mlStuckDoorID);
		vOpenDir.y = 0.0f;

		if (vOpenDir.SqrLength() > kEpsilonf)
		{
			vOpenDir.Normalize();

			const float fSide = cMath::Vector3Dot(vOpenDir, vRight);

			// Biased toward the dir the door opens by a random amount
			const float fSkew = cMath::RandRectf(0.25f, 0.75f);

			if (fSide < 0.0f)
				vRight = cVector3f(0) - vRight;

			cVector3f vTarget = vBehindEnemy + vRight * (mfRepositionOffset * fSkew);

			cAINode* pNode = mpPathfinder->GetNodeAtPos(vTarget, 0.0f, mfRepositionBehindNodeRadius, true, true, true, NULL);

			if (pNode)
				mpPathfinder->MoveTo(pNode->GetPosition());
			else
				ChangeState(mPreviousState);
		}
		else
		{
			ChangeState(mPreviousState);
		}
	}

	/* Stuck by some obstacle */
	else if ((mPreviousState == eLuxEnemyState_BreakDoor || !CanSeePlayer()) || mPreviousState == eLuxEnemyState_Patrol)
	{
		SetMoveSpeed(eLuxEnemyMoveSpeed_Walk);
		cVector3f vFeetPos = mpCharBody->GetFeetPosition();
		cVector3f vForward = mpCharBody->GetForward(); vForward.Normalize();
		cVector3f vBehindEnemy = vFeetPos - vForward * mfRepositionOffset;

		cAINode* pNode = mpPathfinder->GetNodeAtPos(vBehindEnemy, 0.0f, mfRepositionBehindNodeRadius, true, true, true, NULL);
		if (pNode)
		{
			mpPathfinder->MoveTo(pNode->GetPosition());
		}
		else if (!pNode)
		{
			if (mPreviousState == eLuxEnemyState_Patrol) //don't go back to patrol yet, decrement first!
			{
				SendMessage(eLuxEnemyMessage_EndOfPath);
			}
			else
			{
				ChangeState(mPreviousState);
			}
		}
	}
	/* Cannot reach the player
	 */
	else
	{
		SetMoveSpeed(eLuxEnemyMoveSpeed_Run);
		cVector3f vFeetPos = gpBase->mpPlayer->GetCharacterBody()->GetFeetPosition();
		cVector3f vForward = gpBase->mpPlayer->GetCharacterBody()->GetForward(); vForward.Normalize();
		cVector3f vAroundPlayer = 0;
		int lRandPick = cMath::RandRectl(1, 3);

		switch (lRandPick)
		{
		case 1:
		{
			vAroundPlayer = vFeetPos - vForward * mfRepositionOffset;
			break;
		}
		case 2:
		{
			cVector3f vLeft(-vForward.z, 0.0f, vForward.x);
			vLeft.Normalize();
			vAroundPlayer = vFeetPos + vLeft * mfRepositionOffset;
		}
		break;

		case 3:
		{
			cVector3f vRight(vForward.z, 0.0f, -vForward.x);
			vRight.Normalize();
			vAroundPlayer = vFeetPos + vRight * mfRepositionOffset;
		}
		break;
		}

		cAINode* pNode = mpPathfinder->GetNodeAtPos(vAroundPlayer, 0.0f, mfRepositionAroundPlayerNodeRadius, true, true, true, NULL);
		if (pNode)
		{
			mpPathfinder->MoveTo(pNode->GetPosition());
		}
		else
			ChangeState(mPreviousState);
	}
}

//-----------------------------------------------------------------------


void cLuxEnemy_Grunt::Investigate()
{
	/////////////
	//Setup Enemy
	mbTempBool = false;

	ChangeSoundState(eLuxEnemySoundState_Alert);
	SetMoveSpeed(eLuxEnemyMoveSpeed_Walk);
	SendMessage(eLuxEnemyMessage_TimeOut, GetPlayerSoundReactionDelay(), true);
	SetFOVMul(1.1f);
	ResetStuckRetryCount();

	mpPathfinder->Stop();

	///////////////////////////////////////////
	// Decide whether we're investigating sound
	bool bInvestigateSound = (mInvestigationInterest == eLuxGruntInvestigationInterest_Sound);
	mvPrevSoundPos = cVector3f(0.0f);

	///////////////////////////////////////////
	// Decide whether to play notice animation
	// * Skip on any difficulty if previous state was Reposition.
	// * Skip on Hard if the investigation target is already in FOV.
	bool bTargetInFOV = InFOV(mvTempPos) && gpBase->GetDifficulty() == eLuxDifficultyLevel_Hard;
	bool bPlayAnim = !bTargetInFOV && mPreviousState != eLuxEnemyState_Reposition;
	if (bPlayAnim)
	{
		PlayAnim("Notice" + cString::ToString(cMath::RandRectl(1, 2)), false, 0.3f);
		PlaySound(!bInvestigateSound ? msNoticeSoundLong : msNoticeSound, true);
	}
	else
	{
		MoveToInvestigationInterest();
	}

	///////////////////////////////////////////
	// Decide whether we're saving this position into enemy memory.
	bool bSoundFromLastInteractedProp = false;

	if (bInvestigateSound && gpBase->mpPlayer->HasValidLastInteractionData())
	{
		const cVector3f& vPropPos = gpBase->mpPlayer->GetLastInteractedPropPosition();

		if (cMath::Vector3Dist(mvTempPos, vPropPos) <= mfLastInteractedPropMaxDistance)
		{
			bSoundFromLastInteractedProp = true;
		}
	}

	bool bSaveDistractionOrigin = false;

	if (bInvestigateSound)
	{
		///////////////////////////////////////////
		// Sound came from player's last interacted-with object
		if (bSoundFromLastInteractedProp && gpBase->GetDifficulty() == eLuxDifficultyLevel_Hard)
		{
			mbTempBool = true;
			bSaveDistractionOrigin = true;
		}
		///////////////////////////////////////////
		// Ordinary distraction (always the case on easy/normal)
		else
		{
			if (!bTargetInFOV)
			{
				gpBase->mpPlayer->GiveSanityBoost(eLuxPlayerSanityBoost_EnemyDistraction);
			}
			else
			{
				// Enemy noticed the distraction
				mbTempBool = true;
			}
		}
	}
	else // Lamp/Lantern/Object
	{
		mbTempBool = true;
	}

	///////////////////////////////////////////
	// Save position into memory
	if (mbTempBool)
	{
		if (bSaveDistractionOrigin)
		{
			// Enemy remembers the position the distraction was thrown from. NOT player's current pos!
			RememberPlayerPosition(gpBase->mpPlayer->GetLastInteractionPosition());
		}
		else
		{
			RememberPlayerPosition(mvTempPos);
		}
	}

	switch (mInvestigationInterest)
	{
		/////////////////
		// Sound
	case eLuxGruntInvestigationInterest_Sound:
	{
		const tStringVec& vSounds = gpBase->mpMapHandler->GetEnemySoundCallback()->GetEnemyHearableSounds();

		tWString sSoundName = _W("<null>");

		if (mlTempVal >= 0 && mlTempVal < static_cast<int>(vSounds.size()))
		{
			sSoundName = cString::To16Char(vSounds[mlTempVal]);
		}

		const tWString sMessage = _W("Sound '") + sSoundName + _W("' heard at ") + cString::ToStringW(mfTempVal) + _W(" volume.");

		if (!mbTempBool)
		{
			gpBase->mpDebugHandler->AddMessage(sMessage, false);
		}
		else
		{
			gpBase->mpDebugHandler->AddMessage(sMessage + _W(" Remembered."), false);
		}

		break;
	}
	/////////////////
	// Lantern
	case eLuxGruntInvestigationInterest_LightSource:
	{
		gpBase->mpDebugHandler->AddMessage(_W("Enemy noticed light source."), false);

		if (gpBase->GetDifficulty() == eLuxDifficultyLevel_Hard && !gpBase->mpCustomStory && !gpBase->mbGameFullConversion)
		{
			gpBase->UnlockAchievement("Beaconer");
		}
		break;
	}
	/////////////////
	// Object
	case eLuxGruntInvestigationInterest_Object:
	{
		gpBase->mpDebugHandler->AddMessage(_W("Enemy noticed held object."), false);
		break;
	}
	default: break;
	}
}

//-----------------------------------------------------------------------

iPhysicsBody* cLuxEnemy_Grunt::GetDoorImpulseBody(iPhysicsBody* apBody)
{
	if (!apBody || apBody->GetMass() <= 0.0f)
		return NULL;

	iPhysicsBody* pBestBody = apBody;

	for (int i = 0; i < apBody->GetJointNum(); ++i)
	{
		iPhysicsJoint* pJoint = apBody->GetJoint(i);
		if (!pJoint)
			continue;

		iPhysicsBody* pOtherBody = NULL;

		if (pJoint->GetChildBody() == apBody)
			pOtherBody = pJoint->GetParentBody();
		else if (pJoint->GetParentBody() == apBody)
			pOtherBody = pJoint->GetChildBody();

		// dynamicbody <- joint -> dynamicbody relationship
		if (!pOtherBody || pOtherBody->GetMass() <= 0.0f)
			continue;

		if (pOtherBody->GetMass() > pBestBody->GetMass())
			pBestBody = pOtherBody;
	}

	return pBestBody;
}

void cLuxEnemy_Grunt::KickOpenDoor()
{
	iLuxEntity* pDoorEnt = mpMap->GetEntityByID(mlStuckDoorID);
	if (!pDoorEnt)
		return;

	cVector3f vImpulseDir = mpMap->GetDoorOpenDirection(mlStuckDoorID);

	if (vImpulseDir.SqrLength() <= kEpsilonf)
		return;

	vImpulseDir.Normalize();

	mpMap->SetDoorClosed(mlStuckDoorID, false);

	std::set<iPhysicsBody*> setBodies;

	for (int i = 0; i < pDoorEnt->GetBodyNum(); ++i)
	{
		iPhysicsBody* pBody = pDoorEnt->GetBody(i);
		if (!pBody)
			continue;

		iPhysicsBody* pImpulseBody = GetDoorImpulseBody(pBody);

		if (pImpulseBody)
			setBodies.insert(pImpulseBody);
	}

	for (std::set<iPhysicsBody*>::iterator it = setBodies.begin(); it != setBodies.end(); ++it)
		(*it)->AddImpulse(vImpulseDir * mfKickDoorOpenImpulse);
}

//-----------------------------------------------------------------------

float cLuxEnemy_Grunt::GetPlayerSoundReactionDelay() const
{
	float fDiffMul = 1.0f;

	switch (gpBase->GetDifficulty())
	{
	case eLuxDifficultyLevel_Easy:
		fDiffMul *= 2.0f;
		break;
	case eLuxDifficultyLevel_Hard:
		fDiffMul *= 0.5f;
		break;
	}

	fDiffMul = cMath::Interpolate(fDiffMul, mfAgitationMaxPlayerSoundReactionDelayMul, GetAgitationNormalized());
	return cMath::RandRectf(mvPlayerSoundReactionDelay.x, mvPlayerSoundReactionDelay.y) * fDiffMul;
}

//-----------------------------------------------------------------------

float cLuxEnemy_Grunt::GetAlertToHuntDistanceDiv() const
{
	return cMath::Interpolate(1.0f, mfAgitationMaxAlertToHuntDistanceDiv, GetAgitationNormalized());
}
float cLuxEnemy_Grunt::GetAlertRunTowardsToHuntLimitDiv() const
{
	return cMath::Interpolate(1.0f, mfAgitationMaxAlertRunTowardsToHuntLimitDiv, GetAgitationNormalized());
}
float cLuxEnemy_Grunt::GetAlertToInstantHuntDistanceMul() const
{
	return cMath::Interpolate(1.0f, mfAgitationMaxAlertToInstantHuntDistanceMul, GetAgitationNormalized());
}
float cLuxEnemy_Grunt::GetAlertPathUpdateInterval() const
{
	float fDiv = cMath::Interpolate(1.0f,mfAgitationMaxAlertPathUpdateIntervalDiv,GetAgitationNormalized());
	return mfAlertPathUpdateInterval / fDiv;
}
float cLuxEnemy_Grunt::GetLongAttackDistanceMul() const
{
	return cMath::Interpolate(1.0f, mfAgitationMaxLongAttackDistanceMul, GetAgitationNormalized());
}
float cLuxEnemy_Grunt::GetNormalAttackDistanceMul() const
{
	return cMath::Interpolate(1.0f, mfAgitationMaxNormalAttackDistanceMul, GetAgitationNormalized());
}
float cLuxEnemy_Grunt::GetHuntLostPlayerAdditionalTime() const
{
	float fMul = cMath::Interpolate(1.0f, mfAgitationMaxHuntLostPlayerAdditionalTimeMul, GetAgitationNormalized());
	return mfHuntLostPlayerAdditionalTime * fMul;
}
float cLuxEnemy_Grunt::GetSearchEnterDelay() const
{
	float fDiv = cMath::Interpolate(1.0f, mfAgitationMaxSearchEnterDelayDiv, GetAgitationNormalized());
	return cMath::RandRectf(mvSearchEnterDelay.x, mvSearchEnterDelay.y) / fDiv;
}
float cLuxEnemy_Grunt::GetHuntPauseMoveToPlayerDistance() const
{
	float fDiv = cMath::Interpolate(1.0f, mfAgitationMaxHuntPauseMoveToPlayerDistanceDiv, GetAgitationNormalized());
	return mfHuntPauseMoveToPlayerDistance / fDiv;
}
float cLuxEnemy_Grunt::GetAmbientSoundTimerRate() const
{
	if (gpBase->GetDifficulty() < mAgitationMinDifficulty)
		return 1.0f;

	return GetAgitationNormalized();
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// SAVE DATA STUFF
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

kBeginSerialize(cLuxEnemy_Grunt_SaveData, iLuxEnemy_SaveData)

kSerializeVar(mlStuckRetryCount, eSerializeType_Int32)
kSerializeVar(mlHuntWanderRetryCount, eSerializeType_Int32)
kSerializeVar(mInvestigationInterest, eSerializeType_Int32)
kSerializeVar(mvPrevSoundPos, eSerializeType_Vector3f)

kSerializeVar(mfSearchMusicTime, eSerializeType_Float32)
kSerializeVar(mfSearchMusicCooldown, eSerializeType_Float32)
kSerializeVar(mbSearchMusicActive, eSerializeType_Bool)

kSerializeVar(mvEnabledSoundMinMaxDist, eSerializeType_Vector2f)
kSerializeVar(mbUseEnabledSound, eSerializeType_Bool)
kSerializeVar(mbEnabledSoundTriggered, eSerializeType_Bool)

kEndSerialize()

//-----------------------------------------------------------------------

iLuxEntity_SaveData* cLuxEnemy_Grunt::CreateSaveData()
{
	return hplNew(cLuxEnemy_Grunt_SaveData, ());
}

//-----------------------------------------------------------------------

void cLuxEnemy_Grunt::SaveToSaveData(iLuxEntity_SaveData* apSaveData)
{
	//////////////////
	//Init
	super_class::SaveToSaveData(apSaveData);
	cLuxEnemy_Grunt_SaveData *pData = static_cast<cLuxEnemy_Grunt_SaveData*>(apSaveData);

	kCopyToVar(pData, mlStuckRetryCount);
	kCopyToVar(pData, mlHuntWanderRetryCount);
	pData->mInvestigationInterest = static_cast<int>(mInvestigationInterest);
	kCopyToVar(pData, mvPrevSoundPos);
	kCopyToVar(pData, mfSearchMusicTime);
	kCopyToVar(pData, mfSearchMusicCooldown);
	kCopyToVar(pData, mbSearchMusicActive);
	kCopyToVar(pData, mvEnabledSoundMinMaxDist);
	kCopyToVar(pData, mbUseEnabledSound);
	kCopyToVar(pData, mbEnabledSoundTriggered);
}

//-----------------------------------------------------------------------

void cLuxEnemy_Grunt::LoadFromSaveData(iLuxEntity_SaveData* apSaveData)
{
	//////////////////
	//Init
	super_class::LoadFromSaveData(apSaveData);
	cLuxEnemy_Grunt_SaveData *pData = static_cast<cLuxEnemy_Grunt_SaveData*>(apSaveData);

	//////////////////
	//Set variables
	kCopyFromVar(pData, mlStuckRetryCount);
	kCopyFromVar(pData, mlHuntWanderRetryCount);
	mInvestigationInterest = static_cast<eLuxGruntInvestigationInterest>(pData->mInvestigationInterest);
	kCopyFromVar(pData, mvPrevSoundPos);
	kCopyFromVar(pData, mfSearchMusicTime);
	kCopyFromVar(pData, mfSearchMusicCooldown);
	kCopyFromVar(pData, mbSearchMusicActive);
	kCopyFromVar(pData, mvEnabledSoundMinMaxDist);
	kCopyFromVar(pData, mbUseEnabledSound);
	kCopyFromVar(pData, mbEnabledSoundTriggered);

	////////////////////////
	// Handle changed enums
	if (mCurrentState >= eLuxEnemyState_PigEnumStart) mCurrentState = eLuxEnemyState_LastEnum;
	if (mNextState >= eLuxEnemyState_PigEnumStart) mNextState = eLuxEnemyState_LastEnum;
	if (mPreviousState >= eLuxEnemyState_PigEnumStart) mPreviousState = eLuxEnemyState_LastEnum;
}

//-----------------------------------------------------------------------

void cLuxEnemy_Grunt::SetupSaveData(iLuxEntity_SaveData *apSaveData)
{
	super_class::SetupSaveData(apSaveData);
}


//-----------------------------------------------------------------------

