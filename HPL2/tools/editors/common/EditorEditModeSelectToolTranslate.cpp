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

#include "EditorEditModeSelectToolTranslate.h"

#include "EditorWindowViewport.h"
#include "EditorEditModeSelect.h"

#include "EditorGrid.h"

//#include "EditorActionSelectionTranslate.h"
#include "EditorActionSelection.h"
#include "EditorSelection.h"

//----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////
// TOOL TRANSLATE
//////////////////////////////////////////////////////////////////

//----------------------------------------------------------------

cEditorEditModeSelectToolTranslate::cEditorEditModeSelectToolTranslate(cEditorEditModeSelect* apParent, cEditorSelection* apSelection) : cEditorEditModeSelectTool(eSelectToolMode_Translate,apParent, apSelection)
{
	/*for (int i = 0; i<4; ++i)
		mvArrowQuads[i].resize(4);*/
}

//----------------------------------------------------------------

bool cEditorEditModeSelectToolTranslate::IsActive()
{
	return mpSelection->CanTranslate();
}

//----------------------------------------------------------------

bool cEditorEditModeSelectToolTranslate::CheckRayIntersectsAxis(eSelectToolAxis aeAxis, const cVector3f& avRayStart, const cVector3f& avRayEnd)
{
	cVector3f vMin = mvAxisMin[aeAxis];
	cVector3f vMax = mvAxisMax[aeAxis];

	return cMath::CheckAABBLineIntersection(vMin,vMax,avRayStart,avRayEnd, NULL, NULL);
}

//----------------------------------------------------------------

void cEditorEditModeSelectToolTranslate::CheckMouseOverAxis()
{
	cVector3f vAxisIntersect[3];
	cVector3f vHeadIntersect[3];
	cVector3f vPlaneIntersect[3];

	bool bRayIntersectedAxis[3];
	bool bRayIntersectedPlane[3];

	float fMinDist = 999999999.0f;

	for(int i=eSelectToolAxis_X;i<eSelectToolAxis_LastEnum;++i)
	{
		vAxisIntersect[i] = 99999999999.0f;
		vHeadIntersect[i] = 99999999999.0f;
		vPlaneIntersect[i] = 99999999999.0f;

		bRayIntersectedAxis[i] = cMath::CheckAABBLineIntersection(mvAxisMin[i],
															  mvAxisMax[i], 
															  mvTransformedRayStart,
															  mvTransformedRayEnd,
															  &vAxisIntersect[i],
															  NULL) ||
							 cMath::CheckAABBLineIntersection(mvHeadMin[i],
															  mvHeadMax[i], 
															  mvTransformedRayStart,
															  mvTransformedRayEnd,
															  &vHeadIntersect[i],
															  NULL);
		
		bRayIntersectedPlane[i] = cMath::CheckAABBLineIntersection(mvAxesPlaneBoxMin, 
																   mvAxesPlaneBoxMax[i],
																   mvTransformedRayStart,
																   mvTransformedRayEnd,
																   &vPlaneIntersect[i],
																   NULL);


		//////////////////////////////////////////////////////
		// Check closest intersection
		{
			float fDistToAxis;
			float fDistToHead;
			fDistToAxis = cMath::Vector3DistSqr(mvTransformedRayStart, vAxisIntersect[i]);
			fDistToHead = cMath::Vector3DistSqr(mvTransformedRayStart, vHeadIntersect[i]);
			if(fDistToAxis < fMinDist)
			{
				fMinDist = fDistToAxis;
			}
			else if(fDistToHead < fMinDist)
			{
				fMinDist = fDistToHead;
			}
			else
				bRayIntersectedAxis[i] = false;
		
			float fDistToPlane = cMath::Vector3DistSqr(mvTransformedRayStart, vPlaneIntersect[i]);
			if(fDistToPlane < fMinDist)
			{
				fMinDist = fDistToPlane;
			}
			else
				bRayIntersectedPlane[i] = false;
		}
	}

	mvAxisMouseOver[eSelectToolAxis_X] = bRayIntersectedAxis[eSelectToolAxis_X] || bRayIntersectedPlane[0] || bRayIntersectedPlane[2];
	mvAxisMouseOver[eSelectToolAxis_Y] = bRayIntersectedAxis[eSelectToolAxis_Y] || bRayIntersectedPlane[0] || bRayIntersectedPlane[1];
	mvAxisMouseOver[eSelectToolAxis_Z] = bRayIntersectedAxis[eSelectToolAxis_Z] || bRayIntersectedPlane[1] || bRayIntersectedPlane[2];	
}

//----------------------------------------------------------------

cMatrixf& cEditorEditModeSelectToolTranslate::GetTransformMatrix()
{
	//if(mpSelection->mbTransformed)
	//{
	mmtxTransformMatrix = cMath::MatrixTranslate(mpSelection->GetCenterTranslation()*-1);
	//	mpSelection->mbTransformed = false;
	//}
	
	return mmtxTransformMatrix;
}

//----------------------------------------------------------------

//----------------------------------------------------------------

void cEditorEditModeSelectToolTranslate::UpdateTransformation()
{
	iEditorBase* pEditor = mpEditMode->GetEditor();

	if(pEditor->GetFlags(eEditorFlag_MouseMoved)==false)
		return;

	cEditorWindowViewport* pViewport = pEditor->GetFocusedViewport();

	bool bIntersect = cMath::CheckPlaneLineIntersection(mEditingPlane, mvRayStart, mvRayEnd, &mvEditVectorEnd,NULL);

	if(bIntersect)
	{
		cVector3f vDisplacement = mvEditVectorEnd - mvEditVectorStart;

		for(int i=eSelectToolAxis_X; i<eSelectToolAxis_LastEnum; ++i)
		{
			if(mvAxisSelected[i]==false) 
				vDisplacement.v[i] = 0;
		}

		mvEditVectorEnd = mvEditVectorStart + vDisplacement;
		
		mpSelection->SetRelativeTranslation(vDisplacement, cEditorGrid::GetSnapToGrid());

		mpEditMode->GetEditor()->SetLayoutNeedsUpdate(true);
	}
}

//----------------------------------------------------------------

void cEditorEditModeSelectToolTranslate::UpdateToolBoundingVolume()
{
	cEditorWindowViewport *pViewport = mpEditMode->GetEditor()->GetFocusedViewport();
	cCamera* pCam = pViewport->GetCamera();

	cVector3f vViewpos = cMath::MatrixMul(pCam->GetViewMatrix(), mpSelection->GetCenterTranslation());

	if(pViewport->GetCamera()->GetProjectionType()==eProjectionType_Orthographic)
	{
		mfUsedAxisLength = pViewport->GetCamera()->GetOrthoViewSize().x*0.2f;
	}
	else
	{
		mfUsedAxisLength =  cMath::Abs(vViewpos.z)/mfAxisBaseLength;
	}

	float fAxisHalfWidth = mfUsedAxisLength*0.04f;
	float fAxisWidth = fAxisHalfWidth*2;
	float fAxisLength = mfUsedAxisLength*0.8f;

	float fHeadHalfWidth = mfUsedAxisLength*0.07f;
	float fHeadWidth = fHeadHalfWidth*2;
	float fHeadLength = mfUsedAxisLength*0.2f;

	mvAxisMin[eSelectToolAxis_X] = cVector3f(0,-fAxisHalfWidth,-fAxisHalfWidth);
	mvAxisMin[eSelectToolAxis_Y] = cVector3f(-fAxisHalfWidth,0, -fAxisHalfWidth);
	mvAxisMin[eSelectToolAxis_Z] = cVector3f(-fAxisHalfWidth,-fAxisHalfWidth,0);
	
	mvAxisMax[eSelectToolAxis_X] = mvAxisMin[eSelectToolAxis_X] + cVector3f(fAxisLength,fAxisWidth,fAxisWidth);
	mvAxisMax[eSelectToolAxis_Y] = mvAxisMin[eSelectToolAxis_Y] + cVector3f(fAxisWidth,fAxisLength,fAxisWidth);
	mvAxisMax[eSelectToolAxis_Z] = mvAxisMin[eSelectToolAxis_Z] + cVector3f(fAxisWidth,fAxisWidth,fAxisLength);

	mvHeadMin[eSelectToolAxis_X] = cVector3f(fAxisLength, -fHeadHalfWidth, -fHeadHalfWidth);
	mvHeadMin[eSelectToolAxis_Y] = cVector3f(-fHeadHalfWidth, fAxisLength, -fHeadHalfWidth);
	mvHeadMin[eSelectToolAxis_Z] = cVector3f(-fHeadHalfWidth, -fHeadHalfWidth, fAxisLength);

	mvHeadMax[eSelectToolAxis_X] = mvHeadMin[eSelectToolAxis_X] + cVector3f(fHeadLength,fHeadWidth,fHeadWidth);
	mvHeadMax[eSelectToolAxis_Y] = mvHeadMin[eSelectToolAxis_Y] + cVector3f(fHeadWidth,fHeadLength,fHeadWidth);
	mvHeadMax[eSelectToolAxis_Z] = mvHeadMin[eSelectToolAxis_Z] + cVector3f(fHeadWidth,fHeadWidth,fHeadLength);
	

	mvAxesPlaneBoxMin = 0;
	mvAxesPlaneBoxMax[0] = cVector3f(mfUsedAxisLength,mfUsedAxisLength,0) * 0.2f;
	mvAxesPlaneBoxMax[1] = cVector3f(0,mfUsedAxisLength, mfUsedAxisLength) * 0.2f;
	mvAxesPlaneBoxMax[2] = cVector3f(mfUsedAxisLength,0,mfUsedAxisLength) * 0.2f;
}

//----------------------------------------------------------------
//////////////////////////////////
//Helper for drawing arrows
inline void DrawArrowHead(cRendererCallbackFunctions* apFunctions, float afHeadLen, float afHalfSize, float afBevelFrac, const cColor& aColor)
{
	const float fTipLen = afHeadLen * 0.01f;
	const float x0 = -afHeadLen;
	const float xt = -fTipLen;
	const cVector3f vApex(0, 0, 0);

	auto Q = [&](const cVector3f& a, const cVector3f& b, const cVector3f& c, const cVector3f& d)
	{
		tVertexVec q(4);
		q[0].pos = a; q[1].pos = b; q[2].pos = c; q[3].pos = d;
		apFunctions->GetLowLevelGfx()->DrawQuad(q, aColor);
	};

	// 0 → 1
	auto fSizeAt = [&](float x) 
	{
		float t = (x - x0) / (0.0f - x0);
		return afHalfSize * (1.0f - t);
	};

	// build octagon
	auto ring = [&](float x, cVector3f out[8]) 
	{
		const float s = fSizeAt(x);
		const float c = afBevelFrac * s;

		out[0] = { x, +s,      +s - c };
		out[1] = { x, +s - c,  +s };
		out[2] = { x, -s + c,  +s };
		out[3] = { x, -s,      +s - c };
		out[4] = { x, -s,      -s + c };
		out[5] = { x, -s + c,  -s };
		out[6] = { x, +s - c,  -s };
		out[7] = { x, +s,      -s + c };
	};

	// connect at x0 to xt
	cVector3f r0[8], rt[8];
	ring(x0, r0);
	ring(xt, rt);
	for (int i = 0; i < 8; ++i) 
	{
		int j = (i + 1) & 7;
		Q(r0[i], r0[j], rt[j], rt[i]);
	}

	// cap inner square at xt to vApex
	{
		const float s = fSizeAt(xt);
		const float c = afBevelFrac * s;

		cVector3f a = { xt, +s - c, +s - c };
		cVector3f b = { xt, -s + c, +s - c };
		cVector3f d = { xt, +s - c, -s + c };
		cVector3f e = { xt, -s + c, -s + c };

		Q(a, b, vApex, vApex); // +Z face
		Q(b, e, vApex, vApex); // -Y face
		Q(e, d, vApex, vApex); // -Z face
		Q(d, a, vApex, vApex); // +Y face
	}
}

void cEditorEditModeSelectToolTranslate::DrawAxes(cEditorWindowViewport* apViewport, cRendererCallbackFunctions *apFunctions, float afAxisLength)
{
	apFunctions->SetBlendMode(eMaterialBlendMode_Alpha);

	//////////////////////////////
	//Axes
	cVector3f vAxes[3];

	float fX = 0.2f*afAxisLength;
	float fYZ = 0.05f*afAxisLength;
	
	cMatrixf mtxTransform = cMath::MatrixTranslate(mpSelection->GetCenterTranslation());
	apFunctions->SetMatrix(&mtxTransform);

	///////////////////////
	//Color
	bool bAnySelected = false;
	for (int j = eSelectToolAxis_X; j < eSelectToolAxis_LastEnum; ++j)
		bAnySelected |= mvAxisSelected[j];

	cColor cC[3];
	for (int i = eSelectToolAxis_X; i < eSelectToolAxis_LastEnum; ++i)
	{
		cC[i] = mvAxisColor[i];
		vAxes[i] = 0;
		vAxes[i].v[i] = afAxisLength - fX;

		float fF = 0.0f;
		if (mvAxisMouseOver[i])	fF = mfColorMouseOverFactor;
		if (mvAxisSelected[i])	fF = mfColorMouseSelectedFactor;

		if (fF > 0.0f)
		{
			if (cC[i].r <= kEpsilonf) cC[i].r += fF;
			if (cC[i].g <= kEpsilonf) cC[i].g += fF;
			if (cC[i].b <= kEpsilonf) cC[i].b += fF;
		}

		if (bAnySelected && !mvAxisSelected[i] && !mvAxisMouseOver[i])
		{
			fF = mfColorActiveFadeFactor;
			if (cC[i].r > kEpsilonf) cC[i].r -= fF;
			if (cC[i].g > kEpsilonf) cC[i].g -= fF;
			if (cC[i].b > kEpsilonf) cC[i].b -= fF;
		}

		apFunctions->GetLowLevelGfx()->DrawLine(0, vAxes[i], cC[i], 3);
	}

	//////////////////////////////
	//Plane handles
	auto HandleAlpha = [&](const cColor& cA, const cColor& cB, bool aSel, bool bSel, bool aOver, bool bOver)
	{
		cColor cColOut = cA + cB;
		if (bAnySelected && !aSel && !bSel && !aOver && !bOver)
		{
			float fF = mfColorActiveFadeFactor;
			if (cColOut.r > kEpsilonf) cColOut.r -= fF;
			if (cColOut.g > kEpsilonf) cColOut.g -= fF;
			if (cColOut.b > kEpsilonf) cColOut.b -= fF;
		}
		return cColOut;
	};

	apFunctions->GetLowLevelGfx()->DrawBoxMinMax(0, (vAxes[0] + vAxes[1]) * .2f,
		HandleAlpha(cC[0], cC[1],mvAxisSelected[0], mvAxisSelected[1],mvAxisMouseOver[0], mvAxisMouseOver[1]),3);

	apFunctions->GetLowLevelGfx()->DrawBoxMinMax(0, (vAxes[0] + vAxes[2]) * .2f,
		HandleAlpha(cC[0], cC[2],mvAxisSelected[0], mvAxisSelected[2],mvAxisMouseOver[0], mvAxisMouseOver[2]),3);

	apFunctions->GetLowLevelGfx()->DrawBoxMinMax(0, (vAxes[1] + vAxes[2]) * .2f,
		HandleAlpha(cC[1], cC[2],mvAxisSelected[1], mvAxisSelected[2],mvAxisMouseOver[1], mvAxisMouseOver[2]),3);

	//////////////////////////////
	//Arrows
	cMatrixf mtxXAxisHeadTransform = cMath::MatrixMul(cMath::MatrixTranslate(cVector3f(afAxisLength,0,0)),mtxTransform);
	cMatrixf mtxYAxisHeadTransform = cMath::MatrixMul(cMath::MatrixTranslate(cVector3f(0,afAxisLength,0)),
													  cMath::MatrixMul(mtxTransform, cMath::MatrixRotate(cVector3f(0,0,kPi2f),eEulerRotationOrder_XYZ)));
	cMatrixf mtxZAxisHeadTransform = cMath::MatrixMul(cMath::MatrixTranslate(cVector3f(0,0,afAxisLength)),
													  cMath::MatrixMul(mtxTransform, cMath::MatrixRotate(cVector3f(0,-kPi2f,0),eEulerRotationOrder_XYZ)));
	
	float fBevel = 0.5f;

	apFunctions->SetCullActive(false);

	apFunctions->SetMatrix(&mtxXAxisHeadTransform);
	DrawArrowHead(apFunctions, fX, fYZ, fBevel, cC[0]);

	apFunctions->SetMatrix(&mtxYAxisHeadTransform);
	DrawArrowHead(apFunctions, fX, fYZ, fBevel, cC[1]);

	apFunctions->SetMatrix(&mtxZAxisHeadTransform);
	DrawArrowHead(apFunctions, fX, fYZ, fBevel, cC[2]);

	apFunctions->SetCullActive(true);

	apFunctions->SetBlendMode(eMaterialBlendMode_None);
}

//-----------------------------------------------------------------------------------

iEditorAction* cEditorEditModeSelectToolTranslate::CreateAction()
{
	bool bUseSnap = mpEditMode->GetEditor()->GetGrid()->GetSnapToGrid();
	cVector3f vDisplacement = mvEditVectorEnd - mvEditVectorStart;

	mvEditVectorStart = 0;
	mvEditVectorEnd = 0;

	if(vDisplacement==0)
		return NULL;

	return hplNew(cEditorActionSelectionTranslate,(mpEditMode, vDisplacement, bUseSnap) );
}

//-----------------------------------------------------------------------------------
