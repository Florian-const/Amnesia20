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

#include "scene/SubMeshEntity.h"

#include "scene/MeshEntity.h"

#include "resources/MaterialManager.h"
#include "resources/MeshManager.h"
#include "graphics/VertexBuffer.h"
#include "graphics/Material.h"
#include "graphics/Mesh.h"
#include "graphics/SubMesh.h"

#include "graphics/Animation.h"
#include "graphics/AnimationTrack.h"
#include "graphics/Skeleton.h"
#include "graphics/Bone.h"

#include "scene/AnimationState.h"
#include "scene/NodeState.h"

#include "physics/PhysicsBody.h"

#include "math/Math.h"

namespace hpl {

	//////////////////////////////////////////////////////////////////////////
	// CONSTRUCTORS
	//////////////////////////////////////////////////////////////////////////

	cSubMeshEntity::cSubMeshEntity(const tString &asName, cMeshEntity *apMeshEntity, cSubMesh * apSubMesh,
								cMaterialManager* apMaterialManager) : iRenderable(asName)
	{
		mpMeshEntity = apMeshEntity;
		mpSubMesh = apSubMesh;

		mbIsOneSided = mpSubMesh->GetIsOneSided();
		mvOneSidedNormal = mpSubMesh->GetOneSidedNormal();

		mpMaterialManager = apMaterialManager;

		mbGraphicsUpdated = false;

		if(mpMeshEntity->GetMesh()->GetSkeleton())
		{
			mpDynVtxBuffer = mpSubMesh->GetVertexBuffer()->CreateCopy(eVertexBufferType_Hardware,eVertexBufferUsageType_Dynamic,eFlagBit_All);
			mvDynTriangles = *mpSubMesh->GetTriangleVecPtr();
		}
		else
		{
			mpDynVtxBuffer = NULL;
		}

		mpLocalNode = NULL;

		mpEntityCallback = hplNew( cSubMeshEntityBodyUpdate, () );
		mbUpdateBody = false;

		mpMaterial = NULL;

		mpUserData = NULL;

		//This is used to see if null should be returned.
		// 0 = no check made, test if matrix is identity
		// -1 = Matrix was not identity
		// 1 = matrix was identiy
		mlStaticNullMatrixCount =0;

		mlSkinningWarnings=0;
	}

	cSubMeshEntity::~cSubMeshEntity()
	{
		hplDelete(mpEntityCallback);

		if(mpDynVtxBuffer) hplDelete(mpDynVtxBuffer);

		/* Clear any custom textures here*/	
		if(mpMaterial) mpMaterialManager->Destroy(mpMaterial);
	}

	//-----------------------------------------------------------------------

	//////////////////////////////////////////////////////////////////////////
	// BODY CALLBACK
	//////////////////////////////////////////////////////////////////////////
	
	//-----------------------------------------------------------------------
	
	void cSubMeshEntityBodyUpdate::OnTransformUpdate(iEntity3D* apEntity)
	{
		/*cSubMeshEntity *pSubEntity = static_cast<cSubMeshEntity*>(apEntity);

		if(pSubEntity->GetBody())
		{
			if(apEntity->GetWorldMatrix() != pSubEntity->GetBody()->GetLocalMatrix())
			{
				Log("Setting matrix on %s from\n",pSubEntity->GetBody()->GetName().c_str());
				Log("  %s\n",apEntity->GetWorldMatrix().ToString().c_str());
				Log("  %s\n",pSubEntity->GetBody()->GetLocalMatrix().ToString().c_str());

				pSubEntity->GetBody()->SetMatrix(apEntity->GetWorldMatrix());
			}
		}*/
	}
	
	//-----------------------------------------------------------------------

	//////////////////////////////////////////////////////////////////////////
	// PUBLIC METHODS
	//////////////////////////////////////////////////////////////////////////

	//-----------------------------------------------------------------------

	void cSubMeshEntity::UpdateLogic(float afTimeStep)
	{
		
	}

	//-----------------------------------------------------------------------


	cMaterial* cSubMeshEntity::GetMaterial()
	{
		if(mpMaterial==NULL && mpSubMesh->GetMaterial()==NULL)
		{
			//Error("Materials for sub entity %s are NULL!\n",GetName().c_str());
		}

		if(mpMaterial) 
			return mpMaterial;
		else 
			return mpSubMesh->GetMaterial();
	}

	//-----------------------------------------------------------------------

	// Set Src as private variable to give this a little boost! Or?
	static inline void MatrixFloatTransformSet(float *pDest, const cMatrixf &a_mtxA, const float* pSrc, const float fWeight)
	{
		pDest[0] = ( a_mtxA.m[0][0] * pSrc[0] + a_mtxA.m[0][1] * pSrc[1] + a_mtxA.m[0][2] * pSrc[2] + a_mtxA.m[0][3] ) * fWeight;
		pDest[1] = ( a_mtxA.m[1][0] * pSrc[0] + a_mtxA.m[1][1] * pSrc[1] + a_mtxA.m[1][2] * pSrc[2] + a_mtxA.m[1][3] ) * fWeight;
		pDest[2] = ( a_mtxA.m[2][0] * pSrc[0] + a_mtxA.m[2][1] * pSrc[1] + a_mtxA.m[2][2] * pSrc[2] + a_mtxA.m[2][3] ) * fWeight;
	}

	static inline void MatrixFloatRotateSet(float *pDest, const cMatrixf &a_mtxA, const float* pSrc, const float fWeight)
	{
		pDest[0] = ( a_mtxA.m[0][0] * pSrc[0] + a_mtxA.m[0][1] * pSrc[1] + a_mtxA.m[0][2] * pSrc[2] ) * fWeight;
		pDest[1] = ( a_mtxA.m[1][0] * pSrc[0] + a_mtxA.m[1][1] * pSrc[1] + a_mtxA.m[1][2] * pSrc[2] ) * fWeight;
		pDest[2] = ( a_mtxA.m[2][0] * pSrc[0] + a_mtxA.m[2][1] * pSrc[1] + a_mtxA.m[2][2] * pSrc[2] ) * fWeight;
	}

	//-----------------------------------------------------------------------

	// Set Src as private variable to give this a little boost!Or?
	static inline void MatrixFloatTransformAdd(float *pDest, const cMatrixf &a_mtxA, const float* pSrc, const float fWeight)
	{
		pDest[0] += ( a_mtxA.m[0][0] * pSrc[0] + a_mtxA.m[0][1] * pSrc[1] + a_mtxA.m[0][2] * pSrc[2] + a_mtxA.m[0][3] ) * fWeight;
		pDest[1] += ( a_mtxA.m[1][0] * pSrc[0] + a_mtxA.m[1][1] * pSrc[1] + a_mtxA.m[1][2] * pSrc[2] + a_mtxA.m[1][3] ) * fWeight;
		pDest[2] += ( a_mtxA.m[2][0] * pSrc[0] + a_mtxA.m[2][1] * pSrc[1] + a_mtxA.m[2][2] * pSrc[2] + a_mtxA.m[2][3] ) * fWeight;
	}

	static inline void MatrixFloatRotateAdd(float *pDest, const cMatrixf &a_mtxA, const float* pSrc, const float fWeight)
	{
		pDest[0] += ( a_mtxA.m[0][0] * pSrc[0] + a_mtxA.m[0][1] * pSrc[1] + a_mtxA.m[0][2] * pSrc[2] ) * fWeight;
		pDest[1] += ( a_mtxA.m[1][0] * pSrc[0] + a_mtxA.m[1][1] * pSrc[1] + a_mtxA.m[1][2] * pSrc[2] ) * fWeight;
		pDest[2] += ( a_mtxA.m[2][0] * pSrc[0] + a_mtxA.m[2][1] * pSrc[1] + a_mtxA.m[2][2] * pSrc[2] ) * fWeight;
	}

	//-----------------------------------------------------------------------

	void cSubMeshEntity::UpdateGraphicsForFrame(float afFrameTime)
	{
		////////////////////////////////////
		//Update things in parent first.
		mpMeshEntity->UpdateGraphicsForFrame(afFrameTime);

		////////////////////////////////////
		// If it has dynamic mesh, update it.
		if (mpDynVtxBuffer)
		{
			if (mpMeshEntity->mbSkeletonPhysicsSleeping && mbGraphicsUpdated)
			{
				return;
			}

			mbGraphicsUpdated = true;

			////////////////////////////////////
			// Get vertex buffer
			iVertexBuffer* pBindVtxBuffer = mpSubMesh->GetVertexBuffer();

			if (pBindVtxBuffer == NULL)
			{
				ShowSkinningWarning(eSkinningWarning_NoBindBuffer);
				return;
			}

			////////////////////////////////////
			// Get vertex data
			const float* pBindPos		= pBindVtxBuffer->GetFloatArray(eVertexBufferElement_Position);
			const float* pBindNormal	= pBindVtxBuffer->GetFloatArray(eVertexBufferElement_Normal);
			const float* pBindTangent	= pBindVtxBuffer->GetFloatArray(eVertexBufferElement_Texture1Tangent);

			float* pSkinPos				= mpDynVtxBuffer->GetFloatArray(eVertexBufferElement_Position);
			float* pSkinNormal			= mpDynVtxBuffer->GetFloatArray(eVertexBufferElement_Normal);
			float* pSkinTangent			= mpDynVtxBuffer->GetFloatArray(eVertexBufferElement_Texture1Tangent);

			if (pBindPos == NULL || pBindNormal == NULL || pBindTangent == NULL || pSkinPos == NULL ||
				pSkinNormal == NULL || pSkinTangent == NULL)
			{
				ShowSkinningWarning(eSkinningWarning_MissingVertexData);
				return;
			}

			////////////////////////////////////
			// Get vertex weight & bones
			const float* pWeights = mpSubMesh->mpVertexWeights;
			const unsigned char* pBones = mpSubMesh->mpVertexBones;

			if (pWeights == NULL || pBones == NULL)
			{
				ShowSkinningWarning(eSkinningWarning_MissingSkinData);
				return;
			}

			////////////////////////////////////
			// Get vertex num
			const int lBindVtxNum = pBindVtxBuffer->GetVertexNum();
			const int lSkinVtxNum = mpDynVtxBuffer->GetVertexNum();

			const int lBindPosStride = pBindVtxBuffer->GetElementNum(eVertexBufferElement_Position);
			const int lSkinPosStride = mpDynVtxBuffer->GetElementNum(eVertexBufferElement_Position);

			if (lBindVtxNum != lSkinVtxNum || lBindPosStride != lSkinPosStride)
			{
				ShowSkinningWarning(eSkinningWarning_BufferMismatch);
				return;
			}

			const int lBoneMatrixNum = (int)mpMeshEntity->mvBoneMatrices.size();

			////////////////////////////////////
			// Go through Skin Vtx
			for (int lVtx = 0; lVtx < lSkinVtxNum; ++lVtx)
			{
				const float* pCurrentBindPos = pBindPos + lVtx * lBindPosStride;
				const float* pCurrentBindNormal = pBindNormal + lVtx * 3;
				const float* pCurrentBindTangent = pBindTangent + lVtx * 4;

				float* pCurrentSkinPos = pSkinPos + lVtx * lSkinPosStride;
				float* pCurrentSkinNormal = pSkinNormal + lVtx * 3;
				float* pCurrentSkinTangent = pSkinTangent + lVtx * 4;

				const float* pVertexWeights = pWeights + lVtx * 4;
				const unsigned char* pVertexBones = pBones + lVtx * 4;

				bool bInitialized = false;

				for (int lInf = 0; lInf < 4; ++lInf)
				{
					const float fWeight = pVertexWeights[lInf];

					if (fWeight != fWeight)
					{
						ShowSkinningWarning(eSkinningWarning_InvalidWeight);
						continue;
					}

					if (fWeight == 0.0f)
					{
						break;
					}

					if (fWeight < 0.0f)
					{
						ShowSkinningWarning(eSkinningWarning_NegativeWeight);
						continue;
					}

					const int lBoneIdx = (int)pVertexBones[lInf];

					if (lBoneIdx < 0 || lBoneIdx >= lBoneMatrixNum)
					{
						ShowSkinningWarning(eSkinningWarning_InvalidBone);
						continue;
					}

					const cMatrixf& mtxTransform = mpMeshEntity->mvBoneMatrices[lBoneIdx];

					if (bInitialized == false)
					{
						MatrixFloatTransformSet(pCurrentSkinPos, mtxTransform, pCurrentBindPos, fWeight);
						MatrixFloatRotateSet(pCurrentSkinNormal, mtxTransform, pCurrentBindNormal, fWeight);
						MatrixFloatRotateSet(pCurrentSkinTangent, mtxTransform, pCurrentBindTangent, fWeight);

						bInitialized = true;
					}
					else
					{
						MatrixFloatTransformAdd(pCurrentSkinPos,mtxTransform,pCurrentBindPos,fWeight);
						MatrixFloatRotateAdd(pCurrentSkinNormal,mtxTransform,pCurrentBindNormal,fWeight);
						MatrixFloatRotateAdd(pCurrentSkinTangent,mtxTransform,pCurrentBindTangent,fWeight);
					}
				}

				// No weight, or every bone index was invalid.
				// Preserve the original bind-pose data.
				if (bInitialized == false)
				{
					for (int i = 0; i < lSkinPosStride; ++i)
					{
						pCurrentSkinPos[i] = pCurrentBindPos[i];
					}

					pCurrentSkinNormal[0] = pCurrentBindNormal[0];
					pCurrentSkinNormal[1] = pCurrentBindNormal[1];
					pCurrentSkinNormal[2] = pCurrentBindNormal[2];

					pCurrentSkinTangent[0] = pCurrentBindTangent[0];
					pCurrentSkinTangent[1] = pCurrentBindTangent[1];
					pCurrentSkinTangent[2] = pCurrentBindTangent[2];
					pCurrentSkinTangent[3] = pCurrentBindTangent[3];
				}
			}

			mpDynVtxBuffer->UpdateData(eVertexElementFlag_Position | eVertexElementFlag_Normal | eVertexElementFlag_Texture1, false);
		}
	}

	//-----------------------------------------------------------------------


	iVertexBuffer* cSubMeshEntity::GetVertexBuffer()
	{
		if(mpDynVtxBuffer)
		{
			return mpDynVtxBuffer;
		}
		else
		{
			return mpSubMesh->GetVertexBuffer();
		}
	}

	//-----------------------------------------------------------------------


	cBoundingVolume* cSubMeshEntity::GetBoundingVolume()
	{
		if(mpMeshEntity->GetMesh()->GetSkeleton())
		{
			return mpMeshEntity->GetBoundingVolume();
		}	
		else
		{
			if(mbUpdateBoundingVolume)
			{
				mBoundingVolume.SetTransform(GetWorldMatrix());
				mbUpdateBoundingVolume = false;
			}

			return &mBoundingVolume;
		}
	}

	//-----------------------------------------------------------------------


	int cSubMeshEntity::GetMatrixUpdateCount()
	{
		return GetTransformUpdateCount();
	}

	//-----------------------------------------------------------------------

	cMatrixf* cSubMeshEntity::GetModelMatrix(cFrustum *apFrustum)
	{
		////////////////////////
		// Static entity
		if(IsStatic() && mlStaticNullMatrixCount>=0)
		{
			if(mlStaticNullMatrixCount==0)
			{
				if(GetWorldMatrix() == cMatrixf::Identity) 	mlStaticNullMatrixCount = 1;
				else										mlStaticNullMatrixCount = -1;

				if(mlStaticNullMatrixCount == 1)return NULL;
				else							return &GetWorldMatrix();
					
			}
			else
			{
				return NULL;
			}
		}
		////////////////////////
		// Dynamic
		else
		{
			return &GetWorldMatrix();
		}
	}

	//-----------------------------------------------------------------------

	void cSubMeshEntity::SetLocalNode(cNode3D *apNode)
	{
		mpLocalNode = apNode;

		mpLocalNode->AddEntity(this);
	}

	//-----------------------------------------------------------------------

	cNode3D* cSubMeshEntity::GetLocalNode()
	{
		return mpLocalNode;
	}

	//-----------------------------------------------------------------------

	void cSubMeshEntity::SetUpdateBody(bool abX)
	{
		mbUpdateBody = abX;

		/*if(mbUpdateBody)
		{
			AddCallback(mpEntityCallback);
		}
		else
		{
			RemoveCallback(mpEntityCallback);
		}*/
	}
	
	bool cSubMeshEntity::GetUpdateBody()
	{
		return mbUpdateBody;
	}

	//-----------------------------------------------------------------------

	cTriangleData& cSubMeshEntity::GetTriangle(int alIndex)
	{ 
		if(mpDynVtxBuffer)
			return mvDynTriangles[alIndex];
		else
			return (*mpSubMesh->GetTriangleVecPtr())[alIndex];
	}
	int cSubMeshEntity::GetTriangleNum()
	{ 
		if(mpDynVtxBuffer)
			return (int)mvDynTriangles.size();
		else
			return (int)mpSubMesh->GetTriangleVecPtr()->size();
	}

	tTriangleDataVec* cSubMeshEntity::GetTriangleVecPtr()
	{ 
		if(mpDynVtxBuffer)
			return &mvDynTriangles;
		else
			return mpSubMesh->GetTriangleVecPtr();
	}
	
	//-----------------------------------------------------------------------
	
	void cSubMeshEntity::SetCustomMaterial(cMaterial *apMaterial, bool abDestroyOldCustom)
	{
		if(abDestroyOldCustom)
		{
			if(mpMaterial) mpMaterialManager->Destroy(mpMaterial);
		}

        mpMaterial = apMaterial;
	}
	
	//-----------------------------------------------------------------------
	
	//////////////////////////////////////////////////////////////////////////
	// PRIVATE METHODS
	//////////////////////////////////////////////////////////////////////////

	//-----------------------------------------------------------------------

	void cSubMeshEntity::OnTransformUpdated()
	{
		mpMeshEntity->mbUpdateBoundingVolume = true;
	}

	//-----------------------------------------------------------------------

	void cSubMeshEntity::ShowSkinningWarning(eSkinningWarning aWarning)
	{
		if (aWarning < 0 || aWarning >= eSkinningWarning_LastEnum)
		{
			return;
		}

		const unsigned int lWarningFlag = 1u << (unsigned int)aWarning;

		// Show once only
		if (mlSkinningWarnings & lWarningFlag)
		{ 
			return;
		}

		mlSkinningWarnings |= lWarningFlag;

		const char* pSubMeshName = mpSubMesh ? mpSubMesh->GetName().c_str() : "NULL";

		switch (aWarning)
		{
		case eSkinningWarning_NoBindBuffer:
			Warning("Submesh '%s' has no bind vertex buffer.\n",pSubMeshName);
			break;

		case eSkinningWarning_MissingVertexData:
			Warning("Submesh '%s' is missing required vertex data.\n",pSubMeshName);
			break;

		case eSkinningWarning_MissingSkinData:
			Warning("Submesh '%s' has no vertex skinning data.\n",pSubMeshName);
			break;

		case eSkinningWarning_BufferMismatch:
			Warning("Submesh '%s' has incompatible bind and dynamic vertex buffers.\n",pSubMeshName);
			break;

		case eSkinningWarning_NegativeWeight:
			Warning("Submesh '%s' contains one or more negative bone weights.\n",pSubMeshName);
			break;

		case eSkinningWarning_InvalidBone:
			Warning("Submesh '%s' contains one or more invalid bone indices.\n",pSubMeshName);
			break;

		case eSkinningWarning_InvalidWeight:
			Warning("Submesh '%s' contains one or more invalid bone weights.\n",pSubMeshName);
			break;

		default:
			break;
		}
	}

}
