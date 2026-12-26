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

#include "LuxEnemy.h"
#include <algorithm>

#include "LuxEnemyMover.h"
#include "LuxEnemyPathfinder.h"

#include "LuxMap.h"
#include "LuxMapHelper.h"
#include "LuxMapHandler.h"
#include "LuxPlayer.h"
#include "LuxPlayerHelpers.h"
#include "LuxPlayerState_InteractGrab.h"
#include "LuxInteractConnections.h"
#include "LuxMusicHandler.h"
#include "LuxEffectRenderer.h"
#include "LuxMoveState_Normal.h"
#include "LuxDebugHandler.h"
#include "LuxProgressLogHandler.h"
#include "LuxHelpFuncs.h"

#include "LuxProp.h"
#include "LuxProp_Object.h"

//////////////////////////////////////////////////////////////////////////
// Global Vars
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

tWString gsLuxEnemyStates[] =
{
	_W("Idle"),
	_W("GoHome"),

	_W("Wait"),
	_W("Patrol"),
	_W("Investigate"),
	_W("Alert"),
	_W("Search"),
	_W("Eat"),

	_W("Hurt"),
	
	_W("Hunt"),
	_W("HuntPause"),
	_W("HuntWander"),
	
	_W("AttackMeleeShort"),
	_W("AttackMeleeLong"),
	_W("AttackRange"),
	_W("BreakDoor"),
	
	_W("Dead"),
	
	_W("Re-position"),

	_W("NULL"), // End of pre-Pig states
	
	_W("Flee"),
	_W("Stalk"),
	_W("Track"),
	
	_W("NULL")
};

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// LOOK-AT
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

bool cLuxEnemyLookAt::Update(float afTimeStep, const cVector3f& avEnemyPosition)
{
	if (mfMaxDistance >= 0.0f)
	{
		const cVector3f vDelta = mvWhere - avEnemyPosition;
		const float fDistanceSq = cMath::Vector3Dot(vDelta, vDelta);
		const float fMaxDistanceSq = mfMaxDistance * mfMaxDistance;

		if (fDistanceSq > fMaxDistanceSq)
			return false;
	}

	if (mfRemainingTime >= 0.0f)
	{
		mfRemainingTime -= afTimeStep;

		if (mfRemainingTime <= 0.0f)
			return false;
	}

	return true;
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// LOADER
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

iLuxEnemyLoader::iLuxEnemyLoader(const tString& asName) : cEntityLoader_Object(asName)
{
	mfDefaultMaxFocusDistance = gpBase->mpGameCfg->GetFloat("Player_Interaction", "Default_DefaultMaxFocusDist",0);
}

//-----------------------------------------------------------------------

void iLuxEnemyLoader::BeforeLoad(cXmlElement *apRootElem, const cMatrixf &a_mtxTransform,cWorld *apWorld, cResourceVarsObject *apInstanceVars)
{

}

//-----------------------------------------------------------------------

static eLuxEnemyPoseType ToPoseType(const tString& asPose)
{
	tString sLowStr = cString::ToLowerCase(asPose);

	if(sLowStr == "biped") return eLuxEnemyPoseType_Biped;
	if(sLowStr == "quadruped") return eLuxEnemyPoseType_Quadruped;

	Error("Pose type '%s' does not exist! Using biped\n", asPose.c_str());
	return eLuxEnemyPoseType_Biped;
}

//-----------------------------------------------------------------------

void iLuxEnemyLoader::AfterLoad(cXmlElement *apRootElem, const cMatrixf &a_mtxTransform,cWorld *apWorld, cResourceVarsObject *apInstanceVars)
{
	cLuxMap *pMap = gpBase->mpCurrentMapLoading;
	if(pMap==NULL) return;
	
	iLuxEnemy *pEnemy = CreateEnemy(mpEntity->GetName(), mlID,pMap);

	//////////////////////////////
	// Setup mesh entity
	mpEntity->Stop();
	//mpEntity->SetNormalizeAnimationWeights(false);

	//////////////////////////////
	// Set data
	pEnemy->mpWorld = apWorld;
	pEnemy->msFileName = msFileName;
	pEnemy->m_mtxOnLoadTransform = a_mtxTransform;
	pEnemy->mvOnLoadScale = mvScale;

	pEnemy->mpMeshEntity = mpEntity;

	pEnemy->mvLights = mvLights;
	pEnemy->mvParticleSystems = mvParticleSystems;
	pEnemy->mvBillboards = mvBillboards;
	pEnemy->mvBeams = mvBeams;
	
	//////////////////////////////
	// Load base properties
	pEnemy->mbKillable = GetVarBool("Killable", false);	

	pEnemy->mfHealth = GetVarFloat("Health", 100);
	pEnemy->mlToughness = GetVarInt("Toughness", 0);

	pEnemy->mfSightRange = GetVarFloat("SightRange", 0);
	pEnemy->mfDarknessSightRange = GetVarFloat("DarknessSightRange", 0);
	pEnemy->mfHearVolume = GetVarFloat("HearVolume", 0);

	pEnemy->mfFOV = cMath::ToRad(GetVarFloat("FOV", 0));
	pEnemy->mfFOVXMul = GetVarFloat("FOVXMul", 1);

	pEnemy->mfMaxRegenHealth = GetVarFloat("MaxRegenHealth", 100);
	pEnemy->mfRegenHealthSpeed = GetVarFloat("RegenHealthSpeed", 0);

	pEnemy->mfAgitationDecreaseSpeed = GetVarFloat("AgitationDecreaseSpeed", 1.75f);
	pEnemy->mfMaxAgitation = GetVarFloat("MaxAgitation", 100.0f);
	pEnemy->mAgitationMinDifficulty =  (eLuxDifficultyLevel)cMath::Clamp(
		GetVarInt("AgitationMinDifficulty", (int)eLuxDifficultyLevel_Hard),
											(int)eLuxDifficultyLevel_Easy,
											(int)eLuxDifficultyLevel_Hard);

	pEnemy->mfAgitationMaxFOVMul = cMath::Max(GetVarFloat("AgitationMaxFOVMul", 1.2f), 1.0f);
	pEnemy->mfAgitationMaxMoveSpeedMul = cMath::Max(GetVarFloat("AgitationMaxMoveSpeedMul", 1.05f), 1.0f);

	pEnemy->mfActivationDistance = GetVarFloat("ActivationDistance", 0);

	pEnemy->msDangerMusic = GetVarString("DangerMusic", "");
	pEnemy->mlDangerMusicPrio = GetVarInt("DangerMusicPrio", 0);
	
	pEnemy->msMusic[eLuxEnemyMusic_Search] = GetVarString("SearchMusic", "");
	pEnemy->mlMusicPrio[eLuxEnemyMusic_Search] = GetVarInt("SearchMusicPrio", 0);

	pEnemy->msMusic[eLuxEnemyMusic_Attack] = GetVarString("AttackMusic", "");
	pEnemy->mlMusicPrio[eLuxEnemyMusic_Attack] = GetVarInt("AttackMusicPrio", 0);

	pEnemy->mfDangerMusicActivationDistance = GetVarFloat("DangerMusicActivationDistance", 5.0f);

	pEnemy->mbAutoRemoveAtPathEnd = GetVarBool("AutoRemoveAtPathEnd", true);

	pEnemy->mfLightLevelUpdateRate = GetVarFloat("LightLevelUpdateRate", 0.25f);
	pEnemy->mfPlayerLightThreshold = GetVarFloat("PlayerLightThreshold", 0.65f);

	//////////////////////////////
	// AI base properties
	pEnemy->mfPlayerSearchMaxAngle = cMath::ToRad(GetVarFloat("PlayerSearchMaxAngle", 0));
	pEnemy->mfPlayerSearchMinDistMul = GetVarFloat("PlayerSearchMinDistMul", 0);
	pEnemy->mfPlayerSearchMaxDistMul = GetVarFloat("PlayerSearchMaxDistMul", 0);
	pEnemy->mfPlayerSearchTime = GetVarFloat("PlayerSearchTime", 0);

	pEnemy->mfPlayerPatrolMaxAngle = cMath::ToRad(GetVarFloat("PlayerPatrolMaxAngle", 0));
	pEnemy->mfPlayerPatrolMinDist = GetVarFloat("PlayerPatrolMinDist", 0);
	pEnemy->mfPlayerPatrolMaxDist = GetVarFloat("PlayerPatrolMaxDist", 0);

	pEnemy->mlMaxLastKnownPlayerPos = GetVarInt("PlayerPositionMaxMemory", 5);

    //////////////////////////////
	// Load character body
	iCharacterBody *pCharBody = apWorld->GetPhysicsWorld()->CreateCharacterBody(msName, GetVarVector3f("Body_Size", 1));
	
	pCharBody->SetMass(					GetVarFloat("Body_Mass", 1));
	pCharBody->SetMaxNoSlideSlopeAngle(cMath::ToRad(GetVarFloat("Body_MaxNoSlideSlopeAngle",0) ) );
	pCharBody->SetMaxPushMass(			GetVarFloat("Body_MaxPushMass",0) );
	pCharBody->SetPushForce(			GetVarFloat("Body_PushForce",0) );
	pCharBody->SetCharacterMaxPushMass(	GetVarFloat("Body_CharacterMaxPushMass",0) );
	pCharBody->SetCharacterPushForce(	GetVarFloat("Body_CharacterPushForce",0) );
	pCharBody->SetMaxStepSize(			GetVarFloat("Body_MaxStepSize",0) );
	pCharBody->SetStepClimbSpeed(		GetVarFloat("Body_StepClimbSpeed",0) );

	pEnemy->m_mtxCharMeshOffset = cMath::MatrixRotate(  cMath::Vector3ToRad(GetVarVector3f("Body_OffsetRot", 0)), eEulerRotationOrder_XYZ);
	pEnemy->m_mtxCharMeshOffset.SetTranslation( GetVarVector3f("Body_OffsetTrans", 0)- cVector3f(0,pCharBody->GetSize().y/2,0) );

	pCharBody->SetEntity(pEnemy->mpMeshEntity);
	pCharBody->SetEntityOffset(pEnemy->m_mtxCharMeshOffset);
	pCharBody->SetUseEntitySmoothYPos(true);
	pCharBody->SetEntitySmoothYSpeed(20);

	pCharBody->SetFeetPosition(mpEntity->GetWorldPosition());

    pCharBody->SetUserData(pEnemy);
	pEnemy->mpCharBody = pCharBody;

	///////////////////////////////////////////////////////////////
	//Variables for head rotation
	tStringVec vBoneNameVec;
	cString::GetStringVec(GetVarString("MoveHeadBones", ""), vBoneNameVec);
	tFloatVec vBoneMulVec;
	cString::GetFloatVec(GetVarString("MoveHeadBoneMuls", ""), vBoneMulVec);

	if (mpMesh->GetSkeleton() == NULL)
	{
		Error("Enemy '%s' is missing skeleton!\n", msFileName.c_str());
	}
	else if (vBoneNameVec.size() == 0 || vBoneNameVec.size() != vBoneMulVec.size())
	{
		Error("MoveHeadBones array is empty or do not match size of MoveHeadBoneMuls for enemy '%s'\n", msFileName.c_str());
	}
	else
	{
		pEnemy->mvHeadMoveBones.resize(vBoneNameVec.size());
		for (size_t i = 0; i < vBoneNameVec.size(); ++i)
		{
			cLuxProp_EnemyHeadMoveBone& boneData = pEnemy->mvHeadMoveBones[i];

			//////////////////
			//Bone index
			boneData.mlBoneIdx = mpMesh->GetSkeleton()->GetBoneIndexByName(vBoneNameVec[i]);
			if (boneData.mlBoneIdx < 0)
			{
				Error("Move head bone '%s' does not exist in '%s'!\n",vBoneNameVec[i].c_str(),msFileName.c_str());
				continue;
			}

			//////////////////
			//Multiplier
			boneData.mfMul = vBoneMulVec[i];

			//////////////////
			//Rotation vector (figure out what local coord becomes up (0,1,0) in bone
			cBone* pBone = mpMesh->GetSkeleton()->GetBoneByIndex(boneData.mlBoneIdx);
			cMatrixf mtxInvWorldBone = cMath::MatrixInverse(pBone->GetWorldTransform());
			boneData.mvRotVec = cMath::Vector3Normalize(cMath::MatrixMul(mtxInvWorldBone, cVector3f(0, 1, 0)));
		}
	}

	pEnemy->mfHeadMoveSpeedMul = GetVarFloat("HeadMoveSpeedMul", 0);
	pEnemy->mfHeadMoveMaxSpeed = GetVarFloat("HeadMoveMaxSpeed", 0);
	pEnemy->mfMaxHeadAngle = cMath::ToRad(GetVarFloat("MaxHeadAngle", 0));

	//////////////////////////////
	// Load default movement speeds
	pEnemy->mfDefaultForwardSpeed[eLuxEnemyPoseType_Biped][eLuxEnemyMoveSpeed_Walk] =	GetVarFloat("Walk_ForwardSpeed", 0);
	pEnemy->mfDefaultBackwardSpeed[eLuxEnemyPoseType_Biped][eLuxEnemyMoveSpeed_Walk] =	GetVarFloat("Walk_BackwardSpeed", 0);
	pEnemy->mfDefaultForwardAcc[eLuxEnemyPoseType_Biped][eLuxEnemyMoveSpeed_Walk] =		GetVarFloat("Walk_ForwardAcc", 0);
	pEnemy->mfDefaultForwardDeacc[eLuxEnemyPoseType_Biped][eLuxEnemyMoveSpeed_Walk] =	GetVarFloat("Walk_ForwardDeacc", 0);

	pEnemy->mfDefaultForwardSpeed[eLuxEnemyPoseType_Biped][eLuxEnemyMoveSpeed_Run] =	GetVarFloat("Run_ForwardSpeed", 0);
	pEnemy->mfDefaultBackwardSpeed[eLuxEnemyPoseType_Biped][eLuxEnemyMoveSpeed_Run] =	GetVarFloat("Run_BackwardSpeed", 0);
	pEnemy->mfDefaultForwardAcc[eLuxEnemyPoseType_Biped][eLuxEnemyMoveSpeed_Run] =		GetVarFloat("Run_ForwardAcc", 0);
	pEnemy->mfDefaultForwardDeacc[eLuxEnemyPoseType_Biped][eLuxEnemyMoveSpeed_Run] =	GetVarFloat("Run_ForwardDeacc", 0);

	pEnemy->mfDefaultForwardSpeed[eLuxEnemyPoseType_Quadruped][eLuxEnemyMoveSpeed_Walk] =	0;
	pEnemy->mfDefaultBackwardSpeed[eLuxEnemyPoseType_Quadruped][eLuxEnemyMoveSpeed_Walk] =	0;
	pEnemy->mfDefaultForwardAcc[eLuxEnemyPoseType_Quadruped][eLuxEnemyMoveSpeed_Walk] =		0;
	pEnemy->mfDefaultForwardDeacc[eLuxEnemyPoseType_Quadruped][eLuxEnemyMoveSpeed_Walk] =	0;

	pEnemy->mfDefaultForwardSpeed[eLuxEnemyPoseType_Quadruped][eLuxEnemyMoveSpeed_Run] =	0;
	pEnemy->mfDefaultBackwardSpeed[eLuxEnemyPoseType_Quadruped][eLuxEnemyMoveSpeed_Run] =	0;
	pEnemy->mfDefaultForwardAcc[eLuxEnemyPoseType_Quadruped][eLuxEnemyMoveSpeed_Run] =		0;
	pEnemy->mfDefaultForwardDeacc[eLuxEnemyPoseType_Quadruped][eLuxEnemyMoveSpeed_Run] =	0;


	//////////////////////////////
	// Load movement variables
	pEnemy->mfTurnSpeedMul = GetVarFloat("TurnSpeedMul", 1);
	pEnemy->mfTurnMaxSpeed = GetVarFloat("TurnMaxSpeed", 1);
	pEnemy->mfTurnMinBreakAngle = cMath::ToRad(GetVarFloat("TurnMinBreakAngle", 1));
	pEnemy->mfTurnBreakMul = GetVarFloat("TurnBreakMul", 1);

	pEnemy->mfMoveSpeedAnimMul =	GetVarFloat("MoveSpeedAnimMul", 1);

	pEnemy->mfStoppedToWalkSpeed[eLuxEnemyPoseType_Biped] =	GetVarFloat("StoppedToWalkSpeed", 0);
	pEnemy->mfWalkToStoppedSpeed[eLuxEnemyPoseType_Biped] =	GetVarFloat("WalkToStoppedSpeed", 0);
	pEnemy->mfWalkToRunSpeed[eLuxEnemyPoseType_Biped] =		GetVarFloat("WalkToRunSpeed", 0);
	pEnemy->mfRunToWalkSpeed[eLuxEnemyPoseType_Biped] =		GetVarFloat("RunToWalkSpeed", 0);

	pEnemy->mfStoppedToWalkSpeed[eLuxEnemyPoseType_Quadruped] =	0;
	pEnemy->mfWalkToStoppedSpeed[eLuxEnemyPoseType_Quadruped] = 0;
	pEnemy->mfWalkToRunSpeed[eLuxEnemyPoseType_Quadruped] =		0;
	pEnemy->mfRunToWalkSpeed[eLuxEnemyPoseType_Quadruped] =		0;

	pEnemy->mfWaterStepSpeedWalk = GetVarFloat("WaterStepSpeedWalk", 0);
	pEnemy->mfWaterStepSpeedRun = GetVarFloat("WaterStepSpeedRun", 0);
	pEnemy->mfWaterStepSpeedMisc = GetVarFloat("WaterStepSpeedMisc", 0);
	
	pEnemy->mbMakesStepsSounds = GetVarBool("MakesStepsSounds", false);

	//////////////////////////////
	// Load hit variables
	pEnemy->msHitPS[eLuxWeaponHitType_Sword] = GetVarString("HitPS_Sword");
	pEnemy->msHitSound[eLuxWeaponHitType_Sword] = GetVarString("HitSound_Sword");

	pEnemy->msHitPS[eLuxWeaponHitType_Club] = GetVarString("HitPS_Club");
	pEnemy->msHitSound[eLuxWeaponHitType_Club] = GetVarString("HitSound_Club");

	pEnemy->msHitPS[eLuxWeaponHitType_Bullet] = GetVarString("HitPS_Bullet");
	pEnemy->msHitSound[eLuxWeaponHitType_Bullet] = GetVarString("HitSound_Bullet");
	
	pEnemy->msHitPS[eLuxWeaponHitType_Dud] = GetVarString("HitPS_Dud");
	pEnemy->msHitSound[eLuxWeaponHitType_Dud] = GetVarString("HitSound_Dud");

	//////////////////////////////
	// Load attack variables
	pEnemy->mfNormalAttackDistance = GetVarFloat("NormalAttackDistance", 0);

	LoadAttackDamageData("Normal", &pEnemy->mNormalAttackDamage);
	LoadAttackDamageData("BreakDoor", &pEnemy->mBreakDoorAttackDamage);
	LoadAttackSizeData("Normal", &pEnemy->mNormalAttackSize, pEnemy, apWorld); 
	
	
	//////////////////////////////
	// Load ambient sounds
	pEnemy->msAmbientSound[eLuxEnemySoundState_Idle] = GetVarString("AmbientSound_Idle");
	pEnemy->mfAmbientSoundMinTime[eLuxEnemySoundState_Idle] = GetVarFloat("AmbientMinTime_Idle");
	pEnemy->mfAmbientSoundMaxTime[eLuxEnemySoundState_Idle] = GetVarFloat("AmbientMaxTime_Idle");

	pEnemy->msAmbientSound[eLuxEnemySoundState_Alert] = GetVarString("AmbientSound_Alert");
	pEnemy->mfAmbientSoundMinTime[eLuxEnemySoundState_Alert] = GetVarFloat("AmbientMinTime_Alert");
	pEnemy->mfAmbientSoundMaxTime[eLuxEnemySoundState_Alert] = GetVarFloat("AmbientMaxTime_Alert");

	pEnemy->msAmbientSound[eLuxEnemySoundState_Hunt] = GetVarString("AmbientSound_Hunt");
	pEnemy->mfAmbientSoundMinTime[eLuxEnemySoundState_Hunt] = GetVarFloat("AmbientMinTime_Hunt");
	pEnemy->mfAmbientSoundMaxTime[eLuxEnemySoundState_Hunt] = GetVarFloat("AmbientMaxTime_Hunt");

	for(size_t i=0; i<eLuxEnemySoundState_LastEnum; ++i)
		gpBase->PreloadSound(pEnemy->msAmbientSound[i]);
	
	//////////////////////////////
	// Load type specific Properties
	LoadVariables(pEnemy, apRootElem);

	//////////////////////////////
	// Extra setup

	pEnemy->SetupAfterLoad(apWorld);

	//Add to the current map
	pMap->AddEntity(pEnemy);

	pEnemy->SetActive(mbActive);

	///////////////////////////////
	// Instance vars
	if(apInstanceVars)
	{
		pEnemy->msCallbackFunc = apInstanceVars->GetVarString("CallbackFunc", "");
		pEnemy->mbDisableTriggers = apInstanceVars->GetVarBool("DisableTriggers", false);
		pEnemy->mbHallucination =  apInstanceVars->GetVarBool("Hallucination", false);
		pEnemy->mfHallucinationEndDist = apInstanceVars->GetVarFloat("HallucinationEndDist", 3.0f);

		pEnemy->mCurrentPose = ToPoseType(apInstanceVars->GetVarString("Pose", "biped"));

		LoadInstanceVariables(pEnemy, apInstanceVars);
	}
}

//-----------------------------------------------------------------------

eLuxDamageType iLuxEnemyLoader::ToDamageType(const tString& asType)
{
	tString sLowType = cString::ToLowerCase(asType);

	if(sLowType == "bloodsplat") return eLuxDamageType_BloodSplat;
	if(sLowType == "claws") return eLuxDamageType_Claws;
	if(sLowType == "slash") return eLuxDamageType_Slash;

	Error("Damage type '%s' does not exist!\n", asType.c_str());
	return eLuxDamageType_BloodSplat;
}

//-----------------------------------------------------------------------


void iLuxEnemyLoader::LoadAttackDamageData(const tString &asPrefix, cEnemyAttackDamageData *apData)
{
	cVector2f vDamageMinMax = GetVarVector2f(asPrefix+"AttackDamage", 0);
	cVector2f vForceAndMaxImpulse = GetVarVector2f(asPrefix+"AttackForce", 0);
	apData->msHitSound = GetVarString(asPrefix+"AttackHitSound", "");
	apData->mlStrength = GetVarInt(asPrefix+"AttackStrength", 0);
	apData->mfMinDamage = vDamageMinMax.x;
	apData->mfMaxDamage = vDamageMinMax.y;
	apData->mfForce = vForceAndMaxImpulse.x;
	apData->mfMaxImpulse = vForceAndMaxImpulse.y;
	apData->mDamageType =  ToDamageType(GetVarString(asPrefix+"DamageType","bloodsplat"));
	gpBase->PreloadSound(apData->msHitSound);
}

//-----------------------------------------------------------------------

void iLuxEnemyLoader::LoadAttackSizeData(const tString &asPrefix, cEnemyAttackSizeData *apData, iLuxEnemy *apEnemy, cWorld *apWorld)
{
	cVector3f vSize = GetVarVector3f(asPrefix+"DamageSize", 0);
	apData->mvOffset = GetVarVector3f(asPrefix+"DamageOffset", 0);
	apData->mlShapeIdx = apEnemy->CreateAttackShape(apWorld,vSize);
}


//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// CONSTRUCTORS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

iLuxEnemy::iLuxEnemy(const tString &asName, int alID, cLuxMap *apMap, eLuxEnemyType aEnemyType) : iLuxEntity(asName,alID,apMap, eLuxEntityType_Enemy)
{
	mEnemyType = aEnemyType;

	mbRemoveOnMapLeave = true;

	mbUseAnimations = true;

	mbPlayerHeldObjectSeen = false;

	mbCausesSanityDecrease = true;
	mbCausesSanityDecreaseAsDefault = true;

	mNextState = eLuxEnemyState_Idle;
	mCurrentState = eLuxEnemyState_LastEnum;
	mPreviousState = eLuxEnemyState_LastEnum;
	
	mSoundState = eLuxEnemySoundState_Silent;

	mpCurrentSound = NULL;
	mlCurrentSoundID = -1;
	mpCurrentPrioSound = NULL;
	mlCurrentPrioSoundID = -1;

	mfAmbientSoundCount = 0;

	mfInLanternLightCount = 0;
	mfLookForPlayerCount =0;
	mbCanSeePlayer = false;
	mlPlayerInLOSCount =0;
	mbPlayerDetected = false;
	mbPlayerInRange = false;

	mfCheckAtDoorCount =0;
	mbStuckAtDoor = false;

	mfForwardSpeed = 1;
	mfBackwardSpeed =1;
	mfForwardAcc =1;
	mfForwardDeacc =1;

	mfForwardSpeedMul = 1.0f;

	mfDarknessGlowAlpha =0;
	mfDarknessGlowUpdateCount =0;

	mfLightLevelUpdateCount = 0;
	mfPreviousLightLevel = 0;
	mfCurrentLightLevel = 0;

	mfPlayerLightBase = 0;

	mfAgitation =0;

	SetFOVMul(1.0f);

	mpCurrentAnimation = NULL;

	mbAnimationIsSpeedDependant = false;
	mfAnimationSpeedMul = 1;
	mbUseMoveAnimWhenCurrentIsOver = true;

	mpLastSearchNode = NULL;

	mfDamageCount =0;

	mbPlayerLossHandled = false;
	mvLastPlayerPositions.clear();
	mvPendingSearchPositions.clear();
	mvLastKnownPlayerPos =0;
	mfLastPlayerPosCount =0;

	mlCurrentPatrolNode = 0;

	mlAttackHitCounter =0;

	mbTempBool = false;

	mbVisibleByPlayer = false;
	mbIsSeenByPlayer = false;

	mbDisabled = false;

	mbDisableTriggers = false;

	mbAutoRemoveOutOfRange = true;

	mbForcedPlayerHunt = false;

	mbHallucination = false;
	mfHallucinationEndDist = 3.0f;
	
	mfEnemyDarknessGlowMaxDistance = gpBase->mpGameCfg->GetFloat("Enemy", "EnemyDarknessGlowMaxDistance",0);
	mfDarknessGlowAlphaGoal = 0.0f;

	mfPlayerInDarknessLightLevel = 0.35f;
	mfCrouchVisibleRangeMul = 0.5f;

	m_mtxCharMeshOffset = cMatrixf::Identity;

	mfCheckGroundRayCount =0;
	mlMaxGroundCheckDists = 3;
	mbAlignEntityWithGroundRay = false;

	mbInWater = false;
	mfWaterSurfaceY = 0;
	mpWaterSurfaceData = NULL;

	mbSkipVisibilityRangeHandicaps = false;

	mfHeadAngle = 0;
	mpEnemyLookAt = NULL;

	mCurrentPose = eLuxEnemyPoseType_Biped;

	mlLostPlayerCount = 0;

	for(int i=0; i<eLuxEnemyPoseType_LastEnum; ++i)
	for(int j=0; j<eLuxEnemyMoveType_LastEnum; ++j)
	{
		msBackwardAnimationName[j][i] = "Backward";
		msIdleAnimationName[j][i] = "Idle";
		msWalkAnimationName[j][i] = "Walk";
		msRunAnimationName[j][i] = "Run";
	}

	mbUseTerrorSound = true;
	mbSearchMusicEnabled = true;
	mbHuntMusicEnabled = true;
	mbDangerMusicEnabled = true;
}

//-----------------------------------------------------------------------

iLuxEnemy::~iLuxEnemy()
{
	cWorld *pWorld = mpMap->GetWorld();
	iPhysicsWorld *pPhysicsWorld = pWorld->GetPhysicsWorld();
	
	StopEnemyLookAt();

	////////////////////
	// Destroy graphics
	{
		//Mesh entity
		if(mpMeshEntity) pWorld->DestroyMeshEntity(mpMeshEntity);

		//Lights
		for(size_t i=0; i<mvLights.size(); ++i) pWorld->DestroyLight(mvLights[i]);
		
		//Particle systems
		for(size_t i=0; i<mvParticleSystems.size(); ++i) 
		{
			cParticleSystem *pPS = mvParticleSystems[i];
			if(pPS && pWorld->ParticleSystemExists(pPS)) pPS->Kill();
		}

		//Billboards
		for(size_t i=0; i<mvBillboards.size(); ++i)	pWorld->DestroyBillboard(mvBillboards[i]);
		
		//Beams
		for(size_t i=0; i<mvBeams.size(); ++i)		pWorld->DestroyBeam(mvBeams[i]);
	}

	////////////////////
	// Destroy attack shapes
	for(size_t i=0; i<mvAttackShapes.size();++i)
	{
		pPhysicsWorld->DestroyShape(mvAttackShapes[i]);
	}

	////////////////////
	// Physics
	if(mpCharBody)
	{
		pPhysicsWorld->DestroyCharacterBody(mpCharBody);
	}

	////////////////////
	// Destroy Helpers
	hplDelete(mpPathfinder);
	hplDelete(mpMover);
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// PUBLIC METHODS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

void iLuxEnemy::SetupAfterLoad(cWorld *apWorld)
{
	///////////////////////
	// Create helpers
	mpMover = hplNew(cLuxEnemyMover, (this,mpCharBody));
	mpPathfinder = hplNew(cLuxEnemyPathfinder, (this,mpMover));
	
	///////////////////////
	// Setup implemented 
	mpPathfinder->SetupAfterLoad(apWorld);
	mpMover->SetupAfterLoad(apWorld);

	///////////////////////
	// Setup implemented 
	OnSetupAfterLoad(apWorld);

	///////////////////////
	// Setup default move speeds
	SetMoveSpeed(eLuxEnemyMoveSpeed_Walk);
}

//-----------------------------------------------------------------------

void iLuxEnemy::AfterWorldLoad()
{
	mpPathfinder->AfterWorldLoad();

	OnAfterWorldLoad();
}

//-----------------------------------------------------------------------

void iLuxEnemy::OnMapEnter()
{
	mvStartPosition = mpCharBody->GetFeetPosition() + cVector3f(0,0.1f, 0);

	mfCurrentLightLevel = GetLightLevelAtEnemy();
	mfPreviousLightLevel = mfCurrentLightLevel;
	mfPlayerLightBase = mfCurrentLightLevel;
	mfLightLevelUpdateCount = 0.0f;
}

void iLuxEnemy::OnMapLeave()
{
	if(mbRemoveOnMapLeave)
		SetActive(false);
}

//-----------------------------------------------------------------------

void iLuxEnemy::OnUpdate(float afTimeStep)
{
	if(mbDisabled) return;

	//In case the update is called in save or anyhting else that just want a quick update, we do not want to be updated.
	//Enemies can be disabled when player is not properly placed and the like.
	if(afTimeStep < gpBase->mpEngine->GetStepSize()*0.8f)
	{
		return;
	}

	//////////////////////
	// Helpers
	mpPathfinder->OnUpdate(afTimeStep);
	mpMover->OnUpdate(afTimeStep);

	//////////////////////
	// Agitation
	UpdateAgitation(afTimeStep);

	//////////////////////
	// Damage count
	UpdateDamageCount(afTimeStep);

	//////////////////////
	// Senses
	if(mfHealth > 0)
	{
		// Sight
		UpdateCanSeePlayer(afTimeStep);
		
		// Detection
		UpdatePlayerDetected(afTimeStep);

		// In Range
		UpdatePlayerInRange(afTimeStep);

		// Is stuck at door check
		UpdateCheckStuckAtDoor(afTimeStep);

		// Check last player position
		UpdateCheckLastPlayerPos(afTimeStep);
	}
	else
	{
		mbCanSeePlayer = false;
		mbPlayerDetected = false;
		mbPlayerInRange = false;
	}
	
	//////////////////////
	// Light level
	UpdateLightLevel(afTimeStep);

	//////////////////////
	// Held object
	UpdateCheckPlayerHeldObject(afTimeStep);

	//////////////////////
	// State update
	UpdateStateMachine(afTimeStep);
	
	//////////////////////
	// Specific
	UpdateEnemySpecific(afTimeStep);

	//////////////////////
	// Character body
	UpdateCharBody(afTimeStep);

	//////////////////////
	// Animation
	UpdateAnimation(afTimeStep);

	//////////////////////
	// Sound
	UpdateSoundState(afTimeStep);

	//////////////////////
	// Glow
	UpdateDarknessGlow(afTimeStep);

	//////////////////////
	// Health Regeneration
	UpdateRegenHealth(afTimeStep);

	//////////////////////
	// Hallucination
	UpdateHallucination(afTimeStep);

	//////////////////////
	// Align with ground ray
	UpdateAlignEntityWithGroundRay(afTimeStep);

	//////////////////////
	// Player collision
	UpdatePlayerCollision(afTimeStep);

	//////////////
	// Head Movement
	UpdateHeadMovement(afTimeStep);

	//////////////////////
	// Debug
	/*Log("Animations\n------------------\n");
	for(int i=0; i<mpMeshEntity->GetAnimationStateNum(); ++i)
	{
		cAnimationState *pState = mpMeshEntity->GetAnimationState(i);
		if(pState->GetWeight() == 0 || pState->IsActive()==false) continue;
		Log("  %s \tt: %f w:%f\n", pState->GetName().c_str(), pState->GetRelativeTimePosition(), pState->GetWeight());
	}*/
}

//-----------------------------------------------------------------------

void iLuxEnemy::OnRenderSolid(cRendererCallbackFunctions* apFunctions)
{
	//return;
	iPhysicsWorld *pPhysicsWorld = mpMap->GetPhysicsWorld();

	//pPhysicsWorld->RenderShapeDebugGeometry(mpCharBody->GetCurrentShape(), mpCharBody->GetMoveMatrix(), apFunctions->GetLowLevelGfx(),cColor(1,1));

	mpPathfinder->OnRenderSolid(apFunctions);

	//Render memory spheres
	size_t count = mvLastPlayerPositions.size();
	for (size_t i = 0; i < count; ++i)
	{
		cVector3f	vPos = mvLastPlayerPositions[i];
					vPos.y += 1.0f;
		
		float t = count > 1 ? float(i) / float(count - 1) : 0.0f;

		float r = 1.0f - t;
		float g = t;
		float b = 0.0f;

		apFunctions->GetLowLevelGfx()->DrawSphere(vPos, 0.2f, cColor(r, g, b));
	}

	if (mCurrentState == eLuxEnemyState_BreakDoor)
	{
		cVector3f vDir = mpMap->GetDoorOpenDirection(mlStuckDoorID);

		if (vDir.SqrLength() > 0.0f)
		{
			iLuxEntity* pDoorEnt = mpMap->GetEntityByID(mlStuckDoorID);
			if (pDoorEnt)
			{
				iEntity3D* pEnt = pDoorEnt->GetMeshEntity();
				if (pEnt)
				{
					cVector3f start = pEnt->GetBoundingVolume()->GetWorldCenter();

					// enemy‐facing vector in green
					cVector3f vEnemyFacing = GetCharacterBody()->GetForward();
					vEnemyFacing.Normalize();
					apFunctions->GetLowLevelGfx()->DrawLine(
						start,
						start + vEnemyFacing * 2.0f,
						cColor(0, 1, 0)
					);

					// door‐open direction in yellow
					apFunctions->GetLowLevelGfx()->DrawLine(
						start,
						start + vDir * 2.0f,
						cColor(1, 1, 0)
					);

					// player‐to‐door in red
					cVector3f vPlayerPos = gpBase->mpPlayer->GetCharacterBody()->GetFeetPosition();
					cVector3f vDoorToPlayer = vPlayerPos - start;
					if (vDoorToPlayer.SqrLength() > kEpsilonf)
						vDoorToPlayer.Normalize();
					apFunctions->GetLowLevelGfx()->DrawLine(
						start,
						start + vDoorToPlayer * 2.0f,
						cColor(1, 0, 0)
					);
				}
			}
		}
	}

	////////////////////////////////////////
	// See max range
	float fMaxRange = CalculateEnemyRange();

	cColor cCol = cColor(0, 1, 1);
	apFunctions->GetLowLevelGfx()->DrawSphere(mpCharBody->GetPosition(), fMaxRange, cCol);

	if(DistToPlayer() > fMaxRange)
		apFunctions->GetLowLevelGfx()->DrawLine(
			mpCharBody->GetPosition(),
			mpCharBody->GetPosition() + (gpBase->mpPlayer->GetCharacterBody()->GetPosition() - mpCharBody->GetPosition())
			* cMath::Min(1.0f, fMaxRange / cMath::Max(kEpsilonf, cMath::Vector3Dist(mpCharBody->GetPosition(), gpBase->mpPlayer->GetCharacterBody()->GetPosition()))),
			cCol);

	OnRenderSolidImplemented(apFunctions);
}

//-----------------------------------------------------------------------

bool iLuxEnemy::CanInteract(iPhysicsBody *apBody)
{
	return false;
}

bool iLuxEnemy::OnInteract(iPhysicsBody *apBody, const cVector3f &avPos)
{
	return false;
}

//-----------------------------------------------------------------------

void iLuxEnemy::OnConnectionStateChange(iLuxEntity *apEntity, int alState)
{

}

//-----------------------------------------------------------------------

eLuxFocusCrosshair iLuxEnemy::GetFocusCrosshair(iPhysicsBody *apBody, const cVector3f &avPos)
{
	return eLuxFocusCrosshair_LastEnum;
}

//-----------------------------------------------------------------------

iEntity3D* iLuxEnemy::GetAttachEntity()
{
	return mpMeshEntity;
}

//-----------------------------------------------------------------------

void iLuxEnemy::GiveDamage(float afAmount, int alStrength)
{
	if (mfHealth <= 0) return;
	if (mfDamageCount > 0.0f) return;

	if(alStrength < mlToughness-1)			afAmount =0;
	else if(alStrength == mlToughness-1)	afAmount *= 0.5f;

	afAmount *= GetDamageMul(afAmount, alStrength);
	
	if (afAmount <= 0.0f) return;

	mfDamageCount = 1.0f / 60.0f;

	mfHealth -= afAmount;

	if (!mbKillable && mfHealth <= 0.0f) mfHealth = 1.0f;

	gpBase->mpDebugHandler->AddMessage(_W("Enemy damage ") + cString::ToStringW(afAmount), false);

	if(mfHealth <=0)
	{
		ChangeSoundState(eLuxEnemySoundState_Silent);
		ChangeState(eLuxEnemyState_Dead);

		RunCallbackFunc("OnDeath");
	}
	else
	{
		SendMessage(eLuxEnemyMessage_TakeHit,0,false,0,afAmount,alStrength);
		OnDamage(afAmount, alStrength);
	}
}

//-----------------------------------------------------------------------

void iLuxEnemy::ShowPlayerPosition()
{
	mvLastKnownPlayerPos = gpBase->mpPlayer->GetCharacterBody()->GetFeetPosition();
}

void iLuxEnemy::ForcePlayerAwareness(bool abInstantHunt)
{
	if (mbDisableTriggers) return;

	ShowPlayerPosition();

	mbForcedPlayerHunt = abInstantHunt;

	eLuxEnemyState state = GetCurrentEnemyState();
	if (state != eLuxEnemyState_Hunt &&
		state != eLuxEnemyState_AttackMeleeLong &&
		state != eLuxEnemyState_AttackMeleeShort &&
		state != eLuxEnemyState_BreakDoor)
	{
		ChangeState(abInstantHunt ? eLuxEnemyState_Hunt : eLuxEnemyState_Search);
	}
}

//-----------------------------------------------------------------------

void iLuxEnemy::ChangeState(eLuxEnemyState aState)
{
	if (aState == eLuxEnemyState_LastEnum) return;
	if (mNextState == aState) return;

	switch (aState)
	{
	case eLuxEnemyState_Idle:
	case eLuxEnemyState_Wait:
	case eLuxEnemyState_Patrol:
	case eLuxEnemyState_GoHome:
	case eLuxEnemyState_Dead:
		OnChangeStateToPassive();
		break;

	default:
		break;
	}

	mNextState = aState;

}

//-----------------------------------------------------------------------

void iLuxEnemy::SendMessage(eLuxEnemyMessage aType, float afTime, bool abLocalScope, const cVector3f& avX,float afX, int alX)
{
	if(mbDisabled) return;
	if(	TriggersDisabled() && 
		aType > eLuxEnemyMessage_EndOfPath && 
		aType != eLuxEnemyMessage_PlayerInRange && 
		aType != eLuxEnemyMessage_PlayerOutOfRange ) 
	{
		return;
	}

	if(aType == eLuxEnemyMessage_PlayerInRange)
	{
		gpBase->mpProgressLogHandler->AddLog(eLuxProgressLogLevel_Low, "Enemy '"+msName+"'  is in range");
	}

	cLuxStateMessage message;
	message.mfCount = afTime;
	message.mfTime = afTime;
	message.mState = abLocalScope ? mCurrentState : eLuxEnemyState_LastEnum;
	message.mType = aType;
	message.mvCustomValue = avX;
	message.mfCustomValue = afX;
	message.mlCustomValue = alX;

	mlstMessages.push_back(message);
}

//-----------------------------------------------------------------------

void iLuxEnemy::PlayAnim(	const tString &asName, bool abLoop, float afFadeTime,
							bool abDependsOnSpeed, float afSpeedMul,
							bool abSyncWithPrevFrame,
							bool abOverideMoveState,
							bool abUseMoveAnimWhenCurrentIsOver)
{
	//if not using animations, then return.
	if(mbUseAnimations==false) return;

	//Check if the animation is already playing.
	if(	mpCurrentAnimation != NULL && 
		mpCurrentAnimation->GetName() == asName && 
		mpCurrentAnimation->IsActive() &&
		mpCurrentAnimation->IsOver()== false)
	{
		return;
	}

	//////////////////////////
	//Get animation
	cAnimationState *pNewAnim = mpMeshEntity->GetAnimationStateFromName(asName);
	if(pNewAnim==NULL)
	{
		Warning("Animation '%s' does not exist!\n",asName.c_str());
		return;
	}

	//////////////////////////
	//Start animation and fade previous
	pNewAnim->SetActive(true);
	if(mpCurrentAnimation && mpCurrentAnimation != pNewAnim) 
	{
		mpCurrentAnimation->FadeOut(afFadeTime);

		if(pNewAnim->IsFading()==false) pNewAnim->SetWeight(0);
		pNewAnim->FadeIn(afFadeTime);
	}
	else
	{
		pNewAnim->SetWeight(1.0f);
	}
	pNewAnim->SetLoop(abLoop);

	/////////////////////////////////////////
	//Check if this animation should start at the same place as the previous
	if(abSyncWithPrevFrame && mpCurrentAnimation)
	{
		pNewAnim->SetRelativeTimePosition(mpCurrentAnimation->GetRelativeTimePosition());
	}
	else
	{
		pNewAnim->SetTimePosition(0);
	}


	mpCurrentAnimation  = pNewAnim;

	mbAnimationIsSpeedDependant = abDependsOnSpeed;
	mfAnimationSpeedMul = afSpeedMul;
	mbUseMoveAnimWhenCurrentIsOver = abUseMoveAnimWhenCurrentIsOver;

	mpMover->SetOverideMoveState(abOverideMoveState);
}

//-----------------------------------------------------------------------

void iLuxEnemy::FadeOutCurrentAnim(float afFadeTime)
{
	if(mpCurrentAnimation==NULL) return;
	if(mpCurrentAnimation->IsLooping()) return;

	mpCurrentAnimation->FadeOut(afFadeTime);

	mpCurrentAnimation = NULL;

	if(mbUseMoveAnimWhenCurrentIsOver) mpMover->UseMoveStateAnimations();
}

//-----------------------------------------------------------------------

float iLuxEnemy::ConvertAnimToAbsoluteTime(float afRelativeTimePostion)
{
	if(mpCurrentAnimation==NULL) return 0;

    return mpCurrentAnimation->GetLength() * afRelativeTimePostion;	
}

//-----------------------------------------------------------------------

cSoundEntity* iLuxEnemy::PlaySound(const tString &asName, bool abPriority)
{
	if(asName=="") return NULL;

	cSoundEntity *pSound = mpMap->GetWorld()->CreateSoundEntity("EnemySound", asName, true);
	if(pSound)
	{
		if (asName == GetEnabledSound())
		{
			const cVector2f& vDist = GetEnabledSoundMinMaxDist();

			if (vDist.x > -1.0f && vDist.y > -1.0f)
			{
				pSound->SetMinDistance(vDist.x);
				pSound->SetMaxDistance(vDist.y);
			}
		}

		if(mpMeshEntity) mpMeshEntity->AddChild(pSound);

		if (abPriority)
		{
			if (mpCurrentSound && mpMap->GetWorld()->SoundEntityExists(mpCurrentSound, mlCurrentSoundID))
			{
				mpCurrentSound->FadeOut(0.2f);
				mpCurrentSound = NULL;
			}

			mpCurrentPrioSound   = pSound;
			mlCurrentPrioSoundID = pSound->GetCreationID();
		}
	}

	return pSound;
}

//-----------------------------------------------------------------------

void iLuxEnemy::SetPositionAtStartPos()
{
	mpCharBody->SetFeetPosition(mvStartPosition);
}

//-----------------------------------------------------------------------

void iLuxEnemy::ResetProperties()
{
	StopEnemyLookAt();
	mfHeadAngle = 0.0f;

	SetPositionAtStartPos();
	ChangeState(eLuxEnemyState_Idle);

	mbCausesSanityDecrease = mbCausesSanityDecreaseAsDefault;

	mbAutoRemoveOutOfRange = true;

	mbDisabled = false;
	mfLookForPlayerCount =0;
	mbCanSeePlayer = false;
	mlPlayerInLOSCount =0;
	mbPlayerDetected = false;
	mbPlayerInRange = false;

	mfCheckAtDoorCount =0;
	mbStuckAtDoor = false;

	mfDarknessGlowAlpha =0;
	mfDarknessGlowUpdateCount =0;

	mfForwardSpeedMul = 1.0f;

	mfAgitation = 0.0f;

	SetFOVMul(1.0f);

	mfDamageCount =0;

	mvLastKnownPlayerPos =0;
	mvLastPlayerPositions.clear();
	mvPendingSearchPositions.clear();
	mfLastPlayerPosCount =0;

	mlCurrentPatrolNode = 0;

	mlAttackHitCounter =0;

	mbIsSeenByPlayer = false;
	mbVisibleByPlayer = false;

	mbSkipVisibilityRangeHandicaps = false;

	SetMoveSpeed(eLuxEnemyMoveSpeed_Walk);
		
	OnResetProperties();
}

//-----------------------------------------------------------------------

void iLuxEnemy::FadeToSmoke(bool abPlaySound)
{
	///////////////////////////
	//Add particles at skeleton bones
	if(mpMeshEntity->GetMesh()->GetSkeleton())
	{
		cWorld *pWorld = mpMap->GetWorld();
		for(int i=0; i<mpMeshEntity->GetBoneStateNum(); ++i)
		{
			cBoneState *pBone = mpMeshEntity->GetBoneState(i);

			//Check "size" of bone
			tString sPSFile = "ps_enemy_disappear_per_bone.ps";
			if(pBone->GetParent())
			{
				float fDist = cMath::Vector3Dist(pBone->GetLocalPosition(), pBone->GetParent()->GetLocalPosition());
				if(fDist < 0.1f) sPSFile = "ps_enemy_disappear_per_bone_small.ps";
			}

			cParticleSystem *pPS = pWorld->CreateParticleSystem("Disappear",sPSFile,0.3f);
			pPS->SetPosition(pBone->GetWorldPosition());
		}
	}

	///////////////////////////
	//Dissolve mesh
	if(mpMeshEntity->IsVisible())
		gpBase->mpMapHandler->GetCurrentMap()->AddDissolveEntity(mpMeshEntity, 1);
	SetActive(false);

	///////////////////////////
	//Play sound
	if (abPlaySound)
		gpBase->mpHelpFuncs->PlayGuiSoundData("enemy_hallucination_disappear", eSoundEntryType_Gui);
}

//-----------------------------------------------------------------------

void iLuxEnemy::StartEnemyLookAt(const cVector3f& avWhere, float afMaxDistance, float afMaxTime)
{
	StopEnemyLookAt();

	mpEnemyLookAt = hplNew(cLuxEnemyLookAt, (avWhere, afMaxDistance, afMaxTime));
}

void iLuxEnemy::StopEnemyLookAt()
{
	if (mpEnemyLookAt == NULL)
		return;

	hplDelete(mpEnemyLookAt);
	mpEnemyLookAt = NULL;
}

//-----------------------------------------------------------------------

void iLuxEnemy::AddPatrolNode(cAINode *apNode, float afWaitTime, const tString & asAnimation, bool abLoopAnimation)
{
	if(apNode == NULL)
	{
		Error("Cannot add NULL patrol node to enemy '%s'!\n", msName.c_str());
		return;
	}

	cLuxEnemyPatrolNode patrolNode;
	
	patrolNode.mfWaitTime = afWaitTime;
	patrolNode.mpNode = apNode;
	patrolNode.msAnimation = asAnimation;
	patrolNode.mbLoopAnimation = abLoopAnimation;

    mvPatrolNodes.push_back(patrolNode);
}

void iLuxEnemy::ClearPatrolNodes()
{
	mvPatrolNodes.clear();

	mlCurrentPatrolNode =0;
}

//-----------------------------------------------------------------------

cLuxEnemyPatrolNode* iLuxEnemy::GetCurrentPatrolNode()
{
	if(mlCurrentPatrolNode>= (int)mvPatrolNodes.size() || mlCurrentPatrolNode<0)
		return NULL;

	return &mvPatrolNodes[mlCurrentPatrolNode];
}

bool iLuxEnemy::IsAtLastPatrolNode()
{
	return mlCurrentPatrolNode >= (int)mvPatrolNodes.size()-1;
}

void iLuxEnemy::IncCurrentPatrolNode(bool abLoopIfAtEnd)
{
	mlCurrentPatrolNode++;
	if(mlCurrentPatrolNode >= (int)mvPatrolNodes.size())
	{
		if(abLoopIfAtEnd)
			mlCurrentPatrolNode =0;
		else
			mlCurrentPatrolNode = (int)mvPatrolNodes.size()-1;
	}
}

//-----------------------------------------------------------------------

void iLuxEnemy::SetDisableTriggers(bool abX)
{
	if (mbDisableTriggers == abX)
		return;

	mbDisableTriggers = abX;

	if (mbDisableTriggers)
		OnDisableTriggers();
}

//-----------------------------------------------------------------------

void iLuxEnemy::SetDisabled(bool abX)
{
	if (mbDisabled == abX)
		return;

	if (abX)
	{
		ChangeState(eLuxEnemyState_Idle);
		mpPathfinder->Stop();
	}

	mbDisabled = abX;
}

//-----------------------------------------------------------------------

bool iLuxEnemy::InRangeOfFood(iPhysicsBody *apFoodBody)
{
	//TODO: Some general check here?
	return false;
}

//-----------------------------------------------------------------------

string& iLuxEnemy::GetCurrentEnemyStateName()
{
	msPolledEnemyStateName = cString::To8Char(gsLuxEnemyStates[mCurrentState]);
	return msPolledEnemyStateName;
}

//-----------------------------------------------------------------------

void iLuxEnemy::SetMusicEnabled(eLuxEnemyMusic aType, bool abEnabled)
{
	switch (aType)
	{
	case eLuxEnemyMusic_Search:
		mbSearchMusicEnabled = abEnabled;
		break;

	case eLuxEnemyMusic_Attack:
		mbHuntMusicEnabled = abEnabled;
		break;

	default:
		return;
	}

	if (!abEnabled)
		RemoveMusic(aType);
}

bool iLuxEnemy::GetMusicEnabled(eLuxEnemyMusic aType) const
{
	switch (aType)
	{
	case eLuxEnemyMusic_Search:
		return mbSearchMusicEnabled;

	case eLuxEnemyMusic_Attack:
		return mbHuntMusicEnabled;

	default:
		return false;
	}
}

bool iLuxEnemy::AddMusic(eLuxEnemyMusic aType)
{
	if (!GetMusicEnabled(aType))
		return false;

	gpBase->mpMusicHandler->AddEnemy(aType, this);
	return true;
}

void iLuxEnemy::RemoveMusic(eLuxEnemyMusic aType)
{
	gpBase->mpMusicHandler->RemoveEnemy(aType, this);
}

//-----------------------------------------------------------------------

float iLuxEnemy::DrawDebug(cGuiSet* apSet, iFontData* apFont, cVector2f& avFontSize, cColor& aFontColor, float afStartY)
{
	if(mbDisabled) return afStartY;
	
	cVector3f vPos = cVector3f(5 * apSet->GetSkin()->GetScale(), afStartY, 10);
	const float fAdvanceBy = avFontSize.y * 1.05f;

    apSet->DrawFont(apFont, vPos, avFontSize, aFontColor, _W("Name: '%ls'"),cString::To16Char(msName).c_str());
	vPos.y += fAdvanceBy;

	apSet->DrawFont(apFont, vPos, avFontSize, aFontColor,
		_W("  State: '%ls' PlayerSeen: %d PlayerDetected: %d PlayerInRange: %d StuckAtDoor: %d FOVMul: %f"),
		gsLuxEnemyStates[mCurrentState].c_str(), mbCanSeePlayer ? 1 : 0, mbPlayerDetected ? 1 : 0, mbPlayerInRange ? 1 : 0, mbStuckAtDoor ? 1 : 0,
		GetEffectiveFOVMul());
	vPos.y += fAdvanceBy;

	apSet->DrawFont(apFont, vPos, avFontSize, aFontColor,
		_W("  Health: %f FOVMul: %f Agitation: %f RememberedPositions: %d StuckCounter: %f Speed: %f SpeedMul: %f SpeedPercent: %f Vel: %f"),
		mfHealth, GetEffectiveFOVMul(), mfAgitation, static_cast<int>(mvLastPlayerPositions.size()), mpMover->GetStuckCounter(), mpMover->GetMoveSpeed(), GetEffectiveForwardSpeedMul(), mpMover->GetWantedSpeedAmount(), mpMover->GetMoveSpeed());
	vPos.y += fAdvanceBy;

	apSet->DrawFont(apFont, vPos, avFontSize, aFontColor, _W("  CurrentLightLevel %f"), mfCurrentLightLevel);
	vPos.y += fAdvanceBy;

	apSet->DrawFont(apFont, vPos, avFontSize, aFontColor,
		_W("  DistToPlayer: %f PlayerDirAmount: %f CurrentPatrolNode: %d MoverSpeedMul: %f"), DistToPlayer(), GetPlayerMovementTowardEnemyAmount(),
		mlCurrentPatrolNode, mpMover->CalculateSpeedMul(1.0f / 60.0f));
	vPos.y += fAdvanceBy;

	//apSet->DrawFont(apFont, cVector3f(5,afStartY,10),13,cColor(1,1), 
	//	_W("  Climbing: %d"), mpCharBody->IsClimbing());
	//afStartY += 14;

	return vPos.y;
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// PRIVATE METHODS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

tString iLuxEnemy::GetCurrentPoseSuffix()
{
	switch(mCurrentPose)
	{
	case eLuxEnemyPoseType_Biped: return "Biped";
	case eLuxEnemyPoseType_Quadruped: return "Quadruped";

	}

	return "";
}

//-----------------------------------------------------------------------

bool iLuxEnemy::StateEvent(int alState, eLuxEnemyStateEvent aEvent, cLuxStateMessage *apMessage)
{
	bool bRet = StateEventImplement(alState, aEvent, apMessage);
	if(bRet==false)
		bRet = StateEventImplement(-1, aEvent, apMessage);
	
	return bRet;
}

//-----------------------------------------------------------------------

void iLuxEnemy::UpdateStateMachine(float afTimeStep)
{
	//////////////////
	// Update
	CheckStateChange();
	StateEvent(mCurrentState, eLuxEnemyStateEvent_Update, NULL);
	CheckStateChange();

	//////////////////
	// Check messages
	for(tLuxStateMessageListIt it = mlstMessages.begin(); it != mlstMessages.end(); )
	{
		cLuxStateMessage& message = *it;
		
		////////////////////////////
		//Check if the scope is right else remove
		if(message.mState != eLuxEnemyState_LastEnum && message.mState != mCurrentState)
		{
			it = mlstMessages.erase(it);
			continue;
		}
		
		////////////////////////////
		//Check if message is to be sent
		message.mfCount -= afTimeStep;
		if(message.mfCount <= 0)
		{
			StateEvent(mCurrentState, eLuxEnemyStateEvent_Message, &message);
			it = mlstMessages.erase(it);
			continue;
		}

		////////////////////////////
		//Inc iterator
		++it;
	}

	CheckStateChange();
}

//-----------------------------------------------------------------------

void iLuxEnemy::CheckStateChange()
{
	if(mNextState != mCurrentState)
	{
		if(mCurrentState != eLuxEnemyState_LastEnum)
			StateEvent(mCurrentState, eLuxEnemyStateEvent_Leave, NULL);
		
		mPreviousState = mCurrentState;
		mCurrentState = mNextState;
		StateEvent(mCurrentState, eLuxEnemyStateEvent_Enter, NULL);
	}
}

//-----------------------------------------------------------------------

void iLuxEnemy::ChangeSoundState(eLuxEnemySoundState aState)
{
	if(mSoundState == aState) return;

	mSoundState = aState;

    if(mpCurrentSound && mpMap->GetWorld()->SoundEntityExists(mpCurrentSound, mlCurrentSoundID))
	{
		mpCurrentSound->FadeOut(0.5f);
        mpCurrentSound = NULL;
	}

	mfAmbientSoundCount = cMath::RandRectf(mfAmbientSoundMinTime[mSoundState], mfAmbientSoundMaxTime[mSoundState]);
}

//-----------------------------------------------------------------------

const tString& iLuxEnemy::GetEnabledSound() const
{
	static const tString sNull; return sNull;
}

const cVector2f& iLuxEnemy::GetEnabledSoundMinMaxDist() const
{
	static const cVector2f vNull(-1.0f); return vNull;
}

//-----------------------------------------------------------------------

void iLuxEnemy::UpdateLightLevel(float afTimeStep)
{
	mfLightLevelUpdateCount += afTimeStep;

	if (mfLightLevelUpdateCount < mfLightLevelUpdateRate) return;
	mfLightLevelUpdateCount -= mfLightLevelUpdateRate;

	mfPreviousLightLevel = mfCurrentLightLevel;
	mfCurrentLightLevel = GetLightLevelAtEnemy();
}

//-----------------------------------------------------------------------

void iLuxEnemy::UpdateSoundState(float afTimeStep)
{
	if(mSoundState == eLuxEnemySoundState_Silent) return;
	if(msAmbientSound[mSoundState] == "") return;

	//////////////////////////////////////
	// If sound is playing still do nothing.
	if (mpCurrentPrioSound && mpMap->GetWorld()->SoundEntityExists(mpCurrentPrioSound, mlCurrentPrioSoundID)) {
		return;
	}
	if(mpCurrentSound && mpMap->GetWorld()->SoundEntityExists(mpCurrentSound,mlCurrentSoundID)) {
		return;
	}

	mpCurrentSound = NULL;
	
	if(mfAmbientSoundCount <=0)
	{
		mpCurrentSound = PlaySound(msAmbientSound[mSoundState]);
		if(mpCurrentSound)mlCurrentSoundID = mpCurrentSound->GetCreationID();
		mfAmbientSoundCount = cMath::RandRectf(mfAmbientSoundMinTime[mSoundState], mfAmbientSoundMaxTime[mSoundState]);
	}
	else
	{
		mfAmbientSoundCount -= afTimeStep * GetAmbientSoundTimerRate();
	}
}

//-----------------------------------------------------------------------

void iLuxEnemy::UpdateAnimation(float afTimeStep)
{
	if(mbUseAnimations==false) return;
	if(mpMover->GetOverideMoveState()==false || mpCurrentAnimation==NULL) return;


	//////////////////
	// Check for special event
	if(	mpCurrentAnimation->GetPreviousTimePosition() <= mpCurrentAnimation->GetSpecialEventTime() &&
		mpCurrentAnimation->GetTimePosition() > mpCurrentAnimation->GetSpecialEventTime())
	{
		SendMessage(eLuxEnemyMessage_AnimationSpecialEvent,0,false);
	}

	//////////////////
	// Check if over
	if(mpCurrentAnimation->IsOver())
	{
		if(mbUseMoveAnimWhenCurrentIsOver) mpMover->UseMoveStateAnimations();
		SendMessage(eLuxEnemyMessage_AnimationOver,0,false);
	}

	//////////////////
	// Update speed if needed.
	if(mbAnimationIsSpeedDependant)
	{
		float fSpeed = mpCharBody->GetVelocity(afTimeStep).Length();
		if(mpCharBody->GetMoveSpeed(eCharDir_Forward) <0) fSpeed = -fSpeed;

		mpCurrentAnimation->SetSpeed(std::fabs(fSpeed) * mfMoveSpeedAnimMul);
	}
}

//-----------------------------------------------------------------------

void iLuxEnemy::UpdateCharBody(float afTimeStep)
{
	float fMoverMul = mpMover->CalculateSpeedMul(afTimeStep);

	float fMaxForwardSpeed = mfForwardSpeed * GetEffectiveForwardSpeedMul() * fMoverMul;

	float fDistance = 0.0f;

	if (mpPathfinder->GetFinalGoalDist(fDistance) && mfForwardDeacc > 0.0f && afTimeStep > 0.0f)
	{
		float fFwDeacc = mfForwardDeacc;
		float fT = afTimeStep;

		float fArrivalSpeed = sqrtf(fFwDeacc * fFwDeacc * fT * fT + 2.0f * fFwDeacc * fDistance) - fFwDeacc * fT;

		fMaxForwardSpeed = cMath::Min(fMaxForwardSpeed, fArrivalSpeed);
	}

	// Maximum speed
	mpCharBody->SetMaxPositiveMoveSpeed(eCharDir_Forward, fMaxForwardSpeed);
	mpCharBody->SetMaxNegativeMoveSpeed(eCharDir_Forward, mfBackwardSpeed * fMoverMul);

	// Acceleration
	mpCharBody->SetMoveAcc(eCharDir_Forward, mfForwardAcc);
	mpCharBody->SetMoveDeacc(eCharDir_Forward, mfForwardDeacc);
}

//-----------------------------------------------------------------------

void iLuxEnemy::UpdateCanSeePlayer(float afTimeStep)
{
	cLuxPlayer *pPlayer = gpBase->mpPlayer;

	if (pPlayer->IsDead() || TriggersDisabled())
	{
		mbCanSeePlayer = false;
		mlPlayerInLOSCount = 0;
		mfLookForPlayerCount = 0;
		return;
	}

	////////////////////////////////
	//Check if it is time to check for player
	mfLookForPlayerCount-= afTimeStep;
	if(mfLookForPlayerCount > 0) return;
	mfLookForPlayerCount = 0.3f;

	/////////////////////////////
	// Set up variables
	iCharacterBody* pPlayerBody = pPlayer->GetCharacterBody();
	float fDist = cMath::Vector3Dist(pPlayerBody->GetPosition(), mpCharBody->GetPosition());
	float fMaxRange = CalculateEnemyRange();

	if(fMaxRange < fDist)
	{
		if (mbCanSeePlayer)
			SendMessage(eLuxEnemyMessage_PlayerUnseen, 0, false);

		mbCanSeePlayer = false;
		
		mlPlayerInLOSCount=0;
		
		return;
	}
	
	////////////////////////
	// Get the min dist (use to check if player is close enough to be seen no matter what)
	float fMinDist =	mpCharBody->GetCurrentBody()->GetBoundingVolume()->GetRadius() + 
						pPlayerBody->GetCurrentBody()->GetBoundingVolume()->GetRadius() + 0.05f;
	
	//Skip the FOV test if really close to the player.
	bool bUseFOV = (fDist >= fMinDist);

	////////////////////////////////
	//Player is in LOS
	//TODO: Skipping closer than min dist test! Put back?
	if(LineOfSight(pPlayerBody->GetPosition(), pPlayerBody->GetSize(), bUseFOV))
	{
		if(mlPlayerInLOSCount >= 2)
		{
			if(!mbCanSeePlayer)
				SendMessage(eLuxEnemyMessage_PlayerSeen,0,false);
			
			mbCanSeePlayer = true;
		}
		else
		{
			mlPlayerInLOSCount++;
		}
	}
	////////////////////////////////
	//Player is NOT in LOS
	else
	{
		if (mbCanSeePlayer)
			SendMessage(eLuxEnemyMessage_PlayerUnseen, 0, false);

		mbCanSeePlayer = false;
		mlPlayerInLOSCount = 0;
	}
}

//-----------------------------------------------------------------------

void iLuxEnemy::UpdatePlayerDetected(float afTimeStep)
{
	if (gpBase->mpPlayer->IsDead() || TriggersDisabled())
	{
		mbPlayerDetected = false;
		return;
	}

	bool bDetected = PlayerIsDetected();

	if(bDetected && mbPlayerDetected==false)
	{
		SendMessage(eLuxEnemyMessage_PlayerDetected, 0, false);
		mlLostPlayerCount = 0;
	}
	else if(bDetected==false && mbPlayerDetected)
	{
		SendMessage(eLuxEnemyMessage_PlayerUndetected, 0, false);
		mbLostPlayer = true;
	}

	mbPlayerDetected = bDetected;
}

//-----------------------------------------------------------------------

void iLuxEnemy::UpdatePlayerInRange(float afTimeStep)
{
	if (gpBase->mpPlayer->IsDead())
	{
		mbPlayerInRange = false;
		return;
	}

	float fDistance = DistToPlayer();

	if(fDistance <= mfActivationDistance && mbPlayerInRange==false)
	{
		mbPlayerInRange = true;
		SendMessage(eLuxEnemyMessage_PlayerInRange);
	}
	else if (fDistance > mfActivationDistance * 1.25f + 2.0f && mbPlayerInRange)
	{
		mbPlayerInRange = false;
		SendMessage(eLuxEnemyMessage_PlayerOutOfRange);
	}
}

//-----------------------------------------------------------------------

void iLuxEnemy::UpdatePlayerCollision(float afTimeStep)
{
	if (gpBase->GetDifficulty() == eLuxDifficultyLevel_Easy) return;
	if (DistToPlayer() > 3.0f) return;

	const float fEnemySize = mpCharBody->GetSize().x;
	const float fPlayerSize = gpBase->mpPlayer->GetCharacterBody()->GetSize().x;
	
	const float fDistToPlayer = DistToPlayer2D() - (fEnemySize * 0.5f) - (fPlayerSize * 0.5f);
	const cVector3f fDirToPlayer = GetDirection2DToPlayer();

	if (fDistToPlayer <= kEpsilonf)
	{
		float fStrength = cMath::Abs(fDistToPlayer *1000.f);
		gpBase->mpPlayer->GetCharacterBody()->AddForce(fDirToPlayer * fStrength);
	}
}

//-----------------------------------------------------------------------

void iLuxEnemy::UpdateCheckPlayerHeldObject(float afTimeStep)
{
	if (gpBase->GetDifficulty() != eLuxDifficultyLevel_Hard)
	{
		mbPlayerHeldObjectSeen = false;
		return;
	}

	if (gpBase->mpPlayer->GetCurrentState() != eLuxPlayerState_InteractGrab)
	{
		mbPlayerHeldObjectSeen = false;
		return;
	}

	if (DistToPlayer() > mfSightRange)
		return;

	cLuxPlayerState_InteractGrab* pState = static_cast<cLuxPlayerState_InteractGrab*>(gpBase->mpPlayer->GetCurrentStateData());

	iLuxProp* pProp = pState->GetCurrentProp();
	if (pProp == NULL)
	{
		mbPlayerHeldObjectSeen = false;
		return;
	}

	iPhysicsBody* pBody = pProp->GetMainBody();

	const bool bSeen = DistToPlayer() <= mfSightRange && LineOfSight(pBody->GetWorldPosition(), pBody->GetShape()->GetSize(), true);

	if (!bSeen)
	{
		mbPlayerHeldObjectSeen = false;
		return;
	}

	if (mbPlayerHeldObjectSeen)
		return;

	mbPlayerHeldObjectSeen = true;

	SendMessage(eLuxEnemyMessage_PlayerHeldObjectSeen, 0.75f, false, gpBase->mpPlayer->GetCharacterBody()->GetFeetPosition(),-1.0f);
}

//-----------------------------------------------------------------------

void iLuxEnemy::UpdateCheckStuckAtDoor(float afTimeStep)
{
	if (mCurrentState == eLuxEnemyState_BreakDoor || mNextState == eLuxEnemyState_BreakDoor)
	{
		return;
	}

	if(mpMover->GetStuckCounter() < 0.1f)
	{
		mlStuckDoorID = -1;
		mbStuckAtDoor = false;
		return;
	}

	mfCheckAtDoorCount -= afTimeStep;
	if(mfCheckAtDoorCount > 0.0f) return;
	mfCheckAtDoorCount = 0.1f;

	bool bAtDoor = false;
	mlStuckDoorID = -1;

	cBoundingVolume *pBV = mpCharBody->GetCurrentBody()->GetBoundingVolume();
	iLuxProp *pSwingDoor = NULL;
	
	////////////////////////////////
	// Get the diretion of the player
	// If moving with path finder get the dir by getting next goal position.
	cVector3f vPlayerDir;
	if(mpPathfinder->IsMoving())
		vPlayerDir = cMath::Vector3Normalize(mpPathfinder->GetNextGoalPos() - mpCharBody->GetPosition());
	else
		vPlayerDir = mpCharBody->GetForward();


	//////////////////////
	// Iterate entities and look for a door overlapping
    cLuxEntityIterator entIt = mpMap->GetEntityIterator();
	while(entIt.HasNext())
	{
		iLuxEntity *pEntity = entIt.Next();
		if(pEntity->GetEntityType() != eLuxEntityType_Prop) continue;
		if(pEntity->GetDestroyMe()) continue;

		iLuxProp *pProp = static_cast<iLuxProp*>(pEntity);
		if(pProp->GetPropType() != eLuxPropType_SwingDoor) continue;
		
		const int lPropId = pProp->GetID();

		//////////////////////
		//Check if brekable/not broken
		if (mpMap->DoorIsBroken(lPropId) || !mpMap->DoorIsBreakable(lPropId))
			continue;

		for(int i=0; i<pProp->GetBodyNum(); ++i)
		{
			iPhysicsBody *pBody = pProp->GetBody(i);
			if(pBody->GetMass()==0) continue;
			
			//////////////////////
			//Check BV intersection
			if(cMath::CheckBVIntersection(*pBV, *pBody->GetBoundingVolume())==false)
				continue;

			/////////////////////////////
			//Check if it faces door
			cVector3f vToDoor = cMath::Vector3Normalize(pBody->GetWorldPosition() - mpCharBody->GetPosition());
			float fDot = cMath::Vector3Dot(vPlayerDir, vToDoor);
			
			if(fDot > 0.2f)
			{
				mlStuckDoorID = lPropId;
				pSwingDoor = pProp;
				bAtDoor = true;
				break;
			}
		}
		
		if(bAtDoor) break;
	}

	//////////////////////
	// Change state if needed and send message
	if(bAtDoor && mbStuckAtDoor==false)
	{
		mbStuckAtDoor = true;
		mpMover->ResetStuckCounter();
		SendMessage(eLuxEnemyMessage_StuckAtDoor,0,false, pSwingDoor->GetMainBody()->GetWorldPosition());
	}
	else if(bAtDoor==false && mbStuckAtDoor)
	{
		mbStuckAtDoor = false;
	}
}

//-----------------------------------------------------------------------

void iLuxEnemy::ClearMemory()
{
	mvPendingSearchPositions.clear();
	mvLastPlayerPositions.clear();
	mvLastKnownPlayerPos = 0;
}

//-----------------------------------------------------------------------

void iLuxEnemy::RememberPlayerPosition(const cVector3f& aPos)
{
	if (aPos == 0 || (!mvLastPlayerPositions.empty() && mvLastPlayerPositions.back() == aPos))
		return;

	for (auto it = mvLastPlayerPositions.begin(); it != mvLastPlayerPositions.end(); ++it)
	{
		if (cMath::Vector3Dist(*it, aPos) < 6.0f)
		{
			mvLastPlayerPositions.erase(it);
			break;
		}
	}

	const bool bHard = gpBase->GetDifficulty() == eLuxDifficultyLevel_Hard;

	mvLastPlayerPositions.push_back(aPos);

	if (mvLastPlayerPositions.size() > (bHard ? mlMaxLastKnownPlayerPos : 1))
	{
		mvLastPlayerPositions.erase(mvLastPlayerPositions.begin());
	}

	if (bHard && mCurrentState == eLuxEnemyState_Search)
	{
		for (auto it = mvPendingSearchPositions.begin(); it != mvPendingSearchPositions.end(); )
		{
			if (std::find(mvLastPlayerPositions.begin(), mvLastPlayerPositions.end(), *it) == mvLastPlayerPositions.end() || *it == aPos)
				it = mvPendingSearchPositions.erase(it);
			else
				++it;
		}
		if (!mvLastPlayerPositions.empty())
			mvPendingSearchPositions.push_back(aPos);
	}
}
void iLuxEnemy::UpdateCheckLastPlayerPos(float afTimeStep)
{
	//Increase counter when enemy can see the player,
	//decrease when not.
	if(CanSeePlayer())
	{
		float fAdd =
			gpBase->GetDifficulty() == eLuxDifficultyLevel_Hard &&
			mCurrentState != eLuxEnemyState_Hunt ?
			cMath::Max( (100.0f - gpBase->mpPlayer->GetSanity()) * 0.01f, GetAgitationNormalized() * 1.0f) : 0.0f;

		mfLastPlayerPosCount += afTimeStep;
		if(mfLastPlayerPosCount > 1.0f + fAdd) mfLastPlayerPosCount = 1.0f + fAdd;
	}
	else
	{
		mfLastPlayerPosCount -= afTimeStep;
		if(mfLastPlayerPosCount < 0) mfLastPlayerPosCount=0;
	}

	//When the counter is above zero, get player's position.
	//This prevents small obstructions breaking line of sight.
	if (mfLastPlayerPosCount > 0.0f)
	{
		mvLastKnownPlayerPos = gpBase->mpPlayer->GetCharacterBody()->GetFeetPosition();
		mbPlayerLossHandled = false;
	}

	//After completely losing visual on the player,
	//we save their position into a vector.
	else if (!mbPlayerLossHandled)
	{
		RememberPlayerPosition(mvLastKnownPlayerPos);
		mbPlayerLossHandled = true;
		gpBase->mpPlayer->GiveSanityBoost(eLuxPlayerSanityBoost_EnemyEvasion);
	}
}

//-----------------------------------------------------------------------

void iLuxEnemy::UpdateDarknessGlow(float afTimeStep)
{
	eLuxDifficultyLevel diffLevel = gpBase->GetDifficulty();
	if (diffLevel == eLuxDifficultyLevel_Hard) return;

	bool bNormalDiff = (diffLevel == eLuxDifficultyLevel_Normal);

	////////////////////////////////
	//Decide how much the enemy should glow
	if(bNormalDiff)
	{
		mfDarknessGlowUpdateCount += afTimeStep;
		if (mfDarknessGlowUpdateCount >= 0.5f)
		{
			mfDarknessGlowUpdateCount -= 0.5f;

			mfDarknessGlowAlphaGoal = 1.0f - mfCurrentLightLevel;

			if (mfDarknessGlowAlphaGoal > 1.0f) mfDarknessGlowAlphaGoal = 1.0f;
		}

		///////////////////////////////
		//Smooth out the value
		if(mfDarknessGlowAlpha > mfDarknessGlowAlphaGoal)
		{
			mfDarknessGlowAlpha -= afTimeStep;
			if(mfDarknessGlowAlpha < mfDarknessGlowAlphaGoal) mfDarknessGlowAlpha = mfDarknessGlowAlphaGoal;
		}
		else
		{
			mfDarknessGlowAlpha += afTimeStep;
			if(mfDarknessGlowAlpha > mfDarknessGlowAlphaGoal) mfDarknessGlowAlpha = mfDarknessGlowAlphaGoal;
		}
	}
	////////////////////////////////
	//Always glow on easy
	else
	{
		mfDarknessGlowAlpha = 1.0f;
		mfDarknessGlowAlphaGoal = 1.0f;
	}

	////////////////////////////////
   // Calculate the variable sent to shader
	if (mpMeshEntity == NULL || !mpMeshEntity->IsVisible())
		return;

	cCamera* pCam = gpBase->mpPlayer->GetCamera();

	if (pCam->GetFrustum()->CollideBoundingVolume(mpMeshEntity->GetBoundingVolume()) == eCollision_Outside)
		return;

	float fAlpha = GetDarknessGlowAmount(cMath::Vector3Dist(pCam->GetPosition(), mpCharBody->GetPosition()));
	
	if (fAlpha <= 0.0f) 
		return;

	////////////////////////////////
	// Pass glow to shader
	for (int i = 0; i < mpMeshEntity->GetSubMeshEntityNum(); ++i)
	{
		gpBase->mpEffectRenderer->AddEnemyGlow(mpMeshEntity->GetSubMeshEntity(i), fAlpha);
	}
}

//-----------------------------------------------------------------------

bool iLuxEnemy::CheckPlayerLightMessage(cLuxStateMessage* apMessage)
{
	if (gpBase->GetDifficulty() != eLuxDifficultyLevel_Hard)
		return false;

	if (apMessage->mlCustomValue == eLuxEnemyPlayerLightPhase_Start)
	{
		mfPlayerLightBase = cMath::Min(mfPreviousLightLevel, mfCurrentLightLevel);
		SendMessage(eLuxEnemyMessage_PlayerLight, apMessage->mfCustomValue + 0.05f, false, apMessage->mvCustomValue, 0.0f, eLuxEnemyPlayerLightPhase_Check);
		return false;
	}

	if (apMessage->mlCustomValue == eLuxEnemyPlayerLightPhase_Check)
	{
		float fLightLevel = GetLightLevelAtEnemy();
		float fIncrease = fLightLevel - mfPlayerLightBase;

		mfCurrentLightLevel = fLightLevel;

		return fIncrease >= mfPlayerLightThreshold;
	}

	return false;
}

//-----------------------------------------------------------------------

float iLuxEnemy::GetLightLevelAtEnemy()
{
	float fLightLevel = gpBase->mpMapHelper->GetLightLevelAtPos(mpCharBody->GetPosition());
	fLightLevel += gpBase->mpMapHelper->GetLightLevelAtPos(mpCharBody->GetFeetPosition() + cVector3f(0, 0.1f, 0));
	fLightLevel *= 0.5f;

	if (fLightLevel > 1.0f) fLightLevel = 1.0f;

	return fLightLevel;
}


//-----------------------------------------------------------------------

float iLuxEnemy::GetDarknessGlowAmount(float afDistance) const
{
	eLuxDifficultyLevel diffLevel = gpBase->GetDifficulty();
	if (diffLevel == eLuxDifficultyLevel_Hard) return 0.0f;

	if (mpMeshEntity == NULL || !mpMeshEntity->IsVisible())
		return 0.0f;

	bool bNormalDiff = (diffLevel == eLuxDifficultyLevel_Normal);

	float fAlpha = bNormalDiff ? mfDarknessGlowAlpha : 1.0f;
	if (fAlpha <= 0.0f) return 0.0f;

	if (bNormalDiff && afDistance > mfEnemyDarknessGlowMaxDistance)
		return 0.0f;

	float fDistMul = 1.0f;
	float fLowerGlowThreshold = bNormalDiff ?	mfEnemyDarknessGlowMaxDistance * 0.5f :
												mfEnemyDarknessGlowMaxDistance;

	float fLowestGlowAmount = bNormalDiff ? 0.0f : 0.75f;

	////////////////////////////////
	// Lower glow with distance
	if (fLowerGlowThreshold > 0.0f && afDistance > fLowerGlowThreshold)
	{
		fDistMul = cMath::Max(1.0f - ((afDistance - fLowerGlowThreshold) / fLowerGlowThreshold), fLowestGlowAmount);
	}

	////////////////////////////////
	// Final amount of glow
	return fAlpha * fAlpha * fDistMul;
}

//-----------------------------------------------------------------------

void iLuxEnemy::UpdateDamageCount(float afTimeStep)
{
	if (mfHealth <= 0)
		return;

	if (mfDamageCount <= 0.0f) return;

	mfDamageCount -= afTimeStep;
	
	if (mfDamageCount < 0.0f) mfDamageCount = 0.0f;
}

//-----------------------------------------------------------------------

void iLuxEnemy::UpdateAgitation(float afTimeStep)
{
	if (mfHealth <= 0)
		return;

	if (gpBase->GetDifficulty() < mAgitationMinDifficulty)
	{
		mfAgitation = 0.0f;
		return;
	}

	mfAgitation -= mfAgitationDecreaseSpeed * afTimeStep;
	mfAgitation = cMath::Clamp(mfAgitation, 0.0f, mfMaxAgitation);
}

//-----------------------------------------------------------------------

void iLuxEnemy::SetAgitation(float afAgitation)
{
	mfAgitation = cMath::Clamp(afAgitation, 0.0f, mfMaxAgitation);
}

void iLuxEnemy::AddAgitation(float afAmount)
{
	SetAgitation(mfAgitation + afAmount);
}

//-----------------------------------------------------------------------

float iLuxEnemy::GetAgitationNormalized() const
{
	if (mfMaxAgitation <= 0.0f)
		return 0.0f;

	return cMath::Clamp(mfAgitation / mfMaxAgitation, 0.0f, 1.0f);
}

float iLuxEnemy::GetAgitationFOVMul() const
{
	return cMath::Interpolate(1.0f, mfAgitationMaxFOVMul, GetAgitationNormalized());
}

float iLuxEnemy::GetAgitationMoveSpeedMul() const
{
	return cMath::Interpolate(1.0f, mfAgitationMaxMoveSpeedMul, GetAgitationNormalized());
}

//-----------------------------------------------------------------------

void iLuxEnemy::UpdateRegenHealth(float afTimeStep)
{
	if(mfHealth <= 0) return;

    if(mfHealth < mfMaxRegenHealth && mfRegenHealthSpeed >0)
	{
		mfHealth += afTimeStep * mfRegenHealthSpeed;
		if(mfHealth > mfMaxRegenHealth) mfHealth = mfMaxRegenHealth;
	}
}

void iLuxEnemy::UpdateHallucination(float afTimeStep)
{
	if(mbHallucination==false || mfHealth <= 0) return;

	float fDistSqr = cMath::Vector3DistSqr(mpCharBody->GetPosition(), gpBase->mpPlayer->GetCharacterBody()->GetPosition());
	if(fDistSqr < mfHallucinationEndDist * mfHallucinationEndDist)
	{
		FadeToSmoke(true);
	}
}

//-----------------------------------------------------------------------

void iLuxEnemy::UpdateAlignEntityWithGroundRay(float afTimeStep)
{
	if(mbAlignEntityWithGroundRay==false) return;

	mfCheckGroundRayCount -= afTimeStep;
	if(mfCheckGroundRayCount > 0) return;

	mfCheckGroundRayCount = 0.02f;

	///////////////////////////////////
	// Get the distance to ground
	float fStartAdd = 0.05f;
	float fDist=0;
	cVector3f vNormal;

	//Calculate the start postion depending the way that the character faces.
	cVector3f vMoveDir = cMath::MatrixMul(cMath::MatrixRotateY(mpCharBody->GetYaw()),cVector3f(0,0,-1));
	cVector3f vStartPos = mpCharBody->GetFeetPosition()+cVector3f(0,fStartAdd,0) + vMoveDir * mpCharBody->GetSize().x*0.5f;

    bool bIntersect = gpBase->mpMapHelper->GetClosestCharCollider(vStartPos, cVector3f(0,-1,0),0.5f,&fDist,&vNormal,NULL);
    if(bIntersect==false) return;
	fDist -= fStartAdd;

	///////////////////////////////////
	// Add dist to list, pop oldest element if full
	mlstGroundCheckDists.push_back(fDist);
	if((int)mlstGroundCheckDists.size() > mlMaxGroundCheckDists)
		mlstGroundCheckDists.pop_front();

	///////////////////////////////////
	// Calculate avg dist.
	float fFinalDist =0;
	for(tFloatListIt it = mlstGroundCheckDists.begin(); it != mlstGroundCheckDists.end(); ++it)
	{
		fFinalDist += *it;
	}
	fFinalDist /= (float)mlstGroundCheckDists.size();
	
	///////////////////////////////////
	// Set the offset matrix
	cMatrixf mtxOffset = m_mtxCharMeshOffset;
	mtxOffset.SetTranslation(mtxOffset.GetTranslation() + cVector3f(0,-fFinalDist,0));
    mpCharBody->SetEntityOffset(mtxOffset);
}

//-----------------------------------------------------------------------

void iLuxEnemy::UpdateHeadMovement(float afTimeStep)
{
	if (!mpMeshEntity)	return;
	if (!mbActive)		return;
	if (mfHealth <= 0)	return;

	float fWantedAngle = 0.0f;
	bool bAllowFollow = false;
	bool bForcedLookAt = false;

	cVector3f vFollowPos = 0;
	const cVector3f vFollowFromPos = mpMeshEntity->GetWorldPosition();

	/////////////////////////////////
	// Manually selected
	if (mpEnemyLookAt != NULL)
	{
		if (!mpEnemyLookAt->Update(afTimeStep, vFollowFromPos))
		{
			StopEnemyLookAt();
		}
		else
		{
			bForcedLookAt = true;
			vFollowPos = mpEnemyLookAt->GetWhere() - vFollowFromPos;

			if (vFollowPos.SqrLength() > kEpsilonf * kEpsilonf)
			{
				bAllowFollow = true;
			}
		}
	}

	/////////////////////////////////
	// Automatically selected
	if (!bForcedLookAt)
	{
		if (CanSeePlayer() && !mbDisableTriggers)
		{
			bAllowFollow = true;
			vFollowPos = gpBase->mpPlayer->GetCharacterBody()->GetPosition() - vFollowFromPos;
		}
		else if (mCurrentState == eLuxEnemyState_Investigate)
		{
			bAllowFollow = true;
			vFollowPos = mvTempPos - vFollowFromPos;
		}
		else
		{
			cLuxEnemyPatrolNode* pNode = GetCurrentPatrolNode();

			if (pNode != NULL && pNode->mpNode != NULL)
			{
				vFollowPos = pNode->mpNode->GetPosition() - vFollowFromPos;

				cVector3f vFlatFollowPos = vFollowPos;
				vFlatFollowPos.y = 0.0f;

				if (vFlatFollowPos.SqrLength() > kEpsilonf * kEpsilonf)
				{
					bAllowFollow = true;
				}
			}
		}
	}

	/////////////////////////////////
	// Calculate the angle
	if (bAllowFollow)
	{
		cMatrixf mtxMeshInv = cMath::MatrixInverse(mpMeshEntity->GetWorldMatrix());

		cVector3f vRight = mtxMeshInv.GetRight();
		cVector3f vFwd = mtxMeshInv.GetForward();

		vFwd.y = 0.0f;
		vRight.y = 0.0f;
		vFollowPos.y = 0.0f;

		// The target may differ only vertically.
		if (vFollowPos.SqrLength() > kEpsilonf * kEpsilonf)
		{
			vFwd.Normalize();
			vRight.Normalize();
			vFollowPos.Normalize();

			fWantedAngle = cMath::Vector3Angle(vFwd, vFollowPos);

			if (cMath::Vector3Dot(vRight, vFollowPos) < 0.0f)
			{
				fWantedAngle = -fWantedAngle;
			}

			fWantedAngle = cMath::Clamp(fWantedAngle, -mfMaxHeadAngle, mfMaxHeadAngle);
		}
	}

	////////////////////////////////
	// Move the angle
	if (fabs(mfHeadAngle - fWantedAngle) > kEpsilonf)
	{
		const float fAngleDist = cMath::GetAngleDistanceRad(mfHeadAngle, fWantedAngle);
		const float fTurnSpeed = cMath::Clamp(mfHeadMoveSpeedMul * fAngleDist, -mfHeadMoveMaxSpeed, mfHeadMoveMaxSpeed);
		mfHeadAngle += fTurnSpeed * afTimeStep;
	}

	////////////////////////////////
	// Rotate
	for (size_t i = 0; i < mvHeadMoveBones.size(); ++i)
	{
		cLuxProp_EnemyHeadMoveBone& boneData = mvHeadMoveBones[i];

		if (boneData.mlBoneIdx < 0)
			continue;

		cBoneState* pBoneState = mpMeshEntity->GetBoneState(boneData.mlBoneIdx);

		if (pBoneState == NULL)
			continue;

		pBoneState->SetUsePreTransform(true);

		const cQuaternion qHeadRotate(mfHeadAngle * boneData.mfMul, boneData.mvRotVec);

		pBoneState->SetPreTransform(cMath::MatrixQuaternion(qHeadRotate));
	}
}

//-----------------------------------------------------------------------

void iLuxEnemy::UseMoveStateAnimations()
{
	mpMover->UseMoveStateAnimations();
}

//-----------------------------------------------------------------------

bool iLuxEnemy::TriggersDisabled()
{
	return mbDisableTriggers || gpBase->mpPlayer->GetHelperFlashback()->IsActive();
}

//-----------------------------------------------------------------------

bool iLuxEnemy::Attack(const cEnemyAttackSizeData &aSizeData, const cEnemyAttackDamageData &aDamageData, float afDamageMul)
{
	bool bHitPlayer = false;
	bool bHit = gpBase->mpMapHelper->ShapeDamage(GetAttackShape(aSizeData.mlShapeIdx), GetDamageShapeMatrix(aSizeData.mvOffset), mpCharBody->GetPosition(),
												aDamageData.mfMinDamage*afDamageMul, aDamageData.mfMaxDamage*afDamageMul, 
												aDamageData.mfForce, aDamageData.mfMaxImpulse, 
												aDamageData.mlStrength, aDamageData.mfHitSpeed,
												aDamageData.mDamageType, aDamageData.mWeaponHitType,
												false, aDamageData.mbCheckPlayer, aDamageData.mbCheckProps, true,
												&bHitPlayer);	
	if(bHit)
	{
		mlAttackHitCounter++;
		PlaySound(aDamageData.msHitSound);
	}

	return (mbLastAttackHitPlayer = bHitPlayer);
}

//-----------------------------------------------------------------------

void iLuxEnemy::SetMoveSpeed(eLuxEnemyMoveSpeed aType)
{
	mfForwardSpeed = mfDefaultForwardSpeed[mCurrentPose][aType];
	mfBackwardSpeed = mfDefaultBackwardSpeed[mCurrentPose][aType];
	mfForwardAcc = mfDefaultForwardAcc[mCurrentPose][aType];
	mfForwardDeacc = mfDefaultForwardDeacc[mCurrentPose][aType];
}

//-----------------------------------------------------------------------

cAINode *iLuxEnemy::GetSearchForPlayerNode(int alMaxIterations, float afMaxAngleMul, float afMinDistMul, float afMaxDistMul)
{
	float fMaxAngle = mfPlayerSearchMaxAngle * afMaxAngleMul;

	////////////////////
	//Iterate until a node is found or max iterations is reached.
	for(int i=0; i<alMaxIterations; ++i)
	{
		//Get the angle 
		float fAngle = cMath::RandRectf(-fMaxAngle, fMaxAngle);

		//Get the distance and direction to player
		cVector3f vToPlayer = gpBase->mpPlayer->GetCharacterBody()->GetFeetPosition() - mpCharBody->GetFeetPosition();
		float fToPlayerDist = vToPlayer.Length();
		vToPlayer.Normalize();

		//Rotate the direction to player 
		cVector3f vSearchDir = cMath::MatrixMul(cMath::MatrixRotateY(fAngle), vToPlayer);

		//The length to use
		float fLength = cMath::RandRectf(mfPlayerSearchMinDistMul*afMinDistMul, mfPlayerSearchMaxDistMul*afMaxDistMul) * fToPlayerDist;

		//The wanted positon
		cVector3f vWantedPos = mpCharBody->GetFeetPosition() + vSearchDir*fLength;

		//Find the node closests to the postion
		cAINode * pNode = mpPathfinder->GetNodeAtPos(vWantedPos, 0, fLength,true, false, true, mpLastSearchNode);
		if(pNode)
		{
			mpLastSearchNode = pNode;
			return pNode;
		}
	}
	
	////////////////////
	//Jut pick a random node around the enemy
	return mpPathfinder->GetNodeAtPos(mpCharBody->GetFeetPosition(), 0, 13.0f,false, false, true, mpLastSearchNode);
}

//-----------------------------------------------------------------------

cAINode *iLuxEnemy::GetPatrolAroundPlayerNode(int alMaxIterations, float afMaxAngleMul, float afMinDistMul, float afMaxDistMul)
{
	float fMaxAngle = mfPlayerPatrolMaxAngle * afMaxAngleMul;

	cVector3f vPlayerFeetPos = gpBase->mpPlayer->GetCharacterBody()->GetFeetPosition();

	////////////////////
	//Iterate until a node is found or max iterations is reached.
	for(int i=0; i<alMaxIterations; ++i)
	{
		//Get the angle 
		float fAngle = cMath::RandRectf(-fMaxAngle, fMaxAngle);

		//Get the distance direction from player to enemy start position.
		cVector3f vToStart = mvStartPosition - vPlayerFeetPos;
		vToStart.Normalize();

		//Rotate the direction to player 
		cVector3f vSearchDir = cMath::MatrixMul(cMath::MatrixRotateY(fAngle), vToStart);

		//The length to use
		float fLength = cMath::RandRectf(mfPlayerPatrolMinDist*afMinDistMul, mfPlayerPatrolMaxDist*afMaxDistMul);

		//The wanted position
		cVector3f vWantedPos = vPlayerFeetPos + vSearchDir*fLength;

		//Find the node closets to the position
		cAINode * pNode = mpPathfinder->GetNodeAtPos(vWantedPos, 0, fLength,true, false, true, mpLastSearchNode);
		if(pNode)
		{
			mpLastSearchNode = pNode;
			return pNode;
		}
	}

	////////////////////
	//Jut pick a random node around the enemy
	return mpPathfinder->GetNodeAtPos(mpCharBody->GetFeetPosition(), 0, 13.0f,false, false, true, mpLastSearchNode);
}

//-----------------------------------------------------------------------

static const cVector2f gvPosAdds[] = {cVector2f(0,0),
										cVector2f(0.75,0),
										cVector2f(-0.75,0),
										cVector2f(0,1),
										cVector2f(0,-1),
										cVector2f(0.5,0.5),
										cVector2f(-0.5,0.5),
										cVector2f(0.25,0),
										cVector2f(-0.25,0)
};

bool iLuxEnemy::LineOfSight(const cVector3f &avPos, const cVector3f &avSize, bool abCheckFOV)
{
	return LineOfSight(avPos, avSize, abCheckFOV, mpCharBody->GetPosition() + cVector3f(0,mpCharBody->GetSize().y/2 - 0.1f, 0));
}

bool iLuxEnemy::LineOfSight(const cVector3f &avPos, const cVector3f &avSize, bool abCheckFOV, const cVector3f& avSourcePos)
{
	/////////////////////////////////////////
	//Get the start and end center for the test.
	cVector3f vStartCenter = avSourcePos;
	cVector3f vEndCenter = avPos;

	/////////////////////////////
	//Calculate the right vector
	const cVector3f vForward = cMath::Vector3Normalize(vEndCenter - vStartCenter);
	const cVector3f vUp = cVector3f(0,1.0f,0);
	const cVector3f vRight = cMath::Vector3Cross(vForward, vUp);

	////////////////////////////////////
	//Check if the pos is within FOV
	if(abCheckFOV)
	{
		if(InFOV(avPos)==false)
		{
			return false;
		}
	}

	/////////////////////////////////////
	//Get the half with and height. Make them a little smaller so that player can slide over junk on floor.
	const float fHalfWidth = avSize.x * 0.4f;
	const float fHalfHeight = avSize.y * 0.4f;

	////////////////////////////
	// Init variables
	//Count of 2 is need for a line of sight success.
	int lCount=0;
	const int lMaxAdds = 9;
	
	///////////////////////////////////
	//Iterate through all the rays.
	for(int i=0; i< lMaxAdds; ++i)
	{
		cVector3f vAdd = vRight * (gvPosAdds[i].x*fHalfWidth) + vUp * (gvPosAdds[i].y*fHalfHeight);
		cVector3f vStart = vStartCenter + vAdd;
		cVector3f vEnd = vEndCenter + vAdd;

		if(gpBase->mpMapHelper->CheckLineOfSight(vStart, vEnd,false))
		{
			lCount++;
		}

		if(lCount==2)
		{
			return true;
		}
	}
	
	return false;
}

//-----------------------------------------------------------------------

int iLuxEnemy::CreateAttackShape(cWorld *apWorld, cVector3f &avSize, eCollideShapeType aType)
{
	iPhysicsWorld *pPhysicsWorld = apWorld->GetPhysicsWorld();
	iCollideShape *pShape = NULL;
	
	switch(aType)
	{
	case eCollideShapeType_Box:
		pShape = pPhysicsWorld->CreateBoxShape(avSize, NULL);
		break;
	case eCollideShapeType_Sphere:
		pShape = pPhysicsWorld->CreateSphereShape(avSize, NULL);
		break;
	case eCollideShapeType_Cylinder:
		pShape = pPhysicsWorld->CreateCylinderShape(avSize.x, avSize.y, NULL);
		break;
	case eCollideShapeType_Capsule:
		pShape = pPhysicsWorld->CreateCapsuleShape(avSize.x, avSize.y, NULL);
		break;
	}

	if(pShape)
	{
		mvAttackShapes.push_back(pShape);
		return (int)mvAttackShapes.size() -1;
	}
	return -1;
}

//-----------------------------------------------------------------------

cMatrixf iLuxEnemy::GetDamageShapeMatrix(const cVector3f& avOffset)
{
	cVector3f vPos =	mpCharBody->GetPosition() +
						mpCharBody->GetRight() * avOffset.x +
						mpCharBody->GetUp() * avOffset.y +
						mpCharBody->GetForward() * avOffset.z;

	cVector3f vRot = cVector3f(0,mpCharBody->GetYaw(),0);
	cMatrixf mtxOffset = cMath::MatrixRotate(vRot,eEulerRotationOrder_XYZ);
	mtxOffset.SetTranslation(vPos);

	return mtxOffset;
}

//-----------------------------------------------------------------------

cLuxProp_Object* iLuxEnemy::GetClosestFood(float afMaxDist, float afMaxHeightDist)
{
	cLuxProp_Object *pOutputFood=NULL;
	float fShortestDist=-1;

	cLuxEntityIterator it = mpMap->GetEntityIterator();
	while(it.HasNext())
	{
		///////////////////////////////////////////
		// Check so type is correct
		iLuxEntity *pEntity = it.Next();
        if(pEntity->GetEntityType() != eLuxEntityType_Prop) continue;
		
		iLuxProp *pProp = static_cast<iLuxProp*>(pEntity);
		if(pProp->GetPropType() != eLuxPropType_Object) continue;

		cLuxProp_Object *pObject = static_cast<cLuxProp_Object*>(pProp);
		if(pObject->IsFood()==false) continue;

		int lBodies = pObject->GetBodyNum();

		if (lBodies <= 0) continue;

		float fMaxVol = 0.0f;
		int lBestBody = 0;

		for (int i = 0; i < lBodies; ++i)
		{
			cBoundingVolume* pBv = pObject->GetBody(i)->GetBoundingVolume();
			cVector3f vMins = pBv->GetMin();
			cVector3f vMaxs = pBv->GetMax();
			cVector3f vExtents = vMaxs - vMins;
			float     fVolume = vExtents.x * vExtents.y * vExtents.z;
			if (fVolume > fMaxVol)
			{
				fMaxVol = fVolume;
				lBestBody = i;
			}
		}

		cBoundingVolume* pBestBV = pObject->GetBody(lBestBody)->GetBoundingVolume();

		///////////////////////////////////////////
		// Check if height is correct
		float fFoodLowestY = pBestBV->GetMin().y;
		float fHeightDelta = cMath::Abs(fFoodLowestY - mpCharBody->GetFeetPosition().y);
		if (fHeightDelta > afMaxHeightDist)    continue;

		///////////////////////////////////////////
		// Check distance
		cVector3f vFoodPos = pObject->GetBody(lBestBody)->GetWorldPosition();
		float fDistSqr = cMath::Vector3DistSqr(mpCharBody->GetPosition(), vFoodPos);

		if(fDistSqr > afMaxDist*afMaxDist) continue;

		if(fShortestDist <0 || fDistSqr < fShortestDist)
		{
			fShortestDist = fDistSqr;
			pOutputFood = pObject;
		}
	}

	return pOutputFood;
}

//-----------------------------------------------------------------------

cVector3f iLuxEnemy::GetPlayerFeetPos()
{
	return gpBase->mpPlayer->GetCharacterBody()->GetFeetPosition();
}

//-----------------------------------------------------------------------

bool iLuxEnemy::GetPlayerCrouching()
{
	bool bCrouching = false;
	cLuxPlayer* pPlayer = gpBase->mpPlayer;

	if (gpBase->mpPlayer->GetCurrentMoveState() == eLuxMoveState_Normal)
	{
		cLuxMoveState_Normal* pNormalMove = static_cast<cLuxMoveState_Normal*>(pPlayer->GetCurrentMoveStateData());
		if (pNormalMove->IsCrouching())
		{
			bCrouching = true;
		}
	}

	return bCrouching;
}

//-----------------------------------------------------------------------

float iLuxEnemy::CalculateEnemyRange()
{
	///////////////////////////////////////
	// Variables
	cLuxPlayer* pPlayer = gpBase->mpPlayer;
	iCharacterBody* pPlayerBody = pPlayer->GetCharacterBody();
	bool bHard = gpBase->GetDifficulty() == eLuxDifficultyLevel_Hard;
	bool bCrouching = GetPlayerCrouching();
	bool bLanternOn = pPlayer->GetHelperLantern()->IsActive();
	bool bPlayerMoving = bHard ? pPlayer->GetAvgSpeed() > 0.01f : pPlayer->GetAvgSpeed() > 0.2f;
	bool bPlayerLeaning = pPlayer->GetLean()->IsLeaning();

	cBoundingVolume* pPlayerBV = pPlayerBody->GetCurrentBody()->GetBoundingVolume();
	cBoundingVolume* pEnemyBV = mpCharBody->GetCurrentBody()->GetBoundingVolume();

	float fPlayerSizeY = pPlayerBV->GetMax().y - pPlayerBV->GetMin().y;
	float fEnemyEndY = pEnemyBV->GetMax().y;

	cVector2f vDeadZoneRange = {
		fEnemyEndY - (fPlayerSizeY * 0.5f),
		fEnemyEndY + (fPlayerSizeY * 0.5f)
	};

	bool bPlayerAtEyeLevel =
		(GetPlayerFeetPos().y >= vDeadZoneRange.x) &&
		(GetPlayerFeetPos().y <= vDeadZoneRange.y);

	float fMaxRange = mfSightRange;

	///////////////////////////////////////
	// Lantern
	if (bLanternOn)
	{
		float fMul = 1.0f;

		switch (gpBase->GetDifficulty())
		{
			case eLuxDifficultyLevel_Easy:
				fMul += 0.25f;
				break;
			case eLuxDifficultyLevel_Normal:
				fMul += 0.50f;
				break;
			case eLuxDifficultyLevel_Hard:
				fMul += 0.75f;
				break;
			default:
				break;
		}

		fMaxRange *= fMul;
	}

	///////////////////////////////////////
	// Darkness and crouching
	if (!bPlayerAtEyeLevel || !bHard)
	{
		if (bLanternOn == false &&
			pPlayer->GetHelperLightLevel()->GetNormalLightLevel() < mfPlayerInDarknessLightLevel &&
			!bPlayerMoving &&
			mbSkipVisibilityRangeHandicaps == false)
		{
			fMaxRange = mfDarknessSightRange;
		}
		if (bCrouching &&
			bLanternOn == false &&
			mbSkipVisibilityRangeHandicaps == false)
		{
			fMaxRange *= mfCrouchVisibleRangeMul;
		}
	}

	///////////////////////////////////////
	// Sanity and player staring
	if (bHard)
	{
		//+ 0.0—10.0 range
		fMaxRange += cMath::Max(
			(100.0f - gpBase->mpPlayer->GetSanity()) * 0.1f,
			GetAgitationNormalized() * 10.0f);

		//+ 0.0—10.0 range
		fMaxRange += IsSeenByPlayer() ?
			cMath::Max(0.0f, 10.0f - DistToPlayer()) :
			0.0f;
	}

	///////////////////////////////////////
	// Ducking and Leaning
	if (!bPlayerMoving && !bPlayerAtEyeLevel)
	{
		float fPitch = gpBase->mpPlayer->GetCamera()->GetPitch();
		//× 0.5—1.0
		fMaxRange *= 1.0f - 0.5f * cMath::Clamp(
			(-fPitch - cMath::ToRad(60.0f)) /
			cMath::ToRad(30.0f),
			0.0f,
			1.0f);

		fMaxRange *= bPlayerLeaning ? 0.75f : 1.0f;
	}

	///////////////////////////////////////
	// Sanity collapse
	if (pPlayer->GetInsanityCollapse()->IsActive())
	{
		fMaxRange = mfDarknessSightRange * mfCrouchVisibleRangeMul;
	}

	return cMath::Min(fMaxRange, mfActivationDistance);
}

//-----------------------------------------------------------------------

float iLuxEnemy::Dist2D(const cVector3f &avPos)
{
	cVector3f vStart = mpCharBody->GetFeetPosition();
	cVector3f vEnd = avPos;
	vStart.y =0;
	vEnd.y =0;

	return cMath::Vector3Dist(vStart,vEnd);
}

float iLuxEnemy::DistToChar(iCharacterBody *apBody)
{
	return cMath::Vector3Dist(mpCharBody->GetFeetPosition(), apBody->GetFeetPosition());
}

float iLuxEnemy::DistToChar2D(iCharacterBody *apBody)
{
	cVector3f vStart = mpCharBody->GetFeetPosition();
	cVector3f vEnd = apBody->GetFeetPosition();
	vStart.y =0;
	vEnd.y =0;

	return cMath::Vector3Dist(vStart,vEnd);
}

float iLuxEnemy::AbsHeightDistToChar(iCharacterBody *apBody)
{
	cVector3f vStart = mpCharBody->GetFeetPosition();
	cVector3f vEnd = apBody->GetFeetPosition();

	return cMath::Abs(vStart.y - vEnd.y);
}

cVector3f iLuxEnemy::GetDirection2D(const cVector3f &avPos)
{
	cVector3f vDiff = avPos - mpCharBody->GetPosition();
	vDiff.y=0; vDiff.Normalize();
	return vDiff;
}

float iLuxEnemy::DistToPlayer()
{
	if(gpBase->mpPlayer->IsDead()) return 100000.0f;
	return DistToChar(gpBase->mpPlayer->GetCharacterBody());
}

float iLuxEnemy::DistToPlayer2D()
{
	if(gpBase->mpPlayer->IsDead()) return 100000.0f;

	return DistToChar2D(gpBase->mpPlayer->GetCharacterBody());
}

float iLuxEnemy::DistToPlayer2D(const cVector3f& avPos)
{
	return cMath::Vector2DistXZ(gpBase->mpPlayer->GetCharacterBody()->GetPosition(), avPos);
}

float iLuxEnemy::AbsHeightDistToPlayer()
{
	if(gpBase->mpPlayer->IsDead()) return 100000.0f;

	return AbsHeightDistToChar(gpBase->mpPlayer->GetCharacterBody());
}

cVector3f iLuxEnemy::GetDirection2DToPlayer()
{
	return GetDirection2D(gpBase->mpPlayer->GetCharacterBody()->GetPosition());
}

//-----------------------------------------------------------------------

bool iLuxEnemy::IsSeenByPlayer()
{
	///////////////////////////////
	// Check frustum
	cFrustum *pFrustum = gpBase->mpPlayer->GetCamera()->GetFrustum();
	if(pFrustum->CollideBoundingVolume(mpCharBody->GetCurrentBody()->GetBoundingVolume())==eCollision_Outside)
	{
		return false;
	}

	///////////////////////////////
	// Line of sight with rays
	cVector3f vPlayerEyePos = gpBase->mpPlayer->GetCamera()->GetPosition();

	return LineOfSight(mpCharBody->GetPosition(), mpCharBody->GetSize(), false,vPlayerEyePos);
}

//-----------------------------------------------------------------------

bool iLuxEnemy::IsInPlayerFovAtFeetPos(const cVector3f& avFeetPos)
{
	cBoundingVolume bv;
	bv = *mpCharBody->GetCurrentBody()->GetBoundingVolume();
	bv.SetPosition(avFeetPos + cVector3f(0, mpCharBody->GetSize().y/2, 0) );

	cFrustum *pFrustum = gpBase->mpPlayer->GetCamera()->GetFrustum();
	return pFrustum->CollideBoundingVolume(&bv)!=eCollision_Outside;
}

//-----------------------------------------------------------------------

bool iLuxEnemy::IsVisibleToPlayerAtFeetPos(const cVector3f& avFeetPos)
{
	cVector3f vPlayerEyePos = gpBase->mpPlayer->GetCamera()->GetPosition();
	cVector3f vCharPos = avFeetPos;
	vCharPos.y += mpCharBody->GetSize().y/2;

	return LineOfSight(vCharPos, mpCharBody->GetSize(), false, vPlayerEyePos);
}

//-----------------------------------------------------------------------

float iLuxEnemy::GetPlayerMovementTowardEnemyAmount()
{
	iCharacterBody *pPlayerBody = gpBase->mpPlayer->GetCharacterBody();
	
	cVector3f vPlayerDir = pPlayerBody->GetVelocity(gpBase->mpEngine->GetStepSize());
	vPlayerDir.y =0;
	
	//If not moving much, return lowest amount
    if(vPlayerDir.SqrLength() < 0.1f*0.1f) return -1; 
	vPlayerDir.Normalize();

	cVector3f vPlayerToEnemyDir = mpCharBody->GetPosition() - pPlayerBody->GetPosition();
	vPlayerToEnemyDir.y =0; vPlayerToEnemyDir.Normalize();

	return cMath::Vector3Dot(vPlayerDir, vPlayerToEnemyDir);
}

//-----------------------------------------------------------------------

float iLuxEnemy::GetEffectiveFOVMul() const
{
	float fDiffMul = 1.0f;

	switch (gpBase->GetDifficulty())
	{
	case eLuxDifficultyLevel_Easy:
		fDiffMul -= 0.125f;
		break;

	case eLuxDifficultyLevel_Hard:
		fDiffMul += 0.125f;
		break;
	}

	return mfFOVMul * fDiffMul * GetAgitationFOVMul();
}

//-----------------------------------------------------------------------

bool iLuxEnemy::OutsideStartRadius()
{
	float fDist = cMath::Vector3Dist(mpCharBody->GetFeetPosition(), mvStartPosition);

	return fDist > mfActivationDistance * 1.2f + 2.0f;
}

//-----------------------------------------------------------------------

bool iLuxEnemy::InFOV(const cVector3f &avPos)
{
	float fFOV = mfFOV * GetEffectiveFOVMul();
    if(fFOV < k2Pif)
	{
		cVector3f vStartCenter = mpCharBody->GetPosition() + cVector3f(0,mpCharBody->GetSize().y/2 - 0.2f, 0); //Use eye pos

		const cVector3f vDirToPos = cMath::Vector3Normalize(avPos - vStartCenter);
		cVector3f vEnemyForward = mpCharBody->GetForward();

		cVector3f vToPlayerAngle = cMath::GetAngleFromPoints3D(0,vDirToPos);
		cVector3f vEnemyAngle = cMath::GetAngleFromPoints3D(0,vEnemyForward);

		float fAngleX = cMath::Abs(cMath::GetAngleDistanceRad(vToPlayerAngle.x,vEnemyAngle.x));
		float fAngleY = cMath::Abs(cMath::GetAngleDistanceRad(vToPlayerAngle.y,vEnemyAngle.y));

		if(fAngleY > fFOV*0.5f) return false;
		if(fAngleX > fFOV*mfFOVXMul*0.5f) return false;
	}
	return true;
}

bool iLuxEnemy::PlayerInFOV()
{
	return InFOV(gpBase->mpPlayer->GetCharacterBody()->GetPosition());
}

//-----------------------------------------------------------------------

void iLuxEnemy::SetFOVMul(float afMul)
{
	mfFOVMul = afMul;
}

//-----------------------------------------------------------------------

void iLuxEnemy::OnSetActive(bool abX)
{	
	if(mpCharBody)
	{
		mpCharBody->SetActive(abX);
	}

	///////////////////
	//Mesh entity
	if(mpMeshEntity)
	{
		mpMeshEntity->SetActive(abX);
		mpMeshEntity->SetVisible(abX);
	}

	//Remove from attack and search music
	if(abX==false)
	{
		mpCurrentPrioSound = NULL;
		mlCurrentPrioSoundID = -1;

		RemoveMusic(eLuxEnemyMusic_Attack);
		RemoveMusic(eLuxEnemyMusic_Search);
		gpBase->mpPlayer->RemoveTerrorEnemy(this);

		SetDangerMusicPlayed(false);

		ChangeState(eLuxEnemyState_Idle);
	}
	
	OnSetActiveEnemySpecific(abX);
}

//-----------------------------------------------------------------------

void iLuxEnemy::SetForwardSpeedMul(float afMul)
{
	mfForwardSpeedMul = afMul;
}

float iLuxEnemy::GetEffectiveForwardSpeedMul() const
{
	float fDiffAdd = 0.0f;

	switch (gpBase->GetDifficulty())
	{
	case eLuxDifficultyLevel_Easy:
		fDiffAdd -= 0.05f;
		break;

	case eLuxDifficultyLevel_Hard:
		fDiffAdd += 0.05f;
		break;
	}

	return (mfForwardSpeedMul + fDiffAdd) * GetAgitationMoveSpeedMul();
}
//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// SAVE DATA STUFF
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------
kBeginSerializeBase(cLuxStateMessage_SaveData)

kSerializeVar(mlType, eSerializeType_Int32)
kSerializeVar(mfTime, eSerializeType_Float32)
kSerializeVar(mfCount, eSerializeType_Float32)

kSerializeVar(mvCustomValue, eSerializeType_Vector3f)
kSerializeVar(mfCustomValue, eSerializeType_Float32)
kSerializeVar(mlCustomValue, eSerializeType_Int32)

kSerializeVar(mlState, eSerializeType_Int32)

kEndSerialize()

//-----------------------------------------------------------------------

kBeginSerializeBase(cLuxEnemyPatrolNode_SaveData)

kSerializeVar(mlNodeId, eSerializeType_Int32)
kSerializeVar(mfWaitTime, eSerializeType_Float32)
kSerializeVar(msAnimation, eSerializeType_String)
kSerializeVar(mbLoopAnimation, eSerializeType_Bool)

kEndSerialize()

//-----------------------------------------------------------------------

kBeginSerializeVirtual(iLuxEnemy_SaveData, iLuxEntity_SaveData)

kSerializeVar(msFileName, eSerializeType_String)
kSerializeVar(m_mtxOnLoadTransform, eSerializeType_Matrixf)
kSerializeVar(mvOnLoadScale, eSerializeType_Vector3f)

kSerializeVar(mbRemoveOnMapLeave, eSerializeType_Bool)

kSerializeVar(mbForcedPlayerHunt, eSerializeType_Bool)

kSerializeVar(mbDisabled, eSerializeType_Bool)
kSerializeVar(mbDisableTriggers, eSerializeType_Bool)

kSerializeVar(mfHealth, eSerializeType_Float32)
kSerializeVar(mbCausesSanityDecrease, eSerializeType_Bool)

kSerializeVar(mfAgitation, eSerializeType_Float32)

kSerializeVar(mbHallucination, eSerializeType_Bool)

kSerializeVar(mbAutoRemoveAtPathEnd, eSerializeType_Bool)
kSerializeVar(mbAutoRemoveOutOfRange, eSerializeType_Bool)

kSerializeVar(mlCurrentState, eSerializeType_Int32)
kSerializeVar(mlNextState, eSerializeType_Int32)
kSerializeVar(mlPreviousState, eSerializeType_Int32)

kSerializeVar(mlSoundState, eSerializeType_Int32)
kSerializeVar(mbDangerMusicPlayed, eSerializeType_Int32)

kSerializeVar(mbUseTerrorSound, eSerializeType_Bool)
kSerializeVar(mbSearchMusicEnabled, eSerializeType_Bool)
kSerializeVar(mbHuntMusicEnabled, eSerializeType_Bool)
kSerializeVar(mbDangerMusicEnabled, eSerializeType_Bool)

kSerializeVar(mfLookForPlayerCount, eSerializeType_Float32)
kSerializeVar(mlPlayerInLOSCount, eSerializeType_Int32)
kSerializeVar(mbCanSeePlayer, eSerializeType_Bool)
kSerializeVar(mbPlayerDetected, eSerializeType_Bool)
kSerializeVar(mbPlayerInRange, eSerializeType_Bool)

kSerializeVar(mfCheckAtDoorCount, eSerializeType_Float32)
kSerializeVar(mbStuckAtDoor, eSerializeType_Bool)
kSerializeVar(mlStuckDoorID, eSerializeType_Int32)

kSerializeVar(mfForwardSpeed, eSerializeType_Float32)
kSerializeVar(mfBackwardSpeed, eSerializeType_Float32)
kSerializeVar(mfForwardAcc, eSerializeType_Float32)
kSerializeVar(mfForwardDeacc, eSerializeType_Float32)
kSerializeVar(mfForwardSpeedMul, eSerializeType_Float32)

kSerializeVar(mfDarknessGlowAlpha, eSerializeType_Float32)
kSerializeVar(mfDarknessGlowAlphaGoal, eSerializeType_Float32)

kSerializeVar(mlAttackHitCounter, eSerializeType_Int32)

kSerializeVar(mfFOVMul, eSerializeType_Float32)

kSerializeVar(msCurrentAnimName, eSerializeType_String)
kSerializeVar(mbAnimationIsSpeedDependant, eSerializeType_Bool)
kSerializeVar(mfAnimationSpeedMul, eSerializeType_Float32)
kSerializeVar(mbUseMoveAnimWhenCurrentIsOver, eSerializeType_Bool)

kSerializeVar(mvStartPosition, eSerializeType_Vector3f)

kSerializeVar(mvLastKnownPlayerPos, eSerializeType_Vector3f)
kSerializeVar(mfLastPlayerPosCount, eSerializeType_Float32)
kSerializeVar(mvLastPlayerPositionData1, eSerializeType_Vector3f)
kSerializeVar(mvLastPlayerPositionData2, eSerializeType_Vector3f)
kSerializeVar(mvLastPlayerPositionData3, eSerializeType_Vector3f)

kSerializeVar(mbTempBool, eSerializeType_Bool)

kSerializeVar(mfHeadAngle, eSerializeType_Float32)

kSerializeVar(mvTempPos, eSerializeType_Vector3f)
kSerializeVar(mfTempVal, eSerializeType_Float32)
kSerializeVar(mlTempVal, eSerializeType_Int32)
kSerializeVar(mfDamageCount, eSerializeType_Float32)

kSerializeClassContainer(mvPatrolNodes, cLuxEnemyPatrolNode_SaveData, eSerializeType_Class)
kSerializeVar(mlCurrentPatrolNode, eSerializeType_Int32)

kSerializeVar(mMeshEntity, eSerializeType_Class)
kSerializeClassContainer(mvPS, cEnginePS_SaveData, eSerializeType_Class)
kSerializeClassContainer(mvBeams, cEngineBeam_SaveData, eSerializeType_Class)
kSerializeClassContainer(mvLights, cEngineLight_SaveData, eSerializeType_Class)
kSerializeClassContainer(mvBillboards, cEngineBillboard_SaveData, eSerializeType_Class)

kSerializeClassContainer(mvMessages, cLuxStateMessage_SaveData, eSerializeType_Class)

kSerializeVar(mMover, eSerializeType_Class)
kSerializeVar(mPathfinder, eSerializeType_Class)

kSerializeVar(mCharBody, eSerializeType_Class)

kEndSerialize()

//-----------------------------------------------------------------------

iLuxEnemy_SaveData::~iLuxEnemy_SaveData()
{
}

//-----------------------------------------------------------------------

cEnginePS_SaveData* iLuxEnemy_SaveData::GetParticleSystem(cParticleSystem* apPS)
{
	for(size_t i=0; i<mvPS.Size();++i)
		if(mvPS[i].msName == apPS->GetName()) return &mvPS[i];

	return NULL;
}

//-----------------------------------------------------------------------

iLuxEntity* iLuxEnemy_SaveData::CreateEntity(cLuxMap *apMap)
{
	cWorld *pWorld = apMap->GetWorld();
	apMap->ResetLatestEntity();
	pWorld->CreateEntity(msName,m_mtxOnLoadTransform, msFileName, mlID, true, mvOnLoadScale);

	return apMap->GetLatestEntity();
}

//-----------------------------------------------------------------------

void iLuxEnemy::SaveToSaveData(iLuxEntity_SaveData* apSaveData)
{
	///////////////////////
	// Init
	super_class::SaveToSaveData(apSaveData);
	iLuxEnemy_SaveData *pData = static_cast<iLuxEnemy_SaveData*>(apSaveData);

    cWorld *pWorld = mpMap->GetWorld();
	iPhysicsWorld *pPhysicsWorld = pWorld->GetPhysicsWorld();

	///////////////////////
	//Properties
	kCopyToVar(pData, msFileName);
	kCopyToVar(pData, m_mtxOnLoadTransform);
	kCopyToVar(pData, mvOnLoadScale);

	kCopyToVar(pData, mbRemoveOnMapLeave);
	
	kCopyToVar(pData, mbForcedPlayerHunt);
	
	kCopyToVar(pData, mbDisabled);
	kCopyToVar(pData, mbDisableTriggers);

	kCopyToVar(pData, mfHealth);
	kCopyToVar(pData, mbCausesSanityDecrease);

	kCopyToVar(pData, mfAgitation);

	kCopyToVar(pData, mbHallucination);
	
	kCopyToVar(pData, mbAutoRemoveAtPathEnd);
	kCopyToVar(pData, mbAutoRemoveOutOfRange);
	
	pData->mlCurrentState = mCurrentState;
	pData->mlNextState = mNextState;
	pData->mlPreviousState = mPreviousState;

	pData->mlSoundState = mSoundState;

	kCopyToVar(pData, mbDangerMusicPlayed);
	kCopyToVar(pData, mbUseTerrorSound);
	kCopyToVar(pData, mbSearchMusicEnabled);
	kCopyToVar(pData, mbHuntMusicEnabled);
	kCopyToVar(pData, mbDangerMusicEnabled);

	kCopyToVar(pData, mfLookForPlayerCount);
	kCopyToVar(pData, mlPlayerInLOSCount);
	kCopyToVar(pData, mbCanSeePlayer);
	kCopyToVar(pData, mbPlayerDetected);
	kCopyToVar(pData, mbPlayerInRange);

	kCopyToVar(pData, mfCheckAtDoorCount);
	kCopyToVar(pData, mbStuckAtDoor);
	kCopyToVar(pData, mlStuckDoorID);

	kCopyToVar(pData, mfForwardSpeed);
	kCopyToVar(pData, mfBackwardSpeed);
	kCopyToVar(pData, mfForwardAcc);
	kCopyToVar(pData, mfForwardDeacc);
	kCopyToVar(pData, mfForwardSpeedMul);

	kCopyToVar(pData, mfDarknessGlowAlpha);
	kCopyToVar(pData, mfDarknessGlowAlphaGoal);

	kCopyToVar(pData, mlAttackHitCounter);

	kCopyToVar(pData, mfFOVMul);

	kCopyToVar(pData, mbAnimationIsSpeedDependant);
	kCopyToVar(pData, mfAnimationSpeedMul);
	kCopyToVar(pData, mbUseMoveAnimWhenCurrentIsOver);

	kCopyToVar(pData, mvStartPosition);

	kCopyToVar(pData, mvLastKnownPlayerPos);
	kCopyToVar(pData, mfLastPlayerPosCount);
	if(mvLastPlayerPositions.size() > 0)
		pData->mvLastPlayerPositionData1 = mvLastPlayerPositions[0];
	if(mvLastPlayerPositions.size() > 1)
		pData->mvLastPlayerPositionData2 = mvLastPlayerPositions[1];
	if(mvLastPlayerPositions.size() > 2)
		pData->mvLastPlayerPositionData3 = mvLastPlayerPositions[2];

	kCopyToVar(pData, mfHeadAngle);

	kCopyToVar(pData, mbTempBool);
	kCopyToVar(pData, mvTempPos);
	kCopyToVar(pData, mfTempVal);
	kCopyToVar(pData, mlTempVal);
	kCopyToVar(pData, mfDamageCount);

	kCopyToVar(pData, mlCurrentPatrolNode);

	///////////////////////
	//Patrol nodes
	pData->mvPatrolNodes.Resize(mvPatrolNodes.size());
	for(size_t i=0; i<mvPatrolNodes.size(); ++i)
	{
		pData->mvPatrolNodes[i].mlNodeId = 	mvPatrolNodes[i].mpNode->GetID();
		pData->mvPatrolNodes[i].mfWaitTime = 	mvPatrolNodes[i].mfWaitTime;
		pData->mvPatrolNodes[i].msAnimation = 	mvPatrolNodes[i].msAnimation;
		pData->mvPatrolNodes[i].mbLoopAnimation = mvPatrolNodes[i].mbLoopAnimation;
	}
	
	///////////////////////
	//Current animation
	if(mpCurrentAnimation)
		pData->msCurrentAnimName = mpCurrentAnimation->GetName();
	else
		pData->msCurrentAnimName = "";

	///////////////////////
	//Mesh Entity
	if(mpMeshEntity)
	{
		pData->mMeshEntity.FromMeshEntity(mpMeshEntity);
	}

	
	///////////////////////
	//Particle Systems
	pData->mvPS.Resize(mvParticleSystems.size());
	for(size_t i=0; i<mvParticleSystems.size(); ++i)
	{
		cParticleSystem* pPS = mvParticleSystems[i];

		if(pPS && pWorld->ParticleSystemExists(pPS)==false)
		{
			mvParticleSystems[i] = NULL;
			Warning("particle system %d in %s does not exist anymore!\n",i,GetName().c_str());
		}

		pData->mvPS[i].FromPS(mvParticleSystems[i]);
	}
	
	///////////////////////
	//Lights
	pData->mvLights.Resize(mvLights.size());
	for(size_t i=0; i<mvLights.size(); ++i)
	{
		pData->mvLights[i].FromLight(mvLights[i]);
	}
	
	///////////////////////
	//Billboards
	pData->mvBillboards.Resize(mvBillboards.size());
	for(size_t i=0; i<mvBillboards.size(); ++i)
	{
		pData->mvBillboards[i].FromBillboard(mvBillboards[i]);
	}

	///////////////////////
	//Messages
	for(tLuxStateMessageListIt it = mlstMessages.begin(); it != mlstMessages.end(); ++it)
	{
		cLuxStateMessage& message = *it;
		cLuxStateMessage_SaveData savedMessage;

		savedMessage.mfCount = message.mfCount;
		savedMessage.mfTime = message.mfTime;
		savedMessage.mvCustomValue = message.mvCustomValue;
		savedMessage.mfCustomValue = message.mfCustomValue;
		savedMessage.mlCustomValue = message.mlCustomValue;
		savedMessage.mlState = message.mState;
		savedMessage.mlType = message.mType;
		
        pData->mvMessages.Add(savedMessage);	
	}

	///////////////////////
	//Helpers
	pData->mMover.FromMover(mpMover);
	pData->mPathfinder.FromPathfinder(mpPathfinder);

	///////////////////////
	//Character body
	if(mpCharBody)
	{
		pData->mCharBody.FromBody(mpCharBody);
	}
}

//-----------------------------------------------------------------------

void iLuxEnemy::LoadFromSaveData(iLuxEntity_SaveData* apSaveData)
{
	///////////////////////
	// Init
	super_class::LoadFromSaveData(apSaveData);
	iLuxEnemy_SaveData *pData = static_cast<iLuxEnemy_SaveData*>(apSaveData);

	cWorld *pWorld = mpMap->GetWorld();
	iPhysicsWorld *pPhysicsWorld = pWorld->GetPhysicsWorld();

	///////////////////////
	//Properties
	kCopyFromVar(pData, m_mtxOnLoadTransform);
	kCopyFromVar(pData, mvOnLoadScale);

	kCopyFromVar(pData, mbRemoveOnMapLeave);
	
	kCopyFromVar(pData, mbForcedPlayerHunt);
	
	kCopyFromVar(pData, mbDisabled);
	kCopyFromVar(pData, mbDisableTriggers);

	kCopyFromVar(pData, mfHealth);
	kCopyFromVar(pData, mbCausesSanityDecrease);

	kCopyFromVar(pData, mfAgitation);

	kCopyFromVar(pData, mbHallucination);

	kCopyFromVar(pData, mbAutoRemoveAtPathEnd);
	kCopyFromVar(pData, mbAutoRemoveOutOfRange);
	
	mCurrentState = (eLuxEnemyState)pData->mlCurrentState;
	mNextState = (eLuxEnemyState)pData->mlNextState;
	mPreviousState = (eLuxEnemyState)pData->mlPreviousState;

	ChangeSoundState((eLuxEnemySoundState)pData->mlSoundState);

	kCopyFromVar(pData, mbDangerMusicPlayed);
	kCopyFromVar(pData, mbUseTerrorSound);
	kCopyFromVar(pData, mbSearchMusicEnabled);
	kCopyFromVar(pData, mbHuntMusicEnabled);
	kCopyFromVar(pData, mbDangerMusicEnabled);

	kCopyFromVar(pData, mfLookForPlayerCount);
	kCopyFromVar(pData, mlPlayerInLOSCount);
	kCopyFromVar(pData, mbCanSeePlayer);
	kCopyFromVar(pData, mbPlayerDetected);
	kCopyFromVar(pData, mbPlayerInRange);

	kCopyFromVar(pData, mfCheckAtDoorCount);
	kCopyFromVar(pData, mbStuckAtDoor);
	kCopyFromVar(pData, mlStuckDoorID);

	kCopyFromVar(pData, mfForwardSpeed);
	kCopyFromVar(pData, mfBackwardSpeed);
	kCopyFromVar(pData, mfForwardAcc);
	kCopyFromVar(pData, mfForwardDeacc);
	kCopyFromVar(pData,mfForwardSpeedMul);

	kCopyFromVar(pData, mfDarknessGlowAlpha);
	kCopyFromVar(pData, mfDarknessGlowAlphaGoal);

	kCopyFromVar(pData, mlAttackHitCounter);

	kCopyFromVar(pData,mfFOVMul);

	kCopyFromVar(pData, mbAnimationIsSpeedDependant);
	kCopyFromVar(pData, mfAnimationSpeedMul);
	kCopyFromVar(pData, mbUseMoveAnimWhenCurrentIsOver);

	kCopyFromVar(pData, mvStartPosition);

	kCopyFromVar(pData, mvLastKnownPlayerPos);
	kCopyFromVar(pData, mfLastPlayerPosCount);
	if (pData->mvLastPlayerPositionData1 != cVector3f(0))
		mvLastPlayerPositions.push_back(pData->mvLastPlayerPositionData1);
	if (pData->mvLastPlayerPositionData2 != cVector3f(0))
		mvLastPlayerPositions.push_back(pData->mvLastPlayerPositionData2);
	if (pData->mvLastPlayerPositionData3 != cVector3f(0))
		mvLastPlayerPositions.push_back(pData->mvLastPlayerPositionData3);
	if (mCurrentState == eLuxEnemyState_Search)
		mvPendingSearchPositions = mvLastPlayerPositions;

	kCopyFromVar(pData, mbTempBool);

	kCopyFromVar(pData, mfHeadAngle);

	kCopyFromVar(pData, mvTempPos);
	kCopyFromVar(pData, mfTempVal);
	kCopyFromVar(pData, mlTempVal);
	kCopyFromVar(pData, mfDamageCount);

	kCopyFromVar(pData, mlCurrentPatrolNode);

	///////////////////////
	//Current animation
	if(pData->msCurrentAnimName != "")
	{
		mpCurrentAnimation = mpMeshEntity->GetAnimationStateFromName(pData->msCurrentAnimName);
	}
	else
	{
		mpCurrentAnimation = NULL;
	}
	
	///////////////////////
	//Mesh Entity
	if(mpMeshEntity)
	{
		pData->mMeshEntity.ToMeshEntity(mpMeshEntity);
	}

	///////////////////////
	//Lights
	for(size_t i=0; i<mvLights.size(); ++i)
	{
		pData->mvLights[i].ToLight(mvLights[i], mpMap);
	}
	
	///////////////////////
	//Particle Systems
	int lCount=0;
	for(std::vector<cParticleSystem*>::iterator it = mvParticleSystems.begin(); it != mvParticleSystems.end();)
	{
		cParticleSystem *pPS = *it;

		cEnginePS_SaveData *pSavePS = pData->GetParticleSystem(pPS);
		if(pSavePS)
		{
			pSavePS->ToPS(pPS);
			++it;
		}
		else
		{
			//check if a null was previously saved
			if(pData->mvPS.Size() == mvParticleSystems.size() && pData->mvPS[lCount].msType == "")
			{
				++it;
			}
			//a particle system has been removed.
			else
			{
				pWorld->DestroyParticleSystem(pPS);
				it = mvParticleSystems.erase(it);
			}
		}

		++lCount;
	}

	///////////////////////
	//Billboards
	for(size_t i=0; i<mvBillboards.size(); ++i)
	{
		pData->mvBillboards[i].ToBillboard(mvBillboards[i]);
	}

	///////////////////////
	//Messages
	for(size_t i=0; i<pData->mvMessages.Size(); ++i)
	{
		cLuxStateMessage message;
		cLuxStateMessage_SaveData& savedMessage = pData->mvMessages[i];

		message.mfCount =		savedMessage.mfCount;
		message.mfTime =		savedMessage.mfTime;
		message.mvCustomValue = savedMessage.mvCustomValue;
		message.mfCustomValue= savedMessage.mfCustomValue;
		message.mlCustomValue = savedMessage.mlCustomValue;
		message.mState =		(eLuxEnemyState)savedMessage.mlState;
		message.mType =			(eLuxEnemyMessage)savedMessage.mlType;

		mlstMessages.push_back(message);	
	}

	///////////////////////
	//Helpers
	pData->mMover.ToMover(mpMover);
	pData->mPathfinder.ToPathfinder(mpPathfinder);

	///////////////////////
	//Character body
	if(mpCharBody)
	{
		pData->mCharBody.ToBody(mpCharBody);
	}
}

//-----------------------------------------------------------------------

void iLuxEnemy::SetupSaveData(iLuxEntity_SaveData *apSaveData)
{
	super_class::SetupSaveData(apSaveData);
	iLuxEnemy_SaveData *pData = static_cast<iLuxEnemy_SaveData*>(apSaveData);

	cAINodeContainer *pNodeContainer =  mpPathfinder->GetNodeContainer();

	///////////////////////
	//Patrol nodes
	if(pNodeContainer)
	{
		mvPatrolNodes.reserve(pData->mvPatrolNodes.Size());
		for(size_t i=0; i<pData->mvPatrolNodes.Size(); ++i)
		{
			cLuxEnemyPatrolNode patrolNode;

			patrolNode.mpNode =pNodeContainer->GetNodeFromID(pData->mvPatrolNodes[i].mlNodeId);
			if(patrolNode.mpNode==NULL)
			{
				Error("Could not find patrol node id: %d for '%s'!\n", pData->mvPatrolNodes[i].mlNodeId, msName.c_str());
				continue;
			}

			patrolNode.mfWaitTime = pData->mvPatrolNodes[i].mfWaitTime;
			patrolNode.msAnimation = pData->mvPatrolNodes[i].msAnimation;
			patrolNode.mbLoopAnimation = pData->mvPatrolNodes[i].mbLoopAnimation;

			mvPatrolNodes.push_back(patrolNode);
		}
	}

	///////////////////////
	//Helpers
	pData->mPathfinder.SetupPathfinder(mpPathfinder);
}

//-----------------------------------------------------------------------


