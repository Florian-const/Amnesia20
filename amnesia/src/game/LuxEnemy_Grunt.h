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

#ifndef LUX_ENEMY_GRUNT_H
#define LUX_ENEMY_GRUNT_H

//----------------------------------------------

#include "LuxEnemy.h"

//----------------------------------------------

enum eLuxGruntInvestigationInterest
{
	eLuxGruntInvestigationInterest_Sound, 
	eLuxGruntInvestigationInterest_LightSource,
	eLuxGruntInvestigationInterest_Object,

	eLuxGruntInvestigationInterest_LastEnum
};

//----------------------------------------------

class cLuxEnemy_Grunt_SaveData : public iLuxEnemy_SaveData
{
	kSerializableClassInit(cLuxEnemy_Grunt_SaveData)
public:
	int mlStuckRetryCount;
	int mlHuntWanderRetryCount;
	int mInvestigationInterest;

	float mfSearchMusicTime;
	float mfSearchMusicCooldown;
	bool mbSearchMusicActive;

	cVector3f mvPrevSoundPos;

	cVector2f mvEnabledSoundMinMaxDist;
	bool mbUseEnabledSound;
	bool mbEnabledSoundTriggered;
};

//----------------------------------------------

class cLuxEnemy_Grunt : public iLuxEnemy
{
friend class cLuxEnemyLoader_Grunt;
typedef iLuxEnemy super_class;
public:	
	cLuxEnemy_Grunt(const tString &asName, int alID, cLuxMap *apMap);
	virtual ~cLuxEnemy_Grunt();

	//////////////////////
	//General
	void OnSetupAfterLoad(cWorld *apWorld);
	void OnAfterWorldLoad();
	void UpdateEnemySpecific(float afTimeStep);

	virtual void OnSetActiveEnemySpecific(bool abX);

	//////////////////////
	//Actions
	bool StateEventImplement(int alState, eLuxEnemyStateEvent aEvent, cLuxStateMessage *apMessage);

	//////////////////////
	//Debug
	void OnRenderSolidImplemented(cRendererCallbackFunctions* apFunctions);
	
	//////////////////////
	//Save data stuff
	iLuxEntity_SaveData* CreateSaveData();
	void SaveToSaveData(iLuxEntity_SaveData* apSaveData);
	void LoadFromSaveData(iLuxEntity_SaveData* apSaveData);
	void SetupSaveData(iLuxEntity_SaveData *apSaveData);
	
	void StartEnemyLookAt(const cVector3f& avWhere, float afMaxDistance = -1.0f, float afMaxTime = -1.0f);

	void StopEnemyLookAt();

	void SetEnabledSoundEnabled(bool abX) override { mbUseEnabledSound = abX; }
	void SetEnabledSoundDistMinMax(const cVector2f& avMinMax) override { mvEnabledSoundMinMaxDist = avMinMax; }

private:
	//////////////////////
	// Callbacks
	bool PlayerIsDetected();

	void OnDisableTriggers();

	float GetDamageMul(float afAmount, int alStrength);

	//////////////////////
	// State stuff
	void StartInvestigation(cLuxStateMessage* apMessage, eLuxGruntInvestigationInterest aInterest);
	void MoveToInvestigationInterest();

	virtual void OnChangeStateToPassive() override;

	void PatrolUpdateGoal();
	void PatrolEndOfPath();
	
	bool GetIsStuck(float afThreshold) const;
	bool CheckIfStuck(float afThreshold);
	void HandleEnemyStuck();
	void ResetStuckRetryCount();
	void UpdateStuckState();
	void UpdateStuck(float afTimeStep);

	void Reposition();
	void Investigate();

	// If a door faces the right direction it can forced open w/o breaking it
	void KickOpenDoor(); 
	iPhysicsBody* GetDoorImpulseBody(iPhysicsBody* apBody); // avoids small bodies like handles
	float mfKickDoorOpenImpulse;

	float GetPlayerSoundReactionDelay() const;		
	float GetAlertToHuntDistanceDiv() const;		
	float GetAlertRunTowardsToHuntLimitDiv() const;	
	float GetAlertToInstantHuntDistanceMul() const; 
	float GetAlertPathUpdateInterval() const;
	float GetLongAttackDistanceMul() const;
	float GetNormalAttackDistanceMul() const;
	float GetHuntLostPlayerAdditionalTime() const;
	float GetSearchEnterDelay() const;
	float GetHuntPauseMoveToPlayerDistance() const;
	float GetAmbientSoundTimerRate() const override;

	//////////////
	//Data
	const tString& GetEnabledSound() const override { return msEnabledSound; }
	const cVector2f& GetEnabledSoundMinMaxDist() const override { return mvEnabledSoundMinMaxDist; }

	tString msNoticeSound;
	tString msNoticeSoundLong;
	tString msGiveUpNoticeSound;
	tString msEnabledSound;

	cVector2f mvEnabledSoundMinMaxDist;
	bool mbUseEnabledSound;
	bool mbEnabledSoundTriggered;

	float mfGroggyDamageCount;
	float mfAlertToHuntDistance;
	float mfAlertToInstantHuntDistance;
	float mfHuntPauseMinTime;
	float mfHuntPauseMaxTime;
	float mfIncreaseAlertSpeedDistance;
	float mfIncreasedAlertSpeedMul;
	float mfAlertRunTowardsToHuntLimit;
	float mfAlertRunTowardsCheckDistance;

	float mfIdleExtraTimeMin;
	float mfIdleExtraTimeMax;
	int mlIdleExtraNum;

	float mfAgitationMaxPlayerSoundReactionDelayMul;
	cVector2f mvPlayerSoundReactionDelay;
	float mfAgitationMaxAlertToHuntDistanceDiv;
	float mfAgitationMaxAlertRunTowardsToHuntLimitDiv;
	float mfAgitationMaxAlertToInstantHuntDistanceMul;
	float mfAlertPathUpdateInterval;
	float mfAgitationMaxAlertPathUpdateIntervalDiv;
	float mfAgitationMaxLongAttackDistanceMul;
	float mfAgitationMaxNormalAttackDistanceMul;
	float mfAgitationMaxHuntLostPlayerAdditionalTimeMul;
	float mfHuntLostPlayerAdditionalTime;
	float mfAgitationMaxSearchEnterDelayDiv;
	float mfAgitationMaxHuntPauseMoveToPlayerDistanceDiv;

	float mfAgitationAddTookHit;
	float mfAgitationAddFailedInvestigation;
	float mfAgitationAddSeveralDistractions;
	float mfAgitationAddCantReachPlayer;
	float mfAgitationAddLostPlayerAfterHunt;
	float mfAgitationAddMissedAttack;
	float mfAgitationAddHadToBreakDoor;
	
	float mfSearchBacktrackMaxAgitation;
	float mfSearchNodeWaitMaxAgitation;

	float mfMaxStuckPatrol;
	float mfMaxStuckInvestigate;
	float mfMaxStuckAlert;
	float mfMaxStuckSearch;
	float mfMaxStuckHunt;
	float mfMaxStuckReposition;
	float mfMaxStuckLongAttack;

	float mfLastInteractedPropMaxDistance;

	int mlStuckRetryCount;
	int mlStuckMaxRetryCount;
	int mlHuntWanderRetryCount;
	int mlHuntWanderMaxRetryCount;

	float mfPlayerSanityZeroSearchDistance;
	cVector2f mvWaitRandWaitTime;
	cVector2f mvWaitRandNoNodeWaitTime;
	cVector2f mvSearchEnterDelay;
	cVector2f mvSearchNodeWaitTime;
	float mfHardHuntMusicActivationDistance;
	cVector2f mvHuntWanderNodeDistance;
	float mfHuntPauseMoveToPlayerDistance;

	float mfRepositionBehindNodeRadius;
	float mfRepositionOffset;
	float mfRepositionAroundPlayerNodeRadius;
	float mfRepositionStuckRetryChance;

	float mfAutoRemoveAtPathEndMinPlayerDistance;

	float mfSearchMusicDuration;
	float mfSearchMusicCooldownTime;

	//////////////
	//Variables
	float mfWaitTime;
	float mfAlertRunTowardsCount;
	eLuxGruntInvestigationInterest mInvestigationInterest;
	cVector3f mvPrevSoundPos;
	
	float mfSearchMusicTime;
	float mfSearchMusicCooldown;
	bool mbSearchMusicActive;

	bool mbIncStuckState;
	float mfStuckState;
};

//----------------------------------------------

class cLuxEnemyLoader_Grunt : public iLuxEnemyLoader
{
public:
	cLuxEnemyLoader_Grunt(const tString& asName);
	virtual ~cLuxEnemyLoader_Grunt(){}

	iLuxEnemy *CreateEnemy(const tString& asName, int alID, cLuxMap *apMap);
	void LoadVariables(iLuxEnemy *apEnemy, cXmlElement *apRootElem);
	void LoadInstanceVariables(iLuxEnemy *apEnemy, cResourceVarsObject *apInstanceVars);
};

//----------------------------------------------


#endif // LUX_ENEMY_GRUNT_H
