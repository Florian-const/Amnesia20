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

#include "EditorWindowEntityEditBoxLight.h"

#include "EditorHelper.h"
#include "EditorWindowFactory.h"
#include "EditorWindowTextureBrowser.h"

#include "EntityWrapperLight.h"
#include "EntityWrapperLightSpot.h"
#include "EntityWrapperLightBox.h"

#include "EditorAction.h"

#include "EditorInput.h"

//------------------------------------------------------------

cEditorWindowEntityEditBoxLight::cEditorWindowEntityEditBoxLight(cEditorEditModeSelect* apEditMode, iEntityWrapperLight* apLight) : cEditorWindowEntityEditBox(apEditMode,apLight)
{
	mpLight = apLight;

	mpInpRadius = NULL;
	mpGroupShadows = NULL;
	mpInpFlickerSync = NULL;
	mpInpFlickerSyncCol=NULL;
	mpInpFlickerSyncRad=NULL;
	// Box Light specific
	mpComboBoxBlendFunc = NULL;
	mpLabelFadeDist = NULL;
	mpTextBoxFadeDist = NULL;
}

//------------------------------------------------------------

cEditorWindowEntityEditBoxLight::~cEditorWindowEntityEditBoxLight()
{
}

//------------------------------------------------------------

void cEditorWindowEntityEditBoxLight::Create()
{
	const float fPadding = mpEditor->GetUserInterfacePadding();
	const float fTabLabelWidth = (mpTabs->GetSize().x - (fPadding * 2)) / 3;
	////////////////////
	// General Tab
	mpTabGeneral = mpTabs->AddTab(_W("General"));
	mpTabGeneral->GetTabLabel()->SetSize(cVector2f(fTabLabelWidth, mpTabGeneral->GetTabLabel()->GetSize().y));

	AddPropertyName(mpTabGeneral);
	AddPropertyActive(mpTabGeneral);
	mpInpActive->SetLabel(_W("Visible"));
	mpInpActive->GetInputWidget()->SetToolTip(_W("Only affects visibility in the editor."));
	AddPropertyPosition(mpTabGeneral);
	AddPropertyFalloffMap(mpTabGeneral);
	AddPropertyGobo(mpTabGeneral);
	AddPropertyDiffuseColor(mpTabGeneral);

	////////////////////
	// Specific Tab
	cWidgetTab* pTab=NULL;
	switch(mpLight->GetLightType())
	{
	case eEditorEntityLightType_Box:
		pTab = mpTabs->AddTab(_W("Box"));
		AddPropertySetBox(pTab);
		break;
	case eEditorEntityLightType_Point:
		pTab = mpTabs->AddTab(_W("Point"));
		AddPropertySetPoint(pTab);
		break;
	case eEditorEntityLightType_Spot:
		pTab = mpTabs->AddTab(_W("Spot"));
		AddPropertySetSpot(pTab);
		break;
	default:
		break;
	}

	if (pTab)
		pTab->GetTabLabel()->SetSize(cVector2f(fTabLabelWidth, pTab->GetTabLabel()->GetSize().y));

	mpTabFlicker = mpTabs->AddTab(_W("Flicker"));
	mpTabFlicker->GetTabLabel()->SetSize(cVector2f(fTabLabelWidth, mpTabFlicker->GetTabLabel()->GetSize().y));
	
	AddPropertySetFlicker(mpTabFlicker);

	cVector3f vPos = cVector3f(fPadding, fPadding,0.1f);
	mpInpName->SetPosition(vPos);
	vPos.y += mpInpName->GetSize().y		+ fPadding;

	mpInpActive->SetPosition(vPos);
	vPos.y += mpInpActive->GetSize().y		+ fPadding;

	mpInpPosition->SetPosition(vPos);
	vPos.y += mpInpPosition->GetSize().y	+ fPadding;

	mpGroupGobo->SetPosition(vPos);
	vPos.y += mpGroupGobo->GetSize().y		+ fPadding;
	
	mpGroupFalloff->SetPosition(vPos);
	vPos.y += mpGroupFalloff->GetSize().y	+ fPadding;

	mpGroupDiffuse->SetPosition(vPos);
	vPos.y += mpGroupDiffuse->GetSize().y	+ fPadding;
}

//------------------------------------------------------------

void cEditorWindowEntityEditBoxLight::AddPropertyGobo(cWidgetTab *apParentTab)
{
	const float fTextInputWidthReserve = (mpEditor->GetUserInterfacePadding() * 2) + mpSkin->GetAttribute(eGuiSkinAttribute_SliderButtonSize).x;
	const float fInputWidth = mpTabGeneral->GetSize().x - fTextInputWidthReserve;
	const float fPadding = mpEditor->GetUserInterfacePadding();
	
	mpGroupGobo = mpSet->CreateWidgetDummy(0,apParentTab);

	cVector3f vPos = cVector3f(0,0,0.1f);

	mpInpGobo = CreateInputFile(vPos, _W("Gobo"), "", mpGroupGobo, fInputWidth);
	mpInpGobo->SetInitialPath(mpEditor->GetMainLookUpDir(eDir_Lights));
	mpInpGobo->SetBrowserType(eEditorResourceType_Texture);
	if(mpLight->GetLightType()==eEditorEntityLightType_Point)
		mpInpGobo->SetBrowserSubType(eEditorTextureResourceType_CubeMap);
	else
		mpInpGobo->SetBrowserSubType(eEditorTextureResourceType_2D);
	vPos.y += mpInpGobo->GetSize().y;

	mpInpGoboAnimMode = CreateInputEnum(vPos, _W("Gobo Animation Mode"), "", tWStringList(), mpGroupGobo, fInputWidth);
	mpInpGoboAnimMode->GetInputWidget()->SetToolTip(_W("If texture names are properly indexed (name_001.dds, name_002.dds) animation can be used.\nLoop: 1-2-3-4-5-1-2-3-4-5\nOscillate: 1-2-3-4-5-4-3-2-1"));
	mpInpGoboAnimMode->AddValue(_W("None"));
	mpInpGoboAnimMode->AddValue(_W("Loop"));;
	mpInpGoboAnimMode->AddValue(_W("Oscillate"));
	vPos.y += mpInpGoboAnimMode->GetSize().y;

    mpInpGoboAnimFrameTime = CreateInputNumber(vPos, _W("Gobo Animation Frame Time"), "", mpGroupGobo, fInputWidth, 0.1f);
	mpInpGoboAnimFrameTime->GetInputWidget()->SetToolTip(_W("Time, in seconds, for which each frame is displayed."));
}

//------------------------------------------------------------

void cEditorWindowEntityEditBoxLight::AddPropertyFalloffMap(cWidgetTab* apParentTab)
{
	const float fTextInputWidthReserve = (mpEditor->GetUserInterfacePadding() * 2) + mpSkin->GetAttribute(eGuiSkinAttribute_SliderButtonSize).x;
	const float fInputWidth = mpTabGeneral->GetSize().x - fTextInputWidthReserve;

	mpGroupFalloff = mpSet->CreateWidgetDummy(0,apParentTab);

	mpInpFalloffMap = CreateInputFile(cVector3f(0,0,0.1f), _W("Falloff Map"), "", mpGroupFalloff, fInputWidth);
	mpInpFalloffMap->SetInitialPath(mpEditor->GetMainLookUpDir(eDir_Lights));
	mpInpFalloffMap->SetBrowserSubType(eEditorTextureResourceType_1D);
}

//------------------------------------------------------------

void cEditorWindowEntityEditBoxLight::AddPropertyRadius(cWidgetTab* apParentTab)
{
	const float fTextInputWidthReserve = (mpEditor->GetUserInterfacePadding() * 2) + mpSkin->GetAttribute(eGuiSkinAttribute_SliderButtonSize).x;
	const float fInputWidth = mpTabGeneral->GetSize().x - fTextInputWidthReserve;

	mpGroupRadius = mpSet->CreateWidgetDummy(0,apParentTab);
	mpInpRadius = CreateInputNumber(cVector3f(0,0,0.1f), _W("Radius"), "", mpGroupRadius, fInputWidth, 0.5f);
}

//------------------------------------------------------------

void cEditorWindowEntityEditBoxLight::AddPropertyDiffuseColor(cWidgetTab* apParentTab)
{
	cColor col = mpLight->GetDiffuseColor();
	mpGroupDiffuse= mpSet->CreateWidgetDummy(0,apParentTab);
	mpInpDiffuse = CreateInputColorFrame(cVector3f(0,0,0.1f), _W("Color"), "", mpGroupDiffuse);
}

//------------------------------------------------------------

//------------------------------------------------------------

void cEditorWindowEntityEditBoxLight::AddPropertyCastShadows(cWidgetTab* apParentTab)
{
	const float fTextInputWidthReserve = (mpEditor->GetUserInterfacePadding() * 2) + mpSkin->GetAttribute(eGuiSkinAttribute_SliderButtonSize).x;
	const float fInputWidth = mpTabGeneral->GetSize().x - fTextInputWidthReserve;
	const float fPadding = mpEditor->GetUserInterfacePadding();

	mpGroupShadows = mpSet->CreateWidgetDummy(0, apParentTab);
	cVector3f vPos = cVector3f(0, 0, 0.1f);

	mpInpCastShadows = CreateInputBool(vPos, _W("Cast Shadows"), "", mpGroupShadows);
	vPos.y += mpInpCastShadows->GetSize().y + fPadding*0.5f;
	
	mpInpShadowAffectStatic = CreateInputBool(vPos, _W("Cast Shadows (Static)"), "", mpGroupShadows);
	vPos.y += mpInpShadowAffectStatic->GetSize().y + fPadding * 0.5f;

	mpInpShadowAffectDynamic = CreateInputBool(vPos, _W("Cast Shadows (Dynamic)"), "", mpGroupShadows);
	vPos.y += mpInpShadowAffectDynamic->GetSize().y + fPadding * 0.5f;

	mpInpShadowRes = CreateInputEnum(vPos, _W("Shadow Resolution"), "", tWStringList(), mpGroupShadows, fInputWidth);
	mpInpShadowRes->AddValue(_W("Low"));
	mpInpShadowRes->AddValue(_W("Medium"));
	mpInpShadowRes->AddValue(_W("High"));
	mpInpShadowRes->AddValue(_W("Ultra"));

	vPos.y += mpInpShadowRes->GetSize().y + fPadding*0.5f;

	mpInpShadowSoftness = CreateInputEnum(vPos, _W("Shadow Softness"), "", tWStringList(), mpGroupShadows, fInputWidth);
	mpInpShadowSoftness->AddValue(_W("None"));
	mpInpShadowSoftness->AddValue(_W("Low"));
	mpInpShadowSoftness->AddValue(_W("Medium"));
	mpInpShadowSoftness->AddValue(_W("High"));
	mpInpShadowSoftness->AddValue(_W("Ultra"));

	vPos.y += mpInpShadowSoftness->GetSize().y + fPadding*0.5f;
}

//------------------------------------------------------------

void cEditorWindowEntityEditBoxLight::AddPropertySetFlicker(cWidgetTab* apParentTab)
{
	const float fPadding = mpEditor->GetUserInterfacePadding();
	const float fTextInputWidthReserve = (mpEditor->GetUserInterfacePadding() * 2) + mpSkin->GetAttribute(eGuiSkinAttribute_SliderButtonSize).x;
	const float fInputWidth = apParentTab->GetSize().x - fTextInputWidthReserve;
	cVector3f vPos = cVector3f(fPadding, fPadding,0.1f);

	///////////////////////////////////////
	// Flicker Active
	mpInpFlickerActive = CreateInputBool(vPos, _W("Flicker Active"), "", apParentTab);
	vPos.y += mpInpFlickerActive->GetSize().y + fPadding * 2;
	
	///////////////////////////////////////
	// Synchronize Parameters
	mpInpFlickerSync = CreateInputString(vPos, _W("Sync. Light Name"), "", apParentTab, fInputWidth);
	mpInpFlickerSync->GetInputWidget()->SetToolTip(_W("Light name that becomes the master of the current light."));
	vPos.y += mpInpFlickerSync->GetSize().y + fPadding * 0.5f;
	
	mpInpFlickerSyncCol = CreateInputBool(vPos, _W("Sync. Use on Color"), "", apParentTab);
	mpInpFlickerSyncCol->GetInputWidget()->SetToolTip(_W("If true, current light inherits the color of the master light."));
	vPos.y += mpInpFlickerSyncCol->GetSize().y + fPadding * 0.5f;

	mpInpFlickerSyncRad = CreateInputBool(vPos, _W("Sync. Use on Radius"), "", apParentTab);
	mpInpFlickerSyncRad->GetInputWidget()->SetToolTip(_W("If true, current light inherits the radius of the master light."));
	vPos.y += mpInpFlickerSyncRad->GetSize().y + fPadding * 2;

	///////////////////////////////////////
	// On Parameters
	mpInpFlickerOnMinLength = CreateInputNumber(vPos, _W("ON Min. Time"), "", apParentTab, fInputWidth, 0.1f);
	mpInpFlickerOnMinLength->GetInputWidget()->SetToolTip(_W("Min. amount of time ON color is shown for."));
	mpInpFlickerOnMinLength->SetLowerBound(true, 0);
	vPos.y += mpInpFlickerOnMinLength->GetSize().y + fPadding * 0.5f;

	mpInpFlickerOnMaxLength = CreateInputNumber(vPos, _W("ON Max. Time"), "", apParentTab, fInputWidth, 0.1f);
	mpInpFlickerOnMaxLength->GetInputWidget()->SetToolTip(_W("Max. amount of time ON color is shown for."));
	mpInpFlickerOnMaxLength->SetLowerBound(true, 0);
	vPos.y += mpInpFlickerOnMinLength->GetSize().y + fPadding * 0.5f;

	mpInpFlickerFadeOnMinLength = CreateInputNumber(vPos, _W("ON Fade Min. time"), "", apParentTab, fInputWidth, 0.1f);
	mpInpFlickerFadeOnMinLength->GetInputWidget()->SetToolTip(_W("Min. amount of time to fade from ON to OFF color."));
	mpInpFlickerFadeOnMinLength->SetLowerBound(true, 0);
	vPos.y += mpInpFlickerFadeOnMinLength->GetSize().y + fPadding * 0.5f;

	mpInpFlickerFadeOnMaxLength = CreateInputNumber(vPos, _W("ON Fade Max. time"), "", apParentTab, fInputWidth, 0.1f);
	mpInpFlickerFadeOnMaxLength->GetInputWidget()->SetToolTip(_W("Max. amount of time to fade from ON to OFF color."));
	mpInpFlickerFadeOnMaxLength->SetLowerBound(true, 0);
	vPos.y += mpInpFlickerFadeOnMaxLength->GetSize().y + fPadding * 0.5f;

	mpInpFlickerOnSound = CreateInputFile(vPos, _W("ON Sound"), "", apParentTab, fInputWidth);
	mpInpFlickerOnSound->GetInputWidget()->SetToolTip(_W("Sound to play when ON color is shown."));
	mpInpFlickerOnSound->SetBrowserType(eEditorResourceType_Sound);
	mpInpFlickerOnSound->SetInitialPath(mpEditor->GetMainLookUpDir(eDir_Sounds));
	vPos.y += mpInpFlickerOnSound->GetSize().y + fPadding * 0.5f;

	mpInpFlickerOnPS = CreateInputFile(vPos, _W("ON Particle System"), "", apParentTab, fInputWidth);
	mpInpFlickerOnPS->GetInputWidget()->SetToolTip(_W("Particle System to create when ON color is shown."));
	mpInpFlickerOnPS->SetBrowserType(eEditorResourceType_ParticleSystem);
	mpInpFlickerOnPS->SetInitialPath(mpEditor->GetMainLookUpDir(eDir_Particles));
	vPos.y += mpInpFlickerOnPS->GetSize().y * 2;

	////////////////////////////////////////////
	// Off Parameters
	mpInpFlickerOffMinLength = CreateInputNumber(vPos, _W("OFF Min. time"), "", apParentTab, fInputWidth, 0.1f);
	mpInpFlickerOffMinLength->GetInputWidget()->SetToolTip(_W("Min. amount of time OFF color is shown for."));
	mpInpFlickerOffMinLength->SetLowerBound(true, 0);
	vPos.y += mpInpFlickerOffMinLength->GetSize().y + fPadding * 0.5f;

	mpInpFlickerOffMaxLength = CreateInputNumber(vPos, _W("OFF Max. time"), "", apParentTab, fInputWidth, 0.1f);
	mpInpFlickerOffMaxLength->GetInputWidget()->SetToolTip(_W("Max. amount of time OFF color is shown for."));
	mpInpFlickerOffMaxLength->SetLowerBound(true, 0);
	vPos.y += mpInpFlickerOffMinLength->GetSize().y + fPadding * 0.5f;

	mpInpFlickerFadeOffMinLength = CreateInputNumber(vPos, _W("OFF Fade Min. time"), "", apParentTab, fInputWidth, 0.1f);
	mpInpFlickerFadeOffMinLength->GetInputWidget()->SetToolTip(_W("Min. amount of time to fade from OFF to ON color."));
	mpInpFlickerFadeOffMinLength->SetLowerBound(true, 0);
	vPos.y += mpInpFlickerFadeOffMinLength->GetSize().y + fPadding * 0.5f;

	mpInpFlickerFadeOffMaxLength = CreateInputNumber(vPos, _W("OFF Fade Max. time"), "", apParentTab, fInputWidth, 0.1f);
	mpInpFlickerFadeOffMaxLength->GetInputWidget()->SetToolTip(_W("Max. amount of time to fade from OFF to ON color."));
	mpInpFlickerFadeOffMaxLength->SetLowerBound(true, 0);
	vPos.y += mpInpFlickerFadeOffMinLength->GetSize().y + fPadding * 0.5f;

	mpInpFlickerOffSound = CreateInputFile(vPos, _W("OFF Sound"), "", apParentTab, fInputWidth);
	mpInpFlickerOffSound->GetInputWidget()->SetToolTip(_W("Sound to play when OFF color is shown."));
	mpInpFlickerOffSound->SetBrowserType(eEditorResourceType_Sound);
	mpInpFlickerOffSound->SetInitialPath(mpEditor->GetMainLookUpDir(eDir_Sounds));
	vPos.y += mpInpFlickerOffSound->GetSize().y + fPadding * 0.5f;

	mpInpFlickerOffPS = CreateInputFile(vPos, _W("OFF Particle System"), "", apParentTab, fInputWidth);
	mpInpFlickerOffPS->GetInputWidget()->SetToolTip(_W("Particle System to create when OFF color is shown."));
	mpInpFlickerOffPS->SetBrowserType(eEditorResourceType_ParticleSystem);
	mpInpFlickerOffPS->SetInitialPath(mpEditor->GetMainLookUpDir(eDir_Particles));
	vPos.y += mpInpFlickerOffPS->GetSize().y + fPadding * 0.5f;

	mpInpFlickerOffRadius = CreateInputNumber(vPos, _W("OFF Radius"), "", apParentTab, fInputWidth, 0.1f);
	mpInpFlickerOffRadius->GetInputWidget()->SetToolTip(_W("Sets the OFF radius. ON radius is set in the Light tab."));
	vPos.y += mpInpFlickerOffRadius->GetSize().y + fPadding * 0.5f;

	mpInpFlickerOffColor = CreateInputColorFrame(vPos, _W("OFF Color"), "", apParentTab);
	mpInpFlickerOffColor->GetInputWidget()->SetToolTip(_W("Sets the OFF color. ON color is set in the General tab."));
	vPos.y += mpInpFlickerOffColor->GetSize().y + fPadding*2;
}

//------------------------------------------------------------

void cEditorWindowEntityEditBoxLight::AddPropertySetPoint(cWidgetTab* apParentTab)
{
	const float fPadding = mpEditor->GetUserInterfacePadding();
	AddPropertyRadius(apParentTab);
	mpGroupRadius->SetPosition(cVector3f(fPadding, fPadding, 0.1f));
}

//------------------------------------------------------------

void cEditorWindowEntityEditBoxLight::AddPropertySetBox(cWidgetTab* apParentTab)
{
	const float fPadding = mpEditor->GetUserInterfacePadding();
	const float fTextInputWidthReserve = (mpEditor->GetUserInterfacePadding() * 2) + mpSkin->GetAttribute(eGuiSkinAttribute_SliderButtonSize).x;
	const float fInputWidth = mpTabGeneral->GetSize().x - fTextInputWidthReserve;

	AddPropertyScale(apParentTab);
	mpInpScale->SetLabel(_W("Size"));

	cVector3f vPos = cVector3f(fPadding, fPadding,0.1f);
	mpInpScale->SetPosition(vPos);
	vPos.y += mpInpScale->GetSize().y + fPadding;

	mpLabelBlendFunc = mpSet->CreateWidgetLabel(vPos,0,_W("Blend Function"), apParentTab);
	vPos.y += mpSkin->GetFont(eGuiSkinFont_Default)->mvSize.y * 1.25f;

	mpComboBoxBlendFunc = mpSet->CreateWidgetComboBox(vPos,cVector2f(fInputWidth,25),_W(""),apParentTab);
	mpComboBoxBlendFunc->SetToolTip(_W("Controls how box lights interact at intersection."));
	mpComboBoxBlendFunc->AddItem(_W("Replace"));
	mpComboBoxBlendFunc->AddItem(_W("Add"));
	mpComboBoxBlendFunc->AddCallback(eGuiMessage_SelectionChange,this,kGuiCallback(InputCallback));
	vPos.y += mpComboBoxBlendFunc->GetSize().y + fPadding;

	mpLabelFadeDist = mpSet->CreateWidgetLabel(vPos, 0, _W("Fade Distance"), apParentTab);
	vPos.y += mpSkin->GetFont(eGuiSkinFont_Default)->mvSize.y * 1.25f;

	mpTextBoxFadeDist = mpSet->CreateWidgetTextBox(vPos, cVector2f(fInputWidth, 25), _W(""), apParentTab, eWidgetTextBoxInputType_Numeric, 0.1f);
	mpTextBoxFadeDist->SetToolTip(_W("Controls the fade size from center to the box's edges."));
	mpTextBoxFadeDist->AddCallback(eGuiMessage_TextBoxEnter, this, kGuiCallback(InputCallback));
	mpTextBoxFadeDist->SetLowerBound(true, 0.0f);
	mpTextBoxFadeDist->SetUpperBound(true, 1.0f);
}

//------------------------------------------------------------

void cEditorWindowEntityEditBoxLight::AddPropertySetSpot(cWidgetTab* apParentTab)
{
	const float fTextInputWidthReserve = (mpEditor->GetUserInterfacePadding() * 2) + mpSkin->GetAttribute(eGuiSkinAttribute_SliderButtonSize).x;
	const float fInputWidth = mpTabGeneral->GetSize().x - fTextInputWidthReserve;
	const float fPadding = mpEditor->GetUserInterfacePadding();

	cVector3f vPos = cVector3f(fPadding, fPadding,0.1f);
	AddPropertyRotation(apParentTab);
	mpInpRotation->SetPosition(vPos);
	
	vPos.y += mpInpRotation->GetSize().y + fPadding*0.5f;

	AddPropertyRadius(apParentTab);
	mpGroupRadius->SetPosition(vPos);
	mpInpRadius->SetLowerBound(true, 0.0f);
	mpInpRadius->SetUpperBound(true, 150.0f);
	vPos.y += mpGroupRadius->GetSize().y + fPadding*0.5f;

	AddPropertyCastShadows(apParentTab);
	mpGroupShadows->SetPosition(vPos);
	vPos.y += mpGroupShadows->GetSize().y + fPadding*0.5f;

	mpInpSpotNearClipPlane = CreateInputNumber(vPos, _W("Clip Plane Offset"), "", apParentTab, fInputWidth, 1.0f);
	mpInpSpotNearClipPlane->GetInputWidget()->SetToolTip(_W("Controls the distance from the light's origin where objects do not cast shadows."));
	mpInpSpotNearClipPlane->SetLowerBound(true, 0.001f);
	mpInpSpotNearClipPlane->SetUpperBound(true, 150.0f);
	vPos.y += mpInpSpotNearClipPlane->GetSize().y + fPadding*0.5f;

	mpInpSpotFOV = CreateInputNumber(vPos, _W("Field of View"), "", apParentTab, fInputWidth, 15);
	mpInpSpotFOV->SetDecimals(3);
	mpInpSpotFOV->SetLowerBound(true, 0.0f);
	mpInpSpotFOV->SetUpperBound(true, 160.0f);
	vPos.y += mpInpSpotFOV->GetSize().y + fPadding*0.5f;

	mpInpSpotAspect = CreateInputNumber(vPos, _W("Aspect"), "", apParentTab, fInputWidth, 0.1f);
	mpInpSpotAspect->SetLowerBound(true, 0.001f);
	/*mpInpSpotAspect->SetUpperBound(true, 1.0f);*/
	vPos.y += mpInpSpotAspect->GetSize().y + fPadding*0.5f;

	mpInpSpotFalloffMap = CreateInputFile(vPos, _W("Cone Falloff Map"), "", apParentTab, fInputWidth);
	mpInpSpotFalloffMap->GetInputWidget()->SetToolTip(_W("Falloff from the center of the cone to the outer edges of the cone."));
	mpInpSpotFalloffMap->SetInitialPath(mpEditor->GetMainLookUpDir(eDir_Lights));
	mpInpSpotFalloffMap->SetBrowserSubType(eEditorTextureResourceType_1D);
}

//------------------------------------------------------------

void cEditorWindowEntityEditBoxLight::OnUpdate(float afTimeStep)
{
	if(mpLight==NULL)
		return;

	cEditorWindowEntityEditBox::OnUpdate(afTimeStep);

	if(mpGroupGobo)
	{
		tString sGobo = mpLight->GetGoboFilename();

		mpInpGobo->SetValue(cString::To16Char(sGobo),false);

		mpInpGoboAnimMode->SetEnabled(!sGobo.empty());
		((iEditorInput*)mpInpGoboAnimMode)->SetValue(cString::To16Char(mpLight->GetGoboAnimMode()), false);

		mpInpGoboAnimFrameTime->SetEnabled(!sGobo.empty());
		mpInpGoboAnimFrameTime->SetValue(mpLight->GetGoboAnimFrameTime(), false);
	}
		
	if(mpGroupFalloff)
	{
		mpInpFalloffMap->SetValue(cString::To16Char(mpLight->GetFalloffMap()), false);
	}

	/////////////////////////////////////////////
	// Shadow options
	const bool bCastShadows = mpLight->GetCastShadows();


	if(mpGroupShadows)
	{
		mpInpCastShadows->SetValue(bCastShadows, false);

		tWString sValue = cString::To16Char(mpLight->GetShadowResolution());;
		for(int i=0;i<mpInpShadowRes->GetNumValues();++i)
		{
			if(sValue==mpInpShadowRes->GetEnumValue(i))
			{
				mpInpShadowRes->SetValue(i, false);
				break;
			}
		}	
		mpInpShadowRes->SetEnabled(bCastShadows);

		sValue = cString::To16Char(mpLight->GetShadowSoftness());
		for (int i = 0; i < mpInpShadowSoftness->GetNumValues(); ++i)
		{
			if (sValue == mpInpShadowSoftness->GetEnumValue(i))
			{
				mpInpShadowSoftness->SetValue(i, false);
				break;
			}
		}
		mpInpShadowSoftness->SetEnabled(bCastShadows);

		mpInpShadowAffectStatic->SetValue(mpLight->GetShadowsAffectStatic(),false);
		mpInpShadowAffectStatic->SetEnabled(bCastShadows);

		mpInpShadowAffectDynamic->SetValue(mpLight->GetShadowsAffectDynamic(),false);
		mpInpShadowAffectDynamic->SetEnabled(bCastShadows);
	}

	mpInpDiffuse->SetValue(mpLight->GetDiffuseColor(), false);

	{
		bool bFlickerActive = mpLight->GetFlickerActive();
		mpInpFlickerActive->SetValue(bFlickerActive, false);
		
		mpInpFlickerSync->SetEnabled(bFlickerActive);

		tString sSyncLight = mpLight->GetFlickerSyncLightName();
		mpInpFlickerSync->SetValue(cString::To16Char(sSyncLight), false);

		bool bSyncOnCol = mpLight->GetFlickerSyncUseOnColor();
		mpInpFlickerSyncCol->SetEnabled(bFlickerActive);
		mpInpFlickerSyncCol->SetValue(bSyncOnCol, false);

		bool bSyncOnRad = mpLight->GetFlickerSyncUseOnRadius();
		mpInpFlickerSyncRad->SetEnabled(bFlickerActive);
		mpInpFlickerSyncRad->SetValue(bSyncOnRad, false);

		bool bEnabled = (bFlickerActive && sSyncLight.empty());
		mpInpFlickerOnMinLength->SetEnabled(bEnabled);
		mpInpFlickerOnMinLength->SetValue(mpLight->GetFlickerOnMinLength(), false);

		mpInpFlickerOnMaxLength->SetEnabled(bEnabled);
		mpInpFlickerOnMaxLength->SetValue(mpLight->GetFlickerOnMaxLength(), false);

		mpInpFlickerOnSound->SetEnabled(bEnabled);
		mpInpFlickerOnSound->SetValue(cString::To16Char(mpLight->GetFlickerOnSound()), false);

		mpInpFlickerOnPS->SetEnabled(bEnabled);
		mpInpFlickerOnPS->SetValue(cString::To16Char(mpLight->GetFlickerOnPS()), false);

		mpInpFlickerOffMinLength->SetEnabled(bEnabled);
		mpInpFlickerOffMinLength->SetValue(mpLight->GetFlickerOffMinLength(), false);

		mpInpFlickerOffMaxLength->SetEnabled(bEnabled);
		mpInpFlickerOffMaxLength->SetValue(mpLight->GetFlickerOffMaxLength(), false);

		mpInpFlickerOffSound->SetEnabled(bEnabled);
		mpInpFlickerOffSound->SetValue(cString::To16Char(mpLight->GetFlickerOffSound()), false);

		mpInpFlickerOffPS->SetEnabled(bEnabled);
		mpInpFlickerOffPS->SetValue(cString::To16Char(mpLight->GetFlickerOffPS()), false);

		if ((!sSyncLight.empty() && bSyncOnRad) || !bFlickerActive)
			mpInpFlickerOffRadius->SetEnabled(false);
		else
			mpInpFlickerOffRadius->SetEnabled(true);
		mpInpFlickerOffRadius->SetValue(mpLight->GetFlickerOffRadius(), false);

		if ((!sSyncLight.empty() && bSyncOnCol) || !bFlickerActive)
			mpInpFlickerOffColor->SetEnabled(false);
		else
			mpInpFlickerOffColor->SetEnabled(true);
		mpInpFlickerOffColor->SetValue(mpLight->GetFlickerOffColor(), false);

		mpInpFlickerFadeOnMinLength->SetEnabled(bEnabled);
		mpInpFlickerFadeOnMinLength->SetValue(mpLight->GetFlickerOnFadeMinLength(), false);

		mpInpFlickerFadeOnMaxLength->SetEnabled(bEnabled);
		mpInpFlickerFadeOnMaxLength->SetValue(mpLight->GetFlickerOnFadeMaxLength(), false);

		mpInpFlickerFadeOffMinLength->SetEnabled(bEnabled);
		mpInpFlickerFadeOffMinLength->SetValue(mpLight->GetFlickerOffFadeMinLength(), false);

		mpInpFlickerFadeOffMaxLength->SetEnabled(bEnabled);
		mpInpFlickerFadeOffMaxLength->SetValue(mpLight->GetFlickerOffFadeMaxLength(), false);
	}

	if(mpInpRadius) mpInpRadius->SetValue(mpLight->GetRadius(), false);
	if(mpComboBoxBlendFunc) mpComboBoxBlendFunc->SetSelectedItem( ((cEntityWrapperLightBox*)mpLight)->GetBlendFunc(),false,false );
	if (mpTextBoxFadeDist) mpTextBoxFadeDist->SetNumericValue(((cEntityWrapperLightBox*)mpLight)->GetFadeDistance(), false);

	int lightType = mpLight->GetLightType();
	////////////
	// Spot
	if(lightType==eEditorEntityLightType_Spot)
	{
		cEntityWrapperLightSpot* pLight = (cEntityWrapperLightSpot*)mpLight;
		mpInpSpotFOV->SetValue(cMath::ToDeg(pLight->GetFOV()), false);
		mpInpSpotAspect->SetValue(pLight->GetAspect(), false);
		mpInpSpotNearClipPlane->SetValue(pLight->GetNearClipPlane(), false);
		mpInpSpotNearClipPlane->SetEnabled(bCastShadows);
		mpInpSpotFalloffMap->SetValue(cString::To16Char(pLight->GetSpotFalloffMap()), false);
	}
}

//------------------------------------------------------------

bool cEditorWindowEntityEditBoxLight::InputCallback(iWidget* apWidget, const cGuiMessageData& aData)
{
	iEditorAction* pAction=NULL;

	iEditorWorld* pWorld = mpEditor->GetEditorWorld();
	int lID = mpEntity->GetID();
	
	///////////////////////////////////////////////
	// Boxlight Blend Func
	if(apWidget==mpComboBoxBlendFunc)
	{
		pAction = mpEntity->CreateSetPropertyActionInt(eLightBoxInt_BlendFunc, mpComboBoxBlendFunc->GetSelectedItem());
	}

	///////////////////////////////////////////////
	// Boxlight Fade Distance
	else if (apWidget == mpTextBoxFadeDist)
	{
		pAction = mpEntity->CreateSetPropertyActionFloat(eLightBoxFloat_FadeDistance, mpTextBoxFadeDist->GetNumericValue());
	}

	if (pAction)
	{
		mpEditor->AddAction(pAction);
	}

	return true;
}
kGuiCallbackDeclaredFuncEnd(cEditorWindowEntityEditBoxLight,InputCallback);

//------------------------------------------------------------

bool cEditorWindowEntityEditBoxLight::WindowSpecificInputCallback(iEditorInput* apInput)
{
	if(cEditorWindowEntityEditBox::WindowSpecificInputCallback(apInput))
		return true;

	iEditorAction* pAction = NULL;
	int lID = mpEntity->GetID();
	iEditorWorld* pWorld = mpEditor->GetEditorWorld();

	tString strFilename;

	/////////////////////////////////////////////////////
	// General Inputs

	///////////////////////////////////
	// Gobo related
	if(apInput==mpInpGobo)
	{
		strFilename = cString::To8Char(mpInpGobo->GetValue());

		eEditorTextureResourceType texType = (mpLight->GetLightType()==eEditorEntityLightType_Point)?
											eEditorTextureResourceType_CubeMap :
											eEditorTextureResourceType_2D;

		
		if(strFilename=="" || cEditorHelper::LoadTextureResource(texType, strFilename, NULL))
		{
			pAction = mpEntity->CreateSetPropertyActionString(eLightStr_Gobo, strFilename);
		}
		else
			mpInpGobo->SetValue(_W(""), false);
	}
	// Gobo Anim Mode
	else if(apInput==mpInpGoboAnimMode)
	{
		pAction = mpEntity->CreateSetPropertyActionString(eLightStr_GoboAnimMode, cString::To8Char(mpInpGoboAnimMode->GetEnumValue(mpInpGoboAnimMode->GetValue())));
	}
	// Gobo Anim Frame Time
	else if(apInput==mpInpGoboAnimFrameTime)
	{
		pAction = mpEntity->CreateSetPropertyActionFloat(eLightFloat_GoboAnimFrameTime, mpInpGoboAnimFrameTime->GetValue());
	}
	///////////////////////////////////
	// Falloff map file
	else if(apInput==mpInpFalloffMap)
	{
		strFilename = cString::To8Char(mpInpFalloffMap->GetValue());

		if(strFilename=="" || cEditorHelper::LoadTextureResource(eEditorTextureResourceType_1D, strFilename, NULL))
			pAction = mpEntity->CreateSetPropertyActionString(eLightStr_FalloffMap, strFilename);
		else
			mpInpFalloffMap->SetValue(_W(""), false);
	}

	///////////////////////////////////
	// Shadow related

	// Cast Shadows
	else if(apInput==mpInpCastShadows)
	{
		pAction = mpEntity->CreateSetPropertyActionBool(eLightBool_CastShadows, mpInpCastShadows->GetValue());
	}
	// Shadow Resolution
    else if(apInput==mpInpShadowRes)
	{
		pAction = mpEntity->CreateSetPropertyActionString(eLightStr_ShadowResolution, cString::To8Char(mpInpShadowRes->GetEnumValue(mpInpShadowRes->GetValue())));
	}
	// Shadow Softness
	else if (apInput == mpInpShadowSoftness)
	{
		pAction = mpEntity->CreateSetPropertyActionString(eLightStr_ShadowSoftness, cString::To8Char(mpInpShadowSoftness->GetEnumValue(mpInpShadowSoftness->GetValue())));
	}
	// Shadow affect static
	else if(apInput==mpInpShadowAffectStatic)
	{
		pAction = mpEntity->CreateSetPropertyActionBool(eLightBool_ShadowsAffectStatic, mpInpShadowAffectStatic->GetValue());
	}
	// Shadow affect dynamic
	else if(apInput==mpInpShadowAffectDynamic)
	{
		pAction = mpEntity->CreateSetPropertyActionBool(eLightBool_ShadowsAffectDynamic, mpInpShadowAffectDynamic->GetValue());
	}
	///////////////////////////////////
	// Diffuse
	else if(apInput==mpInpDiffuse)
	{
		pAction = mpEntity->CreateSetPropertyActionColor(eLightCol_Diffuse, mpInpDiffuse->GetValue());
	}

	/////////////////////////////////
	// Radius
	else if(apInput==mpInpRadius)
	{
		pAction = mpEntity->CreateSetPropertyActionFloat(eLightFloat_Radius, mpInpRadius->GetValue());
	}

	/////////////////////////////////
	// Flicker Related

	// Active
	else if(apInput==mpInpFlickerActive)
	{
		pAction = mpEntity->CreateSetPropertyActionBool(eLightBool_FlickerActive, mpInpFlickerActive->GetValue());
	}

	// Synchronize flicker color
	else if (apInput == mpInpFlickerSync)
	{
		pAction = mpEntity->CreateSetPropertyActionString(eLightStr_FlickerSyncLightName, cString::To8Char(mpInpFlickerSync->GetValue()));
	}

	// Synchronize flicker color
	else if (apInput == mpInpFlickerSyncCol)
	{
		pAction = mpEntity->CreateSetPropertyActionBool(eLightBool_FlickerSyncUseOnColor, mpInpFlickerSyncCol->GetValue());
	}

	// Synchronize flicker radius
	else if (apInput == mpInpFlickerSyncRad)
	{
		pAction = mpEntity->CreateSetPropertyActionBool(eLightBool_FlickerSyncUseOnRadius, mpInpFlickerSyncRad->GetValue());
	}

	// On Min Length
	else if(apInput==mpInpFlickerOnMinLength)
	{
		pAction = mpEntity->CreateSetPropertyActionFloat(eLightFloat_FlickerOnMinLength, mpInpFlickerOnMinLength->GetValue());
	}

	// On Max Length
	else if(apInput==mpInpFlickerOnMaxLength)
	{
		pAction = mpEntity->CreateSetPropertyActionFloat(eLightFloat_FlickerOnMaxLength, mpInpFlickerOnMaxLength->GetValue());
	}

	// Off Min Length
	else if(apInput==mpInpFlickerOffMinLength)
	{
		pAction = mpEntity->CreateSetPropertyActionFloat(eLightFloat_FlickerOffMinLength, mpInpFlickerOffMinLength->GetValue());
	}

	// Off Max Length
	else if(apInput==mpInpFlickerOffMaxLength)
	{
		pAction = mpEntity->CreateSetPropertyActionFloat(eLightFloat_FlickerOffMaxLength, mpInpFlickerOffMaxLength->GetValue());
	}

	// On Sound
	else if(apInput==mpInpFlickerOnSound)
	{
		pAction = mpEntity->CreateSetPropertyActionString(eLightStr_FlickerOnSound, cString::To8Char(mpInpFlickerOnSound->GetValue()));
	}

	// On PS
	else if(apInput==mpInpFlickerOnPS)
	{
		pAction = mpEntity->CreateSetPropertyActionString(eLightStr_FlickerOnPS, cString::To8Char(mpInpFlickerOnPS->GetValue()));
	}

	// Off Sound
	else if(apInput==mpInpFlickerOffSound)
	{
		pAction = mpEntity->CreateSetPropertyActionString(eLightStr_FlickerOffSound, cString::To8Char(mpInpFlickerOffSound->GetValue()));
	}

	// Off PS
	else if(apInput==mpInpFlickerOffPS)
	{
		pAction = mpEntity->CreateSetPropertyActionString(eLightStr_FlickerOffPS, cString::To8Char(mpInpFlickerOffPS->GetValue()));
	}

	// Off Radius
	else if(apInput==mpInpFlickerOffRadius)
	{
		pAction = mpEntity->CreateSetPropertyActionFloat(eLightFloat_FlickerOffRadius, mpInpFlickerOffRadius->GetValue());
	}

	// Off Color
	else if(apInput==mpInpFlickerOffColor)
	{
		pAction = mpEntity->CreateSetPropertyActionColor(eLightCol_FlickerOff, mpInpFlickerOffColor->GetValue());
	}
	// Fade On Min Length
	else if(apInput==mpInpFlickerFadeOnMinLength)
	{
		const float fValue = mpInpFlickerFadeOnMinLength->GetValue();
		pAction = mpEntity->CreateSetPropertyActionBool(eLightBool_FlickerFade, fValue > 0.0f);
		mpEditor->AddAction(pAction);
		pAction = mpEntity->CreateSetPropertyActionFloat(eLightFloat_FlickerOnFadeMinLength, mpInpFlickerFadeOnMinLength->GetValue());
	}

	// Fade On Max Length
	else if(apInput==mpInpFlickerFadeOnMaxLength)
	{
		const float fValue = mpInpFlickerFadeOnMaxLength->GetValue();
		pAction = mpEntity->CreateSetPropertyActionBool(eLightBool_FlickerFade, fValue > 0.0f);
		mpEditor->AddAction(pAction);
		pAction = mpEntity->CreateSetPropertyActionFloat(eLightFloat_FlickerOnFadeMaxLength, mpInpFlickerFadeOnMaxLength->GetValue());
	}

	// Fade Off Min Length
	else if(apInput==mpInpFlickerFadeOffMinLength)
	{
		const float fValue = mpInpFlickerFadeOffMinLength->GetValue();
		pAction = mpEntity->CreateSetPropertyActionBool(eLightBool_FlickerFade, fValue > 0.0f);
		mpEditor->AddAction(pAction);
		pAction = mpEntity->CreateSetPropertyActionFloat(eLightFloat_FlickerOffFadeMinLength, mpInpFlickerFadeOffMinLength->GetValue());
	}

	// Fade Off Max Length
	else if(apInput==mpInpFlickerFadeOffMaxLength)
	{
		const float fValue = mpInpFlickerFadeOffMaxLength->GetValue();
		pAction = mpEntity->CreateSetPropertyActionBool(eLightBool_FlickerFade, fValue>0.0f);
		mpEditor->AddAction(pAction);
		pAction = mpEntity->CreateSetPropertyActionFloat(eLightFloat_FlickerOffFadeMaxLength, mpInpFlickerFadeOffMaxLength->GetValue());
	}

	////////////////////////////////////////////////////
	// Spot

	// FOV
	else if(apInput==mpInpSpotFOV)
	{
		pAction = mpEntity->CreateSetPropertyActionFloat(eLightSpotFloat_FOV, cMath::ToRad(mpInpSpotFOV->GetValue()));
	}

	// Aspect
	else if(apInput==mpInpSpotAspect)
	{
		pAction = mpEntity->CreateSetPropertyActionFloat(eLightSpotFloat_Aspect, mpInpSpotAspect->GetValue());
	}

	// Near Clip Plane
	else if(apInput==mpInpSpotNearClipPlane)
	{
		pAction = mpEntity->CreateSetPropertyActionFloat(eLightSpotFloat_NearClipPlane, mpInpSpotNearClipPlane->GetValue());
	}

	// Spot Falloff Map
	else if(apInput==mpInpSpotFalloffMap)
	{
		strFilename = cString::To8Char(mpInpFalloffMap->GetValue());

		if(strFilename=="" || cEditorHelper::LoadTextureResource(eEditorTextureResourceType_1D, strFilename, NULL))
		{
			pAction = mpEntity->CreateSetPropertyActionString(eLightSpotStr_FalloffMap, cString::To8Char(mpInpSpotFalloffMap->GetValue()));
		}
		else
			mpInpFalloffMap->SetValue(_W(""), false);
	}

	mpEditor->AddAction(pAction);

	return true;
}

//----------------------------------------------------------------------------

