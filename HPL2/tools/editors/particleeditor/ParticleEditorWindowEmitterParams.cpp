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
#include "ParticleEditor.h"
#include "ParticleEditorWindowEmitterParams.h"
#include "ParticleEditorWindowEmitters.h"

#include "EntityWrapperParticleEmitter.h"

#include "../common/EditorInput.h"
#include "../common/EditorHelper.h"
#include "ParticleEditorWorld.h"



//-------------------------------------------------------------

//////////////////////////////////////////////////////////////
// CONSTRUCTORS
//////////////////////////////////////////////////////////////

//-------------------------------------------------------------

cParticleEditorWindowEmitterParams::cParticleEditorWindowEmitterParams(iEditorBase* apEditor) : iEditorWindow(apEditor, "Emitter Parameters window")
{
	mvScreenSize = apEditor->GetEngine()->GetGraphics()->GetLowLevel()->GetScreenSizeFloat();
	mpEmitter = NULL;
}

//-------------------------------------------------------------

cParticleEditorWindowEmitterParams::~cParticleEditorWindowEmitterParams()
{
}

//-------------------------------------------------------------

//////////////////////////////////////////////////////////////
// PUBLIC METHODS
//////////////////////////////////////////////////////////////

//-------------------------------------------------------------

void cParticleEditorWindowEmitterParams::SetCurrentEmitter(cEntityWrapperParticleEmitter* apEmitter)
{
	if(mpEmitter==apEmitter)
		return;

	mpEmitter = apEmitter;
}

//-------------------------------------------------------------

//-------------------------------------------------------------

//////////////////////////////////////////////////////////////
// PROTECTED METHODS
//////////////////////////////////////////////////////////////

//-------------------------------------------------------------

void cParticleEditorWindowEmitterParams::OnInitLayout()
{
	const float fPadding = mpEditor->GetUserInterfacePadding();
	const float fScale = mpEditor->GetUserInterfaceScale();
	const float fFontY = mpSkin->GetFont(eGuiSkinFont_Default)->mvSize.y;

	cParticleEditorWindowEmitters* pEmittersWindow = static_cast<cParticleEditor*>(mpEditor)->GetEmittersWindow();

	tWStringList lstLabelMinMax;
	lstLabelMinMax.push_back(_W("Min:"));
	lstLabelMinMax.push_back(_W("Max:"));

	const float fMinMaxLabelSizeX = mpSkin->GetFont(eGuiSkinFont_Default)->mpFont->GetLength(fFontY, _W("Max:"));

	tWStringList lstLabelXYZ;
	lstLabelXYZ.push_back(_W("X:"));
	lstLabelXYZ.push_back(_W("Y:"));
	lstLabelXYZ.push_back(_W("Z:"));
	
	const float fXYZLabelSizeX = mpSkin->GetFont(eGuiSkinFont_Default)->mpFont->GetLength(fFontY, _W("X:"));

	cVector3f vWinPos;
	vWinPos.x = 0;
	vWinPos.y = pEmittersWindow->GetPosition().y + pEmittersWindow->GetSize().y;
	vWinPos.z = 1;
		
	cVector2f vWinSize;
	vWinSize.x = mpEditor->GetLayoutVec3f(eLayoutVec3_ViewportAreaPos).x;
	vWinSize.y = mvScreenSize.y - vWinPos.y;

	SetSize(vWinSize);
	SetPosition(vWinPos);

	mpTFCategories = mpSet->CreateWidgetTabFrame(cVector3f(5,5,0.1f), GetSize()-cVector2f(10,4),_W(""), mpBGFrame);

	cWidgetTab* pTab = NULL;
	cWidgetGroup* pGroup = NULL;
	cVector3f vPos;
	iEditorInput * pInp= NULL;

	tWStringVec vTabsLabels
	{
		_W("General"),
		_W("Start"),
		_W("Movement"),
		_W("Rendering"),
		_W("Color"),
		_W("Life"),
		_W("Material"),
		_W("Rotation"),
		_W("Collision")
	};
	int lTabCount = 0;
	cVector2f vTabSize;
	vTabSize.x = (GetSize().x - (fPadding * 4)) / vTabsLabels.size();
	vTabSize.y = fFontY * 1.25f;

	float fInputWidth = 250.0f * fScale;

	//////////////////////////////////////////////////////
	// Tab General
	pTab = mpTFCategories->AddTab(vTabsLabels[lTabCount]);
	pTab->GetTabLabel()->SetSize(vTabSize);
	{
		pGroup = mpSet->CreateWidgetGroup(cVector3f(fPadding,fPadding,0.1f), cVector2f(fInputWidth + (fPadding * 2), -1), _W("General"), pTab);
		
		vPos = cVector3f(fPadding, fPadding, 0.1f);
		mpInpName = CreateInputString(vPos, _W("Emitter Name"), "InputName", pGroup, fInputWidth);
		mpInpName->GetInputWidget()->SetToolTip(_W("Internal name for the particle emitter."));
		vPos.y += mpInpName->GetSize().y + fPadding;

		mpInpMaxParticles = CreateInputNumber(vPos, _W("Max. Particles"), "InputMaxParticles", pGroup, fInputWidth, 5);
		mpInpMaxParticles->GetInputWidget()->SetToolTip(_W("Maximum number of particles that can exist at the same time."));
		vPos.y += mpInpMaxParticles->GetSize().y + fPadding;

		mpInpParticlesPerSec = CreateInputNumber(vPos, _W("Particles/Second"), "InputParticlesPerSec", pGroup, fInputWidth, 5);
		mpInpParticlesPerSec->GetInputWidget()->SetToolTip(_W("Number of particles spawned each second."));
		vPos.y += mpInpParticlesPerSec->GetSize().y + fPadding;

		mpInpStartTimeOffset = CreateInputNumber(vPos, _W("Start Time Offset"), "InputStartTimeOffset", pGroup, fInputWidth, 1);
		mpInpStartTimeOffset->GetInputWidget()->SetToolTip(_W("Time, in seconds, before the emitter starts spawning particles."));
		vPos.y += mpInpStartTimeOffset->GetSize().y + fPadding;

		mpInpRespawn = CreateInputBool(vPos, _W("Respawn Particles"), "InputRespawnDeadParticles", pGroup);
		mpInpRespawn->GetInputWidget()->SetToolTip(_W("Whether to respawn particles after they died."));
		vPos.y += mpInpRespawn->GetSize().y + fPadding;

		mpInpWarmUpTime = CreateInputNumber(vPos, _W("Warm-Up Time"), "InputWarmupTime", pGroup, fInputWidth, 1);
		mpInpWarmUpTime->GetInputWidget()->SetToolTip(_W("How much time to pre-simulate before spawning particles.\nMakes the emitter appear running for set amount of time instantly."));
		vPos.y += mpInpWarmUpTime->GetSize().y + fPadding;

		mpInpWarmUpStepsPerSec = CreateInputNumber(vPos, _W("Warm-Up Steps/Second"), "InputWarmupSteps", pGroup, fInputWidth, 30.0f);
		mpInpWarmUpStepsPerSec->GetInputWidget()->SetToolTip(_W("How much steps to pre-simulate per each Warm-Up second.\nThis is basically the accuracy of the simulation."));
		vPos.y += mpInpWarmUpStepsPerSec->GetSize().y + fPadding;

		cVector2f vGroupSize = pGroup->GetSize();
		vGroupSize.y = vPos.y;
		pGroup->SetSize(vGroupSize);

		/////////////////////////////////////////
		cWidgetGroup* pGeneralGroup = pGroup;

		vPos.x = pGroup->GetLocalPosition().x + pGroup->GetSize().x + fPadding;
		vPos.y = fPadding;
		pGroup = mpSet->CreateWidgetGroup(vPos, cVector2f(fInputWidth + (fPadding * 2), -1), _W("Pause"), pTab);

		vPos = cVector3f(fPadding, fPadding,0.1f);
		mpInpLength = CreateInputVec2(vPos, _W("Length"), "InputLength", pGroup, fInputWidth - fMinMaxLabelSizeX, lstLabelMinMax, eEditorInputLayoutStyle_ColumnLabelOnTop, 1);
		tWString sToolTip = _W(" number of seconds a single pause will last for.");
		mpInpLength->GetInputWidget(0)->SetToolTip(_W("Min.") + sToolTip);
		mpInpLength->GetInputWidget(1)->SetToolTip(_W("Max.") + sToolTip);
		vPos.y += mpInpLength->GetSize().y + fPadding;

		mpInpInterval = CreateInputVec2(vPos, _W("Interval"), "InputInterval", pGroup, fInputWidth - fMinMaxLabelSizeX, lstLabelMinMax, eEditorInputLayoutStyle_ColumnLabelOnTop, 1);
		sToolTip = _W(" number of seconds until another pause will start.");
		mpInpInterval->GetInputWidget(0)->SetToolTip(_W("Min.") + sToolTip);
		mpInpInterval->GetInputWidget(1)->SetToolTip(_W("Max.") + sToolTip);
		vPos.y += mpInpInterval->GetSize().y + fPadding;
		
		vGroupSize = pGroup->GetSize();
		vGroupSize.y = vPos.y;
		pGroup->SetSize(vGroupSize);

		/////////////////////////////////////////

		vPos.x = pGroup->GetLocalPosition().x;
		vPos.y = pGroup->GetLocalPosition().y + pGroup->GetSize().y + fPadding;
		pGroup = mpSet->CreateWidgetGroup(vPos, cVector2f(fInputWidth + (fPadding * 2), -1), _W("Offset"), pTab);
		
		vPos = cVector3f(fPadding, fPadding, 0.1f);
		mpInpOffsetPos = CreateInputVec3(vPos, _W("Position"), "InputPosition", pGroup, fInputWidth - fXYZLabelSizeX, lstLabelXYZ, eEditorInputLayoutStyle_ColumnLabelOnTop, 0.2f);
		for (int i = 0; i < 3; i++)
			mpInpOffsetPos->GetInputWidget(i)->SetToolTip(_W("Offset, in meters, applied to the emitter (relative to the center of the particle system)."));
		vPos.y += mpInpOffsetPos->GetSize().y + fPadding;

		mpInpOffsetAng = CreateInputVec3(vPos, _W("Rotation"), "InputAngles", pGroup, fInputWidth- fXYZLabelSizeX, lstLabelXYZ, eEditorInputLayoutStyle_ColumnLabelOnTop, 0.2f);
		for (int i = 0; i < 3; i++)
			mpInpOffsetAng->GetInputWidget(i)->SetToolTip(_W("Rotation, in degrees, applied to the emitter (relative to the rotation of the particle system)."));
		vPos.y += mpInpOffsetAng->GetSize().y + fPadding;
		
		/////////////////////////////////////////

		vGroupSize = pGroup->GetSize();
		vGroupSize.y = vPos.y;
		pGroup->SetSize(vGroupSize);
		
		vGroupSize = pGeneralGroup->GetSize();
		vGroupSize.y = pGroup->GetLocalPosition().y + pGroup->GetSize().y - fPadding;
		pGeneralGroup->SetSize(vGroupSize);

		lTabCount++; 
	}
	//////////////////////////////////////////////////////
	// Tab Start
	pTab = mpTFCategories->AddTab(vTabsLabels[lTabCount]);
	pTab->GetTabLabel()->SetSize(vTabSize);
	{
		vPos = cVector3f(fPadding, fPadding, 0.1f);
		
		pGroup = mpSet->CreateWidgetGroup(vPos, -1, _W("General"), pTab);

		tWStringList lstValues = { _W("Box"), _W("Sphere") };
		mpInpStartType = CreateInputEnum(vPos, _W("Start Type"), "InputStartType", lstValues, pGroup, fInputWidth);
		mpInpStartType->GetInputWidget()->SetToolTip(_W("Shape of the spawn region."));
		vPos.y += mpInpStartType->GetSize().y + fPadding;

		cVector2f vGroupSize;
		vGroupSize.x = (fInputWidth * 2) + (fPadding * 5);
		vGroupSize.y = vPos.y;
		pGroup->SetSize(vGroupSize);

		vPos.y = pGroup->GetLocalPosition().y + pGroup->GetSize().y + fPadding;

		/////////////////////////////////////////
		vGroupSize.x = fInputWidth + (fPadding * 2);

		pGroup = mpSet->CreateWidgetGroup(vPos, vGroupSize, _W("Box Start"), pTab);
		vPos = cVector3f(fPadding, fPadding, 0.1f);
		
		mpInpBoxStartMinPos = CreateInputVec3(vPos, _W("Min. Position"), "InputMinPosition", pGroup, fInputWidth - fXYZLabelSizeX, lstLabelXYZ, eEditorInputLayoutStyle_ColumnLabelOnTop, 0.2f);
		tWString sToolTip = _W(" spawn distance from the center in meters (0.0 = center).");
		for (int i = 0; i < 3; i++)
			mpInpBoxStartMinPos->GetInputWidget(i)->SetToolTip(_W("Min.")+sToolTip);

		vPos.y += mpInpBoxStartMinPos->GetSize().y + fPadding;
		
		mpInpBoxStartMaxPos = CreateInputVec3(vPos, _W("Max. Position"), "InputMaxPosition", pGroup, fInputWidth - fXYZLabelSizeX, lstLabelXYZ, eEditorInputLayoutStyle_ColumnLabelOnTop, 0.2f);
		for (int i = 0; i < 3; i++)
			mpInpBoxStartMaxPos->GetInputWidget(i)->SetToolTip(_W("Max.") + sToolTip);
		
		vPos.y += mpInpBoxStartMaxPos->GetSize().y + fPadding;

		vGroupSize.y = vPos.y;
		pGroup->SetSize(vGroupSize);

		/////////////////////////////////////////
		cWidgetGroup* pBoxStartGroup = pGroup;

		vPos.x = pGroup->GetLocalPosition().x + pGroup->GetSize().x + fPadding;
		vPos.y = pGroup->GetLocalPosition().y;

		pGroup = mpSet->CreateWidgetGroup(vPos, vGroupSize, _W("Sphere Start"), pTab);
		vPos = cVector3f(fPadding, fPadding, 0.1f);


		mpInpSphStartMinAng = CreateInputVec2(vPos, _W("Min. Angles"), "InputMinAngles", pGroup, fInputWidth - fXYZLabelSizeX, lstLabelXYZ, eEditorInputLayoutStyle_ColumnLabelOnTop, 0.2f);
		sToolTip = _W(" allowed spawn angle in degrees (0.0 = up).");
		for (int i = 0; i < 2; i++)
			mpInpSphStartMinAng->GetInputWidget(i)->SetToolTip(_W("Min.") + sToolTip);
		
		vPos.y += mpInpSphStartMinAng->GetSize().y + fPadding;

		mpInpSphStartMaxAng = CreateInputVec2(vPos, _W("Max. Angles"), "InputMaxAngles", pGroup, fInputWidth - fXYZLabelSizeX, lstLabelXYZ, eEditorInputLayoutStyle_ColumnLabelOnTop, 0.2f);
		for (int i = 0; i < 2; i++)
			mpInpSphStartMaxAng->GetInputWidget(i)->SetToolTip(_W("Max.") + sToolTip);
		vPos.y += mpInpSphStartMaxAng->GetSize().y + fPadding;

		mpInpSphStartRadius = CreateInputVec2(vPos, _W("Radius"), "InputRadius", pGroup, fInputWidth - fMinMaxLabelSizeX, lstLabelMinMax, eEditorInputLayoutStyle_ColumnLabelOnTop, 0.2f);
		sToolTip = _W(" spawn distance from the center in meters (0.0 = center).");
		mpInpSphStartRadius->GetInputWidget(0)->SetToolTip(_W("Min.") + sToolTip);
		mpInpSphStartRadius->GetInputWidget(1)->SetToolTip(_W("Max.") + sToolTip);
		vPos.y += mpInpSphStartRadius->GetSize().y + fPadding;
		
		vGroupSize.y = vPos.y;
		pGroup->SetSize(vGroupSize);
		pBoxStartGroup->SetSize(vGroupSize);

		lTabCount++; 
	}

	//////////////////////////////////////////////////////
	// Tab Movement
	pTab = mpTFCategories->AddTab(vTabsLabels[lTabCount]);
	pTab->GetTabLabel()->SetSize(vTabSize);
	pTab->SetToolTip(_W("([Box/Sphere velocity] + [Gravity] + [Acceleration]) x [Speed Multiplier] | Capped by [Speed Cap]."));
	{
		tWStringList lstValues = { _W("Box"), _W("Sphere") };

		vPos.x = fPadding;
		vPos.y = fPadding;

		pGroup = mpSet->CreateWidgetGroup(vPos, -1, _W("General"), pTab);
		
		mpInpVelType = CreateInputEnum(vPos, _W("Velocity Type"), "", lstValues, pGroup, fInputWidth / 2);
		mpInpVelType->GetInputWidget()->SetToolTip(_W("Box: Set velocity per X/Y/Z axis.\nSphere: Set Min./Max. velocity for allowed angles."));
		vPos.x += mpInpVelType->GetSize().x + fPadding;

		lstValues.clear();
		lstValues = { _W("World"), _W("Local") };
		
		mpInpCoordSys = CreateInputEnum(vPos, _W("Coord. System"), "", lstValues, pGroup, fInputWidth / 2);
		mpInpCoordSys->GetInputWidget()->SetToolTip(_W("World: Particle movement rotated based on the world.\nLocal: Particle movement transformed relative to the emitter continuously."));
		vPos.x += mpInpVelType->GetSize().x + fPadding;
		vPos.y += mpInpCoordSys->GetLabelWidget()->GetSize().y;

		mpInpUseDir = CreateInputBool(vPos, _W("Use Direction"), "InputUseDir", pGroup);
		mpInpUseDir->GetInputWidget()->SetToolTip(_W("Rotate particle movement relative to the emitter on spawn, then ignore additional changes in emitter transform."));
		vPos.y = mpInpVelType->GetPosition().y + mpInpVelType->GetSize().y + fPadding;
		vPos.x += fPadding + fInputWidth + fPadding;

		cVector2f vGroupSize = cVector2f(vPos.x, vPos.y);
		pGroup->SetSize(vGroupSize);

		vPos.y = pGroup->GetSize().y + pGroup->GetLocalPosition().y + fPadding;
		vPos.x = fPadding;

		/////////////////////////////////////////

		pGroup = mpSet->CreateWidgetGroup(vPos, vGroupSize, _W("Gravity"), pTab);
		vPos.x = fPadding;
		vPos.y = fPadding;

		lstValues.clear();
		lstValues = {_W("None"), _W("Vector"), _W("Center") };

		mpInpGravType = CreateInputEnum(vPos, _W("Gravity Type"), "", lstValues, pGroup, fInputWidth);
		mpInpGravType->GetInputWidget()->SetToolTip(_W("None: No gravity\nVector: Constant pull on the chosen axis.\nCenter: Pull towards (-) or push away (+) from the emitter (center).\nNote: Not affected by Coord. System."));
		vPos.y += mpInpGravType->GetSize().y + fPadding;
		
		mpInpGravAcc = CreateInputVec3(vPos, _W("Acceleration"), "InputAccel", pGroup, fInputWidth - fXYZLabelSizeX, lstLabelXYZ, eEditorInputLayoutStyle_ColumnLabelOnTop, 0.1f);
		tWString sToolTip = _W("Acceleration in meters per second squared.");
		for (int i = 0; i < 3; i++)
			mpInpGravAcc->GetInputWidget(i)->SetToolTip(sToolTip);
		vPos.y += mpInpGravAcc->GetSize().y + fPadding;

		vGroupSize.x = fInputWidth + (fPadding * 2);
		vGroupSize.y = vPos.y;
		pGroup->SetSize(vGroupSize);

		vPos.x = fPadding;
		vPos.y = pGroup->GetLocalPosition().y + pGroup->GetSize().y + fPadding;

		/////////////////////////////////////////
		
		cWidgetGroup* pGravGroup = pGroup;

		pGroup = mpSet->CreateWidgetGroup(vPos, vGroupSize, _W("Speed"), pTab);
		vPos.x = fPadding;
		vPos.y = fPadding;

		mpInpSpeedMul = CreateInputVec2(vPos, _W("Speed Mul."), "InputSpeedMul", pGroup, fInputWidth - (fMinMaxLabelSizeX * 2), lstLabelMinMax);
		sToolTip = _W(" particle speed multiplier applied every second.\n(< 1.0 = slow down | > 1.0 = speed up)");
		mpInpSpeedMul->GetInputWidget(0)->SetToolTip(_W("Min.") + sToolTip);
		mpInpSpeedMul->GetInputWidget(1)->SetToolTip(_W("Max.") + sToolTip);
		vPos.y += mpInpSpeedMul->GetSize().y + fPadding;

		mpInpMaxSpeed = CreateInputVec2(vPos, _W("Speed Cap"), "InputMaxSpeed", pGroup, fInputWidth - (fMinMaxLabelSizeX * 2), lstLabelMinMax);
		sToolTip = _W(" particle speed limit (0.0 = no limit).\n");
		mpInpMaxSpeed->GetInputWidget(0)->SetToolTip(_W("Min.") + sToolTip);
		mpInpMaxSpeed->GetInputWidget(1)->SetToolTip(_W("Max.") + sToolTip);
		vPos.y += mpInpMaxSpeed->GetSize().y + fPadding;

		vGroupSize.y = vPos.y;
		pGroup->SetSize(vGroupSize);
		
		vPos.y = pGravGroup->GetLocalPosition().y;
		vPos.x = pGravGroup->GetLocalPosition().x + pGravGroup->GetSize().x + fPadding;

		/////////////////////////////////////////

		cWidgetGroup* pSpeedGroup = pGroup;

		pGroup = mpSet->CreateWidgetGroup(vPos, vGroupSize, _W("Acceleration"), pTab);
		vPos.x = fPadding;
		vPos.y = fPadding;
		
		mpInpMinAcc = CreateInputVec3(vPos, _W("Min. Acceleration"), "InputMinAccel", pGroup, fInputWidth - fXYZLabelSizeX, lstLabelXYZ, eEditorInputLayoutStyle_ColumnLabelOnTop, 0.1f);
		sToolTip = _W(" acceleration in meters per second squared.\nNote: Not affected by Coord. System.");
		for (int i = 0; i < 3; i++)
			mpInpMinAcc->GetInputWidget(i)->SetToolTip(_W("Min.") + sToolTip);
		vPos.y += mpInpMinAcc->GetSize().y + fPadding;

		mpInpMaxAcc = CreateInputVec3(vPos, _W("Max. Acceleration"), "InputMaxAccel", pGroup, fInputWidth - fXYZLabelSizeX, lstLabelXYZ, eEditorInputLayoutStyle_ColumnLabelOnTop, 0.1f);
		for (int i = 0; i < 3; i++)
			mpInpMaxAcc->GetInputWidget(i)->SetToolTip(_W("Max.") + sToolTip);
		vPos.y += mpInpMaxAcc->GetSize().y + fPadding;

		vGroupSize.y = cMath::Max(vPos.y, pGravGroup->GetSize().y + fPadding + pSpeedGroup->GetSize().y);
		pGroup->SetSize(vGroupSize);

		vPos.x = fPadding;
		vPos.y = pSpeedGroup->GetLocalPosition().y + pSpeedGroup->GetSize().y + fPadding;

		/////////////////////////////////////////

		pGroup = mpSet->CreateWidgetGroup(vPos, vGroupSize, _W("Box Velocity"), pTab);
		vPos.x = fPadding;
		vPos.y = fPadding;

		mpInpMinVel = CreateInputVec3(vPos, _W("Min. Velocity"), "InputMinVel", pGroup, fInputWidth - fXYZLabelSizeX, lstLabelXYZ, eEditorInputLayoutStyle_ColumnLabelOnTop, 0.1f);
		sToolTip = _W(" distance (meters) moved in one second.");
		for (int i = 0; i < 3; i++)
			mpInpMinVel->GetInputWidget(i)->SetToolTip(_W("Min.") + sToolTip);
		vPos.y += mpInpMinVel->GetSize().y + fPadding;

		mpInpMaxVel = CreateInputVec3(vPos, _W("Max. Velocity"), "InputMaxVel", pGroup, fInputWidth - fXYZLabelSizeX, lstLabelXYZ, eEditorInputLayoutStyle_ColumnLabelOnTop, 0.1f);
		for (int i = 0; i < 3; i++)
			mpInpMaxVel->GetInputWidget(i)->SetToolTip(_W("Max.") + sToolTip);
		vPos.y += mpInpMaxVel->GetSize().y + fPadding;

		vGroupSize = pGroup->GetSize();
		vGroupSize.y = vPos.y;
		pGroup->SetSize(vGroupSize);

		vPos.y = pGroup->GetLocalPosition().y;
		vPos.x = pGroup->GetLocalPosition().x + pGroup->GetSize().x + fPadding;

		/////////////////////////////////////////
		
		cWidgetGroup* pBoxVelGroup = pGroup;

		pGroup = mpSet->CreateWidgetGroup(vPos, vGroupSize, _W("Sphere Velocity"), pTab);
		vPos.x = fPadding;
		vPos.y = fPadding;

		mpInpSphVelMinAng = CreateInputVec2(vPos, _W("Min. Angles"), "InputSphVelMinAngles", pGroup, fInputWidth - fXYZLabelSizeX, lstLabelXYZ, eEditorInputLayoutStyle_ColumnLabelOnTop, 0.1f);
		sToolTip = _W(" angle (degrees) to move towards (0.0 = up).");
		for (int i = 0; i < 2; i++)
			mpInpSphVelMinAng->GetInputWidget(i)->SetToolTip(_W("Min.") + sToolTip);
		vPos.y += mpInpSphVelMinAng->GetSize().y + fPadding;

		mpInpSphVelMaxAng = CreateInputVec2(vPos, _W("Max. Angles"), "InputSphVelMaxAngles", pGroup, fInputWidth - fXYZLabelSizeX, lstLabelXYZ, eEditorInputLayoutStyle_ColumnLabelOnTop, 0.1f);
		for (int i = 0; i < 2; i++)
			mpInpSphVelMaxAng->GetInputWidget(i)->SetToolTip(_W("Max.") + sToolTip);
		vPos.y += mpInpSphVelMaxAng->GetSize().y + fPadding;

		mpInpSphVelSpeed = CreateInputVec2(vPos, _W("Speed"), "InputSphVelSpeed", pGroup, fInputWidth - fMinMaxLabelSizeX, lstLabelMinMax, eEditorInputLayoutStyle_ColumnLabelOnTop, 0.1f);
		sToolTip = _W(" distance (meters) moved in one second.");
		mpInpSphVelSpeed->GetInputWidget(0)->SetToolTip(_W("Min.") + sToolTip);
		mpInpSphVelSpeed->GetInputWidget(1)->SetToolTip(_W("Max.") + sToolTip);
		vPos.y += mpInpSphVelSpeed->GetSize().y + fPadding;

		vGroupSize = pGroup->GetSize();
		vGroupSize.y = vPos.y;
		pGroup->SetSize(vGroupSize);
		pBoxVelGroup->SetSize(vGroupSize);

		lTabCount++;
	}

	//////////////////////////////////////////////////////
	// Tab Rendering
	pTab = mpTFCategories->AddTab(vTabsLabels[lTabCount]);
	pTab->GetTabLabel()->SetSize(vTabSize);
	{
		vPos.x = fPadding;
		vPos.y = fPadding;

		pGroup = mpSet->CreateWidgetGroup(vPos, cVector2f(fInputWidth + (fPadding *2), -1), _W("General"), pTab);
		
		tWStringList lstValues = { _W("Point"),_W("Line"),_W("Axis") };
		mpInpDrawType = CreateInputEnum(vPos, _W("Draw Type"), "InputDrawType", lstValues, pGroup, fInputWidth);
		mpInpDrawType->GetInputWidget()->SetToolTip(_W("Point: Always face the camera.\nLine: Face the camera, but rotate based on movement direction.\nAxis: Fixed plane (control rotation in >General >Offset >Angles)."));
		vPos.x += mpInpDrawType->GetSize().x + fPadding;
		vPos.y += mpInpDrawType->GetLabelWidget()->GetSize().y;
		
		mpInpMulRGBWithAlpha = CreateInputBool(vPos, _W("RGB x Alpha"), "InputMulRGB", pGroup);
		mpInpMulRGBWithAlpha->GetInputWidget()->SetToolTip(_W("Multiplies the particle color's RGB channels by its alpha value.\nPractically, this makes the particle fade towards black as alpha decreases.\nUseful for additive materials where darker = less transparent."));
		vPos.x += mpInpMulRGBWithAlpha->GetSize().x + fPadding;

		mpInpDisableAffectedByLights = CreateInputBool(vPos, _W("Disable Affected by Lights"), "InputDisableAffectedByLights", pGroup);
		mpInpDisableAffectedByLights->GetInputWidget()->SetToolTip(_W("If enabled by the renderer and the material, this toggle will disable it for this emitter."));
		vPos.x += fInputWidth + fPadding;
		vPos.y = mpInpDrawType->GetPosition().y + mpInpDrawType->GetSize().y + fPadding;

		cVector2f vGroupSize;
		vGroupSize.x = vPos.x + (fPadding * 2);
		vGroupSize.y = vPos.y;
		pGroup->SetSize(vGroupSize);

		vPos.x = fPadding;
		vPos.y = pGroup->GetLocalPosition().y + pGroup->GetSize().y + fPadding;

		/////////////////////////////////////////

		pGroup = mpSet->CreateWidgetGroup(vPos, vGroupSize, _W("Size"), pTab);
		vPos.x = fPadding;
		vPos.y = fPadding;

		tWString sToolTip = _W(" of the particle in meters.\nFor uniform scaling, set both (Min. and Max.) Y components to 0.0.");

		mpInpMinSize = CreateInputVec2(vPos, _W("Min. Size"), "InputMinSize", pGroup, fInputWidth - (fXYZLabelSizeX*2), lstLabelXYZ, eEditorInputLayoutStyle_RowLabelOnTop, 0.25f);
		mpInpMinSize->GetInputWidget(0)->SetToolTip(_W("Min. width") + sToolTip);
		mpInpMinSize->GetInputWidget(1)->SetToolTip(_W("Min. height")+ sToolTip);
		vPos.x += mpInpMinSize->GetSize().x + fXYZLabelSizeX + (mpInpMinSize->GetInputWidget(0)->GetSize().y * 2) + fPadding;

		mpInpMaxSize = CreateInputVec2(vPos, _W("Max. Size"), "InputMaxSize", pGroup, fInputWidth - (fXYZLabelSizeX * 2), lstLabelXYZ, eEditorInputLayoutStyle_RowLabelOnTop, 0.25f);
		mpInpMaxSize->GetInputWidget(0)->SetToolTip(_W("Max. width") + sToolTip);
		mpInpMaxSize->GetInputWidget(1)->SetToolTip(_W("Max. height")+ sToolTip);
		vPos.y += mpInpMaxSize->GetSize().y + fPadding;

		vGroupSize.y = vPos.y;
		pGroup->SetSize(vGroupSize);
		
		vPos.x = fPadding;
		vPos.y = pGroup->GetLocalPosition().y + pGroup->GetSize().y + fPadding;
			
		/////////////////////////////////////////

		pGroup = mpSet->CreateWidgetGroup(vPos, vGroupSize, _W("Size Fading"), pTab);
		vPos.x = fPadding;
		vPos.y = fPadding;
		
		mpInpStartRelSize = CreateInputNumber(vPos, _W("Start Size Mul."), "InputStartRelSize", pGroup, fInputWidth, 0.1f);
		mpInpStartRelSize->GetInputWidget()->SetToolTip(_W("Size multiplier for the particle when it spawns\n(< 1.0 = smaller | > 1.0 = bigger)."));
		mpInpStartRelSize->SetLowerBound(true, 0.0f);
		vPos.y += mpInpStartRelSize->GetSize().y + fPadding;

		mpInpMiddleRelSize = CreateInputNumber(vPos, _W("Middle Size Mul."), "InputMidRelSize", pGroup, fInputWidth, 0.1f);
		mpInpMiddleRelSize->GetInputWidget()->SetToolTip(_W("Size multiplier for the particle at the Middle Point (define middle point on the right)\n(< 1.0 = smaller | > 1.0 = bigger)."));
		mpInpMiddleRelSize->SetLowerBound(true, 0.0f);
		vPos.y += mpInpMiddleRelSize->GetSize().y + fPadding;

		mpInpEndRelSize = CreateInputNumber(vPos, _W("End Size Mul."), "InputEndRelSize", pGroup, fInputWidth, 0.1f);
		mpInpEndRelSize->GetInputWidget()->SetToolTip(_W("Size multiplier for the particle when it dies\n(< 1.0 = smaller | > 1.0 = bigger)."));
		mpInpEndRelSize->SetLowerBound(true, 0.0f);
		vPos.y = mpInpMiddleRelSize->GetPosition().y;
		vPos.x = mpInpMiddleRelSize->GetPosition().x + mpInpMiddleRelSize->GetSize().x + (mpInpMiddleRelSize->GetInputWidget(0)->GetSize().y * 2) + (fPadding * 2);

		mpInpMiddleRelSizeStart = CreateInputNumber(vPos, _W("Middle Point Start"), "InputMidRelSize", pGroup, fInputWidth, 0.25f);
		mpInpMiddleRelSizeStart->GetInputWidget()->SetToolTip(_W("Define the middle point in the particle's lifetime.\n0.25 = 25% of lifetime | 0.5 = 50% of lifetime | 0.75 = 75% of lifetime etc."));
		mpInpMiddleRelSizeStart->SetLowerBound(true, 0.0f);
		mpInpMiddleRelSizeStart->SetUpperBound(true, 1.0f);
		vPos.y += mpInpMiddleRelSizeStart->GetSize().y + fPadding;
		
		mpInpMiddleRelSizeLength = CreateInputNumber(vPos, _W("Middle Point Length"), "InputMidRelLen", pGroup, fInputWidth, 0.25f);
		mpInpMiddleRelSizeLength->GetInputWidget()->SetToolTip(_W("What fraction of the particle's lifetime does the middle point last for.\n0.25 = 25% of lifetime | 0.5 = 50% of lifetime | 0.75 = 75% of lifetime etc."));
		mpInpMiddleRelSizeLength->SetLowerBound(true, 0.0f);
		mpInpMiddleRelSizeLength->SetUpperBound(true, 1.0f);
		vPos.y += mpInpMiddleRelSizeLength->GetSize().y + fPadding;

		vGroupSize.y = vPos.y;
		pGroup->SetSize(vGroupSize);

		lTabCount++; 
	}

	//////////////////////////////////////////////////////
	// Tab Color
	pTab = mpTFCategories->AddTab(vTabsLabels[lTabCount]);
	pTab->GetTabLabel()->SetSize(vTabSize);
	{
		vPos.x = fPadding;
		vPos.y = fPadding;

		pGroup = mpSet->CreateWidgetGroup(vPos, cVector2f((fInputWidth / 2) + (fPadding*2), -1), _W("General"), pTab);
		
		tWString sToolTip  = _W(" color used for color randomization.\nFor no randomization, Min. and Max. color must be the same.");
		mpInpMinCol = CreateInputColorFrame(vPos, _W("Min. Color"), "InputMinCol", pGroup);
		mpInpMinCol->GetInputWidget()->SetToolTip(_W("Min.")+sToolTip);
		vPos.y += mpInpMinCol->GetSize().y + fPadding;
		mpInpMaxCol = CreateInputColorFrame(vPos, _W("Max. Color"), "InputMaxCol", pGroup);
		mpInpMaxCol->GetInputWidget()->SetToolTip(_W("Max.") + sToolTip);
		vPos.y += mpInpMaxCol->GetSize().y + fPadding;

		float fTabTo = mpInpMaxCol->GetPosition().x + mpInpMaxCol->GetLabelWidget()->GetSize().x + fPadding;
		cEditorHelper::TabInputToPos(mpInpMinCol, fTabTo);
		cEditorHelper::TabInputToPos(mpInpMaxCol, fTabTo);

		cVector2f vGroupSize = pGroup->GetSize();
		vGroupSize.y = vPos.y;
		pGroup->SetSize(vGroupSize);

		vPos.y = fPadding;
		vPos.x = pGroup->GetLocalPosition().x + pGroup->GetSize().x + fPadding;

		/////////////////////////////////////////

		cWidgetGroup* pGroupGeneral = pGroup;

		pGroup = mpSet->CreateWidgetGroup(vPos, cVector2f(fInputWidth * 1.5f + (fPadding * 2), 120), _W("Fading"), pTab);
		vPos.x = fPadding;
		vPos.y = fPadding;

		mpInpStartRelCol = CreateInputColorFrame(vPos, _W("Start Color Mul."), "InputStartRelCol", pGroup);
		mpInpStartRelCol->GetInputWidget()->SetToolTip(_W("Color multiplier for the particle when it spawns."));
		vPos.y += mpInpStartRelCol->GetSize().y + fPadding;
		
		mpInpMiddleRelCol = CreateInputColorFrame(vPos, _W("Middle Color Mul."), "InputStartRelCol", pGroup);
		mpInpMiddleRelCol->GetInputWidget()->SetToolTip(_W("Color multiplier for the particle at the Middle Point (define middle point on the right)."));
		vPos.y += mpInpMiddleRelCol->GetSize().y + fPadding;

		mpInpEndRelCol = CreateInputColorFrame(vPos, _W("End Color Mul."), "InputEndRelCol", pGroup);
		mpInpEndRelCol->GetInputWidget()->SetToolTip(_W("Color multiplier for the particle when it dies."));
		vPos.y = fPadding;
		vPos.x = (fInputWidth * 0.5f) + fPadding;

		fTabTo = mpInpMiddleRelCol->GetPosition().x + mpInpMiddleRelCol->GetLabelWidget()->GetSize().x + fPadding;
		cEditorHelper::TabInputToPos(mpInpStartRelCol,	fTabTo);
		cEditorHelper::TabInputToPos(mpInpMiddleRelCol, fTabTo);
		cEditorHelper::TabInputToPos(mpInpEndRelCol,	fTabTo);

		mpInpMiddleRelColStart = CreateInputNumber(vPos, _W("Middle Point Start"), "InputMidRelStart", pGroup, fInputWidth, 0.25f);
		mpInpMiddleRelColStart->GetInputWidget()->SetToolTip(mpInpMiddleRelSizeStart->GetInputWidget()->GetToolTip());
		vPos.y += mpInpMiddleRelColStart->GetSize().y + (fPadding*0.25f);
		
		mpInpMiddleRelColLength = CreateInputNumber(vPos, _W("Middle Point Length"), "InputMidRelLen", pGroup, fInputWidth, 0.25f);
		mpInpMiddleRelColLength->GetInputWidget()->SetToolTip(mpInpMiddleRelSizeLength->GetInputWidget()->GetToolTip());
		vPos.y += mpInpMiddleRelColLength->GetSize().y + fPadding;
		
		vGroupSize = pGroup->GetSize();
		vGroupSize.y = vPos.y;
		pGroup->SetSize(vGroupSize);

		/*vGroupSize = pGroupGeneral->GetSize();
		vGroupSize.y = vPos.y;
		pGroupGeneral->SetSize(vGroupSize);*/

		lTabCount++; 
	}

	//////////////////////////////////////////////////////
	// Tab Life
	pTab = mpTFCategories->AddTab(vTabsLabels[lTabCount]);
	pTab->GetTabLabel()->SetSize(vTabSize);
	{
		vPos.x = fPadding;
		vPos.y = fPadding;

		pGroup = mpSet->CreateWidgetGroup(vPos, cVector2f(fInputWidth + (fPadding * 2), -1), _W("Life"), pTab);
		
		mpInpLifeSpan = CreateInputVec2(vPos, _W("Life Span"), "InputLifeSpan", pGroup, fInputWidth - fMinMaxLabelSizeX, lstLabelMinMax, eEditorInputLayoutStyle_ColumnLabelOnTop, 1);
		tWString sToolTip = _W(" time, in seconds, the particle lives for.\nNote: Can die prematurely from collisions, if allowed.");
		mpInpLifeSpan->GetInputWidget(0)->SetToolTip(_W("Min.")+sToolTip);
		mpInpLifeSpan->GetInputWidget(1)->SetToolTip(_W("Max.")+sToolTip);
		vPos.y += mpInpLifeSpan->GetSize().y + fPadding;

		cVector2f vGroupSize = pGroup->GetSize();
		vGroupSize.y = vPos.y;
		pGroup->SetSize(vGroupSize);

		vPos.x = pGroup->GetLocalPosition().x + pGroup->GetSize().x + fPadding;
		vPos.y = pGroup->GetLocalPosition().y;

		/////////////////////////////////////////

		pGroup = mpSet->CreateWidgetGroup(vPos, vGroupSize, _W("Death"), pTab);
		vPos.x = fPadding;
		vPos.y = fPadding;
		
		/*tWStringList lstValues;
		lstValues.push_back(_W("Age"));
		mpInpDeathType = CreateInputEnum(vPos, _W("Death Type"), "", lstValues, pGroup);
		vPos.x += mpInpDeathType->GetSize().x;*/

		mpInpDeathPS = CreateInputFile(vPos, _W("Death Particle System"), "InputDeathPS", pGroup, fInputWidth);
		mpInpDeathPS->GetInputWidget()->SetToolTip(_W("Particle System to spawn on death.\nNote: Spawns at particle position, not emitter position."));
		mpInpDeathPS->SetBrowserType(eEditorResourceType_ParticleSystem);
		vPos.y += mpInpDeathPS->GetSize().y + fPadding;

		vGroupSize.y = cMath::Max(pGroup->GetSize().y, vPos.y);
		pGroup->SetSize(vGroupSize);

		lTabCount++; 
	}

	//////////////////////////////////////////////////////
	// Tab Material
	pTab = mpTFCategories->AddTab(vTabsLabels[lTabCount]);
	pTab->GetTabLabel()->SetSize(vTabSize);
	{
		vPos.x = fPadding;
		vPos.y = fPadding;

		pGroup = mpSet->CreateWidgetGroup(vPos, cVector2f(fInputWidth + (fPadding * 2), -1), _W("Material"), pTab);
		
		mpInpMaterial = CreateInputFile(vPos, _W("Material File"), "InputMatFile", pGroup, fInputWidth);
		mpInpMaterial->SetBrowserType(eEditorResourceType_Material);
		mpInpMaterial->SetInitialPath(cString::AddSlashAtEndW(mpEditor->GetMainLookUpDir(eDir_Particles)) + _W("materials"));
		vPos.y += mpInpMaterial->GetSize().y + fPadding;
		
		mpInpNumFiles = CreateInputNumber(vPos, _W("File Num."), "InputNumFiles", pGroup, (fInputWidth / 2) - (fPadding / 2));
		mpInpNumFiles->GetInputWidget()->SetToolTip(_W("Allows to load additional material files.\nNote: special formatting expects a leading 0 until 10 (material00.mat - material09.mat)."));
		mpInpNumFiles->SetLowerBound(true, 1);
		vPos.x += mpInpNumFiles->GetSize().x + fPadding;
		
		mpInpAnimLen = CreateInputNumber(vPos, _W("Anim. Length"), "InputAnimLen", pGroup, (fInputWidth / 2) - (fPadding / 2), 1);
		mpInpAnimLen->GetInputWidget()->SetToolTip(_W("Length of the animation in seconds."));
		mpInpAnimLen->SetLowerBound(true, 0);
		vPos.y += mpInpAnimLen->GetSize().y + fPadding;

		cVector2f vGroupSize = pGroup->GetSize();
		vGroupSize.y = vPos.y;
		pGroup->SetSize(vGroupSize);

		vPos.x = pGroup->GetSize().x + pGroup->GetLocalPosition().x + fPadding;
		vPos.y = pGroup->GetLocalPosition().y;

		/////////////////////////////////////////

		pGroup = mpSet->CreateWidgetGroup(vPos, vGroupSize, _W("Subdivision"), pTab);
		vPos.x = fPadding;
		vPos.y = fPadding;

		mpInpSubDAmount = CreateInputVec2(vPos, _W("Amount"), "InpSDAmount", pGroup, fInputWidth - (fXYZLabelSizeX*2), lstLabelXYZ);
		mpInpSubDAmount->SetLowerBound(true, 0);
		vPos.y += mpInpSubDAmount->GetSize().y + fPadding;

		tWStringList lstValues = { _W("Random"), _W("Animation") };
		mpInpSubDType = CreateInputEnum(vPos, _W("Type"), "", lstValues, pGroup, fInputWidth);
		mpInpSubDType->GetInputWidget()->SetToolTip(_W("Random: Subdivision chosen randomly.\nAnimation: Subdivision chosen in sequence."));
		vPos.y += mpInpSubDType->GetSize().y + fPadding;

		vGroupSize.y = vPos.y;
		pGroup->SetSize(vGroupSize);

		lTabCount++; 
	}

	//////////////////////////////////////////////////////
	// Tab Rotation
	pTab = mpTFCategories->AddTab(vTabsLabels[lTabCount]);
	pTab->GetTabLabel()->SetSize(vTabSize);
	{
		vPos.x = fPadding;
		vPos.y = fPadding;
		
		pGroup = mpSet->CreateWidgetGroup(vPos, cVector2f(fInputWidth * 2+(fPadding*5), -1), _W("Spin"), pTab);
		
		mpInpUsePartSpin = CreateInputBool(vPos, _W("Spinning"), "InputUsePartSpin", pGroup);
		mpInpUsePartSpin->GetInputWidget()->SetToolTip(_W("Whether to rotate the particle around its own center."));
		vPos.y += mpInpUsePartSpin->GetSize().y+ fPadding;
		
		tWStringList lstValues = { _W("Constant"), _W("Movement") };
		mpInpSpinType = CreateInputEnum(vPos, _W("Spin Type"), "InputSpinType", lstValues, pGroup, fInputWidth);
		mpInpSpinType->GetInputWidget()->SetToolTip(_W("Constant: Spin speed randomly chosen once from Spin Speed Range.\nMovement: Spin speed is based on current movement speed multiplied by Spin Speed Range."));
		vPos.x += mpInpSpinType->GetSize().x + fPadding;

		mpInpSpinVelRange = CreateInputVec2(vPos, _W("Spin Speed Range"), "InputSpinVelRange", pGroup, fInputWidth - fMinMaxLabelSizeX, lstLabelMinMax, eEditorInputLayoutStyle_RowLabelOnTop, 0.1f);
		tWString sToolTip = _W(" spin speed in radians per second.\nNote: Acts as a multiplier if Spin Type = 'Movement'.");
		mpInpSpinVelRange->GetInputWidget(0)->SetToolTip(_W("Min.")+sToolTip);
		mpInpSpinVelRange->GetInputWidget(1)->SetToolTip(_W("Max.")+sToolTip);
		vPos.y += mpInpSpinVelRange->GetSize().y + fPadding;

		cVector2f vGroupSize = pGroup->GetSize();
		vGroupSize.y = vPos.y;
		pGroup->SetSize(vGroupSize);

		vPos.x = pGroup->GetLocalPosition().x;		
		vPos.y = pGroup->GetLocalPosition().y + pGroup->GetSize().y + fPadding;

		/////////////////////////////////////////

		pGroup = mpSet->CreateWidgetGroup(vPos, cVector2f(fInputWidth + (fPadding * 2), -1), _W("Revolution"), pTab);
		vPos.x = fPadding;
		vPos.y = fPadding;

		mpInpUseRev = CreateInputBool(vPos, _W("Revolution"), "InputUseRev", pGroup);
		mpInpUseRev->GetInputWidget()->SetToolTip(_W("Whether to orbit the particle around the emitter (center)."));
		vPos.y += mpInpUseRev->GetSize().y + fPadding;
		
		mpInpMinRevVel = CreateInputVec3(vPos, _W("Min. Speed"), "InputMinRevVel", pGroup, fInputWidth, lstLabelXYZ, eEditorInputLayoutStyle_ColumnLabelOnTop, 0.1f);
		sToolTip = _W(" revolution speed in radians per second.");
		for (int i = 0; i < 3; i++)
			mpInpMinRevVel->GetInputWidget(i)->SetToolTip(_W("Min.") + sToolTip);
		vPos.x = fInputWidth + (fPadding * 3);
		
		mpInpMaxRevVel = CreateInputVec3(vPos, _W("Max. Speed"), "InputMaxRevVel", pGroup, fInputWidth, lstLabelXYZ, eEditorInputLayoutStyle_ColumnLabelOnTop, 0.1f);
		for (int i = 0; i < 3; i++)
			mpInpMaxRevVel->GetInputWidget(i)->SetToolTip(_W("Max.") + sToolTip);

		vPos.y += mpInpMaxRevVel->GetSize().y + fPadding;

		vGroupSize.y = vPos.y;
		pGroup->SetSize(vGroupSize);

		lTabCount++; 
	}

	//////////////////////////////////////////////////////
	// Tab Collision
	pTab = mpTFCategories->AddTab(vTabsLabels[lTabCount]);
	pTab->GetTabLabel()->SetSize(vTabSize);
	{
		vPos.x = fPadding;
		vPos.y = fPadding;

		pGroup = mpSet->CreateWidgetGroup(vPos, cVector2f(fInputWidth + (fPadding * 2), -1), _W("General"), pTab);
		
		mpInpUseCollision = CreateInputBool(vPos, _W("Collide"), "InputUseCollisions", pGroup);
		mpInpUseCollision->GetInputWidget()->SetToolTip(_W("Whether individual particles can collide with physics bodies (excluding characters).\nBeware that the coord. system must be 'world'."));
		vPos.y += mpInpUseCollision->GetSize().y + fPadding;

		mpInpUpdateRate = CreateInputNumber(vPos, _W("Update Rate"), "InputUpdRate", pGroup, fInputWidth, 20);
		mpInpUpdateRate->GetInputWidget()->SetToolTip(_W("How many times per second to check for collision."));
		mpInpUpdateRate->SetLowerBound(true, 1);
		vPos.y += mpInpUpdateRate->GetSize().y + fPadding;
		
		mpInpMaxCollisions = CreateInputVec2(vPos, _W("Max. Collisions"), "InputCol", pGroup, fInputWidth - (fMinMaxLabelSizeX*2), lstLabelMinMax);
		tWString sToolTip = _W(" collisions allowed before particle dies.\nSet to -1.0 for infinite collisions.");
		mpInpMaxCollisions->GetInputWidget(0)->SetToolTip(_W("Min.")+sToolTip);
		mpInpMaxCollisions->GetInputWidget(1)->SetToolTip(_W("Max.")+sToolTip);
		vPos.y += mpInpMaxCollisions->GetSize().y + fPadding;

		mpInpBounceAmount = CreateInputVec2(vPos, _W("Bounce Mul."), "InputBounce", pGroup, fInputWidth - (fMinMaxLabelSizeX * 2), lstLabelMinMax);
		mpInpBounceAmount->SetLowerBound(true, 0);
		sToolTip = _W(" bounce multiplier. 0.0 = no bounce.");
		mpInpBounceAmount->GetInputWidget(0)->SetToolTip(_W("Min.") + sToolTip);
		mpInpBounceAmount->GetInputWidget(1)->SetToolTip(_W("Max.") + sToolTip);
		vPos.y += mpInpBounceAmount->GetSize().y + fPadding;

		cVector2f vGroupSize = pGroup->GetSize();
		vGroupSize.y = vPos.y;
		pGroup->SetSize(vGroupSize);

		lTabCount++; 
	}

	////Not used
	////////////////////////////////////////////////////////
	//// Tab Beam Specific
	//pTab = mpTFCategories->AddTab(_W("Beam Specific"));
	//pTab->GetTabLabel()->SetSize(vTabSize);
	//{
	//}
}

//-------------------------------------------------------------

void cParticleEditorWindowEmitterParams::OnUpdate(float afTimeStep)
{
	if(mpEmitter==NULL)
		return;

	///////////////////////////////////////////////////////////////////////
	// Tab General - Group General
	mpInpName->SetValue(cString::To16Char(mpEmitter->GetName()),false);
	mpInpMaxParticles->SetValue((float)mpEmitter->GetMaxParticleNum(),false);
	mpInpParticlesPerSec->SetValue(mpEmitter->GetParticlesPerSecond(), false);
	mpInpStartTimeOffset->SetValue(mpEmitter->GetStartTimeOffset(), false);
	mpInpRespawn->SetValue(mpEmitter->GetRespawn(), false);
	mpInpWarmUpTime->SetValue(mpEmitter->GetWarmUpTime(),false);
	mpInpWarmUpStepsPerSec->SetValue((float)mpEmitter->GetWarmUpStepsPerSec(), false);

	///////////////////////////////////////////////////////////////////////
	// Tab General - Group Pause	
	mpInpLength->SetValue(cVector2f(mpEmitter->GetMinPauseLength(), mpEmitter->GetMaxPauseLength()), false);
	mpInpInterval->SetValue(cVector2f(mpEmitter->GetMinPauseInterval(), mpEmitter->GetMaxPauseInterval()), false);

	///////////////////////////////////////////////////////////////////////
	// Tab General - Group Offset
	mpInpOffsetPos->SetValue(mpEmitter->GetPosOffset(),false);
	mpInpOffsetAng->SetValue(mpEmitter->GetAngleOffset(), false);

	///////////////////////////////////////////////////////////////////////
	// Tab Start - Group General
	ePEStartPosType eStartShape = mpEmitter->GetStartPosType();
	mpInpStartType->SetValue(eStartShape, false);

	///////////////////////////////////////////////////////////////////////
	// Tab Start - Group Box Start
	mpInpBoxStartMinPos->SetValue(mpEmitter->GetMinStartPos(), false);
	mpInpBoxStartMaxPos->SetValue(mpEmitter->GetMaxStartPos(), false);
	mpInpBoxStartMaxPos->GetInputWidget()->GetParent()->GetParent()->SetEnabled(eStartShape == ePEStartPosType_Box);

	///////////////////////////////////////////////////////////////////////
	// Tab Start - Group Sphere Start
	mpInpSphStartMinAng->SetValue(mpEmitter->GetMinStartAngles(), false);
	mpInpSphStartMaxAng->SetValue(mpEmitter->GetMaxStartAngles(), false);
	mpInpSphStartRadius->SetValue(cVector2f(mpEmitter->GetMinStartRadius(),mpEmitter->GetMaxStartRadius()), false);
	mpInpSphStartRadius->GetInputWidget()->GetParent()->GetParent()->SetEnabled(eStartShape == ePEStartPosType_Sphere);

	///////////////////////////////////////////////////////////////////////
	// Tab Movement - Group General
	ePEStartPosType eVelShape = mpEmitter->GetStartVelType();
	mpInpVelType->SetValue(eVelShape, false);

	eParticleEmitterCoordSystem eCoordSystem = mpEmitter->GetCoordSystem();
	mpInpCoordSys->SetValue(eCoordSystem, false);
	mpInpUseDir->SetValue(mpEmitter->GetUsesDirection(), false);
	mpInpUseDir->SetEnabled(eCoordSystem == eParticleEmitterCoordSystem_World);
	///////////////////////////////////////////////////////////////////////
	// Tab Movement - Group Gravity
	ePEGravityType eGravityType = mpEmitter->GetGravityType();

	mpInpGravType->SetValue(mpEmitter->GetGravityType(), false);
	mpInpGravAcc->SetValue(mpEmitter->GetGravityAcc(), false);
	
	mpInpGravAcc->SetEnabled(true);

	if (eGravityType == ePEGravityType_None)
	{
		mpInpGravAcc->SetEnabled(false);
	}
	else if (eGravityType == ePEGravityType_Center)
	{
		mpInpGravAcc->GetInputWidget(0)->SetEnabled(false);
		mpInpGravAcc->GetInputWidget(2)->SetEnabled(false);
	}

	///////////////////////////////////////////////////////////////////////
	// Tab Movement - Group Box Vel
	mpInpMinVel->SetValue(mpEmitter->GetMinStartVel(), false);
	mpInpMaxVel->SetValue(mpEmitter->GetMaxStartVel(), false);
	mpInpMaxVel->GetInputWidget()->GetParent()->GetParent()->SetEnabled(eVelShape == ePEStartPosType_Box);

	///////////////////////////////////////////////////////////////////////
	// Tab Movement - Group Sphere Vel
	mpInpSphVelMinAng->SetValue(mpEmitter->GetMinStartVelAngles(), false);
	mpInpSphVelMaxAng->SetValue(mpEmitter->GetMaxStartVelAngles(), false);
	mpInpSphVelSpeed->SetValue(cVector2f(mpEmitter->GetMinStartVelSpeed(), mpEmitter->GetMaxStartVelSpeed()), false);
	mpInpSphVelSpeed->GetInputWidget()->GetParent()->GetParent()->SetEnabled(eVelShape == ePEStartPosType_Sphere);

	///////////////////////////////////////////////////////////////////////
	// Tab Movement - Group Acceleration
	mpInpMinAcc->SetValue(mpEmitter->GetMinStartAcc(), false);
	mpInpMaxAcc->SetValue(mpEmitter->GetMaxStartAcc(), false);
	mpInpSpeedMul->SetValue(cVector2f(mpEmitter->GetMinSpeedMultiply(), mpEmitter->GetMaxSpeedMultiply()), false);
	mpInpMaxSpeed->SetValue(cVector2f(mpEmitter->GetMinVelMaximum(), mpEmitter->GetMaxVelMaximum()),false);

	///////////////////////////////////////////////////////////////////////
	// Tab Rendering - Group General
	mpInpDrawType->SetValue(mpEmitter->GetDrawType(),false);
	mpInpMulRGBWithAlpha->SetValue(mpEmitter->GetMultiplyRGBWithAlpha(),false);
	mpInpDisableAffectedByLights->SetValue(!mpEmitter->GetAffectedByLightLevel(), false);

	///////////////////////////////////////////////////////////////////////
	// Tab Rendering - Group Size
	mpInpMinSize->SetValue(mpEmitter->GetMinStartSize(), false);
	mpInpMaxSize->SetValue(mpEmitter->GetMaxStartSize(), false);

	///////////////////////////////////////////////////////////////////////
	// Tab Rendering - Group Size Fading
	mpInpStartRelSize->SetValue(mpEmitter->GetStartRelSize(), false);
	mpInpMiddleRelSizeStart->SetValue(mpEmitter->GetMiddleRelSizeTime(), false);
	mpInpMiddleRelSize->SetValue(mpEmitter->GetMiddleRelSize(), false);
	mpInpMiddleRelSizeLength->SetValue(mpEmitter->GetMiddleRelSizeLength(), false);
	mpInpEndRelSize->SetValue(mpEmitter->GetEndRelSize(), false);

	///////////////////////////////////////////////////////////////////////
	// Tab Color - Group General
	mpInpMinCol->SetValue(mpEmitter->GetMinStartColor(), false);
	mpInpMaxCol->SetValue(mpEmitter->GetMaxStartColor(), false);

	///////////////////////////////////////////////////////////////////////
	// Tab Color - Group Fading
	mpInpStartRelCol->SetValue(mpEmitter->GetStartRelColor(), false);
	mpInpMiddleRelColStart->SetValue(mpEmitter->GetMiddleRelColorTime(), false);
	mpInpMiddleRelCol->SetValue(mpEmitter->GetMiddleRelColor(), false);
	mpInpMiddleRelColLength->SetValue(mpEmitter->GetMiddleRelColorLength(),false);
	mpInpEndRelCol->SetValue(mpEmitter->GetEndRelColor(), false);

	///////////////////////////////////////////////////////////////////////
	// Tab Life - Group Life
	mpInpLifeSpan->SetValue(cVector2f(mpEmitter->GetMinLifeSpan(), mpEmitter->GetMaxLifeSpan()), false);

	///////////////////////////////////////////////////////////////////////
	// Tab Life - Group Death
	//mpInpDeathType->SetValue(mpEmitter->GetDeathType(), false);
	mpInpDeathPS->SetValue(cString::To16Char(mpEmitter->GetDeathPS()), false);

	///////////////////////////////////////////////////////////////////////
	// Tab Life - Group Life
	mpInpLifeSpan->SetValue(cVector2f(mpEmitter->GetMinLifeSpan(), mpEmitter->GetMaxLifeSpan()), false);

	///////////////////////////////////////////////////////////////////////
	// Tab Life - Group Death
	//mpInpDeathType->SetValue(mpEmitter->GetDeathType(), false);
	mpInpDeathPS->SetValue(cString::To16Char(mpEmitter->GetDeathPS()), false);

	///////////////////////////////////////////////////////////////////////
	// Tab Material - Group Material
	tWString sMat = cString::To16Char(mpEmitter->GetMaterial());

	mpInpMaterial->SetValue(sMat, false);

	mpInpNumFiles->SetValue((float)mpEmitter->GetNumFiles(), false);
	mpInpNumFiles->SetEnabled(sMat != _W(""));

	mpInpAnimLen->SetValue(mpEmitter->GetAnimLength(), false);
	mpInpAnimLen->SetEnabled(sMat != _W(""));

	///////////////////////////////////////////////////////////////////////
	// Tab Material - Group Sub Division
	const cVector2f vSubDiv = mpEmitter->GetSubDivAmount();

	mpInpSubDAmount->SetValue(vSubDiv, false);
	mpInpSubDType->SetValue(mpEmitter->GetSubDivisionType(), false);
	mpInpSubDType->SetEnabled((vSubDiv.x > 1) || (vSubDiv.y > 1));

	///////////////////////////////////////////////////////////////////////
	// Tab Rotation - Group General
	const bool bSpin = mpEmitter->GetUsePartSpin();

	mpInpUsePartSpin->SetValue(bSpin, false);
	mpInpSpinType->SetValue(mpEmitter->GetPartSpinType(), false);
	mpInpSpinVelRange->SetValue(cVector2f(mpEmitter->GetMinSpinRange(), mpEmitter->GetMaxSpinRange()), false);
	mpInpSpinType->SetEnabled(bSpin);
	mpInpSpinVelRange->SetEnabled(bSpin);

	//--
	const bool bRev = mpEmitter->GetUseRevolution();

	mpInpUseRev->SetValue(bRev, false);
	mpInpMinRevVel->SetValue(mpEmitter->GetMinRevVel(), false);
	mpInpMaxRevVel->SetValue(mpEmitter->GetMaxRevVel(), false);

	mpInpMinRevVel->SetEnabled(bRev);
	mpInpMaxRevVel->SetEnabled(bRev);

	///////////////////////////////////////////////////////////////////////
	// Tab Collision - Group General
	const bool bCollides = mpEmitter->GetCollides();

	mpInpUseCollision->SetValue(bCollides, false);
	mpInpUpdateRate->SetValue((float)mpEmitter->GetCollisionUpdateRate(), false);
	mpInpMaxCollisions->SetValue(cVector2f(mpEmitter->GetMinCollisionMax(), mpEmitter->GetMaxCollisionMax()), false);
	mpInpBounceAmount->SetValue(cVector2f(mpEmitter->GetMinBounceAmount(), mpEmitter->GetMaxBounceAmount()), false);

	mpInpUpdateRate->SetEnabled(bCollides);
	mpInpMaxCollisions->SetEnabled(bCollides);
	mpInpBounceAmount->SetEnabled(bCollides);
}

//-------------------------------------------------------------


bool cParticleEditorWindowEmitterParams::WindowSpecificInputCallback(iEditorInput* apInput)
{
	if(mpEmitter==NULL) return false;

	///////////////////////////////////////////////////////////////////////
	// Tab General - Group General
	if(apInput==mpInpName)
	{
		mpEmitter->SetName(cString::To8Char(apInput->GetValue()));
		((cParticleEditorWorld*)mpEditor->GetEditorWorld())->SetEmittersUpdated(true);
	}

	else if(apInput==mpInpMaxParticles)
		mpEmitter->SetMaxParticleNum((int)mpInpMaxParticles->GetValue());

	else if(apInput==mpInpParticlesPerSec)
		mpEmitter->SetParticlesPerSecond(mpInpParticlesPerSec->GetValue());

	else if(apInput==mpInpStartTimeOffset)
		mpEmitter->SetStartTimeOffset(mpInpStartTimeOffset->GetValue());

	else if(apInput==mpInpRespawn)
		mpEmitter->SetRespawn(mpInpRespawn->GetValue());

	else if(apInput==mpInpWarmUpTime)
		mpEmitter->SetWarmUpTime(mpInpWarmUpTime->GetValue());

	else if(apInput==mpInpWarmUpStepsPerSec)
		mpEmitter->SetWarmUpStepsPerSec((int)mpInpWarmUpStepsPerSec->GetValue());

	else if(apInput==mpInpLength)
	{
		mpEmitter->SetMinPauseLength(mpInpLength->GetValue().x);
		mpEmitter->SetMaxPauseLength(mpInpLength->GetValue().y);
	}

	else if(apInput==mpInpInterval)
	{
		mpEmitter->SetMinPauseInterval(mpInpInterval->GetValue().x);
		mpEmitter->SetMaxPauseInterval(mpInpInterval->GetValue().y);
	}

	else if(apInput==this->mpInpOffsetPos)
	{
		mpEmitter->SetPosOffset(mpInpOffsetPos->GetValue());
	}

	else if(apInput==mpInpOffsetAng)
		mpEmitter->SetAngleOffset(mpInpOffsetAng->GetValue());


	///////////////////////////////////////////////////////////////////////
	// Tab Rendering
	// General 
	else if(apInput==mpInpDrawType)
		mpEmitter->SetDrawType((eEditorParticleEmitterType)mpInpDrawType->GetValue());

	else if(apInput==mpInpMulRGBWithAlpha)
		mpEmitter->SetMultiplyRGBWithAlpha(mpInpMulRGBWithAlpha->GetValue());

	else if (apInput == mpInpDisableAffectedByLights)
		mpEmitter->SetAffectedByLightLevel(!mpInpDisableAffectedByLights->GetValue());

	// Size
	else if(apInput==mpInpMinSize)
		mpEmitter->SetMinStartSize(mpInpMinSize->GetValue());
	else if(apInput==mpInpMaxSize)
		mpEmitter->SetMaxStartSize(mpInpMaxSize->GetValue());

	// Size fading
	else if(apInput==mpInpStartRelSize)
		mpEmitter->SetStartRelSize(mpInpStartRelSize->GetValue());

	else if(apInput==mpInpMiddleRelSizeStart)
		mpEmitter->SetMiddleRelSizeTime(mpInpMiddleRelSizeStart->GetValue());

	else if(apInput==mpInpMiddleRelSize)
		mpEmitter->SetMiddleRelSize(mpInpMiddleRelSize->GetValue());

	else if(apInput==this->mpInpMiddleRelSizeLength)
		mpEmitter->SetMiddleRelSizeLength(mpInpMiddleRelSizeLength->GetValue());

	else if(apInput==mpInpEndRelSize)
		mpEmitter->SetEndRelSize(mpInpEndRelSize->GetValue());

	///////////////////////////////////////////////////////////////////////
	// Tab Collision - Group Pause
	else if(apInput==mpInpUseCollision)
		mpEmitter->SetCollides(mpInpUseCollision->GetValue());

	else if(apInput==mpInpUpdateRate)
		mpEmitter->SetCollisionUpdateRate((int)mpInpUpdateRate->GetValue());

	else if(apInput==mpInpMaxCollisions)
	{
		cVector2f vTemp = mpInpMaxCollisions->GetValue();
		mpEmitter->SetMinCollisionMax(vTemp.x);
		mpEmitter->SetMaxCollisionMax(vTemp.y);
	}

	else if(apInput==mpInpBounceAmount)
	{
		cVector2f vTemp = mpInpBounceAmount->GetValue();
		mpEmitter->SetMinBounceAmount(vTemp.x);
		mpEmitter->SetMaxBounceAmount(vTemp.y);
	}

	///////////////////////////////////////////////////////////////////////
	// Tab Rotation
	else if(apInput==mpInpUsePartSpin)
		mpEmitter->SetUsePartSpin(mpInpUsePartSpin->GetValue());

	else if(apInput==mpInpSpinType)
		mpEmitter->SetPartSpinType((ePEPartSpinType)mpInpSpinType->GetValue());

	else if(apInput==mpInpSpinVelRange)
	{
		cVector2f vTemp = mpInpSpinVelRange->GetValue();
		mpEmitter->SetMinSpinRange(vTemp.x);
		mpEmitter->SetMaxSpinRange(vTemp.y);
	}
	else if(apInput==mpInpUseRev)
		mpEmitter->SetUseRevolution(mpInpUseRev->GetValue());

	else if(apInput==mpInpMinRevVel)
		mpEmitter->SetMinRevVel(mpInpMinRevVel->GetValue());

	else if(apInput==mpInpMaxRevVel)
		mpEmitter->SetMaxRevVel(mpInpMaxRevVel->GetValue());
	

	///////////////////////////////////////////////////////////////////////
	// Tab Start
	else if(apInput==mpInpStartType)
		mpEmitter->SetStartPosType((ePEStartPosType)mpInpStartType->GetValue());

	else if(apInput==this->mpInpBoxStartMinPos)
		mpEmitter->SetMinStartPos(mpInpBoxStartMinPos->GetValue());

	else if(apInput==mpInpBoxStartMaxPos)
		mpEmitter->SetMaxStartPos(mpInpBoxStartMaxPos->GetValue());

	else if(apInput==mpInpSphStartMinAng)
		mpEmitter->SetMinStartAngles(mpInpSphStartMinAng->GetValue());

	else if(apInput==mpInpSphStartMaxAng)
		mpEmitter->SetMaxStartAngles(mpInpSphStartMaxAng->GetValue());

	else if(apInput==this->mpInpSphStartRadius)
	{
		cVector2f vTemp = mpInpSphStartRadius->GetValue();
		mpEmitter->SetMinStartRadius(vTemp.x);
		mpEmitter->SetMaxStartRadius(vTemp.y);
	}

	///////////////////////////////////////////////////////////////////////
	// Tab Color
	else if(apInput==this->mpInpMinCol)
		mpEmitter->SetMinStartColor(mpInpMinCol->GetValue());

	else if(apInput==this->mpInpMaxCol)
		mpEmitter->SetMaxStartColor(mpInpMaxCol->GetValue());

	else if(apInput==this->mpInpStartRelCol)
		mpEmitter->SetStartRelColor(mpInpStartRelCol->GetValue());

	else if(apInput==mpInpMiddleRelCol)
		mpEmitter->SetMiddleRelColor(mpInpMiddleRelCol->GetValue());

	else if(apInput==mpInpEndRelCol)
		mpEmitter->SetEndRelColor(mpInpEndRelCol->GetValue());

	else if(apInput==mpInpMiddleRelColStart)
		mpEmitter->SetMiddleRelColorTime(mpInpMiddleRelColStart->GetValue());

	else if(apInput==mpInpMiddleRelColLength)
		mpEmitter->SetMiddleRelColorLength(mpInpMiddleRelColLength->GetValue());

	///////////////////////////////////////////////////////////////////////
	// Tab Movement
	else if(apInput==mpInpVelType)
		mpEmitter->SetStartVelType((ePEStartPosType)mpInpVelType->GetValue());

	else if(apInput==mpInpCoordSys)
		mpEmitter->SetCoordSystem((eParticleEmitterCoordSystem)mpInpCoordSys->GetValue());

	else if(apInput==mpInpUseDir)
		mpEmitter->SetUsesDirection(mpInpUseDir->GetValue());

	else if(apInput==mpInpGravType)
		mpEmitter->SetGravityType((ePEGravityType)mpInpGravType->GetValue());

	else if(apInput==mpInpGravAcc)
		mpEmitter->SetGravityAcc(mpInpGravAcc->GetValue());

	else if(apInput==mpInpMinVel)
		mpEmitter->SetMinStartVel(mpInpMinVel->GetValue());

	else if(apInput==mpInpMaxVel)
		mpEmitter->SetMaxStartVel(mpInpMaxVel->GetValue());

	else if(apInput==mpInpSphVelMinAng)
		mpEmitter->SetMinStartVelAngles(mpInpSphVelMinAng->GetValue());

	else if(apInput==mpInpSphVelMaxAng)
		mpEmitter->SetMaxStartVelAngles(mpInpSphVelMaxAng->GetValue());

	else if(apInput==mpInpSphVelSpeed)
	{
		cVector2f vTemp = mpInpSphVelSpeed->GetValue();
		mpEmitter->SetMinStartVelSpeed(vTemp.x);
		mpEmitter->SetMaxStartVelSpeed(vTemp.y);
	}

	else if(apInput==mpInpMinAcc)
		mpEmitter->SetMinStartAcc(mpInpMinAcc->GetValue());

	else if(apInput==mpInpMaxAcc)
		mpEmitter->SetMaxStartAcc(mpInpMaxAcc->GetValue());

	else if(apInput==mpInpSpeedMul)
	{
		cVector2f vTemp = mpInpSpeedMul->GetValue();
		mpEmitter->SetMinSpeedMultiply(vTemp.x);
		mpEmitter->SetMaxSpeedMultiply(vTemp.y);
	}

	else if(apInput==mpInpMaxSpeed)
	{
		cVector2f vTemp = mpInpMaxSpeed->GetValue();
		mpEmitter->SetMinVelMaximum(vTemp.x);
		mpEmitter->SetMaxVelMaximum(vTemp.y);
	}

    ///////////////////////////////////////////////////////////////////////
	// Tab Life
	else if(apInput==mpInpLifeSpan)
	{
		cVector2f vTemp = mpInpLifeSpan->GetValue();
		mpEmitter->SetMinLifeSpan(vTemp.x);
		mpEmitter->SetMaxLifeSpan(vTemp.y);
	}

	/*else if(apInput==mpInpDeathType)
		mpEmitter->SetDeathType((ePEDeathType)mpInpDeathType->GetValue());*/

	else if(apInput==mpInpDeathPS)
		mpEmitter->SetDeathPS(cString::To8Char(mpInpDeathPS->GetValue()));

	///////////////////////////////////////////////////////////////////////
	// Tab Material
	else if(apInput==mpInpMaterial)
		mpEmitter->SetMaterial(cString::To8Char(mpInpMaterial->GetValue()));

	else if(apInput==mpInpNumFiles)
		mpEmitter->SetNumFiles((int)mpInpNumFiles->GetValue());

	else if(apInput==mpInpAnimLen)
		mpEmitter->SetAnimLength(mpInpAnimLen->GetValue());

	else if(apInput==mpInpSubDAmount)
		mpEmitter->SetSubDivAmount(mpInpSubDAmount->GetValue());

	else if(apInput==mpInpSubDType)
		mpEmitter->SetSubDivisionType((ePESubDivType)mpInpSubDType->GetValue());



	mpEditor->SetLayoutNeedsUpdate(true);
	///////////////////////////////////////////////////////
	// Update particle system after setting values
	((cParticleEditorWorld*)mpEditor->GetEditorWorld())->UpdateParticleSystem();

	return true;
}

//-------------------------------------------------------------
