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

#include "hpl.h"

#include "../../tests/Common/SimpleCamera.h"

using namespace hpl;

cEngine *gpEngine=NULL;
cSimpleCamera *gpSimpleCamera=NULL;

tString gsModelFile = "";

//--------------------------------------------------------------------------------

cConfigFile* gpConfig = NULL;
tString gsSkinFile_Name = "";
cVector2f gvScreenRes = 0;
float gfUIScale = 1.0f;
float gfUIPadding = 10.0f;

float gfGridThickness = 1.0f;
float gfGridSize = 8.0f;
cColor gGridColor = cColor(0.6f,0.3f);

bool gbDrawPhysicsDebug = false;
bool gbDrawAxes = false;
bool gbDrawGrid = false;
bool gbDrawBoundingBox = false;
bool gbDrawSkeleton = false;
bool gbDrawSoundsPlaying= true;
bool gbRagdollActive=false;
int glAnimationState = 1; //0=stopped, 1=play, 2=pause
int glOnLoadAnimationState = 1;

bool gbRotateModel = false;
bool gbAmbientLight = true;
bool gbPhysicsActive = true;
bool gbShowInvalidVertices = false;

int glCurrentAnimaiton = 0;

cMeshEntity *gpFloor=NULL;
cMeshEntity *gpEntity=NULL;

std::vector<cLightSpot*> gvLights;
cLightBox * gpLightBox;

std::vector<iPhysicsBody*> gvBodies;
std::vector<iPhysicsJoint*> gvJoints;
std::vector<cParticleSystem*> gvParticleSystems;
std::vector<cBillboard*> gvBillboards;
std::vector<cSoundEntity*> gvSoundEntities;
std::vector<iLight*> gvModelLights;

iPhysicsBody* gpFloorBody;
std::vector<cMatrixf> gvBodyStartMatrix;

cPostEffectComposite *gpPostEffectComp=NULL;
cPostEffect_HDRBloom* gpBloom = NULL;

cWidgetButton* mpAddAnimButton = NULL;

//--------------------------------------------------------------------------------

class cSimpleObjectLoader : public cEntityLoader_Object
{
public:
	cSimpleObjectLoader(const tString &asName) : cEntityLoader_Object(asName)
	{
	}

	void BeforeLoad(cXmlElement *apRootElem, const cMatrixf &a_mtxTransform,cWorld *apWorld, cResourceVarsObject *apInstanceVars)
	{

	}
	
	void AfterLoad(cXmlElement *apRootElem, const cMatrixf &a_mtxTransform,cWorld *apWorld, cResourceVarsObject *apInstanceVars)
	{
		gvBodies = mvBodies;
		
		gvBodyStartMatrix.resize(gvBodies.size());
		for(size_t i=0; i<gvBodies.size(); ++i)
		{
			gvBodyStartMatrix[i] = gvBodies[i]->GetWorldMatrix();
		}

		gvJoints = mvJoints;

		gvSoundEntities = mvSoundEntities;
		gvParticleSystems = mvParticleSystems;
		gvBillboards = mvBillboards;
		gvModelLights = mvLights;
	}
};


//--------------------------------------------------------------------------------

class cBodyPicker : public iPhysicsRayCallback
{
public:
	cBodyPicker()
	{
		Clear();
	}

	void Clear()
	{
		mfLastT = 100000.0f;
		mpPickedBody = NULL;
	}

	bool OnIntersect(iPhysicsBody *pBody,cPhysicsRayParams *apParams)
	{
		if(pBody->GetMass()>0)
		{
			if(apParams->mfT < mfLastT)
			{
				mpPickedBody = pBody;
				mfLastT = apParams->mfT;
				mvPos = apParams->mvPoint;
				mfDist = apParams->mfDist;
			}
		}

		return true;
	}

	iPhysicsBody* mpPickedBody;
	cVector3f mvPos;
	cVector3f mvLocalPos;
	float mfLastT;
	float mfDist;
};

//--------------------------------------------------------------------------------

class cSimpleRenderCallback : public iRendererCallback
{
public:
	cSimpleRenderCallback()
	{

	};

	void DrawSkeletonRec(cRendererCallbackFunctions *apFunctions, cNode3D *apBoneState)
	{
		const float fUIScale = gfUIScale;

		cVector3f vCameraSpacePos = cMath::MatrixMul(apFunctions->GetFrustum()->GetViewMatrix(), apBoneState->GetWorldPosition());
		float fSize = cMath::Min(-0.01f * vCameraSpacePos.z, 0.03f);

		cColor colSkel = cColor(0.5f, 0.25f, 0.25f, 1);
		apFunctions->GetLowLevelGfx()->DrawCircleBillboard(apBoneState->GetWorldPosition(), fSize, apFunctions->GetFrustum()->GetForward(), colSkel, 16, 3 * fUIScale);

		cNode3DIterator it = apBoneState->GetChildIterator();
		while (it.HasNext())
		{
			cNode3D* pChild = static_cast<cNode3D*>(it.Next());
			apFunctions->GetLowLevelGfx()->DrawLine(apBoneState->GetWorldPosition(), pChild->GetWorldPosition(), colSkel, 2 * fUIScale);
			DrawSkeletonRec(apFunctions, pChild);
		}
	}
	
	void OnPostSolidDraw(cRendererCallbackFunctions *apFunctions)
	{
		apFunctions->SetDepthTest(true);
		apFunctions->SetDepthWrite(false);
		apFunctions->SetBlendMode(eMaterialBlendMode_None);

		apFunctions->SetProgram(NULL);
		apFunctions->SetTextureRange(NULL, 0);
		apFunctions->SetMatrix(NULL);

		/*for(size_t i=0; i<gvLights.size(); ++i)
		{
			cLightSpot *pLight = gvLights[i];

            pLight->GetFrustum()->Draw(apFunctions->GetLowLevelGfx());
		}*/

		if (gbShowInvalidVertices && gpEntity && gpEntity->GetMesh())
		{
			const bool bHasSkeleton = gpEntity->GetMesh()->GetSkeleton() != NULL;

			for (int lSubEntIdx = 0; lSubEntIdx < gpEntity->GetSubMeshEntityNum(); ++lSubEntIdx)
			{
				cSubMeshEntity* pSubEnt = gpEntity->GetSubMeshEntity(lSubEntIdx);
				if (pSubEnt == NULL) continue;

				cSubMesh* pSubMesh = pSubEnt->GetSubMesh();
				if (pSubMesh == NULL) continue;

				iVertexBuffer* pVtxBuff = pSubMesh->GetVertexBuffer();
				if (pVtxBuff == NULL) continue;

				const int lVtxNum = pVtxBuff->GetVertexNum();

				tIntVec vVtxBindCount;
				vVtxBindCount.resize(lVtxNum, 0);

				for (int lPairIdx = 0; lPairIdx < pSubMesh->GetVertexBonePairNum(); ++lPairIdx)
				{
					cVertexBonePair* pPair = &pSubMesh->GetVertexBonePair(lPairIdx);

					if (pPair->vtxIdx < 0 || pPair->vtxIdx >= lVtxNum)
						continue;

					vVtxBindCount[pPair->vtxIdx]++;
				}

				float* pPosArray = pVtxBuff->GetFloatArray(eVertexBufferElement_Position);
				float* pNrmArray = pVtxBuff->GetFloatArray(eVertexBufferElement_Normal);

				if (pPosArray == NULL)
					continue;

				const int lPosElemNum = pVtxBuff->GetElementNum(eVertexBufferElement_Position);
				const int lNrmElemNum = pVtxBuff->GetElementNum(eVertexBufferElement_Normal);

				if (lPosElemNum < 3)
					continue;

				for (int lVtxIdx = 0; lVtxIdx < lVtxNum; ++lVtxIdx)
				{
					const int lBindCount = vVtxBindCount[lVtxIdx];

					const bool bNoBindsForMesh = bHasSkeleton && lBindCount == 0;
					const bool bTooManyBindsForMesh = bHasSkeleton && lBindCount > 4;

					bool bBadNormal = false;

					if (pNrmArray == NULL || lNrmElemNum < 3)
					{
						bBadNormal = true;
					}
					else
					{
						float* pNrm = &pNrmArray[lVtxIdx * lNrmElemNum];
						cVector3f vNrm(pNrm[0], pNrm[1], pNrm[2]);

						float fSqrLen = vNrm.SqrLength();
						bBadNormal = fSqrLen < 0.97f || fSqrLen > 1.03f;
					}

					if (!bNoBindsForMesh && !bTooManyBindsForMesh && !bBadNormal)
						continue;

					float* pPos = &pPosArray[lVtxIdx * lPosElemNum];
					cVector3f vPos(pPos[0], pPos[1], pPos[2]);

					vPos = cMath::MatrixMul(pSubEnt->GetWorldMatrix(), vPos);

					cColor markerColor;

					if (bTooManyBindsForMesh && bBadNormal)
						markerColor = cColor(1.00f, 1.00f, 0.25f);
					else if (bNoBindsForMesh && bBadNormal)
						markerColor = cColor(0.25f, 1.00f, 1.00f);
					else if (bTooManyBindsForMesh)
						markerColor = cColor(1.00f, 0.25f, 0.25f);
					else if (bNoBindsForMesh)
						markerColor = cColor(0.25f, 0.25f, 1.00f);
					else
						markerColor = cColor(0.25f, 1.00f, 0.25f);

					apFunctions->SetDepthTest(false);
					apFunctions->GetLowLevelGfx()->DrawCircleBillboard(
						vPos,
						0.001f,
						apFunctions->GetFrustum()->GetForward(),
						markerColor,
						6,
						3 * gfUIScale
					);
					apFunctions->SetDepthTest(true);
				}
			}
		}

		if(gbDrawBoundingBox && gpEntity)
		{
			for(int i=0; i<gpEntity->GetSubMeshEntityNum(); ++i)
			{
				cSubMeshEntity *pSubEnt = gpEntity->GetSubMeshEntity(i);
				cBoundingVolume *pBV = pSubEnt->GetBoundingVolume();

				apFunctions->SetDepthTest(true);

				apFunctions->SetDepthTestFunc(eDepthTestFunc_Greater);
				apFunctions->GetLowLevelGfx()->DrawBoxMinMax(pBV->GetMin(), pBV->GetMax(), cColor(0.8f, 1), 1 * gfUIScale);

				apFunctions->SetDepthTestFunc(eDepthTestFunc_LessOrEqual);
				apFunctions->GetLowLevelGfx()->DrawBoxMinMax(pBV->GetMin(), pBV->GetMax(), cColor(1,1),		3 * gfUIScale);
			}
		}

		if(gbDrawSkeleton && gpEntity)
		{
			apFunctions->SetDepthTest(false);
			if(gpEntity->GetMesh()->GetSkeleton())
			{
				cNode3DIterator it = gpEntity->GetBoneStateRoot()->GetChildIterator();
				while(it.HasNext())
				{
					cNode3D *pChild = static_cast<cNode3D*>(it.Next());
					DrawSkeletonRec(apFunctions ,pChild);
				}
			}
			apFunctions->SetDepthTest(true);
		}


		if(gbPhysicsActive && mpBodyPicker->mpPickedBody)
		{
			cColor dragCol = cColor(0.89f, 0, 0.05f, 1);

			apFunctions->GetLowLevelGfx()->DrawCircleBillboard(mpBodyPicker->mvPos, 0.075f, apFunctions->GetFrustum()->GetForward(), dragCol, 32, 2.0f * gfUIScale);

			apFunctions->SetDepthTest(false);
			apFunctions->GetLowLevelGfx()->DrawCircleBillboard(mvDragPos, 0.1f, apFunctions->GetFrustum()->GetForward(), dragCol, 16, 2.0f * gfUIScale);
			apFunctions->SetDepthTest(true);

			apFunctions->SetDepthTestFunc(eDepthTestFunc_LessOrEqual);
			apFunctions->SetBlendMode(eMaterialBlendMode_None);
			apFunctions->GetLowLevelGfx()->DrawLine(mpBodyPicker->mvPos, mvDragPos, dragCol, 2.0f * gfUIScale);

			apFunctions->SetDepthTestFunc(eDepthTestFunc_Greater);
			apFunctions->SetBlendMode(eMaterialBlendMode_Alpha);
			dragCol.a = 0.2f;
			apFunctions->GetLowLevelGfx()->DrawLine(mpBodyPicker->mvPos, mvDragPos, dragCol, 2.0f * gfUIScale);

			apFunctions->SetDepthTestFunc(eDepthTestFunc_Less);
			apFunctions->SetBlendMode(eMaterialBlendMode_None);
		}
		if (gbDrawGrid)
		{
			float fSpan = gfGridSize;
			float fSize = 0.25f;
			float fHalfSpan = fSpan * 0.5f;
			float fY = 0.0f;

			int lHalfNum = (int)(fHalfSpan / fSize);

			for (int i = -lHalfNum; i <= lHalfNum; ++i)
			{
				float fPos = fSize * (float)i;

				apFunctions->GetLowLevelGfx()->DrawLine(
					cVector3f(fPos, fY, fHalfSpan),
					cVector3f(fPos, fY, -fHalfSpan),
					gGridColor,
					gfGridThickness * gfUIScale
				);

				apFunctions->GetLowLevelGfx()->DrawLine(
					cVector3f(fHalfSpan, fY, fPos),
					cVector3f(-fHalfSpan, fY, fPos),
					gGridColor,
					gfGridThickness* gfUIScale
				);
			}
		}

		//apFunctions->GetLowLevelGfx()->DrawBoxMinMax(gpEntity->GetBoundingVolume()->GetMin(),gpEntity->GetBoundingVolume()->GetMax(),cColor(1,1,1,1));
		
		if(gbPhysicsActive && gbDrawPhysicsDebug)
		{
			cColor colBodySh = cColor(0.75f, 0.8f, 0.7f, 1);
			apFunctions->SetDepthTestFunc(eDepthTestFunc_LessOrEqual);
			apFunctions->SetBlendMode(eMaterialBlendMode_None);
			mpPhysicsWorld->RenderDebugGeometry(apFunctions->GetLowLevelGfx(), colBodySh, 2.0f * gfUIScale);

			apFunctions->SetDepthTestFunc(eDepthTestFunc_Greater);
			apFunctions->SetBlendMode(eMaterialBlendMode_Alpha);
			colBodySh.a = 0.1f;
			mpPhysicsWorld->RenderDebugGeometry(apFunctions->GetLowLevelGfx(), colBodySh, 1.0f * gfUIScale);

			apFunctions->SetDepthTestFunc(eDepthTestFunc_Less);
			apFunctions->SetBlendMode(eMaterialBlendMode_None);

			cColor colJoint = cColor(1.0f, 0.75f, 0.0f, 1);
			for(size_t i=0;i<gvJoints.size(); ++i)
			{
				iPhysicsJoint* pJoint = gvJoints[i];

				cVector3f vPivot = pJoint->GetPivotPoint();

				colJoint.a = 1.0f;
				apFunctions->SetDepthTestFunc(eDepthTestFunc_LessOrEqual);
				apFunctions->SetBlendMode(eMaterialBlendMode_None);
				apFunctions->GetLowLevelGfx()->DrawCircleBillboard(vPivot, 0.01f, apFunctions->GetFrustum()->GetForward(), colJoint, 16, 3.0f * gfUIScale);
				apFunctions->GetLowLevelGfx()->DrawLine(vPivot, vPivot + pJoint->GetPinDir() * 0.25f, colJoint, 2.0f * gfUIScale);

				apFunctions->SetDepthTestFunc(eDepthTestFunc_Greater);
				apFunctions->SetBlendMode(eMaterialBlendMode_Alpha);
				colJoint.a = 0.5f;
				apFunctions->GetLowLevelGfx()->DrawCircleBillboard(vPivot, 0.01f, apFunctions->GetFrustum()->GetForward(), colJoint, 16, 2.0f * gfUIScale);
				apFunctions->GetLowLevelGfx()->DrawLine(vPivot, vPivot + pJoint->GetPinDir() * 0.5f, colJoint, 1.0f * gfUIScale);
			}
			apFunctions->SetDepthTest(true);
		}

		if(gbDrawAxes)
		{
			apFunctions->SetDepthTest(false);
			apFunctions->GetLowLevelGfx()->DrawLine(0,cVector3f(1,0,0),cColor(1,0,0,1), gfGridThickness * gfUIScale);
			apFunctions->GetLowLevelGfx()->DrawLine(0,cVector3f(0,1,0),cColor(0,1,0,1), gfGridThickness * gfUIScale);
			apFunctions->GetLowLevelGfx()->DrawLine(0,cVector3f(0,0,1),cColor(0,0,1,1), gfGridThickness * gfUIScale);
			apFunctions->SetDepthTest(true);
		}
   	}
	
	void OnPostTranslucentDraw(cRendererCallbackFunctions *apFunctions)
	{

	}
	
	cWorld *mpWorld;
	iPhysicsWorld *mpPhysicsWorld;
	cBodyPicker *mpBodyPicker;
	cVector3f mvDragPos;
};

//--------------------------------------------------------------------------------


class cMaterialData
{
public:
	tString msName;
	iTexture *mvMaterialTextures[eMaterialTexture_LastEnum];
	cMaterial *mpMat;
};

//--------------------------------------------------------------------------------

class cSimpleUpdate : public iUpdateable
{
public:
	cSimpleUpdate() : iUpdateable("Simple3D")
	{
		mpLowLevelGraphics = gpEngine->GetGraphics()->GetLowLevel();

		////////////////////////////////
		// Init some pointers
		mpCBLightVisible = NULL;
		mpCBLightCastShadows = NULL;
		mpCBPhysicsActive = NULL;
		mpCBRotateModel = NULL;
		
		////////////////////////////////
		// Rendering setup
		gpEngine->GetResources()->GetMaterialManager()->SetTextureFilter(eTextureFilter_Trilinear);
		gpEngine->GetResources()->GetMaterialManager()->SetTextureSizeDownScaleLevel(0);

		////////////////////////////////
		// Setup load
		gpEngine->GetResources()->AddEntityLoader(hplNew(cSimpleObjectLoader,("Object")),true);

		////////////////////////////////
		// Create world
		mpWorld = gpEngine->GetScene()->CreateWorld("Test");
		
		////////////////////////////////
		// Create physics world
		gpEngine->GetPhysics()->LoadSurfaceData("materials.cfg");

		mpPhysicsWorld = gpEngine->GetPhysics()->CreateWorld(true);
		mpPhysicsWorld->SetAccuracyLevel(ePhysicsAccuracy_Medium);
		mpPhysicsWorld->SetWorldSize(-300,300);
		mpPhysicsWorld->SetMaxTimeStep(1.0f / 60.0f);

		mpWorld->SetPhysicsWorld(mpPhysicsWorld);
		
		////////////////////////////////
		// Setup sky box
		mpWorld->SetSkyBoxColor(cColor(0.0f, 1.0f));
		mpWorld->SetSkyBoxActive(true);
		
		////////////////////////////////
		// Render callback
		renderCallback.mpWorld = mpWorld;
		renderCallback.mpPhysicsWorld = mpPhysicsWorld;
		renderCallback.mpBodyPicker = &mBodyPicker;

		////////////////////////////////
		// Create meshes
		cMesh *pMesh =NULL;
		cMeshEntity *pBox = NULL;
				
		/////////////////
		//Floor
		pMesh = gpEngine->GetResources()->GetMeshManager()->CreateMesh("modelview_rect.dae");
		gpFloor = mpWorld->CreateMeshEntity("Floor",pMesh,true);
		gpFloor->SetMatrix(cMath::MatrixScale(6));
		gpFloor->SetRenderFlagBit(eRenderableFlag_ShadowCaster, true);
		//gpFloor->SetVisible(true);

		/*std::vector<iCollideShape*> vShapes;
		for(int i=0; i<1000; ++i)
		{
			cMatrixf mtxOffset;
			if(i%3==0) mtxOffset = cMath::MatrixTranslate(cVector3f(0,-0.05f,0));
			if(i%3==1) mtxOffset = cMath::MatrixTranslate(cVector3f(0,-0.35f,0));
			if(i%3==2) mtxOffset = cMath::MatrixTranslate(cVector3f(0,-0.15f,0));
			vShapes.push_back(mpPhysicsWorld->CreateBoxShape(cVector3f(12,0.1f, 12),&mtxOffset));
		}
		iCollideShape *pShape = mpPhysicsWorld->CreateCompundShape(vShapes);
		gpFloorBody = mpPhysicsWorld->CreateBody("Floor", pShape);*/

		cMatrixf mtxOffset = cMath::MatrixTranslate(cVector3f(0,-0.05f,0));
		iCollideShape *pShape = mpPhysicsWorld->CreateBoxShape(cVector3f(12,0.1f, 12),&mtxOffset);
		gpFloorBody = mpPhysicsWorld->CreateBody("Floor", pShape);
		
		
		/////////////////
		//Entity
		gpEntity = NULL;
		if(gsModelFile != "") 
			LoadModel(gsModelFile);
		else
			mpLowLevelGraphics->SetWindowCaption("HPL2.0 Model Viewer - No model loaded!");

		/////////////////////////////////
		// Create Lights
		cLightSpot *pLightSpot=NULL;
		cLightPoint *pLightPoint=NULL;

		// Main spotlights
		for(int i=0; i<3; ++i)
		{
			cVector3f vPos;

			pLightSpot = mpWorld->CreateLightSpot("SpotLight"+cString::ToString(i),"");
			pLightSpot->SetDiffuseColor(cColor(1,1));
			
			//Key
			if(i==0)
			{
				pLightSpot->SetCastShadows(true);
				pLightSpot->SetDiffuseColor(cColor(5,1));
				vPos = cVector3f(3,4,6);
			}
			//Fill
			else if(i==1)
			{
				pLightSpot->SetCastShadows(true);
				pLightSpot->SetDiffuseColor(cColor(0.3f,0.75f));
				vPos = cVector3f(6,4,1);
			}
			//Back
			else if(i==2)
			{
				pLightSpot->SetCastShadows(true);
				pLightSpot->SetDiffuseColor(cColor(0.2f,0));
				vPos = cVector3f(-1,4,-6);
			}
			
			//Rest
			pLightSpot->SetFOV(cMath::ToRad(110.0f));
			pLightSpot->SetAspect(1.0f);
			pLightSpot->SetRadius(vPos.Length() * 2);
			cVector3f vRot = cMath::GetAngleFromPoints3D(vPos,0);
			pLightSpot->SetMatrix(cMath::MatrixRotate(cVector3f(vRot.x,vRot.y,0),eEulerRotationOrder_XYZ));
			pLightSpot->SetPosition(vPos);
			pLightSpot->SetShadowMapResolution((i == 0) ? eShadowMapResolution_Ultra : eShadowMapResolution_High);
			pLightSpot->SetShadowMapBlurAmount((i == 0) ? eShadowMapBlurAmount_High : eShadowMapBlurAmount_Medium);


			gvLights.push_back(pLightSpot);
		}

		// Box light
		gpLightBox = mpWorld->CreateLightBox("BoxLight");
		gpLightBox->SetVisible(gbAmbientLight);
		gpLightBox->SetSize(cVector3f(50.0f));
		gpLightBox->SetDiffuseColor(cColor(0.1f,1.0f));

			
		/////////////////////////////////
		// Compile world
		mpWorld->Compile(false);

		/////////////////////////////////
		// Load extra

		mpTexDiffuseNull = gpEngine->GetResources()->GetTextureManager()->Create2D("modelview_diffuse_null.jpg",true);
		mpTexNMapNull = gpEngine->GetResources()->GetTextureManager()->Create2D("modelview_nmap_null.jpg",true);
		
		/////////////////////////////////
		// Init variables
		msCurrentFilePath = _W("");
		mfModelRotation =0;
	}
	
	//--------------------------------------------------------------

	void SetupView()
	{
		gpEngine->GetInput()->GetLowLevel()->LockInput(false);
		gpEngine->GetInput()->GetLowLevel()->RelativeMouse(false);

		cRenderSettings *pSettings = gpSimpleCamera->GetViewport()->GetRenderSettings();
		gpSimpleCamera->GetViewport()->AddRendererCallback(&renderCallback);

		gpSimpleCamera->SetMouseMode(true);

		//////////////////////////
		//Set up post effects
		cGraphics *pGraphics = gpEngine->GetGraphics();
		gpPostEffectComp = pGraphics->CreatePostEffectComposite();
		gpSimpleCamera->GetViewport()->SetPostEffectComposite(gpPostEffectComp);
		int lPrio = 100;

		//Bloom
		cPostEffectParams_HDRBloom postBloomParams;
		gpBloom = static_cast<cPostEffect_HDRBloom*>(pGraphics->CreatePostEffect(&postBloomParams));
		gpPostEffectComp->AddPostEffect(gpBloom, lPrio--);
		gpBloom->SetActive(true);

		//Tonemapping & exposure
		cPostEffectParams_Tonemap toneMapParams;
		iPostEffect* pPostEffect_Tonemap = pGraphics->CreatePostEffect(&toneMapParams);
		gpPostEffectComp->AddPostEffect(pPostEffect_Tonemap, lPrio--);
		pPostEffect_Tonemap->SetActive(true);

		//FXAA
		cPostEffectParams_FXAA fxaaParams;
		iPostEffect* pPostEffect_FXAA = pGraphics->CreatePostEffect(&fxaaParams);
		gpPostEffectComp->AddPostEffect(pPostEffect_FXAA, lPrio--);
		pPostEffect_FXAA->SetActive(true);

		CreateGuiWindow();
	}

	//--------------------------------------------------------------

	void OnExit()
	{
		ResetEntitySubMeshes();
	}

	//--------------------------------------------------------------

	cMaterialData* GetMaterialData(const tString& asName, bool abShowErrorMess)
	{
		tString sProperName = cString::GetFileName(cString::SetFileExt(asName,""));

		for(size_t i=0; i< mvMaterialData.size(); ++i)
		{
			
			if(mvMaterialData[i].msName == sProperName) return &mvMaterialData[i];
		}
		
		if(abShowErrorMess)
		{
			cPlatform::CreateMessageBox(_W("Error!"),_W("Could not find material data for '%ls'\n"), cString::To16Char(asName).c_str());
		}

		return NULL;
	}

	tWStringVec GetTextureExtensions(eMaterialTexture aType)
	{
		tWStringVec vExt;
		switch(aType)
		{
		case eMaterialTexture_Diffuse:	vExt.push_back(_W(""));
										break;
		case eMaterialTexture_Alpha:	vExt.push_back(_W("alpha"));
										break;	
		case eMaterialTexture_NMap:		vExt.push_back(_W("nrm"));
										vExt.push_back(_W("bump"));
										break;	
		case eMaterialTexture_Height:	vExt.push_back(_W("height"));
										break;
		case eMaterialTexture_Illumination:		vExt.push_back(_W("illum"));
												break;
		case eMaterialTexture_Specular:	vExt.push_back(_W("spec"));
										break;
		case eMaterialTexture_CubeMap:	vExt.push_back( _W("cube"));
										break;
		case eMaterialTexture_CubeMapAlpha:	vExt.push_back( _W("cube_alpha"));
										break;
		}

		return vExt;
	}

	void CreateDefaultMaterial(cMesh *pMesh, const tString& asName)
	{
		/////////////////////////
		// Get the paths
		tWString sPath = gpEngine->GetResources()->GetFileSearcher()->GetFilePath(pMesh->GetName());		
		if(sPath == _W("")){
			FatalError("Could not find path for mesh file '%s'\n", pMesh->GetName().c_str());
		}
		
		tWString sDir = cString::GetFilePathW(sPath);
		tWString sMatPath = cString::SetFilePathW(cString::To16Char(asName), sDir);

		Log("Creating material file: '%s'\n", cString::To8Char(sMatPath).c_str());
		
		/////////////////////////
		// Create Xml document
		iXmlDocument *pXmlDoc = gpEngine->GetResources()->GetLowLevel()->CreateXmlDocument("Material");
		
		/////////////////////////
		// Main
		cXmlElement *pMainElem = pXmlDoc->CreateChildElement("Main");
		pMainElem->SetAttributeString("Type","SolidDiffuse");
		pMainElem->SetAttributeString("PhysicsMaterial","Default");
		pMainElem->SetAttributeString("DepthTest", "True");
		
		/////////////////////////
		// TextureUnits
		cXmlElement *pTexUnitsElem = pXmlDoc->CreateChildElement("TextureUnits");
		
		//Iterate the texture types
		for(int i=0; i<eMaterialTexture_LastEnum; ++i)
		{
			///////////////////////
			//Set up vars
			eMaterialTexture textureType = (eMaterialTexture)i;
			tString sElementName = gpEngine->GetResources()->GetMaterialManager()->GetTextureString(textureType);
			tWStringVec vExt = GetTextureExtensions(textureType);
			
			///////////////////////
			//Get the file name
			bool bFoundFile = false;
			tStringVec *apFileFormatsVec = gpEngine->GetResources()->GetBitmapLoaderHandler()->GetSupportedTypes();
			tWString sFilePath = _W("");
			for(tStringVecIt it = apFileFormatsVec->begin();it!=apFileFormatsVec->end();++it)
			{
				for(size_t j=0; j<vExt.size(); ++j)
				{
					sFilePath = cString::SetFileExtW(cString::To16Char(asName), _W(""));
					if(vExt[j] != _W("")) sFilePath += _W("_") + vExt[j];
					sFilePath =	cString::SetFilePathW(sFilePath, sDir);
					sFilePath = cString::SetFileExtW(sFilePath, cString::To16Char(*it));
					
					//Log("Test: '%s'\n",cString::To8Char(sFilePath).c_str());
					if(cPlatform::FileExists(sFilePath))
					{
						bFoundFile = true;
						break;
					}
				}
				if(bFoundFile) break;
			}
			if(bFoundFile==false)
			{
				Log("No file for '%s' texture type found\n",sElementName.c_str());
				continue;
			}

			///////////////////////
			//Create element
			cXmlElement *pTexElem = pTexUnitsElem->CreateChildElement(sElementName);
			pTexElem->SetAttributeString("File", cString::To8Char(cString::GetFileNameW(sFilePath)));
			if(textureType==eMaterialTexture_CubeMap)
				pTexElem->SetAttributeString("Type","cube");
			else
				pTexElem->SetAttributeString("Type","2D");
			pTexElem->SetAttributeString("Mipmaps","true");
			pTexElem->SetAttributeString("Wrap","Repeat");
			pTexElem->SetAttributeString("AnimMode","");
			pTexElem->SetAttributeString("AnimFrameTime","");
		}

		/////////////////////////
		// Variables
		cXmlElement *pSpecificVariablesElem = pXmlDoc->CreateChildElement("SpecificVariables");
		iMaterialType *pMatType = gpEngine->GetGraphics()->GetMaterialType("SolidDiffuse");
		if(pMatType)
		{
			for(int i=0; i<pMatType->GetUserVariableNum(); ++i)
			{
				cMaterialUserVariable* pUserVar = pMatType->GetUserVariable(i);
				cXmlElement *pVarElem = pSpecificVariablesElem->CreateChildElement("Var");
				
				pVarElem->SetAttributeString("Name", pUserVar->msName);
				pVarElem->SetAttributeString("Value", pUserVar->msValue);
			}
		}
		

		/////////////////////////
		// Save
		pXmlDoc->SaveToFile(sMatPath);
		hplDelete(pXmlDoc);

		gpEngine->GetResources()->AddResourceDir(sDir, false, "*.*");
	}
	
	//--------------------------------------------------------------
	
	bool DirectoryHasImageFile(const tWString& asPath, const tString& asMatName)
	{
		tWString sFileName = cString::To16Char(cString::SetFilePath(cString::SetFileExt(asMatName,""),""));
		tWString sFilePath = cString::SetFilePathW(sFileName, asPath);

		Log(" Searching for textures in dir: '%s'\n", cString::To8Char(asPath).c_str());
		tStringVec *apFileFormatsVec = gpEngine->GetResources()->GetBitmapLoaderHandler()->GetSupportedTypes();
		for(tStringVecIt it = apFileFormatsVec->begin();it!=apFileFormatsVec->end();++it)
		{
			tWString sNewName = cString::SetFileExtW(sFilePath,cString::To16Char(*it));
			
			if(cPlatform::FileExists(sNewName))
			{
				Log("  Found texture '%s'\n", cString::To8Char(sNewName).c_str());
				return true;
			}
		}
		
		return false;
	}

	//--------------------------------------------------------------
	
	void LoadMaterialData(cMesh *pMesh)
	{
		mvMaterialData.clear();

		tWString sMeshPath = cString::GetFilePathW(pMesh->GetFullPath());
		for(int i=0; i< pMesh->GetSubMeshNum(); ++i)
		{
			cSubMesh *pSubMesh = pMesh->GetSubMesh(i);
			cMaterial *pMat = pSubMesh->GetMaterial();
			tString sMatName = pSubMesh->GetMaterialName();

			Log("Loading material data for '%s'\n", pSubMesh->GetName().c_str());

			///////////////////////
			//If a material is found, then make sure that it is valid. Meaning:
			// - It is in the same directory has the mesh
			// - It is NOT in the same directory as much AND there is no image file in the directory either.
            if(pMat)
			{
				tWString sMathPath = cString::GetFilePathW(pMat->GetFullPath());
				if(sMathPath != sMeshPath && DirectoryHasImageFile(sMeshPath, sMatName))
				{
					Log(" Material path: '%s' and mesh path '%s' does not match! Valid textures also found in mesh path!\n",
						cString::To8Char(sMathPath).c_str(), cString::To8Char(sMeshPath).c_str());
					pSubMesh->SetMaterial(NULL);
					pMat = NULL;
				}
			}

			//////////////////////////
			//Check if some material data is already loaded
			cMaterialData *pExistingMatData = GetMaterialData(sMatName, false);
			if(pExistingMatData)
			{
				Log(" Already found material data!\n");
				if(pMat==NULL) 
				{
					pExistingMatData->mpMat->IncUserCount();
					pSubMesh->SetMaterial(pExistingMatData->mpMat);
				}
				continue;
			}
			
			mvMaterialData.push_back(cMaterialData());
			cMaterialData *pMatData = &mvMaterialData[mvMaterialData.size()-1];
			pMatData->msName =  cString::GetFileName(cString::SetFileExt(sMatName,""));

			//Log(" Create Mat data: '%s'\n", pMatData->msName.c_str());

			if(pMat)
			{
				Log(" Using existing material!\n");
				//CreateDefaultMaterial(pMesh, sMatName+"_temp");

				pMatData->mpMat = pMat;
				for(int j=0; j<eMaterialTexture_LastEnum; ++j)
				{
					pMatData->mvMaterialTextures[j] = pMat->GetTexture((eMaterialTexture)j);
				}
			}
			else
			{
				Log(" Create default material!\n");
				CreateDefaultMaterial(pMesh, sMatName);

				tString sMeshPath = cString::GetFilePath(cString::To8Char(pMesh->GetFullPath()));
				tString sMatPath = cString::SetFilePath(sMatName, sMeshPath);
				
				pMat = gpEngine->GetResources()->GetMaterialManager()->CreateMaterial(sMatPath);
				if(pMat==NULL) FatalError("Created material '%s' could not be loaded!\n",sMatPath.c_str());

				pMatData->mpMat = pMat;
				pSubMesh->SetMaterial(pMat);
				
				for(int j=0; j<eMaterialTexture_LastEnum; ++j)
				{
					pMatData->mvMaterialTextures[j] = pMat->GetTexture((eMaterialTexture)j);
				}
				
			}	
		}
	}

	//--------------------------------------------------------------

	void LoadModel(const tString& asFileName)
	{
		//////////////////////////////////////
		// Destroy stuff
		if(gpEntity != NULL)
		{
			ResetEntitySubMeshes();
			mpWorld->DestroyMeshEntity(gpEntity);

			for(size_t i=0; i<gvBodies.size(); ++i)
			{
				mpPhysicsWorld->DestroyBody(gvBodies[i]);
			}
			
			for(size_t i=0; i<gvSoundEntities.size(); ++i)
				mpWorld->DestroySoundEntity(gvSoundEntities[i]);
			
			for(size_t i=0; i<gvParticleSystems.size(); ++i)
				mpWorld->DestroyParticleSystem(gvParticleSystems[i]);
			
			for(size_t i=0; i<gvBillboards.size(); ++i)
				mpWorld->DestroyBillboard(gvBillboards[i]);

			for(size_t i=0; i<gvModelLights.size(); ++i)
				mpWorld->DestroyLight(gvModelLights[i]);

			gvJoints.clear();
			gvBodies.clear();
			gvBodyStartMatrix.clear();
			gvSoundEntities.clear();
			gvParticleSystems.clear();
			gvBillboards.clear();
			gvModelLights.clear();


			for(size_t i=0; i<mvMaterialData.size(); ++i)
			{
				cMaterialData& matData =mvMaterialData[i];
				//Log("UserCount%d: %d\n", i, matData.mpMat->GetUserCount());
			}
			mvMaterialData.clear();
		}
		gpEntity = NULL;
		cMesh *pMesh = NULL;

		tString sExt = cString::ToLowerCase(cString::GetFileExt(asFileName));

		bool bIsGLTF = (sExt == "gltf" || sExt == "glb");

		if (mpAddAnimButton)
		{
			mpAddAnimButton->SetEnabled(!bIsGLTF);
		}

		///////////////////
		// Model files
		if (sExt == "dae" || sExt == "dae_anim" || sExt == "msh" || bIsGLTF)
		{
			pMesh = gpEngine->GetResources()->GetMeshManager()->CreateMesh(asFileName);
			if(pMesh==NULL) FatalError("Could not load '%s'\n", asFileName.c_str());
			gpEntity = mpWorld->CreateMeshEntity("Model",pMesh,false);
			gpEntity->SetRenderFlagBit(eRenderableFlag_ShadowCaster, true);
			
			cMatrixf mtxTransform = cMatrixf::Identity;
			//mtxTransform = cMath::MatrixScale(0.848f);
			//mtxTransform = cMath::MatrixRotate(cVector3f(0,kPi2f,0),eEulerRotationOrder_XYZ);
			//mtxTransform.SetTranslation(cVector3f(0,1,0));

			gpEntity->SetMatrix(mtxTransform);

			CreatePhysicaModelFromMesh(pMesh, gpEntity,gpEntity->GetWorldMatrix());
		}
		///////////////////
		// Entity files
		else if(sExt == "ent")
		{
			//NOte: because of strange stuff made in viewer, scale does not work well with physics!
			cMatrixf mtxTransform = cMatrixf::Identity;
			//mtxTransform = cMath::MatrixScale(0.3f);
			//mtxTransform = cMath::MatrixRotate(cVector3f(0,kPi2f,0),eEulerRotationOrder_XYZ);
			//mtxTransform.SetTranslation(cVector3f(0,1,0));
			
			gpEntity = (cMeshEntity*)mpWorld->CreateEntity("Model",mtxTransform,asFileName,-1,true, cVector3f(1.0f) );
			if(gpEntity==NULL) FatalError("Could not load '%s'\n", asFileName.c_str());
			pMesh = gpEntity->GetMesh();
		}

		gpFloor->SetPosition(cVector3f(0,gpEntity->GetBoundingVolume()->GetMin().y - 0.5f ,0));
		gpFloorBody->SetPosition(gpFloor->GetWorldPosition());
		
		if(pMesh)
		{
			LoadMaterialData(pMesh);
		}

		glOnLoadAnimationState = 1;
		glCurrentAnimaiton = 0;

		if(glAnimationState==1 && gpEntity->GetAnimationStateNum() > 0)
		{
			gpEntity->Play(glCurrentAnimaiton,true,true);
		}
		
		///////////////////////////////
		// If skeleton and no animation turn on skeleton physics
		if(pMesh->GetSkeleton() && gpEntity->GetAnimationStateNum()>0)
		{
			gbPhysicsActive = false;
		}

		if(mpCBPhysicsActive)
			mpCBPhysicsActive->SetChecked(gbPhysicsActive);
		else
			SetPhysicsActive(gbPhysicsActive);

		mpLowLevelGraphics->SetWindowCaption("HPL2.0 Model Viewer - "+cString::GetFileName(asFileName));

		Log("--------- MODEL INFO ------------------\n");

		//gpEntity->SetNormalizeAnimationWeights(false);

		//MESH data
		Log(" MESH\n");
		Log("  Mesh path: '%s'\n", cString::To8Char(pMesh->GetFullPath()).c_str());
		Log("  Submeshes: %d\n", pMesh->GetSubMeshNum());
		int lTotalPolygons =0;
		for(int i=0; i<pMesh->GetSubMeshNum(); ++i)
		{
			cSubMeshEntity *pSubEnt = gpEntity->GetSubMeshEntity(i);
			cSubMesh *pSubMesh = pMesh->GetSubMesh(i);
			int lPolygons = pSubMesh->GetVertexBuffer()->GetVertexNum()/3;
			
			Log("   Name: '%s' \n", pSubMesh->GetName().c_str());
			Log("   Material: '%s' \n", pSubMesh->GetMaterialName().c_str());
			Log("   Polycount: %d\n", lPolygons);
			Log("   -----\n");
			
			lTotalPolygons += lPolygons;
		}
		Log("  Total Polycount: %d\n", lTotalPolygons);
		Log("  Nodes: %d\n", pMesh->GetNodeNum());
		for(int i=0; i<pMesh->GetNodeNum(); ++i)
		{
			cNode3D *pNode = pMesh->GetNode(i);
			cNode3D *pParent = pNode->GetParent();
			Log("   Name: '%s' Parent: '%s'\n",pNode->GetName().c_str(), pParent ? pParent->GetName().c_str() : "None");
			Log("    Local Transform: %s\n", pNode->GetLocalMatrix().ToString().c_str());
		}
		
		//ANIMATION DATA
        if(pMesh->GetAnimationNum() > 0)
		{
			Log("\n");

			Log(" ANIMATION\n");
			for(int i=0; i<pMesh->GetAnimationNum(); ++i)
			{
				cAnimation *pAnim = pMesh->GetAnimation(i);
				
				Log("  Name: '%s'\n", pAnim->GetName().c_str());
				Log("  Tracks: %d\n", pAnim->GetTrackNum());
				Log("  Length: %f\n", pAnim->GetLength());

				for(int track =0; track < pAnim->GetTrackNum(); ++track)
				{
					cAnimationTrack *pTrack = pAnim->GetTrack(track);
					Log("   Name: '%s' Keyframes: %d\n",pTrack->GetName().c_str(),pTrack->GetKeyFrameNum());

					//if(	cString::GetFirstStringPos(pTrack->GetName(),"joint5") >= 0 ||
					//	cString::GetFirstStringPos(pTrack->GetName(),"joint6") >= 0)
					if(false)
					{
						pTrack->Smooth(1.0f/30.0f * 4.0f, 0.5f, 4, true, true);
						for(int frame =0; frame <pTrack->GetKeyFrameNum(); ++frame)
						{
							cKeyFrame *pFrame = pTrack->GetKeyFrame(frame);
							Log("    %f (%s) | (%f %f %f %f)\n", pFrame->time,pFrame->trans.ToString().c_str(),
												pFrame->rotation.v.x, pFrame->rotation.v.y, pFrame->rotation.v.z,
												pFrame->rotation.w);
						}
						Log("-------\n\n");
					}
					else if(pTrack->GetKeyFrameNum()>0)
					{
						/*cKeyFrame *pFirst = pTrack->GetKeyFrame(0);
						for(int frame =1; frame <pTrack->GetKeyFrameNum(); ++frame)
						{
							cKeyFrame *pFrame = pTrack->GetKeyFrame(frame);
							pFrame->rotation = pFirst->rotation;
							pFrame->trans = pFirst->trans;
						}*/
					}
				}
				Log(" -----\n");


				Log(" - ANIM DEBUG:\n");
				//ANIMATION DEBUG
				/*cAnimationTrack *pKnee1 = pAnim->GetTrackByName("servant_grunt_A_joint5");
				cAnimationTrack *pKnee2 = pAnim->GetTrackByName("servant_grunt_A_joint6");
				pKnee1->Smooth(0.3f, 1.0f, 10, true, true);
				pKnee2->Smooth(0.3f, 1.0f, 10, true, true);
				cQuaternion qAvgRatio(0,0,0,0);
				float fCount =0;
				for(int frame =0; frame <pKnee1->GetKeyFrameNum(); ++frame)
				{
					cKeyFrame *pKnee1Frame = pKnee1->GetKeyFrame(frame);
					cKeyFrame *pKnee2Frame = pKnee2->GetKeyFrame(frame);
					Log("    %f (%f %f) vs (%f %f) ratio: (%f %f)\n", pKnee1Frame->time,
						pKnee1Frame->rotation.v.z, pKnee1Frame->rotation.w,
						pKnee2Frame->rotation.v.z, pKnee2Frame->rotation.w,
						pKnee1Frame->rotation.v.z / pKnee2Frame->rotation.v.z, pKnee1Frame->rotation.w / pKnee2Frame->rotation.w
						);
					qAvgRatio.v.x = pKnee2Frame->rotation.v.x==0 ? 0.0f : (qAvgRatio.v.x + (pKnee1Frame->rotation.v.x / pKnee2Frame->rotation.v.x) );
					qAvgRatio.v.y = pKnee2Frame->rotation.v.y==0 ? 0.0f : (qAvgRatio.v.y + (pKnee1Frame->rotation.v.y / pKnee2Frame->rotation.v.y) );
					qAvgRatio.v.z = pKnee2Frame->rotation.v.z==0 ? 0.0f : (qAvgRatio.v.z + (pKnee1Frame->rotation.v.z / pKnee2Frame->rotation.v.z) );
					qAvgRatio.w = qAvgRatio.w + (pKnee1Frame->rotation.w / pKnee2Frame->rotation.w);
					fCount++;
               	}
				qAvgRatio = qAvgRatio * (1.0f / fCount);
				Log("Count: %f AvgRatio: (%f %f %f %f)\n", fCount, qAvgRatio.v.x, qAvgRatio.v.y, qAvgRatio.v.z, qAvgRatio.w);
				for(int frame =0; frame <pKnee1->GetKeyFrameNum(); ++frame)
				{
					cKeyFrame *pKnee1Frame = pKnee1->GetKeyFrame(frame);
					cKeyFrame *pKnee2Frame = pKnee2->GetKeyFrame(frame);

					pKnee1Frame->rotation.v = pKnee2Frame->rotation.v;// * qAvgRatio.v;
					pKnee1Frame->rotation.w = pKnee2Frame->rotation.w;// * qAvgRatio.w;
					//pKnee1Frame->rotation.Normalize();

					Log("    %f (%f %f) vs (%f %f) ratio: (%f %f)\n", pKnee1Frame->time,
						pKnee1Frame->rotation.v.z, pKnee1Frame->rotation.w,
						pKnee2Frame->rotation.v.z, pKnee2Frame->rotation.w,
						pKnee1Frame->rotation.v.z / pKnee2Frame->rotation.v.z, pKnee1Frame->rotation.w / pKnee2Frame->rotation.w
						);
				}*/
				


				Log(" -----\n");
			}

			
		}

		

		


		//SKELETON DATA
		if(pMesh->GetSkeleton())
		{
			Log("\n");

			Log(" SKELETON\n");
			cSkeleton *pSkeleton = pMesh->GetSkeleton();
			Log("  Bones: %d\n", pSkeleton->GetBoneNum());
			for(int bone = 0; bone != pSkeleton->GetBoneNum(); ++bone)
			{
				cBone *pBone = pSkeleton->GetBoneByIndex(bone);

				Log("   Name: '%s' Pos: (%s)\n", pBone->GetName().c_str(), pBone->GetLocalTransform().GetTranslation().ToString().c_str());
				//Log("   BindPos: %s\n", pBone->GetLocalTransform().ToString().c_str());
			
				//Log(" -----\n");
			}
		}
		


		Log("---------------------------------------\n");

	}
	
	//--------------------------------------------------------------

	void CreatePhysicaModelFromMesh(cMesh *apMesh, cMeshEntity *apEntity, const cMatrixf& a_mtxTransform)
	{
		gvBodyStartMatrix.clear();

		for(int sub=0; sub<apMesh->GetSubMeshNum(); ++sub)
		{
			cSubMesh *pSubMesh = apMesh->GetSubMesh(sub);
			cSubMeshEntity *pSubEnt =  apEntity->GetSubMeshEntity(sub);
			iPhysicsBody* pBody=NULL;

			///////////////////
			// Mesh Shape
			if(	cString::Sub(pSubMesh->GetName(),0,9)== "_collider" ||
				cString::Sub(pSubMesh->GetName(),0,13)== "_charcollider")
			{
				iCollideShape *pShape = mpPhysicsWorld->CreateMeshShape(pSubMesh->GetVertexBuffer());

				pBody = mpPhysicsWorld->CreateBody("Body",pShape);

				pBody->SetMatrix(cMath::MatrixMul(a_mtxTransform, pSubMesh->GetLocalTransform()));
			}
			//////////////////
			// Normal Shape
			else
			{
				iCollideShape *pShape = pSubMesh->CreateCollideShape(mpPhysicsWorld);
				
				if(pShape != NULL)
				{
					pBody = mpPhysicsWorld->CreateBody("Body",pShape);
					pBody->SetMatrix(a_mtxTransform);
					pBody->AddChild(pSubEnt);
				}
			}
			if(pBody==NULL) continue;

			pBody->SetMass(0);
			
			gvBodies.push_back(pBody);

			gvBodyStartMatrix.push_back(pBody->GetWorldMatrix());
		}
	}

	//--------------------------------------------------------------

	void InitGuiAfterLoad()
	{	
		if(gpEntity==NULL) return;
	}

	//--------------------------------------------------------------

	void ResetEntitySubMeshes()
	{
		if(gpEntity == NULL) return;
		
		cMesh *pMesh = gpEntity->GetMesh();
		for(int i=0; i< pMesh->GetSubMeshNum(); ++i)
		{
			cSubMesh *pSubMesh = pMesh->GetSubMesh(i);
			cMaterial *pMat = pSubMesh->GetMaterial();

			cMaterialData *pMatData = GetMaterialData(pSubMesh->GetMaterialName(), true);
			if(pMatData == NULL) continue;

			for(int j=0; j<eMaterialTexture_LastEnum; ++j)
			{
				pMat->SetTexture((eMaterialTexture)j, pMatData->mvMaterialTextures[j]);				
			}
		}
	}
	
	//--------------------------------------------------------------

	void SetupMaterialTextureCheckBoxes()
	{
		if(gpEntity == NULL) return;

		cMesh *pMesh = gpEntity->GetMesh();

		//Reset all check boxes
		for(int j=0; j<eMaterialTexture_LastEnum; ++j)
		{
			if (mpCBMaterialTexture[j])
			{
				mpCBMaterialTexture[j]->SetEnabled(false);
				mpCBMaterialTexture[j]->SetChecked(false);
			}
		}

		for(int i=0; i< pMesh->GetSubMeshNum(); ++i)
		{
			cSubMesh *pSubMesh = pMesh->GetSubMesh(i);
			cMaterial *pMat = pSubMesh->GetMaterial();

			cMaterialData *pMatData = GetMaterialData(pSubMesh->GetMaterialName(), true);
			if(pMatData == NULL)continue;
			
			for(int j=0; j<eMaterialTexture_LastEnum; ++j)
			{
				//If any sub mesh has this texture, enable the check button.
				if(pMatData->mvMaterialTextures[j]) 
				{
					mpCBMaterialTexture[j]->SetEnabled(true);
					mpCBMaterialTexture[j]->SetChecked(true);
				}
			}
		}
	}

	//--------------------------------------------------------------

	void SetupAnimationComboBox()
	{
		if (gpEntity == NULL) return;

		mpCBAnimations->ClearItems();

		cMesh* pMesh = gpEntity->GetMesh();

		tString sExt = pMesh ? cString::ToLowerCase( cString::GetFileExt( cString::To8Char(pMesh->GetFullPath()))) : "";

		bool bIsGLTF = (sExt == "gltf" || sExt == "glb");

		for (int i = 0; i < gpEntity->GetAnimationStateNum(); ++i)
		{
			cAnimationState* pAnimation = gpEntity->GetAnimationState(i);
			tString sName = pAnimation->GetName();

			///////////////////
			// glTF uses proper anim names
			if (bIsGLTF)
			{
				cAnimation* pClip = pAnimation->GetAnimation();

				if (pClip && pClip->GetAnimationName()[0] != '\0')
				{
					sName = pClip->GetAnimationName();
				}
			}

			mpCBAnimations->AddItem(cString::GetFileNameW(cString::To16Char(sName)).c_str());
		}

		if (gpEntity->GetAnimationStateNum() > 0)
			glCurrentAnimaiton = 0;
		else
			glCurrentAnimaiton = -1;

		mpCBAnimations->SetSelectedItem(glCurrentAnimaiton);
	}

	//--------------------------------------------------------------

	void SetRagdollActive(bool abX)
	{
		if(gpEntity==NULL) return;
		if(gpEntity->GetMesh()->GetSkeleton()==NULL) return;

		gbRagdollActive = abX;

		gpEntity->SetSkeletonPhysicsActive(gbRagdollActive);

		if(gbRagdollActive)
		{
			gpEntity->Stop();
			gpEntity->AlignBodiesToSkeleton(false);
		}
		else
		{
			if(gpEntity->GetAnimationStateNum() >0 && glCurrentAnimaiton>=0)
			{
				gpEntity->GetAnimationState(glCurrentAnimaiton)->SetActive(true);
			}
		}
	}

	//--------------------------------------------------------------

	void SetPhysicsActive(bool abX)
	{
		gbPhysicsActive = abX;

		if(gvBodies.empty()) return;

		SetRagdollActive(gbPhysicsActive);
		
		if(gbPhysicsActive)
		{
			for(size_t i=0; i<gvBodies.size(); ++i)
			{
				iPhysicsBody *pBody = gvBodies[i];
				pBody->Enable();
				pBody->SetActive(true);
			}
		}
		else
		{
			for(size_t i=0; i<gvBodies.size(); ++i)
			{
				iPhysicsBody *pBody = gvBodies[i];
				pBody->Enable();
				pBody->SetActive(false);
				pBody->SetLinearVelocity(0);
				pBody->SetAngularVelocity(0);
				//pBody->SetMatrix(gvBodyStartMatrix[i]);
			}
		}
		
		if(gpEntity) gpEntity->SetMatrix(cMatrixf::Identity);
		mfModelRotation =0;
	}

	//--------------------------------------------------------------

	void CreateGuiWindow()
	{
		cWidgetCheckBox *pCheckBox=NULL;
		cWidgetButton *pButton = NULL;
		cWidgetComboBox *pComboBox = NULL;
		cWidgetLabel *pLabel = NULL;
		cWidgetGroup *pGroup = NULL;
		cWidgetSlider *pSlider = NULL;

		cGuiSet *pSet = gpSimpleCamera->GetSet();

		cRenderSettings *pSettings = gpSimpleCamera->GetViewport()->GetRenderSettings();
		
		///////////////////////////
		//Window
		cVector2f vWinSize = cVector2f(350, 700);
		vWinSize.x *= gfUIScale;
		vWinSize.y *= gfUIScale;
		
		cVector3f vWindowPos = cVector3f(pSet->GetVirtualSize().x - (vWinSize.x + gfUIPadding), gfUIPadding, 0);
		mpOptionWindow = pSet->CreateWidgetWindow(0, vWindowPos, vWinSize,_W("Model Viewer Toolbar") );
		
		const float fStartY = 35 * gfUIScale;

		///////////////////////////
		//Frame
		cVector3f vFramePos = cVector3f(gfUIPadding, fStartY, 0.1f);
		cVector2f vFrameSize = vWinSize;
		vFrameSize.y -= fStartY + gfUIPadding;
		vFrameSize.x -= gfUIPadding * 2;

		cWidgetFrame *pRootFrame = pSet->CreateWidgetFrame(vFramePos, vFrameSize, true, mpOptionWindow,false,true);

		///////////////////////////
		// Groups
		cVector2f vGroupsSize;
		vGroupsSize.x = vFrameSize.x - ((gfUIPadding * 2) + pSet->GetSkin()->GetAttribute(eGuiSkinAttribute_FrameSliderWidth).x);
		vGroupsSize.y = -1;

		cVector3f vPos = (0, 0, 0.1f);
		float fInputWidth;
		cVector2f vButtonSize;
		const float fFontY = pSet->GetSkin()->GetFont(eGuiSkinFont_Default)->mvSize.y;

		///////////////////////////
		// Loading
		{
			///////////////////
			// Group
			vPos.x = gfUIPadding;
			vPos.y = gfUIPadding;

			pGroup = pSet->CreateWidgetGroup(vPos, vGroupsSize,_W("Loading"),pRootFrame);

			///////////////////
			// Input
			
			fInputWidth = pGroup->GetSize().x - (gfUIPadding * 2);
			vButtonSize = cVector2f(fInputWidth, fFontY * 1.25f);
			
			//Load File
			pButton = pSet->CreateWidgetButton(vPos, vButtonSize,_W("Load Model"),pGroup);
			pButton->AddCallback(eGuiMessage_ButtonPressed,this, kGuiCallback(PressLoadModel));
			vPos.y += pButton->GetSize().y + gfUIPadding;

			//Reload File
			pButton = pSet->CreateWidgetButton(vPos, vButtonSize,_W("Reload"),pGroup);
			pButton->AddCallback(eGuiMessage_ButtonPressed,this, kGuiCallback(PressReload));
			vPos.y += pButton->GetSize().y + gfUIPadding;

			//Group end
			vGroupsSize.y = vPos.y;
			pGroup->SetSize(vGroupsSize);
		}

		vPos.y = pGroup->GetLocalPosition().y + pGroup->GetSize().y + gfUIPadding;

		///////////////////////////
		// Environment
		{
			///////////////////
			// Group
			
			pGroup = pSet->CreateWidgetGroup(vPos, vGroupsSize,_W("Environment"),pRootFrame);

			///////////////////
			// Input
			vPos.y = gfUIPadding;

			//Grid and Axes
			pCheckBox = pSet->CreateWidgetCheckBox(vPos,-1,_W("Draw Grid"),pGroup);
			pCheckBox->SetChecked(gbDrawGrid);
			pCheckBox->AddCallback(eGuiMessage_CheckChange,this, kGuiCallback(ChangeDrawGrid));
			vPos.y += pCheckBox->GetSize().y + gfUIPadding;
			
			pCheckBox = pSet->CreateWidgetCheckBox(vPos,-1,_W("Draw Axes"),pGroup);
			pCheckBox->SetChecked(gbDrawAxes);
			pCheckBox->AddCallback(eGuiMessage_CheckChange,this, kGuiCallback(ChangeDrawAxes));
			vPos.y += pCheckBox->GetSize().y + gfUIPadding;

			pCheckBox = pSet->CreateWidgetCheckBox(vPos,-1,_W("Draw Floor"),pGroup);
			pCheckBox->SetChecked(gpFloor->IsVisible());
			pCheckBox->AddCallback(eGuiMessage_CheckChange,this, kGuiCallback(ChangeDrawFloor));
			vPos.y += pCheckBox->GetSize().y + gfUIPadding;


			pCheckBox = pSet->CreateWidgetCheckBox(vPos,-1,_W("Show Bad Vertices"),pGroup);
			pCheckBox->SetChecked(gbShowInvalidVertices);
			pCheckBox->AddCallback(eGuiMessage_CheckChange,this, kGuiCallback(ChangeShowInvalidVertices));
			pCheckBox->SetToolTip(_W("Yellow: too many binds + bad normal\nCyan: no binds + bad normal\nRed: too many binds\nBlue: no binds\nGreen: bad normal only"));

			vPos.y += pCheckBox->GetSize().y + gfUIPadding;

			//Background color
			pLabel = pSet->CreateWidgetLabel(vPos,cVector2f(fInputWidth, fFontY),_W("Background:"),pGroup);
			vPos.y += pLabel->GetSize().y;

			pComboBox = pSet->CreateWidgetComboBox(vPos,fInputWidth,_W(""),pGroup);
			pComboBox->AddItem(_W("Black"));
			pComboBox->AddItem(_W("Grey"));
			pComboBox->AddItem(_W("White"));
			pComboBox->SetSelectedItem(0);
			pComboBox->AddCallback(eGuiMessage_SelectionChange,this, kGuiCallback(ChangeBackgroundColor));
			vPos.y += pComboBox->GetSize().y + gfUIPadding;
			
			//Group end
			vGroupsSize.y = vPos.y;
			pGroup->SetSize(vGroupsSize);
		}

		vPos.y = pGroup->GetLocalPosition().y + pGroup->GetSize().y + gfUIPadding;

		///////////////////////////
		// Model
		{
			//Group
			pGroup = pSet->CreateWidgetGroup(vPos,vGroupsSize,_W("Model"),pRootFrame);

			vPos.y = gfUIPadding;

			//Rotate and show AABB
			pCheckBox = pSet->CreateWidgetCheckBox(vPos,-1,_W("Rotate"),pGroup);
			pCheckBox->AddCallback(eGuiMessage_CheckChange,this, kGuiCallback(ChangeRotateModel));
			mpCBRotateModel = pCheckBox;
			vPos.y += pCheckBox->GetSize().y + gfUIPadding;

			pCheckBox = pSet->CreateWidgetCheckBox(vPos,-1,_W("Show AABB"),pGroup);
			pCheckBox->SetChecked(gbDrawBoundingBox);
			pCheckBox->AddCallback(eGuiMessage_CheckChange,this, kGuiCallback(ChangeShowAABB));
			vPos.y += pCheckBox->GetSize().y + gfUIPadding;

			//Material Textures
			tWString sTextureName[] =
			{
				_W("Diffuse"),
				_W("NMap"),
				_W("Specular"),
				_W("Alpha"),
				_W("Height"),
				_W("Illumination"),
				_W("CubeMap"),
				_W("DissolveAlpha"),
				_W("CubeMapAlpha"),
				_W("Special")
			};

			pLabel = pSet->CreateWidgetLabel(vPos, cVector2f(fInputWidth, fFontY), _W("Material Textures:"), pGroup);
			vPos.y += pLabel->GetSize().y + (gfUIPadding * 0.5f);

			for(int i=0; i<eMaterialTexture_LastEnum; ++i)
			{
				eMaterialTexture tex = (eMaterialTexture)i;

				if (tex == eMaterialTexture_Special) continue;

				pCheckBox = pSet->CreateWidgetCheckBox(vPos,-1,sTextureName[i],pGroup);
				pCheckBox->AddCallback(eGuiMessage_CheckChange,this, kGuiCallback(ChangeMaterialTexture));
				pCheckBox->SetUserValue(i);
				pCheckBox->SetEnabled(false);
				mpCBMaterialTexture[i] = pCheckBox;

				vPos.y += pCheckBox->GetSize().y + (gfUIPadding * 0.5f);
				
				if (tex == eMaterialTexture_Height)
				{
					vPos.x = pGroup->GetSize().x / 2;
					vPos.y = pLabel->GetLocalPosition().y + pLabel->GetSize().y;
				}
			}
			vPos.x = gfUIPadding;
			vPos.y = vPos.y = pLabel->GetLocalPosition().y + pLabel->GetSize().y + (gfUIPadding * 0.5f) + ((pCheckBox->GetSize().y + (gfUIPadding * 0.5f)) * 5) + gfUIPadding;

			//Group end
			vGroupsSize.y = vPos.y;
			pGroup->SetSize(vGroupsSize);
			SetupMaterialTextureCheckBoxes();
		}

		vPos.y = pGroup->GetLocalPosition().y + pGroup->GetSize().y + gfUIPadding;

		//////////////////////////
		//Animation
		{
			//Group
			pGroup = pSet->CreateWidgetGroup(vPos, vGroupsSize, _W("Animation"), pRootFrame);

			vPos.y = gfUIPadding;

			//Skeleton and add animation
			pCheckBox = pSet->CreateWidgetCheckBox(vPos, -1,_W("Show Skeleton"),pGroup);
			pCheckBox->SetChecked(gbDrawSkeleton);
			pCheckBox->AddCallback(eGuiMessage_CheckChange,this, kGuiCallback(ChangeDrawSkeleton));
			vPos.y += pCheckBox->GetSize().y + gfUIPadding;

			pButton = pSet->CreateWidgetButton(vPos, vButtonSize,_W("Add Anim."),pGroup);
			pButton->AddCallback(eGuiMessage_ButtonPressed,this, kGuiCallback(PressAddAnimation));
			mpAddAnimButton = pButton;
			vPos.y += pButton->GetSize().y + gfUIPadding;

			//Current animation label
			pLabel = pSet->CreateWidgetLabel(vPos,cVector2f(fInputWidth, fFontY),_W("Current Anim.:"),pGroup);
			vPos.y += pLabel->GetSize().y;

			//Current animation combo box
			pComboBox = pSet->CreateWidgetComboBox(vPos,fInputWidth,_W(""),pGroup);
			pComboBox->AddCallback(eGuiMessage_SelectionChange,this, kGuiCallback(ChangeAnimation));
			pComboBox->SetSelectedItem(-1);
			mpCBAnimations = pComboBox;
			vPos.y += pComboBox->GetSize().y + (gfUIPadding *0.25f);

			//Stop, pause and play
			pButton = pSet->CreateWidgetButton(vPos, vButtonSize,_W("Stop"),pGroup);
			pButton->AddCallback(eGuiMessage_ButtonPressed,this, kGuiCallback(PressStopButton));
			vPos.y += pButton->GetSize().y + (gfUIPadding * 0.25f);

			pButton = pSet->CreateWidgetButton(vPos, vButtonSize, _W("Pause"), pGroup);
			pButton->AddCallback(eGuiMessage_ButtonPressed, this, kGuiCallback(PressPauseButton));
			vPos.y += pButton->GetSize().y + (gfUIPadding * 0.25f);

			pButton = pSet->CreateWidgetButton(vPos, vButtonSize, _W("Play"), pGroup);
			pButton->AddCallback(eGuiMessage_ButtonPressed, this, kGuiCallback(PressPlayButton));
			vPos.y += pButton->GetSize().y + gfUIPadding;

			//Group end
			vGroupsSize.y = vPos.y;
			pGroup->SetSize(vGroupsSize);
			SetupAnimationComboBox();
		}

		vPos.y = pGroup->GetLocalPosition().y + pGroup->GetSize().y + gfUIPadding;

		//////////////////////////
		//Physics
		{
			//Group
			pGroup = pSet->CreateWidgetGroup(vPos, vGroupsSize, _W("Physics"), pRootFrame);
			vPos.y = gfUIPadding;

			//Active and Debug
			pCheckBox = pSet->CreateWidgetCheckBox(vPos,-1,_W("Active"),pGroup);
			pCheckBox->SetChecked(gbPhysicsActive);
			pCheckBox->AddCallback(eGuiMessage_CheckChange,this, kGuiCallback(ChangePhysicsActive));
			mpCBPhysicsActive = pCheckBox;
			vPos.y += pCheckBox->GetSize().y + gfUIPadding;

			pCheckBox = pSet->CreateWidgetCheckBox(vPos, -1,_W("Draw Debug"),pGroup);
			pCheckBox->AddCallback(eGuiMessage_CheckChange,this, kGuiCallback(ChangeDrawDebug));
			vPos.y += pCheckBox->GetSize().y + (gfUIPadding*0.5f);

			//Accuracy
			pLabel = pSet->CreateWidgetLabel(vPos, cVector2f(fInputWidth, fFontY), _W("Accuracy:"), pGroup);
			vPos.y += pLabel->GetSize().y;

			pComboBox = pSet->CreateWidgetComboBox(vPos, fInputWidth, _W(""), pGroup);
			pComboBox->AddItem(_W("Low"));
			pComboBox->AddItem(_W("Medium"));
			pComboBox->AddItem(_W("High"));
			pComboBox->SetSelectedItem(mpPhysicsWorld->GetAccuracyLevel());
			pComboBox->AddCallback(eGuiMessage_SelectionChange,this, kGuiCallback(ChangeAccuracy));
			vPos.y += pComboBox->GetSize().y + gfUIPadding;

			//Group end
			vGroupsSize.y = vPos.y;
			pGroup->SetSize(vGroupsSize);
		}

		vPos.y = pGroup->GetLocalPosition().y + pGroup->GetSize().y + gfUIPadding;

		///////////////////////////
		// Lights
		{
			//Group
			pGroup = pSet->CreateWidgetGroup(vPos,vGroupsSize,_W("Lights"),pRootFrame);

			vPos.y = gfUIPadding;

			//Ambient
			pCheckBox = pSet->CreateWidgetCheckBox(vPos,-1,_W("Ambient lighting"),pGroup);
			pCheckBox->SetChecked(gbAmbientLight);
			pCheckBox->AddCallback(eGuiMessage_CheckChange,this, kGuiCallback(ChangeAmbientLight));
			vPos.y += pCheckBox->GetSize().y + (gfUIPadding*0.25f);

			//Ambient Color
			pLabel = pSet->CreateWidgetLabel(vPos, cVector2f(fInputWidth, fFontY), _W("Intensity:"), pGroup);
			vPos.y += pLabel->GetSize().y;

			pSlider = pSet->CreateWidgetSlider(eWidgetSliderOrientation_Horizontal, vPos, cVector2f(fInputWidth, pComboBox->GetSize().y), 2550, pGroup);
			pSlider->AddCallback(eGuiMessage_SliderMove, this, kGuiCallback(ChangeAmbientColor));
			pSlider->SetValue((int)(gpLightBox->GetDiffuseColor().r * 255.0 + 0.5f));
			pSlider->SetBarValueSize(pSlider->GetMaxValue() / 4);
			vPos.y += pSlider->GetSize().y + gfUIPadding;

			//SSAO
			pCheckBox = pSet->CreateWidgetCheckBox(vPos,-1,_W("SSAO"),pGroup);
			pCheckBox->SetChecked(pSettings->mbSSAOActive);
			pCheckBox->AddCallback(eGuiMessage_CheckChange,this, kGuiCallback(ChangeSSAOActive));
			vPos.y += pCheckBox->GetSize().y + gfUIPadding;

			//Bloom
			pCheckBox = pSet->CreateWidgetCheckBox(vPos, -1, _W("Bloom"), pGroup);
			pCheckBox->SetChecked(gpBloom->IsActive());
			pCheckBox->AddCallback(eGuiMessage_CheckChange, this, kGuiCallback(ChangeBloomActive));
			vPos.y += pCheckBox->GetSize().y + gfUIPadding;

			//Light Active
			pLabel = pSet->CreateWidgetLabel(vPos, cVector2f(fInputWidth, fFontY),_W("Light:"),pGroup);
			vPos.y += pLabel->GetSize().y;
			
			pComboBox = pSet->CreateWidgetComboBox(vPos,fInputWidth,_W(""),pGroup);
			pComboBox->AddItem(_W("Key"));
			pComboBox->AddItem(_W("Fill"));
			pComboBox->AddItem(_W("Back"));
			pComboBox->AddCallback(eGuiMessage_SelectionChange,this, kGuiCallback(ChangeCurrentLight));
			vPos.y += pComboBox->GetSize().y + (gfUIPadding*0.25f);

			//Visible
			pCheckBox = pSet->CreateWidgetCheckBox(vPos,-1,_W("Visible"),pGroup);
			pCheckBox->SetChecked(gbDrawGrid);
			pCheckBox->AddCallback(eGuiMessage_CheckChange,this, kGuiCallback(ChangeLightVisible));
			mpCBLightVisible = pCheckBox;
			vPos.y += pCheckBox->GetSize().y + (gfUIPadding * 0.25f);

			//Shadows
			pCheckBox = pSet->CreateWidgetCheckBox(vPos,-1,_W("Shadows"),pGroup);
			pCheckBox->SetChecked(gbDrawAxes);
			pCheckBox->AddCallback(eGuiMessage_CheckChange,this, kGuiCallback(ChangeLightShadow));
			mpCBLightCastShadows = pCheckBox;
			vPos.y += pCheckBox->GetSize().y + (gfUIPadding * 0.25f);

			//Color sliders
			tWString sColorNames[] = { _W("Red:"),_W("Green:"),_W("Blue:"),_W("Specular:") };
			for (int i = 0; i < 4; ++i)
			{
				pLabel = pSet->CreateWidgetLabel(vPos, cVector2f(fInputWidth, fFontY), sColorNames[i], pGroup);
				vPos.y += pLabel->GetSize().y;

				pSlider = pSet->CreateWidgetSlider(eWidgetSliderOrientation_Horizontal, vPos, cVector2f(fInputWidth, pComboBox->GetSize().y), 2550, pGroup);
				pSlider->AddCallback(eGuiMessage_SliderMove, this, kGuiCallback(ChangeLightColor));
				pSlider->SetUserValue(i);
				pSlider->SetBarValueSize(pSlider->GetMaxValue() / 4);
				mpColorSlider[i] = pSlider;
				vPos.y += pSlider->GetSize().y + (gfUIPadding * 0.25f);
			}
			vPos.y += gfUIPadding;
			pComboBox->SetSelectedItem(0);
			
			//Group end
			vGroupsSize.y = vPos.y;
			pGroup->SetSize(vGroupsSize);
		}
				
		
		InitGuiAfterLoad();
	}
	
	//--------------------------------------------------------------
	
	bool PressLoadModel(iWidget* apWidget,const cGuiMessageData& aData)
	{
		mvPickedFiles.clear();
		cGuiSet *pSet = gpSimpleCamera->GetSet();
		cGuiPopUpFilePicker* pPicker = pSet->CreatePopUpLoadFilePicker(mvPickedFiles,false,msCurrentFilePath,false, this, kGuiCallback(LoadModelFromFilePicker));
		int lCat = pPicker->AddCategory(_W("Models"),_W("*.dae"));
		pPicker->AddFilter(lCat, _W("*.gltf"));
		pPicker->AddFilter(lCat, _W("*.glb"));
		pPicker->AddFilter(lCat, _W("*.ent"));
		return true;
	}
	kGuiCallbackFuncEnd(cSimpleUpdate,PressLoadModel)  

	bool PressReload(iWidget* apWidget,const cGuiMessageData& aData)
	{
		if(gpEntity==NULL) return true;

		LoadModel(gsModelFile);
		SetupMaterialTextureCheckBoxes();
		SetupAnimationComboBox();
		InitGuiAfterLoad();

		return true;
	}
	kGuiCallbackFuncEnd(cSimpleUpdate,PressReload)  

	
	bool LoadModelFromFilePicker(iWidget* apWidget,const cGuiMessageData& aData)
	{
		if(mvPickedFiles.empty()) return true;

		tWString& sFilePath = mvPickedFiles[0];

		msCurrentFilePath = cString::GetFilePathW(sFilePath);
		gpEngine->GetResources()->AddResourceDir(msCurrentFilePath,false);
		
		gsModelFile = cString::To8Char(sFilePath);
		LoadModel(gsModelFile);  
		SetupMaterialTextureCheckBoxes();
		SetupAnimationComboBox();
		InitGuiAfterLoad();

		return true;		
	}
	kGuiCallbackFuncEnd(cSimpleUpdate,LoadModelFromFilePicker)  


	//--------------------------------------------------------------
	
	bool ChangeDrawGrid(iWidget* apWidget,const cGuiMessageData& aData)
	{
		gbDrawGrid = aData.mlVal == 1;
		return true;
	}
	kGuiCallbackFuncEnd(cSimpleUpdate,ChangeDrawGrid)  
	
	bool ChangeDrawAxes(iWidget* apWidget,const cGuiMessageData& aData)
	{
		gbDrawAxes = aData.mlVal == 1;
		return true;
	}
	kGuiCallbackFuncEnd(cSimpleUpdate,ChangeDrawAxes)  

	bool ChangeDrawFloor(iWidget* apWidget,const cGuiMessageData& aData)
	{
		gpFloor->SetVisible(aData.mlVal == 1);
		return true;
	}
	kGuiCallbackFuncEnd(cSimpleUpdate,ChangeDrawFloor)  

	bool ChangeShowInvalidVertices(iWidget* apWidget,const cGuiMessageData& aData)
	{
		gbShowInvalidVertices = aData.mlVal == 1;
		return true;
	}
	kGuiCallbackFuncEnd(cSimpleUpdate,ChangeShowInvalidVertices)
	
	bool ChangeBackgroundColor(iWidget* apWidget,const cGuiMessageData& aData)
	{
		cColor gvBGColors[] = {cColor(0,1),cColor(0.5f,1),cColor(1,1) };

		mpWorld->SetSkyBoxColor(gvBGColors[aData.mlVal]);
		return true;
	}
	kGuiCallbackFuncEnd(cSimpleUpdate,ChangeBackgroundColor)

	bool ChangeAmbientLight(iWidget* apWidget,const cGuiMessageData& aData)
	{
		gbAmbientLight = aData.mlVal == 1;
		gpLightBox->SetVisible(gbAmbientLight);
		return true;
	}
	kGuiCallbackFuncEnd(cSimpleUpdate,ChangeAmbientLight)  
	
	bool ChangeAmbientColor(iWidget* apWidget,const cGuiMessageData& aData)
	{
		gpLightBox->SetDiffuseColor(cColor( ((float)aData.mlVal) / 255.0f, 1.0f ));
		return true;
	}
	kGuiCallbackFuncEnd(cSimpleUpdate,ChangeAmbientColor)  

	bool ChangeSSAOActive(iWidget* apWidget,const cGuiMessageData& aData)
	{
		cRenderSettings *pSettings = gpSimpleCamera->GetViewport()->GetRenderSettings();

		pSettings->mbSSAOActive = aData.mlVal == 1;

		return true;
	}
	kGuiCallbackFuncEnd(cSimpleUpdate,ChangeSSAOActive)

		
	bool ChangeBloomActive(iWidget* apWidget,const cGuiMessageData& aData)
	{
		gpBloom->SetActive(aData.mlVal == 1);

		return true;
	}
	kGuiCallbackFuncEnd(cSimpleUpdate,ChangeBloomActive)
	//--------------------------------------------------------------

	bool ChangeRotateModel(iWidget* apWidget,const cGuiMessageData& aData)
	{
		gbRotateModel = aData.mlVal == 1;

		if(gbRotateModel) mpCBPhysicsActive->SetChecked(false);

		return true;
	}
	kGuiCallbackFuncEnd(cSimpleUpdate,ChangeRotateModel) 

	bool ChangeShowAABB(iWidget* apWidget,const cGuiMessageData& aData)
	{
		gbDrawBoundingBox = aData.mlVal == 1;

		return true;
	}
	kGuiCallbackFuncEnd(cSimpleUpdate,ChangeShowAABB) 	

	
	bool ChangeMaterialTexture(iWidget* apWidget,const cGuiMessageData& aData)
	{
		if(gpEntity==NULL) return true;
		
		eMaterialTexture texType = (eMaterialTexture)apWidget->GetUserValue();
		
		cMesh *pMesh = gpEntity->GetMesh();
		for(int i=0; i< pMesh->GetSubMeshNum(); ++i)
		{
			cSubMesh *pSubMesh = pMesh->GetSubMesh(i);
			cMaterial *pMat = pSubMesh->GetMaterial();
			
			cMaterialData *pMatData = GetMaterialData(pSubMesh->GetMaterialName(), true);
			if(pMatData == NULL) continue;
			
			if(aData.mlVal == 1)
			{
				pMat->SetTexture(texType, pMatData->mvMaterialTextures[texType]);
			}
			else
			{
				if(texType == eMaterialTexture_Diffuse)		pMat->SetTexture(texType,mpTexDiffuseNull);
				else if(texType == eMaterialTexture_NMap)	pMat->SetTexture(texType,mpTexNMapNull);
				else										pMat->SetTexture(texType,NULL);
			}
			
			pMat->Compile();
		}

		return true;
	}
	kGuiCallbackFuncEnd(cSimpleUpdate,ChangeMaterialTexture) 
		


	//--------------------------------------------------------------

	void SetCurrentLight(int alIdx)
	{
		mlCurrentLight = alIdx;
		cLightSpot *pLight = gvLights[mlCurrentLight];

        mpCBLightCastShadows->SetChecked(pLight->GetCastShadows());
		mpCBLightVisible->SetChecked(pLight->IsVisible());

		cColor col = pLight->GetDiffuseColor();

		for(int i=0; i<4; ++i)
		{
			mpColorSlider[i]->SetValue( (int)(col.v[i]*255.0f + 0.5f) );
		}
	}

	bool ChangeCurrentLight(iWidget* apWidget,const cGuiMessageData& aData)
	{
		SetCurrentLight(aData.mlVal);
		return true;
	}
	kGuiCallbackFuncEnd(cSimpleUpdate,ChangeCurrentLight)
	
	bool ChangeLightVisible(iWidget* apWidget,const cGuiMessageData& aData)
	{
		gvLights[mlCurrentLight]->SetVisible(aData.mlVal == 1);
		return true;
	}
	
	kGuiCallbackFuncEnd(cSimpleUpdate,ChangeLightVisible)
	
	bool ChangeLightShadow(iWidget* apWidget,const cGuiMessageData& aData)
	{
		gvLights[mlCurrentLight]->SetCastShadows(aData.mlVal == 1);
		return true;
	}
	kGuiCallbackFuncEnd(cSimpleUpdate,ChangeLightShadow)
	
	bool ChangeLightColor(iWidget* apWidget,const cGuiMessageData& aData)
	{
		cColor aCol = gvLights[mlCurrentLight]->GetDiffuseColor();
		int lIdx = apWidget->GetUserValue();

		float fVal = ((float)aData.mlVal) / 255.0f;
		aCol.v[lIdx] = fVal;

		gvLights[mlCurrentLight]->SetDiffuseColor(aCol);
			
		return true;
	}
	kGuiCallbackFuncEnd(cSimpleUpdate,ChangeLightColor)
	

	//--------------------------------------------------------------
	
	bool ChangeDrawDebug(iWidget* apWidget,const cGuiMessageData& aData)
	{
		gbDrawPhysicsDebug = aData.mlVal == 1;
		return true;
	}
	kGuiCallbackFuncEnd(cSimpleUpdate,ChangeDrawDebug)  

		
	bool ChangePhysicsActive(iWidget* apWidget,const cGuiMessageData& aData)
	{
		gbPhysicsActive = aData.mlVal == 1;
		SetPhysicsActive(gbPhysicsActive);
		
		if(gbPhysicsActive) mpCBRotateModel->SetChecked(false);

		return true;
	}
	kGuiCallbackFuncEnd(cSimpleUpdate,ChangePhysicsActive)  

	bool ChangeAccuracy(iWidget* apWidget,const cGuiMessageData& aData)
	{
		mpPhysicsWorld->SetAccuracyLevel((ePhysicsAccuracy)aData.mlVal);
		return true;
	}
	kGuiCallbackFuncEnd(cSimpleUpdate,ChangeAccuracy)

	//--------------------------------------------------------------
	
	bool ChangeDrawSkeleton(iWidget* apWidget,const cGuiMessageData& aData)
	{
		gbDrawSkeleton = aData.mlVal == 1;

		return true;
	}
	kGuiCallbackFuncEnd(cSimpleUpdate,ChangeDrawSkeleton)  

		
	bool PressAddAnimation(iWidget* apWidget,const cGuiMessageData& aData)
	{
		if(gpEntity == NULL) return true;

		mvPickedFiles.clear();
		cGuiSet *pSet = gpSimpleCamera->GetSet();
		cGuiPopUpFilePicker* pPicker = pSet->CreatePopUpLoadFilePicker(mvPickedFiles,false,msCurrentFilePath,false, this, kGuiCallback(LoadAnimationFromFilePicker));
		int lCat = pPicker->AddCategory(_W("Animation"),_W("*.dae"));
		pPicker->AddFilter(lCat,_W("*.dae_anim"));
		//pPicker->AddFilter(lCat,_W("*.fbx"));

		
		return true;
	}
	kGuiCallbackFuncEnd(cSimpleUpdate,PressAddAnimation)  

	bool LoadAnimationFromFilePicker(iWidget* apWidget,const cGuiMessageData& aData)
	{
		if(mvPickedFiles.empty()) return true;

		tWString& sFilePath = mvPickedFiles[0];

		msCurrentFilePath = cString::GetFilePathW(sFilePath);
		gpEngine->GetResources()->AddResourceDir(msCurrentFilePath,false);

		tString sAnimFile = cString::To8Char(cString::GetFileNameW(sFilePath));
		
		cAnimation *pAnim = gpEngine->GetResources()->GetAnimationManager()->CreateAnimation(sAnimFile);
		if(pAnim == NULL)
		{
			cPlatform::CreateMessageBox(_W("Error"),_W("Could not load animation '%ls'"), sFilePath.c_str());
			return true;
		}

		gpEntity->AddAnimation(pAnim,sAnimFile,1.0f);

		int lAnimNum = gpEntity->GetAnimationStateNum();
		gpEntity->GetAnimationState(lAnimNum-1)->SetLoop(true);

		SetupAnimationComboBox();
		
		return true;		
	}
	kGuiCallbackFuncEnd(cSimpleUpdate,LoadAnimationFromFilePicker)  
	
	bool ChangeAnimation(iWidget* apWidget,const cGuiMessageData& aData)
	{
		if(gpEntity == NULL) return true;
		if(gpEntity->GetAnimationStateNum() <=0) return true;
		
		glCurrentAnimaiton = aData.mlVal;
		
		if(glAnimationState != 0 && glCurrentAnimaiton > 0 && glCurrentAnimaiton < gpEntity->GetAnimationStateNum())
		{
			for(int i=0; i<gpEntity->GetAnimationStateNum(); ++i)
			{
				if(glAnimationState == 1)
					gpEntity->GetAnimationState(i)->SetSpeed(gpEntity->GetAnimationState(i)->GetBaseSpeed());
				else
					gpEntity->GetAnimationState(i)->SetSpeed(0);
				
				gpEntity->GetAnimationState(i)->SetActive(false);
			}
			
			gpEntity->GetAnimationState(glCurrentAnimaiton)->SetActive(true);
		}

		return true;
	}
	kGuiCallbackFuncEnd(cSimpleUpdate,ChangeAnimation)

	
	bool PressStopButton(iWidget* apWidget,const cGuiMessageData& aData)
	{
		if(gpEntity == NULL) return true;
		if(gpEntity->GetAnimationStateNum() <=0) return true;

		glAnimationState =0;
		gpEntity->Stop();
		return true;
	}
	kGuiCallbackFuncEnd(cSimpleUpdate,PressStopButton)  

	bool PressPauseButton(iWidget* apWidget,const cGuiMessageData& aData)
	{
		if(gpEntity == NULL) return true;
		if(gpEntity->GetAnimationStateNum() <=0) return true;

		glAnimationState =2;
		if(gpEntity->GetAnimationStateNum() <= 0) return true;
		
		for(int i=0; i<gpEntity->GetAnimationStateNum(); ++i)
			gpEntity->GetAnimationState(i)->SetSpeed(0);
		
		return true;
	}
	kGuiCallbackFuncEnd(cSimpleUpdate,PressPauseButton)  

	bool PressPlayButton(iWidget* apWidget,const cGuiMessageData& aData)
	{
		if(gpEntity == NULL) return true;
		if(gpEntity->GetAnimationStateNum() <=0) return true;

		for(int i=0; i<gpEntity->GetAnimationStateNum(); ++i)
		{
			gpEntity->GetAnimationState(i)->SetSpeed(gpEntity->GetAnimationState(i)->GetBaseSpeed());
			gpEntity->GetAnimationState(i)->SetActive(false);
			gpEntity->GetAnimationState(i)->SetLoop(true);
		}

		gpEntity->GetAnimationState(glCurrentAnimaiton)->SetActive(true);

		glAnimationState =1;
		return true;
	}
	kGuiCallbackFuncEnd(cSimpleUpdate,PressPlayButton)  

	//--------------------------------------------------------------

	void OnDraw(float afFrameTime)
	{
		float fY = 30 * gfUIScale;
		const float fFontSizeY = 14 * gfUIScale;
		const float fNewLine = fFontSizeY + (gfUIPadding * 0.25f);

		//return;
		if(gpSimpleCamera->GetFont())
		{
			cGuiSet *pSet = gpSimpleCamera->GetSet();
			iFontData *pFont = gpSimpleCamera->GetFont();


			int lTexMem = gpEngine->GetResources()->GetTextureManager()->GetMemoryUsage()/1024;
			pSet->DrawFont(pFont,cVector3f(gfUIPadding,fY,0), fFontSizeY,cColor(1,1),	_W("Texture memory usage: %d kb / %.1f Mb"),
							lTexMem, ((float)lTexMem) / 1024.0);
			fY += fNewLine;
			
			//pSet->DrawFont(pFont,cVector3f(5,50,0),14,cColor(1,1),
			//	_W("Angle: %f"),gvJoints[0]->GetAngle());

			//////////////////////////////
			// Draw sounds playing
			if(gbDrawSoundsPlaying)
			{
				tStringVec vSoundNames;
				std::vector<cSoundEntry*> vEntries;

				cSoundHandler *pSoundHandler = gpEngine->GetSound()->GetSoundHandler();
				cMusicHandler *pMusicHandler = gpEngine->GetSound()->GetMusicHandler();

				//////////////////////////////
				//Sounds

				//Get names and entrys
				tSoundEntryList *pEntryList = pSoundHandler->GetEntryList();
				for(tSoundEntryListIt it = pEntryList->begin(); it != pEntryList->end();++it)
				{
					cSoundEntry *pEntry = *it;
					iSoundChannel *pSound = pEntry->GetChannel();
					vSoundNames.push_back(pSound->GetData()->GetName());
					vEntries.push_back(pEntry);
				}

				//Draw number of sounds
				gpSimpleCamera->GetSet()->DrawFont(pFont, cVector3f(gfUIPadding,fY,0), fFontSizeY,cColor(1,1),_W("Num of sounds: %d"),vSoundNames.size());
				fY+= fNewLine;

				//Iterate sound entries and names
				int lRow=0, lCol=0;
				for(int i=0; i< (int)vSoundNames.size(); i++)
				{
					cSoundEntry *pEntry = vEntries[i];
					if(pEntry == NULL){
						lRow = 4;
						lCol = 0;
						continue;
					}
					gpSimpleCamera->GetSet()->DrawFont(pFont,cVector3f(gfUIPadding + (float)lCol*(250*gfUIScale),fY+(float)lRow * fNewLine,0), fFontSizeY*0.75f,cColor(1,1),
						_W("%ls(%.2f)(%d) (%.2f/%.2f)"),
						cString::To16Char(vSoundNames[i]).c_str(),
						pEntry->GetChannel()->GetVolume(),
						pEntry->GetChannel()->GetPriority(),
						pEntry->GetChannel()->GetElapsedTime(),
						pEntry->GetChannel()->GetTotalTime()
						);

					lCol++;
					if(lCol == 3)
					{
						lCol =0;
						lRow++;
					}
				}
				if(vSoundNames.empty()==false) fY += fNewLine * lRow;
			}
			
			//////////////////////////////
			// Draw entity properties
			if(gpEntity)
			{
				if(gpEntity->GetAnimationStateNum() >0)
				{
					cAnimationState *pAnimState = gpEntity->GetAnimationState(glCurrentAnimaiton);
					pSet->DrawFont(pFont,cVector3f(gfUIPadding,fY+fNewLine,0), fFontSizeY,cColor(1,1),
										_W("Animationstate: %d, time: %.2f / %.2f"),
										glCurrentAnimaiton, pAnimState->GetTimePosition(), pAnimState->GetLength());

					/*for(int i=0; i<gpEntity->GetSubMeshEntityNum(); ++i)
					{
						cSubMeshEntity *pSubEnt = gpEntity->GetSubMeshEntity(i);

						pSet->DrawFont(pFont,cVector3f(5,72+i*16,0),14,cColor(1,1), _W("Sub: %s Mtx: %s"),
										cString::To16Char(pSubEnt->GetName()).c_str(),
										cString::To16Char(pSubEnt->GetWorldPosition().ToString()).c_str());
					}*/
				}
			}
		}
	}

	//--------------------------------------------------------------

	void Update(float afTimeStep)
	{
		//Debug when doing update debugg
		//Log("-----\n");
		//////////////////////////////////////////
		// Rotate model
		if(gbRotateModel && gpEntity)
		{
			mfModelRotation += kPif * 0.15f * afTimeStep;
            
			if(gvBodies.empty())
			{
				gpEntity->SetMatrix(cMath::MatrixRotateY(mfModelRotation));
			}
			else
			{
				for(size_t i=0; i<gvBodies.size(); ++i)
				{
					iPhysicsBody *pBody = gvBodies[i];
					cMatrixf mtxTrans = cMath::MatrixMul(cMath::MatrixRotateY(mfModelRotation), gvBodyStartMatrix[i]);
					pBody->SetMatrix(mtxTrans);
				}
			}
			
		}

		//////////////////////////////////////////
		// Body picking
		if(gbPhysicsActive && gvBodies.size()>0 && gpEngine->GetInput()->IsTriggerd("LeftMouse"))
		{
			cCamera *pCam = gpSimpleCamera->GetCamera();

			cVector2l vMousePosInt = gpEngine->GetInput()->GetMouse()->GetAbsPosition();
			cVector2f vMousePos = cVector2f((float)vMousePosInt.x, (float)vMousePosInt.y);

			if(mBodyPicker.mpPickedBody)
			{
				//Get pos of start.
				mBodyPicker.mvPos = cMath::MatrixMul(mBodyPicker.mpPickedBody->GetLocalMatrix(), 
					mBodyPicker.mvLocalPos);

				//Get Drag pos
				cVector3f vDir;
				pCam->UnProject(NULL,&vDir,vMousePos, mpLowLevelGraphics->GetScreenSizeFloat());
				renderCallback.mvDragPos = pCam->GetPosition() + vDir*mBodyPicker.mfDist;

				//Spring testing:
				cVector3f vForce = (renderCallback.mvDragPos - mBodyPicker.mvPos)*20 - 
					(mBodyPicker.mpPickedBody->GetLinearVelocity()*0.4f);


				mBodyPicker.mpPickedBody->AddForceAtPosition(vForce *  mBodyPicker.mpPickedBody->GetMass(),
					mBodyPicker.mvPos);
			}
			else
			{
				cVector3f vDir;
				pCam->UnProject(NULL,&vDir,vMousePos, mpLowLevelGraphics->GetScreenSizeFloat());
				cVector3f vOrigin = pCam->GetPosition();
				cVector3f vEnd = pCam->GetPosition() + vDir*100.0f;

				mBodyPicker.Clear();

				mpPhysicsWorld->CastRay(&mBodyPicker,vOrigin,vEnd,true,false,true);

				if(mBodyPicker.mpPickedBody)
				{
					mBodyPicker.mpPickedBody->SetAutoDisable(false);

					renderCallback.mvDragPos = mBodyPicker.mvPos;

					cMatrixf mtxInvWorld = cMath::MatrixInverse(mBodyPicker.mpPickedBody->GetLocalMatrix());
					mBodyPicker.mvLocalPos = cMath::MatrixMul(mtxInvWorld, mBodyPicker.mvPos);
				}
			}
		}
		else
		{
			if(mBodyPicker.mpPickedBody) mBodyPicker.mpPickedBody->SetAutoDisable(true);
			mBodyPicker.Clear();
		}		

	}


	//--------------------------------------------------------------


	~cSimpleUpdate()
	{
	
	}

public:
	iLowLevelGraphics* mpLowLevelGraphics;
	cWorld* mpWorld;
	iPhysicsWorld *mpPhysicsWorld;
	
	cSimpleRenderCallback renderCallback;
	cBodyPicker mBodyPicker;

	
	cWidgetWindow *mpOptionWindow;

	tWStringVec mvPickedFiles;
	tWString msCurrentFilePath;

	float mfModelRotation;

	int mlCurrentLight;
	cWidgetCheckBox *mpCBLightVisible;
	cWidgetCheckBox *mpCBLightCastShadows;
	cWidgetCheckBox *mpCBPhysicsActive;
	cWidgetCheckBox *mpCBRotateModel;
	cWidgetSlider *mpColorSlider[4];
	cWidgetCheckBox *mpCBMaterialTexture[eMaterialTexture_LastEnum];
	cWidgetComboBox *mpCBAnimations;

	std::vector<cMaterialData> mvMaterialData;
	iTexture *mpTexDiffuseNull;
	iTexture *mpTexNMapNull;
};

//-----------------------------------------------------------------------

#ifdef _WIN32
	#include <Windows.h>
#endif

#include "../LuxBasePersonal.h"

#ifdef __APPLE__
namespace hpl {
	extern tString FindGameResources();
}
#endif

int hplMain(const tString &asCommandline)
{
//To allow drag and drop:
#ifdef _WIN32
	// BUzer: don't change current directory if the game resources can already be found from here.
	// This allows debugging from IDE when the .exe file is not in the game's directory.
	if (!cPlatform::FileExists(L"core\\models\\core_box.dae"))
	{
		TCHAR buffer[MAX_PATH];
		HMODULE module = GetModuleHandle(NULL);
		GetModuleFileName(module, buffer, MAX_PATH);
		tString sDir = cString::GetFilePath(buffer);
		SetCurrentDirectory(sDir.c_str());
	}
#endif
#if __APPLE__
	tWString sEditorDir = cPlatform::GetWorkingDir();
	sEditorDir = cString::AddSlashAtEndW(sEditorDir);
	
	tString gameDir = FindGameResources();
	if (gameDir.empty())
	{
		exit(1);
	}
#endif

	//iResourceBase::SetLogCreateAndDelete(true);
	//iGpuProgram::SetLogDebugInformation(true); 

	iRenderer::SetParallaxQuality(eParallaxQuality_High);
	iRenderer::SetParallaxEnabled(true);

	cRendererDeferred::SetGBufferType(eDeferredGBuffer_64Bit);
	cRendererDeferred::SetNumOfGBufferTextures(kMaxDrawColorBuffers);

	cRendererDeferred::SetSSAOLoaded(true);
	cRendererDeferred::SetShadowMapQuality(eShadowMapQuality_High);
	
	tWString sPersonalDir = cString::ReplaceCharToW(cPlatform::GetSystemSpecialPath(eSystemPath_Personal), _W("\\"), _W("/"));
#ifdef USERDIR_RESOURCES
	tWString sUserResourceDir = sPersonalDir + PERSONAL_RELATIVEROOT PERSONAL_RELATIVEGAME_PARENT PERSONAL_RESOURCES;
#endif

	// Create the base personal folders
	tWStringVec vDirs;
#ifdef USERDIR_RESOURCES
	SetupBaseDirs(vDirs, _W("HPL2"), _W(""), true);
#else
	SetupBaseDirs(vDirs, _W("frictionalgames/HPL2.0"));
#endif
	CreateBaseDirs(vDirs, sPersonalDir);

	SetLogFile(sPersonalDir + PERSONAL_RELATIVEROOT _W("frictionalgames/HPL2.0/ModelView.log"));

	gpConfig = hplNew(cConfigFile, (sPersonalDir + PERSONAL_RELATIVEROOT _W("frictionalgames/HPL2.0/ModelView.cfg")));
	gpConfig->Load();
	
	gsSkinFile_Name = gpConfig->GetString("Personalization", "Skin", "gui_default_2.0.skin");
	gfUIScale = gpConfig->GetFloat("Screen", "UIScale", 100.0f);
	gfUIScale = cMath::Clamp(gfUIScale, 50.0f, 200.0f);
	gfUIScale *= 0.01f;
	gfUIPadding = 10.0f * gfUIScale;
	
	//Init the game engine
	cEngineInitVars vars;
	vars.mGraphics.mvScreenSize.x = gpConfig->GetInt("Screen", "Width", 1024);
	vars.mGraphics.mvScreenSize.y = gpConfig->GetInt("Screen", "Height", 768);
	vars.mGraphics.mDisplayMode   = (gpConfig->GetBool("Screen", "Fullscreen", false)) ? eDisplayMode_Fullscreen : eDisplayMode_Windowed;
	vars.mGraphics.msWindowCaption = "HPL2.0 Model Viewer - Initalizing...";
	//vars.mGraphics.mvWindowPosition = cVector2l(0,0);
	gpEngine = CreateHPLEngine(eHplAPI_OpenGL, eHplSetup_All, &vars);
	gpEngine->GetGraphics()->GetLowLevel()->SetVsyncActive(false);
	gpEngine->SetWaitIfAppOutOfFocus(true);
	
	

	if(asCommandline != "")
	{
		gsModelFile = asCommandline;
		gsModelFile = cString::ReplaceCharTo(gsModelFile,"\"","");

		tString sModelDir = cString::GetFilePath(gsModelFile);
		tWString sDir = cString::To16Char(sModelDir);
		if(sDir != _W(""))
			gpEngine->GetResources()->AddResourceDir(sDir,false);
	}
	
	//Add resources
#ifdef USERDIR_RESOURCES
	gpEngine->GetResources()->LoadResourceDirsFile("resources.cfg", sUserResourceDir);
#else
	gpEngine->GetResources()->LoadResourceDirsFile("resources.cfg");
#endif
#ifdef __APPLE__
	gpEngine->GetResources()->AddResourceDir(sEditorDir + _W("viewer/"), true);
#endif
	
	//Add updates
	cSimpleUpdate Update;
	gpEngine->GetUpdater()->AddUpdate("Default", &Update);
	
	cGuiSkin* pSkin = gpEngine->GetGui()->CreateSkin(gsSkinFile_Name, gfUIScale);
	gpSimpleCamera = hplNew(cSimpleCamera, (Update.GetName(),gpEngine, Update.mpWorld, 0.001f, cVector3f(0,0,9), true, pSkin) );

	gfGridSize = gpConfig->GetFloat("Personalization", "GridSize", 8.0f);
	gfGridThickness = gpConfig->GetFloat("Personalization", "GridThickness", 1.0f);
	gGridColor = gpConfig->GetColor("Personalization", "GridColor", cColor(0.6f, 0.3f));

	gpEngine->GetUpdater()->AddUpdate("Default", gpSimpleCamera);

	Update.SetupView();

	//Run the engine
	gpEngine->Run();

	
	hplDelete (gpSimpleCamera);

	//Delete the engine
	DestroyHPLEngine(gpEngine);

	gpConfig->SetString("Personalization", "Skin", gsSkinFile_Name);

	gpConfig->Save();
	hplDelete(gpConfig);

	cMemoryManager::LogResults();

	return 0;
}
