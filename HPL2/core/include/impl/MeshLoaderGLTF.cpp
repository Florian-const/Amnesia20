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

#include "impl/MeshLoaderGLTF.h"
#include "impl/MeshLoaderMSH.h"

#include "system/LowLevelSystem.h"
#include "system/String.h"
#include "system/Platform.h"

#include "resources/Resources.h"
#include "resources/MeshManager.h"
#include "resources/MaterialManager.h"

#include "graphics/Mesh.h"
#include "graphics/SubMesh.h"
#include "graphics/Material.h"
#include "graphics/LowLevelGraphics.h"
#include "graphics/VertexBuffer.h"
#include "graphics/Bone.h"
#include "graphics/Skeleton.h"
#include "graphics/Animation.h"
#include "graphics/AnimationTrack.h"

#include "scene/Node3D.h"
#include "math/Math.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <map>
#include <set>
#include <string>
#include <vector>

#define CGLTF_IMPLEMENTATION
#include "impl/cgltf.h"

#ifndef HPL_GLTF_REVERSE_WINDING
    #define HPL_GLTF_REVERSE_WINDING 1
#endif

namespace hpl {

    //-----------------------------------------------------------------------

    //////////////////////////////////////////////////////////////////////////
    // GLTF DOCUMENT
    //////////////////////////////////////////////////////////////////////////

    //-----------------------------------------------------------------------

    cGLTFDocument::cGLTFDocument()
    {
        mpData = NULL;
    }

    //-----------------------------------------------------------------------

    cGLTFDocument::~cGLTFDocument()
    {
        if (mpData)
            cgltf_free(mpData);
    }

    //-----------------------------------------------------------------------

    //////////////////////////////////////////////////////////////////////////
    // PUBLIC METHODS
    //////////////////////////////////////////////////////////////////////////

    //-----------------------------------------------------------------------

    bool cGLTFDocument::Open(const tWString& asFile)
    {
        const tString sFile = cString::To8Char(asFile);
        cgltf_options Options = {};
        cgltf_result Result = cgltf_parse_file(&Options, sFile.c_str(), &mpData);
        if (Result != cgltf_result_success || mpData == NULL)
        {
            Error("glTF: Cannot parse '%s' (cgltf code %d).\n", sFile.c_str(), int(Result));
            return false;
        }
        Result = cgltf_load_buffers(&Options, mpData, sFile.c_str());
        if (Result != cgltf_result_success)
        {
            Error("glTF: Cannot load buffers for '%s' (cgltf code %d).\n", sFile.c_str(), int(Result));
            return false;
        }
        Result = cgltf_validate(mpData);
        if (Result != cgltf_result_success)
        {
            Error("glTF: Invalid glTF data in '%s' (cgltf code %d).\n", sFile.c_str(), int(Result));
            return false;
        }
        return true;
    }

    //-----------------------------------------------------------------------

    //////////////////////////////////////////////////////////////////////////
    // NODE POSE
    //////////////////////////////////////////////////////////////////////////

    //-----------------------------------------------------------------------

    cNodePose::cNodePose(const cgltf_node* apNode)
    {
        for (int i = 0; i != 3; ++i)
        {
            mfT[i] = apNode->has_translation ? apNode->translation[i] : 0.0f;
            mfS[i] = apNode->has_scale ? apNode->scale[i] : 1.0f;
        }
        for (int i = 0; i != 4; ++i)
            mfR[i] = apNode->has_rotation ? apNode->rotation[i] : (i == 3 ? 1.0f : 0.0f);
    }

    //-----------------------------------------------------------------------

    //////////////////////////////////////////////////////////////////////////
    // NODE CHANNELS
    //////////////////////////////////////////////////////////////////////////

    //-----------------------------------------------------------------------

    cNodeChannels::cNodeChannels()
    {
        mpTranslation   = NULL;
        mpRotation      = NULL;
        mpScale         = NULL;
    }

    //-----------------------------------------------------------------------

    //////////////////////////////////////////////////////////////////////////
    // INFLUENCE
    //////////////////////////////////////////////////////////////////////////

    //-----------------------------------------------------------------------

    bool cInfluence::operator<(const cInfluence& other) const
    {
        return mfWeight > other.mfWeight;
    }

    //-----------------------------------------------------------------------

    //////////////////////////////////////////////////////////////////////////
    // STATIC FUNCTIONS
    //////////////////////////////////////////////////////////////////////////

    //------------------------------------------------------------------------

    static tString GetNodeName(const cgltf_data* apData, const cgltf_node* apNode)
    {
        if (apNode->name && apNode->name[0])
            return tString(apNode->name);

        char sIndex[32];
        std::sprintf(sIndex, "Node_%u", (unsigned int)cgltf_node_index(apData, apNode));

        return sIndex;
    }
    
    //------------------------------------------------------------------------

    static tString GetPrimitiveName(const cgltf_data* apData, const cgltf_node* apNode,
        size_t alPrimitive)
    {
        char sIndex[32];
        std::sprintf(sIndex, "__primitive_%u", (unsigned int)alPrimitive);
        return GetNodeName(apData, apNode) + sIndex;
    }

    //------------------------------------------------------------------------

    static cMatrixf ToEngineMatrix(const cgltf_float* a)
    {
        return cMatrixf(a[0], a[4], a[8],  a[12],
                        a[1], a[5], a[9],  a[13],
                        a[2], a[6], a[10], a[14],
                        a[3], a[7], a[11], a[15]);
    }

    //------------------------------------------------------------------------

    static cMatrixf LocalMatrix(const cgltf_node* apNode)
    {
        cgltf_float a[16];
        cgltf_node_transform_local(apNode, a);
        return ToEngineMatrix(a);
    }

    //------------------------------------------------------------------------

    static cMatrixf WorldMatrix(const cgltf_node* apNode)
    {
        cgltf_float a[16];
        cgltf_node_transform_world(apNode, a);
        return ToEngineMatrix(a);
    }

    //------------------------------------------------------------------------

    static cQuaternion ToQuaternion(const float* r)
    {
        cQuaternion q(r[3], r[0], r[1], r[2]);
        q.Normalize();
        return q;
    }

    //------------------------------------------------------------------------

    static const cgltf_accessor* GetAttribute(const cgltf_primitive* apPrimitive, cgltf_attribute_type aType, int alIndex = 0)
    {
        return cgltf_find_accessor(apPrimitive, aType, alIndex);
    }

    //------------------------------------------------------------------------

    static bool GetFloat(const cgltf_accessor* apAccessor, size_t alIndex, float* apOut, size_t alComponents)
    {
        if (apAccessor == NULL || alIndex >= apAccessor->count || cgltf_num_components(apAccessor->type) != alComponents)
            return false;
        
        return (cgltf_accessor_read_float(apAccessor, alIndex, apOut, alComponents) != 0);
    }

    //------------------------------------------------------------------------

    static bool GetUnsigned4(const cgltf_accessor* apAccessor, size_t alIndex, cgltf_uint* apOut)
    {
        return (apAccessor && alIndex < apAccessor->count && apAccessor->type == cgltf_type_vec4 && cgltf_accessor_read_uint(apAccessor, alIndex, apOut, 4) != 0);
    }

    //------------------------------------------------------------------------

    static bool HasGltfAccessorValidCount(const cgltf_accessor* apAccessor, size_t alCount, cgltf_type aType)
    {
        return (!apAccessor || (apAccessor->count == alCount && apAccessor->type == aType));
    }

    //------------------------------------------------------------------------
    
    static tString GetGltfMaterialSource(const cgltf_material* apMaterial, size_t alIndex)
    {
        if (!apMaterial) 
            return "";

        if (apMaterial->has_pbr_metallic_roughness)
        {
            const cgltf_texture* pTex = apMaterial->pbr_metallic_roughness.base_color_texture.texture;

            if (pTex && pTex->image && pTex->image->uri && pTex->image->uri[0] && std::strncmp(pTex->image->uri, "data:", 5) != 0)
            {
                tString sUri = pTex->image->uri;
                const size_t lEnd = sUri.find_first_of("?#");

                if (lEnd != tString::npos) 
                    sUri.resize(lEnd);

                if (sUri.find('%') == tString::npos && sUri.find("://") == tString::npos)
                    return sUri;
            }
        }
        
        if (apMaterial->name && apMaterial->name[0]) 
            return tString(apMaterial->name) + ".mat";

        char sIndex[32];
        std::sprintf(sIndex, "Material_%u.mat", (unsigned int)alIndex);

        return sIndex;
    }

    //------------------------------------------------------------------------

    static void MarkGlftSceneNodes(const cgltf_node* apNode, tGLTFNodeSet& aNodes)
    {
        if (!apNode || !aNodes.insert(apNode).second) 
            return;

        for (size_t i = 0; i < apNode->children_count; ++i)
            MarkGlftSceneNodes(apNode->children[i], aNodes);
    }

    //------------------------------------------------------------------------

    static void CreateGlftBones(const cgltf_data* apData, const cgltf_node* apNode, cBone* apParent, cNodeMapping& aMapping)
    {
        cBone* pBone = apParent->CreateChildBone(GetNodeName(apData, apNode), GetNodeName(apData, apNode));
        
        pBone->SetTransform(LocalMatrix(apNode));
        
        aMapping.mvBones[apNode] = pBone;
        
        for (size_t i = 0; i < apNode->children_count; ++i)
        {
            CreateGlftBones(apData, apNode->children[i], pBone, aMapping);
        }
    }

    //------------------------------------------------------------------------

    static bool ApplyInverseBindMatrices(const cgltf_data* apData, cNodeMapping& aMapping)
    {
        tGLTFNodeMatrixMap worldBinds;
        tGLTFNodeFloatVecMap seenIBMs;

        for (size_t i = 0; i < apData->nodes_count; ++i)
            worldBinds[&apData->nodes[i]] = WorldMatrix(&apData->nodes[i]);

        for (size_t lSkinIdx = 0; lSkinIdx < apData->skins_count; ++lSkinIdx)
        {
            const cgltf_skin& skin = apData->skins[lSkinIdx];

            if (!skin.joints_count) 
                continue;

            const cgltf_accessor* pIBM = skin.inverse_bind_matrices;

            if (pIBM && (pIBM->type != cgltf_type_mat4 || pIBM->count != skin.joints_count))
            {
                Error("glTF: Skin %u has invalid inverseBindMatrices.\n", (unsigned)lSkinIdx);
                return false;
            }

            for (size_t j = 0; j < skin.joints_count; ++j)
            {
                const cgltf_node* pNode = skin.joints[j];

                if (!pNode || aMapping.mvBones.find(pNode) == aMapping.mvBones.end())
                    return false;

                aMapping.mvBones[pNode]->SetValue(1);

                if (!pIBM) 
                    continue;

                float vA[16] = {};

                if (!GetFloat(pIBM, j, vA, 16))
                    return false;

                tGLTFNodeFloatVecMapConstIt it = seenIBMs.find(pNode);

                if (it != seenIBMs.end())
                {
                    for (int k = 0; k < 16; ++k)
                    {
                        if (cMath::Abs(it->second[k] - vA[k]) > kEpsilonf)
                        {
                            Error("glTF: Joint '%s' has incompatible bind matrices across skins.\n", GetNodeName(apData, pNode).c_str());
                            return false;
                        }
                    }
                }
                else
                {
                    seenIBMs[pNode] = tFloatVec(vA, vA + 16);
                    worldBinds[pNode] = cMath::MatrixInverse(ToEngineMatrix(vA));
                }
            }
        }

        for (size_t i = 0; i < apData->nodes_count; ++i)
        {
            const cgltf_node* pNode = &apData->nodes[i];
            
            cMatrixf mtxParent = cMatrixf::Identity;
            
            if (pNode->parent)
            {
                mtxParent = worldBinds[pNode->parent];
            }

            aMapping.mvBones[pNode]->SetTransform(cMath::MatrixMul(cMath::MatrixInverse(mtxParent), worldBinds[pNode]));
        }
        return true;
    }

    //------------------------------------------------------------------------

    static void CreateGltfSceneNodes(const cgltf_data* apData, const cgltf_node* apNode, cMesh* apMesh, cNode3D* apParent, cNodeMapping& aMapping)
    {
        const tString sName = GetNodeName(apData, apNode);

        cNode3D* pNode = apParent->CreateChild(sName);

        apMesh->AddNode(pNode);

        aMapping.mvNodeIndices[apNode] = apMesh->GetNodeNum() - 1;

        pNode->SetMatrix(LocalMatrix(apNode));
        const tStringVec& vNames = aMapping.mvPrimitiveNames[apNode];

        if (vNames.size() == 1 && !vNames[0].empty())
        {
            pNode->SetCustomFlags(1);
        }
        else
        {
            pNode->SetCustomFlags(0);
        }

        if (apNode->mesh && apNode->mesh->primitives_count > 1)
        {
            for (size_t i = 0; i < vNames.size(); ++i)
            {
                if (vNames[i].empty()) 
                    continue;

                cNode3D* pPrimitiveNode = pNode->CreateChild(vNames[i]);

                apMesh->AddNode(pPrimitiveNode);

                pPrimitiveNode->SetMatrix(cMatrixf::Identity);
                pPrimitiveNode->SetCustomFlags(1);
            }
        }
        
        for (size_t i = 0; i < apNode->children_count; ++i)
        {
            CreateGltfSceneNodes(apData, apNode->children[i], apMesh, pNode, aMapping);
        }
    }

    //------------------------------------------------------------------------

    static bool IsGltfNodeCollider(const cgltf_node* apNode, bool& abCharacter, bool& abMesh, eCollideShapeType& aType)
    {
        if (!apNode->name) 
            return false;

        const tString sName = cString::ToLowerCase(tString(apNode->name));
        tString sShape;

        if (sName.find("_collider_") == 0)
        {
            abCharacter = false;
            sShape = sName.substr(10);
        }
        else if (sName.find("_charcollider_") == 0)
        {
            abCharacter = true;
            sShape = sName.substr(14);
        }
        else
        {
            return false;
        }

        abMesh = sShape.find("mesh") == 0;
        
            aType = eCollideShapeType_Box;

        if (sShape.find("sphere") == 0)
        {
            aType = eCollideShapeType_Sphere;
        }
        else if (sShape.find("capsule") == 0)
        {
            aType = eCollideShapeType_Capsule;
        }
        else if (sShape.find("cylinder") == 0)
        {
            aType = eCollideShapeType_Cylinder;
        }
        else if (sShape.find("box") != 0 && !abMesh)
        {
            Warning("glTF: Unknown collider type '%s'.\n", sShape.c_str());
            return false;
        }

        return true;
    }

    //------------------------------------------------------------------------

    static bool CreateDeferredCollider(const cgltf_node* apNode, const cgltf_accessor* apPositions, bool abCharacter, eCollideShapeType aType, cDeferredCollider& aResult)
    {
        float vLo[3] = 
        { 
            1e30f,
            1e30f,
            1e30f 
        }
        ;
        float vHi[3] = 
        { 
            -1e30f,
            -1e30f,
            -1e30f 
        };

        for (size_t i = 0; i < apPositions->count; ++i)
        {
            float vP[3];

            if (!GetFloat(apPositions, i, vP, 3))
                return false;

            for (int k = 0; k < 3; ++k)
            {
                vLo[k] = cMath::Min(vLo[k], vP[k]);
                vHi[k] = cMath::Max(vHi[k], vP[k]);
            }
        }

        float vM[16];
        cgltf_node_transform_world(apNode, vM);
        
        float vS[3] = {};

        for (int k = 0; k < 3; ++k)
        {
            vS[k] = std::sqrt(vM[k * 4] * vM[k * 4] + vM[k * 4 + 1] * vM[k * 4 + 1] + vM[k * 4 + 2] * vM[k * 4 + 2]);
            
            if (vS[k] < 1e-7f) 
                return false;
        }

        const float vCenter[3] = 
        { 
            (vLo[0] + vHi[0]) * 0.5f,
            (vLo[1] + vHi[1]) * 0.5f,
            (vLo[2] + vHi[2]) * 0.5f 
        };

        const cVector3f vWorldCenter(   vM[0] * vCenter[0] + vM[4] * vCenter[1] + vM[8] * vCenter[2] + vM[12],
                                        vM[1] * vCenter[0] + vM[5] * vCenter[1] + vM[9] * vCenter[2] + vM[13],
                                        vM[2] * vCenter[0] + vM[6] * vCenter[1] + vM[10] * vCenter[2] + vM[14]  );
        
        
        for (int k = 0; k < 3; ++k)
        {
            for (int q = 0; q < 3; ++q) 
                vM[k * 4 + q] /= vS[k];
        }

        aResult.mpNode = apNode;
        aResult.mCollider.mType = aType;
        aResult.mCollider.mbCharCollider = abCharacter;
        aResult.mCollider.m_mtxOffset = ToEngineMatrix(vM);
        aResult.mCollider.m_mtxOffset.SetTranslation(vWorldCenter);

        cVector3f vSize((vHi[0] - vLo[0]) * vS[0],
                        (vHi[1] - vLo[1]) * vS[1],
                        (vHi[2] - vLo[2]) * vS[2]);

        if (aType == eCollideShapeType_Sphere) vSize *= cVector3f(0.5f);
        {
            if (aType == eCollideShapeType_Capsule || aType == eCollideShapeType_Cylinder)
            {
                vSize.x *= 0.5f;
                aResult.mCollider.m_mtxOffset = cMath::MatrixMul(aResult.mCollider.m_mtxOffset, cMath::MatrixRotateZ(cMath::ToRad(90)));
            }
        }

        aResult.mCollider.mvSize = vSize;

        return true;
    }

    //------------------------------------------------------------------------

    static bool CreateGltfIndicesAndNormals(const cgltf_primitive* apPrimitive, const cgltf_accessor* apPos, cPreparedMesh& aOut)
    {
        const size_t vCount = apPos->count;
        size_t lCount = vCount;
        
        if (apPrimitive->indices)
        {
            lCount = apPrimitive->indices->count;
        }

        if (lCount % 3 != 0 || vCount > (size_t)INT_MAX || lCount > (size_t)INT_MAX) 
            return false;

        aOut.mvIndices.reserve(lCount);

        for (size_t i = 0; i < lCount; ++i)
        {
            size_t lIdx = i;

            if (apPrimitive->indices)
                lIdx = cgltf_accessor_read_index(apPrimitive->indices, i);

            if (lIdx >= vCount) 
                return false;

            aOut.mvIndices.push_back((unsigned int)lIdx);
        }

        if (GetAttribute(apPrimitive, cgltf_attribute_type_normal, 0))
            return true;

        aOut.mvNormals.assign(vCount * 3, 0.0f);

        for (size_t i = 0; i < aOut.mvIndices.size(); i += 3)
        {
            float vA[3]; 
            float vB[3]; 
            float vC[3];

            if (!GetFloat(apPos, aOut.mvIndices[i], vA, 3) || !GetFloat(apPos, aOut.mvIndices[i + 1], vB, 3) || !GetFloat(apPos, aOut.mvIndices[i + 2], vC, 3))
                return false;

            const float fUx = vB[0] - vA[0];
            const float fUy = vB[1] - vA[1]; 
            const float fUz = vB[2] - vA[2];
            const float fVx = vC[0] - vA[0]; 
            const float fVy = vC[1] - vA[1]; 
            const float fVz = vC[2] - vA[2];

            const float vN[3] = 
            {   
                fUy * fVz - fUz * fVy, 
                fUz * fVx - fUx * fVz, 
                fUx * fVy - fUy * fVx 
            };

            for (int k = 0; k != 3; ++k)
            {
                for (int q = 0; q != 3; ++q)
                    aOut.mvNormals[aOut.mvIndices[i + k] * 3 + q] += vN[q];
            }
        }

        for (size_t i = 0; i < vCount; ++i)
        {
            float* pN = &aOut.mvNormals[i * 3];
            float fLen = std::sqrt(pN[0] * pN[0] + pN[1] * pN[1] + pN[2] * pN[2]);

            if (fLen > kEpsilonf * kEpsilonf)
            {
                for (int j = 0; j < 3; ++j) 
                    pN[j] /= fLen;
            }
            else 
            { 
                pN[0] = 0.0f; 
                pN[1] = 1.0f; 
                pN[2] = 0.0f; 
            }
        }
        return true;
    }

    //------------------------------------------------------------------------

    static bool SampleGltfAnimChannel(const cgltf_animation_channel* apChannel, float afTime, float* apValue, int alComponents)
    {
        const cgltf_animation_sampler* pSampler = apChannel->sampler;

        if (!pSampler || !pSampler->input || !pSampler->output || pSampler->input->count == 0) 
            return false;

        const size_t lN = pSampler->input->count;

        const bool bCubic = (pSampler->interpolation == cgltf_interpolation_type_cubic_spline);

        if (pSampler->output->count != lN * (bCubic ? 3u : 1u)) 
            return false;

        size_t lLo = 0; 
        size_t lHi = lN - 1;

        while (lLo < lHi)
        {
            size_t lMid = lLo + (lHi - lLo) / 2;
            float fT[1];

            if (!GetFloat(pSampler->input, lMid, fT, 1))
                return false;

            if (fT[0] < afTime)
            {
                lLo = lMid + 1;
            }
            else
            {
                lHi = lMid;
            }
        }

        float fNext[1];

        if (!GetFloat(pSampler->input, lLo, fNext, 1))
            return false;

        const size_t lA = (lLo > 0 && fNext[0] > afTime) ? lLo - 1 : lLo;
        const size_t lB = (lA + 1 < lN) ? lA + 1 : lA;

        float fStart[1]; 
        float fEnd[1];

        if (!GetFloat(pSampler->input, lA, fStart, 1) || !GetFloat(pSampler->input, lB, fEnd, 1))
            return false;

        float vP[4] = {}; 
        float vQ[4] = {};

        if (!GetFloat(pSampler->output, lA * (bCubic ? 3 : 1) + (bCubic ? 1 : 0), vP, alComponents))
            return false;

        if (lA == lB || afTime <= fStart[0] || pSampler->interpolation == cgltf_interpolation_type_step)
        {
            for (int k = 0; k < alComponents; ++k) 
                apValue[k] = vP[k];

            return true;
        }

        if (!GetFloat(pSampler->output, lB * (bCubic ? 3 : 1) + (bCubic ? 1 : 0), vQ, alComponents))
            return false;

        const float fDt = fEnd[0] - fStart[0];

        if (fDt <= 0.0f) 
            return false;

        const float fU = cMath::Max(0.0f, cMath::Min(1.0f, (afTime - fStart[0]) / fDt));
        
        if (bCubic)
        {
            float fOutTan[4] = {}; 
            float fInTan[4]  = {};

            if (!GetFloat(pSampler->output, lA * 3 + 2, fOutTan, alComponents) || !GetFloat(pSampler->output, lB * 3, fInTan, alComponents))
                return false;

            const float fU2 = fU  * fU; 
            const float fU3 = fU2 * fU;

            for (int k = 0; k < alComponents; ++k)
            {
                apValue[k] = (2 * fU3 - 3 * fU2 + 1) * vP[k] + (fU3 - 2 * fU2 + fU) * fDt * fOutTan[k] + (-2 * fU3 + 3 * fU2) * vQ[k] + (fU3 - fU2) * fDt * fInTan[k];
            }
        }
        else if (alComponents == 4 && apChannel->target_path == cgltf_animation_path_type_rotation)
        {
            const cQuaternion r = cMath::QuaternionSlerp(fU, ToQuaternion(vP), ToQuaternion(vQ), true);
            apValue[0] = r.v.x; apValue[1] = r.v.y;
            apValue[2] = r.v.z; apValue[3] = r.w;
        }
        else
        {
            for (int k = 0; k < alComponents; ++k) apValue[k] = vP[k] * (1 - fU) + vQ[k] * fU;
        }

        if (alComponents == 4 && apChannel->target_path == cgltf_animation_path_type_rotation)
        {
            const cQuaternion r = ToQuaternion(apValue);
            apValue[0] = r.v.x; apValue[1] = r.v.y;
            apValue[2] = r.v.z; apValue[3] = r.w;
        }

        return true;
    }

    //------------------------------------------------------------------------

    static cAnimation* CreateAnimation(const cgltf_data* apData, const cgltf_animation* apSource, const tWString& asFile, cMesh* apMesh, cSkeleton* apSkeleton, const cNodeMapping& aMapping)
    {
        const tString sFile = cString::To8Char(asFile);
        
        const tString sName = apSource->name && apSource->name[0] ? tString(apSource->name) : "Animation_" + std::to_string(cgltf_animation_index(apData, apSource));
        
        cAnimation* pAnimation = hplNew(cAnimation, (sFile, asFile, cString::GetFileName(sFile)));
        pAnimation->SetAnimationName(sName);

        tGLTFNodeChannelMap channels;
        float fFirst = std::numeric_limits<float>::max();
        float fLast = 0.0f;

        for (size_t lChannelIdx = 0; lChannelIdx < apSource->channels_count; ++lChannelIdx)
        {
            const cgltf_animation_channel* pChannel = &apSource->channels[lChannelIdx];
            
            if (!pChannel->target_node || !pChannel->sampler || !pChannel->sampler->input ||
                !pChannel->sampler->output || !pChannel->sampler->input->count)
            {
                continue;
            }

            cNodeChannels& entry = channels[pChannel->target_node];
            const cgltf_accessor* pTimes = pChannel->sampler->input;

            float fBegin[1]; 
            float fEnd[1];

            if (!GetFloat(pTimes, 0, fBegin, 1) || !GetFloat(pTimes, pTimes->count - 1, fEnd, 1))
                continue;

            fFirst = cMath::Min(fFirst, fBegin[0]); fLast = cMath::Max(fLast, fEnd[0]);

            switch (pChannel->target_path)
            {
            case cgltf_animation_path_type_translation: 
                entry.mpTranslation = pChannel; 
                break;

            case cgltf_animation_path_type_rotation: 
                entry.mpRotation = pChannel; 
                break;

            case cgltf_animation_path_type_scale: 
                entry.mpScale = pChannel; 
                break;

            case cgltf_animation_path_type_weights:
                Warning("glTF: Morph-weight animation not supported.\n"); 
                break;

            default: 
                break;
            }
        }
        if (fFirst == FLT_MAX) 
            fFirst = 0.0f;

        pAnimation->SetLength(cMath::Max(0.0f, fLast - fFirst));

        for (tGLTFNodeChannelMapConstIt it = channels.begin(); it != channels.end(); ++it)
        {
            const cgltf_node* pNode = it->first;
            const cNodeChannels& pChannel = it->second;

            if (!pChannel.mpTranslation && !pChannel.mpRotation && !pChannel.mpScale) 
                continue;

            const cNodePose bind(pNode);
            
            if (pChannel.mpScale)
                Warning("glTF: Animated scale on node '%s' stored, but ApplyToNode skips scale.\n", GetNodeName(apData, pNode).c_str());

            tFloatSet times;
            
            const cgltf_animation_channel* vAll[] =
            {
                pChannel.mpTranslation, 
                pChannel.mpRotation, 
                pChannel.mpScale 
            };

            for (int lComponent = 0; lComponent < 3; ++lComponent)
            {
                const cgltf_animation_channel* pTrack = vAll[lComponent];

                if (!pTrack) 
                    continue;

                const cgltf_accessor* pKeys = pTrack->sampler->input;

                for (size_t k = 0; k < pKeys->count; ++k)
                {
                    float fT[1];

                    if (GetFloat(pKeys, k, fT, 1))
                        times.insert(fT[0]);
                }

                if (pTrack->sampler->interpolation == cgltf_interpolation_type_cubic_spline)
                {
                    for (size_t k = 1; k < pKeys->count; ++k)
                    {
                        float fA[1];
                        float fB[1];

                        if (!GetFloat(pKeys, k - 1, fA, 1) || !GetFloat(pKeys, k, fB, 1))
                            continue;

                        for (float fT = fA[0] + 1.0f / 30.0f; fT < fB[0]; fT += 1.0f / 30.0f)
                            times.insert(fT);
                    }
                }
                if (pTrack->sampler->interpolation == cgltf_interpolation_type_step)
                {
                    for (size_t k = 1; k < pKeys->count; ++k)
                    {
                        float fA[1]; 
                        float fB[1];

                        if (!GetFloat(pKeys, k - 1, fA, 1) || !GetFloat(pKeys, k, fB, 1))
                            continue;
                        
                        const float fBefore = fB[0] - cMath::Min(kEpsilonf, (fB[0] - fA[0]) * 0.25f);

                        if (fBefore > fA[0]) 
                            times.insert(fBefore);
                    }
                }
            }

            if (times.empty()) 
                times.insert(fFirst);

            tAnimTransformFlag flags = eAnimTransformFlag_Rotate | eAnimTransformFlag_Translate;

            if (pChannel.mpScale) 
                flags |= eAnimTransformFlag_Scale;

            cAnimationTrack* pTrack = pAnimation->CreateTrack(GetNodeName(apData, pNode), flags);

            if (apSkeleton)
            {
                pTrack->SetNodeIndex(apSkeleton->GetBoneIndexBySid(GetNodeName(apData, pNode)));
            }
            else
            {
                tGLTFNodeIndexMapConstIt index = aMapping.mvNodeIndices.find(pNode);
                pTrack->SetNodeIndex(index == aMapping.mvNodeIndices.end() ? -1 : index->second);
            }

            for (tFloatSetIt t = times.begin(); t != times.end(); ++t)
            {
                cNodePose pose(pNode);

                if ((pChannel.mpTranslation && !SampleGltfAnimChannel(pChannel.mpTranslation,   *t, pose.mfT, 3)) ||
                    (pChannel.mpRotation    && !SampleGltfAnimChannel(pChannel.mpRotation,      *t, pose.mfR, 4)) ||
                    (pChannel.mpScale       && !SampleGltfAnimChannel(pChannel.mpScale,         *t, pose.mfS, 3)))
                {
                    Warning("glTF: Invalid animation sample for node '%s'.\n", GetNodeName(apData, pNode).c_str());
                    continue;
                }

                cKeyFrame* pFrame = pTrack->CreateKeyFrame(*t - fFirst);
                pFrame->rotation = ToQuaternion(pose.mfR);
                pFrame->trans = cVector3f(pose.mfT[0], pose.mfT[1], pose.mfT[2]);

                if (apSkeleton)
                {
                    cBone* pBone = apSkeleton->GetBoneBySid(GetNodeName(apData, pNode));

                    if (!pBone) 
                        continue;

                    const cMatrixf& mtxBindLocal = pBone->GetLocalTransform();
                    cMatrixf mtxCurrent; 
                    cMatrixf mtxRest;

                    pFrame->rotation.ToRotationMatrix(mtxCurrent);

                    mtxRest = mtxBindLocal.GetRotation();

                    pFrame->rotation.FromRotationMatrix( cMath::MatrixMul( cMath::MatrixInverse(mtxRest), mtxCurrent ) );

                    pFrame->trans = pFrame->trans - mtxBindLocal.GetTranslation();
                }
            }
        }
         
        if (apSkeleton)
        {
            for (tGLTFNodeBoneMapConstIt it = aMapping.mvBones.begin(); it != aMapping.mvBones.end(); ++it)
            {
                const tString sName = GetNodeName(apData, it->first);

                if (pAnimation->GetTrackByName(sName))
                    continue;

                cAnimationTrack* pTrack = pAnimation->CreateTrack(sName, eAnimTransformFlag_Rotate | eAnimTransformFlag_Translate);
                pTrack->SetNodeIndex(apSkeleton->GetBoneIndexBySid(sName));

                cKeyFrame* pFrame = pTrack->CreateKeyFrame(0.0f);
                pFrame->rotation = cQuaternion::Identity;
                pFrame->trans = cVector3f(0, 0, 0);
            }
        }
        else if (apMesh)
        {
            for (tGLTFNodeIndexMapConstIt it = aMapping.mvNodeIndices.begin(); it != aMapping.mvNodeIndices.end(); ++it)
            {
                const tString sName = GetNodeName(apData, it->first);

                if (pAnimation->GetTrackByName(sName)) 
                    continue;

                cAnimationTrack* pTrack = pAnimation->CreateTrack(sName, eAnimTransformFlag_Rotate | eAnimTransformFlag_Translate);
                pTrack->SetNodeIndex(it->second);

                cKeyFrame* pFrame = pTrack->CreateKeyFrame(0.0f);
                const cNodePose bind(it->first);
                pFrame->rotation = ToQuaternion(bind.mfR);
                pFrame->trans = cVector3f(bind.mfT[0], bind.mfT[1], bind.mfT[2]);
            }
        }
        if (pAnimation->GetTrackNum() == 0)
        {
            hplDelete(pAnimation);
            return NULL;
        }

        return pAnimation;
    }
    
    //-----------------------------------------------------------------------

    //////////////////////////////////////////////////////////////////////////
    // CONSTRUCTORS
    //////////////////////////////////////////////////////////////////////////

    //-----------------------------------------------------------------------

    cMeshLoaderGLTF::cMeshLoaderGLTF(   iLowLevelGraphics* apLowLevelGraphics, cMeshLoaderMSH* apMeshLoaderMSH, bool abLoadAndSaveMSHFormat) : 
                                        iMeshLoader(apLowLevelGraphics), mpMeshLoaderMSH(apMeshLoaderMSH), mbLoadAndSaveMSHFormat(abLoadAndSaveMSHFormat)
    {
        AddSupportedExtension("gltf");
        AddSupportedExtension("glb");
    }

    //-----------------------------------------------------------------------

    cMeshLoaderGLTF::~cMeshLoaderGLTF() 
    {
    }

    //-----------------------------------------------------------------------

    //////////////////////////////////////////////////////////////////////////
    // PUBLIC METHODS
    //////////////////////////////////////////////////////////////////////////

    //-----------------------------------------------------------------------

    cMesh* cMeshLoaderGLTF::LoadMesh(const tWString& asFile, tMeshLoadFlag aFlags)
    {
        if (mbLoadAndSaveMSHFormat && mpMeshLoaderMSH)
        {
            const tWString sCachedFile = cString::SetFileExtW(asFile, _W("msh"));

            if (cResources::GetForceCacheLoadingAndSkipSaving() || cPlatform::FileModifiedDate(sCachedFile) > cPlatform::FileModifiedDate(asFile) || !cPlatform::FileExists(asFile))
            {
                cMesh* pCached = mpMeshLoaderMSH->LoadMesh(sCachedFile, aFlags);
                
                if (pCached) 
                { 
                    pCached->SetFullPath(asFile); 
                    return pCached; 
                }
            }
        }

        /////////////////////////////
        // Load scene
        cGLTFDocument document;

        if (!document.Open(asFile))
            return NULL;

        const cgltf_data* pData = document.mpData;
        const cgltf_scene* pScene = NULL;

        if (pData->scene)
        {
            pScene = pData->scene;
        }
        else if (pData->scenes_count > 0)
        {
            pScene = &pData->scenes[0];
        }
      
        if (!pScene)
        {
            Error("glTF: No scene found in '%s'.\n", cString::To8Char(asFile).c_str());
            return NULL;
        }

        /////////////////////////////
        // Get nodes
        const bool bNoGeometry = (aFlags & eMeshLoadFlag_NoGeometry) != 0;

        tGLTFNodeSet activeNodes;

        for (size_t i = 0; i < pScene->nodes_count; ++i)
        {
            MarkGlftSceneNodes(pScene->nodes[i], activeNodes);
        }

        bool bHasSkin = false;

        for (size_t i = 0; i < pData->nodes_count; ++i)
        {
            if (activeNodes.count(&pData->nodes[i]) && pData->nodes[i].skin)
            {
                bHasSkin = true;
            }
        }

        /////////////////////////////
        // Get bones
        cNodeMapping mapping;
        cSkeleton* pSkeleton = NULL;

        if (bHasSkin)
        {
            pSkeleton = hplNew(cSkeleton, ());

            for (size_t i = 0; i < pData->nodes_count; ++i)
            {
                if (!pData->nodes[i].parent)
                {
                    CreateGlftBones(pData, &pData->nodes[i], pSkeleton->GetRootBone(), mapping);
                }
            }

            if (!ApplyInverseBindMatrices(pData, mapping))
            {
                hplDelete(pSkeleton);
                Error("glTF: Failed to construct skin bind poses.\n");
                return NULL;
            }
        }

        /////////////////////////////
        /* Create mesh
         */
        cMesh* pMesh = hplNew(cMesh, (cString::To8Char(asFile), asFile, mpMaterialManager, mpAnimationManager));

        if (pSkeleton) 
        {
            pMesh->SetSkeleton(pSkeleton);
        }

        tGLTFColliderVec vColliders;

        ////////////
        // Iterate nodes
        for (size_t lNodeIdx = 0; lNodeIdx < pData->nodes_count; ++lNodeIdx)
        {
            const cgltf_node* pNode = &pData->nodes[lNodeIdx];

            if (!activeNodes.count(pNode) || !pNode->mesh)
                continue;

            const cgltf_mesh* pSourceMesh = pNode->mesh;

            mapping.mvPrimitiveNames[pNode].resize(pSourceMesh->primitives_count);

            ////////////
            // Iterate primitives (only handle triangles)
            for (size_t lPrimIdx = 0; lPrimIdx < pSourceMesh->primitives_count; ++lPrimIdx)
            {
                const cgltf_primitive* pPrimitive = &pSourceMesh->primitives[lPrimIdx];

                if (pPrimitive->type != cgltf_primitive_type_triangles)
                {
                    Warning("glTF: Node '%s' primitive %u is not triangles! skipping.\n", GetNodeName(pData, pNode).c_str(), (unsigned)lPrimIdx);
                    continue;
                }

                if (pPrimitive->targets_count != 0)
                {
                    Warning("glTF: Morph targets on '%s' are not supported by iMeshLoader.\n", GetNodeName(pData, pNode).c_str());
                }

                if (pPrimitive->has_draco_mesh_compression)
                {
                    Error("glTF: Decode Draco geometry before importing '%s'.\n", GetNodeName(pData, pNode).c_str());
                    continue;
                }

                const cgltf_accessor* pAttPos   = GetAttribute(pPrimitive, cgltf_attribute_type_position);
                const cgltf_accessor* pAttNrm   = GetAttribute(pPrimitive, cgltf_attribute_type_normal);

                int materialUVSet = 0;

                if (pPrimitive->material && pPrimitive->material->has_pbr_metallic_roughness)
                {
                    materialUVSet = pPrimitive->material->pbr_metallic_roughness.base_color_texture.texcoord;
                }

                if (materialUVSet > 1)
                {
                    Warning("glTF: Unsupported TEXCOORD_%d on '%s'; using TEXCOORD_0.\n", materialUVSet, GetNodeName(pData, pNode).c_str());
                    materialUVSet = 0;
                }

                const cgltf_accessor* pAttUv0 = GetAttribute(pPrimitive, cgltf_attribute_type_texcoord, materialUVSet);
                const cgltf_accessor* pAttCol = GetAttribute(pPrimitive, cgltf_attribute_type_color, 0);

                if (!pAttPos || pAttPos->type != cgltf_type_vec3 || pAttPos->count == 0 ||
                    !HasGltfAccessorValidCount(pAttNrm, pAttPos->count, cgltf_type_vec3) ||
                    !HasGltfAccessorValidCount(pAttUv0, pAttPos->count, cgltf_type_vec2) ||
                    (pAttCol && (pAttCol->count != pAttPos->count || (pAttCol->type != cgltf_type_vec3 && pAttCol->type != cgltf_type_vec4))))
                {
                    Error("glTF: Invalid vertex attributes on '%s', primitive %u.\n", GetNodeName(pData, pNode).c_str(), (unsigned)lPrimIdx);
                    continue;
                }

                ////////////
                // Colliders
                bool bCharCollider = false;
                bool bMeshCollider = false;
                eCollideShapeType colliderType = eCollideShapeType_Box;
                const bool bCollider = IsGltfNodeCollider(pNode, bCharCollider, bMeshCollider, colliderType);

                if (bCollider && !bMeshCollider)
                {
                    cDeferredCollider defCollider;

                    if (CreateDeferredCollider(pNode, pAttPos, bCharCollider, colliderType, defCollider))
                    {
                        vColliders.push_back(defCollider);
                    }
                    else
                    {
                        Warning("glTF: Invalid collider dimensions '%s'.\n", GetNodeName(pData, pNode).c_str());
                    }

                    continue;
                }

                ////////////
                // Skin
                if (pNode->skin)
                {
                    const cgltf_accessor* pAttJoints0  = GetAttribute(pPrimitive, cgltf_attribute_type_joints, 0);
                    const cgltf_accessor* pAttWeights0 = GetAttribute(pPrimitive, cgltf_attribute_type_weights, 0);
                    const cgltf_accessor* pAttJoints1  = GetAttribute(pPrimitive, cgltf_attribute_type_joints, 1);
                    const cgltf_accessor* pAttWeights1 = GetAttribute(pPrimitive, cgltf_attribute_type_weights, 1);

                    if (!pAttJoints0 || !pAttWeights0 ||
                        !HasGltfAccessorValidCount(pAttJoints0, pAttPos->count, cgltf_type_vec4) || !HasGltfAccessorValidCount(pAttWeights0, pAttPos->count, cgltf_type_vec4) ||
                        ((pAttJoints1 != NULL) != (pAttWeights1 != NULL)) ||
                        !HasGltfAccessorValidCount(pAttJoints1, pAttPos->count, cgltf_type_vec4) || !HasGltfAccessorValidCount(pAttWeights1, pAttPos->count, cgltf_type_vec4))
                    {
                        Error("glTF: Bad skin attributes on '%s', primitive %u.\n", GetNodeName(pData, pNode).c_str(), (unsigned)lPrimIdx);
                        continue;
                    }
                }
                
                ////////////
                // Prepare mesh
                cPreparedMesh preparedMesh;

                if (!CreateGltfIndicesAndNormals(pPrimitive, pAttPos, preparedMesh))
                {
                    Error("glTF: Bad index or vertex data on '%s', primitive %u.\n", GetNodeName(pData, pNode).c_str(), (unsigned)lPrimIdx);
                    continue;
                }

                if (bNoGeometry)
                    continue;

                tString sSubName;

                if (pSourceMesh->primitives_count == 1)
                {
                    sSubName = GetNodeName(pData, pNode);
                }
                else
                {
                    sSubName = GetPrimitiveName(pData, pNode, lPrimIdx);
                }

                cSubMesh* subMesh = pMesh->CreateSubMesh(sSubName);

                mapping.mvPrimitiveNames[pNode][lPrimIdx] = sSubName;
                
                if (bHasSkin && !pNode->skin)
                {
                    subMesh->SetLocalTransform(WorldMatrix(pNode));
                }
                else
                {
                    subMesh->SetLocalTransform(cMatrixf::Identity);
                }

                subMesh->SetModelScale(cVector3f(1, 1, 1));
                subMesh->SetIsCollideShape(bCollider && bMeshCollider);

                if (pPrimitive->material)
                {
                    bool bDoubleSided = pPrimitive->material->double_sided != 0;
                    subMesh->SetDoubleSided(bDoubleSided);
                }

                ////////////
                // Crate vtx buffer
                iVertexBuffer* pVtxBuffer = mpLowLevelGraphics->CreateVertexBuffer(
                                                eVertexBufferType_Hardware, eVertexBufferDrawType_Tri, eVertexBufferUsageType_Static,
                                                (int)pAttPos->count, (int)preparedMesh.mvIndices.size());
                
                if (!pVtxBuffer)
                {
                    Error("glTF: Could not create vertex buffer for '%s'.\n", sSubName.c_str());
                    hplDelete(pMesh);
                    return NULL;
                }

                subMesh->SetVertexBuffer(pVtxBuffer);

                pVtxBuffer->CreateElementArray(eVertexBufferElement_Position,   eVertexBufferElementFormat_Float, 4);
                pVtxBuffer->CreateElementArray(eVertexBufferElement_Normal,     eVertexBufferElementFormat_Float, 3);
                pVtxBuffer->CreateElementArray(eVertexBufferElement_Texture0,   eVertexBufferElementFormat_Float, 3);
                pVtxBuffer->CreateElementArray(eVertexBufferElement_Color0,     eVertexBufferElementFormat_Float, 4);
                
                if (pAttUv0)
                    pVtxBuffer->CreateElementArray(eVertexBufferElement_Texture1Tangent, eVertexBufferElementFormat_Float, 4);

                bool bVertexOK = true;

                for (size_t v = 0; v < pAttPos->count; ++v)
                {
                    float fP[3]     = { }; 
                    float fN[3]     = { }; 
                    float fUV[2]    = { }; 
                    float fCol[4]   = { 1,1,1,1 };

                    bVertexOK = GetFloat(pAttPos, v, fP, 3) && (!pAttNrm  || GetFloat(pAttNrm, v, fN, 3)) &&
                                                                (!pAttUv0 || GetFloat(pAttUv0, v, fUV, 2)) &&
                                                                (!pAttCol || GetFloat(pAttCol, v, fCol, pAttCol->type == cgltf_type_vec3 ? 3 : 4));
                    
                    if (!bVertexOK) 
                        break;
                    
                    if (!pAttNrm)
                    {
                        for (int k = 0; k < 3; ++k) 
                            fN[k] = preparedMesh.mvNormals[v * 3 + k];
                    }
                    if (pPrimitive->material && pPrimitive->material->has_pbr_metallic_roughness)
                    {
                        for (int k = 0; k < 4; ++k)
                            fCol[k] *= pPrimitive->material->pbr_metallic_roughness.base_color_factor[k];
                    }

                    pVtxBuffer->AddVertexVec4f(eVertexBufferElement_Position,   cVector3f(fP[0], fP[1], fP[2]), 1.0f);
                    pVtxBuffer->AddVertexVec3f(eVertexBufferElement_Normal,     cVector3f(fN[0], fN[1], fN[2]));
                    pVtxBuffer->AddVertexVec3f(eVertexBufferElement_Texture0,   cVector3f(fUV[0], fUV[1], 0));
                    pVtxBuffer->AddVertexColor(eVertexBufferElement_Color0,     cColor(fCol[0], fCol[1], fCol[2], fCol[3]));
                }

                if (!bVertexOK)
                {
                    Error("glTF: Could not unpack vertex data in '%s'.\n", sSubName.c_str());
                    hplDelete(pMesh);
                    return NULL;
                }

                for (size_t idx = 0; idx < preparedMesh.mvIndices.size(); idx += 3)
                {
                    pVtxBuffer->AddIndex(preparedMesh.mvIndices[idx + (HPL_GLTF_REVERSE_WINDING ? 2 : 0)]);
                    pVtxBuffer->AddIndex(preparedMesh.mvIndices[idx + 1]);
                    pVtxBuffer->AddIndex(preparedMesh.mvIndices[idx + (HPL_GLTF_REVERSE_WINDING ? 0 : 2)]);
                }

                if (pNode->skin)
                {
                    const cgltf_skin* pSkin = pNode->skin;

                    const cgltf_accessor* vJoints[2] = 
                    {
                        GetAttribute(pPrimitive, cgltf_attribute_type_joints, 0),
                        GetAttribute(pPrimitive, cgltf_attribute_type_joints, 1)
                    };

                    const cgltf_accessor* vWeights[2] =
                    {
                        GetAttribute(pPrimitive, cgltf_attribute_type_weights, 0),
                        GetAttribute(pPrimitive, cgltf_attribute_type_weights, 1)
                    };

                    if (!pSkeleton || !vJoints[0] || !vWeights[0] || (bool(vJoints[1]) != bool(vWeights[1])))
                    {
                        Error("glTF: Missing skin inputs for '%s'.\n", sSubName.c_str());
                        hplDelete(pMesh);
                        return NULL;
                    }
                    else
                    {
                        for (size_t lVertIdx = 0; lVertIdx < pAttPos->count; ++lVertIdx)
                        {
                            tGLTFInfluenceVec vInfluences;

                            for (int lSet = 0; lSet != 2; ++lSet)
                            {
                                if (!vJoints[lSet]) 
                                    continue;

                                cgltf_uint lIds[4] = {};
                                float fW[4] = {};

                                if (!GetUnsigned4(vJoints[lSet], lVertIdx, lIds) || !GetFloat(vWeights[lSet], lVertIdx, fW, 4))
                                {
                                    Error("glTF: Invalid skin data in '%s'.\n", sSubName.c_str());
                                    hplDelete(pMesh);
                                    return NULL;
                                }

                                for (int k = 0; k < 4; ++k)
                                {
                                    if (fW[k] <= 0.0f) 
                                        continue;

                                    if (lIds[k] >= pSkin->joints_count)
                                    {
                                        Error("glTF: Invalid joint index in '%s'.\n", sSubName.c_str());
                                        hplDelete(pMesh);
                                        return NULL;
                                    }

                                    const tString sSid = GetNodeName(pData, pSkin->joints[lIds[k]]);
                                    const int lBone = pSkeleton->GetBoneIndexBySid(sSid);

                                    if (lBone < 0)
                                    {
                                        Error("glTF: Could not resolve skin joint '%s'.\n", sSid.c_str());
                                        hplDelete(pMesh);
                                        return NULL;
                                    }

                                    cInfluence  inf; 
                                                inf.mlBone = lBone; 
                                                inf.mfWeight = fW[k];

                                    vInfluences.push_back(inf);
                                }
                            }

                            std::sort(vInfluences.begin(), vInfluences.end());

                            if (vInfluences.size() > 4)
                                vInfluences.resize(4);

                            float fSum = 0;
                            for (size_t k = 0; k < vInfluences.size(); ++k) 
                            {
                                fSum += vInfluences[k].mfWeight;
                            }

                            if (fSum <= 0) 
                                continue;

                            for (size_t k = 0; k < vInfluences.size(); ++k)
                            {
                                cVertexBonePair pair;
                                pair.boneIdx    = vInfluences[k].mlBone;
                                pair.weight     = vInfluences[k].mfWeight / fSum;
                                pair.vtxIdx     = (int)lVertIdx;

                                subMesh->AddVertexBonePair(pair);
                            }
                        }
                    }
                }

                ////////////
                // Material
                if (pPrimitive->material)
                {
                    const tString sSourceName = GetGltfMaterialSource(pPrimitive->material, cgltf_material_index(pData, pPrimitive->material));
                    
                    if (!sSourceName.empty())
                    {
                        const tWString sRel = cString::GetRelativePathW(cString::GetFilePathW(asFile), cPlatform::GetWorkingDir());

                        tString sMaterial = cString::SetFilePath(sSourceName, cString::To8Char(sRel));

                        subMesh->SetMaterialName(cString::SetFileExt(sMaterial, "mat"));

                        if (!(aFlags & eMeshLoadFlag_NoMaterial))
                        {
                            if (mpMeshManager->GetUseFastloadMaterial())
                                sMaterial = mpMeshManager->GetFastloadMaterial();

                            cMaterial* pMaterial = mpMaterialManager->CreateMaterial(sMaterial);

                            if (pMaterial) 
                                subMesh->SetMaterial(pMaterial);
                            else 
                                Warning("glTF: No HPL material for '%s'.\n", sSubName.c_str());
                        }
                    }
                }
                else
                {
                    subMesh->SetMaterialName("");
                }

                subMesh->Compile();
                pVtxBuffer->Compile(pAttUv0 ? eVertexCompileFlag_CreateTangents : 0);
            }
        }

        pMesh->CompileBonesAndSubMeshes();
        
        ////////////
        // Finalize
        for (size_t i = 0; i < vColliders.size() && pMesh->GetSubMeshNum() > 0; ++i)
        {
            const cgltf_node* pParentNode = vColliders[i].mpNode->parent;

            cSubMesh* pSubMesh = NULL;

            while (pParentNode && !pSubMesh)
            {
                const tStringVec& names = mapping.mvPrimitiveNames[pParentNode];

                for (size_t j = 0; j < names.size() && !pSubMesh; ++j)
                {
                    if (!names[j].empty()) 
                        pSubMesh = pMesh->GetSubMeshName(names[j]);
                }

                pParentNode = pParentNode->parent;

            }

            if (!pSubMesh) 
                pSubMesh = pMesh->GetSubMesh(0);

            cMeshCollider* pCollider = pSubMesh->CreateCollider(vColliders[i].mCollider.mType);
            *pCollider = vColliders[i].mCollider;
        }

        if (!pSkeleton)
        {
            for (size_t i = 0; i < pScene->nodes_count; ++i)
                CreateGltfSceneNodes(pData, pScene->nodes[i], pMesh, pMesh->GetRootNode(), mapping);
        }

        for (size_t i = 0; i < pData->animations_count; ++i)
        {
            cAnimation* pAnim = CreateAnimation(pData, &pData->animations[i], asFile, pMesh, pSkeleton, mapping);

            if (pAnim) 
                pMesh->AddAnimation(pAnim);
        }

        if (mbLoadAndSaveMSHFormat && mpMeshLoaderMSH && !cResources::GetForceCacheLoadingAndSkipSaving())
        {
            mpMeshLoaderMSH->SaveMesh(pMesh, cString::SetFileExtW(asFile, _W("msh")));
        }

        return pMesh;
    }
}