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

#include "LevelEditorWindowLevelSettings.h"
#include "LevelEditorActions.h"
#include "../common/EditorWorld.h"
#include "../common/EntityWrapperDecal.h"
#include "../common/EditorAction.h"
#include "../common/EditorHelper.h"

//---------------------------------------------------------------------------------

cLevelEditorWindowLevelSettings::cLevelEditorWindowLevelSettings(iEditorBase* apEditor) : iEditorWindowPopUp(apEditor, 
																											"LevelSettings", 
																											true, 
																											false, 
																											true, 
																											cVector2f(-1))
{	

}

cLevelEditorWindowLevelSettings::~cLevelEditorWindowLevelSettings()
{
}

//---------------------------------------------------------------------------------

void cLevelEditorWindowLevelSettings::OnUpdate(float afTimeStep)
{
	iEditorWorld* pWorld = mpEditor->GetEditorWorld();

	////////////////////////////////////////////////////////
	// SkyBox parameters
	mpInpSkyboxActive->SetValue(pWorld->GetSkyboxActive(), false);
	mpInpSkyboxTexture->SetValue(cString::To16Char(pWorld->GetSkyboxTexture()), false);
	mpInpSkyboxColor->SetValue(pWorld->GetSkyboxColor(), false);

	////////////////////////////////////////////////////////
	// Global Fog parameters
	mpInpFogActive->SetValue(pWorld->GetFogActive(), false);
	mpInpFogCulling->SetValue(pWorld->GetFogCulling(), false);
	mpInpFogStart->SetValue(pWorld->GetFogStart(), false);
	mpInpFogEnd->SetValue(pWorld->GetFogEnd(), false);
	mpInpFogFallOffExp->SetValue(pWorld->GetFogFalloffExp(), false);
	mpInpFogColor->SetValue(pWorld->GetFogColor(), false);

	////////////////////////////////////////////////////////
	// Color Balance parameters
	mpInpColorBalanceTexture->SetValue(cString::To16Char(pWorld->GetColorBalanceTexture()), false);
	mpInpColorBalanceStrength->SetValue(pWorld->GetColorBalanceStrength(), false);

	////////////////////////////////////////////////////////
	// Global Decal parameters
	mpInpGlobalMaxDecalTris->SetValue((float)cEntityWrapperTypeDecal::GetGlobalMaxTriangles(), false);
}

//---------------------------------------------------------------------------------

void cLevelEditorWindowLevelSettings::OnInitLayout()
{
	////////////////////////////////////////////////////////
	// Window
	const float fPadding = mpEditor->GetUserInterfacePadding();
	iEditorWindowPopUp::OnInitLayout();
	mpWindow->SetText(_W("Level Settings"));

	cVector2f vLvlSetSize = cVector2f(600, 300);
	vLvlSetSize.x *= mpEditor->GetUserInterfaceScale();
	vLvlSetSize.y *= mpEditor->GetUserInterfaceScale();
	mpWindow->SetSize(vLvlSetSize);

	cWidgetTabFrame* pTabFrame = mpSet->CreateWidgetTabFrame(cVector3f(fPadding * 2, fPadding * 3, 0.5f), mpWindow->GetSize() - cVector2f(fPadding * 4, fPadding * 6), _W(""), mpWindow);
	cVector2f vTabFrameSize = pTabFrame->GetSize();

	////////////////////////////////////////////////////////
	// Input
	const cVector2f vTabSize = cVector2f((vTabFrameSize.x / 4) - fPadding, mpSkin->GetFont(eGuiSkinFont_Default)->mvSize.y*1.25f);
	const float fTabInputToPos = vTabFrameSize.x * (1.0f/3.0f);
	const float fInputWidth = vTabFrameSize.x - (fTabInputToPos+fPadding);
	cVector3f vPos = cVector3f(fPadding, fPadding,0.1f);
	 
	//////////////////////////
	// SkyBox Tab
	cWidgetTab* pTab = pTabFrame->AddTab(_W("SkyBox"));
	pTab->GetTabLabel()->SetSize(vTabSize);

	mpInpSkyboxActive = CreateInputBool(vPos, _W("Skybox Active"), "", pTab);
	vPos.y += mpInpSkyboxActive->GetSize().y + fPadding;

	mpInpSkyboxColor = CreateInputColorFrame(vPos, _W("Skybox Color"), "", pTab);
	vPos.y += mpInpSkyboxColor->GetSize().y + fPadding;

	mpInpSkyboxTexture = CreateInputFile(vPos, _W("Skybox Texture"), "", pTab, fInputWidth);
	mpInpSkyboxTexture->SetBrowserType(eEditorResourceType_Texture);
	mpInpSkyboxTexture->SetBrowserSubType(eEditorTextureResourceType_CubeMap);
	mpInpSkyboxTexture->SetLayoutStyle(eEditorInputLayoutStyle_RowLabelOnLeft);
	mpInpSkyboxTexture->UpdateLayout();
	cEditorHelper::TabInputToPos(mpInpSkyboxColor,	fTabInputToPos);
	cEditorHelper::TabInputToPos(mpInpSkyboxTexture,fTabInputToPos);

	//////////////////////////
	// Global Fog parameters tab
	pTab = pTabFrame->AddTab(_W("Global Fog"));
	pTab->GetTabLabel()->SetSize(vTabSize);
	vPos = cVector3f(fPadding, fPadding,0.1f);

	mpInpFogActive = CreateInputBool(vPos, _W("Fog Active"), "", pTab);
	vPos.y += mpInpFogActive->GetSize().y +fPadding;
	
	mpInpFogCulling = CreateInputBool(vPos, _W("Fog Culling"), "", pTab);
	vPos.y += mpInpFogCulling->GetSize().y + fPadding * 2;

	mpInpFogColor = CreateInputColorFrame(vPos, _W("Fog Color"), "", pTab);
	vPos.y += mpInpFogColor->GetSize().y + fPadding;

	mpInpFogStart = CreateInputNumber(vPos, _W("Fog Start"), "", pTab, fInputWidth, 1);
	mpInpFogStart->SetLayoutStyle(eEditorInputLayoutStyle_RowLabelOnLeft);
	mpInpFogStart->UpdateLayout();
	vPos.y += mpInpFogStart->GetSize().y + fPadding;

	mpInpFogEnd = CreateInputNumber(vPos, _W("Fog End"), "", pTab, fInputWidth, 1);
	mpInpFogEnd->SetLayoutStyle(eEditorInputLayoutStyle_RowLabelOnLeft);
	mpInpFogEnd->UpdateLayout();
	vPos.y += mpInpFogEnd->GetSize().y + fPadding;

	mpInpFogFallOffExp = CreateInputNumber(vPos, _W("Fog Exponent"), "", pTab, fInputWidth, 0.1f);
	mpInpFogFallOffExp->SetLayoutStyle(eEditorInputLayoutStyle_RowLabelOnLeft);
	mpInpFogFallOffExp->UpdateLayout();

	cEditorHelper::TabInputToPos(mpInpFogColor,		fTabInputToPos);
	cEditorHelper::TabInputToPos(mpInpFogStart,		fTabInputToPos);
	cEditorHelper::TabInputToPos(mpInpFogEnd,		fTabInputToPos);
	cEditorHelper::TabInputToPos(mpInpFogFallOffExp,fTabInputToPos);


	//////////////////////////
	// Color Balance tab
	pTab = pTabFrame->AddTab(_W("Color Balance"));
	pTab->GetTabLabel()->SetSize(vTabSize);

	vPos = cVector3f(fPadding, fPadding, 0.1f);

	mpInpColorBalanceTexture = CreateInputFile(vPos, _W("Texture"), "", pTab, fInputWidth);

	mpInpColorBalanceTexture->SetBrowserType(eEditorResourceType_Texture);
	mpInpColorBalanceTexture->SetBrowserSubType(eEditorTextureResourceType_1D);
	mpInpColorBalanceTexture->SetLayoutStyle(eEditorInputLayoutStyle_RowLabelOnLeft);

	mpInpColorBalanceTexture->UpdateLayout();

	vPos.y += mpInpColorBalanceTexture->GetSize().y + fPadding;

	mpInpColorBalanceStrength = CreateInputNumber(vPos, _W("Strength"), "", pTab, fInputWidth, 0.1f);

	mpInpColorBalanceStrength->SetDecimals(2);
	mpInpColorBalanceStrength->SetLowerBound(true, 0.0f);
	mpInpColorBalanceStrength->SetUpperBound(true, 1.0f);

	mpInpColorBalanceStrength->SetLayoutStyle(eEditorInputLayoutStyle_RowLabelOnLeft);

	mpInpColorBalanceStrength->UpdateLayout();

	cEditorHelper::TabInputToPos(mpInpColorBalanceTexture,fTabInputToPos);
	cEditorHelper::TabInputToPos(mpInpColorBalanceStrength,fTabInputToPos);

	//////////////////////////
	// Global decal parameters tab
	pTab = pTabFrame->AddTab(_W("Decals"));
	pTab->GetTabLabel()->SetSize(vTabSize);
	vPos = cVector3f(vTabFrameSize.x*0.5f - fInputWidth * 0.5f, fPadding,0.1f);

	mpInpGlobalMaxDecalTris = CreateInputNumber(vPos, _W("Global Max Triangles per Decal"), "", pTab, fInputWidth, 10.0f);
	mpInpGlobalMaxDecalTris->SetLowerBound(true, 0.0f);
	vPos.y += mpInpGlobalMaxDecalTris->GetSize().y + fPadding;
	
	mpBResetDecals = mpSet->CreateWidgetButton(vPos, cVector2f(fInputWidth,mpInpGlobalMaxDecalTris->GetSize().y), _W("Re-apply Decals"), pTab);
	mpBResetDecals->AddCallback(eGuiMessage_ButtonPressed, this, kGuiCallback(ResetDecals));
}

//---------------------------------------------------------------------------------

void cLevelEditorWindowLevelSettings::OnSetActive(bool abX)
{
	iEditorWindowPopUp::OnSetActive(abX);

	if(abX)
		OnUpdate(0);
}

//---------------------------------------------------------------------------------

bool cLevelEditorWindowLevelSettings::WindowSpecificInputCallback(iEditorInput* apInput)
{
	iEditorWorld* pWorld = mpEditor->GetEditorWorld();
	iEditorAction* pAction = NULL;

	if(apInput==mpInpSkyboxActive)
		pAction = hplNew(cLevelEditorActionSetSkyboxActive,(pWorld, mpInpSkyboxActive->GetValue()));
	else if(apInput==mpInpSkyboxTexture)
		pAction = hplNew(cLevelEditorActionSetSkyboxTexture,(pWorld, cString::To8Char(mpInpSkyboxTexture->GetValue())));
	else if(apInput==mpInpSkyboxColor)
		pAction = hplNew(cLevelEditorActionSetSkyboxColor,(pWorld, mpInpSkyboxColor->GetValue()));

	else if(apInput==mpInpFogActive)
		pAction = hplNew(cLevelEditorActionSetFogBoolProperty,(pWorld, eFogBoolProp_Active, mpInpFogActive->GetValue()));
	else if(apInput==mpInpFogCulling)
		pAction = hplNew(cLevelEditorActionSetFogBoolProperty,(pWorld, eFogBoolProp_Culling, mpInpFogCulling->GetValue()));
	else if(apInput==mpInpFogStart)
		pAction = hplNew(cLevelEditorActionSetFogFloatProperty,(pWorld, eFogFloatProp_Start, mpInpFogStart->GetValue()));
	else if(apInput==mpInpFogEnd)
		pAction = hplNew(cLevelEditorActionSetFogFloatProperty,(pWorld, eFogFloatProp_End, mpInpFogEnd->GetValue()));
	else if(apInput==mpInpFogFallOffExp)
		pAction = hplNew(cLevelEditorActionSetFogFloatProperty,(pWorld, eFogFloatProp_FalloffExp, mpInpFogFallOffExp->GetValue()));
	else if(apInput==mpInpFogColor)
		pAction = hplNew(cLevelEditorActionSetFogColor,(pWorld, mpInpFogColor->GetValue()));
	else if (apInput == mpInpColorBalanceTexture)
	{
		const tString sTexture = cString::To8Char(mpInpColorBalanceTexture->GetValue());
		float fStrength = mpInpColorBalanceStrength->GetValue();

		if (!sTexture.empty() && fStrength <= kEpsilonf)
		{
			fStrength = 1.0f;
			mpInpColorBalanceStrength->SetValue(fStrength, false);
		}

		pAction = hplNew(cLevelEditorActionSetColorBalance, (pWorld, sTexture, fStrength));
	}
	else if (apInput == mpInpColorBalanceStrength)
	{
		pAction = hplNew(cLevelEditorActionSetColorBalance,(pWorld,cString::To8Char(mpInpColorBalanceTexture->GetValue()),mpInpColorBalanceStrength->GetValue()));
	}
	else if(apInput==mpInpGlobalMaxDecalTris)
		cEntityWrapperTypeDecal::SetGlobalMaxTriangles((int)mpInpGlobalMaxDecalTris->GetValue());

	if(pAction)
		mpEditor->AddAction(pAction);

	return true;
}

//---------------------------------------------------------------------------------

bool cLevelEditorWindowLevelSettings::ResetDecals(iWidget* apWidget, const cGuiMessageData& aData)
{
	iEditorWorld* pWorld = mpEditor->GetEditorWorld();
	iEntityWrapperType* pDecalType = pWorld->GetEntityTypeByID(eEditorEntityType_Decal);
	iProp* pPropMaxTris = pDecalType->GetPropInt(eDecalInt_MaxTris);

	tIntList lstDecalIDs;

	////////////////////////////////////////////////
	// Filter decals from other entities
	const tEntityWrapperMap& mapEntities = pWorld->GetEntities();
	tEntityWrapperMap::const_iterator it = mapEntities.begin();
	for(;it!=mapEntities.end();++it)
	{
		iEntityWrapper* pEnt = it->second;
		if(pEnt->GetTypeID()!=eEditorEntityType_Decal)
			continue;

		lstDecalIDs.push_back(pEnt->GetID());
	}

	if(lstDecalIDs.empty())
		return true;

	iEditorAction* pAction = hplNew(cEditorActionObjectSetProperty<int>,(pWorld, lstDecalIDs, pPropMaxTris, -1)); 
	mpEditor->AddAction(pAction);

	return true;
}
kGuiCallbackDeclaredFuncEnd(cLevelEditorWindowLevelSettings, ResetDecals);

//---------------------------------------------------------------------------------
