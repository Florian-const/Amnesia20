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

#include "ModelEditorWindowPhysicsTest.h"

#include "ModelEditor.h"
#include "ModelEditorWorld.h"
#include "../common/EditorHelper.h"

#include <algorithm>

//------------------------------------------------------------------------------------

/////////////////////////////////////
// Static members init
bool cModelEditorWindowPhysicsTest::mbBuoyancyActive = false;
float cModelEditorWindowPhysicsTest::mfBuoyancyDensity = 100;
float cModelEditorWindowPhysicsTest::mfBuoyancyLinearViscosity = 0.2f; 
float cModelEditorWindowPhysicsTest::mfBuoyancyAngularViscosity = 0.2f;
cPlanef cModelEditorWindowPhysicsTest::mBuoyancySurface = cPlanef(0,1,0,-1);

//------------------------------------------------------------------------------------

/////////////////////////////////////////////////////////////////////////
// BODY PICKER
/////////////////////////////////////////////////////////////////////////

//------------------------------------------------------------------------------------

cBodyPicker::cBodyPicker()
{
	Clear();
}

void cBodyPicker::Clear()
{
	mfLastT = 100000.0f;
	mpPickedBody = NULL;
}

bool cBodyPicker::OnIntersect(iPhysicsBody *pBody,cPhysicsRayParams *apParams)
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

//------------------------------------------------------------------------------------

/////////////////////////////////////////////////////////////////////////
// RENDER CALLBACK
/////////////////////////////////////////////////////////////////////////

//------------------------------------------------------------------------------------

void cPhysicsTestRenderCallback::OnPostSolidDraw(cRendererCallbackFunctions* apFunctions)
{
	cMeshEntity* pEntity = mpWindow->mpTestEntity;

	apFunctions->SetDepthTest(true);
	apFunctions->SetDepthWrite(false);
	apFunctions->SetBlendMode(eMaterialBlendMode_None);

	apFunctions->SetProgram(NULL);
	apFunctions->SetTextureRange(NULL, 0);
	apFunctions->SetMatrix(NULL);

	const float fUIScale = mpWindow->GetEditor()->GetUserInterfaceScale();
	
	if(mbDrawDebug)
	{
		/////////////////////////
		// Render Body Shape Debug
		
		cColor colBodySh = cColor(0.75f, 0.8f, 0.7f, 1);
		apFunctions->SetDepthTestFunc(eDepthTestFunc_LessOrEqual);
		apFunctions->SetBlendMode(eMaterialBlendMode_None);
		mpWindow->mpTestPhysicsWorld->RenderDebugGeometry(apFunctions->GetLowLevelGfx(), colBodySh, 2.0f * fUIScale);
		
		apFunctions->SetDepthTestFunc(eDepthTestFunc_Greater);
		apFunctions->SetBlendMode(eMaterialBlendMode_Alpha);
		colBodySh.a = 0.1f;
		mpWindow->mpTestPhysicsWorld->RenderDebugGeometry(apFunctions->GetLowLevelGfx(), colBodySh, 1.0f * fUIScale);
		
		//

		apFunctions->SetDepthTestFunc(eDepthTestFunc_Less);
		apFunctions->SetBlendMode(eMaterialBlendMode_None);

		/////////////////////////
		// Render Joint Debug

		std::vector<iPhysicsJoint*>& vJoints = mpWindow->mvJoints;

		cColor colJoint = cColor(1.0f, 0.75f, 0.0f, 1);

		for(size_t i=0;i<vJoints.size(); ++i)
		{
			iPhysicsJoint *pJoint = vJoints[i];
            
			cVector3f vPivot = pJoint->GetPivotPoint();

			colJoint.a = 1.0f;
			apFunctions->SetDepthTestFunc(eDepthTestFunc_LessOrEqual);
			apFunctions->SetBlendMode(eMaterialBlendMode_None);
			apFunctions->GetLowLevelGfx()->DrawCircleBillboard(vPivot, 0.01f, apFunctions->GetFrustum()->GetForward(), colJoint, 16, 3.0f * fUIScale);
			apFunctions->GetLowLevelGfx()->DrawLine(vPivot,vPivot + pJoint->GetPinDir()*0.25f , colJoint, 2.0f * fUIScale);

			apFunctions->SetDepthTestFunc(eDepthTestFunc_Greater);
			apFunctions->SetBlendMode(eMaterialBlendMode_Alpha);
			colJoint.a = 0.5f;
			apFunctions->GetLowLevelGfx()->DrawCircleBillboard(vPivot, 0.01f, apFunctions->GetFrustum()->GetForward(), colJoint, 16, 2.0f * fUIScale);
			apFunctions->GetLowLevelGfx()->DrawLine(vPivot, vPivot + pJoint->GetPinDir() * 0.5f, colJoint, 1.0f * fUIScale);
		}
	}

	if(mbDrawSkeleton && pEntity && pEntity->GetMesh()->GetSkeleton())
	{
		apFunctions->SetDepthTest(false);
		
		cNode3DIterator it = mpWindow->mpTestEntity->GetBoneStateRoot()->GetChildIterator();

		while(it.HasNext())
		{
			cNode3D *pChild = static_cast<cNode3D*>(it.Next());
			DrawSkeletonRec(apFunctions ,pChild);
		}
	}

	apFunctions->SetDepthTest(true);

	if(mpBodyPicker->mpPickedBody==NULL) return;

	cColor dragCol = cColor(0.89f,0,0.05f,1);

	apFunctions->GetLowLevelGfx()->DrawCircleBillboard(mpBodyPicker->mvPos, 0.075f, apFunctions->GetFrustum()->GetForward(), dragCol, 32, 2.0f * fUIScale);
	
	apFunctions->SetDepthTest(false);
	apFunctions->GetLowLevelGfx()->DrawCircleBillboard(mvDragPos, 0.1f, apFunctions->GetFrustum()->GetForward(), dragCol, 16, 2.0f * fUIScale);
	apFunctions->SetDepthTest(true);

	apFunctions->SetDepthTestFunc(eDepthTestFunc_LessOrEqual);
	apFunctions->SetBlendMode(eMaterialBlendMode_None);
	apFunctions->GetLowLevelGfx()->DrawLine(mpBodyPicker->mvPos, mvDragPos, dragCol, 2.0f * fUIScale);
	
	apFunctions->SetDepthTestFunc(eDepthTestFunc_Greater);
	apFunctions->SetBlendMode(eMaterialBlendMode_Alpha);
	dragCol.a = 0.2f;
	apFunctions->GetLowLevelGfx()->DrawLine(mpBodyPicker->mvPos, mvDragPos, dragCol, 2.0f * fUIScale);

	apFunctions->SetDepthTestFunc(eDepthTestFunc_Less);
	apFunctions->SetBlendMode(eMaterialBlendMode_None);

}

//------------------------------------------------------------------------------------

void cPhysicsTestRenderCallback::DrawSkeletonRec(cRendererCallbackFunctions* apFunctions, cNode3D* apBoneState)
{
	const float fUIScale = mpWindow->GetEditor()->GetUserInterfaceScale();

	cVector3f vCameraSpacePos = cMath::MatrixMul(apFunctions->GetFrustum()->GetViewMatrix(), apBoneState->GetWorldPosition());		
	float fSize = cMath::Min(-0.01f * vCameraSpacePos.z, 0.03f);
	
	cColor colSkel = cColor(0.5f, 0.25f, 0.25f, 1);
	apFunctions->GetLowLevelGfx()->DrawCircleBillboard(apBoneState->GetWorldPosition(), fSize, apFunctions->GetFrustum()->GetForward(), colSkel, 16, 3*fUIScale);
	
	cNode3DIterator it = apBoneState->GetChildIterator();
	while(it.HasNext())
	{
		cNode3D *pChild = static_cast<cNode3D*>(it.Next());
		apFunctions->GetLowLevelGfx()->DrawLine(apBoneState->GetWorldPosition(), pChild->GetWorldPosition(), colSkel, 2*fUIScale);
		DrawSkeletonRec(apFunctions, pChild);
	}
}

//------------------------------------------------------------------------------------

/////////////////////////////////////////////////////////////////////////
// CONSTRUCTORS
/////////////////////////////////////////////////////////////////////////

//------------------------------------------------------------------------------------

cModelEditorWindowPhysicsTest::cModelEditorWindowPhysicsTest(iEditorBase* apEditor, iFrameBuffer* apFB): iEditorWindow(apEditor, 
																													   "Physics Test Window"),
																										 iEditorViewport(apEditor, 
																														 apEditor->GetEngine()->GetScene()->CreateWorld("PhysicsTestWorld"), 
																														 apFB)
{
	mpTestWorld = mpEngineViewport->GetWorld();
	mpTestEntity = NULL;
	mvMainLights.clear();
	mvBackLights.clear();

	mpPrevAttention = NULL;

	mbViewMode = false;

	mRenderCallback.mpBodyPicker = &mBodyPicker;
	mRenderCallback.mpWindow = this;
}

//------------------------------------------------------------------------------------

cModelEditorWindowPhysicsTest::~cModelEditorWindowPhysicsTest()
{
	cScene* pScene = mpEditor->GetEngine()->GetScene();
	cPhysics* pPhysics = mpEngine->GetPhysics();

	if(mpTestEntity)
	{
		mpTestWorld->DestroyMeshEntity(mpTestEntity);
		mpTestEntity = NULL;
	}
	mpEngineViewport->SetWorld(NULL);
	mpTestWorld->SetPhysicsWorld(NULL);
	pPhysics->DestroyWorld(mpTestPhysicsWorld);
	pScene->DestroyWorld(mpTestWorld);
}

//------------------------------------------------------------------------------------

/////////////////////////////////////////////////////////////////////////
// PUBLIC METHODS
/////////////////////////////////////////////////////////////////////////

//------------------------------------------------------------------------------------

void cModelEditorWindowPhysicsTest::SetSelectedAnimation(int alX)
{
	if(mpInpAnimations)
		mpInpAnimations->SetValue(alX);
}

int cModelEditorWindowPhysicsTest::GetSelectedAnimation()
{
	return mpInpAnimations->GetValue();
}

//------------------------------------------------------------------------------------

/////////////////////////////////////////////////////////////////////////
// PROTECTED METHODS
/////////////////////////////////////////////////////////////////////////

//------------------------------------------------------------------------------------

bool cModelEditorWindowPhysicsTest::WindowSpecificInputCallback(iEditorInput* apInput)
{
	bool bBuoyancyUpdated = false;

	if(apInput==mpInpAnimations)
	{
		int lAnim = mpInpAnimations->GetValue();
		if(lAnim<=0)
		{
			if(mpTestEntity)
				mpTestEntity->Stop();
		}
		else
		{
			lAnim--;
			if(mpTestEntity)
				mpTestEntity->Play(lAnim, true,true);
		}
	}
	else if(apInput==mpInpShowDebug)
		mRenderCallback.mbDrawDebug = mpInpShowDebug->GetValue();
	else if(apInput==mpInpShowSkeleton)
		mRenderCallback.mbDrawSkeleton = mpInpShowSkeleton->GetValue();
	else if (apInput == mpInpMainLight)
	{
		for(iLight* pLight : mvMainLights)
		pLight->SetVisible(mpInpMainLight->GetValue());
	}
	else if (apInput == mpInpBackLight)
	{
		for (iLight* pLight : mvBackLights)
			pLight->SetVisible(mpInpBackLight->GetValue());
	}
	else if(apInput==mpInpBuoyancyActive)
	{
		mbBuoyancyActive = mpInpBuoyancyActive->GetValue();
		bBuoyancyUpdated = true;
	}
	else if(apInput==mpInpBuoyancyDensity)
	{
		mfBuoyancyDensity = mpInpBuoyancyDensity->GetValue();
		bBuoyancyUpdated = true;
	}
	else if(apInput==mpInpBuoyancyAngularViscosity)
	{
		mfBuoyancyAngularViscosity = mpInpBuoyancyAngularViscosity->GetValue();
		bBuoyancyUpdated = true;
	}
	else if(apInput==mpInpBuoyancyLinearViscosity)
	{
		mfBuoyancyLinearViscosity = mpInpBuoyancyLinearViscosity->GetValue();
		bBuoyancyUpdated = true;
	}
	else if(apInput==mpInpBuoyancySurfaceHeight)
	{
		mBuoyancySurface.d = -mpInpBuoyancySurfaceHeight->GetValue();
		bBuoyancyUpdated = true;
	}

	if (bBuoyancyUpdated)
	{
		UpdateBuoyancy();
	
	}
		

	return true;
}

//------------------------------------------------------------------------------------

void cModelEditorWindowPhysicsTest::SetUpRender()
{
	AddViewportCallback(&mRenderCallback);

	cScene* pScene = mpEngine->GetScene();
	cPhysics* pPhysics = mpEngine->GetPhysics();
	
	const int lLightNum			= 4;
	const float fLightRange		= 7.5f;
	const float fLightRadius	= fLightRange * (2.0f/3.0f);
	const float fLightHeight	= fLightRange / 4;
	const cVector3f vCenter		= cVector3f(0, 0, 0);
	cColor lightCol				= cColor(1.0f, 1.0f);

	mvMainLights.clear();
	mvBackLights.clear();

	///////////////////
	// Main lights (front half)
	for (int i = 0; i < lLightNum; ++i)
	{
		float fT = ((float)i + 0.5f) / (float)lLightNum;
		float fAngle = cMath::ToRad(-90.0f + (180.0f * fT));

		cVector3f vPos;
		vPos.x = vCenter.x + sin(fAngle) * fLightRadius;
		vPos.y = fLightHeight + ((fLightRange*0.1f)*i);
		vPos.z = vCenter.z + cos(fAngle) * fLightRadius;

		iLight* pLight = mpTestWorld->CreateLightPoint("", "", false);
		pLight->SetPosition(vPos);
		pLight->SetRadius(fLightRange);
		
		cColor col = lightCol;
		col.g -= i * 0.02f;
		col.b -= i * 0.01f;
		pLight->SetDiffuseColor(col);
		pLight->SetVisible(true);

		mvMainLights.push_back(pLight);
	}

	///////////////////
	// Back lights (back half)
	for (int i = 0; i < lLightNum; ++i)
	{
		float fT = ((float)i + 0.5f) / (float)lLightNum;
		float fAngle = cMath::ToRad(90.0f + (180.0f * fT));

		cVector3f vPos;
		vPos.x = vCenter.x + sin(fAngle) * fLightRadius;
		vPos.y = fLightHeight + ((fLightRange * 0.1f) * i);
		vPos.z = vCenter.z + cos(fAngle) * fLightRadius;

		iLight* pLight = mpTestWorld->CreateLightPoint("", "", false);
		pLight->SetPosition(vPos);
		pLight->SetRadius(fLightRange);

		cColor col = lightCol;
		col.g -= i * 0.02f;
		col.r -= i * 0.01f;
		pLight->SetDiffuseColor(col);
		pLight->SetVisible(true);

		mvBackLights.push_back(pLight);
	}

	mCamera.SetCameraType(eEditorCameraType_Orbit);
	mCamera.SetCameraPosition(cVector3f(0,2,3));
	mCamera.SetTargetPosition(cVector3f(0));
	mCamera.SetZoom(-1, true);
	mCamera.UpdateCamera(0);
	mCamera.LockToGrid(false);

	mpTestPhysicsWorld = pPhysics->CreateWorld(true);
	mpTestPhysicsWorld->SetAccuracyLevel(ePhysicsAccuracy_Medium);
	mpTestPhysicsWorld->SetWorldSize(-30,30);
	mpTestPhysicsWorld->SetMaxTimeStep(1.0f / 60.0f);

	mpTestWorld->SetPhysicsWorld(mpTestPhysicsWorld);

	/////////////////
	//Floor and water
	cMeshManager* pMgr = mpEngine->GetResources()->GetMeshManager();
	cMesh* pMesh = pMgr->CreateMesh("editor_rect.dae");
	mpFloor = mpTestWorld->CreateMeshEntity("Floor",pMesh,true);
	mpFloor->GetMesh()->GetSubMesh(0)->GetMaterial()->GetTexture(eMaterialTexture_Diffuse)->SetFilter(eTextureFilter_Nearest);
	mpFloor->SetMatrix(cMath::MatrixScale(6));
	mpFloor->SetVisible(true);

	pMesh = pMgr->CreateMesh("editor_water_plane.dae");
	mpWater = mpTestWorld->CreateMeshEntity("Water",pMesh,true);
	mpWater->SetMatrix(cMath::MatrixScale(6));
	mpWater->SetVisible(false);

	mpTestWorld->Compile(false);
}

//------------------------------------------------------------------------------------

void cModelEditorWindowPhysicsTest::SetUpModel()
{
	mpInpAnimations->SetValue(0);

	cModelEditorWorld* pModel = (cModelEditorWorld*) mpEditor->GetEditorWorld();
	if(pModel->GetEntities().size()==0 || pModel->GetMesh()==NULL) return;

	tWString sFullPath = cString::To16Char(pModel->GetMeshFilename());
	cEngine* pEngine = mpEditor->GetEngine();
	cResources* pRes = pEngine->GetResources();
	iXmlDocument* pDoc = pRes->GetLowLevel()->CreateXmlDocument();
	pModel->Save(pDoc);

	cEditorEntityLoader* pLoader = mpEditor->GetEngineEntityLoader();
	
	mpTestEntity = (cMeshEntity*)pLoader->LoadEntityFromElement(0,
																"TestEntity",
																pDoc, 
																mpTestWorld,
																"",sFullPath, 
																true, true, true, true, true);
	mvJoints = pLoader->GetJoints();

	if (mpTestEntity == NULL)
	{
		pRes->DestroyXmlDocument(pDoc);
		return;
	}

	mpTestEntity->SetSourceFile("");
	mpTestEntity->SetVisible(true);

	// Populate animations list
	cMesh* pMesh = mpTestEntity->GetMesh();
	tString sExt = pMesh ? cString::ToLowerCase(cString::GetFileExt(cString::To8Char(pMesh->GetFullPath()))) : "";
	bool bIsGLTF = (sExt == "gltf" || sExt == "glb");
	
	for (int i = 0; i < mpTestEntity->GetAnimationStateNum(); ++i)
	{
		cAnimationState* pAnimState = mpTestEntity->GetAnimationState(i);
		tString sName = pAnimState->GetName();

		if (bIsGLTF)
		{
			cAnimation* pClip = pAnimState->GetAnimation();
			
			if (pClip && sName == pClip->GetName() && pClip->GetAnimationName()!="")
			{
				sName = pClip->GetAnimationName();
			}
		}

		mpInpAnimations->AddValue(cString::GetFileNameW(cString::To16Char(sName)));

		pAnimState->SetSpeed(pAnimState->GetBaseSpeed());
		pAnimState->SetActive(false);
		pAnimState->SetLoop(true);
	}

	mpFloor->SetPosition(cVector3f(0,mpTestEntity->GetBoundingVolume()->GetMin().y -0.2f,0));

	cMatrixf mtxOffset = cMath::MatrixTranslate(cVector3f(0,-0.05f,0));
	iCollideShape *pShape = mpTestPhysicsWorld->CreateBoxShape(cVector3f(12,0.1f, 12),&mtxOffset);
	mpFloorBody = mpTestPhysicsWorld->CreateBody("Floor", pShape);
	mpFloorBody->Enable();
	mpFloorBody->SetActive(true);
	mpFloorBody->SetPosition(mpFloor->GetWorldPosition());

	cPhysicsBodyIterator bodyIt = mpTestPhysicsWorld->GetBodyIterator();
	while(bodyIt.HasNext())
	{
		iPhysicsBody *pBody = bodyIt.Next();
		pBody->Enable();
		pBody->SetActive(true);
	}

	pRes->DestroyXmlDocument(pDoc);

	UpdateBuoyancy();
}

//------------------------------------------------------------------------------------

void cModelEditorWindowPhysicsTest::UpdateBuoyancy()
{
	cPhysicsBodyIterator bodyIt = mpTestPhysicsWorld->GetBodyIterator();
	while(bodyIt.HasNext())
	{
		iPhysicsBody *pBody = bodyIt.Next();
		if(pBody==mpFloorBody)
			continue;

		pBody->SetBuoyancyActive(mbBuoyancyActive);
		pBody->SetBuoyancyDensity(mfBuoyancyDensity);
		pBody->SetBuoyancyAngularViscosity(mfBuoyancyAngularViscosity);
		pBody->SetBuoyancyLinearViscosity(mfBuoyancyLinearViscosity);
		pBody->SetBuoyancySurface(mBuoyancySurface);
	}

	mpWater->SetPosition(cVector3f(0,-mBuoyancySurface.d,0));
	mpWater->SetVisible(mbBuoyancyActive);

	mpInpBuoyancyDensity->SetEnabled(mbBuoyancyActive);
	mpInpBuoyancySurfaceHeight->SetEnabled(mbBuoyancyActive);
	mpInpBuoyancyAngularViscosity->SetEnabled(mbBuoyancyActive);
	mpInpBuoyancyLinearViscosity->SetEnabled(mbBuoyancyActive);
}

//------------------------------------------------------------------------------------

void cModelEditorWindowPhysicsTest::OnSetActive(bool abX)
{
	cScene* pScene = mpEditor->GetEngine()->GetScene();
	if(abX)
	{
		SetUpRender();
		SetUpModel();

 		pScene->SetCurrentListener(mpEngineViewport);
		mpInpAnimations->SetValue(((cModelEditor*)mpEditor)->GetLastSelectedAnimation());

		mpInpAnimations->SetEnabled(mpTestEntity && (mpTestEntity->GetAnimationStateNum()>0));
		mpInpShowSkeleton->SetEnabled(mpTestEntity && mpTestEntity->GetMesh()->GetSkeleton());
		mpInpBuoyancyDensity->SetEnabled(mbBuoyancyActive);
		mpInpBuoyancySurfaceHeight->SetEnabled(mbBuoyancyActive);
		mpInpBuoyancyAngularViscosity->SetEnabled(mbBuoyancyActive);
		mpInpBuoyancyLinearViscosity->SetEnabled(mbBuoyancyActive);
	}
	else
	{
		pScene->SetCurrentListener(mpEditor->GetEngineViewport());
		((cModelEditor*)mpEditor)->SetLastSelectedAnimation(mpInpAnimations->GetValue());
	}

	SetViewportActive(abX);

	mpEditor->SetFlags(eEditorFlag_ViewportsDisabled, abX);
}

//------------------------------------------------------------------------------------

void cModelEditorWindowPhysicsTest::OnInitLayout()
{
	mpBGFrame->SetPosition(mpEditor->GetLayoutVec3f(eLayoutVec3_ViewportAreaPos));
	mpBGFrame->SetSize(mpEditor->GetLayoutVec2f(eLayoutVec2_ViewportAreaSize));
	mpBGFrame->SetClipActive(false);
	mpBGFrame->SetDrawFrame(true);

	const float fPadding = mpEditor->GetUserInterfacePadding();
	const float fScale = mpEditor->GetUserInterfaceScale();
	const float fInputWidth = 150.0f * fScale;

	cVector3f vPos = cVector3f(fPadding,fPadding,0.1f);

	mpInpShowDebug = CreateInputBool(vPos, _W("Render Physics"), "", mpBGFrame);
	vPos.y += mpInpShowDebug->GetSize().y + fPadding;
	
	mpInpShowSkeleton = CreateInputBool(vPos, _W("Render Skeleton"), "", mpBGFrame);
	vPos.y = fPadding;
	vPos.x += mpInpShowSkeleton->GetSize().x + fPadding;

	mpInpAnimations = CreateInputEnum(vPos,_W("Animation"),"", tWStringList(), mpBGFrame, fInputWidth);
	mpInpAnimations->SetLayoutStyle(eEditorInputLayoutStyle_RowLabelOnLeft);
	mpInpAnimations->UpdateLayout();
	mpInpAnimations->AddValue(_W("None"));
	vPos.x += mpInpAnimations->GetSize().x + fPadding;

	mpInpMainLight = CreateInputBool(vPos, _W("Main Light"), "", mpBGFrame);
	mpInpMainLight->SetValue(true, false);
	vPos.y += mpInpMainLight->GetSize().y + fPadding;
	
	mpInpBackLight = CreateInputBool(vPos, _W("Back Light"), "", mpBGFrame);
	mpInpBackLight->SetValue(true, false);
	vPos.y = fPadding;
	vPos.x += mpInpBackLight->GetSize().x + fPadding * 2;

	{
		cVector2f vLiqGroupSize = cVector2f(-1, (mpInpShowDebug->GetSize().y * 2) + fPadding);
		cWidgetGroup* pLiquidGroup = mpSet->CreateWidgetGroup(vPos, vLiqGroupSize, _W("Buoyancy"), mpBGFrame);

		vPos.x = fPadding;
		vPos.y = (vLiqGroupSize.y / 2) - (mpInpShowDebug->GetSize().y * 0.5f);

		mpInpBuoyancyActive = CreateInputBool(vPos, _W("Liquid"), "", pLiquidGroup);
		mpInpBuoyancyActive->SetValue(mbBuoyancyActive, false);
		
		const float fInpH = cMath::Max(0.0f, (vLiqGroupSize.y - (mpInpAnimations->GetSize().y * 2)) * 0.5f);

		vPos.y = fInpH;
		vPos.x += mpInpBuoyancyActive->GetSize().x + fPadding;
		
		mpInpBuoyancyDensity = CreateInputNumber(vPos, _W("Density"), "", pLiquidGroup,fInputWidth,1);
		float fLabelW = mpInpBuoyancyDensity->GetLabelWidget()->GetSize().x;
		float fAddX = vPos.x + fLabelW + fPadding;
		mpInpBuoyancyDensity->SetLayoutStyle(eEditorInputLayoutStyle_RowLabelOnLeft);
		mpInpBuoyancyDensity->UpdateLayout();
		cEditorHelper::TabInputToPos(mpInpBuoyancyDensity, fAddX);
		mpInpBuoyancyDensity->SetValue(mfBuoyancyDensity, false);
		vPos.y += mpInpBuoyancyDensity->GetSize().y;

		mpInpBuoyancySurfaceHeight = CreateInputNumber(vPos, _W("Height"), "", pLiquidGroup, fInputWidth, 0.1f);
		mpInpBuoyancySurfaceHeight->SetLayoutStyle(eEditorInputLayoutStyle_RowLabelOnLeft);
		mpInpBuoyancySurfaceHeight->UpdateLayout();
		cEditorHelper::TabInputToPos(mpInpBuoyancySurfaceHeight, fAddX);
		mpInpBuoyancySurfaceHeight->SetValue(-mBuoyancySurface.d, false);
		vPos.y = fInpH;
		vPos.x = fAddX + mpInpBuoyancySurfaceHeight->GetSize().x;

		fAddX = vPos.x + (80.0f * fScale);

		mpInpBuoyancyAngularViscosity = CreateInputNumber(vPos, _W("Angular Viscosity"), "", pLiquidGroup, fInputWidth, 0.1f);
		mpInpBuoyancyAngularViscosity->SetLayoutStyle(eEditorInputLayoutStyle_RowLabelOnLeft);
		mpInpBuoyancyAngularViscosity->UpdateLayout();
		
		fLabelW = mpInpBuoyancyAngularViscosity->GetLabelWidget()->GetSize().x;
		fAddX = vPos.x + fLabelW + fPadding;

		cEditorHelper::TabInputToPos(mpInpBuoyancyAngularViscosity, fAddX);
		mpInpBuoyancyAngularViscosity->SetValue(mfBuoyancyAngularViscosity, false);
		vPos.y += mpInpBuoyancyAngularViscosity->GetSize().y;

		mpInpBuoyancyLinearViscosity = CreateInputNumber(vPos, _W("Linear Viscosity"), "", pLiquidGroup, fInputWidth, 0.1f);
		mpInpBuoyancyLinearViscosity->SetLayoutStyle(eEditorInputLayoutStyle_RowLabelOnLeft);
		mpInpBuoyancyLinearViscosity->UpdateLayout();
		cEditorHelper::TabInputToPos(mpInpBuoyancyLinearViscosity, fAddX);
		mpInpBuoyancyLinearViscosity->SetValue(mfBuoyancyLinearViscosity, false);

		vLiqGroupSize.x =
			mpInpBuoyancyLinearViscosity->GetPosition().x +
			fInputWidth +
			mpInpBuoyancyLinearViscosity->GetLabelWidget()->GetSize().x+
			fPadding + (20.0f * fScale);

		pLiquidGroup->SetSize(vLiqGroupSize);
	}

	SetEngineViewportPositionAndSize(0,mpFB->GetSize());
	CreateGuiViewport(mpBGFrame);
	SetGuiViewportPos(cVector3f(0, mpInpShowSkeleton->GetPosition().y + mpInpShowSkeleton->GetSize().y + fPadding,0.1f));
	SetGuiViewportSize(cVector2f(mpBGFrame->GetSize() - cVector2f(0, mpInpShowSkeleton->GetPosition().y + mpInpShowSkeleton->GetSize().y + fPadding)));
	UpdateViewport();
	SetViewportActive(true);
	mCamera.LockToGrid(false);

}

//------------------------------------------------------------------------------------


//------------------------------------------------------------------------------------

bool cModelEditorWindowPhysicsTest::OnViewportUpdate(const cGuiMessageData& aData)
{
	cInput* pInput = mpEditor->GetEngine()->GetInput();
	mbViewMode = pInput->GetKeyboard()->KeyIsDown(eKey_LeftAlt);
#if defined(__linux__)
	mbViewMode = mbViewMode || pInput->GetKeyboard()->KeyIsDown(eKey_LeftSuper) || pInput->GetKeyboard()->KeyIsDown(eKey_Z);
#endif

	if(mbViewMode && mpSet->GetAttentionWidget()!=mpImgViewport)
	{
		mpPrevAttention = mpSet->GetAttentionWidget();
		mpSet->SetAttentionWidget(mpImgViewport);

		pInput->GetLowLevel()->LockInput(true);
		pInput->GetLowLevel()->RelativeMouse(true);
	}
	else if(mbViewMode==false && mpSet->GetAttentionWidget()==mpImgViewport)
	{
		mpSet->SetAttentionWidget(mpPrevAttention);
		mpPrevAttention = NULL;

		pInput->GetLowLevel()->LockInput(false);
		pInput->GetLowLevel()->RelativeMouse(false);

		mCamera.SetTumbleActive(false);
		mCamera.SetTrackActive(false);
		mCamera.SetZoomActive(false);
	}

	if(mBodyPicker.mpPickedBody)
	{
		//Get pos of start.
		mBodyPicker.mvPos = cMath::MatrixMul(mBodyPicker.mpPickedBody->GetLocalMatrix(), 
			mBodyPicker.mvLocalPos);

		//Get Drag pos
		const cVector3f& vStart = GetUnprojectedStart();
		const cVector3f& vDir = GetUnprojectedDir();
		cVector3f vDragPos =  vStart + vDir*mBodyPicker.mfDist;
		mRenderCallback.mvDragPos = vStart + vDir*mBodyPicker.mfDist;

		//Spring testing:
		cVector3f vForce = (vDragPos - mBodyPicker.mvPos)*20 - 
			(mBodyPicker.mpPickedBody->GetLinearVelocity()*0.4f);


		mBodyPicker.mpPickedBody->AddForceAtPosition(vForce *  mBodyPicker.mpPickedBody->GetMass(),
			mBodyPicker.mvPos);
	}

	/*
	cPhysicsBodyIterator itBodies = mpTestPhysicsWorld->GetBodyIterator();
	while(itBodies.HasNext())
	{
		iPhysicsBody* pBody = itBodies.Next();

		Log("Body %s matrix %s\n", pBody->GetName().c_str(), pBody->GetWorldMatrix().ToFileString().c_str());
	}
	*/

	return true;
}

//------------------------------------------------------------------------------------

bool cModelEditorWindowPhysicsTest::OnViewportMouseDown(const cGuiMessageData& aData)
{
	cInput* pInput = mpEditor->GetEngine()->GetInput();

	//////////////////////////////////////////
	// Body picking
	if(aData.mlVal & eGuiMouseButton_Left)
	{
		if(mBodyPicker.mpPickedBody==NULL)
		{
			const cVector3f& vStart = GetUnprojectedStart();
			const cVector3f& vDir = GetUnprojectedDir();
			
			cVector3f vEnd = vStart + vDir*100.0f;

			mBodyPicker.Clear();

			mpTestPhysicsWorld->CastRay(&mBodyPicker,vStart,vEnd,true,false,true);

			if(mBodyPicker.mpPickedBody)
			{
				mBodyPicker.mpPickedBody->SetAutoDisable(false);

				mRenderCallback.mvDragPos = mBodyPicker.mvPos;

				cMatrixf mtxInvWorld = cMath::MatrixInverse(mBodyPicker.mpPickedBody->GetLocalMatrix());
				mBodyPicker.mvLocalPos = cMath::MatrixMul(mtxInvWorld, mBodyPicker.mvPos);
			}
		}
	}
	if((aData.mlVal&eGuiMouseButton_WheelUp) || (aData.mlVal&eGuiMouseButton_WheelDown))
	{
		cVector2f vZoom = 0;
		if(aData.mlVal & eGuiMouseButton_WheelUp)
			vZoom=-1;
		if(aData.mlVal & eGuiMouseButton_WheelDown)
			vZoom=1;

		if(vZoom!=0)
		{
			mCamera.Zoom(vZoom,true);
			mCamera.UpdateCamera(0);
		}
	}

	if(mbViewMode)
	{
		if(aData.mlVal&eGuiMouseButton_Left)
			mCamera.SetTumbleActive(true);
		if(aData.mlVal&eGuiMouseButton_Middle)
			mCamera.SetTrackActive(true);
		if(aData.mlVal&eGuiMouseButton_Right)
			mCamera.SetZoomActive(true);
	}
	
	return true;
}

//------------------------------------------------------------------------------------

bool cModelEditorWindowPhysicsTest::OnViewportMouseUp(const cGuiMessageData& aData)
{
	cInput* pInput = mpEditor->GetEngine()->GetInput();

	if(aData.mlVal & eGuiMouseButton_Left)
	{
		if(mBodyPicker.mpPickedBody) mBodyPicker.mpPickedBody->SetAutoDisable(true);
		mBodyPicker.Clear();
	}

	pInput->GetLowLevel()->LockInput(false);
	pInput->GetLowLevel()->RelativeMouse(false);

	if(mbViewMode)
	{
		if(aData.mlVal&eGuiMouseButton_Left)
			mCamera.SetTumbleActive(false);
		if(aData.mlVal&eGuiMouseButton_Middle)
			mCamera.SetTrackActive(false);
		if(aData.mlVal&eGuiMouseButton_Right)
			mCamera.SetZoomActive(false);
	}
	
	return true;
}

//------------------------------------------------------------------------------------

bool cModelEditorWindowPhysicsTest::OnViewportKeyPress(const cGuiMessageData& aData)
{

	return true;
}

//------------------------------------------------------------------------------------

bool cModelEditorWindowPhysicsTest::OnViewportKeyRelease(const cGuiMessageData& aData)
{
	return true;
}

//------------------------------------------------------------------------------------
