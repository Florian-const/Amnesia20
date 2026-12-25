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
#include "scene/RenderableContainer_DynBoxTree.h"

#include "../../tests/Common/SimpleCamera.h"

using namespace hpl;

cEngine *gpEngine=NULL;
cSimpleCamera *gpSimpleCamera=NULL;

tString gsMapFile = "";

cConfigFile *gpConfig=NULL;

cPostEffectComposite *gpPostEffectComp=NULL;

float gfScatterLengthMinVal = 0.05f;
float gfScatterLengthMaxVal = 0.6f;

float gfScatterMinMinVal = 0.01f;
float gfScatterMinMaxVal = 0.08f;

float gfScatterMaxMinVal = 0.1f;
float gfScatterMaxMaxVal = 0.3f;

cAINodeContainer *gpNodeContainer=NULL;

enum eMapViewPostEffect {
	eMapViewPostEffect_Bloom,
	eMapViewPostEffect_Tonemap,
	eMapViewPostEffect_FXAA
};

cWidgetGroup* gpDebugGroup=NULL;
cWidgetGroup* gpGraphicsGroup=NULL;
cWidgetGroup* gpGraphicsMiscGroup=NULL;

//--------------------------------------------------------------------------------

bool gbDrawPhysicsDebug = false;
bool gbDrawOcclusionTextInfo = true;
bool gbDrawOcclusionGfxInfo = false;
bool gbDrawStaticOcclusionGfxInfo = true;
bool gbDrawSepperateObjects = false;
bool gbDrawContainerDebug = false;
bool gbDrawSoundDebug = true;
bool gbRenderSoundsPlaying= false;
bool gbRenderPathNodes=false;
bool gbDrawDynContainerDebug=false;

bool gbDrawParticles = true;
bool gbDrawBillboards = true;
bool gbDrawShadows = true;

tVector3fVec gvStartPostions;


//--------------------------------------------------------------------------------

tString gsSkinFile_Name="";
float gfUIScale = 1;
float gfUIPadding = 10;
tString gsNodeCont_Name="";
cVector3f gvNodeCont_BodySize = 0;
bool gbNodeCont_NodeAtCenter =false;
int glNodeCont_MinEdges = 0;
int glNodeCont_MaxEdges = 0;
float gfNodeCont_MaxEdgeDistance = 0;
float gfNodeCont_MaxHeight = 0;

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

	}
};

//--------------------------------------------------------------------------------

class cSimplePathNodeLoader : public iAreaLoader
{
public:
	cSimplePathNodeLoader(const tString& asName) : iAreaLoader(asName)
	{
		
	}

	void Load(const tString &asName, int alID, bool abActive, const cVector3f &avSize, const cMatrixf &a_mtxTransform,cWorld *apWorld)
	{
		apWorld->AddAINode(asName,alID, "Default", a_mtxTransform.GetTranslation()+cVector3f(0,0.05f,0));
	}
};


//--------------------------------------------------------------------------------

class cSimplePlayerStartArea : public iAreaLoader
{
public:
	cSimplePlayerStartArea(const tString& asName) : iAreaLoader(asName)
	{

	}

	void Load(const tString &asName, int alID, bool abActive, const cVector3f &avSize, const cMatrixf &a_mtxTransform,cWorld *apWorld)
	{
		gvStartPostions.push_back(a_mtxTransform.GetTranslation());
	}
};

//--------------------------------------------------------------------------------

bool BoxInsideBox(const cVector3f&avMinA, const cVector3f &avMaxA, const cVector3f&avMinB, const cVector3f &avMaxB)
{
	if(avMinA.x+0.001f < avMinB.x) return false;
	if(avMinA.y+0.001f < avMinB.y) return false;
	if(avMinA.z+0.001f < avMinB.z) return false;

	if(avMaxA.x-0.001f > avMaxB.x) return false;
	if(avMaxA.y-0.001f > avMaxB.y) return false;
	if(avMaxA.z-0.001f > avMaxB.z) return false;

	return true;
}

bool CheckEntityInsideBox(iEntity3D *apEntity, const cVector3f&avMin, const cVector3f &avMax)
{
	cBoundingVolume *pBV = apEntity->GetBoundingVolume();
	const cVector3f& vEntMin = pBV->GetMin();
	const cVector3f& vEntMax = pBV->GetMin();

	const float fOffset = 0.001f;

	if(vEntMin.x+fOffset < avMin.x) return false;
	if(vEntMin.y+fOffset < avMin.y) return false;
	if(vEntMin.z+fOffset< avMin.z) return false;

	if(vEntMax.x-fOffset > avMax.x) return false;
	if(vEntMax.y-fOffset > avMax.y) return false;
	if(vEntMax.z-fOffset > avMax.z) return false;

	return true;
}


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
		//Log("Test body: '%s' mass: %f\n", pBody->GetName().c_str(), pBody->GetMass());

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


//--------------------------------------------------------------------------------

const int glObjectDebugColorNum = 21;
cColor gObjectDebugColor[glObjectDebugColorNum] = {	cColor(1,1,1),cColor(1,0,1),cColor(1,1,0),
													cColor(0,1,1),cColor(0,0,1),cColor(0,1,0),
													cColor(1,0,0),cColor(0.5f,0.5f,1),cColor(1,1,0.5f), 
													cColor(1,0.5f,0.5f), cColor(1,0.75f,0.25f),cColor(0.75f,1,0.25f),
													cColor(1,0.75f,1),cColor(1,0.25f,1),cColor(1,0.75f,0),
													cColor(0,1,0.75f),cColor(0.25f,0.25f,1),cColor(0.25f,1,0.25f),
													cColor(1,0.25f,0.25f),cColor(0.75f,0.75f,1),cColor(0.75f,1,0.25f) 
													};
class cSimpleRenderCallback : public iRendererCallback
{
public:
	cSimpleRenderCallback()
	{

	};

	cColor CalcDistColor(iRenderable *apObject)
	{
		cVector3f vPos = gpSimpleCamera->GetCamera()->GetPosition();

		float fDist = cMath::Vector3Dist(vPos, apObject->GetBoundingVolume()->GetWorldCenter());
		float fVal = 1.0f - (fDist / 30.0f);
		if(fVal <0.2f) fVal =0.2f;

		return cColor(fVal, 1);
	}

	void RenderDynamicContainerDebug(cRendererCallbackFunctions *apFunctions, iRenderableContainerNode *apNode, int alLevel)
	{
		///////////////////////////////////////
		//Make sure node is updated
		//apNode->UpdateBeforeUse();

		cVector3f vBoxMin = 9999999.f;
		cVector3f vBoxMax = -9999999.f;

		bool bObjectIsOutSide = false;

		/////////////////////////////
		//Iterate objects
		if(apNode->HasObjects())
		{
			tRenderableListIt it = apNode->GetObjectList()->begin();
			for(; it != apNode->GetObjectList()->end(); ++it)
			{
				iRenderable *pObject = *it;
				cBoundingVolume *pBV = pObject->GetBoundingVolume();

				cMath::ExpandAABB(vBoxMin, vBoxMax, pBV->GetMin(), pBV->GetMax());

				iRenderableContainerNode *pCheckNode = apNode;
				while(pCheckNode && pCheckNode->GetParent())
				{
					if(CheckEntityInsideBox(pObject, pCheckNode->GetMin(), pCheckNode->GetMax())==false)
					{
						apFunctions->GetLowLevelGfx()->DrawBoxMinMax(pBV->GetMin(), pBV->GetMax(),cColor(1,0,0,1));
						bObjectIsOutSide = true;
					}
					pCheckNode = pCheckNode->GetParent();
				}
			}
		}

		if(bObjectIsOutSide)
		{
			apFunctions->GetLowLevelGfx()->DrawBoxMinMax(apNode->GetMin(), apNode->GetMax(),cColor(0,1,0,1));
			apFunctions->GetLowLevelGfx()->DrawBoxMinMax(vBoxMin, vBoxMin,cColor(0,1,0,1));
		}

		////////////////////////
		//Iterate children
		if(apNode->HasChildNodes())
		{
			tRenderableContainerNodeListIt childIt = apNode->GetChildNodeList()->begin();
			for(; childIt != apNode->GetChildNodeList()->end(); ++childIt)
			{
				iRenderableContainerNode *pChildNode = *childIt;
				RenderDynamicContainerDebug(apFunctions,pChildNode, alLevel+1);
			}
		}
	}
	
	void OnPostSolidDraw(cRendererCallbackFunctions *apFunctions)
	{
		apFunctions->SetDepthTest(false);
		apFunctions->SetDepthWrite(false);
		apFunctions->SetBlendMode(eMaterialBlendMode_None);

		apFunctions->SetProgram(NULL);
		apFunctions->SetTextureRange(NULL, 0);
		apFunctions->SetMatrix(NULL);

		cRenderSettings *pSettings = gpSimpleCamera->GetViewport()->GetRenderSettings();
		cRenderList *pRenderList = pSettings->mpRenderList;
		
		/////////////////////////////////////
		//Draw outlines on objects, so you can see what mesh each belongs to (after having been combined)
		if(gbDrawSepperateObjects)
		{
			///////////////////////////////////
			// Iterate the static mesh any draw the 
			int lCount = 0;
			cMeshEntityIterator meshIt = mpWorld->GetStaticMeshEntityIterator();
			while(meshIt.HasNext())
			{
				cMeshEntity *pEntity = meshIt.Next();
				
				for(int i=0; i<pEntity->GetSubMeshEntityNum(); ++i)
				{
					cSubMeshEntity *pSubEnt = pEntity->GetSubMeshEntity(i);
					//if(pSubEnt->GetName() != "CombinedObjects131_SubMesh") continue;

					int lColNum = lCount % glObjectDebugColorNum;
					const cColor &currentColor = gObjectDebugColor[lColNum];
					
					apFunctions->SetMatrix(pSubEnt->GetModelMatrix(NULL));
					apFunctions->DrawWireFrame(pSubEnt->GetVertexBuffer(), currentColor, 1 * gfUIScale);

					//cBoundingVolume *pBV = pObject->GetBoundingVolume();
					//apFunctions->GetLowLevelGfx()->DrawBoxMinMax(pBV->GetMin(), pBV->GetMax(),);				
					lCount++;
				}
			}
		}

		/////////////////////////////////////////
		//Sounds
		if(gbRenderSoundsPlaying)
		{
			apFunctions->SetDepthTest(true);
			apFunctions->SetMatrix(NULL);
			cSoundHandler *pSoundHandler = gpEngine->GetSound()->GetSoundHandler();

			//////////////////////////////
			//Sounds

			//Get names and entrys
			tSoundEntryList *pEntryList = pSoundHandler->GetEntryList();
			for(tSoundEntryListIt it = pEntryList->begin(); it != pEntryList->end();++it)
			{
				cSoundEntry *pEntry = *it;
				iSoundChannel *pSound = pEntry->GetChannel();

				if(pSound->Get3D() && pSound->GetPositionIsRelative() ==false)
				{

					cColor outerSphereCol = cColor(1.0f, 0.95f, 0.75f, 1.0f);
					cColor innerSphereCol = cColor(outerSphereCol.r*0.75f, outerSphereCol.g * 0.75f, outerSphereCol.b * 0.75f, 1.0f);

					apFunctions->SetDepthTestFunc(eDepthTestFunc_Greater);
					apFunctions->GetLowLevelGfx()->DrawCircleBillboard(pSound->GetPosition(), 0.1f, apFunctions->GetFrustum()->GetForward(), outerSphereCol, 16, 1 * gfUIScale);
					apFunctions->GetLowLevelGfx()->DrawSphere(pSound->GetPosition(), pSound->GetMinDistance(), innerSphereCol, 1 * gfUIScale);
					apFunctions->GetLowLevelGfx()->DrawSphere(pSound->GetPosition(), pSound->GetMaxDistance(), outerSphereCol, 1 * gfUIScale);

					apFunctions->SetDepthTestFunc(eDepthTestFunc_LessOrEqual);
					apFunctions->GetLowLevelGfx()->DrawCircleBillboard(pSound->GetPosition(), 0.1f, apFunctions->GetFrustum()->GetForward(), outerSphereCol, 16, 2 * gfUIScale);
					apFunctions->GetLowLevelGfx()->DrawSphere(pSound->GetPosition(), pSound->GetMinDistance(), innerSphereCol, 2 * gfUIScale);
					apFunctions->GetLowLevelGfx()->DrawSphere(pSound->GetPosition(), pSound->GetMaxDistance(), outerSphereCol, 2 * gfUIScale);
				}
			}
		}

		/////////////////////////////////////////
		//Picked object
		if(mpBodyPicker->mpPickedBody)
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
		
		/////////////////////////////////////////
		//Draws how the level have been grouped
		if(gbDrawContainerDebug)
		{
			mpWorld->GetRenderableContainer(eWorldContainerType_Static)->RenderDebug(apFunctions);
		}

		if(gbDrawDynContainerDebug)
		{
			RenderDynamicContainerDebug(apFunctions, mpWorld->GetRenderableContainer(eWorldContainerType_Dynamic)->GetRoot(),0);
		}

		/////////////////////////////////////////
		//Draws what is current rendered
		if(gbDrawOcclusionGfxInfo)
		{
			apFunctions->SetDepthTest(false);

			/////////////////////////
			//Solid objects (reverse order = back to front)
			int lNum = pRenderList->GetSolidObjectNum();
			for(int i=lNum-1; i>=0; --i)
			{
				iRenderable *pObject = pRenderList->GetSolidObject(i);
				if(gbDrawStaticOcclusionGfxInfo==false && pObject->IsStatic())continue;

				cColor col = CalcDistColor(pObject);//cColor(1,1);//gObjectDebugColor[(size_t)pObject % glObjectDebugColorNum];

				apFunctions->SetMatrix(pObject->GetModelMatrix(apFunctions->GetFrustum()));
				apFunctions->DrawWireFrame(pObject->GetVertexBuffer(), col, 1 * gfUIScale);
			}

			/////////////////////////
			//Trans (reverse order = back to front)
			lNum = pRenderList->GetTransObjectNum();
			for(int i=lNum-1; i>=0; --i)
			{
				iRenderable *pObject = pRenderList->GetTransObject(i);
				if(gbDrawStaticOcclusionGfxInfo==false && pObject->IsStatic())continue;

				cColor col = CalcDistColor(pObject);//cColor(1,1);//gObjectDebugColor[(size_t)pObject % glObjectDebugColorNum];

				apFunctions->SetMatrix(pObject->GetModelMatrix(apFunctions->GetFrustum()));
				apFunctions->DrawWireFrame(pObject->GetVertexBuffer(), col, 1 * gfUIScale);

				/*apFunctions->SetMatrix(&pObject->GetWorldMatrix());
				apFunctions->GetLowLevelGfx()->DrawBoxMinMax(pObject->GetBoundingVolume()->GetLocalMin(), pObject->GetBoundingVolume()->GetLocalMax(), cColor(1, 1, 1, 1));*/
			}

			apFunctions->SetDepthTest(true);
		}
		
		/////////////////////////////////////////
		//Draws physics debug
		if(gbDrawPhysicsDebug && mpWorld)
		{
			iPhysicsWorld *pPhysicsWorld = mpWorld->GetPhysicsWorld();

			cPhysicsBodyIterator bodyIt = pPhysicsWorld->GetBodyIterator();

			cCamera *pCam = gpSimpleCamera->GetCamera();
			
			while(bodyIt.HasNext())
			{
				iPhysicsBody *pBody = bodyIt.Next();
				if(pCam->GetFrustum()->CollideBoundingVolume(pBody->GetBoundingVolume())== eCollision_Outside) continue; //Frustum test for some extra speed!				

				cColor col = pBody->GetCollide() ? cColor(1,1) : cColor(1,0,1,1);
				float fLine = pBody->GetCollide() ? 1.0f : 3.0f;
				
				apFunctions->SetDepthTest(true);
				pBody->RenderDebugGeometry(apFunctions->GetLowLevelGfx(),col, fLine*gfUIScale);
				apFunctions->SetDepthTest(false);
			}
		}

		///////////////////////////////////////
		//Draw path nodes and connections
		if(gbRenderPathNodes && gpNodeContainer)
		{
			apFunctions->SetDepthTest(true);

			///////////////////////
			//Render all nodes
			for(int i=0; i<gpNodeContainer->GetNodeNum(); ++i)
			{
				cAINode *pNode = gpNodeContainer->GetNode(i);

				apFunctions->SetDepthTestFunc(eDepthTestFunc_Greater);
				apFunctions->GetLowLevelGfx()->DrawCircleBillboard(pNode->GetPosition(), 0.3f, apFunctions->GetFrustum()->GetForward(), cColor(0.2f, 1), 16, 1*gfUIScale);
				apFunctions->SetDepthTestFunc(eDepthTestFunc_LessOrEqual);
				apFunctions->GetLowLevelGfx()->DrawCircleBillboard(pNode->GetPosition(), 0.3f, apFunctions->GetFrustum()->GetForward(), cColor(0.4f, 1), 16, 3*gfUIScale);
				
				for(int j=0; j < pNode->GetEdgeNum(); ++j)
				{
					cAINodeEdge *pEdge = pNode->GetEdge(j);
					
					apFunctions->SetDepthTestFunc(eDepthTestFunc_Greater);
					apFunctions->GetLowLevelGfx()->DrawLine(pNode->GetPosition(),pEdge->mpNode->GetPosition(),cColor(0.2f,1), 1*gfUIScale);
					apFunctions->SetDepthTestFunc(eDepthTestFunc_LessOrEqual);
					apFunctions->GetLowLevelGfx()->DrawLine(pNode->GetPosition(),pEdge->mpNode->GetPosition(),cColor(0.4f,1), 3*gfUIScale);
				}
			}
		}

		/////////////////////////////////////////
		//Draws bounding boxes
   	}
	
	void OnPostTranslucentDraw(cRendererCallbackFunctions *apFunctions)
	{

	}
	
	cWorld *mpWorld;
	cBodyPicker *mpBodyPicker;
	cVector3f mvDragPos;
};

//--------------------------------------------------------------------------------

class cTestRenderCallback : public iRendererCallback
{
public:
	cTestRenderCallback()
	{

	};

	void OnPostSolidDraw(cRendererCallbackFunctions *apFunctions)
	{
		cRenderSettings *pSettings = gpSimpleCamera->GetViewport()->GetRenderSettings();
		cRenderList *pRenderList = pSettings->mpRenderList;

		/////////////////////////
		//Solid objects
		int lCount =0;
		int lNum = pRenderList->GetSolidObjectNum();
		for(int i=0; i<lNum; ++i)
		{
			iRenderable *pObject = pRenderList->GetSolidObject(i);

			cColor col = gObjectDebugColor[(size_t)pObject % glObjectDebugColorNum];


			apFunctions->SetMatrix(pObject->GetModelMatrix(NULL));
			apFunctions->DrawWireFrame(pObject->GetVertexBuffer(), col);

			lCount++;
		}
		
		/////////////////////////
		//Trans
		lNum = pRenderList->GetTransObjectNum();
		for(int i=0; i<lNum; ++i)
		{
			iRenderable *pObject = pRenderList->GetTransObject(i);
			
			cColor col = gObjectDebugColor[(size_t)pObject % glObjectDebugColorNum];

			apFunctions->SetMatrix(pObject->GetModelMatrix(NULL));
			apFunctions->DrawWireFrame(pObject->GetVertexBuffer(), col);
			
			lCount++;
		}
	}

	void OnPostTranslucentDraw(cRendererCallbackFunctions *apFunctions)
	{

	}

	cWorld *mpWorld;
};
//--------------------------------------------------------------------------------

class cSimpleUpdate : public iUpdateable
{
public:
	cSimpleUpdate() : iUpdateable("Simple3D")
	{
		mpLowLevelGraphics = gpEngine->GetGraphics()->GetLowLevel();
		
		////////////////////////////////
		// Rendering setup
		gpEngine->GetResources()->GetMaterialManager()->SetTextureFilter(eTextureFilter_Trilinear);
		gpEngine->GetResources()->GetMaterialManager()->SetTextureSizeDownScaleLevel(0);
		
		////////////////////////////////
		// Input setup.
		gpEngine->GetInput()->CreateAction("MouseMode")->AddKey(eKey_Space);
		gpEngine->GetInput()->CreateAction("ContainerBugCheck")->AddKey(eKey_C);
		gpEngine->GetInput()->CreateAction("RebuildDynamic")->AddKey(eKey_V);

		
		////////////////////////////////
		// Misc setup
		gpEngine->GetPhysics()->LoadSurfaceData("materials.cfg");

		////////////////////////////////
		// Setup load
		gpEngine->GetResources()->AddEntityLoader(hplNew(cSimpleObjectLoader,("Object")),true);
		gpEngine->GetResources()->AddAreaLoader(hplNew(cSimplePlayerStartArea,("PlayerStart")));
		gpEngine->GetResources()->AddAreaLoader(hplNew(cSimplePathNodeLoader,("PathNode")));


		////////////////////////////////
		// Create world
		// TODO: Load world here instead!
		mpWorld = NULL;
		if(gsMapFile != "")
		{
			LoadWorld(gsMapFile, false, false);
		}
		else
		{
			mpWorld = gpEngine->GetScene()->CreateWorld("Temp");
			mpPhysicsWorld = NULL;
			
			iTexture *pSkyBox = gpEngine->GetResources()->GetTextureManager()->CreateCubeMap("cubemap_evening.dds",false);
			if(pSkyBox)
			{
				mpWorld->SetSkyBox(pSkyBox,true);
				mpWorld->SetSkyBoxActive(true);
			}

			mpAmbientBox = NULL;
		}
				
		////////////////////////////////
		// Render callback
		renderCallback.mpWorld = mpWorld;
		renderCallback.mpBodyPicker = &mBodyPicker;
			
		
		/////////////////////////////////
		// Init variables
		msCurrentFilePath = _W("");

		//Debug:
		//CheckStaticContainerBugs();
	}

	//--------------------------------------------------------------

	void SetupView()
	{
		/////////////////////////////////
		// Setup test window
		cVector2l vTestWindowSize(400,300);
		mpTestFrameBuffer = gpEngine->GetGraphics()->CreateFrameBuffer("");

		mpTestRenderTexture = gpEngine->GetGraphics()->CreateTexture("TestTarget",eTextureType_Rect,eTextureUsage_RenderTarget);
		mpTestRenderTexture->CreateFromRawData(cVector3l(vTestWindowSize.x, vTestWindowSize.y,1),ePixelFormat_RGBA, NULL);

		mpTestRenderGfx = gpEngine->GetGui()->CreateGfxTexture(mpTestRenderTexture,false,eGuiMaterial_Diffuse);

		iDepthStencilBuffer *pDepthBuffer = gpEngine->GetGraphics()->CreateDepthStencilBuffer(vTestWindowSize,24,8,false);
		
		mpTestFrameBuffer->SetDepthStencilBuffer(pDepthBuffer);
		mpTestFrameBuffer->SetTexture2D(0,mpTestRenderTexture);

		mpTestWorld = gpEngine->GetScene()->CreateWorld("Test");

		mpTestViewPort = gpEngine->GetScene()->CreateViewport(gpSimpleCamera->GetCamera(),mpTestWorld);
		mpTestViewPort->SetRenderer(gpEngine->GetGraphics()->GetRenderer(eRenderer_WireFrame));
		
		mpTestViewPort->SetFrameBuffer(mpTestFrameBuffer);
		mpTestViewPort->SetSize(cVector2l(mpTestRenderTexture->GetWidth(),mpTestRenderTexture->GetHeight()));

		//mpTestViewPort->SetVisible(gbDrawOcclusionGfxInfo);
		//mpTestViewPort->SetActive(gbDrawOcclusionGfxInfo);

		mpTestViewPort->SetVisible(false);
		mpTestViewPort->SetActive(false);

		mpTestViewPort->GetRenderSettings()->mClearColor = cColor(0.3f,1);

		testRenderCallback.mpWorld = mpWorld;
		mpTestViewPort->AddRendererCallback(&testRenderCallback);
		
        				
		/////////////////////////////////
		//Set up normal view port camera
		cRenderSettings *pSettings = gpSimpleCamera->GetViewport()->GetRenderSettings();
		gpSimpleCamera->GetViewport()->AddRendererCallback(&renderCallback);
		
		gpSimpleCamera->SetMouseMode(true);

		//pSettings->mbLog = true;

		if(gvStartPostions.size() > 0)
			gpSimpleCamera->GetCamera()->SetPosition(gvStartPostions[0]);

		//////////////////////////
		//Set up post effects
		cGraphics* pGraphics = gpEngine->GetGraphics();
		gpPostEffectComp = pGraphics->CreatePostEffectComposite();
		gpSimpleCamera->GetViewport()->SetPostEffectComposite(gpPostEffectComp);
		int lPrio = 100;

		//Bloom
		cPostEffectParams_HDRBloom postBloomParams;
		iPostEffect* pPostEffect_Bloom = static_cast<cPostEffect_HDRBloom*>(pGraphics->CreatePostEffect(&postBloomParams));
		gpPostEffectComp->AddPostEffect(pPostEffect_Bloom, lPrio--);
		pPostEffect_Bloom->SetActive(true);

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


		//Debug Cam:
		gpSimpleCamera->SetMouseMode(false);

		//Start of ch1 main chamber:
		//gpSimpleCamera->GetCamera()->SetPosition(cVector3f(-1.371983, 2.157333, 8.728578));
		//gpSimpleCamera->GetCamera()->SetPitch(-0.013281);
		//gpSimpleCamera->GetCamera()->SetYaw(-1.613672);

		//Level 01 overview screen.
		//gpSimpleCamera->GetCamera()->SetPosition(cVector3f(7.121649, 0.488335, 30.064392));
		//gpSimpleCamera->GetCamera()->SetPitch(-0.053125);
		//gpSimpleCamera->GetCamera()->SetYaw(-7.040731);
	
		//Shadow disappears
		//gpSimpleCamera->GetCamera()->SetPosition(cVector3f(-56.677223, -0.390131, -33.132439));
		//gpSimpleCamera->GetCamera()->SetPitch(-0.265625);
		//gpSimpleCamera->GetCamera()->SetYaw(0.011622);

		
		//Level02 view of chamber
		//gpSimpleCamera->GetCamera()->SetPosition(cVector3f(22.688457, 2.444717, 24.260900));
		//gpSimpleCamera->GetCamera()->SetPitch(0.132813);
		//gpSimpleCamera->GetCamera()->SetYaw(-7.054004);

		//Level03 inside room and over map (>1800 without culling!)
		//gpSimpleCamera->GetCamera()->SetPosition(cVector3f(38.557411, 2.562200, 0.296503));
		//gpSimpleCamera->GetCamera()->SetPitch(-0.126171);
		//gpSimpleCamera->GetCamera()->SetYaw(-8.463478);

		//Good view in plane test
		//gpSimpleCamera->GetCamera()->SetPosition(cVector3f(0.705097, 4.125532, 5.037270));
		//gpSimpleCamera->GetCamera()->SetPitch(-0.524610);
		//gpSimpleCamera->GetCamera()->SetYaw(-0.199219);

		//Show test in level 21
		//gpSimpleCamera->GetCamera()->SetPosition(cVector3f(3.017026, 2.640739, 25.054111));
		//gpSimpleCamera->GetCamera()->SetPitch(-0.374090);
		//gpSimpleCamera->GetCamera()->SetYaw(0.237402);

		//Level 02 perf test view
		//gpSimpleCamera->GetCamera()->SetPosition(cVector3f(23.083452, 3.477001, 23.002367));
		//gpSimpleCamera->GetCamera()->SetPitch(0.073047);
		//gpSimpleCamera->GetCamera()->SetYaw(-6.904590);

		//Level 22/26 perf test view
		//gpSimpleCamera->GetCamera()->SetPosition(cVector3f(0.123177, 4.492890, 29.673765));
		//gpSimpleCamera->GetCamera()->SetPitch(0.035417);
		//gpSimpleCamera->GetCamera()->SetYaw(-6.328499);

		//Level 18 perf test view
		//gpSimpleCamera->GetCamera()->SetPosition(cVector3f(5.184788, 4.735771, 28.755508));
		//gpSimpleCamera->GetCamera()->SetPitch(-0.245703);
		//gpSimpleCamera->GetCamera()->SetYaw(-4.110550);

		//Nemesis test
		//gpSimpleCamera->GetCamera()->SetPosition(cVector3f(3.148003, 1.418888, 2.518114));
		//gpSimpleCamera->GetCamera()->SetPitch(-0.035417);
		//gpSimpleCamera->GetCamera()->SetYaw(-1.542286);

		
		gpSimpleCamera->SetMouseMode(true);
		gpEngine->GetInput()->GetLowLevel()->LockInput(false);
		gpEngine->GetInput()->GetLowLevel()->RelativeMouse(false);
	}

	//--------------------------------------------------------------

	void OnExit()
	{
	
	}

	//--------------------------------------------------------------

	void LoadWorld(const tString& asFileName, bool abSetToViewport, bool abKeepPosition)
	{
		if(asFileName == "") return;

		if(mpWorld)
		{ 
			gpEngine->GetScene()->DestroyWorld(mpWorld);
			mpWorld = NULL;
			mpPhysicsWorld = NULL;
			gvStartPostions.clear();

			gpNodeContainer=NULL;
		}

		//////////////////////////////////
		//Load the world
		tString sExt = cString::ToLowerCase(cString::GetFileExt(asFileName));

		//Editor level
		if(sExt=="map")
		{
			gpEngine->GetResources()->GetMeshManager()->SetFastloadMaterial("material_floor.mat");

			tWorldLoadFlag lFlags = 0;
			//lFlags |= eWorldLoadFlag_FastPhysicsLoad;
			//lFlags |= eWorldLoadFlag_FastStaticLoad;
			//lFlags |= eWorldLoadFlag_FastEntityLoad;
			//lFlags |= eWorldLoadFlag_NoGameEntities;

			mpWorld = gpEngine->GetScene()->LoadWorld(asFileName, lFlags);
			if(mpWorld == NULL)FatalError("Could not load world '%s'\n", asFileName.c_str());
		}
		else
		{
			FatalError("Invalid map format!\n");
		}
		
		mpPhysicsWorld = mpWorld->GetPhysicsWorld();
		
		//Ambient
		mpAmbientBox = NULL;
		mpAmbientBox = mpWorld->CreateLightBox("AmbientBoxLight");
		mpAmbientBox->SetSize(cVector3f(1000,1000,1000));
		mpAmbientBox->SetDiffuseColor(cColor(0.5f,0));
		mpAmbientBox->SetBlendFunc(eLightBoxBlendFunc_Add);
		mpAmbientBox->SetVisible(false);
		mpAmbientBox->SetBoxLightPrio(1);


		//////////////////////////////////
		//Node container
       	gpNodeContainer = mpWorld->CreateAINodeContainer(	gsNodeCont_Name, "Default", gvNodeCont_BodySize, gbNodeCont_NodeAtCenter,
															glNodeCont_MinEdges , glNodeCont_MaxEdges , 
															gfNodeCont_MaxEdgeDistance, gfNodeCont_MaxHeight, 3.5f, 45.0f);

		//////////////////////////////////
		//Set to viewport
		if(abSetToViewport)
		{
			gpSimpleCamera->GetViewport()->SetWorld(mpWorld);
			renderCallback.mpWorld = mpWorld;
			testRenderCallback.mpWorld = mpWorld;

			mpCheckAmbientActive->SetChecked(mpAmbientBox->IsVisible());
			mpSliderAmbientColor->SetValue( (int)(mpAmbientBox->GetDiffuseColor().r * 255.0 + 0.5f));
			
			if(abKeepPosition==false && gvStartPostions.size() > 0)
				gpSimpleCamera->GetCamera()->SetPosition(gvStartPostions[0]);

			//Force  a clearing of render list
			cRenderList *pRenderList = gpSimpleCamera->GetViewport()->GetRenderSettings()->mpRenderList;
			pRenderList->Clear();
		}

		//////////////////////////////////
		//Add a skybox now for fun!
		//iTexture *pSkyBox = gpEngine->GetResources()->GetTextureManager()->CreateCubeMap("dds_cubemap_test.dds",false);
		iTexture *pSkyBox = gpEngine->GetResources()->GetTextureManager()->CreateCubeMap("cubemap_evening.dds",false);
		//iTexture *pSkyBox = gpEngine->GetResources()->GetTextureManager()->CreateCubeMap("stevecube",false);
		if(pSkyBox)
		{
			mpWorld->SetSkyBox(pSkyBox,true);
			mpWorld->SetSkyBoxActive(true);
		}
		
		//////////////////////////////////
		//Debug output
		return;
		Log("--- Static bodies -----\n");
		cPhysicsBodyIterator bodyIt = mpPhysicsWorld->GetBodyIterator();
		while(bodyIt.HasNext())
		{
			iPhysicsBody *pBody = bodyIt.Next();
			if(pBody->GetMass()!=0) continue;

			Log(" '%s' Material: '%s'\n", pBody->GetName().c_str(), pBody->GetMaterial()->GetName().c_str());
		}
		
		
		return;
        iRenderableContainer *pContainer = mpWorld->GetRenderableContainer(eWorldContainerType_Static);
		Log("\nCONTAINER DATA START:\n");
		OutputContainerContentsRec(pContainer->GetRoot(),0);
		Log("CONTAINER DATA END!\n");
	}

	tString GetTab(int alLevel)
	{
		tString sOutput = "";
		for(int i=0; i<alLevel; ++i) sOutput += "\t";
		return sOutput;
	}

	void OutputContainerContentsRec(iRenderableContainerNode *apNode, int alLevel)
	{
		///////////////////////////////////////
		//Make sure node is updated
		apNode->UpdateBeforeUse();
		
		Log("%s-- Node %d ------\n",GetTab(alLevel).c_str(), apNode);

		/////////////////////////////
		//Iterate objects
		if(apNode->HasObjects())
		{
			Log("%sObjects:\n", GetTab(alLevel).c_str());
			tRenderableListIt it = apNode->GetObjectList()->begin();
			for(; it != apNode->GetObjectList()->end(); ++it)
			{
				iRenderable *pObject = *it;
                Log("%s %s (%s)\n", GetTab(alLevel).c_str(), pObject->GetName().c_str(),pObject->GetEntityType().c_str());				
			}
		}

		////////////////////////
		//Iterate children
		if(apNode->HasChildNodes())
		{
			tRenderableContainerNodeListIt childIt = apNode->GetChildNodeList()->begin();
			for(; childIt != apNode->GetChildNodeList()->end(); ++childIt)
			{
				iRenderableContainerNode *pChildNode = *childIt;
				OutputContainerContentsRec(pChildNode, alLevel+1);
			}
		}

		Log("%s--------\n",GetTab(alLevel).c_str());
	}

	//--------------------------------------------------------------

	void CheckDynamicContainerBugs()
	{
		Log("---------- BEGIN CHECK DYNAMIC BUGS ---------------\n");
		iRenderableContainer* pContainer = mpWorld->GetRenderableContainer(eWorldContainerType_Dynamic);

		pContainer->UpdateBeforeRendering();
		CheckDynamicContainerBugsRec(pContainer->GetRoot(), 0);
		gpSimpleCamera->ListContainerNodeData(pContainer->GetRoot(), 0);
		

		Log("---------- STOP CHECK DYNAMIC BUGS ---------------\n");
	}

	cVector3f GetOutSideAmount(iEntity3D *apEntity, const cVector3f&avMin, const cVector3f &avMax)
	{
		cBoundingVolume *pBV = apEntity->GetBoundingVolume();
		const cVector3f& vEntMin = pBV->GetMin();
		const cVector3f& vEntMax = pBV->GetMin();

		cVector3f vAmount(0);

		if(vEntMin.x-0.001f < avMin.x) vAmount.x = vEntMin.x - avMin.x;
		if(vEntMin.y-0.001f < avMin.y) vAmount.y = vEntMin.y - avMin.y;
		if(vEntMin.z-0.001f < avMin.z) vAmount.z = vEntMin.z - avMin.z;

		if(vEntMax.x+0.001f > avMax.x) vAmount.x = vEntMax.x - avMax.x;
		if(vEntMax.y+0.001f > avMax.y) vAmount.y = vEntMax.y - avMax.y;
		if(vEntMax.z+0.001f > avMax.z) vAmount.z = vEntMax.z - avMax.z;

		return vAmount;
	}

	void CheckDynamicContainerBugsRec(iRenderableContainerNode *apNode, int alLevel)
	{
		///////////////////////////////////////
		//Make sure node is updated
		//apNode->UpdateBeforeUse();

		//Log("%s-- Node %d ------\n",GetTab(alLevel).c_str(), apNode);

		cVector3f vBoxMin = 9999999.f;
		cVector3f vBoxMax = -9999999.f;

		/////////////////////////////
		//Iterate objects
		if(apNode->HasObjects())
		{
			tRenderableListIt it = apNode->GetObjectList()->begin();
			for(; it != apNode->GetObjectList()->end(); ++it)
			{
				iRenderable *pObject = *it;
				cBoundingVolume *pBV = pObject->GetBoundingVolume();

				cMath::ExpandAABB(vBoxMin, vBoxMax, pBV->GetMin(), pBV->GetMax());
				
                iRenderableContainerNode *pCheckNode = apNode;
				int lLevel =0;
				while(pCheckNode && pCheckNode->GetParent())
				{
					if(CheckEntityInsideBox(pObject, pCheckNode->GetMin(), pCheckNode->GetMax())==false)
					{
						Log(" Object: '%s' is outside node %d AABB Amount: %s!\n", pObject->GetName().c_str(),lLevel, GetOutSideAmount(pObject, pCheckNode->GetMin(), pCheckNode->GetMax()).ToString().c_str());
						//break;
					}
					++lLevel;
					pCheckNode = pCheckNode->GetParent();
				}
			}
		}

		/*if(apNode->HasChildNodes()==false && BoxInsideBox(vBoxMin,vBoxMax,apNode->GetMin(), apNode->GetMax())==false) //(vBoxMin != apNode->GetMin() || vBoxMax != apNode->GetMax()))
		{
			Log("Bounding volume is not correct!!\n (%s)-(%s) vs\n (%s)-(%s)\n",	vBoxMin.ToString().c_str(), vBoxMax.ToString().c_str(),
																				apNode->GetMin().ToString().c_str(), apNode->GetMax().ToString().c_str());
		}*/

		////////////////////////
		//Iterate children
		if(apNode->HasChildNodes())
		{
			tRenderableContainerNodeListIt childIt = apNode->GetChildNodeList()->begin();
			for(; childIt != apNode->GetChildNodeList()->end(); ++childIt)
			{
				iRenderableContainerNode *pChildNode = *childIt;
				CheckDynamicContainerBugsRec(pChildNode, alLevel+1);
			}
		}
	}

	//--------------------------------------------------------------

	void CheckStaticContainerBugs()
	{
		Log("---------- BEGIN CHECK STATIC BUGS ---------------\n");
		iRenderableContainer* pContainer = mpWorld->GetRenderableContainer(eWorldContainerType_Static);

		CheckStaticContainerBugsRec(pContainer->GetRoot(), 0);

		Log("---------- STOP CHECK STATIC BUGS ---------------\n");
	}

	void CheckStaticContainerBugsRec(iRenderableContainerNode *apNode, int alLevel)
	{
		///////////////////////////////////////
		//Make sure node is updated
		apNode->UpdateBeforeUse();

		//Log("%s-- Node %d ------\n",GetTab(alLevel).c_str(), apNode);

		/////////////////////////////
		//Iterate objects
		if(apNode->HasObjects())
		{
			bool bPrintNodeInfo = false;
			tRenderableListIt it = apNode->GetObjectList()->begin();
			for(; it != apNode->GetObjectList()->end(); ++it)
			{
				iRenderable *pObject = *it;
				if(pObject->GetName() == "CombinedObjects131_SubMesh") bPrintNodeInfo =true;
			}

			if(bPrintNodeInfo)
			{
				Log("Node contents. Objects: %d\n", apNode->GetObjectList()->size());
				it = apNode->GetObjectList()->begin();
				for(; it != apNode->GetObjectList()->end(); ++it)
				{
					iRenderable *pObject = *it;
					Log(" '%s'\n", pObject->GetName().c_str());
				}
			}
		}

		////////////////////////
		//Iterate children
		if(apNode->HasChildNodes())
		{
			tRenderableContainerNodeListIt childIt = apNode->GetChildNodeList()->begin();
			for(; childIt != apNode->GetChildNodeList()->end(); ++childIt)
			{
				iRenderableContainerNode *pChildNode = *childIt;
				CheckStaticContainerBugsRec(pChildNode, alLevel+1);
			}
		}
	}
		
	//--------------------------------------------------------------

	void InitGuiAfterLoad()
	{	
		if (gsMapFile.empty()) return;
		gpDebugGroup->SetEnabled(true);
		gpGraphicsGroup->SetEnabled(true);
		gpGraphicsMiscGroup->SetEnabled(true);
	}

	//--------------------------------------------------------------

	void SetPhysicsActive(bool abX)
	{
		//TODO?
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
		cVector2f vWinSize = cVector2f(225 * gfUIScale, -1);
		cVector3f vWindowPos = cVector3f(pSet->GetVirtualSize().x - (vWinSize.x + gfUIPadding), gfUIPadding, 0);
		mpOptionWindow = pSet->CreateWidgetWindow(0, vWindowPos, vWinSize, _W("Level Viewer Toolbar") );

		const float fStartY = 35 * gfUIScale;

		///////////////////////////
		// Groups
		cVector2f vGroupsSize;
		vGroupsSize.x = vWinSize.x - (gfUIPadding * 2);
		vGroupsSize.y = -1;

		cVector3f vPos = cVector3f(gfUIPadding, fStartY, 0.1f);
		float fInputWidth;
		cVector2f vButtonSize;
		const float fFontY = pSet->GetSkin()->GetFont(eGuiSkinFont_Default)->mvSize.y;

		///////////////////////////
		// Loading
		{
			//Group
			pGroup = pSet->CreateWidgetGroup(vPos, vGroupsSize, _W("Loading"),mpOptionWindow);
			vPos.x = gfUIPadding;
			vPos.y = gfUIPadding;

			//Load File
			fInputWidth = pGroup->GetSize().x - (gfUIPadding * 2);
			vButtonSize.x = fInputWidth;
			vButtonSize.y = fFontY * 1.25f;

			pButton = pSet->CreateWidgetButton(vPos, vButtonSize,_W("Load Map"),pGroup);
			pButton->AddCallback(eGuiMessage_ButtonPressed,this, kGuiCallback(PressLoadWorld));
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
		// Debug
		{
			//Group
			pGroup = pSet->CreateWidgetGroup(vPos, vGroupsSize,_W("Debug"),mpOptionWindow);
			gpDebugGroup = pGroup;
			gpDebugGroup->SetEnabled(false);
			vPos.x = gfUIPadding;
			vPos.y = gfUIPadding;

			//Occlusion Text info
			pCheckBox = pSet->CreateWidgetCheckBox(vPos, -1,_W("Show occlusion debug text info"),pGroup);
			pCheckBox->SetChecked(gbDrawOcclusionTextInfo);
			pCheckBox->AddCallback(eGuiMessage_CheckChange,this, kGuiCallback(ChangeOcclusionTextInfo));
			vPos.y+=pCheckBox->GetSize().y + (gfUIPadding * 0.25f);

			//Occlusion Gfx info
			pCheckBox = pSet->CreateWidgetCheckBox(vPos, -1, _W("Draw occlusion debug info"), pGroup);
			pCheckBox->SetChecked(gbDrawOcclusionGfxInfo);
			pCheckBox->AddCallback(eGuiMessage_CheckChange, this, kGuiCallback(ChangeOcclusionGfxInfo));
			vPos.y+=pCheckBox->GetSize().y + (gfUIPadding * 0.25f);

			//Static Occlusion Gfx info
			pCheckBox = pSet->CreateWidgetCheckBox(vPos, -1, _W("Show static debug info"), pGroup);
			pCheckBox->SetChecked(gbDrawStaticOcclusionGfxInfo);
			pCheckBox->AddCallback(eGuiMessage_CheckChange, this, kGuiCallback(ChangeStaticOcclusionGfxInfo));
			vPos.y+=pCheckBox->GetSize().y + (gfUIPadding * 0.25f);

			//Static Occlusion Gfx info
			pCheckBox = pSet->CreateWidgetCheckBox(vPos, -1, _W("Draw dyn container errors"), pGroup);
			pCheckBox->SetChecked(gbDrawDynContainerDebug);
			pCheckBox->AddCallback(eGuiMessage_CheckChange, this, kGuiCallback(ChangeDynamicContainerDebug));
			vPos.y+=pCheckBox->GetSize().y + (gfUIPadding * 0.25f);

			//Container debug
			pCheckBox = pSet->CreateWidgetCheckBox(vPos, -1, _W("Draw container info"), pGroup);
			pCheckBox->SetChecked(gbDrawContainerDebug);
			pCheckBox->AddCallback(eGuiMessage_CheckChange, this, kGuiCallback(ChangeContainerInfo));
			vPos.y+=pCheckBox->GetSize().y + (gfUIPadding * 0.25f);

			//Combined objects debug
			pCheckBox = pSet->CreateWidgetCheckBox(vPos, -1, _W("Draw combined object outlines"), pGroup);
			pCheckBox->SetChecked(gbDrawSepperateObjects);
			pCheckBox->AddCallback(eGuiMessage_CheckChange, this, kGuiCallback(ChangeCombinedObjectInfo));
			vPos.y+=pCheckBox->GetSize().y + (gfUIPadding * 0.25f);

			//Draw physics debug
			pCheckBox = pSet->CreateWidgetCheckBox(vPos, -1, _W("Draw physics info"), pGroup);
			pCheckBox->SetChecked(gbDrawPhysicsDebug);
			pCheckBox->AddCallback(eGuiMessage_CheckChange, this, kGuiCallback(ChangePhysicsDebugInfo));
			vPos.y+=pCheckBox->GetSize().y + (gfUIPadding * 0.25f);

			//Draw sound debug
			pCheckBox = pSet->CreateWidgetCheckBox(vPos, -1, _W("Show sound debug"), pGroup);
			pCheckBox->SetChecked(gbDrawSoundDebug);
			pCheckBox->AddCallback(eGuiMessage_CheckChange, this, kGuiCallback(ChangeSoundDebugInfo));
			vPos.y+=pCheckBox->GetSize().y + (gfUIPadding * 0.25f);

			//Render sound debug
			pCheckBox = pSet->CreateWidgetCheckBox(vPos, -1, _W("Render sounds"), pGroup);
			pCheckBox->SetChecked(gbRenderSoundsPlaying);
			pCheckBox->AddCallback(eGuiMessage_CheckChange, this, kGuiCallback(ChangeSoundRender));
			vPos.y+=pCheckBox->GetSize().y + (gfUIPadding * 0.25f);

			//Render sound debug
			pCheckBox = pSet->CreateWidgetCheckBox(vPos, -1, _W("Render path nodes"), pGroup);
			pCheckBox->SetChecked(gbRenderPathNodes);
			pCheckBox->AddCallback(eGuiMessage_CheckChange, this, kGuiCallback(ChangeRenderPathNodes));
			vPos.y += pCheckBox->GetSize().y + gfUIPadding;
						
			//Group end
			vGroupsSize.y = vPos.y;
			pGroup->SetSize(vGroupsSize);
		}

		vPos.y = pGroup->GetLocalPosition().y + pGroup->GetSize().y + gfUIPadding;

		///////////////////////////
		// Graphics
		{
			//Group
			pGroup = pSet->CreateWidgetGroup(vPos,vGroupsSize,_W("Graphics"),mpOptionWindow);
			gpGraphicsGroup = pGroup;
			gpGraphicsGroup->SetEnabled(false);
			vPos.x = gfUIPadding;
			vPos.y = gfUIPadding;

			//SSAO
			pCheckBox = pSet->CreateWidgetCheckBox(vPos,-1,_W("SSAO Active"),pGroup);
			pCheckBox->SetChecked(pSettings->mbSSAOActive);
			pCheckBox->AddCallback(eGuiMessage_CheckChange,this, kGuiCallback(ChangeSSAOActive));
			vPos.y += pCheckBox->GetSize().y + (gfUIPadding*0.25f);

			//Bloom
			pCheckBox = pSet->CreateWidgetCheckBox(vPos,-1,_W("Bloom Active"),pGroup);
			pCheckBox->SetChecked(gpPostEffectComp->GetPostEffect(int(eMapViewPostEffect_Bloom))->IsActive());
			pCheckBox->AddCallback(eGuiMessage_CheckChange,this, kGuiCallback(ChangeBloomActive));
			vPos.y += pCheckBox->GetSize().y + (gfUIPadding * 0.25f);

			//Tonemap
			pCheckBox = pSet->CreateWidgetCheckBox(vPos, -1, _W("Tonemap Active"), pGroup);
			pCheckBox->SetChecked(gpPostEffectComp->GetPostEffect(int(eMapViewPostEffect_Tonemap))->IsActive());
			pCheckBox->AddCallback(eGuiMessage_CheckChange, this, kGuiCallback(ChangeTonemapActive));
			vPos.y += pCheckBox->GetSize().y + (gfUIPadding * 0.25f);

			//FXAA
			pCheckBox = pSet->CreateWidgetCheckBox(vPos, -1, _W("FXAA Active"), pGroup);
			pCheckBox->SetChecked(gpPostEffectComp->GetPostEffect(int(eMapViewPostEffect_FXAA))->IsActive());
			pCheckBox->AddCallback(eGuiMessage_CheckChange, this, kGuiCallback(ChangeFXAAActive));
			vPos.y += pCheckBox->GetSize().y + (gfUIPadding * 0.25f);

			//Ambient active
			pCheckBox = pSet->CreateWidgetCheckBox(vPos,-1,_W("Ambient Active"),pGroup);
			if(mpAmbientBox)pCheckBox->SetChecked(mpAmbientBox->IsVisible());
			pCheckBox->AddCallback(eGuiMessage_CheckChange,this, kGuiCallback(ChangeAmbientActive));
			mpCheckAmbientActive = pCheckBox;
			vPos.y += pCheckBox->GetSize().y + (gfUIPadding * 0.25f);

			//Ambient intensity
			pLabel = pSet->CreateWidgetLabel(vPos, cVector2f(fInputWidth, fFontY), _W("Intensity:"), pGroup);
			vPos.y += pLabel->GetSize().y;

			pSlider = pSet->CreateWidgetSlider(eWidgetSliderOrientation_Horizontal,vPos,vButtonSize,255,pGroup);
			pSlider->AddCallback(eGuiMessage_SliderMove,this, kGuiCallback(ChangeAmbientColor));
			if(mpAmbientBox)pSlider->SetValue( (int)(mpAmbientBox->GetDiffuseColor().r * 255.0 + 0.5f));
			pSlider->SetBarValueSize(pSlider->GetMaxValue() / 4);
			mpSliderAmbientColor = pSlider;
			vPos.y += pSlider->GetSize().y + (gfUIPadding * 0.25f);

			//Draw particles
			pCheckBox = pSet->CreateWidgetCheckBox(vPos,-1,_W("Draw Particles"),pGroup);
			pCheckBox->SetChecked(gbDrawParticles);
			pCheckBox->AddCallback(eGuiMessage_CheckChange,this, kGuiCallback(ChangeDrawParticles));
			vPos.y += pCheckBox->GetSize().y + (gfUIPadding * 0.25f);

			//Draw billboards
			pCheckBox = pSet->CreateWidgetCheckBox(vPos, -1, _W("Draw Billboards"), pGroup);
			pCheckBox->SetChecked(gbDrawBillboards);
			pCheckBox->AddCallback(eGuiMessage_CheckChange, this, kGuiCallback(ChangeDrawBillboards));
			vPos.y += pCheckBox->GetSize().y + (gfUIPadding * 0.25f);

			//Draw shadows
			pCheckBox = pSet->CreateWidgetCheckBox(vPos, -1, _W("Draw Shadows"), pGroup);
			pCheckBox->SetChecked(gbDrawShadows);
			pCheckBox->AddCallback(eGuiMessage_CheckChange, this, kGuiCallback(ChangeDrawShadows));
			vPos.y += pCheckBox->GetSize().y + gfUIPadding;

			//Group end
			vGroupsSize.y = vPos.y;
			pGroup->SetSize(vGroupsSize);
		}

		vPos.y = pGroup->GetLocalPosition().y + pGroup->GetSize().y + gfUIPadding;

		//////////////////////////
		//Graphics
		{
			//Group
			pGroup = pSet->CreateWidgetGroup(vPos, vGroupsSize, _W("Misc. Graphics"), mpOptionWindow);
			gpGraphicsMiscGroup = pGroup;
			gpGraphicsMiscGroup->SetEnabled(false);
			vPos.x = gfUIPadding;
			vPos.y = gfUIPadding;

			//Occlusion test
			pCheckBox = pSet->CreateWidgetCheckBox(vPos,-1,_W("Occlusion test"),pGroup);
			pCheckBox->SetChecked(true);
			pCheckBox->AddCallback(eGuiMessage_CheckChange,this, kGuiCallback(ChangeOcclusionTest));
			vPos.y += pCheckBox->GetSize().y + (gfUIPadding*0.25f);

			//Reflect world
			pCheckBox = pSet->CreateWidgetCheckBox(vPos, -1, _W("Reflect World"), pGroup);
			pCheckBox->SetChecked(true);
			pCheckBox->AddCallback(eGuiMessage_CheckChange, this, kGuiCallback(ChangeReflectWorld));
			vPos.y += pCheckBox->GetSize().y + (gfUIPadding*0.25f);

			//Large light test
			pCheckBox = pSet->CreateWidgetCheckBox(vPos, -1,_W("Large light test"),pGroup);
			pCheckBox->SetChecked(cRendererDeferred::GetOcclusionTestLargeLights());
			pCheckBox->AddCallback(eGuiMessage_CheckChange,this, kGuiCallback(ChangeLargeLightTest));
			vPos.y += pCheckBox->GetSize().y + gfUIPadding;

			//Group end
			vGroupsSize.y = vPos.y;
			pGroup->SetSize(vGroupsSize);
		}

		vWinSize.y = pGroup->GetLocalPosition().y + pGroup->GetSize().y + gfUIPadding;
		mpOptionWindow->SetSize(vWinSize);

		//////////////////////////
		//Physics
		{
			
		}




		InitGuiAfterLoad();
	}
	
	//--------------------------------------------------------------

	bool PressLoadWorld(iWidget* apWidget,const cGuiMessageData& aData)
	{
		mvPickedFiles.clear();
		cGuiSet *pSet = gpSimpleCamera->GetSet();
		cGuiPopUpFilePicker* pPicker = pSet->CreatePopUpLoadFilePicker(mvPickedFiles,false,msCurrentFilePath,false, this, kGuiCallback(LoadWorldFromFilePicker));
		pPicker->AddCategory(_W("Maps"),_W("*.map"));
		//pPicker->SetSaveFileDest(_W("maps"));

		return true;
	}
	kGuiCallbackFuncEnd(cSimpleUpdate,PressLoadWorld)  

	bool PressReload(iWidget* apWidget,const cGuiMessageData& aData)
	{
		LoadWorld(gsMapFile, true, true);
		InitGuiAfterLoad();

		return true;
	}
	kGuiCallbackFuncEnd(cSimpleUpdate,PressReload)  

	bool LoadWorldFromFilePicker(iWidget* apWidget,const cGuiMessageData& aData)
	{
		if(mvPickedFiles.empty()) return true;

		tWString& sFilePath = mvPickedFiles[0];

		msCurrentFilePath = cString::GetFilePathW(sFilePath);
		gpEngine->GetResources()->AddResourceDir(msCurrentFilePath,false);

		gsMapFile = cString::To8Char(cString::GetFileNameW(sFilePath));
		LoadWorld(gsMapFile, true, false);  
		InitGuiAfterLoad();

		return true;		
	}
	kGuiCallbackFuncEnd(cSimpleUpdate,LoadWorldFromFilePicker)  

	//--------------------------------------------------------------

	bool ChangeOcclusionTextInfo(iWidget* apWidget,const cGuiMessageData& aData)
	{
		gbDrawOcclusionTextInfo = aData.mlVal == 1;	
		return true;
	}
	kGuiCallbackFuncEnd(cSimpleUpdate,ChangeOcclusionTextInfo)  

	bool ChangeOcclusionGfxInfo(iWidget* apWidget,const cGuiMessageData& aData)
	{
		gbDrawOcclusionGfxInfo = aData.mlVal == 1;	

		//mpTestViewPort->SetVisible(gbDrawOcclusionGfxInfo);
		//mpTestViewPort->SetActive(gbDrawOcclusionGfxInfo);

		return true;
	}
	kGuiCallbackFuncEnd(cSimpleUpdate,ChangeOcclusionGfxInfo)

	bool ChangeStaticOcclusionGfxInfo(iWidget* apWidget,const cGuiMessageData& aData)
	{
		gbDrawStaticOcclusionGfxInfo = aData.mlVal == 1;	
		return true;
	}
	kGuiCallbackFuncEnd(cSimpleUpdate,ChangeStaticOcclusionGfxInfo)

	bool ChangeDynamicContainerDebug(iWidget* apWidget,const cGuiMessageData& aData)
	{
		gbDrawDynContainerDebug = aData.mlVal == 1;	
		return true;
	}
	kGuiCallbackFuncEnd(cSimpleUpdate,ChangeDynamicContainerDebug)

	
	bool ChangeContainerInfo(iWidget* apWidget,const cGuiMessageData& aData)
	{
		gbDrawContainerDebug = aData.mlVal == 1;
		return true;
	}
	kGuiCallbackFuncEnd(cSimpleUpdate,ChangeContainerInfo)

	bool ChangeCombinedObjectInfo(iWidget* apWidget,const cGuiMessageData& aData)
	{
		gbDrawSepperateObjects = aData.mlVal == 1;
		return true;
	}
	kGuiCallbackFuncEnd(cSimpleUpdate,ChangeCombinedObjectInfo)

		
	bool ChangePhysicsDebugInfo(iWidget* apWidget,const cGuiMessageData& aData)
	{
		gbDrawPhysicsDebug = aData.mlVal == 1;
		return true;
	}
	kGuiCallbackFuncEnd(cSimpleUpdate,ChangePhysicsDebugInfo)

	bool ChangeSoundDebugInfo(iWidget* apWidget,const cGuiMessageData& aData)
	{
		gbDrawSoundDebug = aData.mlVal == 1;
		return true;
	}
	kGuiCallbackFuncEnd(cSimpleUpdate,ChangeSoundDebugInfo)

	bool ChangeSoundRender(iWidget* apWidget,const cGuiMessageData& aData)
	{
		gbRenderSoundsPlaying = aData.mlVal == 1;
		return true;
	}
	kGuiCallbackFuncEnd(cSimpleUpdate,ChangeSoundRender)

	bool ChangeRenderPathNodes(iWidget* apWidget,const cGuiMessageData& aData)
	{
		gbRenderPathNodes = aData.mlVal == 1;
		return true;
	}
	kGuiCallbackFuncEnd(cSimpleUpdate,ChangeRenderPathNodes)
	
	//--------------------------------------------------------------
	
	bool ChangeSSAOActive(iWidget* apWidget,const cGuiMessageData& aData)
	{
		cRenderSettings *pSettings = gpSimpleCamera->GetViewport()->GetRenderSettings();

        pSettings->mbSSAOActive = aData.mlVal == 1;

		return true;
	}
	kGuiCallbackFuncEnd(cSimpleUpdate,ChangeSSAOActive)

	bool ChangeBloomActive(iWidget* apWidget,const cGuiMessageData& aData)
	{
		gpPostEffectComp->GetPostEffect(int(eMapViewPostEffect_Bloom))->SetActive(aData.mlVal == 1);
		return true;
	}
	kGuiCallbackFuncEnd(cSimpleUpdate,ChangeBloomActive)
	
	bool ChangeTonemapActive(iWidget* apWidget, const cGuiMessageData& aData)
	{
		gpPostEffectComp->GetPostEffect(int(eMapViewPostEffect_Tonemap))->SetActive(aData.mlVal == 1);
		return true;
	}
	kGuiCallbackFuncEnd(cSimpleUpdate, ChangeTonemapActive)

	bool ChangeFXAAActive(iWidget* apWidget, const cGuiMessageData& aData)
	{
		gpPostEffectComp->GetPostEffect(int(eMapViewPostEffect_FXAA))->SetActive(aData.mlVal == 1);
		return true;
	}
	kGuiCallbackFuncEnd(cSimpleUpdate, ChangeFXAAActive)

	bool ChangeAmbientActive(iWidget* apWidget,const cGuiMessageData& aData)
	{
		mpAmbientBox->SetVisible(aData.mlVal == 1);

		return true;
	}
	kGuiCallbackFuncEnd(cSimpleUpdate,ChangeAmbientActive)
		
	bool ChangeAmbientColor(iWidget* apWidget,const cGuiMessageData& aData)
	{
		mpAmbientBox->SetDiffuseColor(cColor( ((float)aData.mlVal) / 255.0f, 1.0f ));
		return true;
	}
	kGuiCallbackFuncEnd(cSimpleUpdate,ChangeAmbientColor)  


	bool ChangeScatterLength(iWidget* apWidget,const cGuiMessageData& aData)
	{
		float fVal = ((float)aData.mlVal)/200.0f * gfScatterLengthMaxVal + gfScatterLengthMinVal;
		
		cRendererDeferred::SetSSAOScatterLengthMul(fVal);
		mpLabelScatterLength->SetText(cString::ToStringW(fVal,4));

		return true;
	}
	kGuiCallbackFuncEnd(cSimpleUpdate,ChangeScatterLength)  


	bool ChangeScatterMin(iWidget* apWidget,const cGuiMessageData& aData)
	{
		float fVal = ((float)aData.mlVal)/200.0f * gfScatterMinMaxVal + gfScatterMinMinVal;

		cRendererDeferred::SetSSAOScatterLengthMin(fVal);
		mpLabelScatterMin->SetText(cString::ToStringW(fVal,4));

		return true;
	}
	kGuiCallbackFuncEnd(cSimpleUpdate,ChangeScatterMin)  

	bool ChangeScatterMax(iWidget* apWidget,const cGuiMessageData& aData)
	{
		float fVal = ((float)aData.mlVal)/200.0f * gfScatterMaxMaxVal + gfScatterMaxMinVal;

		cRendererDeferred::SetSSAOScatterLengthMax(fVal);
		mpLabelScatterMax->SetText(cString::ToStringW(fVal,4));

		return true;
	}
	kGuiCallbackFuncEnd(cSimpleUpdate,ChangeScatterMax)  
  

	bool ChangeDrawParticles(iWidget* apWidget,const cGuiMessageData& aData)
	{
		gbDrawParticles = aData.mlVal == 1;

		cParticleSystemIterator it = mpWorld->GetParticleSystemIterator();
		while(it.HasNext())
		{
			cParticleSystem *pPS = it.Next();

            pPS->SetActive(gbDrawParticles);
			pPS->SetVisible(gbDrawParticles);
		}

		return true;
	}
	kGuiCallbackFuncEnd(cSimpleUpdate,ChangeDrawParticles)

	bool ChangeDrawBillboards(iWidget* apWidget,const cGuiMessageData& aData)
	{
		gbDrawBillboards = aData.mlVal == 1;

		cBillboardIterator it = mpWorld->GetBillboardIterator();
		while(it.HasNext())
		{
			cBillboard *pBB = it.Next();

			pBB->SetActive(gbDrawBillboards);
			pBB->SetVisible(gbDrawBillboards);
		}

		return true;
	}
	kGuiCallbackFuncEnd(cSimpleUpdate,ChangeDrawBillboards)


	bool ChangeDrawShadows(iWidget* apWidget,const cGuiMessageData& aData)
	{
		gbDrawShadows = aData.mlVal == 1;

		gpSimpleCamera->GetViewport()->GetRenderSettings()->mbRenderShadows = gbDrawShadows;

		return true;
	}
	kGuiCallbackFuncEnd(cSimpleUpdate,ChangeDrawShadows)

		

	//--------------------------------------------------------------

	bool ChangeOcclusionTest(iWidget* apWidget,const cGuiMessageData& aData)
	{
		gpSimpleCamera->GetViewport()->GetRenderSettings()->mbUseOcclusionCulling = aData.mlVal==1 ? true : false;
		return true;
	}
	kGuiCallbackFuncEnd(cSimpleUpdate,ChangeOcclusionTest)  

	bool ChangeReflectWorld(iWidget* apWidget,const cGuiMessageData& aData)
	{
		gpSimpleCamera->GetViewport()->GetRenderSettings()->mbRenderWorldReflection = aData.mlVal==1 ? true : false;
		return true;
	}
	kGuiCallbackFuncEnd(cSimpleUpdate,ChangeReflectWorld)  

	bool ChangeLargeLightTest(iWidget* apWidget,const cGuiMessageData& aData)
	{
		cRendererDeferred::SetOcclusionTestLargeLights(aData.mlVal==1 ? true : false);
		return true;
	}
	kGuiCallbackFuncEnd(cSimpleUpdate,ChangeLargeLightTest)  

	//--------------------------------------------------------------

	
	void CheckObjectsInFrustum(iRenderableContainer *apContainer, int *apLights, int *apObjects)
	{
		apContainer->UpdateBeforeRendering();

		CheckObjectsInFrustumIterative(apContainer->GetRoot(), apLights,apObjects);
	}

	void CheckObjectsInFrustumIterative(iRenderableContainerNode *apNode, int *apLights, int *apObjects)
	{
		///////////////////////////////////////
		//Make sure node is updated
		apNode->UpdateBeforeUse();

		cFrustum *pCurrentFrustum = gpSimpleCamera->GetCamera()->GetFrustum();

		///////////////////////////////////////
		//Get frustum collision, if previous was inside, then this is too!
		eCollision frustumCollision = pCurrentFrustum->CollideNode(apNode);

		if(	frustumCollision == eCollision_Outside && apNode->GetParent()) //Always iterate the root node!	
		{
			return;
		}

		////////////////////////
		//Iterate children
		if(apNode->HasChildNodes())
		{
			tRenderableContainerNodeListIt childIt = apNode->GetChildNodeList()->begin();
			for(; childIt != apNode->GetChildNodeList()->end(); ++childIt)
			{
				iRenderableContainerNode *pChildNode = *childIt;
				CheckObjectsInFrustumIterative(pChildNode, apLights,apObjects);
			}
		}

		/////////////////////////////
		//Iterate objects
		if(apNode->HasObjects())
		{
			tRenderableListIt it = apNode->GetObjectList()->begin();
			for(; it != apNode->GetObjectList()->end(); ++it)
			{
				iRenderable *pObject = *it;
				if(pObject->IsVisible()==false) continue;
				
				///////////////////////////////////
				//Check if object is in frustum
				if(	frustumCollision == eCollision_Inside ||
					pCurrentFrustum->CollideBoundingVolume(pObject->GetBoundingVolume()) != eCollision_Outside)
				{
					eRenderableType renderType = pObject->GetRenderType();

					//light
					if(renderType == eRenderableType_Light)
					{
						(*apLights)++;
					}
					//Other object
					else
					{
						(*apObjects)++;
					}
				}
			}
		}
	}

	
	//--------------------------------------------------------------
	
	void OnDraw(float afFrameTime)
	{
		if(gpSimpleCamera->GetFont()==NULL) return;

		cGuiSet *pSet = gpSimpleCamera->GetSet();
		iFontData *pFont = gpSimpleCamera->GetFont();

		float fY =30 * gfUIScale;
		const float fFontSizeY = 14 * gfUIScale;
		const float fNewLine = fFontSizeY + (gfUIPadding * 0.25f);

		////////////////////////////////
		//Texture memory used:
		int lTexMem = gpEngine->GetResources()->GetTextureManager()->GetMemoryUsage()/1024;
		pSet->DrawFont(pFont,cVector3f(gfUIPadding,fY,0),fFontSizeY,cColor(1,1),_W("Texture memory usage: %d kb / %.1f Mb"),lTexMem, ((float)lTexMem) / 1024.0);
		fY+=fNewLine;

		//////////////////////
		//Occlusion rendering
		if(gbDrawOcclusionGfxInfo)
		{
			//float fY = gpSimpleCamera->GetSet()->GetVirtualSize().y - 300;
			//gpSimpleCamera->GetSet()->DrawGfx(mpTestRenderGfx,cVector3f(0,fY,0));
		}
			
		//////////////////////
		//Occlusion info
		if(gbDrawOcclusionTextInfo)
		{
			////////////////////////////////
			//Calculate how much would be seen using a normal frustum check
			int lLightsInFrustum=0;
			int lObjectsInFrustum=0;
			
            CheckObjectsInFrustum(mpWorld->GetRenderableContainer(eWorldContainerType_Dynamic),
								&lLightsInFrustum,&lObjectsInFrustum);
			CheckObjectsInFrustum(mpWorld->GetRenderableContainer(eWorldContainerType_Static),
								&lLightsInFrustum,&lObjectsInFrustum);

			////////////////////////////////
			//Number of objects visible
			cRenderSettings *pSettings = gpSimpleCamera->GetViewport()->GetRenderSettings();
			cRenderList *pRenderList = pSettings->mpRenderList;

			int lShadowCasters =0;
			for(int i=0; i<pRenderList->GetLightNum(); ++i)
			{
				iLight *pLight = pRenderList->GetLight(i);
				if(pLight->GetCastShadows() && pLight->GetLightType()==eLightType_Spot)
				{
					lShadowCasters++;
				}
			}

			gpSimpleCamera->GetSet()->DrawFont(gpSimpleCamera->GetFont(),cVector3f(gfUIPadding,fY,0),fFontSizeY,cColor(1,1),
																	_W("Num of lights: %d (%d) / %d ShadowCasters: %d"),
																	pSettings->mlNumberOfLightsRendered,
																	pRenderList->GetLightNum(),
																	lLightsInFrustum,
																	lShadowCasters);
			fY+=fNewLine;
			gpSimpleCamera->GetSet()->DrawFont(gpSimpleCamera->GetFont(),cVector3f(gfUIPadding,fY,0),fFontSizeY,cColor(1,1),
																	_W("Num of objects: %d / %d"),
																	pRenderList->GetSolidObjectNum() + pRenderList->GetTransObjectNum(),
																	lObjectsInFrustum);
			fY+=fNewLine;
			gpSimpleCamera->GetSet()->DrawFont(gpSimpleCamera->GetFont(),cVector3f(gfUIPadding,fY,0),fFontSizeY,cColor(1,1),
																	_W("Queries: %d"),
																		pSettings->mlNumberOfOcclusionQueries);
			fY+=fNewLine;
		}

		//////////////////////
		//Sound info
		if(gbDrawSoundDebug)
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
			gpSimpleCamera->GetSet()->DrawFont(gpSimpleCamera->GetFont(), cVector3f(gfUIPadding,fY,0),fFontSizeY,cColor(1,1),_W("Num of sounds: %d"),vSoundNames.size());
			fY += fNewLine;

			//Iterate sound entries and names
			int lRow=0, lCol=0;
			for(int i=0; i< (int)vSoundNames.size(); i++)
			{
				cSoundEntry *pEntry = vEntries[i];
				if(pEntry == NULL){
					lRow = 4;
					lCol =0;
					continue;
				}
				gpSimpleCamera->GetSet()->DrawFont(gpSimpleCamera->GetFont(),cVector3f(gfUIPadding + (float)lCol*(250*gfUIScale),fY+(float)lRow*fNewLine,0),fFontSizeY,cColor(1,1),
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
			if(vSoundNames.empty()==false) fY+=fNewLine * lRow;

			//////////////////////////////
			//Music
			cMusicEntry *pMusic = pMusicHandler->GetCurrentSong();
			if(pMusic)
			{
				iSoundChannel *pChannel = pMusic->mpStream;
				gpSimpleCamera->GetSet()->DrawFont(gpSimpleCamera->GetFont(),cVector3f(gfUIPadding,fY,0),fFontSizeY,cColor(1,1),
					_W("Music: '%ls' vol: %.2f playing: %d prio: %d elapsed: %.2f total time: %.2f"),
					cString::To16Char(pChannel->GetData()->GetName()).c_str(),
					pChannel->GetVolume(),
					pChannel->IsPlaying(),
					pChannel->GetPriority(),
					pChannel->GetElapsedTime(),
					pChannel->GetTotalTime()
					);
				fY += fNewLine;
			}

		}
	}

	//--------------------------------------------------------------

	void Update(float afTimeStep)
	{
		//////////////////////////////////
		// Input
		if(gpEngine->GetInput()->BecameTriggerd("MouseMode"))
		{
			gpSimpleCamera->SetMouseMode(!gpSimpleCamera->GetMouseMode());
			gpEngine->GetInput()->GetLowLevel()->LockInput(!gpSimpleCamera->GetMouseMode());
			gpEngine->GetInput()->GetLowLevel()->RelativeMouse(!gpSimpleCamera->GetMouseMode());
		}

		//////////////////////////////////////////
		// Body picking
		if(mpWorld && gpEngine->GetInput()->BecameTriggerd("ContainerBugCheck"))
		{
			CheckDynamicContainerBugs();
		}
		if(mpWorld && gpEngine->GetInput()->BecameTriggerd("RebuildDynamic"))
		{
			Log("---------------- REBUILDING DYNAMIC --------------------\n");
			cRenderableContainer_DynBoxTree* pBoxTree = static_cast<cRenderableContainer_DynBoxTree*>(mpWorld->GetRenderableContainer(eWorldContainerType_Dynamic));
			pBoxTree->RebuildNodes();
		}

		//////////////////////////////////////////
		// Body picking
		if(mpPhysicsWorld && gpEngine->GetInput()->IsTriggerd("LeftMouse"))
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
	
	cSimpleRenderCallback renderCallback;
	cTestRenderCallback testRenderCallback;
	
	cWidgetWindow *mpOptionWindow;

	cLightBox *mpAmbientBox;

	cWorld *mpTestWorld;
	iPhysicsWorld *mpPhysicsWorld;
	iTexture *mpTestRenderTexture;
	cViewport *mpTestViewPort;
	iFrameBuffer *mpTestFrameBuffer;
	cGuiGfxElement *mpTestRenderGfx;

	tWStringVec mvPickedFiles;
	tWString msCurrentFilePath;

	cBodyPicker mBodyPicker;

	cWidgetCheckBox *mpCheckAmbientActive;
	cWidgetSlider *mpSliderAmbientColor;
	cWidgetLabel *mpLabelScatterLength;
	cWidgetLabel *mpLabelScatterMin;
	cWidgetLabel *mpLabelScatterMax;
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
/*#ifdef WIN32
	TCHAR buffer[MAX_PATH];
	HMODULE module = GetModuleHandle(NULL);
	GetModuleFileName(module, buffer,MAX_PATH);
	tString sDir = cString::GetFilePath(buffer);
	SetCurrentDirectory(sDir.c_str());
#endif*/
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

	//cRendererDeferred::SetShadowMapQuality(eShadowMapQuality_Low);
	//cRendererDeferred::SetShadowMapResolution(eShadowMapResolution_Low);

	tWString sPersonalDir = cString::ReplaceCharToW(cPlatform::GetSystemSpecialPath(eSystemPath_Personal), _W("\\"), _W("/"));
#ifdef USERDIR_RESOURCES
	tWString sUserResourceDir = sPersonalDir + PERSONAL_RELATIVEROOT PERSONAL_RELATIVEGAME_PARENT PERSONAL_RESOURCES;
#endif

	// Create the base personal folders
	tWStringVec vDirs;
#ifdef USERDIR_RESOURCES
	SetupBaseDirs(vDirs, _W("HPL2"), _W(""),true);
#else
	SetupBaseDirs(vDirs, _W("frictionalgames/HPL2.0"));
#endif
	CreateBaseDirs(vDirs, sPersonalDir);

	SetLogFile(sPersonalDir + PERSONAL_RELATIVEROOT _W("frictionalgames/HPL2.0/MapView.log"));

	gpConfig = hplNew( cConfigFile, (sPersonalDir + PERSONAL_RELATIVEROOT _W("frictionalgames/HPL2.0/MapView.cfg") ));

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
	vars.mGraphics.mDisplayMode = (gpConfig->GetBool("Screen", "Fullscreen", false)) ? eDisplayMode_Fullscreen : eDisplayMode_Windowed;
	gpEngine = CreateHPLEngine(eHplAPI_OpenGL, eHplSetup_All, &vars);
	gpEngine->GetGraphics()->GetLowLevel()->SetVsyncActive(false);
	gpEngine->SetWaitIfAppOutOfFocus(true);


	gsNodeCont_Name = gpConfig->GetString("NodeCont","Name", "MapViewTest");
	gvNodeCont_BodySize = gpConfig->GetVector3f("NodeCont","BodySize", cVector3f(1, 1.5f, 1));
	gbNodeCont_NodeAtCenter = gpConfig->GetBool("NodeCont","NodeAtCenter", false);
	glNodeCont_MinEdges = gpConfig->GetInt("NodeCont","MinEdges", 2);
	glNodeCont_MaxEdges = gpConfig->GetInt("NodeCont","MaxEdges", 6);
	gfNodeCont_MaxEdgeDistance = gpConfig->GetFloat("NodeCont","MaxEdgeDistance", 5.0f);
	gfNodeCont_MaxHeight = gpConfig->GetFloat("NodeCont","MaxHeight", 0.41f);

	if(asCommandline != "")
	{
		gsMapFile = asCommandline;
		gsMapFile = cString::ReplaceCharTo(gsMapFile,"\"","");

		tString sModelDir = cString::GetFilePath(gsMapFile);
		tWString sDir = cString::To16Char(sModelDir);
		if(sDir != _W(""))
			gpEngine->GetResources()->AddResourceDir(sDir,false);

		gsMapFile = cString::GetFileName(gsMapFile);
	}
	
		gpEngine->GetGraphics()->GetLowLevel()->SetWindowCaption("HPL2.0 Level Viewer");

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
	gpSimpleCamera = hplNew(cSimpleCamera, (Update.GetName(),gpEngine, Update.mpWorld, 10, cVector3f(0,0,9), true, pSkin));

	gpEngine->GetUpdater()->AddUpdate("Default", gpSimpleCamera);

	Update.SetupView();

	//Run the engine
	gpEngine->Run();

	
	hplDelete (gpSimpleCamera);

	//Delete the engine
	DestroyHPLEngine(gpEngine);

	gpConfig->GetString("NodeCont","Name", gsNodeCont_Name);
	gpConfig->SetVector3f("NodeCont","BodySize", gvNodeCont_BodySize);
	gpConfig->SetBool("NodeCont","NodeAtCenter", gbNodeCont_NodeAtCenter);
	gpConfig->SetInt("NodeCont","MinEdges", glNodeCont_MinEdges);
	gpConfig->SetInt("NodeCont","MaxEdges", glNodeCont_MaxEdges);
	gpConfig->SetFloat("NodeCont","MaxEdgeDistance", gfNodeCont_MaxEdgeDistance);
	gpConfig->SetFloat("NodeCont","MaxHeight",gfNodeCont_MaxHeight );

	gpConfig->SetInt("Screen","Width",vars.mGraphics.mvScreenSize.x);
	gpConfig->SetInt("Screen","Height",vars.mGraphics.mvScreenSize.y);
	gpConfig->SetBool("Screen","FullScreen",vars.mGraphics.mDisplayMode==eDisplayMode_Fullscreen);

	gpConfig->SetString("Personalization", "Skin", gsSkinFile_Name);

	gpConfig->Save();
	hplDelete(gpConfig);

	cMemoryManager::LogResults();

	return 0;
}
