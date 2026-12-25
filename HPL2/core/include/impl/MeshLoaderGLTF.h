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

#ifndef HPL_MESH_LOADER_GLTF_H
#define HPL_MESH_LOADER_GLTF_H

#include "resources/MeshLoader.h"
#include "graphics/Mesh.h"
#include "graphics/SubMesh.h"

#include <map>
#include <set>
#include <vector>

struct cgltf_data;
struct cgltf_node;
struct cgltf_animation_channel;

namespace hpl {

    class cMeshLoaderMSH;
    class cBone;

    typedef std::set<const cgltf_node*> tGLTFNodeSet;
    typedef tGLTFNodeSet::iterator tGLTFNodeSetIt;
    typedef tGLTFNodeSet::const_iterator tGLTFNodeSetConstIt;
    
    typedef std::map<const cgltf_node*, cBone*> tGLTFNodeBoneMap;
    typedef tGLTFNodeBoneMap::iterator tGLTFNodeBoneMapIt;
    typedef tGLTFNodeBoneMap::const_iterator tGLTFNodeBoneMapConstIt;

    typedef std::map<const cgltf_node*, int> tGLTFNodeIndexMap;
    typedef tGLTFNodeIndexMap::iterator tGLTFNodeIndexMapIt;
    typedef tGLTFNodeIndexMap::const_iterator tGLTFNodeIndexMapConstIt;

    typedef std::map<const cgltf_node*, tStringVec> tGLTFNodePrimitiveMap;
    typedef tGLTFNodePrimitiveMap::iterator tGLTFNodePrimitiveMapIt;
    typedef tGLTFNodePrimitiveMap::const_iterator tGLTFNodePrimitiveMapConstIt;

    typedef std::map<const cgltf_node*, cMatrixf> tGLTFNodeMatrixMap;
    typedef tGLTFNodeMatrixMap::iterator tGLTFNodeMatrixMapIt;
    typedef tGLTFNodeMatrixMap::const_iterator tGLTFNodeMatrixMapConstIt;

    typedef std::map<const cgltf_node*, tFloatVec> tGLTFNodeFloatVecMap;
    typedef tGLTFNodeFloatVecMap::iterator tGLTFNodeFloatVecMapIt;
    typedef tGLTFNodeFloatVecMap::const_iterator tGLTFNodeFloatVecMapConstIt;

    //////////////////////////////////////////////
    // HELP CLASSES

    class cGLTFDocument
    {
    public:
        cGLTFDocument();
        ~cGLTFDocument();

        bool Open(const tWString& asFile);
        cgltf_data* mpData;

    private:
        cGLTFDocument(const cGLTFDocument&);
    };

    //------------------------------------------------

    class cNodePose
    {
    public:
        cNodePose(const cgltf_node* apNode);

        // glTF quaternion order: x,y,z,w
        float mfT[3], mfR[4], mfS[3]; 
    };
    
    //------------------------------------------------

    class cNodeMapping
    {
    public:
        tGLTFNodeBoneMap mvBones;
        tGLTFNodeIndexMap mvNodeIndices;
        tGLTFNodePrimitiveMap mvPrimitiveNames;
    };

    //------------------------------------------------

    class cInfluence
    {
    public:
        int mlBone;
        float mfWeight;
        bool operator<(const cInfluence& other) const;
    };

    typedef std::vector<cInfluence> tGLTFInfluenceVec;
    typedef tGLTFInfluenceVec::iterator tGLTFInfluenceVecIt;
    typedef tGLTFInfluenceVec::const_iterator tGLTFInfluenceVecConstIt;

    //------------------------------------------------

    class cPreparedMesh
    {
    public:
        tFloatVec mvNormals;
        tUIntVec  mvIndices;
    };

    //------------------------------------------------

    class cDeferredCollider
    {
    public:
        cMeshCollider mCollider;
        const cgltf_node* mpNode;
    };

    typedef std::vector<cDeferredCollider> tGLTFColliderVec;
    typedef tGLTFColliderVec::iterator tGLTFColliderVecIt;
    typedef tGLTFColliderVec::const_iterator tGLTFColliderVecConstIt;

    //------------------------------------------------

    class cNodeChannels
    {
    public:
        cNodeChannels();

        const cgltf_animation_channel* mpTranslation;
        const cgltf_animation_channel* mpRotation;
        const cgltf_animation_channel* mpScale;
    };

    typedef std::map<const cgltf_node*, cNodeChannels> tGLTFNodeChannelMap;
    typedef tGLTFNodeChannelMap::iterator tGLTFNodeChannelMapIt;
    typedef tGLTFNodeChannelMap::const_iterator tGLTFNodeChannelMapConstIt;
    
    //------------------------------------------------

    class cMeshLoaderGLTF : public iMeshLoader
    {
    public:
        cMeshLoaderGLTF(iLowLevelGraphics* apLowLevelGraphics, cMeshLoaderMSH* apMeshLoaderMSH = NULL, bool abLoadAndSaveMSHFormat = false);
        virtual ~cMeshLoaderGLTF();

        virtual cMesh* LoadMesh(const tWString& asFile, tMeshLoadFlag aFlags);

        virtual cAnimation* LoadAnimation(const tWString& asFile) { return NULL; }
        virtual bool SaveMesh(cMesh* apMesh, const tWString& asFile) { return false; }
        virtual bool SaveAnimation(cAnimation* apAnimation, const tWString& asFile) { return false; }

    private:
        cMeshLoaderMSH* mpMeshLoaderMSH;
        bool mbLoadAndSaveMSHFormat;
    };

}
#endif // HPL_MESH_LOADER_GLTF_H
