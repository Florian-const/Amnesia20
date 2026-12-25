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

#include "LuxMapHelper.h"

#include "LuxMapHandler.h"
#include "LuxMap.h"
#include "LuxEnemy.h"
#include "LuxProp.h"

#include "LuxPlayer.h"
#include "LuxPlayerHelpers.h"

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// LINE OF SIGHT CALLBACK
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

void cLuxLineOfSightCallback::Reset()
{
	mbIntersected = false;
}

//-----------------------------------------------------------------------

bool cLuxLineOfSightCallback::BeforeIntersect(iPhysicsBody *apBody)
{
	if(apBody->IsCharacter() || apBody->GetCollide()==false || (mbCheckShadow && apBody->GetBlocksLight()==false) )
	{
		return false;
	}

	iLuxEntity* pEntity = (iLuxEntity*)apBody->GetUserData();
	if(pEntity && pEntity->GetMeshEntity())
	{
		cMeshEntity *pMeshEntity = pEntity->GetMeshEntity();
		if(pMeshEntity)
		{
			bool bFoundSolid = false;
			for(int i=0; i< pMeshEntity->GetSubMeshEntityNum(); ++i)
			{
				cSubMeshEntity *pSubMeshEnt = pMeshEntity->GetSubMeshEntity(i);
				if(pSubMeshEnt->GetEntityParent() != (iEntity3D*)apBody)
				{ 
					continue;
				}

				cMaterial *pMaterial = pSubMeshEnt->GetMaterial(); 
				if(	pMaterial && pMaterial->GetType()->IsTranslucent()==false &&
					(mbCheckShadow==false || pSubMeshEnt->GetRenderFlagBit(eRenderableFlag_ShadowCaster)) )
				{
					bFoundSolid = true;
					break;
				}
			}
			if(bFoundSolid==false)
			{
				//if(bDebug)Log("Out on non solid!\n");
				return false;
			}
		}
		else
		{
			return false;
		}
	}

	return true;
}

//-----------------------------------------------------------------------

bool cLuxLineOfSightCallback::OnIntersect(iPhysicsBody *pBody, cPhysicsRayParams *apParams)
{
	mbIntersected = true;
	return false;
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// CLOSEST ENTITY CALLBACK
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

void cLuxClosestEntityCallback::Reset()
{
	mfClosestDist = 9999999.0f;
	mpClosestBody = NULL;
	mlCheckCount =0;
}

//-----------------------------------------------------------------------

bool cLuxClosestEntityCallback::BeforeIntersect(iPhysicsBody *apBody)
{
	//LogUpdate("Testing: %s\n", apBody->GetName().c_str());

	mlCheckCount++;

	iLuxEntity* pEntity = (iLuxEntity*)apBody->GetUserData();
	if(pEntity)
	{
		if(pEntity->IsActive()==false) return false;
		if(apBody->GetCollide()==false && pEntity->CanInteract(apBody)==false) return false;
	}
	else
	{
		if(apBody->IsCharacter()) return false; 
		if(apBody->GetCollide()==false) return false;
	}
	
	return true;
}

//-----------------------------------------------------------------------

bool cLuxClosestEntityCallback::OnIntersect(iPhysicsBody *apBody,cPhysicsRayParams *apParams)
{
	if(apParams->mfDist < mfClosestDist)
	{
		mfClosestDist = apParams->mfDist;
        mpClosestBody = apBody;
	}

	return true;
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// CLOSEST CHAR COLLIDER CALLBACK
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

void cLuxClosestCharColliderCallback::Reset()
{
	mfClosestDist = 9999999.0f;
	mpClosestBody = NULL;
	mlCheckCount =0;
	mvClosestNormal =0;
}

//-----------------------------------------------------------------------

bool cLuxClosestCharColliderCallback::BeforeIntersect(iPhysicsBody *apBody)
{
	return apBody->GetCollideCharacter() && apBody->IsCharacter()==false;
}

//-----------------------------------------------------------------------

bool cLuxClosestCharColliderCallback::OnIntersect(iPhysicsBody *apBody,cPhysicsRayParams *apParams)
{
	if(apParams->mfDist < mfClosestDist)
	{
		mfClosestDist = apParams->mfDist;
		mvClosestNormal = apParams->mvNormal;
		mpClosestBody = apBody;
	}

	return true;
}


//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// ATTACK RAY CALLBACK
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

void cLuxAttackRayCallback::Setup(iPhysicsBody *apSkipBody)
{
	mpSkipBody = apSkipBody;
	mbIntersection = false;
}

//-----------------------------------------------------------------------

bool cLuxAttackRayCallback::BeforeIntersect(iPhysicsBody *apBody)
{
	if(apBody->IsCharacter() || apBody->GetCollide()==false || mpSkipBody == apBody)
	{
		return false;
	}
	return true;
}

bool cLuxAttackRayCallback::OnIntersect(iPhysicsBody *apBody,cPhysicsRayParams *apParams)
{
	mbIntersection = true;

	return false;
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// CONSTRUCTORS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

cLuxMapHelper::cLuxMapHelper() : iLuxUpdateable("LuxMapHelper")
{
	
}

//-----------------------------------------------------------------------

cLuxMapHelper::~cLuxMapHelper()
{
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// PUBLIC METHODS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

void cLuxMapHelper::OnStart()
{
	
}

//-----------------------------------------------------------------------

void cLuxMapHelper::Update(float afTimeStep)
{
}

//-----------------------------------------------------------------------

void cLuxMapHelper::Reset()
{

}

//-----------------------------------------------------------------------

bool cLuxMapHelper::ShapeDamage(iCollideShape *apShape, const cMatrixf& a_mtxTransform, const cVector3f &avOrigin,
								float afMinDamage, float afMaxDamage, float afForce, float afMaxImpulse,
								int alStrength, float afHitSpeed, eLuxDamageType aDamageType,eLuxWeaponHitType aWeaponHitType,
								bool abCheckEnemies, bool abCheckPlayer, bool abCheckProps, bool abLethalForPlayer,
								bool *apHitPlayer)
{
	cLuxMap *pCurrentMap = gpBase->mpMapHandler->GetCurrentMap();
	if(pCurrentMap==NULL) return  false;	


	if(apHitPlayer) *apHitPlayer = false;

	///////////////////////////////
	//Set up
	cWorld *pWorld = pCurrentMap->GetWorld();
	iPhysicsWorld *pPhysicsWorld = pCurrentMap->GetPhysicsWorld();

	cBoundingVolume shapeBV =  apShape->GetBoundingVolume();
	shapeBV.SetTransform(cMath::MatrixMul(a_mtxTransform, shapeBV.GetTransform()));
	
	std::vector<iPhysicsBody*> vBodies;
	pPhysicsWorld->GetBodiesInBV(&shapeBV, &vBodies);
	if(vBodies.empty()) return false;

    cCollideData collideData;
	collideData.SetMaxSize(4);

	tVector3fList lstHitPositions;

	bool bHit=false;

	///////////////////////////////
	//Iterate
	for(size_t i=0; i<vBodies.size(); ++i)
	{
		iPhysicsBody *pBody = vBodies[i];

		if(pBody->IsActive()==false) continue;
		if(pBody->GetCollide()==false) continue;

		///////////////////////
		//Check if valid
		if(pBody->GetUserData() && abCheckProps==false) continue;
		if(pBody->IsCharacter())
		{
			if(pBody == gpBase->mpPlayer->GetCharacterBody()->GetCurrentBody())
			{
				if(abCheckPlayer == false) continue;
			}
			else
			{
				if(abCheckEnemies == false) continue;
			}
		}

		///////////////////////
		//Check collision
		if(cMath::CheckBVIntersection(shapeBV, *pBody->GetBoundingVolume())==false)
		{			
			continue;
		}
		
		bool bCollide = pPhysicsWorld->CheckShapeCollision(apShape, a_mtxTransform, pBody->GetShape(), pBody->GetLocalMatrix(),
															collideData,4, false);
		if(bCollide==false) continue;

		///////////////////////
		//Check ray cast
		mAttackRayCallback.Setup(pBody);

		pPhysicsWorld->CastRay(&mAttackRayCallback, avOrigin, pBody->GetWorldPosition(), false, false, false, true);
		if(mAttackRayCallback.mbIntersection) continue;
		
		//////////////////////
		//Set up entities
		bHit = true;
		iLuxEntity *pEntity = NULL;
		
		if(pBody->IsCharacter())
			pEntity = (iLuxEntity*)pBody->GetCharacterBody()->GetUserData();
		else
			pEntity = (iLuxEntity*)pBody->GetUserData();

		///////////////////////
		//1) Calculate the hit position
		//2) Calculate normal data
		cVector3f vHitPos =0;
		cVector3f vHitNormal = 0;
		for(int i=0; i < collideData.mlNumOfPoints; ++i)
		{
			vHitPos += collideData.mvContactPoints[i].mvPoint;
			vHitNormal += collideData.mvContactPoints[i].mvNormal;
		}
		vHitPos = vHitPos / (float)collideData.mlNumOfPoints;
		lstHitPositions.push_back(vHitPos);

		if (vHitNormal.SqrLength() > kEpsilonf) vHitNormal.Normalize();
		cMatrixf mtxHit = cMath::MatrixFromNormal(vHitNormal);

        ///////////////////////
		//Add Force
		if(pBody->GetMass() > 0 || pBody->IsCharacter())
		{
			cVector3f vDir = cMath::Vector3Normalize(vHitPos - avOrigin);
			
			if(pBody->IsCharacter())
			{
				pBody->GetCharacterBody()->AddForceVelocity(vDir * afForce * 0.1f);
			}
			else
			{
				float fImpulse = cMath::Min(afForce / pBody->GetMass(), afMaxImpulse);
				pBody->AddImpulseAtPosition(vDir * fImpulse, vHitPos);
			}
		}
		
		///////////////////////
		//Add sound and effect
		
		////////////////////////
		// Enemy
		if(pEntity && pEntity->GetEntityType() == eLuxEntityType_Enemy)
		{
			iLuxEnemy *pEnemy = static_cast<iLuxEnemy*>(pEntity);
			
			//Sound
            if(pEnemy->GetHitSound(aWeaponHitType) != "")
			{
				cSoundEntity *pSound = pWorld->CreateSoundEntity("HitSound",pEnemy->GetHitSound(aWeaponHitType), true);
				if(pSound)pSound->SetPosition(vHitPos);
			}

			//Particle System
			if(pEnemy->GetHitPS(aWeaponHitType) != "")
			{
				cParticleSystem *pPS = pWorld->CreateParticleSystem("HitPS", pEnemy->GetHitPS(aWeaponHitType),1);
				if (pPS) {
					pPS->SetPosition(vHitPos);
					pPS->SetMatrix(mtxHit);
				}
			}

		}
		////////////////////////
		// Normal body
		else
		{
			cSurfaceData *pSurface = pBody->GetMaterial()->GetSurfaceData();
			if(pSurface)
			{
				cSurfaceImpactData *pImpact= pSurface->GetHitDataFromSpeed(afHitSpeed);
				if(pImpact)
				{
					//Sound
					if(pImpact->GetSoundName()!="") 
					{
						cSoundEntity *pSound = pWorld->CreateSoundEntity("HitSound",pImpact->GetSoundName(), true);
						if(pSound)pSound->SetPosition(vHitPos);
					}
					//Particle system
					if(pImpact->GetPSName()!="") 
					{
						cParticleSystem *pPS = pWorld->CreateParticleSystem("HitPS", pImpact->GetPSName(),1);
						if (pPS) {
							pPS->SetPosition(vHitPos);
							pPS->SetMatrix(mtxHit);
						}
					}
				}
			}
		}
		
		///////////////////////
		//Add Damage
		float fDamage = cMath::RandRectf(afMinDamage, afMaxDamage);
		if(pEntity)
		{
			pEntity->GiveDamage(fDamage,alStrength,avOrigin);
		}
		else if(pBody == gpBase->mpPlayer->GetCharacterBody()->GetCurrentBody())
		{
			gpBase->mpPlayer->GiveDamage(fDamage,alStrength, aDamageType, true, abLethalForPlayer);
			if(apHitPlayer) *apHitPlayer = true;
		}

		

	}

	///////////////////////
	//Get Closes Position

	return bHit;
}

//-----------------------------------------------------------------------

bool cLuxMapHelper::CheckLineOfSight(const cVector3f& avStart, const cVector3f& avEnd, bool abCheckShadows)
{
	////////////////////////////
	//Check so there really is a world
	cLuxMap *pCurrentMap = gpBase->mpMapHandler->GetCurrentMap();
	if(pCurrentMap==NULL) return false;

	iPhysicsWorld *pPhysicsWorld = pCurrentMap->GetPhysicsWorld();

	mLineOfSightCallback.Reset();
	mLineOfSightCallback.SetCheckShadow(abCheckShadows);
	pPhysicsWorld->CastRay(	&mLineOfSightCallback, avStart,avEnd,false,false,false,true);

	return mLineOfSightCallback.GetIntersected()==false;
}
//-----------------------------------------------------------------------

bool cLuxMapHelper::GetClosestEntity(const cVector3f& avStart, const cVector3f& avDir, float afRayLength,
	float* afDistance, iPhysicsBody** apBody, iLuxEntity** apEntity)
{
	cLuxMap* pCurrentMap = gpBase->mpMapHandler->GetCurrentMap();
	if (pCurrentMap == NULL) return false;

	iPhysicsWorld* pPhysicsWorld = pCurrentMap->GetPhysicsWorld();

	mClosestEntityCallback.Reset();
	cVector3f vEnd = avStart + avDir * afRayLength;
	pPhysicsWorld->CastRay(&mClosestEntityCallback, avStart, vEnd, true, false, false, true);

	//LogUpdate(" - Bodies checked: %d, Length: %f\n", mClosestEntityCallback.mlCheckCount, (vEnd - avStart).Length());

	iPhysicsBody* pBodyFound = mClosestEntityCallback.mpClosestBody;
	if (afDistance)	*afDistance = mClosestEntityCallback.mfClosestDist;
	if (apBody)		*apBody = pBodyFound;
	if (apEntity)	*apEntity = pBodyFound ? (iLuxEntity*)pBodyFound->GetUserData() : NULL;

	return *apEntity != NULL;
}

//-----------------------------------------------------------------------

void cLuxMapHelper::GetEntitiesInBV(cBoundingVolume* apBV, std::vector<iLuxEntity*>* apEntities)
{
	cLuxMap* pCurrentMap = gpBase->mpMapHandler->GetCurrentMap();
	if (pCurrentMap == NULL) return;

	apEntities->clear();

	iPhysicsWorld* pPhysicsWorld = pCurrentMap->GetPhysicsWorld();

	std::vector<iPhysicsBody*> vBodies;
	pPhysicsWorld->GetBodiesInBV(apBV, &vBodies);

	for (size_t i = 0; i < vBodies.size(); ++i)
	{
		iPhysicsBody* pBody = vBodies[i];
		if (pBody == NULL)
			continue;

		if (pBody->IsCharacter())
			continue;

		void* pUserData = pBody->GetUserData();
		if (pUserData == NULL)
			continue;

		iLuxEntity* pEntity = static_cast<iLuxEntity*>(pUserData);

		apEntities->push_back(pEntity);
	}
}

//-----------------------------------------------------------------------

bool cLuxMapHelper::GetClosestCharCollider(const cVector3f& avStart,const cVector3f& avDir, float afRayLength, float *afDistance, cVector3f *avNormal, iPhysicsBody** apBody)
{
	cLuxMap *pCurrentMap = gpBase->mpMapHandler->GetCurrentMap();
	if(pCurrentMap==NULL) return false;

	iPhysicsWorld *pPhysicsWorld = pCurrentMap->GetPhysicsWorld();

	mClosestharColliderCallback.Reset();
	cVector3f vEnd = avStart + avDir*afRayLength;
	pPhysicsWorld->CastRay(	&mClosestharColliderCallback, avStart,vEnd,true,true,false,true);

	iPhysicsBody *pBodyFound = mClosestharColliderCallback.mpClosestBody;
	if(afDistance)	*afDistance = mClosestharColliderCallback.mfClosestDist;
	if(avNormal)	*avNormal = mClosestharColliderCallback.mvClosestNormal;
	if(apBody)		*apBody = pBodyFound;
	
	return  pBodyFound!=NULL;
}

//-----------------------------------------------------------------------

bool cLuxMapHelper::GetClosestPropAtCameraCenter(cCamera* apCam, cBoundingVolume* aSearchBV, eLuxPropType aPropType, float afBVEnlarge, float afRayLength, cVector3f* apTarget)
{
	std::vector<iLuxEntity*> vEntities;
	GetEntitiesInBV(aSearchBV, &vEntities);

	bool bFoundTarget = false;
	cVector3f vBestTarget;
	float fBestT = FLT_MAX;

	const cVector3f vStart = apCam->GetPosition();
	const cVector3f vEnd = vStart + apCam->GetForward() * afRayLength;

	for (iLuxEntity* pEntity : vEntities)
	{
		if (pEntity == NULL) continue;
		if (pEntity->GetEntityType() != eLuxEntityType_Prop) continue;

		iLuxProp* pProp = static_cast<iLuxProp*>(pEntity);
		if (pProp->GetPropType() != aPropType) continue;
		
		if (!pProp->IsActive() || pProp->GetInteractionDisabled()) continue;

		cMeshEntity* pMesh = pProp->GetMeshEntity();
		if (pMesh == NULL) continue;

		for (int i = 0; i < pMesh->GetSubMeshEntityNum(); ++i)
		{
			cSubMeshEntity* pSubEnt = pMesh->GetSubMeshEntity(i);
			cBoundingVolume* pBV = pSubEnt->GetBoundingVolume();

			if (apCam->GetFrustum()->CollideBoundingVolume(pBV) == eCollision_Outside)
				continue;

			const cVector3f vEnlarge = cVector3f(afBVEnlarge);

			const cVector3f vMin = pBV->GetMin() - vEnlarge;
			const cVector3f vMax = pBV->GetMax() + vEnlarge;

			cVector3f vIntersection;
			float fT;

			if (!cMath::CheckAABBLineIntersection(vMin, vMax, vStart, vEnd, &vIntersection, &fT))
				continue;

			const cVector3f vTarget = pBV->GetWorldCenter();
			cVector3f vRayDir = vTarget - vStart;
			const float fDistance = vRayDir.Length();

			if (fDistance <= kEpsilonf) continue;

			vRayDir /= cVector3f(fDistance);

			const cVector3f vHalfSize = pBV->GetSize() * 0.5f;

			const float fTargetRadius =
				cMath::Abs(vRayDir.x) * vHalfSize.x +
				cMath::Abs(vRayDir.y) * vHalfSize.y +
				cMath::Abs(vRayDir.z) * vHalfSize.z;

			const float fEndOffset = cMath::Min(fTargetRadius + kEpsilonf * 100.0f, fDistance * 0.9f);
			const cVector3f vRayEnd = vTarget - vRayDir * fEndOffset;

			if (!CheckLineOfSight(vStart, vRayEnd, false))
				continue;

			if (fT < fBestT)
			{
				fBestT = fT;
				vBestTarget = vTarget;
				bFoundTarget = true;
			}

			break;
		}
	}

	if (bFoundTarget && apTarget)
		*apTarget = vBestTarget;

	return bFoundTarget;
}

//-----------------------------------------------------------------------

static float GetMaxRGB(const cColor &aCol)
{
	float fAmount = aCol.r;
	if(fAmount < aCol.g) fAmount = aCol.g;
	if(fAmount < aCol.b) fAmount = aCol.b;

	return fAmount;
}

float cLuxMapHelper::GetLightLevelAtPos(const cVector3f& avPos, std::vector<iLight*>* apSkipLightsVec, float afRadiusAdd)
{
	//TODO: what about afRadiusAdd?

	cLuxMap* pCurrentMap = gpBase->mpMapHandler->GetCurrentMap();
	if (pCurrentMap == NULL) return 0.0f;

	cWorld* pWorld = pCurrentMap->GetWorld();

	tLightList lstIntersectingLights;
	pWorld->GetLightsAtPoint(avPos, lstIntersectingLights);

	float fLightLevel = 0.0f;

	iLight* pPlayerAmbLight = gpBase->mpPlayer->GetHelperInDarkness()->GetAmbientLight();

	for (tLightListIt it = lstIntersectingLights.begin(); it != lstIntersectingLights.end(); ++it)
	{
		iLight* pLight = *it;

		if (pLight == NULL) continue;

		///////////////////////////
		// Player exclusion
		if (pLight == pPlayerAmbLight) continue;

		///////////////////////////
		// Skip list
		if (apSkipLightsVec)
		{
			bool bSkip = false;

			for (size_t i = 0; i < apSkipLightsVec->size(); ++i)
			{
				if ((*apSkipLightsVec)[i] == pLight)
				{
					bSkip = true;
					break;
				}
			}

			if (bSkip) continue;
		}

		///////////////////////////
		// Contribution
		const cColor colContrib = pLight->GetContributionAtPoint(avPos);

		const float fAmount = GetMaxRGB(colContrib);

		if (fAmount <= 0.0f) continue;

		///////////////////////////
		// Check for shadows
		if (pLight->GetLightType() == eLightType_Spot && pLight->GetCastShadows() && CheckLineOfSight(pLight->GetWorldPosition(), avPos, true) == false)
		{
			continue;
		}

		fLightLevel += fAmount;
	}

	return fLightLevel;
}

//-----------------------------------------------------------------------


//////////////////////////////////////////////////////////////////////////
// PRIVATE METHODS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------