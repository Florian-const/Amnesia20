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

#include "BoxCreator.h"
#include "EditorBaseClasses.h"
#include "EditorEditMode.h"
#include "EditorWindowViewport.h"

//-----------------------------------------------------------

cBoxCreator::cBoxCreator(iEditorEditMode* apEditMode) : iShapeCreator(apEditMode)
{
	mvDefaultSize = 1;
}

//-----------------------------------------------------------

void cBoxCreator::OnViewportMouseDown(int alButtons)
{
	if (alButtons & eGuiMouseButton_Left) {
		StoreMousePosition(mvTempPoint);
		return;
	}
	
	/* too messy to justify keeping
	if (alButtons & eGuiMouseButton_Right) {
		if (!mvPoints.empty()) mvPoints.pop_back();
		return;
	}*/
}

//-----------------------------------------------------------

void cBoxCreator::OnViewportMouseUp(int alButtons)
{
	if(alButtons==eGuiMouseButton_Left && mvPoints.size()<3)
		StoreMousePosition(mvTempPoint);
}

//-----------------------------------------------------------

void cBoxCreator::Draw(cEditorWindowViewport* apViewport, cRendererCallbackFunctions* apFunctions)
{
	bool bDraw = !(mvPoints.empty() || !mbDragging);
	mpEditMode->SetDrawEditModeRings(!bDraw);

	if (!bDraw) return;

	iLowLevelGraphics *pGfx = apFunctions->GetLowLevelGfx();

	apFunctions->SetProgram(NULL);
	apFunctions->SetTextureRange(NULL, 0);
	apFunctions->SetMatrix(NULL);

	float fColG  = 0.4f;
	float fColLE = 1.0f;

	////////////////////////
	//Draw box
	apFunctions->SetDepthTest(false);
	apFunctions->SetDepthWrite(false);
	pGfx->DrawBoxMinMax(mvPoints[0], mvTempPoint, cColor(fColG, fColG, fColG));
	apFunctions->SetDepthTest(true);
	apFunctions->SetDepthTestFunc(eDepthTestFunc_LessOrEqual);
	apFunctions->SetDepthWrite(false);
	pGfx->DrawBoxMinMax(mvPoints[0], mvTempPoint, cColor(fColLE, fColLE, fColLE), 2.0f);

	////////////////////////
	//Draw Start
	const cVector3f vFwd = apFunctions->GetFrustum()->GetForward();

	float fCol = bDraw ? 1.0f : 0.9f;
	float fRadMul = bDraw ? 2.0f : 1.0f;
	float fBaseRad = 0.075f;

	cColor col(fCol, fCol, fCol, 1.0f);
	cColor colOcc(col.r * 0.7f, col.g * 0.6f, col.b * 0.6f, col.a);

	apFunctions->SetDepthTest(false);
	apFunctions->GetLowLevelGfx()->DrawCircleBillboard(mvPoints[0], fBaseRad * fRadMul, vFwd, colOcc);
	apFunctions->SetDepthTest(true);
	apFunctions->GetLowLevelGfx()->DrawCircleBillboard(mvPoints[0], fBaseRad * fRadMul, vFwd, col, 32, 2);

	////////////////////////
	//Draw End
	apFunctions->SetDepthTest(false);
	apFunctions->GetLowLevelGfx()->DrawCircleBillboard(mvTempPoint, fBaseRad * fRadMul, vFwd, colOcc);
	apFunctions->SetDepthTest(true);
	apFunctions->GetLowLevelGfx()->DrawCircleBillboard(mvTempPoint, fBaseRad * fRadMul, vFwd, col, 32, 2);

}

//-----------------------------------------------------------

void cBoxCreator::OnEditorUpdate()
{
	cEditorWindowViewport* pViewport = mpEditMode->GetEditor()->GetFocusedViewport();
	cEditorGrid* pGrid = pViewport->GetGrid();
	bool bGridNormal = mvPoints.size() < 2;

	if(bGridNormal)
	{
		pViewport->GetMouseWorldPosition();
		mvTempPoint = pGrid->GetSnappedPosOnGrid(mpEditMode->GetEditor()->GetPosOnGridFromMousePos(false));
		mvDebugPos = mvTempPoint;
	}
	else
	{
		cVector3f vGridNormal = 0;
		vGridNormal.v[mPlaneNormal] = 1.0f;
		cVector3f vHeightPlaneNormal = cMath::Vector3Cross(vGridNormal, pViewport->GetCamera()->GetRight())*-1;
		vHeightPlaneNormal.Normalize();

		mBoxHeightPlane.FromNormalPoint(vHeightPlaneNormal, mvTempPoint);

		if(cMath::CheckPlaneLineIntersection(mBoxHeightPlane, pViewport->GetUnprojectedStart(), pViewport->GetUnprojectedEnd(), &mvTempPoint, NULL))
		{
			mvDebugPos = mvTempPoint;
			for(int i=0;i<3;++i)
				if(i!=mPlaneNormal) mvTempPoint.v[i] = mvPoints[1].v[i];
		}
		if(pGrid->GetSnapToGrid()) mvTempPoint = pGrid->GetSnappedPosInSpace(mvTempPoint);
	}
}

//-----------------------------------------------------------

bool cBoxCreator::IsDoneCreating()
{
	return mvPoints.size()==3 || 
		(mvPoints.size()==2 && ((mvPoints[0]-mvPoints[1]).Length()<kEpsilonf || mbDragging==false));
}

//-----------------------------------------------------------

void cBoxCreator::Reset()
{
	mvPoints.clear();
}

//-----------------------------------------------------------

cVector3f cBoxCreator::GetBoxCenter()
{
	if(mvPoints.size()==2)
	{
		if(mbDragging) return mvPoints[0];
		else return mvPoints[1];
	}
	else 
		return (mvPoints[0]+mvPoints[2])*0.5f;
}

//-----------------------------------------------------------

cVector3f cBoxCreator::GetBoxSize()
{
	if(mbDragging==false || mvPoints.size()==2)
		return mvDefaultSize;

	cVector3f vSize = mvPoints[2]-mvPoints[0];
	if(vSize.Length()<kEpsilonf)
		return mvDefaultSize;

	for(int i=0;i<3;++i)
		vSize.v[i] = cMath::Abs(vSize.v[i]);

    return vSize;
}

//-----------------------------------------------------------

void cBoxCreator::OnStoreMousePosition(const cVector3f& avX)
{
	if(mvPoints.size()==2)
	{
		cEditorWindowViewport* pViewport = mpEditMode->GetEditor()->GetFocusedViewport();
		mPlaneNormal = pViewport->GetGrid()->GetPlaneNormal();
	}
}

//-----------------------------------------------------------
