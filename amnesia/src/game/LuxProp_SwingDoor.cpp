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

#include "LuxProp_SwingDoor.h"

#include "LuxPlayer.h"
#include "LuxPlayerState.h"
#include "LuxHintHandler.h"

#include "LuxMap.h"

 //-----------------------------------------------------------------------

 //////////////////////////////////////////////////////////////////////////
 // JOINT DATA
 //////////////////////////////////////////////////////////////////////////

 //-----------------------------------------------------------------------

cLuxSwingDoorJointData::cLuxSwingDoorJointData()
{
	mpHingeJoint = NULL;
	mpChildBody = NULL;

	mfMaxAngle = 0.0f;
	mbWasClosed = false;
	mbPlayClosedSound = false;

	mfStuckT = 0.0f;
	mfLastCloseAngle = 0.0f;
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// LOADER
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

cLuxPropLoader_SwingDoor::cLuxPropLoader_SwingDoor(const tString& asName) : iLuxPropLoader(asName)
{
	mfDefaultMaxFocusDistance = gpBase->mpGameCfg->GetFloat("Player_Interaction", "SwingDoor_DefaultMaxFocusDist", 0);
}

//-----------------------------------------------------------------------

iLuxProp* cLuxPropLoader_SwingDoor::CreateProp(const tString& asName, int alID, cLuxMap* apMap)
{
	return hplNew(cLuxProp_SwingDoor, (asName, alID, apMap));
}

//-----------------------------------------------------------------------

void cLuxPropLoader_SwingDoor::LoadVariables(iLuxProp* apProp, cXmlElement* apRootElem)
{
	cLuxProp_SwingDoor* pSwingDoor = static_cast<cLuxProp_SwingDoor*>(apProp);

	///////////////////////////
	// General
	pSwingDoor->mSwingDoorData.mfMoveMaxSpeed = GetVarFloat("MoveMaxSpeed", 13.5f);
	pSwingDoor->mSwingDoorData.mfMoveSlowDownFactor = GetVarFloat("MoveSlowDownFactor", 3.0f);
	pSwingDoor->mSwingDoorData.mfMoveSpeedFactor = GetVarFloat("MoveSpeedFactor", 1.0f) * 4;
	pSwingDoor->mSwingDoorData.mfMoveThrowImpulse = GetVarFloat("MoveThrowImpulse", 6.0f);

	pSwingDoor->mbCanInteractWithStaticBody = GetVarBool("CanInteractWithStaticBody", false);

	pSwingDoor->msCloseOnSound = GetVarString("CloseOnSound", "");
	pSwingDoor->msCloseOffSound = GetVarString("CloseOffSound", "");
	pSwingDoor->msLockOnSound = GetVarString("LockOnSound", "");
	pSwingDoor->msLockOffSound = GetVarString("LockOffSound", "");
	pSwingDoor->msInteractLockedSound = GetVarString("InteractLockedSound", "");


	pSwingDoor->mbBreakable = GetVarBool("Breakable", false);

	pSwingDoor->msDamageMesh[0] = GetVarString("DamageMesh1", "");
	pSwingDoor->msDamageMesh[1] = GetVarString("DamageMesh2", "");
	pSwingDoor->msBrokenEntity = GetVarString("BrokenEntity", "");

	pSwingDoor->msDamageSound = GetVarString("DamageSound", "");
	pSwingDoor->msDamagePS = GetVarString("DamagePS", "");

	pSwingDoor->msBreakSound = GetVarString("BreakSound", "");
	pSwingDoor->msBreakPS = GetVarString("BreakPS", "");
	pSwingDoor->mfBreakImpulse = GetVarFloat("BreakImpulse", 0);

	pSwingDoor->mfHealthDamage[0] = GetVarFloat("HealthDamage1", 0);
	pSwingDoor->mfHealthDamage[1] = GetVarFloat("HealthDamage2", 0);
}

//-----------------------------------------------------------------------

void cLuxPropLoader_SwingDoor::LoadInstanceVariables(iLuxProp* apProp, cResourceVarsObject* apInstanceVars)
{
	cLuxProp_SwingDoor* pSwingDoor = static_cast<cLuxProp_SwingDoor*>(apProp);

	pSwingDoor->mbDisableBreakable = apInstanceVars->GetVarBool("DisableBreakable", false);

	pSwingDoor->SetDoorOpenAmount(apInstanceVars->GetVarFloat("OpenAmount", 0));

	pSwingDoor->SetLocked(apInstanceVars->GetVarBool("Locked", false), false);
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// CONSTRUCTORS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

cLuxProp_SwingDoor::cLuxProp_SwingDoor(const tString& asName, int alID, cLuxMap* apMap) : iLuxProp(asName, alID, apMap, eLuxPropType_SwingDoor)
{
	mCloseState = eLuxSwingDoorCloseState_Open;
	mCloseType = eLuxSwingDoorCloseType_Auto;
	mbLocked = false;

	mlBrokenEntityID = -1;

	mbDisableAutoClose = false;

	mlCurrentMeshEntity = 0;
	mbBroken = false;

	for (int i = 0; i < 3; ++i)
		mpDamageMeshEntity[i] = NULL;

	mbHasDamageOrigin = false;

	mfInteractSoundCount = 0;
}

//-----------------------------------------------------------------------

cLuxProp_SwingDoor::~cLuxProp_SwingDoor()
{
	for (int i = 1; i < 3; ++i)
	{
		if (mpDamageMeshEntity[i])
			mpWorld->DestroyMeshEntity(mpDamageMeshEntity[i]);
	}
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// PUBLIC METHODS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

bool cLuxProp_SwingDoor::CanInteract(iPhysicsBody* apBody)
{
	if (apBody->GetMass() == 0 && mbCanInteractWithStaticBody == false && mpMap->BodyIsInDetachableStickyArea(apBody) == false)
	{
		return false;
	}

	return true;
}

//-----------------------------------------------------------------------

bool cLuxProp_SwingDoor::OnInteract(iPhysicsBody* apBody, const cVector3f& avPos)
{
	iPhysicsBody* pCurrentBody = apBody;

	while (pCurrentBody)
	{
		cLuxSwingDoorJointData* pCurrentData = GetJointDataFromBody(pCurrentBody);

		if (pCurrentData == NULL || pCurrentData->mpHingeJoint == NULL) break;

		iPhysicsBody* pParentBody = pCurrentData->mpHingeJoint->GetParentBody();

		if (pParentBody == NULL || pParentBody->GetMass() <= 0.0f) break;

		pCurrentBody = pParentBody;
	}

	apBody = pCurrentBody;

	///////////////////////////////
	//Get special swing door data
	cLuxSwingDoorJointData* pData = GetJointDataFromBody(apBody);
	if (pData == NULL)
	{
		Error("Could not find swing door data for body '%s'\n", apBody->GetName().c_str());
	}

	mpMap->DetachBodyFromStickyArea(apBody);

	if (mbLocked && mfInteractSoundCount <= 0)
	{
		PlaySound("InteractLocked", msInteractLockedSound, true, true);
		mfInteractSoundCount = 0.5f;
	}

	if (mbLocked == false)
	{
		SetClosed(false, true);
	}

	mbDisableAutoClose = false;

	if (mbLocked == false && mbShowHints)
		gpBase->mpHintHandler->Add("EntitySwingDoor", kTranslate("Hints", "EntitySwingDoor"), 0);

	cLuxPlayerStateVars::SetupInteraction(apBody, avPos);
	gpBase->mpPlayer->ChangeState(eLuxPlayerState_InteractSwingDoor);

	return true;
}

//-----------------------------------------------------------------------

void cLuxProp_SwingDoor::OnSetupAfterLoad(cWorld* apWorld)
{
	////////////////////////////////////
	// Set up joints
	int lNum = 0;
	for (size_t i = 0; i < mvJoints.size(); ++i)
	{
		iPhysicsJoint* pJoint = mvJoints[i];
		if (pJoint->GetType() != ePhysicsJointType_Hinge) continue;

		iPhysicsJointHinge* pHingeJoint = static_cast<iPhysicsJointHinge*>(pJoint);
		mvJointData.push_back(cLuxSwingDoorJointData());

		iPhysicsBody* pChildBody = pJoint->GetChildBody();

		///////////////////////
		//Set update properties
		pHingeJoint->SetStickyMinLimit(true);
		pHingeJoint->SetStickyMaxLimit(true);

		///////////////////////
		//Set up data
		mvJointData[lNum].mpHingeJoint = pHingeJoint;
		mvJointData[lNum].mpChildBody = pChildBody;

		mvJointData[lNum].mfMaxAngle = pHingeJoint->GetMaxAngle();

		++lNum;
	}

	////////////////////////////////////
	// Get Dyn body (this only works for single doors!)
	iPhysicsBody* pDynBody = NULL;
	for (size_t i = 0; i < mvBodies.size(); ++i)
	{
		if (mvBodies[i]->GetMass() != 0) {
			pDynBody = mvBodies[i];
			break;
		}
	}

	cMatrixf mtxInvDynBody = pDynBody ? cMath::MatrixInverse(pDynBody->GetLocalMatrix()) : cMatrixf::Identity;

	////////////////////////////////////
	// Set up damage mesh entities
	cMeshManager* pMeshManager = gpBase->mpEngine->GetResources()->GetMeshManager();
	mpDamageMeshEntity[0] = mpMeshEntity;
	for (int i = 0; i < 2; ++i)
	{
		if (msDamageMesh[i] == "") continue;
		//Log("DamageMesh: %d\n", i);

		//////////////////////////
		//Create Mesh Entity
		cMesh* pMesh = pMeshManager->CreateMesh(msDamageMesh[i]);
		if (pMesh == NULL)
		{
			Error("Could not load damage mesh '%s' for '%s'\n", msDamageMesh[i].c_str(), msFileName.c_str());
			continue;
		}

		cMeshEntity* pDamageEntity = apWorld->CreateMeshEntity(msName + "damage" + cString::ToString(i + 1), pMesh);
		pDamageEntity->SetMatrix(mpMeshEntity->GetLocalMatrix());

		for (int sub = 0; sub < pDamageEntity->GetSubMeshEntityNum(); ++sub)
		{
			cSubMeshEntity* pDamSubEnt = pDamageEntity->GetSubMeshEntity(sub);
			int lIdx = mpMeshEntity->GetMesh()->GetSubMeshIndex(pDamSubEnt->GetSubMesh()->GetName());
			//Log(" sub '%s': %d\n", pDamSubEnt->GetName().c_str(), sub);
			if (lIdx < 0)
			{
				//This is not ideal but should be good enough.
				if (pDynBody)
				{
					cMatrixf mtxWorld = cMath::MatrixMul(m_mtxOnLoadTransform, pDamSubEnt->GetLocalMatrix());
					pDamSubEnt->SetMatrix(cMath::MatrixMul(mtxInvDynBody, mtxWorld));

					pDynBody->AddChild(pDamSubEnt);
				}
				continue;
			}
			cSubMeshEntity* pBaseSubEnt = mpMeshEntity->GetSubMeshEntity(lIdx);
			pDamSubEnt->SetMatrix(pBaseSubEnt->GetLocalMatrix());
			if (pBaseSubEnt->GetEntityParent())
			{
				pBaseSubEnt->GetEntityParent()->AddChild(pDamSubEnt);
			}
		}

		pDamageEntity->SetVisible(false);
		pDamageEntity->SetActive(false);
		mpDamageMeshEntity[i + 1] = pDamageEntity;
	}
}

//-----------------------------------------------------------------------

void cLuxProp_SwingDoor::OnResetProperties()
{
	if (mbBroken)
	{
		mbBroken = false;
		if (mlBrokenEntityID >= 0)
		{
			iLuxEntity* pEntity = mpMap->GetEntityByID(mlBrokenEntityID);
			if (pEntity)
			{
				mpMap->DestroyEntity(pEntity);
			}
		}
	}

	SetDoorOpenAmount(0.0f);

	mbDisableAutoClose = false;

	SetCurrentDamageLevel(0);

	//////////////////////////////
	// Enable all bodies and meshes
	for (size_t i = 0; i < mvBodies.size(); ++i)
	{
		iPhysicsBody* pBody = mvBodies[i];
		if (pBody->GetMass() == 0) continue;

		pBody->SetActive(true);

		/////////////////////////////////////////
		// Check what children math mesh entity sub entities
		cEntity3DIterator entIt = pBody->GetChildIterator();
		while (entIt.HasNext())
		{
			iEntity3D* pEntity = entIt.Next();
			for (int j = 0; j < mpMeshEntity->GetSubMeshEntityNum(); ++j)
			{
				cSubMeshEntity* pMeshEnt = mpMeshEntity->GetSubMeshEntity(j);
				if ((iEntity3D*)pMeshEnt == pEntity)
				{
					pMeshEnt->SetActive(true);
					pMeshEnt->SetVisible(true);
				}
			}
		}
	}
}

//-----------------------------------------------------------------------

void cLuxProp_SwingDoor::UpdatePropSpecific(float afTimeStep)
{
	if (mfInteractSoundCount > 0)
		mfInteractSoundCount -= afTimeStep;

	////////////////////////////////
	// Door closed
	if (mCloseState == eLuxSwingDoorCloseState_Closing)
	{
		const float fClosedAngle = 2.0f;

		for (size_t i = 0; i < mvJointData.size(); ++i)
		{
			cLuxSwingDoorJointData* pData = &mvJointData[i];
			iPhysicsJointHinge* pHinge = pData->mpHingeJoint;

			if (!pHinge || !IsMainHingeJoint(pHinge))
				continue;

			float fAngle = pHinge->GetAngle();
			float fAbsAngle = cMath::Abs(fAngle);

			iPhysicsBody* pBody = pHinge->GetChildBody();
			if (!pBody) continue;

			cVector3f vPin = pHinge->GetPinDir();
			cVector3f vAngularVelocity = pHinge->GetAngularVelocity();

			float fHingeSpeed = cMath::Vector3Dot(vAngularVelocity, vPin);
			float fNextAngle = fAngle - fHingeSpeed * afTimeStep;

			bool bStopAtLimit = false;

			if (pHinge->GetMinAngle() != 0.0f ||
				pHinge->GetMaxAngle() != 0.0f)
			{
				bStopAtLimit =
					(fNextAngle < pHinge->GetMinAngle() && fNextAngle < fAngle) ||
					(fNextAngle > pHinge->GetMaxAngle() && fNextAngle > fAngle);
			}

			if (bStopAtLimit)
			{
				pBody->SetAngularVelocity(cVector3f(0.0f));
				pBody->SetLinearVelocity(cVector3f(0.0f));
			}

			if (fAbsAngle <= cMath::ToRad(fClosedAngle))
			{
				if (!pData->mbWasClosed)
				{
					if (pData->mbPlayClosedSound)
						PlaySound("CloseOn", msCloseOnSound, true, true);

					pData->mbPlayClosedSound = false;
					pData->mbWasClosed = true;
				}

				pData->mfStuckT = 0.0f;
				pData->mfLastCloseAngle = fAbsAngle;

				continue;
			}
			else
			{
				if (pData->mbWasClosed)
				{
					pData->mfStuckT = 0.0f;
					pData->mfLastCloseAngle = fAbsAngle;
				}

				pData->mbWasClosed = false;
			}

			if (fAbsAngle < pData->mfLastCloseAngle - cMath::ToRad(0.25f))
			{
				pData->mfLastCloseAngle = fAbsAngle;
				pData->mfStuckT = 0.0f;
			}
			else
			{
				pData->mfStuckT += afTimeStep;
			}

			if (pData->mfStuckT >= 0.5f)
			{
				// Auto-close only snaps near the frame; scripted closes may snap from any angle.
				if (mCloseType == eLuxSwingDoorCloseType_Script ||
					fAbsAngle <= cMath::ToRad(10.0f))
				{
					bool bPlaySound = pData->mbPlayClosedSound;

					SetDoorOpenAmount(0.0f);

					if (bPlaySound)
						PlaySound("CloseOn", msCloseOnSound, true, true);

					pData->mbPlayClosedSound = false;
					pData->mbWasClosed = true;
				}

				pData->mfStuckT = 0.0f;
				continue;
			}

			if (bStopAtLimit)
				continue;

			float fCloseSpeed = cMath::ToRad(360.0f / 2.0f);

			if (fAngle < 0.0f)
				fCloseSpeed *= -1.0f;

			float fTorque = (fCloseSpeed - cMath::Vector3Dot(vAngularVelocity, vPin)) * 100.0f;

			const float fMaxTorque = 1000.0f;

			pBody->AddTorque(vPin * cMath::Clamp(fTorque, -fMaxTorque, fMaxTorque) * pBody->GetMass() / 10.0f);
		}

		////////////////////////////////
		// Check if closing is complete
		bool bAllClosed = true;
		bool bHasMainHinge = false;

		for (size_t i = 0; i < mvJointData.size(); ++i)
		{
			iPhysicsJointHinge* pHinge =
				mvJointData[i].mpHingeJoint;

			if (!IsMainHingeJoint(pHinge))
				continue;

			bHasMainHinge = true;

			if (cMath::Abs(pHinge->GetAngle()) > cMath::ToRad(fClosedAngle))
			{
				bAllClosed = false;
				break;
			}
		}

		if (bHasMainHinge && bAllClosed)
			RestrictHingeMovement();
	}

	////////////////////////////////
	// If the door is close to 0 angle, then close it
	if (mCloseState == eLuxSwingDoorCloseState_Open && !IsInteractedWith() && !mbDisableAutoClose)
	{
		iPhysicsJointHinge* pMainHinge = NULL;
		int lMainHingeCount = 0;

		for (size_t i = 0; i < mvJointData.size(); ++i)
		{
			if (!IsMainHingeJoint(mvJointData[i].mpHingeJoint))
				continue;

			pMainHinge = mvJointData[i].mpHingeJoint;
			++lMainHingeCount;
		}

		if (lMainHingeCount == 1 && pMainHinge)
		{
			const float fAngle = pMainHinge->GetAngle();
			const float fAbsAngle = cMath::Abs(fAngle);

			if (fAbsAngle < cMath::ToRad(10.0f))
			{
				const float fHingeSpeed = cMath::Vector3Dot(pMainHinge->GetAngularVelocity(), pMainHinge->GetPinDir());
				const float fMinSpeed = cMath::ToRad(0.5f);

				const bool bStillOpening = (fAngle > 0.0f && fHingeSpeed < -fMinSpeed) ||
					(fAngle < 0.0f && fHingeSpeed > fMinSpeed) ||
					(fAbsAngle < cMath::ToRad(0.25f) && cMath::Abs(fHingeSpeed) > fMinSpeed);

				if (!bStillOpening)
					SetClosed(true, true, eLuxSwingDoorCloseType_Auto);
			}
		}
	}
}

//-----------------------------------------------------------------------

void cLuxProp_SwingDoor::BeforePropDestruction()
{

}

//-----------------------------------------------------------------------

eLuxFocusCrosshair cLuxProp_SwingDoor::GetFocusCrosshair(iPhysicsBody* apBody, const cVector3f& avPos)
{
	if (CanInteract(apBody))
	{
		if (mCustomFocusCrossHair) return mCustomFocusCrossHair;
		return eLuxFocusCrosshair_Grab;
	}

	return eLuxFocusCrosshair_Default;
}

//-----------------------------------------------------------------------

void cLuxProp_SwingDoor::ImplementedOnSetActive(bool abX)
{
	for (int i = 0; i < 3; ++i)
	{
		if (mpDamageMeshEntity[i])
		{
			bool bActive = abX ? mlCurrentMeshEntity == i : false;

			mpDamageMeshEntity[i]->SetVisible(bActive);
			mpDamageMeshEntity[i]->SetActive(bActive);
		}
	}
}

//-----------------------------------------------------------------------

void cLuxProp_SwingDoor::OnHealthChange()
{
	if (mbBreakable == false || mbDisableBreakable) return;
	if (mbBroken) return;

	tString msSound = "";
	tString msPS = "";

	/////////////////////////////
	// Get Main body
	iPhysicsBody* pMainBody = NULL;
	int lMainBodyIdx = -1;

	iPhysicsJointHinge* pMainHinge = GetMainHingeJoint();
	pMainBody = pMainHinge ? pMainHinge->GetChildBody() : NULL;

	if (pMainBody)
	{
		for (size_t i = 0; i < mvBodies.size(); ++i)
		{
			if (mvBodies[i] == pMainBody)
			{
				lMainBodyIdx = (int)i;
				break;
			}
		}
	}

	////////////////////////
	// Broken
	if (mfHealth <= 0 && mbBroken == false)
	{
		mbBroken = true;

		SetCurrentDamageLevel(0);

		////////////////////////////
		//Disable all bodies + any children
		for (size_t i = 0; i < mvBodies.size(); ++i)
		{
			iPhysicsBody* pBody = mvBodies[i];
			if (pBody->GetMass() == 0) continue;

			pBody->SetActive(false);

			/////////////////////////////////////////
			// Check what children math mesh entity sub entities
			cEntity3DIterator entIt = pBody->GetChildIterator();
			while (entIt.HasNext())
			{
				iEntity3D* pEntity = entIt.Next();
				for (int j = 0; j < mpMeshEntity->GetSubMeshEntityNum(); ++j)
				{
					cSubMeshEntity* pMeshEnt = mpMeshEntity->GetSubMeshEntity(j);
					if ((iEntity3D*)pMeshEnt == pEntity)
					{
						pMeshEnt->SetActive(false);
						pMeshEnt->SetVisible(false);
					}
				}
			}
		}

		////////////////////////////
		//Create broken entity
		if (pMainBody && lMainBodyIdx >= 0 && msBrokenEntity != "")
		{
			cEntityBodyExtraData* pBodyData = &mvBodyExtraData[lMainBodyIdx];

			cMatrixf mtxInvLocalBody = cMath::MatrixInverse(pBodyData->m_mtxLocalTransform);
			cMatrixf mtxEntity = cMath::MatrixMul(pMainBody->GetLocalMatrix(), mtxInvLocalBody);

			mpMap->ResetLatestEntity();
			mpMap->CreateEntity(msName + "_broken", msBrokenEntity, mtxEntity, mvOnLoadScale);

			////////////////////////
			//Add impulse and velocity
			iLuxEntity* pEntity = mpMap->GetLatestEntity();
			if (pEntity && pEntity->GetEntityType() == eLuxEntityType_Prop)
			{
				mlBrokenEntityID = pEntity->GetID();

				iLuxProp* pProp = static_cast<iLuxProp*>(pEntity);

				for (int i = 0; i < pProp->GetBodyNum(); ++i)
				{
					iPhysicsBody* pNewBody = pProp->GetBody(i);
					cVector3f vNewBodyCenter = cMath::MatrixMul(pNewBody->GetLocalMatrix(), pNewBody->GetMassCentre());

					cVector3f vImpulseDir;

					if (mbHasDamageOrigin)
					{
						vImpulseDir = vNewBodyCenter - mvDamageOrigin;

						vImpulseDir.y = 0;

						if (vImpulseDir.SqrLength() < kEpsilonf)
							vImpulseDir = vNewBodyCenter - mtxEntity.GetTranslation();
					}
					else
					{
						vImpulseDir = vNewBodyCenter - mtxEntity.GetTranslation();
					}

					vImpulseDir = cMath::Vector3Normalize(vImpulseDir);

					pNewBody->AddImpulse(vImpulseDir * mfBreakImpulse + pMainBody->GetLinearVelocity());
				}
			}
		}

		msSound = msBreakSound;
		msPS = msBreakPS;

		///////////////////////
		// Callback
		RunCallbackFunc("Break");
	}
	////////////////////////
	// Damage 2
	else if (mfHealth < mfHealthDamage[1] && mlCurrentMeshEntity <= 1)
	{
		SetCurrentDamageLevel(2);

		msSound = msDamageSound;
		msPS = msDamagePS;
	}
	////////////////////////
	// Damage 1
	else if (mfHealth < mfHealthDamage[0] && mlCurrentMeshEntity == 0)
	{
		SetCurrentDamageLevel(1);

		msSound = msDamageSound;
		msPS = msDamagePS;
	}

	/////////////////////////////
	// Effects
	if (pMainBody)
	{
		///////////////////////
		// Create Sound
		if (msSound != "")
		{
			cSoundEntity* pSound = mpWorld->CreateSoundEntity(msName + "_BreakSound", msSound, true);
			if (pSound) pSound->SetPosition(pMainBody->GetLocalPosition());
		}

		///////////////////////
		// Create Particle System
		if (msPS != "")
		{
			cParticleSystem* pPS = mpWorld->CreateParticleSystem(msName + "_BreakPS", msPS, 1);
			if (pPS) pPS->SetMatrix(pMainBody->GetLocalMatrix());
		}
	}
}

//-----------------------------------------------------------------------

void cLuxProp_SwingDoor::OnDamage(float afAmount, int alStrength)
{

}

//-----------------------------------------------------------------------

void cLuxProp_SwingDoor::SetClosed(bool abClosed, bool abEffects, eLuxSwingDoorCloseType aCloseType)
{
	if (abClosed)
	{
		if (mCloseState == eLuxSwingDoorCloseState_Closing)
		{
			if (aCloseType == eLuxSwingDoorCloseType_Script)
			{
				mCloseType = eLuxSwingDoorCloseType_Script;
			}

			return;
		}

		if (mCloseState == eLuxSwingDoorCloseState_Closed)
			return;

		mCloseState = eLuxSwingDoorCloseState_Closing;
		mCloseType = aCloseType;
	}
	else
	{
		if (mCloseState == eLuxSwingDoorCloseState_Open)
		{
			mCloseType = eLuxSwingDoorCloseType_Auto;
			mbDisableAutoClose = true;
			return;
		}

		mCloseState = eLuxSwingDoorCloseState_Open;
		mCloseType = eLuxSwingDoorCloseType_Auto;
		mbDisableAutoClose = true;
	}

	for (size_t i = 0; i < mvJointData.size(); ++i)
	{
		cLuxSwingDoorJointData* pData = &mvJointData[i];
		iPhysicsJointHinge* pHingeJoint = pData->mpHingeJoint;

		if (!pHingeJoint) continue;

		const bool bMainHinge = IsMainHingeJoint(pHingeJoint);

		// Opening releases every hinge; Closing retains the existing main-hinge behavior.
		if (!abClosed || bMainHinge)
		{
			pHingeJoint->SetMaxAngle(pData->mfMaxAngle);
			pHingeJoint->SetStickyMinLimit(!abClosed);
			pHingeJoint->SetStickyMaxLimit(!abClosed);
		}

		if (!bMainHinge) continue;

		if (abClosed)
		{
			pData->mbPlayClosedSound = abEffects;
			pData->mfStuckT = 0.0f;
			pData->mfLastCloseAngle = cMath::Abs(pHingeJoint->GetAngle());
		}
		else
		{
			pData->mbPlayClosedSound = false;
			pData->mbWasClosed = false;
			pData->mfStuckT = 0.0f;
		}
	}

	if (abEffects && !abClosed)
		PlaySound("CloseOff", msCloseOffSound, true, true);
}


//-----------------------------------------------------------------------

void cLuxProp_SwingDoor::GiveDamage(float afAmount, int alStrength, const cVector3f& avOrigin)
{
	mvDamageOrigin = avOrigin;
	mbHasDamageOrigin = true;

	iLuxProp::GiveDamage(afAmount, alStrength);

	mbHasDamageOrigin = false;
}

//-----------------------------------------------------------------------

void cLuxProp_SwingDoor::SetDoorOpenAmount(float afOpenAmount)
{
	afOpenAmount = cMath::Clamp(afOpenAmount, 0.0f, 1.0f);

	if (afOpenAmount > 0.0f)
	{
		SetClosed(false, false);
		mbDisableAutoClose = true;
	}

	for (size_t lMainIdx = 0; lMainIdx < mvJointData.size(); ++lMainIdx)
	{
		iPhysicsJointHinge* pMainHinge = mvJointData[lMainIdx].mpHingeJoint;

		if (!IsMainHingeJoint(pMainHinge)) continue;

		cLuxSwingDoorJointData* pMainData = &mvJointData[lMainIdx];

		iPhysicsBody* pMainBody = pMainHinge->GetChildBody();

		if (!pMainBody) continue;

		float fCurrentAngle = pMainHinge->GetAngle();
		float fWantedAngle = pMainData->mfMaxAngle * afOpenAmount;
		float fRotationAngle = fCurrentAngle - fWantedAngle;

		cQuaternion qRotation;
		qRotation.FromAngleAxis(fRotationAngle, pMainHinge->GetPinDir());

		cMatrixf mtxRotation = cMath::MatrixQuaternion(qRotation);
		cVector3f vPivot = pMainHinge->GetPivotPoint();

		for (size_t i = 0; i < mvJointData.size(); ++i)
		{
			iPhysicsBody* pChildBody = mvJointData[i].mpChildBody;

			if (!pChildBody) continue;

			bool bBelongsToDoor = false;
			iPhysicsBody* pCurrentBody = pChildBody;

			while (pCurrentBody)
			{
				if (pCurrentBody == pMainBody)
				{
					bBelongsToDoor = true;
					break;
				}

				cLuxSwingDoorJointData* pData = GetJointDataFromBody(pCurrentBody);

				if (!pData || !pData->mpHingeJoint) break;

				pCurrentBody = pData->mpHingeJoint->GetParentBody();
			}

			if (!bBelongsToDoor) continue;

			cMatrixf mtxBody = pChildBody->GetLocalMatrix();

			cVector3f vBodyPos = pChildBody->GetLocalPosition();

			cVector3f vPivotOffset = vPivot - vBodyPos;

			mtxBody.SetTranslation(vPivotOffset * -1);
			mtxBody = cMath::MatrixMul(mtxRotation, mtxBody);

			mtxBody.SetTranslation(mtxBody.GetTranslation() + vPivotOffset + vBodyPos);
			pChildBody->SetMatrix(mtxBody);

			pChildBody->SetLinearVelocity(cVector3f(0.0f));
			pChildBody->SetAngularVelocity(cVector3f(0.0f));
		}
	}

	if (afOpenAmount <= 0.0f)
	{
		int lMainHingeCount = 0;

		for (size_t i = 0; i < mvJointData.size(); ++i)
		{
			if (IsMainHingeJoint(mvJointData[i].mpHingeJoint))
				++lMainHingeCount;
		}

		if (lMainHingeCount == 1)
		{
			SetClosed(true, false);
			RestrictHingeMovement();
		}
	}
}

//-----------------------------------------------------------------------

int cLuxProp_SwingDoor::GetDoorState()
{
	iPhysicsJointHinge* pHingeJoint = GetMainHingeJoint();
	if (!pHingeJoint) return 0;

	cLuxSwingDoorJointData* pData = GetJointDataFromJoint(pHingeJoint);
	if (!pData) return 0;

	float fAbsAngle = cMath::Abs(pHingeJoint->GetAngle());

	float fClosedAngle = cMath::ToRad(5);
	float fOpenAngle = cMath::Abs(pData->mfMaxAngle) * 0.70f;

	if (fAbsAngle < fClosedAngle) return -1;
	if (fAbsAngle > fOpenAngle) return 1;

	return 0;
}

//-----------------------------------------------------------------------

cVector3f cLuxProp_SwingDoor::GetDoorOpenDirection()
{
	iPhysicsJointHinge* pMainHingeJoint = GetMainHingeJoint();
	if (!pMainHingeJoint) return cVector3f(0.0f);

	cLuxSwingDoorJointData* pData = GetJointDataFromJoint(pMainHingeJoint);
	if (!pData) return cVector3f(0.0f);

	cVector3f vPivot = pMainHingeJoint->GetPivotPoint();
	cVector3f vAxis = pMainHingeJoint->GetPinDir();

	cBoundingVolume* pBv = mpMeshEntity->GetBoundingVolume();
	cVector3f vClosedPos = pBv->GetWorldCenter();

	cQuaternion q;
	q.FromAngleAxis(-pData->mfMaxAngle, vAxis);
	cMatrixf rotM = cMath::MatrixQuaternion(q);

	cVector3f vRel = vClosedPos - vPivot;
	cVector3f vOpenPos = vPivot + cMath::MatrixMul(rotM, vRel);

	cVector3f vDir = vOpenPos - vClosedPos;
	vDir.Normalize();

	return vDir;
}

//-----------------------------------------------------------------------

void cLuxProp_SwingDoor::SetLocked(bool abLocked, bool abEffects)
{
	if (mbLocked == abLocked)
	{
		if (abLocked && mCloseState == eLuxSwingDoorCloseState_Open)
			SetClosed(true, false);

		return;
	}

	mbLocked = abLocked;

	if (mbLocked)
		SetClosed(true, false);

	if (abEffects)
	{
		if (mbLocked)	PlaySound("LockedOn", msLockOnSound, true, true);
		else			PlaySound("LockedOff", msLockOffSound, true, true);
	}
}

//-----------------------------------------------------------------------

void cLuxProp_SwingDoor::SetCurrentDamageLevel(int alX)
{
	if (mlCurrentMeshEntity == alX) return;

	mlCurrentMeshEntity = alX;

	for (int i = 0; i < 3; ++i)
	{
		if (mpDamageMeshEntity[i])
		{
			bool bActive = mlCurrentMeshEntity == i;

			mpDamageMeshEntity[i]->SetVisible(bActive);
			mpDamageMeshEntity[i]->SetActive(bActive);
		}
	}
}

//-----------------------------------------------------------------------

cMeshEntity* cLuxProp_SwingDoor::GetEffectMeshEntity()
{
	if (mlCurrentMeshEntity < 0) return NULL;

	return mpDamageMeshEntity[mlCurrentMeshEntity];
}

//-----------------------------------------------------------------------

iPhysicsJointHinge* cLuxProp_SwingDoor::GetMainHingeJoint()
{
	for (size_t i = 0; i < mvJointData.size(); ++i)
	{
		iPhysicsJointHinge* pHinge = mvJointData[i].mpHingeJoint;
		if (IsMainHingeJoint(pHinge)) return pHinge;
	}

	return NULL;
}

bool cLuxProp_SwingDoor::IsMainHingeJoint(iPhysicsJointHinge* apHinge)
{
	if (!apHinge) return false;

	iPhysicsBody* pChild = apHinge->GetChildBody();
	iPhysicsBody* pParent = apHinge->GetParentBody();

	return pChild && pChild->GetMass() > 0.0f && (pParent == NULL || pParent->GetMass() == 0.0f);
}

//-----------------------------------------------------------------------

void cLuxProp_SwingDoor::OnConnectionStateChange(iLuxEntity* apEntity, int alState)
{
	if (alState > 0)		SetLocked(true, true);
	else				SetLocked(false, true);
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// PRIVATE METHODS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

float cLuxProp_SwingDoor::GetOpenAmount()
{
	iPhysicsJointHinge* pMainHinge = GetMainHingeJoint();
	if (!pMainHinge) return 0.0f;

	cLuxSwingDoorJointData* pData = GetJointDataFromJoint(pMainHinge);
	if (!pData) return 0.0f;

	float fMaxAngle = cMath::Abs(pData->mfMaxAngle);
	if (fMaxAngle <= kEpsilonf) return 0.0f;

	float fOpenAmount = cMath::Abs(pMainHinge->GetAngle()) / fMaxAngle;

	return cMath::Clamp(fOpenAmount, 0.0f, 1.0f);
}

//-----------------------------------------------------------------------

cLuxSwingDoorJointData* cLuxProp_SwingDoor::GetJointDataFromBody(iPhysicsBody* apBody)
{
	for (size_t i = 0; i < mvJointData.size(); ++i)
	{
		if (mvJointData[i].mpChildBody == apBody) return &mvJointData[i];
	}
	return NULL;
}

//-----------------------------------------------------------------------

cLuxSwingDoorJointData* cLuxProp_SwingDoor::GetJointDataFromJoint(iPhysicsJoint* apJoint)
{
	for (size_t i = 0; i < mvJointData.size(); ++i)
	{
		if (mvJointData[i].mpHingeJoint == apJoint) return &mvJointData[i];
	}
	return NULL;
}

//-----------------------------------------------------------------------

void cLuxProp_SwingDoor::RestrictHingeMovement()
{
	mCloseState = eLuxSwingDoorCloseState_Closed;
	mCloseType  = eLuxSwingDoorCloseType_Auto;

	for (size_t i = 0; i < mvJointData.size(); ++i)
	{
		iPhysicsJointHinge* pHingeJoint = mvJointData[i].mpHingeJoint;
		if (!pHingeJoint) continue;

		pHingeJoint->SetMaxAngle(cMath::ToRad(2.0f));
		pHingeJoint->SetStickyMinLimit(false);
		pHingeJoint->SetStickyMaxLimit(false);
	}
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// SAVE DATA STUFF
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

kBeginSerialize(cLuxProp_SwingDoor_SaveData, iLuxProp_SaveData)

kSerializeVar(mbLocked, eSerializeType_Bool)
kSerializeVar(mbBroken, eSerializeType_Bool)
kSerializeVar(mlCloseState, eSerializeType_Int32)
kSerializeVar(mlCloseType, eSerializeType_Int32)
kSerializeVar(mlBrokenEntityID, eSerializeType_Int32)
kSerializeVar(mlCurrentMeshEntity, eSerializeType_Int32)
kSerializeVar(mbDisableBreakable, eSerializeType_Bool)
kSerializeVar(mbDisableAutoClose, eSerializeType_Bool)

kSerializeVar(mDamageMesh1, eSerializeType_Class)
kSerializeVar(mDamageMesh2, eSerializeType_Class)

kEndSerialize()

//-----------------------------------------------------------------------

iLuxEntity_SaveData* cLuxProp_SwingDoor::CreateSaveData()
{
	return hplNew(cLuxProp_SwingDoor_SaveData, ());
}

//-----------------------------------------------------------------------

void cLuxProp_SwingDoor::SaveToSaveData(iLuxEntity_SaveData* apSaveData)
{
	//////////////////
	//Init
	super_class::SaveToSaveData(apSaveData);
	cLuxProp_SwingDoor_SaveData* pData = static_cast<cLuxProp_SwingDoor_SaveData*>(apSaveData);

	//////////////////
	//Set variables
	kCopyToVar(pData, mbLocked);
	kCopyToVar(pData, mbBroken);
	pData->mlCloseState = static_cast<int>(mCloseState);
	pData->mlCloseType = static_cast<int>(mCloseType);
	kCopyToVar(pData, mlBrokenEntityID);
	kCopyToVar(pData, mlCurrentMeshEntity);
	kCopyToVar(pData, mbDisableBreakable);
	kCopyToVar(pData, mbDisableAutoClose);

	if (mpDamageMeshEntity[1])
		pData->mDamageMesh1.FromMeshEntity(mpDamageMeshEntity[1]);
	if (mpDamageMeshEntity[2])
		pData->mDamageMesh2.FromMeshEntity(mpDamageMeshEntity[2]);
}

//-----------------------------------------------------------------------

void cLuxProp_SwingDoor::LoadFromSaveData(iLuxEntity_SaveData* apSaveData)
{
	//////////////////
	//Init
	super_class::LoadFromSaveData(apSaveData);
	cLuxProp_SwingDoor_SaveData* pData = static_cast<cLuxProp_SwingDoor_SaveData*>(apSaveData);

	//////////////////
	//Set variables
	eLuxSwingDoorCloseState savedState = eLuxSwingDoorCloseState_Open;

	if (pData->mlCloseState == eLuxSwingDoorCloseState_Closing)
	{
		savedState = eLuxSwingDoorCloseState_Closing;
	}
	else if (pData->mlCloseState == eLuxSwingDoorCloseState_Closed)
	{
		savedState = eLuxSwingDoorCloseState_Closed;
	}

	eLuxSwingDoorCloseType savedType = eLuxSwingDoorCloseType_Auto;

	if (pData->mlCloseType == eLuxSwingDoorCloseType_Script)
	{
		savedType = eLuxSwingDoorCloseType_Script;
	}

	// Clear any instance-initialized Closed limits before restoring a saved state.
	SetClosed(false, false);
	if (savedState != eLuxSwingDoorCloseState_Open)
		SetClosed(true, false, savedType);

	if (savedState == eLuxSwingDoorCloseState_Closed)
		RestrictHingeMovement();

	kCopyFromVar(pData, mbLocked);
	kCopyFromVar(pData, mbBroken);
	kCopyFromVar(pData, mlBrokenEntityID);
	kCopyFromVar(pData, mlCurrentMeshEntity);
	kCopyFromVar(pData, mbDisableBreakable);
	kCopyFromVar(pData, mbDisableAutoClose);

	if (mpDamageMeshEntity[1])
		pData->mDamageMesh1.ToMeshEntity(mpDamageMeshEntity[1]);
	if (mpDamageMeshEntity[2])
		pData->mDamageMesh2.ToMeshEntity(mpDamageMeshEntity[2]);
}

//-----------------------------------------------------------------------

void cLuxProp_SwingDoor::SetupSaveData(iLuxEntity_SaveData* apSaveData)
{
	super_class::SetupSaveData(apSaveData);
}

//-----------------------------------------------------------------------
