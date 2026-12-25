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

#include "LuxPlayerState_DefaultBase.h"

#include "LuxPlayer.h"
#include "LuxMapHelper.h"
#include "LuxProp.h"
#include "LuxMoveState.h"
#include "LuxEffectRenderer.h"
#include "LuxInputHandler.h"

//-----------------------------------------------------------------------

/////////////////////////////////////////////////////////////////////////
// CONSTRUCTORS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

iLuxPlayerState_DefaultBase::iLuxPlayerState_DefaultBase(cLuxPlayer *apPlayer, eLuxPlayerState aType) : iLuxPlayerState(apPlayer, aType)
{
	mbCurrentEntityHasOutline = false;

	/////////////////////////////
	//Load crosshair gfx
	cGui *pGui = gpBase->mpEngine->GetGui();

	//Default
	mvFocusCrosshairGfx.resize(eLuxFocusCrosshair_LastEnum, NULL);
	mvFocusCrosshairGfx[eLuxFocusCrosshair_Grab]		= pGui->CreateGfxImage("hud"+gpBase->GetHudFolder()+"hud_crosshair_over_grab.tga",			eGuiMaterial_Alpha);
	mvFocusCrosshairGfx[eLuxFocusCrosshair_Push]		= pGui->CreateGfxImage("hud"+gpBase->GetHudFolder()+"hud_crosshair_over_push.tga",			eGuiMaterial_Alpha);
	mvFocusCrosshairGfx[eLuxFocusCrosshair_PushTwoHand]	= pGui->CreateGfxImage("hud"+gpBase->GetHudFolder()+"hud_crosshair_over_pushtwohand.tga",	eGuiMaterial_Alpha);
	mvFocusCrosshairGfx[eLuxFocusCrosshair_Ignite]		= pGui->CreateGfxImage("hud"+gpBase->GetHudFolder()+"hud_crosshair_over_ignite.tga",		eGuiMaterial_Alpha);
	mvFocusCrosshairGfx[eLuxFocusCrosshair_Pick]		= pGui->CreateGfxImage("hud"+gpBase->GetHudFolder()+"hud_crosshair_over_pick.tga",			eGuiMaterial_Alpha);
	mvFocusCrosshairGfx[eLuxFocusCrosshair_LevelDoor]	= pGui->CreateGfxImage("hud"+gpBase->GetHudFolder()+"hud_crosshair_over_leveldoor.tga",		eGuiMaterial_Alpha);
	mvFocusCrosshairGfx[eLuxFocusCrosshair_Ladder]		= pGui->CreateGfxImage("hud"+gpBase->GetHudFolder()+"hud_crosshair_over_ladder.tga",		eGuiMaterial_Alpha);
	mvFocusCrosshairGfx[eLuxFocusCrosshair_Item]		= NULL;

	//Offsets for Modern Crosshair Style
	mvModernFocusCrosshairOffset.resize(eLuxFocusCrosshair_LastEnum, cVector2f(0));
	mvModernFocusCrosshairOffset[eLuxFocusCrosshair_Grab]			= gpBase->mpGameCfg->GetVector2f("Player_Interaction", "GrabModernCrosshairOffset",			cVector2f(7,15));
	mvModernFocusCrosshairOffset[eLuxFocusCrosshair_Push]			= gpBase->mpGameCfg->GetVector2f("Player_Interaction", "PushModernCrosshairOffset",			cVector2f(19,0));
	mvModernFocusCrosshairOffset[eLuxFocusCrosshair_PushTwoHand]	= gpBase->mpGameCfg->GetVector2f("Player_Interaction", "PushTwoHandModernCrosshairOffset",	cVector2f(0));
	mvModernFocusCrosshairOffset[eLuxFocusCrosshair_Ignite]			= gpBase->mpGameCfg->GetVector2f("Player_Interaction", "IgniteModernCrosshairOffset",		cVector2f(0,13));
	mvModernFocusCrosshairOffset[eLuxFocusCrosshair_Pick]			= gpBase->mpGameCfg->GetVector2f("Player_Interaction", "PickModernCrosshairOffset",			cVector2f(23,2));
	mvModernFocusCrosshairOffset[eLuxFocusCrosshair_LevelDoor]		= gpBase->mpGameCfg->GetVector2f("Player_Interaction", "LevelDoorModernCrosshairOffset",	cVector2f(0,27));
	mvModernFocusCrosshairOffset[eLuxFocusCrosshair_Ladder]			= gpBase->mpGameCfg->GetVector2f("Player_Interaction", "LadderModernCrosshairOffset",		cVector2f(0,25));
	mvModernFocusCrosshairOffset[eLuxFocusCrosshair_Item]			= gpBase->mpGameCfg->GetVector2f("Player_Interaction", "ItemModernCrosshairOffset",			cVector2f(0,27));
}

//-----------------------------------------------------------------------

iLuxPlayerState_DefaultBase::~iLuxPlayerState_DefaultBase()
{
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// PUBLIC METHODS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

void iLuxPlayerState_DefaultBase::OnEnterState(eLuxPlayerState aPrevState)
{
	mpBodyInFocus = NULL;
	mpEntityInFocus = NULL;

    ImplementedOnEnterState(aPrevState);
}

//-----------------------------------------------------------------------

void iLuxPlayerState_DefaultBase::OnLeaveState(eLuxPlayerState aNewState)
{
	ImplementedOnLeaveState(aNewState);
}

//-----------------------------------------------------------------------

void iLuxPlayerState_DefaultBase::OnMapEnter(cLuxMap *apMap)
{
	
}

//-----------------------------------------------------------------------

void iLuxPlayerState_DefaultBase::OnMapLeave(cLuxMap *apMap)
{
	mpBodyInFocus = NULL;
	mpEntityInFocus = NULL;
}

//-----------------------------------------------------------------------

void iLuxPlayerState_DefaultBase::Update(float afTimeStep)
{
	/////////////////////////////////////////
	// Get the entity currently in focus
	cCamera* pCam = mpPlayer->GetCamera();

	gpBase->mpMapHelper->GetClosestEntity(	pCam->GetPosition(), pCam->GetForward(), 20.0f,
											&mfFocusDistance, &mpBodyInFocus, &mpEntityInFocus);
	mvFocusPos = pCam->GetPosition() + pCam->GetForward() * mfFocusDistance;

	/////////////////////////////////////////
	// Gamepad item look-at assistance
	UpdateItemLookAtTarget(pCam);

	//For other classes to use focused
	mpPlayer->SetEntityInFocus(mpEntityInFocus);
	mpPlayer->SetBodyInFocus(mpBodyInFocus);
	mpPlayer->SetCurrentFocusDistance(mfFocusDistance);

	if (mpEntityInFocus && CanInteractWithEntity())
		mpPlayer->SetFocusText(mpEntityInFocus->GetFocusText());
	else
		mpPlayer->SetFocusText(_W(""));

	//update implemented class
	ImplementedUpdate(afTimeStep);
}

void iLuxPlayerState_DefaultBase::PostUpdate(float afTimeStep)
{
	
}

//-----------------------------------------------------------------------

void iLuxPlayerState_DefaultBase::OnDraw(cGuiSet *apGuiSet ,float afFrameTime)
{
	if(mpEntityInFocus && CanInteractWithEntity())
	{
		mpEntityInFocus->InFocusDraw(apGuiSet, afFrameTime);
	}
}

//-----------------------------------------------------------------------

bool iLuxPlayerState_DefaultBase::OnDoAction(eLuxPlayerAction aAction,bool abPressed)
{
	if(mpPlayer->GetCurrentMoveStateData()->GetAllowsInteraction()==false) return true;

	////////////////////////////
	// Implemented
	if(ImplementedDoAction(aAction, abPressed)==false)
	{
		return false;
	}

	////////////////////////////
	// Interact
	if(aAction == eLuxPlayerAction_Interact)
	{
		// Pressed
		if(abPressed)
		{
			if(CanInteractWithEntity())
			{
				mpEntityInFocus->OnInteract(mpBodyInFocus,mvFocusPos);
				mpEntityInFocus->RunInteractCallbackFunc();
			}
			return false;
		}
	}
	

	return true;
}

//-----------------------------------------------------------------------

eLuxFocusCrosshair iLuxPlayerState_DefaultBase::GetFocusCrosshairType()
{
	if (mpEntityInFocus && mfFocusDistance < mpEntityInFocus->GetMaxFocusDistance())
	{
		eLuxFocusCrosshair crossHair = mpEntityInFocus->GetFocusCrosshair(mpBodyInFocus, mvFocusPos);

		if (mpEntityInFocus->GetInteractionDisabled())
			return eLuxFocusCrosshair_Default;

		if (crossHair == eLuxFocusCrosshair_LastEnum ||
			crossHair == eLuxFocusCrosshair_Default)
			return eLuxFocusCrosshair_Default;

		return crossHair;
	}

	return eLuxFocusCrosshair_Default;
}

//-----------------------------------------------------------------------

cGuiGfxElement* iLuxPlayerState_DefaultBase::GetCrosshair()
{
	eLuxFocusCrosshair crossHair = GetFocusCrosshairType();

	if (crossHair == eLuxFocusCrosshair_Default)
		return mpDefaultCrosshairGfx;

	if (mpPlayer->GetFocusIconStyle() == eLuxFocusIconStyle_Simple)
		return mpSimpleInteractCrosshairGfx;

	return mvFocusCrosshairGfx[crossHair];
}

//-----------------------------------------------------------------------

float iLuxPlayerState_DefaultBase::DrawDebug(cGuiSet* apSet, iFontData* apFont, cVector2f& avFontSize, cColor& aFontColor, float afStartY)
{
	tWString sBodyName = mpBodyInFocus ? cString::To16Char(mpBodyInFocus->GetName()) : _W("None");
	apSet->DrawFont(apFont, cVector3f(5*apSet->GetSkin()->GetScale(), afStartY,10), avFontSize, aFontColor,
		_W("Focus Body: %ls Dist: %f"), sBodyName.c_str(),mfFocusDistance);

	afStartY += avFontSize.y*1.05f;

	return afStartY;
}

//-----------------------------------------------------------------------


//////////////////////////////////////////////////////////////////////////
// PRIVATE METHODS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

void iLuxPlayerState_DefaultBase::UpdateItemLookAtTarget(cCamera* apCam)
{
	if (!gpBase->mpInputHandler->IsGamepadPresent() || gpBase->mpInputHandler->GetLastUserInputType() != eUserInputType_Gamepad || mpPlayer->GetCurrentState() != eLuxPlayerState_Normal)
	{
		mpPlayer->ClearAimAssistTarget();
		return;
	}

	cBoundingVolume searchBV;
	searchBV.SetSize(3.0f);
	searchBV.SetPosition(mpPlayer->GetCharacterBody()->GetCurrentBody()->GetBoundingVolume()->GetWorldCenter());

	cVector3f vTarget;

	if (gpBase->mpMapHelper->GetClosestPropAtCameraCenter(apCam, &searchBV, eLuxPropType_Item, 0.05f, 20.0f, &vTarget))
		mpPlayer->SetAimAssistTarget(vTarget);
	else
		mpPlayer->ClearAimAssistTarget();
}

//-----------------------------------------------------------------------

bool iLuxPlayerState_DefaultBase::CanInteractWithEntity()
{
	if(	mpEntityInFocus && mfFocusDistance < mpEntityInFocus->GetMaxFocusDistance() && 
		mpEntityInFocus->CanInteract(mpBodyInFocus) && mpEntityInFocus->GetInteractionDisabled()==false)
	{
		return true;
	}

	return false;
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// SAVE DATA STUFF
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

kBeginSerializeVirtual(iLuxPlayerState_DefaultBase_SaveData, iLuxPlayerState_SaveData)
kEndSerialize()

//-----------------------------------------------------------------------


void iLuxPlayerState_DefaultBase::SaveToSaveData(iLuxPlayerState_SaveData* apSaveData)
{
	///////////////////////
	// Init
	super_class::SaveToSaveData(apSaveData);
	iLuxPlayerState_DefaultBase_SaveData *pData = static_cast<iLuxPlayerState_DefaultBase_SaveData*>(apSaveData);


	///////////////////////
	// Save vars
}

//-----------------------------------------------------------------------

void iLuxPlayerState_DefaultBase::LoadFromSaveDataBeforeEnter(cLuxMap *apMap, iLuxPlayerState_SaveData* apSaveData)
{
	///////////////////////
	// Init
	super_class::LoadFromSaveDataBeforeEnter(apMap,apSaveData);
	iLuxPlayerState_DefaultBase_SaveData *pData = static_cast<iLuxPlayerState_DefaultBase_SaveData*>(apSaveData);

	///////////////////////
	// Load vars
}

//-----------------------------------------------------------------------

void iLuxPlayerState_DefaultBase::LoadFromSaveDataAfterEnter(cLuxMap *apMap, iLuxPlayerState_SaveData* apSaveData)
{
	///////////////////////
	// Init
	super_class::LoadFromSaveDataAfterEnter(apMap,apSaveData);
	iLuxPlayerState_DefaultBase_SaveData *pData = static_cast<iLuxPlayerState_DefaultBase_SaveData*>(apSaveData);

	///////////////////////
	// Load vars
}

//-----------------------------------------------------------------------


