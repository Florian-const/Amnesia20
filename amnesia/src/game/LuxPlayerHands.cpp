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

#include "LuxPlayerHands.h"
#include "LuxPlayer.h"
#include "LuxPlayerHelpers.h"
#include "LuxMoveState_Normal.h"

#include "LuxMapHandler.h"
#include "LuxMap.h"

#include "LuxHandObject_Melee.h"
#include "LuxHandObject_LightSource.h"


/////////////////////////////////////////////////////////////////////////
// CONSTRUCTORS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

cLuxPlayerHands::cLuxPlayerHands(cLuxPlayer *apPlayer) : iLuxPlayerHelper(apPlayer, "LuxPlayerHands")
{
	////////////////////
	//Init data

	//Add special entity type for loading the hands.
	gpBase->mpEngine->GetResources()->AddEntityLoader( hplNew( cLuxPlayerHandsLoader, ("PlayerHands", this) ) );
	
	//Add entity loader for hand objects
	mpHandObjectLoader = hplNew( cLuxHandObjectLoader, ("HandObject") );
	gpBase->mpEngine->GetResources()->AddEntityLoader(mpHandObjectLoader);

	mfHandRotLagSmoothSpeed = gpBase->mpGameCfg->GetFloat("Player_General", "HandsPosLagSpeed", 20.0f);

	mfPosAddMul = gpBase->mpGameCfg->GetFloat("Player_General", "HandsPosAddMul", 0.12f);
	mfLeadAhead = gpBase->mpGameCfg->GetFloat("Player_General", "HandsPosLeadPredictionMul", 0.3f);
	mfHandRotLeadSmoothSpeed = gpBase->mpGameCfg->GetFloat("Player_General", "HandsPosLeadSpeed", 4.0f);

	mfMaxDegPerSec = gpBase->mpGameCfg->GetFloat("DifficultyLevel_Hard", "Player_Lantern_FlickDimMinDegPerSec", 5.0f);
	mfMaxDegPerSecSound = gpBase->mpGameCfg->GetFloat("DifficultyLevel_Hard", "Player_Lantern_FlickSoundMinDegPerSec", 15.0f);

	mfCrouchHandsBobRotZ = gpBase->mpGameCfg->GetFloat("Player_Movement_Normal", "CrouchHandsBobRotZ", 0);
	mfWalkHandsBobRotZ = gpBase->mpGameCfg->GetFloat("Player_Movement_Normal", "WalkHandsBobRotZ", 0);
	mfRunHandsBobRotZ = gpBase->mpGameCfg->GetFloat("Player_Movement_Normal", "RunHandsBobRotZ", 0);

	mbPrevCamRotOK	= false;
	mbHandRotLeadOK = false;
	mbHandRotLagOK	= false;

	mpHandsMesh = NULL;
}

cLuxPlayerHands::~cLuxPlayerHands()
{
	if(mpHandsMesh) 
	{
		gpBase->mpEngine->GetResources()->GetMeshManager()->Destroy(mpHandsMesh);
	}

	for(size_t i=0; i<mvHandAnimations.size(); ++i)
	{
		gpBase->mpEngine->GetResources()->GetAnimationManager()->Destroy(mvHandAnimations[i]);
	}
	
	STLDeleteAll(mvHandObjects);

	//Resources delete hand object loader by itself!
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// ENTITY LOADER
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

cLuxPlayerHandsLoader::cLuxPlayerHandsLoader(const tString& asName, cLuxPlayerHands *apPlayerHands) : cEntityLoader_Object(asName)
{
	mpPlayerHands = apPlayerHands;
}

//-----------------------------------------------------------------------

void cLuxPlayerHandsLoader::BeforeLoad(cXmlElement *apRootElem, const cMatrixf &a_mtxTransform,cWorld *apWorld, cResourceVarsObject *apInstanceVars)
{
	
}

//-----------------------------------------------------------------------

void cLuxPlayerHandsLoader::AfterLoad(cXmlElement *apRootElem, const cMatrixf &a_mtxTransform,cWorld *apWorld, cResourceVarsObject *apInstanceVars)
{
	mpPlayerHands->mpHandsEntity = mpEntity;
	if(mpEntity) mpEntity->SetRenderFlagBit(eRenderableFlag_ShadowCaster,false);
	
	if(mpMesh && mpPlayerHands->mpHandsMesh==NULL)
	{
		mpMesh->IncUserCount();
		mpPlayerHands->mpHandsMesh = mpMesh;
	}

	if(mpPlayerHands->mvHandAnimations.empty() && mpEntity)
	{
		for(int i=0; i<mpEntity->GetAnimationStateNum(); ++i)
		{
			cAnimationState *pAnimState = mpEntity->GetAnimationState(i);
            cAnimation *pAnim = pAnimState->GetAnimation();
			pAnim->IncUserCount();
			mpPlayerHands->mvHandAnimations.push_back(pAnim);
		}

	}
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// PUBLIC METHODS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

void cLuxPlayerHands::OnStart()
{
	
}

void cLuxPlayerHands::Reset()
{
	////////////////////
	//Init variables
	mpCurrentHandObject = NULL;
	mpHandsEntity = NULL;

	mHandState = eLuxHandsState_Disabled;
	mfHandObjectAlpha = 0;

	msCurrentAnim = "";

	for(size_t i=0; i<mvHandObjects.size(); ++i)
	{
		iLuxHandObject *pHandObject = mvHandObjects[i];
		pHandObject->Reset();
	}

	////////////////////
	//Init hand object variables
	ResetHandObjectVars();
}

//-----------------------------------------------------------------------

void cLuxPlayerHands::Update(float afTimeStep)
{
	if (mpHandsEntity == NULL)
		return;

	for(int i=0; i<mpHandsEntity->GetAnimationStateNum(); ++i)
	{
		cAnimationState *pAnim = mpHandsEntity->GetAnimationState(i);
	}
	
	////////////////////////////
	// Disabled
	if(mHandState == eLuxHandsState_Disabled)
	{
		return;
	}
	////////////////////////////
	// Holster
	else if(mHandState == eLuxHandsState_Holster)
	{
		if(AnimOver())
		{
			////////////////////
			//Draw up new object
			if(mpCurrentHandObject)
			{
				cLuxMap *pMap = gpBase->mpMapHandler->GetCurrentMap();

				CreateAndAttachHandObject(pMap, mpCurrentHandObject);
				PlayAnim(mpCurrentHandObject->GetAnimDraw(),false,0.0f);
				
				mHandState = eLuxHandsState_Draw;
			}
			////////////////////
			//Disable hands
			else
			{
				HideAllHandObjects();
				mpHandsEntity->SetVisible(false);
				mHandState = eLuxHandsState_Disabled;
			}
		}
	}	
	////////////////////////////
	// Draw
	else if(mHandState == eLuxHandsState_Draw)
	{
		if(AnimOver())
		{
			PlayAnim(mpCurrentHandObject->GetAnimIdle(),true);
			mHandState = eLuxHandsState_Idle;
		}

	}		
	////////////////////////////
	// Idle
	else if(mHandState == eLuxHandsState_Idle)
	{

	}
	////////////////////////////
	// Hand Object Specific
	else if(mHandState == eLuxHandsState_HandObject)
	{
		if(mpCurrentHandObject)
		{
			//////////////////////////////
			//Animation is over check
			if(AnimOver())
			{
				if(mpCurrentHandObject->AnimationIsOver())
				{
					PlayAnim(mpCurrentHandObject->GetAnimIdle(),true);
					mHandState = eLuxHandsState_Idle;
					return;
				}
			}
		}
	}

	////////////////////
	// Update Hand Object (need to do like this, since current might not be drawn yet!)
	for(size_t i=0; i<mvHandObjects.size(); ++i)
	{
		iLuxHandObject *pHandObject = mvHandObjects[i];
		if(pHandObject->GetMeshEntity() && pHandObject->GetMeshEntity()->IsActive())
		{
			pHandObject->Update(afTimeStep);
		}
	}
}


//-----------------------------------------------------------------------

void cLuxPlayerHands::PostUpdate(float afTimeStep)
{
	UpdatePlayerHandsPos(afTimeStep);
}

//-----------------------------------------------------------------------

void cLuxPlayerHands::OnMapEnter(cLuxMap *apMap)
{
	//////////////////////////
	// If a hand object is loaded, create it.
	if(mpCurrentHandObject)
	{
		CreateAndAttachHandObject(apMap, mpCurrentHandObject);
		
		mpHandsEntity->SetVisible(false);

		SnapHandsToCamera();
		PlayAnim(mpCurrentHandObject->GetAnimIdle(), true, 0.0f);

		mpHandsEntity->SetVisible(true);
	}
}

//-----------------------------------------------------------------------

void cLuxPlayerHands::OnMapLeave(cLuxMap *apMap)
{
	mpHandsEntity = NULL;
	for(size_t i=0; i<mvHandObjects.size(); ++i)
	{
		iLuxHandObject *pHandObject = mvHandObjects[i];
		pHandObject->ResetEntityContainers();
	}
}

//-----------------------------------------------------------------------

void cLuxPlayerHands::CreateWorldEntities(cLuxMap *apMap)
{
	//////////////////////////
	// Create the hand entity
	CreateHandEntity(apMap);

	//////////////////////////
	// Create the ho entity
	CreateHandObjectEntity(apMap, mpPlayer->GetHelperLantern()->GetHandObjectName());
}

void cLuxPlayerHands::DestroyWorldEntities(cLuxMap *apMap)
{
	/////////////////////////
	// Destroy the hand entity
	DestroyHandEntity(apMap);

	///////////////////////////////////
	// Destroy all hand object entities
	for(size_t i=0; i<mvHandObjects.size(); ++i)
	{
		iLuxHandObject *pHandObject = mvHandObjects[i];
		pHandObject->DestroyEntity(apMap);
	}
}

//-----------------------------------------------------------------------

void cLuxPlayerHands::RenderSolid(cRendererCallbackFunctions* apFunctions)
{
	if(mpCurrentHandObject) mpCurrentHandObject->RenderSolid(apFunctions);
}

void cLuxPlayerHands::RenderTrans(cRendererCallbackFunctions* apFunctions)
{
	if(mpCurrentHandObject) mpCurrentHandObject->RenderTrans(apFunctions);
}

//-----------------------------------------------------------------------

void cLuxPlayerHands::PlayAnim(const tString& asAnim, bool abLoop, float afFadeTime)
{
	if (mpHandsEntity == NULL)
		return;

	if (mpHandsEntity->GetAnimationStateFromName(asAnim) == NULL)
		return;

	if (afFadeTime <= 0.0f)
	{
		mpHandsEntity->PlayName(asAnim, abLoop, true);
	}
	else
	{
		mpHandsEntity->PlayFadeToName(asAnim, abLoop, afFadeTime);
	}

	msCurrentAnim = asAnim;
}

//-----------------------------------------------------------------------

bool cLuxPlayerHands::AnimOver()
{
	if (mpHandsEntity == NULL)
		return false;

	return mpHandsEntity->AnimationIsOver(msCurrentAnim);
}

//-----------------------------------------------------------------------

bool cLuxPlayerHands::CheckAnimationEvent(float afRelTime)
{
	cAnimationState *pAnim = mpHandsEntity->GetAnimationStateFromName(msCurrentAnim);
	if(pAnim == NULL) return false;

	float fPrevPos = pAnim->GetPreviousTimePosition() / pAnim->GetLength();
	float fPos = pAnim->GetRelativeTimePosition();
    
	return afRelTime > fPrevPos && afRelTime <= fPos;
}

//-----------------------------------------------------------------------

void cLuxPlayerHands::DoAction(eLuxPlayerAction aAction, bool abPressed)
{
	if(mpCurrentHandObject==NULL) return;
	if(mHandState != eLuxHandsState_Idle && mHandState != eLuxHandsState_HandObject) return;

	if(mpCurrentHandObject->DoAction(aAction, abPressed))
	{
		mHandState = eLuxHandsState_HandObject;
	}
}

//-----------------------------------------------------------------------

void cLuxPlayerHands::SetActiveHandObject(const tString& asName)
{
	if(mpHandsEntity==NULL) return;

	if(asName != "")
	{
		iLuxHandObject* pObject = GetHandObject(asName);
		if(pObject) SetCurrentHandObject(pObject);
	}
	else
	{
		SetCurrentHandObject(NULL);
	}
}

//-----------------------------------------------------------------------

iLuxHandObject* cLuxPlayerHands::GetHandObject(const tString& asName)
{
	//////////////////////////////////////
	// Search in already loaded objects
	for(size_t i=0; i<mvHandObjects.size(); ++i)
	{
		iLuxHandObject *apObject = mvHandObjects[i];
        if(asName == apObject->GetName()) return apObject;
	}

	//////////////////////////////////////
	// If not found try loading
	return LoadHandObject(asName);
}


//-----------------------------------------------------------------------

void cLuxPlayerHands::SetCurrentHandObject(iLuxHandObject *apObject)
{
	if(mpCurrentHandObject == apObject) return;

	cLuxMap *pMap = gpBase->mpMapHandler->GetCurrentMap();

	ResetHandObjectVars();
	
	////////////////////////
	// Previous hand set
    if(mpCurrentHandObject)
	{
		PlayAnim(mpCurrentHandObject->GetAnimHolster(),false);
		
		mHandState = eLuxHandsState_Holster;
	}
	////////////////////////
	// Draw directly
	else if(apObject)
	{
		mpHandsEntity->SetVisible(false);

		CreateAndAttachHandObject(pMap, apObject);

		PlayAnim(apObject->GetAnimDraw(), false, 0.0f);
		SnapHandsToCamera();

		mpHandsEntity->SetVisible(true);

		mHandState = eLuxHandsState_Draw;
	}
	mpCurrentHandObject = apObject;
}


//-----------------------------------------------------------------------

void cLuxPlayerHands::SetState(eLuxHandsState aState)
{ 
	mHandState = aState; 
}


//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// PRIVATE METHODS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

void cLuxPlayerHands::ResetHandObjectVars()
{
	mfHandObjectChargeCount =0;
	mlHandObjectState =0;
	mbHandObjectAttackDown = false;
	mbHandObjectInteractDown = false;

	//NOTE: Do note reset the alpha here!
}

//-----------------------------------------------------------------------

void cLuxPlayerHands::CreateHandEntity(cLuxMap *apMap)
{
	if(mpHandsEntity) return;

	apMap->GetWorld()->CreateEntity("PlayerHands", cMatrixf::Identity, "models/player/hands/hands.ent");

	if (mpHandsEntity == NULL)
	{
		Error("Failed to create player hands entity!\n");
		return;
	}

	mpHandsEntity->SetVisible(false);
	mpHandsEntity->Stop();
	mpHandsEntity->SetRenderFlagBit(eRenderableFlag_ShadowCaster,false);
	mpHandsEntity->SetRenderFlagBit(eRenderableFlag_VisibleInReflection,false);

	SnapHandsToCamera();
}

void cLuxPlayerHands::DestroyHandEntity(cLuxMap *apMap)
{
	if(mpHandsEntity)
	{
		apMap->GetWorld()->DestroyMeshEntity(mpHandsEntity);
		mpHandsEntity = NULL;
	}
}

//-----------------------------------------------------------------------

void cLuxPlayerHands::CreateHandObjectEntity(cLuxMap* apMap, const tString& asHoName)
{
	iLuxHandObject* pObject = GetHandObject(asHoName);
	
	if (pObject == NULL) return;

	mpHandObjectLoader->SetHandObject(pObject);
	pObject->CreateEntity(apMap);
	pObject->SetSetEntitiesVisible(false);
}

//-----------------------------------------------------------------------

void cLuxPlayerHands::CreateAndAttachHandObject(cLuxMap *apMap, iLuxHandObject *apHandObject)
{
	HideAllHandObjects();

	///////////////////////
	//Load object
	mpHandObjectLoader->SetHandObject(apHandObject);
	apHandObject->CreateEntity(apMap);

	///////////////////////
	//Attach object
	cMeshEntity *pMeshEntity = apHandObject->GetMeshEntity();
	if(pMeshEntity)
	{
		cBoneState *pBone = mpHandsEntity->GetBoneStateFromName(apHandObject->GetAttachBoneName());
		if(pBone==NULL)
		{
			Error("Could not find bone '%s' in player hands model!\n", apHandObject->GetAttachBoneName().c_str());
			return;
		}
				
		pBone->AddEntity(pMeshEntity);
	}
	apHandObject->SetSetEntitiesVisible(true);

	mfHandObjectAlpha =0;
}

//-----------------------------------------------------------------------

void cLuxPlayerHands::HideAllHandObjects()
{
	for(size_t i=0; i<mvHandObjects.size(); ++i)
	{
		iLuxHandObject *pHandObject = mvHandObjects[i];
		pHandObject->SetSetEntitiesVisible(false);
	}
}

//-----------------------------------------------------------------------

void cLuxPlayerHands::SnapHandsToCamera()
{
	if (mpHandsEntity == NULL)
		return;

	cCamera* pCam = mpPlayer->GetCamera();
	cVector3f vCamRot(pCam->GetPitch(), pCam->GetYaw(), pCam->GetRoll());
	
	mvPrevCamRot = vCamRot;
	mvHandRotLead = vCamRot;
	mvHandRotLag = vCamRot;

	mbPrevCamRotOK = true;
	mbHandRotLeadOK = true;
	mbHandRotLagOK = true;

	cMatrixf mtxHands = cMath::MatrixRotate(vCamRot, eEulerRotationOrder_ZXY);
	mtxHands.SetTranslation(pCam->GetPosition());
	
	mpHandsEntity->SetMatrix(mtxHands);
}

//-----------------------------------------------------------------------

void cLuxPlayerHands::UpdatePlayerHandsPos(float afTimeStep)
{
	cCamera *pCam = mpPlayer->GetCamera();
	cVector3f vCur(pCam->GetPitch(), pCam->GetYaw(), pCam->GetRoll());

	if (mpHandsEntity == NULL || GetState() == eLuxHandsState_Disabled)
	{
		SnapHandsToCamera();
		return;
	}

	cVector3f vFinalRotLead = vCur;
	cVector3f vFinalRotLag	= vCur;
	cVector3f vFinalRot		= vCur;

	cVector3f vVel = 0;

	if (afTimeStep > 0.0f && mbPrevCamRotOK)
	{
		vVel = (vCur - mvPrevCamRot) / afTimeStep;
	}

	mvPrevCamRot = vCur;
	mbPrevCamRotOK = true;

	////////////////////////////////////////
	// Lead ahead of cam
	cVector3f vPred = vCur + vVel * mfLeadAhead;

	if (mfHandRotLeadSmoothSpeed <= 0.0f)
	{
		mvHandRotLead = vPred;
		mbHandRotLeadOK = false;
		vFinalRotLead = vPred;
	}
	else
	{

		if (!mbHandRotLeadOK)
		{
			mvHandRotLead = vPred;
			mbHandRotLeadOK = true;
		}
		else
		{
			float fAlpha = 1.0f - expf(-mfHandRotLeadSmoothSpeed * afTimeStep);

			if (fAlpha > 1.0f) fAlpha = 1.0f;
			if (fAlpha < 0.0f) fAlpha = 0.0f;

			mvHandRotLead.x = cMath::Interpolate(mvHandRotLead.x, vPred.x, fAlpha);
			mvHandRotLead.y = cMath::Interpolate(mvHandRotLead.y, vPred.y, fAlpha);
			mvHandRotLead.z = cMath::Interpolate(mvHandRotLead.z, vPred.z, fAlpha);
		}

		vFinalRotLead = mvHandRotLead;
	}


	////////////////////////////////////////
	// Flick detection on hard diff
	if (gpBase->GetDifficulty() == eLuxDifficultyLevel_Hard && GetState() == eLuxHandsState_Idle)
	{
		mfFlickSoundCount = cMath::Max(0.0f, mfFlickSoundCount - afTimeStep);

		const float fDegPerSec = vVel.Length();

		if (fDegPerSec > mfMaxDegPerSec)
		{
			float fAlpha = cMath::Min(fDegPerSec * 0.025f, 0.75f);
			float fTime = cMath::Min((fDegPerSec * 0.1f) * 1.5f, 3.0f);
			bool bPlaySound = false;

			if (mfFlickSoundCount <= 0.0f &&
				fDegPerSec >= mfMaxDegPerSecSound)
			{
				bPlaySound = true;
				mfFlickSoundCount = fTime;
			}

			mpPlayer->GetHelperLantern()->SetLightBrightnessMul(1.0f - fAlpha, fTime, bPlaySound);
		}
	}

	////////////////////////////////////////
	// Lag behind of cam
	if (mfHandRotLagSmoothSpeed <= 0.0f)
	{
		mvHandRotLag = vCur;
		mbHandRotLagOK = false;
		vFinalRotLag = vCur;
	}
	else
	{
		if (!mbHandRotLagOK)
		{
			mvHandRotLag = vCur;
			mbHandRotLagOK = true;
		}
		else
		{
			float fAlpha = 1.0f - expf(-mfHandRotLagSmoothSpeed * afTimeStep);

			if (fAlpha > 1.0f) fAlpha = 1.0f;
			if (fAlpha < 0.0f) fAlpha = 0.0f;

			mvHandRotLag.x = cMath::Interpolate(mvHandRotLag.x, vCur.x, fAlpha);
			mvHandRotLag.y = cMath::Interpolate(mvHandRotLag.y, vCur.y, fAlpha);
			mvHandRotLag.z = cMath::Interpolate(mvHandRotLag.z, vCur.z, fAlpha);
		}

		vFinalRotLag = mvHandRotLag;
	}

	vFinalRot.y = vFinalRotLead.y;
	vFinalRot.x = vFinalRotLag.x;
	vFinalRot.z = vFinalRotLead.z;

	//Rotate player hands based on Bob Roll
	cLuxMoveState_Normal* pMoveNormal = static_cast<cLuxMoveState_Normal*>(mpPlayer->GetCurrentMoveStateData());

	float fRotMulGoal = 
		!pMoveNormal->IsRunning() && 
		!pMoveNormal->IsCrouching() ? mfWalkHandsBobRotZ :
		pMoveNormal->IsCrouching() ? mfCrouchHandsBobRotZ : mfRunHandsBobRotZ;

	if (mfRotMul > fRotMulGoal)
	{
		mfRotMul -= afTimeStep;
		if (mfRotMul < fRotMulGoal)
			mfRotMul = fRotMulGoal;
	}
	else if (mfRotMul < fRotMulGoal)
	{
		mfRotMul += afTimeStep;
		if (mfRotMul > fRotMulGoal)
			mfRotMul = fRotMulGoal;
	}

	vFinalRot.z -= mpPlayer->GetBobRoll() * mfRotMul;
	
	///////////////////////
	// Set hand matrix
	cMatrixf mtxHands = cMath::MatrixRotate(vFinalRot, eEulerRotationOrder_ZXY);

	///////////////////////
	// Sanity Hand Tremble
	mfTrembleTimer += afTimeStep;

	if (mpPlayer->GetSanity() < 50.0f && mfTrembleTimer > cMath::RandRectf(kEpsilonf, 0.1f))
	{
		float fTrembleAmount = 0.0045f * (1 - (mpPlayer->GetSanity() / 64.0f));

		mvLastTremblePos = mvTremblePos;
		mvTremblePos = cVector3f(cMath::RandRectf(-fTrembleAmount, fTrembleAmount), cMath::RandRectf(-fTrembleAmount, fTrembleAmount), 0.0f);
		mfTrembleTimer = 0;
	}

	///////////////////////
	// Hand Position Modifiers
	cVector3f vHeadBob	= mpPlayer->GetHeadPosAdd(eLuxHeadPosAdd_Bob) * cMath::Max(0.5f, mpPlayer->GetSanity() / 100);
	cVector3f vHandPosAddTremble = mvLastTremblePos + ((mvTremblePos - mvLastTremblePos) * (0.25f * (mpPlayer->GetSanity() / 100)) * afTimeStep);

	cVector3f vHandPosAdd = 0;
	vHandPosAdd		-= vHeadBob;
	vHandPosAdd		+= vHandPosAddTremble;
	vHandPosAdd.y	+= (1 - ((mpPlayer->GetHealth() + mpPlayer->GetSanity()) / 200)) * 0.1f;
	vHeadBob.x		*= 1.3f - mpPlayer->GetHeadPosAdd(eLuxHeadPosAdd_Sway).x * 10.0f;
	vHeadBob.y		*= 0.97f - mpPlayer->GetHeadPosAdd(eLuxHeadPosAdd_Sway).y;
	vHandPosAdd		+= mpPlayer->GetHeadPosAdd(eLuxHeadPosAdd_Crouch);
	vHandPosAdd		-= mpPlayer->GetHeadPosAdd(eLuxHeadPosAdd_ScreenShake);
	vHandPosAdd		-= mpPlayer->GetHeadPosAdd(eLuxHeadPosAdd_Hurt);
	vHandPosAdd.x	+= mpPlayer->GetHeadPosAdd(eLuxHeadPosAdd_Lean).x * .66f;
	vHandPosAdd.y	+= mpPlayer->GetCamera()->GetPitch() * .26f;
	vHandPosAdd.z	+= (mpPlayer->GetCamera()->GetFOV() - cMath::ToRad(70));
	vHandPosAdd		+=	mpPlayer->GetHeadPosAdd(eLuxHeadPosAdd_Sway);
	
	cVector3f vRight = pCam->GetRight();
	cVector3f vUp = pCam->GetUp();
	cVector3f vFwd = pCam->GetForward();

	vHandPosAdd = (vRight * vHandPosAdd.x + vUp * vHandPosAdd.y + vFwd * vHandPosAdd.z);

	mtxHands.SetTranslation(pCam->GetPosition() - vHandPosAdd *mfPosAddMul);

    mpHandsEntity->SetMatrix(mtxHands);
}

//-----------------------------------------------------------------------

iLuxHandObject* cLuxPlayerHands::LoadHandObject(const tString& asName)
{
	/////////////////////
	// Init variables
	cResources *pResources = gpBase->mpEngine->GetResources();

	/////////////////////
	// Get file name
	tString sFile = cString::SetFileExt(asName, "ho");
	sFile = "/models/hand_objects/"+asName+"/"+sFile;

	/////////////////////
	// Load XML document
	iXmlDocument *pDoc = pResources->LoadXmlDocument(sFile);
	if(pDoc==NULL)
	{
		Error("Could not load hand object file: '%s'\n", sFile.c_str());
		return NULL;
	}

	// Main element
	cXmlElement *pMainElem = pDoc->GetFirstElement("Main");
	if(pMainElem == NULL){
		Error("No main element found in hand object file '%s'\n", sFile.c_str());
		pResources->DestroyXmlDocument(pDoc);
		return NULL;
	}

	// Settings element
	cXmlElement *pSettingsElem = pDoc->GetFirstElement("Settings");
	if(pSettingsElem == NULL){
		Error("No settings element found in hand object file '%s'\n", sFile.c_str());
		pResources->DestroyXmlDocument(pDoc);
		return NULL;
	}


	/////////////////////
	// Create the object

	//Get the type
	eLuxHandObjectType aType = ToHandObjectType(pMainElem->GetAttributeString("Type",""));
	if(aType == eLuxHandObjectType_LastEnum)
	{
		pResources->DestroyXmlDocument(pDoc);
		return NULL;
	}

	//Create object and load data
	iLuxHandObject *pObject = CreateObjectFromType(asName,aType);
	if (pObject == NULL)
	{
		pResources->DestroyXmlDocument(pDoc);
		return NULL;
	}

	//Load the main data (model file name, etc)
	if(pObject->LoadMainData(pMainElem)==false)
	{
		pResources->DestroyXmlDocument(pDoc);
		return NULL;	
	}

	//Load the settings
	pObject->LoadSettings(pSettingsElem);


	/////////////////////
	// Add object

	mvHandObjects.push_back(pObject);

	return pObject;
}

//-----------------------------------------------------------------------

iLuxHandObject* cLuxPlayerHands::CreateObjectFromType(const tString& asName, eLuxHandObjectType aType)
{
	switch(aType)
	{
	case eLuxHandObjectType_Melee:			return hplNew(cLuxHandObject_Melee, (asName, this));
	//case eLuxHandObjectType_Ranged:			return NULL;
	case eLuxHandObjectType_LightSource:	return hplNew(cLuxHandObject_LightSource, (asName, this));
	}

	Error("HandObject '%s' of type %d could not be created! Type is not implemented in code!",asName.c_str(), aType);

	return NULL;
}

//-----------------------------------------------------------------------

eLuxHandObjectType cLuxPlayerHands::ToHandObjectType(const tString& asType)
{
	tString sLowType = cString::ToLowerCase(asType);

	if(sLowType == "melee") return eLuxHandObjectType_Melee;
	if(sLowType == "ranged") return eLuxHandObjectType_Ranged;
	if(sLowType == "lightsource") return eLuxHandObjectType_LightSource;

	Error("Hand object of type '%s' does not exist!", asType.c_str());
	return eLuxHandObjectType_LastEnum;
}

//-----------------------------------------------------------------------

