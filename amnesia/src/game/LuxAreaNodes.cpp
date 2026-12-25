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

#include "LuxAreaNodes.h"

#include "LuxMap.h"

//////////////////////////////////////////////////////////////////////////
// PLAYER START
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

cLuxNode_PlayerStart::cLuxNode_PlayerStart(const tString& asName)
{
	msName = asName;
	mvPos =0;
}

//-----------------------------------------------------------------------

cLuxAreaNodeLoader_PlayerStart::cLuxAreaNodeLoader_PlayerStart(const tString& asName) : iAreaLoader(asName)
{
	mbCreatesStaticArea = true;
}

//-----------------------------------------------------------------------

void cLuxAreaNodeLoader_PlayerStart::Load(const tString &asName, int alID, bool abActive, const cVector3f &avSize, const cMatrixf &a_mtxTransform,cWorld *apWorld)
{
	cLuxMap *pMap = gpBase->mpCurrentMapLoading;
	if(pMap==NULL)
	{
		cStartPosEntity* pPos = apWorld->CreateStartPos(asName);
		pPos->SetMatrix(a_mtxTransform);

		return;
	}

	cLuxNode_PlayerStart *pNode = hplNew(cLuxNode_PlayerStart, (asName));
	pNode->mvPos = a_mtxTransform.GetTranslation() + cVector3f(0,0.05f, 0);
	
	cVector3f vForward = cMath::MatrixMul(a_mtxTransform.GetRotation(), cVector3f(0,0,1));
	
	pNode->mfAngle = -cMath::GetAngleFromPoints2D(0, cVector2f(vForward.x, vForward.z));

	//pNode->mfAngle = cMath::Vector3Angle(vForward, cVector3f(0,0,1));
	//if(cMath::Vector3Dot(vForward, cVector3f(1,0,0)) < 0) pNode->mfAngle = -pNode->mfAngle;	

	pMap->AddPlayerStart(pNode);
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// PATH NODE
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

cLuxAreaNodeLoader_PathNode::cLuxAreaNodeLoader_PathNode(const tString& asName)  : iAreaLoader(asName) 
{

	mbCreatesStaticArea = true;
}

//-----------------------------------------------------------------------

void cLuxAreaNodeLoader_PathNode::Load(const tString &asName, int alID, bool abActive, const cVector3f &avSize, const cMatrixf &a_mtxTransform,cWorld *apWorld)
{
	apWorld->AddAINode(asName,alID, "Default", a_mtxTransform.GetTranslation()+cVector3f(0,0.05f,0));
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// POS NODE
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

cLuxAreaNodeLoader_PosNode::cLuxAreaNodeLoader_PosNode(const tString& asName) : iAreaLoader(asName)
{
	mbCreatesStaticArea = true;
}

//-----------------------------------------------------------------------

void cLuxAreaNodeLoader_PosNode::Load(const tString &asName, int alID, bool abActive, const cVector3f &avSize, const cMatrixf &a_mtxTransform,cWorld *apWorld)
{
	cLuxMap *pMap = gpBase->mpCurrentMapLoading;
	if (!pMap) return;

	cLuxNode_Pos *pNode = hplNew(cLuxNode_Pos, (asName));
	pNode->mvPos = a_mtxTransform.GetTranslation();

	pMap->AddPosNode(pNode);
}

//-----------------------------------------------------------------------

/////////////////////////////////////////////////////////////////////////
// ITEM NODE
/////////////////////////////////////////////////////////////////////////

static eLuxDifficultyLevel FromStringToDifficultyLevel(const tString& asDifficulty)
{
	if (asDifficulty == "Normal")
	return eLuxDifficultyLevel_Normal;

	if (asDifficulty == "Hard")
	return eLuxDifficultyLevel_Hard;

	return eLuxDifficultyLevel_Easy;
}

//-----------------------------------------------------------------------

cLuxNode_Item::cLuxNode_Item(const tString& asName,const cVector3f& avSize,const cMatrixf& a_mtxTransform, const eLuxDifficultyLevel aMinDiff) : msName(asName), mvSize(avSize), 
							m_mtxTransform(a_mtxTransform), mbOccupied(false), mbAllowConsumable(true), mbAllowJournal(false), mbAllowPuzzle(false), 
							mbFitCheck(false), mfConsumableMaxDistance(-1.0f), mfJournalMaxDistance(-1.0f), mfPuzzleMaxDistance(-1.0f), mMinDifficultyLevel(aMinDiff)
{ 
}

//-----------------------------------------------------------------------

void cLuxNode_Item::SetSpecificEntityNames(const tString& asData)
{
	mvSpecificEntityNames.clear();

	if (asData.empty()) return;

	cString::GetStringVec(asData, mvSpecificEntityNames, NULL);
}

//-----------------------------------------------------------------------

void cLuxNode_Item::SetSpecificEntityNames(const tStringVec& avNames)
{
	mvSpecificEntityNames = avNames;
}

//-----------------------------------------------------------------------

bool cLuxNode_Item::HasSpecificEntityNames() const
{
	return !mvSpecificEntityNames.empty();
}

//-----------------------------------------------------------------------

bool cLuxNode_Item::AcceptsSpecificEntity(const tString& asEntityName) const
{
	for (size_t i = 0; i < mvSpecificEntityNames.size(); ++i)
	{
		if (mvSpecificEntityNames[i] == asEntityName)
			return true;
	}

	return false;
}

//-----------------------------------------------------------------------

void cLuxNode_Item::SetItemSettings(eLuxItemRandomCategory aCategory, bool abAllowed, float afMaxDistance)
{
	switch (aCategory)
	{
	case eLuxItemRandomCategory_Consumable:
		mbAllowConsumable = abAllowed;
		mfConsumableMaxDistance = afMaxDistance;
		return;
	case eLuxItemRandomCategory_Journal:
		mbAllowJournal = abAllowed;
		mfJournalMaxDistance = afMaxDistance;
		return;
	case eLuxItemRandomCategory_Puzzle:
		mbAllowPuzzle = abAllowed;
		mfPuzzleMaxDistance = afMaxDistance;
		return;
	}
}

//-----------------------------------------------------------------------

bool cLuxNode_Item::AllowsCategory(eLuxItemRandomCategory aCategory) const
{
	switch (aCategory)
	{
	case eLuxItemRandomCategory_Consumable:
		return mbAllowConsumable;

	case eLuxItemRandomCategory_Journal:
		return mbAllowJournal;

	case eLuxItemRandomCategory_Puzzle:
		return mbAllowPuzzle;

	default:
		return false;
	}
}

//-----------------------------------------------------------------------

float cLuxNode_Item::GetMaxDistance(eLuxItemRandomCategory aCategory) const
{
	switch (aCategory)
	{
	case eLuxItemRandomCategory_Consumable:
		return mfConsumableMaxDistance;

	case eLuxItemRandomCategory_Journal:
		return mfJournalMaxDistance;

	case eLuxItemRandomCategory_Puzzle:
		return mfPuzzleMaxDistance;

	default:
		return -1.0f;
	}
}

//-----------------------------------------------------------------------

bool cLuxNode_Item::CanAccept(eLuxItemRandomCategory aCategory, const cVector3f& avOriginalItemPosition, const eLuxDifficultyLevel aCurrentDifficulty) const
{
	if (aCurrentDifficulty < mMinDifficultyLevel) return false;

	if (!AllowsCategory(aCategory)) return false;

	const float fMaxDistance = GetMaxDistance(aCategory);

	if (fMaxDistance >= 0.0f && cMath::Vector3Dist(avOriginalItemPosition,GetPosition()) > fMaxDistance)
	{
		return false;
	}

	return true;
}

//-----------------------------------------------------------------------

static cMatrixf GetItemPlacementMatrix(iPhysicsBody* apBody, const cMatrixf& a_mtxRotation, const cVector3f& avNodePosition)
{
	cMatrixf mtxPlacement = a_mtxRotation;
	mtxPlacement.SetTranslation(cVector3f(0));

	iCollideShape* pShape = apBody->GetShape();

	cBoundingVolume shapeBV = pShape->GetBoundingVolume();

	shapeBV.SetTransform(cMath::MatrixMul(mtxPlacement, shapeBV.GetTransform()));

	const cVector3f vCenterAtOrigin = shapeBV.GetWorldCenter();

	const cVector3f vSize = shapeBV.GetSize();

	const cVector3f vTranslation(
		avNodePosition.x - vCenterAtOrigin.x, 
		avNodePosition.y + vSize.y * 0.5f + (kEpsilonf*2) - vCenterAtOrigin.y,
		avNodePosition.z - vCenterAtOrigin.z);

	mtxPlacement.SetTranslation(vTranslation);

	return mtxPlacement;
}

//-----------------------------------------------------------------------

static bool CheckItemFits(iPhysicsWorld* apPhysicsWorld, iPhysicsBody* apItemBody, const cMatrixf& a_mtxPlacement)
{
	if (!apPhysicsWorld || !apItemBody) return false;

	iCollideShape* pShape = apItemBody->GetShape();

	if (!pShape) return false;

	cVector3f vPushBack(0);

	const bool bCollides = apPhysicsWorld->CheckShapeWorldCollision(&vPushBack, pShape, a_mtxPlacement,
			apItemBody, false, false, NULL, false, 0, apItemBody->GetCollideFlags(), false);

	if (!bCollides) return true;

	const cVector3f vAbsPush = cMath::Vector3Abs(vPushBack);

	return vAbsPush.x <= kEpsilonf && vAbsPush.y <= kEpsilonf && vAbsPush.z <= kEpsilonf;
}

//-----------------------------------------------------------------------


cVector3f cLuxNode_Item::GetPlacementPosition(iPhysicsBody* apItemBody) const
{
	cVector3f vPosition = GetPosition();

	if (apItemBody && apItemBody->GetBoundingVolume())
	{
		vPosition.y += apItemBody->GetBoundingVolume()->GetSize().y * 0.5f;
	}

	return vPosition;
}

//-----------------------------------------------------------------------

static void AddItemRotations(tMatrixfVec& avRotations)
{
	const float fTurn = cMath::ToRad(90.0f);

	cMatrixf vFaceRotations[6];

	vFaceRotations[0] = cMatrixf::Identity;
	vFaceRotations[1] = cMath::MatrixRotateX(fTurn * 2.0f);
	vFaceRotations[2] = cMath::MatrixRotateZ(fTurn);
	vFaceRotations[3] = cMath::MatrixRotateZ(-fTurn);
	vFaceRotations[4] = cMath::MatrixRotateX(fTurn);
	vFaceRotations[5] = cMath::MatrixRotateX(-fTurn);

	for (int lFace = 0; lFace < 6; ++lFace)
	{
		for (int lTurn = 0; lTurn < 4; ++lTurn)
		{
			const cMatrixf mtxTurn = cMath::MatrixRotateY(fTurn * lTurn);
			avRotations.push_back(cMath::MatrixMul(mtxTurn, vFaceRotations[lFace]));
		}
	}
}

bool cLuxNode_Item::FindPlacement(iPhysicsWorld* apPhysicsWorld, iPhysicsBody* apItemBody, cMatrixf& a_mtxPlacement) const
{
	if (!apPhysicsWorld || !apItemBody || !apItemBody->GetShape())
		return false;

	////////////////////////////////////
	// Want to check?
	if (!mbFitCheck)
	{
		a_mtxPlacement = apItemBody->GetLocalMatrix();
		a_mtxPlacement.SetTranslation(GetPlacementPosition(apItemBody));

		return true;
	}

	tMatrixfVec vRotations;

	cMatrixf mtxOriginalRotation = apItemBody->GetLocalMatrix();

	mtxOriginalRotation.SetTranslation(cVector3f(0));
	vRotations.push_back(mtxOriginalRotation);

	////////////////////////////////////
	// Try 24 rotations
	AddItemRotations(vRotations);

	for (size_t i = 0; i < vRotations.size(); ++i)
	{
		const cMatrixf mtxCandidate = GetItemPlacementMatrix(apItemBody, vRotations[i], GetPosition());

		if (CheckItemFits(apPhysicsWorld,apItemBody,mtxCandidate))
		{
			a_mtxPlacement = mtxCandidate;
			return true;
		}
	}

	return false;
}

//-----------------------------------------------------------------------

cLuxAreaNodeLoader_ItemNode::cLuxAreaNodeLoader_ItemNode(const tString& asName) : iAreaLoader(asName)
{
	mbCreatesStaticArea = true;
}

//-----------------------------------------------------------------------

void cLuxAreaNodeLoader_ItemNode::Load(const tString& asName, int alID, bool abActive, const cVector3f& avSize, const cMatrixf& a_mtxTransform, cWorld* apWorld)
{
	cLuxMap* pMap = gpBase->mpCurrentMapLoading;
	if (!pMap) return;

	cLuxNode_Item* pNode = hplNew(cLuxNode_Item,(asName, avSize, a_mtxTransform));

	pNode->SetItemSettings(eLuxItemRandomCategory_Consumable,	GetVarBool("Consumable",true),	GetVarFloat("ConsumableMaxDist", -1.0f));
	pNode->SetItemSettings(eLuxItemRandomCategory_Puzzle,		GetVarBool("Puzzle",	false),	GetVarFloat("PuzzleMaxDist",		-1.0f));
	pNode->SetItemSettings(eLuxItemRandomCategory_Journal,		GetVarBool("Journal",	false),	GetVarFloat("JournalMaxDist",	-1.0f));

	pNode->SetFitCheck(GetVarBool("FitCheck", false));

	pNode->SetMinDifficulty(FromStringToDifficultyLevel(GetVarString("MinDifficulty", "Easy")));

	pNode->SetSpecificEntityNames(GetVarString("SpecificEntity", ""));

	pMap->AddItemNode(pNode);
}

//-----------------------------------------------------------------------

