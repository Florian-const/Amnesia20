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

#include "LuxMainMenu_Options.h"

#include "LuxMap.h"
#include "LuxMapHandler.h"
#include "LuxInputHandler.h"
#include "LuxHintHandler.h"
#include "LuxConfigHandler.h"
#include "LuxPostEffects.h"
#include "LuxMessageHandler.h"
#include "LuxPlayerHelpers.h"
#include "LuxPlayer.h"
#include "LuxHelpFuncs.h"
#include "LuxMusicHandler.h"
#include "LuxSoundHandler.h"

 //////////////////////////////////////////////////////////////////////////
 // HELPERS
 //////////////////////////////////////////////////////////////////////////

 //-----------------------------------------------------------------------

static int GetIndexFromAnisotropy(float afX)
{
	if (afX <= 1) return 0;
	if (afX <= 2) return 1;
	if (afX <= 4) return 2;
	if (afX <= 8) return 3;
	if (afX <= 16) return 4;
	return 0;
}

static float GetAnisotropyFromIndex(int alX)
{
	switch (alX)
	{
	case 0: return 1.0f;
	case 1: return 2.0f;
	case 2: return 4.0f;
	case 3: return 8.0f;
	case 4: return 16.0f;
	}
	return 1.0f;
}

//-----------------------------------------------------------------------

enum eLuxOptionsSettingsLevels
{
	eLuxOptionsSettingsLevels_Off,
	eLuxOptionsSettingsLevels_Low,
	eLuxOptionsSettingsLevels_Medium,
	eLuxOptionsSettingsLevels_High,

	eLuxOptionsSettingsLevels_LastEnum
};

static const tString GraphicSettingLevelToString(eLuxOptionsSettingsLevels aLevel)
{
	switch (aLevel)
	{
	case eLuxOptionsSettingsLevels_Low:		return "Low";
	case eLuxOptionsSettingsLevels_Medium:	return "Medium";
	case eLuxOptionsSettingsLevels_High:	return "High";
	}

	return "Off";
}

//-----------------------------------------------------------------------

enum eLuxOptionsGraphicsType
{
	eLuxOptionsGraphicsType_DisplayMode,

	eLuxOptionsGraphicsType_Shadows,
	eLuxOptionsGraphicsType_AmbientOcclusion,
	eLuxOptionsGraphicsType_LightSourceShadows,

	eLuxOptionsGraphicsType_MotionBlur,
	eLuxOptionsGraphicsType_ImageTrail,

	eLuxOptionsGraphicsType_Sepia,
	eLuxOptionsGraphicsType_Vibrance,
	eLuxOptionsGraphicsType_DarknessDesat,
	eLuxOptionsGraphicsType_ColorBalance,

	eLuxOptionsGraphicsType_Vignette,
	eLuxOptionsGraphicsType_ChrAberration,
	eLuxOptionsGraphicsType_BarrelDist,

	eLuxOptionsGraphicsType_Bloom,
	eLuxOptionsGraphicsType_Insanity,
	eLuxOptionsGraphicsType_RadialBlur,
	
	eLuxOptionsGraphicsType_FXAA,
	eLuxOptionsGraphicsType_Refraction,
	eLuxOptionsGraphicsType_FogAntiBand,
	eLuxOptionsGraphicsType_Transparent,

	eLuxOptionsGraphicsType_Sharpness,

	eLuxOptionsGraphicsType_ItemPickUpStyle,

	eLuxOptionsGraphicsType_LastEnum
};

static tString GetStringFromOptionsGraphicsType(eLuxOptionsGraphicsType aType)
{
	switch (aType)
	{
		case eLuxOptionsGraphicsType_DisplayMode:			return "DisplayMode";

		case eLuxOptionsGraphicsType_Shadows:				return "Shadows";
		case eLuxOptionsGraphicsType_AmbientOcclusion:		return "AmbientOcclusion";
		case eLuxOptionsGraphicsType_LightSourceShadows:	return "LightSourceShadows";

		case eLuxOptionsGraphicsType_MotionBlur:			return "MotionBlur";
		case eLuxOptionsGraphicsType_ImageTrail:			return "ImageTrail";

		case eLuxOptionsGraphicsType_Sepia:					return "Sepia";
		case eLuxOptionsGraphicsType_Vibrance:				return "Vibrance";
		case eLuxOptionsGraphicsType_DarknessDesat:			return "DarknessDesat";
		case eLuxOptionsGraphicsType_ColorBalance:			return "ColorBalance";

		case eLuxOptionsGraphicsType_Vignette:				return "Vignette";
		case eLuxOptionsGraphicsType_ChrAberration:			return "ChrAberration";
		case eLuxOptionsGraphicsType_BarrelDist:			return "BarrelDist";
	
		case eLuxOptionsGraphicsType_Bloom:					return "Bloom";
		case eLuxOptionsGraphicsType_Insanity:				return "Insanity";
		case eLuxOptionsGraphicsType_RadialBlur:			return "RadialBlur";
		
		case eLuxOptionsGraphicsType_FXAA:					return "FXAA";
	
		case eLuxOptionsGraphicsType_Refraction:			return "Refraction";
		case eLuxOptionsGraphicsType_FogAntiBand:			return "FogAntiBand";
		case eLuxOptionsGraphicsType_Transparent:			return "Transparent";

		case eLuxOptionsGraphicsType_Sharpness:				return "Sharpness";

		case eLuxOptionsGraphicsType_ItemPickUpStyle:		return "ItemPickUpStyle";
	}

	return "Invalid Options Graphics Type";
}

static bool GetGraphicOptionEnabledFromLevel(eLuxOptionsGraphicsType aType, eLuxOptionsSettingsLevels aLevel)
{
	switch (aType)
	{
		///////////////////////////////////////////////
		//Effects to become enabled at "low" and higher
		case eLuxOptionsGraphicsType_ImageTrail:
		case eLuxOptionsGraphicsType_Sepia:
		case eLuxOptionsGraphicsType_Vignette:
			return aLevel > eLuxOptionsSettingsLevels_Off;

		///////////////////////////////////////////////
		//Effects to become enabled at "medium" and higher
		case eLuxOptionsGraphicsType_MotionBlur:
		case eLuxOptionsGraphicsType_Vibrance:
		case eLuxOptionsGraphicsType_ChrAberration:
			return aLevel > eLuxOptionsSettingsLevels_Low;
	
		///////////////////////////////////////////////
		//Effects to become enabled at "high" only
		case eLuxOptionsGraphicsType_DarknessDesat:
		case eLuxOptionsGraphicsType_ColorBalance:
		case eLuxOptionsGraphicsType_BarrelDist:
			return aLevel > eLuxOptionsSettingsLevels_Medium;
	}
	return false;
}

//-----------------------------------------------------------------------

static bool GetMotionBlurEnabledFromLevel(eLuxOptionsGraphicsType aType, eLuxOptionsSettingsLevels aLevel)
{
	switch (aType)
	{
		case eLuxOptionsGraphicsType_ImageTrail:
			return aLevel == eLuxOptionsSettingsLevels_Low || aLevel == eLuxOptionsSettingsLevels_High;

		case eLuxOptionsGraphicsType_MotionBlur:
			return aLevel == eLuxOptionsSettingsLevels_Medium || aLevel == eLuxOptionsSettingsLevels_High;
	}
	return false;
}

static eLuxOptionsSettingsLevels GetGraphicsSettingsLevelFromMotionBlurLevel(bool abImageTrail, bool abMotionBlur)
{
	if (abImageTrail && !abMotionBlur)	return eLuxOptionsSettingsLevels_Low;
	if (abMotionBlur && !abImageTrail)	return eLuxOptionsSettingsLevels_Medium;
	if (abMotionBlur && abImageTrail)	return eLuxOptionsSettingsLevels_High;
	return eLuxOptionsSettingsLevels_Off;
}

//-----------------------------------------------------------------------

static eLuxOptionsSettingsLevels GetGraphicsSettingLevelFromBool(bool abLeastDemanding, bool abModeratelyDemanding, bool abMostDemanding)
{
	if (!abLeastDemanding)			return eLuxOptionsSettingsLevels_Off;
	if (!abModeratelyDemanding)		return eLuxOptionsSettingsLevels_Low;
	if (!abMostDemanding)			return eLuxOptionsSettingsLevels_Medium;
	return eLuxOptionsSettingsLevels_High;
}

//-----------------------------------------------------------------------

static eLuxOptionsSettingsLevels GetGraphicsLevelFromShadowRes(int alRes, bool abActive)
{
	if (abActive)
	{
		switch (alRes)
		{
		case 0: return eLuxOptionsSettingsLevels_Low;
		case 1: return eLuxOptionsSettingsLevels_Medium;
		case 2: 
		case 3: return eLuxOptionsSettingsLevels_High;
		}
	}
	return eLuxOptionsSettingsLevels_Off;
}

static eShadowMapQuality GetShadowQualityFromShadowRes(eShadowMapResolution aRes)
{
	switch(aRes)
	{
	case eShadowMapResolution_Medium: return eShadowMapQuality_Medium;
	case eShadowMapResolution_High: 
	case eShadowMapResolution_Ultra: return eShadowMapQuality_High;
	}
	return eShadowMapQuality_Low;
}

static eShadowMapResolution GetShadowResolutionFromGraphicsLevel(eLuxOptionsSettingsLevels aLevel)
{
	switch (aLevel)
	{
	case eLuxOptionsSettingsLevels_Medium:	return eShadowMapResolution_Medium;
	case eLuxOptionsSettingsLevels_High:	return eShadowMapResolution_High;
	}
	return eShadowMapResolution_Low;
}

static bool GetShadowsEnabledFromGraphicsLevel(eLuxOptionsSettingsLevels aLevel)
{
	return aLevel > eLuxOptionsSettingsLevels_Off;
}

//-----------------------------------------------------------------------

static int GetSSAOSamplesFromGraphicsLevel(eLuxOptionsSettingsLevels aLevel)
{
	switch (aLevel)
	{
		case eLuxOptionsSettingsLevels_Low:		return 4;
		case eLuxOptionsSettingsLevels_Medium:	return 8;
		case eLuxOptionsSettingsLevels_High:	return 16;
	}
	return 3;
}

static eLuxOptionsSettingsLevels GetGraphicsLevelFromSSAOSamples(int alSamples, bool abActive)
{
	if(abActive)
	{
		if (alSamples <= 4) return eLuxOptionsSettingsLevels_Low;
		if (alSamples <= 8) return eLuxOptionsSettingsLevels_Medium;
		if (alSamples <= 16) return eLuxOptionsSettingsLevels_High;
	}
	return eLuxOptionsSettingsLevels_Off;
}

static bool GetSSAORangeCheckEnabledFromGraphicsLevel(eLuxOptionsSettingsLevels aLevel)
{
	return aLevel > eLuxOptionsSettingsLevels_Low;
}

static bool GetSSAOEnabledFromGraphicsLevel(eLuxOptionsSettingsLevels aLevel)
{
	return aLevel > eLuxOptionsSettingsLevels_Off;
}

//-----------------------------------------------------------------------

enum eLuxOptionsSoundType
{

	eLuxOptionsSoundType_Reverb,
	eLuxOptionsSoundType_HRTF,
	eLuxOptionsSoundType_Occlusion,
			   
	eLuxOptionsSoundType_LastEnum
};

static tString GetStringFromOptionsSoundType(eLuxOptionsSoundType aType)
{
	switch (aType)
	{
	case eLuxOptionsSoundType_Reverb:			return "Reverb";
	case eLuxOptionsSoundType_HRTF:				return "HRTF";
	case eLuxOptionsSoundType_Occlusion:		return "SoundOcclusion";
	}

	return "Invalid Options Sound Type";
}

//-----------------------------------------------------------------------

cResourceVarsObject cLuxMainMenu_Options::mInitialValues = cResourceVarsObject();
cResourceVarsObject cLuxMainMenu_Options::mCurrentValues = cResourceVarsObject();

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// CONSTRUCTORS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

cLuxMainMenu_Options::cLuxMainMenu_Options(cGuiSet* apGuiSet, cGuiSkin* apGuiSkin) : iLuxMainMenuWindow(apGuiSet, apGuiSkin)
{
	mvWindowSize = cVector2f(620, 460);
	mvWindowSize.x *= apGuiSkin->GetScale();
	mvWindowSize.y *= apGuiSkin->GetScale();

	mbTipFadeRestart = false;
	mbTipWidgetUpdated = true;
	mbTipTextReset = false;
	mpCurrentTipWidget = NULL;

	mfSharpenMax  = 10;
	mfSharpenMin  = 0;
	mfSharpenStep = 1;

	mfGammaMin  = 0.7f;
	mfGammaStep = 0.1f;
	mfGammaMax  = 1.3f;

	mfFOVMin	= 0.9f;
	mfFOVStep	= 0.1f;
	mfFOVMax	= 1.1f;

	mfMouseSensitivityMin	= 0.1f;
	mfMouseSensitivityStep	= 0.1f;
	mfMouseSensitivityMax	= 5.0f;

	mfMouseSmoothMin	= 0.5f;
	mfMouseSmoothMax	= 1.5f;
	mfMouseSmoothStep	= 0.1f;

	mfGamepadLookSensitivityMin		= 0.1f;
	mfGamepadLookSensitivityStep	= 0.1f;
	mfGamepadLookSensitivityMax		= 5.0f;

	mfGamepadSmoothMin	= 0.5f;
	mfGamepadSmoothMax	= 1.5f;
	mfGamepadSmoothStep = 0.1f;

	mfGamepadDeadzoneMin	= 0.0f;
	mfGamepadDeadzoneMax	= 0.5;
	mfGamepadDeadzoneStep	= 0.1f;

	mfVolumeMin		= 0.0f;
	mfVolumeStep	= 0.1f;
	mfVolumeMax		= 1.0f;

	mfMusicMin		= 0.0f;
	mfMusicStep		= 0.1f;
	mfMusicMax		= 1.0f;	
	
	mfVoiceMin		= 0.0f;
	mfVoiceStep		= 0.1f;
	mfVoiceMax		= 1.0f;

	cVector3f mvToggleButtonPos = 0;
	cVector2f mvToggleButtonSize = 0;

	mbShowCommentary = gpBase->mpMenuCfg->GetBool("Options", "ShowCommentary", false);

	mbSettingInitialValues = false;

	mbKeyConfigOpen = false;
}

//-----------------------------------------------------------------------

cLuxMainMenu_Options::~cLuxMainMenu_Options()
{
	STLDeleteAll(mvOptionData);
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// PUBLIC METHODS
//////////////////////////////////////////////////////////////////////////


//-----------------------------------------------------------------------

void cLuxMainMenu_Options::CreateGui()
{
	CreateMainGui();
}

//-----------------------------------------------------------------------

void cLuxMainMenu_Options::ExitPressed()
{
	if (mpGuiSet->PopUpIsActive()) return;

	gpBase->mpMainMenu->SetWindowActive(eLuxMainMenuWindow_LastEnum);
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// PRIVATE METHODS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

void cLuxMainMenu_Options::CreateMainGui()
{
	const float fScale = mpGuiSkin->GetScale();

	float fLeftBorderSize = 30*fScale;
	float fUpperBorderSize = 10*fScale;

	cVector3f vPos(fLeftBorderSize, (35*fScale) + fUpperBorderSize, 1);

	//////////////////////////
	//Window
	mpWindow = mpGuiSet->CreateWidgetWindow(eWidgetWindowButtonFlag_None, cVector3f(0, 0, 5), mvWindowSize, kTranslate("MainMenu", "Options"));
	mpWindow->AddCallback(eGuiMessage_OnUpdate, this, kGuiCallback(Window_OnUpdate));
	mpWindow->SetStatic(true);

	//////////////////////////
	//Buttons
	float fButtonHeight = 30*fScale;
	float fButtonWidth = 80*fScale;
	float fButtonSepp = 3*fScale;
	vPos.x = mpWindow->GetSize().x - fButtonWidth * 2 - fButtonSepp - (5*fScale);
	vPos.y = mpWindow->GetSize().y - ((25 + 10)*fScale);

	mpBOK = mpGuiSet->CreateWidgetButton(vPos, cVector2f(fButtonWidth, fButtonHeight), kTranslate("MainMenu", "OK"), mpWindow);
	mpBOK->AddCallback(eGuiMessage_ButtonPressed, this, kGuiCallback(PressOK));

	vPos.x += fButtonWidth + fButtonSepp;
	mpBCancel = mpGuiSet->CreateWidgetButton(vPos, cVector2f(fButtonWidth, fButtonHeight), kTranslate("MainMenu", "Cancel"), mpWindow);
	mpBCancel->AddCallback(eGuiMessage_ButtonPressed, this, kGuiCallback(PressCancel));
	mpBCancel->AddCallback(eGuiMessage_UIButtonPress, this, kGuiCallback(UIPressCancel));
	mpBCancel->SetGlobalUIInputListener(true);

	mpBOK->SetFocusNavigation(eUIArrow_Right, mpBCancel);
	mpBCancel->SetFocusNavigation(eUIArrow_Left, mpBOK);

	vPos = cVector3f(fLeftBorderSize, (35*fScale) + fUpperBorderSize, 1);

	//////////////////////////
	//Tabs
	cVector2f vTabFrameSize(mvWindowSize.x - fLeftBorderSize * 2, mvWindowSize.y - fUpperBorderSize * 3 - ((30 + 25 + 20)*fScale));
	cWidgetTabFrame* pTabFrame = mpGuiSet->CreateWidgetTabFrame(vPos, vTabFrameSize, _W(""), mpWindow, false, true);
	pTabFrame->SetGlobalUIInputListener(true);
	pTabFrame->SetGlobalKeyPressListener(true);
	pTabFrame->AddCallback(eGuiMessage_KeyPress, this, kGuiCallback(TabFrame_OnKeyPress));

	pTabFrame->AddCallback(eGuiMessage_SelectionChange, this, kGuiCallback(TabFrame_OnPageChange));

	mpTabGame		= pTabFrame->AddTab(kTranslate("MainMenu", "OptionsGame"));
	mpTabGraphics	= pTabFrame->AddTab(kTranslate("MainMenu", "OptionsGraphics"));
	mpTabInput		= pTabFrame->AddTab(kTranslate("MainMenu", "OptionsInput"));
	mpTabSound		= pTabFrame->AddTab(kTranslate("MainMenu", "OptionsSound"));

	///////////////////
	// Add help icons for tabs
	cVector2f vImageSize = fUpperBorderSize * 2; 
	vImageSize *= fScale;

	vPos.y -= vImageSize.y/2;
	vPos.x -= vImageSize.x/2;

	mpShoulderHint[0] = mpGuiSet->CreateWidgetImage("gamepad_lb.tga", vPos, vImageSize, eGuiMaterial_Alpha, false, mpWindow, "LB Tip");
	mpShoulderHint[2] = mpGuiSet->CreateWidgetImage("alt/gamepad_lb.tga", vPos, vImageSize, eGuiMaterial_Alpha, false, mpWindow, "LB Tip");

	vPos.x = mpWindow->GetSize().x - fUpperBorderSize * 5.0f;

	mpShoulderHint[1] = mpGuiSet->CreateWidgetImage("gamepad_rb.tga", vPos, vImageSize, eGuiMaterial_Alpha, false, mpWindow, "RB Tip");
	mpShoulderHint[3] = mpGuiSet->CreateWidgetImage("alt/gamepad_rb.tga", vPos, vImageSize, eGuiMaterial_Alpha, false, mpWindow, "RB Tip");

	///////////////////
	// Keyboard tab hints
	cGuiGfxElement* pKeyIcon = gpBase->mpInputHandler->GetKeyboardButtonIcon(eKey_None);

	for (int i = 0; i < 2; ++i)
	{
		cVector3f vKeyPos = mpShoulderHint[i]->GetLocalPosition();
		cVector2f vKeySize = pTabFrame->GetDefaultFontSize() * 2;

		mpKeyboardHint[i] = mpGuiSet->CreateWidgetLabel(vKeyPos, vKeySize, _W(""), mpWindow);

		mpKeyboardHint[i]->SetDefaultFontSize(vKeySize);

		if (pKeyIcon)
		{
			std::vector<cTextInlineGfx> vGfx;
			vGfx.push_back(cTextInlineGfx(pKeyIcon, i == 0 ? _W("Q") : _W("E")));

			mpKeyboardHint[i]->SetText(_W("{gfx}"), vGfx);
		}
		else
		{
			mpKeyboardHint[i]->SetText(i == 0 ? _W("Q") : _W("E"));
		}

		mpKeyboardHint[i]->SetVisible(false);
	}

	for (int i = 0; i < pTabFrame->GetTabNum(); ++i)
	{
		cWidgetTab* pTab = pTabFrame->GetTab(i);
		int lPrev = i - 1;
		int lNext = i + 1;

		if (lPrev >= 0)
			pTab->GetTabLabel()->SetFocusNavigation(eUIArrow_Left, pTabFrame->GetTab(lPrev)->GetTabLabel());

		if (lNext < pTabFrame->GetTabNum())
			pTab->GetTabLabel()->SetFocusNavigation(eUIArrow_Right, pTabFrame->GetTab(lNext)->GetTabLabel());
	}

	AddGraphicsOptions(mpTabGraphics);
	AddSoundOptions(mpTabSound);
	AddGameOptions(mpTabGame);
	AddInputOptions(mpTabInput);

	//////////////////////////
	//Tip Label
	vPos.x = fLeftBorderSize;
	vPos.y = mpWindow->GetSize().y - ((25 + 10)*fScale);
	mpLTip = mpGuiSet->CreateWidgetLabel(vPos + cVector3f(10*fScale, 0, 0), cVector2f(400, 30)*fScale, _W(""), mpWindow);
	mpLTip->SetDefaultFontColor(cColor(1, 1));
	mpLTip->SetWordWrap(true);
	mpLTip->SetClipActive(true);
	mpLTip->SetScrollSpeedMul(4.0f);
	mpLTip->SetDrawBackGround(true);
	mpLTip->SetBackGroundColor(cColor(0, 0.5f));

	mpLastFocusedWidget = mpCBLanguage;
}

//-----------------------------------------------------------------------

void cLuxMainMenu_Options::AddGameOptions(cWidgetTab* apTab)
{
	const float fScale = mpGuiSkin->GetScale();

	float fBorderSize = 15*fScale;
	cVector3f vPos(fBorderSize, ((6+10)*fScale)+ fBorderSize , 0.1f);

	///////////////////////////////////////////////
	// Language Combobox
	cWidgetLabel* pLabel = mpGuiSet->CreateWidgetLabel(vPos, -1, kTranslate("OptionsMenu", "Language"), apTab);
	mpCBLanguage = mpGuiSet->CreateWidgetComboBox(vPos + cVector3f(pLabel->GetSize().x + (5*fScale), -2* fScale, 0), cVector2f(150, 25)*fScale, _W(""), apTab);
	SetUpInput(pLabel, mpCBLanguage, false, kTranslate("OptionsMenu", "LanguageTip"));
	mpCBLanguage->AddCallback(eGuiMessage_SelectionChange, this, kGuiCallback(ChangeLanguage));

	vPos.y += mpCBLanguage->GetSize().y + 15*fScale;

	///////////////////////////////////////////////
	// Subtitles Checkbox
	mpChBShowSubtitles = mpGuiSet->CreateWidgetCheckBox(vPos, 0, kTranslate("OptionsMenu", "ShowSubtitles"), apTab);
	SetUpInput(NULL, mpChBShowSubtitles, false, kTranslate("OptionsMenu", "ShowSubtitlesTip"));

	///////////////////////////////////////////////
	// Animate subtitles Checkbox
	mpChBAnimateSubtitles = mpGuiSet->CreateWidgetCheckBox(vPos + cVector3f(mpChBShowSubtitles->GetSize().x + (20*fScale), 0, 0), 0, kTranslate("OptionsMenu", "AnimateSubtitles"), apTab);
	SetUpInput(NULL, mpChBAnimateSubtitles, false, kTranslate("OptionsMenu", "AnimateSubtitlesTip"));

	vPos.y += mpChBShowSubtitles->GetSize().y + 20*fScale;

	///////////////////////////////////////////////
	// Hints Checkbox
	mpChBShowHints = mpGuiSet->CreateWidgetCheckBox(vPos, 0, kTranslate("OptionsMenu", "ShowHints"), apTab);
	SetUpInput(NULL, mpChBShowHints, false, kTranslate("OptionsMenu", "ShowHintsTip"));

	vPos.y += mpChBShowHints->GetSize().y + 15*fScale;

	///////////////////////////////////////////////
	// Death Hints subtitles Checkbox
	mpChBShowDeathHints = mpGuiSet->CreateWidgetCheckBox(vPos, 0, kTranslate("OptionsMenu", "ShowDeathHints"), apTab);
	SetUpInput(NULL, mpChBShowDeathHints, false, kTranslate("OptionsMenu", "ShowDeathHintsTip"));
	mpChBShowDeathHints->SetVisible(gpBase->GetDifficulty() != eLuxDifficultyLevel_Hard);

	vPos.y += (gpBase->GetDifficulty() == eLuxDifficultyLevel_Hard) ? 0.0f : mpChBShowDeathHints->GetSize().y + 20 * fScale;

	///////////////////////////////////////////////
	// Crosshair Checkbox
	mpChBShowCrosshair = mpGuiSet->CreateWidgetCheckBox(vPos, 0, kTranslate("OptionsMenu", "ShowCrosshair"), apTab);
	SetUpInput(NULL, mpChBShowCrosshair, false, kTranslate("OptionsMenu", "ShowCrosshairTip"));

	///////////////////////////////////////////////
	// Compensate Crosshair Checkbox
	mpChBCompensateCrosshair = mpGuiSet->CreateWidgetCheckBox(vPos + cVector3f(mpChBShowSubtitles->GetSize().x + 20*fScale, 0, 0), 0, kTranslate("OptionsMenu", "CompensateCrosshair"), apTab);
	SetUpInput(NULL, mpChBCompensateCrosshair, false, kTranslate("OptionsMenu", "ShowCompensateCrosshairTip"));
	vPos.y += mpChBShowCrosshair->GetSize().y + 15*fScale;

	///////////////////////////////////////////////
	// Focus Icon style Combobox
	pLabel = mpGuiSet->CreateWidgetLabel(vPos, -1, kTranslate("OptionsMenu", "FocusIconStyle"), apTab);
	mpCBFocusIconStyle = mpGuiSet->CreateWidgetComboBox(vPos + cVector3f(pLabel->GetSize().x + 5*fScale, -2*fScale, 0), cVector2f(150, 25)*fScale, _W(""), apTab);
	SetUpInput(pLabel, mpCBFocusIconStyle, false, kTranslate("OptionsMenu", "FocusIconStyleTip"));
	mpCBFocusIconStyle->AddItem(kTranslate("OptionsMenu", "FocusIconStyleDefault"));
	mpCBFocusIconStyle->AddItem(kTranslate("OptionsMenu", "FocusIconStyleModern"));
	mpCBFocusIconStyle->AddItem(kTranslate("OptionsMenu", "FocusIconStyleSimple"));
	vPos.y += pLabel->GetSize().y + 15*fScale;

	///////////////////////////////////////////////
	// Item pickup style Combobox
	float fLabelSizeX = pLabel->GetSize().x;
	pLabel = mpGuiSet->CreateWidgetLabel(vPos, -1, kTranslate("OptionsMenu", "ItemPickUpStyle"), apTab);
	float fComboBoxSizeX = (150* fScale) - (pLabel->GetSize().x - fLabelSizeX);
	mpCBItemPickupStyle = mpGuiSet->CreateWidgetComboBox(vPos + cVector3f(pLabel->GetSize().x + 5 * fScale, -2 * fScale, 0), cVector2f(fComboBoxSizeX, 25 * fScale), _W(""), apTab);
	SetUpInput(pLabel, mpCBItemPickupStyle, false, kTranslate("OptionsMenu", "ItemPickUpStyleTip"));
	mpCBItemPickupStyle->AddItem(kTranslate("OptionsMenu", "ItemPickUpStyleDefault"));
	mpCBItemPickupStyle->AddItem(kTranslate("OptionsMenu", "ItemPickUpStyleModern"));
	vPos.y += pLabel->GetSize().y + 20 * fScale;

	//////////////////////////////////
	// Commentary
	if (mbShowCommentary)
	{
		mpChBShowCommentary = mpGuiSet->CreateWidgetCheckBox(vPos, 0, kTranslate("OptionsMenu", "Commentary"), apTab);
		SetUpInput(NULL, mpChBShowCommentary, false, kTranslate("OptionsMenu", "CommentaryTip"));
		vPos.y += mpChBShowCommentary->GetSize().y + 15 * fScale;
	}

	// Populate languages
	PopulateLanguageList();

	//////////////////////////////////////////////////////////////////////////////////
	// Set up navigation
	iWidget* pLastWidget = NULL;

	// Down
	mpCBLanguage->SetFocusNavigation(eUIArrow_Down, mpChBShowSubtitles);

	mpChBShowSubtitles->SetFocusNavigation(eUIArrow_Down, mpChBShowHints);
	mpChBAnimateSubtitles->SetFocusNavigation(eUIArrow_Down, mpChBShowHints);

	if (gpBase->GetDifficulty() != eLuxDifficultyLevel_Hard)
	{
		mpChBShowHints->SetFocusNavigation(eUIArrow_Down, mpChBShowDeathHints);
		mpChBShowDeathHints->SetFocusNavigation(eUIArrow_Down, mpChBShowCrosshair);
	}
	else
	{
		mpChBShowHints->SetFocusNavigation(eUIArrow_Down, mpChBShowCrosshair);
	}

	mpChBShowCrosshair->SetFocusNavigation(eUIArrow_Down, mpCBFocusIconStyle);
	mpChBCompensateCrosshair->SetFocusNavigation(eUIArrow_Down, mpCBFocusIconStyle);
	mpCBFocusIconStyle->SetFocusNavigation(eUIArrow_Down, mpCBItemPickupStyle);

	if (mbShowCommentary)
	{
		mpCBItemPickupStyle->SetFocusNavigation(eUIArrow_Down, mpChBShowCommentary);
		mpChBShowCommentary->SetFocusNavigation(eUIArrow_Down, mpBOK);

		pLastWidget = mpChBShowCommentary;
	}
	else
	{
		mpCBItemPickupStyle->SetFocusNavigation(eUIArrow_Down, mpBOK);

		pLastWidget = mpCBItemPickupStyle;
	}

	apTab->SetUserData(pLastWidget);
	apTab->GetTabLabel()->SetUserData(mpCBLanguage);

	// Up
	mpChBShowSubtitles->SetFocusNavigation(eUIArrow_Up, mpCBLanguage);
	mpChBAnimateSubtitles->SetFocusNavigation(eUIArrow_Up, mpCBLanguage);

	mpChBShowHints->SetFocusNavigation(eUIArrow_Up, mpChBShowSubtitles);

	if (gpBase->GetDifficulty() != eLuxDifficultyLevel_Hard)
	{
		mpChBShowDeathHints->SetFocusNavigation(eUIArrow_Up, mpChBShowHints);
		mpChBShowCrosshair->SetFocusNavigation(eUIArrow_Up, mpChBShowDeathHints);
		mpChBCompensateCrosshair->SetFocusNavigation(eUIArrow_Up, mpChBShowDeathHints);
	}
	else
	{
		mpChBShowCrosshair->SetFocusNavigation(eUIArrow_Up, mpChBShowHints);
		mpChBCompensateCrosshair->SetFocusNavigation(eUIArrow_Up, mpChBShowHints);
	}

	mpCBFocusIconStyle->SetFocusNavigation(eUIArrow_Up, mpChBShowCrosshair);
	mpCBItemPickupStyle->SetFocusNavigation(eUIArrow_Up, mpCBFocusIconStyle);

	if (mbShowCommentary)
		mpChBShowCommentary->SetFocusNavigation(eUIArrow_Up, mpCBItemPickupStyle);

	// Left/Right
	mpChBShowSubtitles->SetFocusNavigation(eUIArrow_Right, mpChBAnimateSubtitles);
	mpChBAnimateSubtitles->SetFocusNavigation(eUIArrow_Left, mpChBShowSubtitles);

	mpChBShowCrosshair->SetFocusNavigation(eUIArrow_Right, mpChBCompensateCrosshair);
	mpChBCompensateCrosshair->SetFocusNavigation(eUIArrow_Left, mpChBShowCrosshair);

	mpChBShowHints->SetFocusNavigation(eUIArrow_Right, mpChBAnimateSubtitles);

	mpCBFocusIconStyle->SetFocusNavigation(eUIArrow_Left, mpChBShowCrosshair);
	mpCBFocusIconStyle->SetFocusNavigation(eUIArrow_Right, mpChBCompensateCrosshair);

	if (mbShowCommentary)
	{
		mpChBShowCommentary->SetFocusNavigation(eUIArrow_Right, mpCBItemPickupStyle);
		mpCBItemPickupStyle->SetFocusNavigation(eUIArrow_Left, mpChBShowCommentary);
	}
}

//-----------------------------------------------------------------------

void cLuxMainMenu_Options::AddGraphicsOptions(cWidgetTab* apTab)
{
	const float fScale = mpGuiSkin->GetScale();

	float fBorderSize = 15 * fScale;
	cVector3f vPos(fBorderSize - (5* fScale), (6 * fScale) + fBorderSize, 0.1f);

	/////////////////////////////////
	// Basic options
	mpDBasicGfxOptions = mpGuiSet->CreateWidgetDummy(vPos, apTab);
	mpDBasicGfxOptions->SetVisible(true);
	mpDBasicGfxOptions->SetEnabled(true);
	AddBasicGfxOptions(mpDBasicGfxOptions);

	/////////////////////////////////
	// Avanced options
	mpDAdvancedGfxOptions = mpGuiSet->CreateWidgetDummy(vPos, apTab);
	mpDAdvancedGfxOptions->SetVisible(false);
	mpDAdvancedGfxOptions->SetEnabled(false);
	AddAdvancedGfxOptions(mpDAdvancedGfxOptions);

	// Basic/Advanced toggle button
	tWStringVec vToggleButtonStrings;
	vToggleButtonStrings.push_back(kTranslate("OptionsMenu", "AdvancedOptions"));
	vToggleButtonStrings.push_back(kTranslate("OptionsMenu", "BasicOptions"));

	float fButtonWidth = 0;
	mpBToggleShowGfxOptions = mpGuiSet->CreateWidgetButton(0,
		cVector2f(0, 25 * fScale),
		vToggleButtonStrings[0],
		apTab);
	mpBToggleShowGfxOptions->AddCallback(eGuiMessage_ButtonPressed, this, kGuiCallback(PressToggleShowGfxOptions));
	for (int i = 0; i < (int)vToggleButtonStrings.size(); ++i)
	{
		float fStringLength = mpBToggleShowGfxOptions->GetDefaultFontType()->GetLength(mpBToggleShowGfxOptions->GetDefaultFontSize(),
			mpBToggleShowGfxOptions->GetText().c_str()) + (10 * fScale);

		if (fButtonWidth < fStringLength)
			fButtonWidth = fStringLength;
	}


	mpBToggleShowGfxOptions->SetSize(cVector2f(fButtonWidth, mpBToggleShowGfxOptions->GetSize().y));
	mpBToggleShowGfxOptions->SetPosition(cVector3f(apTab->GetSize()) - cVector3f(fButtonWidth, 50 * fScale, -2));

	SetUpInput(NULL, mpBToggleShowGfxOptions, false, _W(""));

	mpBToggleShowGfxOptions->SetFocusNavigation(eUIArrow_Up, mpSGamma);
	mpBToggleShowGfxOptions->SetFocusNavigation(eUIArrow_Left, mpSGamma);
	mpBToggleShowGfxOptions->SetFocusNavigation(eUIArrow_Right, mpSFOV);
	mpBToggleShowGfxOptions->SetFocusNavigation(eUIArrow_Down, mpBOK);

	mpSGamma->SetFocusNavigation(eUIArrow_Down, mpBToggleShowGfxOptions);
	mpCBRefraction->SetFocusNavigation(eUIArrow_Down, mpBToggleShowGfxOptions);
	mpSSharpness->SetFocusNavigation(eUIArrow_Down, mpBToggleShowGfxOptions);
	mpChBFogAntiBand->SetFocusNavigation(eUIArrow_Down, mpBToggleShowGfxOptions);

	apTab->SetUserData(mpBToggleShowGfxOptions);
	apTab->GetTabLabel()->SetUserData(mpCBResolution);
}

//-----------------------------------------------------------------------

void cLuxMainMenu_Options::AddBasicGfxOptions(cWidgetDummy* apDummy)
{
	const float fScale = mpGuiSkin->GetScale();

	float fBorderSize = 0;
	cVector3f vPos(fBorderSize, (6* fScale) + fBorderSize, 0.1f);

	cWidgetLabel* pLabel = NULL;

	/////////////////////////////////
	// Screen group
	cWidgetGroup* pGroup = mpGuiSet->CreateWidgetGroup(vPos, 0, kTranslate("OptionsMenu", "Screen"), apDummy);
	{
		float fBorderSize = 15 * fScale;
		pGroup->SetSize(cVector2f(apDummy->GetParent()->GetSize().x - fBorderSize - fBorderSize, 70 * fScale));
		cVector3f vPosInGroup = cVector3f(fBorderSize, fBorderSize, 0.1f);

		/////////////////////////////////
		// Resolution
		pLabel = mpGuiSet->CreateWidgetLabel(vPosInGroup, -1, kTranslate("OptionsMenu", "Resolution"), pGroup);
		mpCBResolution = mpGuiSet->CreateWidgetComboBox(pLabel->GetLocalPosition() + cVector3f(0, pLabel->GetSize().y + 5 * fScale, 0), cVector2f(175, 25) * fScale, _W(""), pGroup);
		SetUpInput(pLabel, mpCBResolution, true, kTranslate("OptionsMenu", "ResolutionTip"));

		vPosInGroup.x += mpCBResolution->GetSize().x + 10 * fScale;

		/////////////////////////////////
		// Display mode
		pLabel = mpGuiSet->CreateWidgetLabel(vPosInGroup, -1, kTranslate("OptionsMenu", "DisplayMode"), pGroup);
		mpCBDisplayMode = mpGuiSet->CreateWidgetComboBox(pLabel->GetLocalPosition() + cVector3f(0, pLabel->GetSize().y + 5 * fScale, 0), cVector2f(175, 25) * fScale, _W(""), pGroup);
		SetUpInput(pLabel, mpCBDisplayMode, true, kTranslate("OptionsMenu", "DisplayModeTip"));

		tWStringVec vDisplayModes;
		vDisplayModes.push_back(kTranslate("OptionsMenu", "Windowed"));
		vDisplayModes.push_back(kTranslate("OptionsMenu", "FullScreen"));
		vDisplayModes.push_back(kTranslate("OptionsMenu", "Borderless"));

		mpCBDisplayMode->ClearItems();
		
		for (int i = 0; i < (int)eDisplayMode_LastEnum; ++i)
		{
			mpCBDisplayMode->AddItem(vDisplayModes[i]);
		}

		vPosInGroup.x += mpCBDisplayMode->GetSize().x + 10 * fScale;
		vPosInGroup.y = mpCBDisplayMode->GetLocalPosition().y;
			
		/////////////////////////////////
		// V-Sync
		mpChBVSync = mpGuiSet->CreateWidgetCheckBox(vPosInGroup, 0, kTranslate("OptionsMenu", "VSync"), pGroup);
		SetUpInput(NULL, mpChBVSync, false, kTranslate("OptionsMenu", "VSyncTip"));

		//		mpChBAdaptiveVSync = mpGuiSet->CreateWidgetCheckBox(vPosInGroup + cVector3f(mpChBVSync->GetSize().x+10,mpChBFullScreen->GetSize().y+10,0), 0, kTranslate("OptionsMenu","AdaptiveVSync"), pGroup);
		//		SetUpInput(NULL, mpChBAdaptiveVSync, false, kTranslate("OptionsMenu","AdaptiveVSyncTip"));
	}

	vPos.y += pGroup->GetSize().y + 15 * fScale;

	/////////////////////////////////
	// Texture Quality
	pLabel = mpGuiSet->CreateWidgetLabel(vPos, -1, kTranslate("OptionsMenu", "TexQuality"), apDummy);
	mpCBTextureSizeLevel = mpGuiSet->CreateWidgetComboBox(pLabel->GetLocalPosition() + cVector3f(0, pLabel->GetSize().y + 5 * fScale, 0), cVector2f(100, 25) * fScale, _W(""), apDummy);
	SetUpInput(pLabel, mpCBTextureSizeLevel, true, kTranslate("OptionsMenu", "TexQualityTip"));

	cMaterialManager* pMatMgr = gpBase->mpEngine->GetResources()->GetMaterialManager();
	tWStringVec vTexQualityStrings;
	vTexQualityStrings.push_back(kTranslate("OptionsMenu", "Low"));
	vTexQualityStrings.push_back(kTranslate("OptionsMenu", "Medium"));
	vTexQualityStrings.push_back(kTranslate("OptionsMenu", "High"));

	mpCBTextureSizeLevel->ClearItems();
	for (int i = 0; i < (int)vTexQualityStrings.size(); ++i)
		mpCBTextureSizeLevel->AddItem(vTexQualityStrings[i]);

	/////////////////////////////////
	// Gamma
	vPos.x += 140*fScale;

	pLabel = mpGuiSet->CreateWidgetLabel(vPos, -1, kTranslate("OptionsMenu", "Gamma"), apDummy);
	{
		cVector3f vLabelPos(0, pLabel->GetSize().y + 5 * fScale, 0);

		for(int i=0; i<2; i++)
		{
			vLabelPos.z += i;
			eGuiMaterial guiMat = (i == 0) ? eGuiMaterial_Alpha : eGuiMaterial_Additive;
			mpGammaImage[i] = mpGuiSet->CreateWidgetImage("menu_gamma.tga", vLabelPos, -1, guiMat, false, pLabel);
			mpGammaImage[i]->SetSize(mpGammaImage[i]->GetSize() * fScale);
		}

		SetUpInput(NULL, mpGammaImage[1], false, kTranslate("OptionsMenu", "GammaInstructions"));
		vLabelPos.y += mpGammaImage[1]->GetSize().y + 5.0f * fScale;

		mpSGamma = mpGuiSet->CreateWidgetSlider(eWidgetSliderOrientation_Horizontal, vLabelPos, cVector2f(mpGammaImage[1]->GetSize().x, 20 * fScale), 0, pLabel);
		SetUpInput(pLabel, mpSGamma, false, kTranslate("OptionsMenu", "GammaInstructions"));
		SetUpSlider(mpSGamma, mfGammaMin, mfGammaMax, mfGammaStep, kGuiCallback(GammaSlider_OnMove), &mpLGamma);
		mpSGamma->SetBarValueSize(2);

		vLabelPos.y += mpSGamma->GetSize().y + 4.0f * fScale;
	}

	/////////////////////////////////
	// FOV
	vPos.x += 240 * fScale;
	pLabel = mpGuiSet->CreateWidgetLabel(vPos, -1, kTranslate("OptionsMenu", "FieldOfView"), apDummy);//apTab
	{
		cVector3f vLabelPos(0, pLabel->GetSize().y + 5 * fScale, 0);

		mpSFOV = mpGuiSet->CreateWidgetSlider(eWidgetSliderOrientation_Horizontal, cVector3f(0, pLabel->GetSize().y + 5 * fScale, 0), cVector2f(150, 20) * fScale, 0, pLabel);
		SetUpInput(pLabel, mpSFOV, false, kTranslate("OptionsMenu", "FieldOfViewTip"));

		SetUpSlider(mpSFOV, mfFOVMin, mfFOVMax, mfFOVStep, kGuiCallback(FovSlider_OnMove), &mpLFov);

		vPos.y += mpSFOV->GetLocalPosition().y + mpSFOV->GetSize().y + 15 * fScale;
	}

	// Resolution Navigation
	mpCBResolution->SetFocusNavigation(eUIArrow_Down, mpCBTextureSizeLevel);
	mpCBResolution->SetFocusNavigation(eUIArrow_Right, mpCBDisplayMode);
	
	// Display Mode Navigation
	mpCBDisplayMode->SetFocusNavigation(eUIArrow_Right, mpChBVSync);
	mpCBDisplayMode->SetFocusNavigation(eUIArrow_Left, mpCBResolution);
	mpCBDisplayMode->SetFocusNavigation(eUIArrow_Down, mpSGamma);

	// VSync Navigation
	mpChBVSync->SetFocusNavigation(eUIArrow_Left, mpCBDisplayMode);
	mpChBVSync->SetFocusNavigation(eUIArrow_Down, mpSFOV);

	// Gamma Navigation
	mpSGamma->SetFocusNavigation(eUIArrow_Up, mpCBTextureSizeLevel);

	// Texture Resolution Navigation
	mpCBTextureSizeLevel->SetFocusNavigation(eUIArrow_Up, mpCBResolution);
	mpCBTextureSizeLevel->SetFocusNavigation(eUIArrow_Down, mpSGamma);
	mpCBTextureSizeLevel->SetFocusNavigation(eUIArrow_Right, mpSFOV);

	// FOV Navigation
	mpSFOV->SetFocusNavigation(eUIArrow_Up, mpChBVSync);
	mpSFOV->SetFocusNavigation(eUIArrow_Down, mpSGamma);
}

//-----------------------------------------------------------------------

void cLuxMainMenu_Options::AddAdvancedGfxOptions(cWidgetDummy* apDummy)
{
	const float fScale = mpGuiSkin->GetScale();
	float fBorderSize = 0;
	cVector3f vPos(fBorderSize, 6 * fScale + fBorderSize, 0.1f);
	float fItemSep = 180* fScale;
	float fItemSepInGroupY = fItemSep / 6;
	cVector2f vComboBoxesSizes = cVector2f(100, 25) * fScale;

	cWidgetFrame* pMainFrame = mpGuiSet->CreateWidgetFrame(cVector3f(0, 0, 1), cVector2f(550, 306) * fScale, false, apDummy, false, true);
	pMainFrame->SetDrawBackground(false);

	cWidgetLabel* pLabel = NULL;

	cVector2f vGroupSize = cVector2f(520, 70) * fScale;

	////////////////////////////
	// Texture
	cWidgetGroup* pGroup = mpGuiSet->CreateWidgetGroup(vPos, vGroupSize, kTranslate("OptionsMenu", "Material"), pMainFrame);
	{
		float fBorderSize = 15 * fScale;
		cVector3f vPosInGroup = cVector3f(fBorderSize, fBorderSize, 0.1f);

		////////////////////////////
		// Texture filter
		pLabel = mpGuiSet->CreateWidgetLabel(vPosInGroup, -1, kTranslate("OptionsMenu", "TexFilter"), pGroup);
		mpCBTextureFilter = mpGuiSet->CreateWidgetComboBox(cVector3f(0, pLabel->GetSize().y + 5 * fScale, 0), cVector2f(150, 25) * fScale, _W(""), pLabel);
		SetUpInput(pLabel, mpCBTextureFilter, false, kTranslate("OptionsMenu", "TexFilterTip"));

		vPosInGroup.x += fItemSep;

		/////////////////////////////
		// Anisotropy
		pLabel = mpGuiSet->CreateWidgetLabel(vPosInGroup, -1, kTranslate("OptionsMenu", "Anisotropy"), pGroup);
		mpCBAnisotropy = mpGuiSet->CreateWidgetComboBox(cVector3f(0, pLabel->GetSize().y + 5 * fScale, 0), cVector2f(100, 25) * fScale, _W(""), pLabel);
		SetUpInput(pLabel, mpCBAnisotropy, false, kTranslate("OptionsMenu", "AnisotropyTip"));

		vPosInGroup.x += fItemSep;

		/////////////////////////////
		// Parallax Quality
		pLabel = mpGuiSet->CreateWidgetLabel(vPosInGroup, -1, kTranslate("Launcher", "Parallax"), pGroup);
		mpCBParallaxQuality = mpGuiSet->CreateWidgetComboBox(cVector3f(0, pLabel->GetSize().y + 5 * fScale, 0), cVector2f(100, 25) * fScale, _W(""), pLabel);
		SetUpInput(pLabel, mpCBParallaxQuality, true, kTranslate("OptionsMenu", "ParallaxQualityTip"));

		pGroup->SetVisible(false);
	}

	/////////////////////////////
	// Lighting Group
	pGroup = mpGuiSet->CreateWidgetGroup(vPos, vGroupSize, kTranslate("OptionsMenu", "Lighting"), pMainFrame);
	{
		///////////////////////////////
		//// Shadows Active
		//mpChBShadows = mpGuiSet->CreateWidgetCheckBox(vPosInGroup, 0, kTranslate("OptionsMenu", "Shadows"), pGroup);
		//SetUpInput(NULL, mpChBShadows, false, kTranslate("OptionsMenu", "ShadowsTip"));

		////vPosInGroup.x += mpChBShadows->GetSize().x + 15;
		//vPosInGroup.x += fItemSep;

		///////////////////////////////
		//// Shadow Quality
		//pLabel = mpGuiSet->CreateWidgetLabel(vPosInGroup, -1, kTranslate("OptionsMenu", "ShadowQuality"), pGroup);
		//mpCBShadowQuality = mpGuiSet->CreateWidgetComboBox(cVector3f(0, pLabel->GetSize().y + 5, 0), cVector2f(100, 25), _W(""), pLabel);
		//SetUpInput(pLabel, mpCBShadowQuality, true, kTranslate("OptionsMenu", "ShadowQualityTip"));

		////vPosInGroup.x += mpCBShadowQuality->GetSize().x + 15;
		//vPosInGroup.x += fItemSep;

		///////////////////////////////
		//// Shadow Resolution
		//pLabel = mpGuiSet->CreateWidgetLabel(vPosInGroup, -1, kTranslate("OptionsMenu", "ShadowRes"), pGroup);
		//mpCBShadowRes = mpGuiSet->CreateWidgetComboBox(cVector3f(0, pLabel->GetSize().y + 5, 0), cVector2f(100, 25), _W(""), pLabel);
		//SetUpInput(pLabel, mpCBShadowRes, true, kTranslate("OptionsMenu", "ShadowResTip"));
		
		///////////////////////////
		// Shadows
		// 1) Setup
		float fBorderSize = 15 * fScale;
		cVector3f vPosInGroup = cVector3f(fBorderSize, fBorderSize, 0.1f);

		pLabel = mpGuiSet->CreateWidgetLabel(vPosInGroup, -1, kTranslate("OptionsMenu", "Shadows"), pGroup);
		mpCBShadows = mpGuiSet->CreateWidgetComboBox(vPosInGroup + cVector3f(0, pLabel->GetSize().y + 5 * fScale, 0), vComboBoxesSizes, _W(""), pGroup);
		SetUpInput(pLabel, mpCBShadows, true, kTranslate("OptionsMenu", "ShadowsTip"));

		// 2) Options
		for (int i = 0; i < eLuxOptionsSettingsLevels_LastEnum; ++i)
			mpCBShadows->AddItem(kTranslate("OptionsMenu", GraphicSettingLevelToString((eLuxOptionsSettingsLevels)i)));

		///////////////////////////
		// Ambient Occlusion
		// 1) Setup
		vPosInGroup.x += fItemSep;

		pLabel = mpGuiSet->CreateWidgetLabel(vPosInGroup, -1, kTranslate("OptionsMenu", "SSAO"), pGroup);
		mpCBSSAO = mpGuiSet->CreateWidgetComboBox(vPosInGroup + cVector3f(0, pLabel->GetSize().y + 5 * fScale, 0), vComboBoxesSizes, _W(""), pGroup);
		SetUpInput(pLabel, mpCBSSAO, true, kTranslate("OptionsMenu", "SSAOTip"));

		// 2) Options
		for (int i = 0; i < eLuxOptionsSettingsLevels_LastEnum; ++i)
			mpCBSSAO->AddItem(kTranslate("OptionsMenu", GraphicSettingLevelToString((eLuxOptionsSettingsLevels)i)));

		///////////////////////////
		// Light-source shadows
		vPosInGroup.x += fItemSep;
		vPosInGroup.y = mpCBSSAO->GetLocalPosition().y - pLabel->GetSize().y*.5f;
		mpChBLightSourceShadows = mpGuiSet->CreateWidgetCheckBox(vPosInGroup, 0, kTranslate("OptionsMenu", "LightSourceShadows"), pGroup);
		SetUpInput(NULL, mpChBLightSourceShadows, false, kTranslate("OptionsMenu", "LightSourceShadowsTip"));

		//// Set up values
		//tWStringVec vOptionStrings;
		//vOptionStrings.push_back(kTranslate("OptionsMenu", "Low"));
		//vOptionStrings.push_back(kTranslate("OptionsMenu", "Medium"));
		//vOptionStrings.push_back(kTranslate("OptionsMenu", "High"));

		//mpCBShadowQuality->ClearItems();
		//mpCBShadowRes->ClearItems();
		//mpCBParallaxQuality->ClearItems();
		//for (int i = 0; i < (int)vOptionStrings.size(); ++i)
		//{
		//	mpCBShadowQuality->AddItem(vOptionStrings[i]);
		//	mpCBShadowRes->AddItem(vOptionStrings[i]);
		//}

		//mpCBParallaxQuality->AddItem(kTranslate("Launcher", "Off"));
		//mpCBParallaxQuality->AddItem(kTranslate("Launcher", "On"));//Skipping medium since high and medium is really the same!
	}

	vPos.y += pGroup->GetSize().y + 10 * fScale;

	////////////////////////////
	// Post Effects
	float fGroupSizeMul = 1.5f;
	pGroup = mpGuiSet->CreateWidgetGroup(vPos, cVector2f(vGroupSize.x, vGroupSize.y* fGroupSizeMul), kTranslate("OptionsMenu", "PostEffects"), pMainFrame);
	{
		float fBorderSize = 15 * fScale;
		float fInputSep = 10 * fScale;
		cVector3f vPosInGroup = cVector3f(fBorderSize, fBorderSize, 0.1f);

		////////////////////////////
		// Image trail & Motion blur
		// 1) Setup
		pLabel = mpGuiSet->CreateWidgetLabel(vPosInGroup, -1, kTranslate("OptionsMenu", "ImageTrail"), pGroup);
		mpCBMotionBlur = mpGuiSet->CreateWidgetComboBox(vPosInGroup + cVector3f(0, pLabel->GetSize().y + 5 * fScale, 0), vComboBoxesSizes, _W(""), pGroup);
		SetUpInput(pLabel, mpCBMotionBlur, false, kTranslate("OptionsMenu", "ImageTrailTip"));

		// 2) Options
		for (int i = 0; i < eLuxOptionsSettingsLevels_LastEnum; ++i)
			mpCBMotionBlur->AddItem(kTranslate("OptionsMenu", "ImageTrail_" + GraphicSettingLevelToString((eLuxOptionsSettingsLevels)i)));

		////////////////////////////
		// Color Grading
		// 1) Setup
		vPosInGroup.x += fItemSep;

		pLabel = mpGuiSet->CreateWidgetLabel(vPosInGroup, -1, kTranslate("OptionsMenu", "ColorGrade"), pGroup);
		mpCBColorGrade = mpGuiSet->CreateWidgetComboBox(vPosInGroup + cVector3f(0, pLabel->GetSize().y + 5 * fScale, 0), vComboBoxesSizes, _W(""), pGroup);
		SetUpInput(pLabel, mpCBColorGrade, false, kTranslate("OptionsMenu", "ColorGradeTip"));

		// 2) Options
		for (int i = 0; i < eLuxOptionsSettingsLevels_LastEnum; ++i)
			mpCBColorGrade->AddItem(kTranslate("OptionsMenu", GraphicSettingLevelToString((eLuxOptionsSettingsLevels)i)));

		////////////////////////////
		// Lens Distortion
		// 1) Setup
		vPosInGroup.x += fItemSep;

		pLabel = mpGuiSet->CreateWidgetLabel(vPosInGroup, -1, kTranslate("OptionsMenu", "LensDistortion"), pGroup);
		mpCBLensDistortion = mpGuiSet->CreateWidgetComboBox(vPosInGroup + cVector3f(0, pLabel->GetSize().y + 5 * fScale, 0), vComboBoxesSizes, _W(""), pGroup);
		SetUpInput(pLabel, mpCBLensDistortion, false, kTranslate("OptionsMenu", "LensDistortionTip"));

		// 2) Options
		for (int i=0; i<eLuxOptionsSettingsLevels_LastEnum; ++i)
			mpCBLensDistortion->AddItem(kTranslate("OptionsMenu", GraphicSettingLevelToString((eLuxOptionsSettingsLevels)i)));

		////////////////////////////
		// Bloom
		vPosInGroup.y = mpCBMotionBlur->GetLocalPosition().y + fItemSepInGroupY;
		vPosInGroup.x = mpCBColorGrade->GetLocalPosition().x;
		
		mpChBBloom = mpGuiSet->CreateWidgetCheckBox(vPosInGroup, 0, kTranslate("OptionsMenu", "Bloom"), pGroup);
		SetUpInput(NULL, mpChBBloom, false, kTranslate("OptionsMenu", "BloomTip"));

		////////////////////////////
		// Insanity
		vPosInGroup.x = mpCBLensDistortion->GetLocalPosition().x;

		mpChBInsanity = mpGuiSet->CreateWidgetCheckBox(vPosInGroup, 0, kTranslate("OptionsMenu", "Insanity"), pGroup);
		SetUpInput(NULL, mpChBInsanity, false, kTranslate("OptionsMenu", "InsanityTip"));

		////////////////////////////
		// Radial Blur
		vPosInGroup.x = mpCBMotionBlur->GetLocalPosition().x;
		
		mpChBRadialBlur = mpGuiSet->CreateWidgetCheckBox(vPosInGroup, 0, kTranslate("OptionsMenu", "RadialBlur"), pGroup);
		SetUpInput(NULL, mpChBRadialBlur, false, kTranslate("OptionsMenu", "RadialBlurTip"));

		
	}

	vPos.y += pGroup->GetSize().y + 10 * fScale;

	////////////////////////////
	// Water Group
	//pGroup = mpGuiSet->CreateWidgetGroup(vPos, vGroupSize, _W("Water"), pMainFrame);
	//{
	//	float fBorderSize = 15;
	//	cVector3f vPosInGroup = cVector3f(fBorderSize, fBorderSize, 0.1f);
	//}

	//vPos.x = fBorderSize;
	//vPos.y += pGroup->GetSize().y + 10;

	////////////////////////////
	// Misc
	pGroup = mpGuiSet->CreateWidgetGroup(vPos, cVector2f(vGroupSize.x, vGroupSize.y * fGroupSizeMul), kTranslate("KeyConfig", "Misc"), pMainFrame);
	{
		float fBorderSize = 15 * fScale;
		cVector3f vPosInGroup = cVector3f(fBorderSize, fBorderSize, 0.1f);

		///////////////////////////
		// FXAA
		mpChBFXAA = mpGuiSet->CreateWidgetCheckBox(vPosInGroup, 0, kTranslate("OptionsMenu", "FullscreenSmooth"), pGroup);
		SetUpInput(NULL, mpChBFXAA, false, kTranslate("OptionsMenu", "EdgeSmoothTip"));

		vPosInGroup.x += fItemSep;
		vPosInGroup.y = fBorderSize;

		///////////////////////////
		// Transparency quality
		pLabel = mpGuiSet->CreateWidgetLabel(vPosInGroup, -1, kTranslate("OptionsMenu", "TransparentQuality"), pGroup);
		mpCBTranspQuality = mpGuiSet->CreateWidgetComboBox(vPosInGroup + cVector3f(0, pLabel->GetSize().y + 5 * fScale, 0), vComboBoxesSizes, _W(""), pGroup);
		SetUpInput(NULL, mpCBTranspQuality, true, kTranslate("OptionsMenu", "TransparentQualityTip"));

		for (int i = eLuxOptionsSettingsLevels_Low; i < eLuxOptionsSettingsLevels_LastEnum; ++i)
			mpCBTranspQuality->AddItem(kTranslate("OptionsMenu", GraphicSettingLevelToString((eLuxOptionsSettingsLevels)i)));

		vPosInGroup.y += pLabel->GetSize().y + mpCBTranspQuality->GetSize().y + 10 * fScale;

		///////////////////////////
		// Refraction
		pLabel = mpGuiSet->CreateWidgetLabel(vPosInGroup, -1, kTranslate("OptionsMenu", "Refraction"), pGroup);
		mpCBRefraction = mpGuiSet->CreateWidgetComboBox(vPosInGroup + cVector3f(0, pLabel->GetSize().y + 5 * fScale, 0), vComboBoxesSizes, _W(""), pGroup);
		SetUpInput(pLabel, mpCBRefraction, true, kTranslate("OptionsMenu", "RefractionTip"));

		for (int i = 0; i < eLuxOptionsSettingsLevels_LastEnum; ++i)
			mpCBRefraction->AddItem(kTranslate("OptionsMenu", GraphicSettingLevelToString((eLuxOptionsSettingsLevels)i)));

		///////////////////////////
		// Fog Dither
		vPosInGroup.x += fItemSep;
		vPosInGroup.y = mpCBTranspQuality->GetLocalPosition().y;
		mpChBFogAntiBand = mpGuiSet->CreateWidgetCheckBox(vPosInGroup, 0, kTranslate("OptionsMenu", "FogAntiBand"), pGroup);
		SetUpInput(NULL, mpChBFogAntiBand, false, kTranslate("OptionsMenu", "FogAntiBandTip"));

		///////////////////////////
		// Sharpness
		vPosInGroup.x = fBorderSize;
		vPosInGroup.y = mpChBFXAA->GetSize().y + 10 * fScale + fBorderSize;
		pLabel = mpGuiSet->CreateWidgetLabel(vPosInGroup, -1, kTranslate("OptionsMenu", "Sharpen"), pGroup);
		mpSSharpness = mpGuiSet->CreateWidgetSlider(eWidgetSliderOrientation_Horizontal, 
			cVector3f(0, pLabel->GetSize().y + 5 * fScale, 0),
			cVector2f(fItemSep*.75f, 20 * fScale),
			0, pLabel);
		
		SetUpInput(pLabel, mpSSharpness, false, kTranslate("OptionsMenu", "SharpenTip"));
		SetUpSlider(mpSSharpness, mfSharpenMin, mfSharpenMax, mfSharpenStep, kGuiCallback(SharpnessSlider_OnMove), &mpLSharpness);
	}


	////////////////////////////
	// Setup gamepad navigation
	
	//Refraction
	mpCBRefraction->SetFocusNavigation(eUIArrow_Up, mpCBTranspQuality);
	mpCBRefraction->SetFocusNavigation(eUIArrow_Left, mpSSharpness);
	mpCBRefraction->SetFocusNavigation(eUIArrow_Right, mpChBFogAntiBand);

	//Sharpness
	mpSSharpness->SetFocusNavigation(eUIArrow_Up, mpChBFXAA);

	//FXAA
	mpChBFXAA->SetFocusNavigation(eUIArrow_Up, mpChBRadialBlur);
	mpChBFXAA->SetFocusNavigation(eUIArrow_Down, mpSSharpness);
	mpChBFXAA->SetFocusNavigation(eUIArrow_Right, mpCBTranspQuality);

	//World Refl.
	mpCBTranspQuality->SetFocusNavigation(eUIArrow_Up, mpChBBloom);
	mpCBTranspQuality->SetFocusNavigation(eUIArrow_Down, mpCBRefraction);
	mpCBTranspQuality->SetFocusNavigation(eUIArrow_Right, mpChBFogAntiBand);
	mpCBTranspQuality->SetFocusNavigation(eUIArrow_Left, mpChBFXAA);

	//Fog Dither
	mpChBFogAntiBand->SetFocusNavigation(eUIArrow_Up, mpChBInsanity);
	mpChBFogAntiBand->SetFocusNavigation(eUIArrow_Left, mpCBTranspQuality);

	//Radial Blur
	mpChBRadialBlur->SetFocusNavigation(eUIArrow_Up, mpCBMotionBlur);
	mpChBRadialBlur->SetFocusNavigation(eUIArrow_Down, mpChBFXAA);
	mpChBRadialBlur->SetFocusNavigation(eUIArrow_Right, mpChBBloom);
	
	//Bloom
	mpChBBloom->SetFocusNavigation(eUIArrow_Up, mpCBColorGrade);
	mpChBBloom->SetFocusNavigation(eUIArrow_Down, mpCBTranspQuality);
	mpChBBloom->SetFocusNavigation(eUIArrow_Right, mpChBInsanity);
	mpChBBloom->SetFocusNavigation(eUIArrow_Left, mpChBRadialBlur);

	//Insanity
	mpChBInsanity->SetFocusNavigation(eUIArrow_Up, mpCBLensDistortion);
	mpChBInsanity->SetFocusNavigation(eUIArrow_Down, mpChBFogAntiBand);
	mpChBInsanity->SetFocusNavigation(eUIArrow_Left, mpChBBloom);

	//Motion Blur
	mpCBMotionBlur->SetFocusNavigation(eUIArrow_Up, mpCBShadows);
	mpCBMotionBlur->SetFocusNavigation(eUIArrow_Down, mpChBRadialBlur);
	mpCBMotionBlur->SetFocusNavigation(eUIArrow_Right, mpCBColorGrade);

	//Color Grading
	mpCBColorGrade->SetFocusNavigation(eUIArrow_Up, mpCBSSAO);
	mpCBColorGrade->SetFocusNavigation(eUIArrow_Down, mpChBBloom);
	mpCBColorGrade->SetFocusNavigation(eUIArrow_Right, mpCBLensDistortion);
	mpCBColorGrade->SetFocusNavigation(eUIArrow_Left, mpCBMotionBlur);

	//Lens Dist
	mpCBLensDistortion->SetFocusNavigation(eUIArrow_Up, mpChBLightSourceShadows);
	mpCBLensDistortion->SetFocusNavigation(eUIArrow_Down, mpChBInsanity);
	mpCBLensDistortion->SetFocusNavigation(eUIArrow_Left, mpCBColorGrade);

	//Shadows
	mpCBShadows->SetFocusNavigation(eUIArrow_Down, mpCBMotionBlur);
	mpCBShadows->SetFocusNavigation(eUIArrow_Right, mpCBSSAO);

	//SSAO
	mpCBSSAO->SetFocusNavigation(eUIArrow_Down, mpCBColorGrade);
	mpCBSSAO->SetFocusNavigation(eUIArrow_Right, mpChBLightSourceShadows);
	mpCBSSAO->SetFocusNavigation(eUIArrow_Left, mpCBShadows);

	//Light-source Shadows
	mpChBLightSourceShadows->SetFocusNavigation(eUIArrow_Down, mpCBLensDistortion);
	mpChBLightSourceShadows->SetFocusNavigation(eUIArrow_Left, mpCBSSAO);
}

//-----------------------------------------------------------------------

void cLuxMainMenu_Options::AddInputOptions(cWidgetTab* apTab)
{
	const float fScale = mpGuiSkin->GetScale();

	float fBorderSize = 15* fScale;
	cVector3f vPos(fBorderSize, 6 * fScale + fBorderSize + 10 * fScale, 0.1f);
	const cVector2f vSliderSize = cVector2f(apTab->GetSize().x / 3 - fBorderSize * 2, 20 * fScale);

	/////////////////////////////
	// Mouse Sensitivity
	cWidgetLabel* pLabel = mpGuiSet->CreateWidgetLabel(vPos, -1, kTranslate("OptionsMenu", "MouseSensitivity"), apTab);
	mpSMouseSensitivity = mpGuiSet->CreateWidgetSlider(eWidgetSliderOrientation_Horizontal, cVector3f(0, pLabel->GetSize().y + 5 * fScale, 0), vSliderSize, 0, pLabel);
	SetUpInput(pLabel, mpSMouseSensitivity, false, kTranslate("OptionsMenu", "MouseSensitivityTip"));
	SetUpSlider(mpSMouseSensitivity, mfMouseSensitivityMin, mfMouseSensitivityMax, mfMouseSensitivityStep, kGuiCallback(MouseSensitivitySlider_OnMove), &mpLMouseSensitivity);

	vPos.y += mpSMouseSensitivity->GetLocalPosition().y + mpSMouseSensitivity->GetSize().y + 10 * fScale;

	/////////////////////////////
	// Invert Mouse
	mpChBInvertMouse = mpGuiSet->CreateWidgetCheckBox(vPos, 0, kTranslate("OptionsMenu", "InvertMouse"), apTab);
	SetUpInput(NULL, mpChBInvertMouse, false, kTranslate("OptionsMenu", "InvertMouseTip"));

	const float fOldPosX = vPos.x;
	vPos.x = apTab->GetSize().x * (1.0f/3.0f);

	/////////////////////////////
	// Smooth Mouse
	mpChBSmoothMouse = mpGuiSet->CreateWidgetCheckBox(vPos, 0, kTranslate("OptionsMenu", "SmoothMouse"), apTab);
	SetUpInput(NULL, mpChBSmoothMouse, false, kTranslate("OptionsMenu", "SmoothMouseTip"));
	
	vPos.x = apTab->GetSize().x * (2.0f / 3.0f);
	
	/////////////////////////////
	// Smooth Mouse Strength
 	pLabel = mpGuiSet->CreateWidgetLabel(0, -1, kTranslate("OptionsMenu", "MouseSmoothAmount"), apTab);
	pLabel->SetPosition(cVector3f(vPos.x, vPos.y -= pLabel->GetSize().y + 5 * fScale, vPos.z));
	mpSMouseSmoothAmount = mpGuiSet->CreateWidgetSlider(eWidgetSliderOrientation_Horizontal, cVector3f(0, pLabel->GetSize().y + 5 * fScale, 0), vSliderSize, 0, pLabel);
	SetUpInput(pLabel, mpSMouseSmoothAmount, false, kTranslate("OptionsMenu", "MouseSmoothAmountTip"));
	SetUpSlider(mpSMouseSmoothAmount, mfMouseSmoothMin, mfMouseSmoothMax, mfMouseSmoothStep, kGuiCallback(MouseSmoothAmountSlider_OnMove), &mpLMouseSmoothAmount);

	vPos.x = fOldPosX;
	vPos.y = mpChBInvertMouse->GetLocalPosition().y + mpChBInvertMouse->GetSize().y + 20 * fScale;

	//////////////////////////////////////////////////
	// Gamepad stuff
	mpChBGamepadInvertLook		= NULL;
	mpLGamepadLookSensitivity	= NULL;
	mpSGamepadLookSensitivity	= NULL;
	mpSGamepadDeadzone			= NULL;

	/////////////////////////////
	// Gamepad Sensitivity
	pLabel = mpGuiSet->CreateWidgetLabel(vPos, -1, kTranslate("OptionsMenu", "GamepadLookSensitivity"), apTab);
	mpSGamepadLookSensitivity = mpGuiSet->CreateWidgetSlider(eWidgetSliderOrientation_Horizontal, cVector3f(0, pLabel->GetSize().y + 5 * fScale, 0), vSliderSize, 0, pLabel);
	SetUpInput(pLabel, mpSGamepadLookSensitivity, false, kTranslate("OptionsMenu", "GamepadLookSensitivityTip"));
	SetUpSlider(mpSGamepadLookSensitivity, mfGamepadLookSensitivityMin, mfGamepadLookSensitivityMax, mfGamepadLookSensitivityStep, kGuiCallback(GamepadLookSensitivitySlider_OnMove), &mpLGamepadLookSensitivity);

	vPos.y += mpSGamepadLookSensitivity->GetLocalPosition().y + mpSGamepadLookSensitivity->GetSize().y + 5 * fScale;

	/////////////////////////////
	// Gamepad Deadzone
	pLabel = mpGuiSet->CreateWidgetLabel(vPos, -1, kTranslate("OptionsMenu", "GamepadDeadzone"), apTab);
	mpSGamepadDeadzone = mpGuiSet->CreateWidgetSlider(eWidgetSliderOrientation_Horizontal, cVector3f(0, pLabel->GetSize().y + 5 * fScale, 0), vSliderSize, 0, pLabel);
	SetUpInput(pLabel, mpSGamepadDeadzone, false, kTranslate("OptionsMenu", "GamepadDeadzoneTip"));
	SetUpSlider(mpSGamepadDeadzone, mfGamepadDeadzoneMin, mfGamepadDeadzoneMax, mfGamepadDeadzoneStep, kGuiCallback(GamepadDeadzoneSlider_OnMove), &mpLGamepadDeadzone);

	vPos.y += mpSGamepadDeadzone->GetLocalPosition().y + mpSGamepadDeadzone->GetSize().y + 10 * fScale;

	/////////////////////////////
	// Buttons Icon style
	pLabel = mpGuiSet->CreateWidgetLabel(vPos, -1, kTranslate("OptionsMenu", "ButtonIconStyle"), apTab);
	mpCBButtonIconStyle = mpGuiSet->CreateWidgetComboBox(vPos + cVector3f(0, pLabel->GetSize().y + 5 * fScale, 0), vSliderSize, _W(""), apTab);
	SetUpInput(pLabel, mpCBButtonIconStyle, false, kTranslate("OptionsMenu", "ButtonIconStyleTip"));

	mpCBButtonIconStyle->AddItem(kTranslate("OptionsMenu", "ButtonIconStyle1"));
	mpCBButtonIconStyle->AddItem(kTranslate("OptionsMenu", "ButtonIconStyle2"));
	
	vPos.y += mpCBButtonIconStyle->GetSize().y + pLabel->GetSize().y + 20 * fScale;

	/////////////////////////////
	// Invert Gamepad look
	mpChBGamepadInvertLook = mpGuiSet->CreateWidgetCheckBox(vPos, 0, kTranslate("OptionsMenu", "InvertGamepadLook"), apTab);
	SetUpInput(NULL, mpChBGamepadInvertLook, false, kTranslate("OptionsMenu", "InvertGamepadLookTip"));

	vPos.x = apTab->GetSize().x * (1.0f/3.0f);

	/////////////////////////////
	// Smooth Gamepad look
	mpChBSmoothGamepad = mpGuiSet->CreateWidgetCheckBox(vPos, 0, kTranslate("OptionsMenu", "SmoothGamepadLook"), apTab);
	SetUpInput(NULL, mpChBSmoothGamepad, false, kTranslate("OptionsMenu", "SmoothGamepadLookTip"));

	vPos.x = apTab->GetSize().x * (2.0f / 3.0f);

	/////////////////////////////
	// Smooth Gamepad Strength
	pLabel = mpGuiSet->CreateWidgetLabel(0, -1, kTranslate("OptionsMenu", "GamepadSmoothAmount"), apTab);
	pLabel->SetPosition(cVector3f(vPos.x, vPos.y -= pLabel->GetSize().y + 5 * fScale, vPos.z));
	mpSGamepadSmoothAmount = mpGuiSet->CreateWidgetSlider(eWidgetSliderOrientation_Horizontal, cVector3f(0, pLabel->GetSize().y + 5 * fScale, 0), vSliderSize, 0, pLabel);
	SetUpInput(pLabel, mpSGamepadSmoothAmount, false, kTranslate("OptionsMenu", "GamepadSmoothAmountTip"));
	SetUpSlider(mpSGamepadSmoothAmount, mfGamepadSmoothMin, mfGamepadSmoothMax, mfGamepadSmoothStep, kGuiCallback(GamepadSmoothAmountSlider_OnMove), &mpLGamepadSmoothAmount);

	const float fButSizeY = 25 * fScale;
	vPos.x = mpChBSmoothGamepad->GetLocalPosition().x;
	vPos.y = apTab->GetSize().y - fButSizeY - fBorderSize * 2;

	/////////////////////////////
	// Toggle Run
	mpChBToggleRun = mpGuiSet->CreateWidgetCheckBox(vPos, 0, kTranslate("OptionsMenu", "ToggleRun"), apTab);
	SetUpInput(NULL, mpChBToggleRun, false, kTranslate("OptionsMenu", "ToggleRunTip"));

	//////////////////////////////
	// Key Config Button
	vPos.x = fOldPosX;
	
	mpBKeyConfig = mpGuiSet->CreateWidgetButton(vPos, cVector2f(vSliderSize.x, 25 * fScale), kTranslate("OptionsMenu", "KeyConfigButton"), apTab);
	SetUpInput(NULL, mpBKeyConfig, false, kTranslate("OptionsMenu", "KeyConfigButtonTip"));
	mpBKeyConfig->AddCallback(eGuiMessage_ButtonPressed, this, kGuiCallback(PressKeyConfig));

	//////////////////////////////////////////////////////////////////////////////////
	// Set up navigation
	apTab->SetUserData(mpBKeyConfig);
	apTab->GetTabLabel()->SetUserData(mpChBInvertMouse);

	mpSMouseSensitivity->SetFocusNavigation(eUIArrow_Down, mpChBInvertMouse);
	
	mpChBInvertMouse->SetFocusNavigation(eUIArrow_Up, mpSMouseSensitivity);
	mpChBInvertMouse->SetFocusNavigation(eUIArrow_Right, mpChBSmoothMouse);
	mpChBInvertMouse->SetFocusNavigation(eUIArrow_Down, mpSGamepadLookSensitivity);

	mpChBSmoothMouse->SetFocusNavigation(eUIArrow_Up, mpSMouseSensitivity);
	mpChBSmoothMouse->SetFocusNavigation(eUIArrow_Left, mpChBInvertMouse);
	mpChBSmoothMouse->SetFocusNavigation(eUIArrow_Down, mpSGamepadLookSensitivity);
	mpChBSmoothMouse->SetFocusNavigation(eUIArrow_Right, mpSMouseSmoothAmount);

	mpSMouseSmoothAmount->SetFocusNavigation(eUIArrow_Up, mpSMouseSensitivity);
	mpSMouseSmoothAmount->SetFocusNavigation(eUIArrow_Down, mpSGamepadLookSensitivity);

	mpSGamepadLookSensitivity->SetFocusNavigation(eUIArrow_Up, mpChBInvertMouse);
	mpSGamepadLookSensitivity->SetFocusNavigation(eUIArrow_Down, mpSGamepadDeadzone);

	mpSGamepadDeadzone->SetFocusNavigation(eUIArrow_Up, mpSGamepadLookSensitivity);
	mpSGamepadDeadzone->SetFocusNavigation(eUIArrow_Down, mpCBButtonIconStyle);

	mpCBButtonIconStyle->SetFocusNavigation(eUIArrow_Up, mpSGamepadDeadzone);
	mpCBButtonIconStyle->SetFocusNavigation(eUIArrow_Down, mpChBGamepadInvertLook);

	mpChBGamepadInvertLook->SetFocusNavigation(eUIArrow_Up, mpCBButtonIconStyle);
	mpChBGamepadInvertLook->SetFocusNavigation(eUIArrow_Down, mpBKeyConfig);
	mpChBGamepadInvertLook->SetFocusNavigation(eUIArrow_Right, mpChBSmoothGamepad);

	mpChBSmoothGamepad->SetFocusNavigation(eUIArrow_Right, mpSGamepadSmoothAmount);
	mpChBSmoothGamepad->SetFocusNavigation(eUIArrow_Left, mpChBGamepadInvertLook);
	mpChBSmoothGamepad->SetFocusNavigation(eUIArrow_Up, mpCBButtonIconStyle);
	mpChBSmoothGamepad->SetFocusNavigation(eUIArrow_Down, mpChBToggleRun);

	mpSGamepadSmoothAmount->SetFocusNavigation(eUIArrow_Up, mpCBButtonIconStyle);
	mpSGamepadSmoothAmount->SetFocusNavigation(eUIArrow_Down, mpChBToggleRun);

	mpChBToggleRun->SetFocusNavigation(eUIArrow_Down, mpBOK);
	mpChBToggleRun->SetFocusNavigation(eUIArrow_Up, mpChBSmoothGamepad);
	mpChBToggleRun->SetFocusNavigation(eUIArrow_Left, mpBKeyConfig);
	mpChBToggleRun->SetFocusNavigation(eUIArrow_Right, mpSGamepadSmoothAmount);

	mpBKeyConfig->SetFocusNavigation(eUIArrow_Right, mpChBToggleRun);
	mpBKeyConfig->SetFocusNavigation(eUIArrow_Up, mpChBGamepadInvertLook);
	mpBKeyConfig->SetFocusNavigation(eUIArrow_Down, mpBOK);
}

//-----------------------------------------------------------------------

void cLuxMainMenu_Options::AddSoundOptions(cWidgetTab* apTab)
{
	const float fScale = mpGuiSkin->GetScale();

	float fBorderSize = 15* fScale;
	cVector3f vPos(fBorderSize, 6 * fScale + fBorderSize + 10 * fScale, 0.1f);

	/////////////////////////////
	// Sound Device selector
	cWidgetLabel* pLabel = mpGuiSet->CreateWidgetLabel(vPos, -1, kTranslate("OptionsMenu", "SoundDevice"), apTab);
	vPos.y += pLabel->GetSize().y + 5 * fScale;

	mpCBSndDevice = mpGuiSet->CreateWidgetComboBox(vPos, cVector2f(apTab->GetSize().x - fBorderSize*2, 25 * fScale), _W(""), apTab);
	SetUpInput(pLabel, mpCBSndDevice, true, kTranslate("OptionsMenu", "SoundDeviceTip"));

	vPos.y += mpCBSndDevice->GetSize().y + 15 * fScale;

	/////////////////////////////
	// Sound Master Volume
	pLabel = mpGuiSet->CreateWidgetLabel(vPos, -1, kTranslate("OptionsMenu", "Volume"), apTab);
	mpSVolume = mpGuiSet->CreateWidgetSlider(eWidgetSliderOrientation_Horizontal, 
		vPos + cVector3f(0, pLabel->GetSize().y + 5 * fScale, 0), cVector2f(apTab->GetSize().x/3 - fBorderSize * 2, 20 * fScale), 0, apTab);
	SetUpInput(pLabel, mpSVolume, false, kTranslate("OptionsMenu", "VolumeTip"));
	SetUpSlider(mpSVolume, mfVolumeMin, mfVolumeMax, mfVolumeStep, kGuiCallback(SoundSlider_OnMove), &mpLVolume);

	vPos.y += mpSVolume->GetSize().y + 30 * fScale;

	/////////////////////////////
	// Music Volume
	pLabel = mpGuiSet->CreateWidgetLabel(vPos, -1, kTranslate("OptionsMenu", "MusicVolume"), apTab);
	mpSMusic = mpGuiSet->CreateWidgetSlider(eWidgetSliderOrientation_Horizontal,
		vPos + cVector3f(0, pLabel->GetSize().y + 5 * fScale, 0), cVector2f(apTab->GetSize().x / 3 - fBorderSize * 2, 20 * fScale), 0, apTab);
	SetUpInput(pLabel, mpSMusic, false, kTranslate("OptionsMenu", "MusicVolumeTip"));
	SetUpSlider(mpSMusic, mfMusicMin, mfMusicMax, mfMusicStep, kGuiCallback(MusicSlider_OnMove), &mpLMusic);

	vPos.y += mpSMusic->GetSize().y + 30 * fScale;

	/////////////////////////////
	// Voice Volume
	pLabel = mpGuiSet->CreateWidgetLabel(vPos, -1, kTranslate("OptionsMenu", "VoiceVolume"), apTab);
	mpSVoice = mpGuiSet->CreateWidgetSlider(eWidgetSliderOrientation_Horizontal,
		vPos + cVector3f(0, pLabel->GetSize().y + 5 * fScale, 0), cVector2f(apTab->GetSize().x / 3 - fBorderSize * 2, 20 * fScale), 0, apTab);
	
	tWString sVoiceTip = kTranslate("OptionsMenu", "VoiceVolumeTip");

	if(gpBase->mpCustomStory || gpBase->mbGameFullConversion)
		sVoiceTip += _W(" ") + kTranslate("OptionsMenu", "VoiceVolumeTipCS");

	SetUpInput(pLabel, mpSVoice, false, sVoiceTip);
	SetUpSlider(mpSVoice, mfVoiceMin, mfVoiceMax, mfVoiceStep, kGuiCallback(VoiceSlider_OnMove), &mpLVoice);

	vPos.y += mpSVoice->GetSize().y + 30 * fScale;

	/////////////////////////////
	// Reverb
	mpChBReverb = mpGuiSet->CreateWidgetCheckBox(vPos, 0, kTranslate("OptionsMenu", "Reverb"), apTab);
	SetUpInput(NULL, mpChBReverb, false, kTranslate("OptionsMenu", "ReverbTip"));
	vPos.x = ((apTab->GetSize().x - fBorderSize * 2) / 3);

	/////////////////////////////
	// HRTF
	mpChBHRTF = mpGuiSet->CreateWidgetCheckBox(vPos, 0, kTranslate("OptionsMenu", "HRTF"), apTab);
	SetUpInput(NULL, mpChBHRTF, true, kTranslate("OptionsMenu", "HRTFTip"));
	vPos.x = ((apTab->GetSize().x - fBorderSize * 2) / 3)*2;

	/////////////////////////////
	// Occlusion
	mpChBOcclusion = mpGuiSet->CreateWidgetCheckBox(vPos, 0, kTranslate("OptionsMenu", "SoundOcclusion"), apTab);
	SetUpInput(NULL, mpChBOcclusion, false, kTranslate("OptionsMenu", "SoundOcclusionTip"));

	/////////////////////////////
	// Gamepad Navig

	//Sound Device
	mpCBSndDevice->SetFocusNavigation(eUIArrow_Down, mpSVolume);

	//Volume Slider
	mpSVolume->SetFocusNavigation(eUIArrow_Up, mpCBSndDevice);
	mpSVolume->SetFocusNavigation(eUIArrow_Down, mpSMusic);

	//Music Slider
	mpSMusic->SetFocusNavigation(eUIArrow_Up, mpSVolume);
	mpSMusic->SetFocusNavigation(eUIArrow_Down, mpSVoice);

	//Voice Slider
	mpSVoice->SetFocusNavigation(eUIArrow_Up, mpSMusic);
	mpSVoice->SetFocusNavigation(eUIArrow_Down, mpChBReverb);

	//Reverb
	mpChBReverb->SetFocusNavigation(eUIArrow_Right, mpChBHRTF);
	mpChBReverb->SetFocusNavigation(eUIArrow_Up, mpSVoice);
	mpChBReverb->SetFocusNavigation(eUIArrow_Down, mpBOK);

	//HRTF
	mpChBHRTF->SetFocusNavigation(eUIArrow_Right, mpChBOcclusion);
	mpChBHRTF->SetFocusNavigation(eUIArrow_Left, mpChBReverb);
	mpChBHRTF->SetFocusNavigation(eUIArrow_Up, mpSVoice);
	mpChBHRTF->SetFocusNavigation(eUIArrow_Down, mpBOK);

	//Occlusion
	mpChBOcclusion->SetFocusNavigation(eUIArrow_Left, mpChBHRTF);
	mpChBOcclusion->SetFocusNavigation(eUIArrow_Up, mpSVoice);
	mpChBOcclusion->SetFocusNavigation(eUIArrow_Down, mpBOK);

	apTab->SetUserData(mpChBOcclusion);
	apTab->GetTabLabel()->SetUserData(mpCBSndDevice);

	PopulateSoundDevices();
}

//-----------------------------------------------------------------------

void cLuxMainMenu_Options::SetInputValues(cResourceVarsObject& aObj)
{
	mbSettingInitialValues = true;
	////////////////////////////////
	// Game options
	{
		// Show hints
		mpChBShowSubtitles->SetChecked(aObj.GetVarBool("ShowSubtitles"), false);
		mpChBAnimateSubtitles->SetChecked(aObj.GetVarBool("ShowEffectSubtitles"), false);
		mpChBShowHints->SetChecked(aObj.GetVarBool("ShowHints"), false);
		mpChBShowDeathHints->SetChecked(aObj.GetVarBool("ShowDeathHints"), false);

		// Crosshair
		mpChBShowCrosshair->SetChecked(aObj.GetVarBool("ShowCrosshair"), false);
		mpChBCompensateCrosshair->SetChecked(aObj.GetVarBool("CompensateCrosshair"), false);

		mpCBFocusIconStyle->SetSelectedItem(aObj.GetVarInt("FocusIconStyle"), false, false);
		if (mpCBFocusIconStyle->GetSelectedItem() == -1)
			mpCBFocusIconStyle->SetSelectedItem(0, false, true);

		// Item pickup
		mpCBItemPickupStyle->SetSelectedItem(aObj.GetVarInt(GetStringFromOptionsGraphicsType(eLuxOptionsGraphicsType_ItemPickUpStyle)), false, false);
		if (mpCBItemPickupStyle->GetSelectedItem() == -1)
			mpCBItemPickupStyle->SetSelectedItem(1, false, true);

		if (mbShowCommentary)
		{
			mpChBShowCommentary->SetChecked(aObj.GetVarBool("ShowCommentary"), false);
		}

		// Language
		{
			tString sLang = aObj.GetVarString("Language", gpBase->msDefaultGameLanguage);
			int lLangIndex = 0;
			for (int i = 0; i < (int)mvLangFiles.size(); ++i)
			{
				if (sLang == cString::To8Char(mvLangFiles[i]))
				{
					lLangIndex = i;
					break;
				}
			}
			mpCBLanguage->SetSelectedItem(lLangIndex, false, false);
		}
	}
	////////////////////////////////
	// Graphics options
	{

		/////////////////////////
		// Resolution
		{
			int lCurrentMode = -1;
			bool bGenerateCallback = false;
			tVideoModeVec vVidModes;
			cPlatform::GetAvailableVideoModes(vVidModes, 32);

			cVector2f vCurrentResf = aObj.GetVarVector2f("Resolution");
			cVector2l vCurrentScreenSize((int)vCurrentResf.x,(int)vCurrentResf.y);

			// Borderless is one pixel taller to prevent promotion to fullscreen
			if ((eDisplayMode)aObj.GetVarInt(GetStringFromOptionsGraphicsType(eLuxOptionsGraphicsType_DisplayMode)) == eDisplayMode_Borderless)
			{
				vCurrentScreenSize.y -= 1;
			}

			cVideoMode vCurrentRes = cVideoMode(aObj.GetVarInt("Display"), vCurrentScreenSize, -1, -1);

			/////////////////
			// Remove duplicates
			for (size_t i = 0; i < vVidModes.size(); ++i)
			{
				int lRemove = 0;
				int lRefreshRate = vVidModes[i].mlRefreshRate;

				//////////////
				// Move forward until there are no more matches
				for (size_t j = i + 1; j < vVidModes.size(); ++j)
				{
					if (vVidModes[i].mvScreenSize == vVidModes[j].mvScreenSize)
					{
						lRemove++;
						lRefreshRate = cMath::Max(lRefreshRate, vVidModes[i].mlRefreshRate);
					}
					else break;
				}

				//////////////
				// Remove dupilcates and get the one with the highest refreshrate
				for (size_t j = i + lRemove; j < vVidModes.size(); j++)
				{
					vVidModes[j - lRemove] = vVidModes[j];
				}
				vVidModes[i].mlRefreshRate = lRefreshRate;

				while (lRemove--) vVidModes.pop_back();
			}

			mpCBResolution->ClearItems();
			for (size_t i = 0; i < vVidModes.size(); ++i)
			{
				const cVideoMode& mode = vVidModes[i];
				tWString sRes;
				if (mode.isFullScreenDesktop())
				{
					sRes = kTranslate("OptionsMenu", "FullScreenDesktop") + _W(" ") + cPlatform::GetDisplayName(mode.mlDisplay);
				}
				else
				{
					sRes = cString::ToStringW(mode.mvScreenSize.x) + _W("x") + cString::ToStringW(mode.mvScreenSize.y);
				}
				// Since the same resolution on display 0 will have the same text as display 1, this won't work 
				//				if(mpCBResolution->HasItem(sRes))
				//					continue;

				mpCBResolution->AddItem(sRes);
				mvScreenSizes.push_back(mode);

				if (mode == vCurrentRes)
					lCurrentMode = mpCBResolution->GetItemNum() - 1;
			}
			if (lCurrentMode == -1)
			{
				tWString sRes = cString::ToStringW(vCurrentRes.mvScreenSize.x) + _W("x") + cString::ToStringW(vCurrentRes.mvScreenSize.y) + _W(" (Custom)");

				mpCBResolution->AddItem(sRes);
				mvScreenSizes.push_back(vCurrentRes);
				lCurrentMode = mpCBResolution->GetItemNum() - 1;

				//lCurrentMode=0;
				//bGenerateCallback = true;
			}
			mpCBResolution->SetSelectedItem(lCurrentMode, true, false);
		}

		/////////////////////////
		// Display Mode & vsync
		mpCBDisplayMode->SetSelectedItem(aObj.GetVarInt(GetStringFromOptionsGraphicsType(eLuxOptionsGraphicsType_DisplayMode)), false);
		mpCBResolution->SetEnabled(mpCBDisplayMode->GetSelectedItem() != eDisplayMode_Borderless);
		mpChBVSync->SetChecked(aObj.GetVarBool("VSync"), false);
		
		/////////////////////////
		// Texture quality and filtering
		{
			/////////////////////////////////
			// Texture Quality
			mpCBTextureSizeLevel->SetSelectedItem((mpCBTextureSizeLevel->GetItemNum() - 1) - aObj.GetVarInt("TextureQuality"), true, false);

			/////////////////////////////////
			// Texture filtering
			tWStringVec vTexFilterStrings;
			vTexFilterStrings.push_back(kTranslate("OptionsMenu", "Nearest"));
			vTexFilterStrings.push_back(kTranslate("OptionsMenu", "Bilinear"));
			vTexFilterStrings.push_back(kTranslate("OptionsMenu", "Trilinear"));

			mpCBTextureFilter->ClearItems();
			for (int i = 0; i < (int)vTexFilterStrings.size(); ++i)
				mpCBTextureFilter->AddItem(vTexFilterStrings[i]);

			mpCBTextureFilter->SetSelectedItem(aObj.GetVarInt("TextureFilter"), true, false);

			/////////////////////////////////
			// Anisotropy
			mpCBAnisotropy->ClearItems();
			mpCBAnisotropy->AddItem(kTranslate("OptionsMenu", "Off"));
			int lAnisoPow = 2;
			for (int i = 0; i < 4; ++i)
			{
				cWidgetItem* pItem = mpCBAnisotropy->AddItem(cString::ToStringW(lAnisoPow) + _W("X"));
				lAnisoPow *= 2;
			}
			mpCBAnisotropy->SetSelectedItem(GetIndexFromAnisotropy(aObj.GetVarFloat("TextureAnisotropy")));
		}

		/////////////////////////
		// Lighting
		{
			//Shadows
			int lShadowsRes		= aObj.GetVarInt(GetStringFromOptionsGraphicsType(eLuxOptionsGraphicsType_Shadows));
			bool bShadowsActive = aObj.GetVarBool(GetStringFromOptionsGraphicsType(eLuxOptionsGraphicsType_Shadows)+"_Active");
			mpCBShadows->SetSelectedItem(GetGraphicsLevelFromShadowRes(lShadowsRes, bShadowsActive));

			//Ambient Occlusion
			int lAOSamples = aObj.GetVarInt(GetStringFromOptionsGraphicsType(eLuxOptionsGraphicsType_AmbientOcclusion));
			bool bAOActive = aObj.GetVarBool(GetStringFromOptionsGraphicsType(eLuxOptionsGraphicsType_AmbientOcclusion) + "_Active");
			mpCBSSAO->SetSelectedItem(GetGraphicsLevelFromSSAOSamples(lAOSamples, bAOActive));

			//Light-source shadows
			mpChBLightSourceShadows->SetChecked(aObj.GetVarBool(GetStringFromOptionsGraphicsType(eLuxOptionsGraphicsType_LightSourceShadows)));
		}

		/////////////////////////
		// 	Parallax
		{
			mpCBParallaxQuality->ClearItems();

			mpCBParallaxQuality->AddItem(kTranslate("Launcher", "Off"));
			mpCBParallaxQuality->AddItem(kTranslate("Launcher", "On"));//Skipping medium since high and medium is really the same!

			int lParallax = aObj.GetVarBool("ParallaxEnabled") ? 1 : 0;
			mpCBParallaxQuality->SetSelectedItem(lParallax, true, false);
		}

		/////////////////////////
		// Misc
		{
			mpCBTranspQuality->SetSelectedItem(aObj.GetVarInt(GetStringFromOptionsGraphicsType(eLuxOptionsGraphicsType_Transparent)) - 1, false);
			mpCBRefraction->SetSelectedItem(aObj.GetVarInt(GetStringFromOptionsGraphicsType(eLuxOptionsGraphicsType_Refraction)));
			mpChBFogAntiBand->SetChecked(aObj.GetVarBool(GetStringFromOptionsGraphicsType(eLuxOptionsGraphicsType_FogAntiBand), true));
		}

		/////////////////
		// PostEffects
		{
			// FXAA
			mpChBFXAA->SetChecked(aObj.GetVarBool(GetStringFromOptionsGraphicsType(eLuxOptionsGraphicsType_FXAA)), false);

			// Image trail & Motion blur
			bool bImageTrail	= aObj.GetVarBool(GetStringFromOptionsGraphicsType(eLuxOptionsGraphicsType_ImageTrail), false);
			bool bMotionBlur	= aObj.GetVarBool(GetStringFromOptionsGraphicsType(eLuxOptionsGraphicsType_MotionBlur), false);

			mpCBMotionBlur->SetSelectedItem((int)GetGraphicsSettingsLevelFromMotionBlurLevel(bImageTrail, bMotionBlur));

			// Sepia & Vibrance & Darkness Desaturation
			bool bSepia			= aObj.GetVarBool(GetStringFromOptionsGraphicsType(eLuxOptionsGraphicsType_Sepia), false);
			bool bVibrance		= aObj.GetVarBool(GetStringFromOptionsGraphicsType(eLuxOptionsGraphicsType_Vibrance), false);
			bool bDarknessDesat = aObj.GetVarBool(GetStringFromOptionsGraphicsType(eLuxOptionsGraphicsType_DarknessDesat), false);
			bool bColorBalance  = aObj.GetVarBool(GetStringFromOptionsGraphicsType(eLuxOptionsGraphicsType_ColorBalance), false);
			mpCBColorGrade->SetSelectedItem((int)GetGraphicsSettingLevelFromBool(bSepia, bVibrance, bDarknessDesat || bColorBalance));

			// Vignette & Aberration & Barrel Distortion
			bool bVignette		= aObj.GetVarBool(GetStringFromOptionsGraphicsType(eLuxOptionsGraphicsType_Vignette), false);
			bool bAberration	= aObj.GetVarBool(GetStringFromOptionsGraphicsType(eLuxOptionsGraphicsType_ChrAberration), false);
			bool bBarrelDist	= aObj.GetVarBool(GetStringFromOptionsGraphicsType(eLuxOptionsGraphicsType_BarrelDist), false);
			mpCBLensDistortion->SetSelectedItem((int)GetGraphicsSettingLevelFromBool(bVignette, bAberration, bBarrelDist));

			// Bloom & RadialBlur & Insanity
			mpChBBloom->SetChecked(aObj.GetVarBool(GetStringFromOptionsGraphicsType(eLuxOptionsGraphicsType_Bloom)), false);
			mpChBRadialBlur->SetChecked(aObj.GetVarBool(GetStringFromOptionsGraphicsType(eLuxOptionsGraphicsType_RadialBlur)), false);
			mpChBInsanity->SetChecked(aObj.GetVarBool(GetStringFromOptionsGraphicsType(eLuxOptionsGraphicsType_Insanity)), false);
		}

		// Gamma
		float fGamma = aObj.GetVarFloat("Gamma");
		SetSliderValue(mpSGamma, fGamma, false, mfGammaMin, mfGammaMax);
		SetGammaLabelString(fGamma);

		// Fov
		float fFov = aObj.GetVarFloat("Fov");
		SetSliderValue(mpSFOV, fFov, false, mfFOVMin, mfFOVMax);
		SetFovLabelString(fFov);

		// Sharpness
		float fSharpness = aObj.GetVarFloat(GetStringFromOptionsGraphicsType(eLuxOptionsGraphicsType_Sharpness));
		SetSliderValue(mpSSharpness, fSharpness, false, mfSharpenMin, mfSharpenMax);
		SetSharpnessLabelString(fSharpness);
	}
	////////////////////////////////
	// Input
	mpChBInvertMouse->SetChecked(aObj.GetVarBool("InvertMouse"), false);
	mpChBSmoothMouse->SetChecked(aObj.GetVarBool("SmoothMouse"), false);

	float fSensitivity = aObj.GetVarFloat("MouseSensitivity");
	SetSliderValue(mpSMouseSensitivity, fSensitivity, false, mfMouseSensitivityMin, mfMouseSensitivityMax);
	SetSensitivityLabelString(fSensitivity);

	float fSmoothAmount = aObj.GetVarFloat("MouseSmoothAmount");
	SetSliderValue(mpSMouseSmoothAmount, fSmoothAmount, false, mfMouseSmoothMin, mfMouseSmoothMax);
	SetMouseSmoothAmountLabelString(fSmoothAmount);

	mpChBGamepadInvertLook->SetChecked(aObj.GetVarBool("GamepadInvertLook"), false);
	mpChBSmoothGamepad->SetChecked(aObj.GetVarBool("SmoothGamepad"), false);

	fSensitivity = aObj.GetVarFloat("GamepadLookSensitivity");
	SetSliderValue(mpSGamepadLookSensitivity, fSensitivity, false, mfGamepadLookSensitivityMin, mfGamepadLookSensitivityMax);
	SetGamepadLookSensitivityLabelString(fSensitivity);

	float fDeadZone = aObj.GetVarFloat("GamepadDeadZone");
	SetSliderValue(mpSGamepadDeadzone, fDeadZone, false, mfGamepadDeadzoneMin, mfGamepadDeadzoneMax);
	SetGamepadDeadzoneLabelString(fDeadZone);

	float fGamepadSmooth = aObj.GetVarFloat("GamepadSmoothAmount");
	SetSliderValue(mpSGamepadSmoothAmount, fGamepadSmooth, false, mfGamepadSmoothMin, mfGamepadSmoothMax);
	SetGamepadSmoothAmountLabelString(fGamepadSmooth);

	mpChBToggleRun->SetChecked(aObj.GetVarBool("ToggleRun"), false);

	mpCBButtonIconStyle->SetSelectedItem(aObj.GetVarInt("GamepadIconStyle", 0));

	////////////////////////////////
	// Sound
	float fVolume = aObj.GetVarFloat("SoundVolume");
	SetSliderValue(mpSVolume, fVolume, false, mfVolumeMin, mfVolumeMax);
	SetVolumeLabelString(fVolume);

	fVolume = aObj.GetVarFloat("MusicVolume");
	SetSliderValue(mpSMusic, fVolume, false, mfMusicMin, mfMusicMax);
	SetMusicLabelString(fVolume);

	fVolume = aObj.GetVarFloat("VoiceVolume");
	SetSliderValue(mpSVoice, fVolume, false, mfVoiceMin, mfVoiceMax);
	SetVoiceLabelString(fVolume);

	int lSndDev = aObj.GetVarInt("SoundDeviceID");
	int lSndDevIdx = -1;
	for (size_t i = 0; i < mvSoundDevices.size(); ++i)
	{
		if (lSndDev == mvSoundDevices[i]->GetID())
		{
			lSndDevIdx = (int)i;
			break;
		}
	}
	if (lSndDevIdx == -1)
	{
		mpCBSndDevice->SetSelectedItem(mpCBSndDevice->GetItemNum() - 1, true, false);
	}
	else
	{
		mpCBSndDevice->SetSelectedItem(lSndDevIdx, true, false);
	}

	mpChBReverb->SetChecked(aObj.GetVarBool(GetStringFromOptionsSoundType(eLuxOptionsSoundType_Reverb)), false);
	mpChBHRTF->SetChecked(aObj.GetVarBool(GetStringFromOptionsSoundType(eLuxOptionsSoundType_HRTF)), false);
	mpChBOcclusion->SetChecked(aObj.GetVarBool(GetStringFromOptionsSoundType(eLuxOptionsSoundType_Occlusion)), false);

	mbSettingInitialValues = false;
}

//-----------------------------------------------------------------------

void cLuxMainMenu_Options::SetUpInput(cWidgetLabel* apLabel, iWidget* apInput, bool abNeedsRestart, const tWString& asMessage)
{
	cLuxOption_ExtData* pData = AddOptionData(abNeedsRestart, asMessage);
	if (apLabel)
	{
		apLabel->SetUserData(pData);
		apLabel->AddCallback(eGuiMessage_MouseEnter, this, kGuiCallback(Option_OnMouseEnter));
		apLabel->AddCallback(eGuiMessage_MouseLeave, this, kGuiCallback(Option_OnMouseLeave));
		apLabel->AddCallback(eGuiMessage_GetUINavFocus, this, kGuiCallback(Option_OnMouseEnter));
	}
	apInput->SetUserData(pData);
	apInput->AddCallback(eGuiMessage_MouseEnter, this, kGuiCallback(Option_OnMouseEnter));
	apInput->AddCallback(eGuiMessage_MouseLeave, this, kGuiCallback(Option_OnMouseLeave));
	apInput->AddCallback(eGuiMessage_GetUINavFocus, this, kGuiCallback(Option_OnMouseEnter));

	eGuiMessage message = eGuiMessage_LastEnum;
	switch (apInput->GetType())
	{
	case eWidgetType_CheckBox:
		message = eGuiMessage_CheckChange;
		break;
	case eWidgetType_ComboBox:
		message = eGuiMessage_SelectionChange;
		break;
	case eWidgetType_Slider:
		message = eGuiMessage_SliderMove;
		break;
	case eWidgetType_Button:
		message = eGuiMessage_ButtonPressed;
		break;
	}
	if (message != eGuiMessage_LastEnum)
		apInput->AddCallback(message, this, kGuiCallback(Option_OnChangeValue));
}

//-----------------------------------------------------------------------

cLuxOption_ExtData* cLuxMainMenu_Options::AddOptionData(bool abNeedsRestart, const tWString& asMessage)
{
	mvOptionData.push_back(hplNew(cLuxOption_ExtData, (abNeedsRestart, asMessage)));
	return mvOptionData.back();
}

//-----------------------------------------------------------------------

void cLuxMainMenu_Options::SetCurrentTipWidget(iWidget* apWidget)
{
	if (mpCurrentTipWidget == apWidget) return;
	if (mpCurrentTipWidget == NULL) mbTipFadeRestart = true;

	mpCurrentTipWidget = apWidget;
	mbTipWidgetUpdated = true;
}

//-----------------------------------------------------------------------


void cLuxMainMenu_Options::ApplyChanges()
{
	// Reset initial values on next enter
	mInitialValues.AddVarBool("InitialValuesSet", false);

	cLuxConfigHandler* pCfgHdr = gpBase->mpConfigHandler;
	///////////////////////////
	// Game
	{
		pCfgHdr->msLangFile = cString::To8Char(mvLangFiles[mpCBLanguage->GetSelectedItem()]);
		gpBase->mpMessageHandler->SetShowSubtitles(mpChBShowSubtitles->IsChecked());		/* mpChBShowSubtitles handles both:
																							 * 1) subtitles, and
																							 * 2) effect subtitles.	*/
		gpBase->mpMessageHandler->SetShowEffectSubtitles(mpChBShowSubtitles->IsChecked());
		gpBase->mpMessageHandler->SetAnimateSubtitles(mpChBAnimateSubtitles->IsChecked());
		gpBase->mpHintHandler->SetActive(mpChBShowHints->IsChecked());
		gpBase->mpPlayer->GetHelperDeath()->SetShowHint(mpChBShowDeathHints->IsChecked());

		if (mbShowCommentary)
		{
			gpBase->mpMapHandler->SetShowCommentary(mpChBShowCommentary->IsChecked());
		}

		gpBase->mpPlayer->SetShowCrosshair(mpChBShowCrosshair->IsChecked());
		gpBase->mpPlayer->SetCompensateCrosshair(mpChBCompensateCrosshair->IsChecked());
		gpBase->mpPlayer->FadeUserFOVMulTo(GetFov());
		gpBase->mpPlayer->SetFocusIconStyle((eLuxFocusIconStyle)mpCBFocusIconStyle->GetSelectedItem());
		gpBase->mpMessageHandler->SetItemPickUpMessageStyle((eLuxItemPickUpStyle)mpCBItemPickupStyle->GetSelectedItem());
	}

	///////////////////////////
	// Graphics
	{
		cGraphics* pGfx = gpBase->mpEngine->GetGraphics();
		cRenderSettings* pRenderSettings = gpBase->mpMapHandler->GetViewport()->GetRenderSettings();
		cMaterialManager* pMatMgr = gpBase->mpEngine->GetResources()->GetMaterialManager();

		const cVideoMode vidMode = mvScreenSizes[mpCBResolution->GetSelectedItem()];
		pCfgHdr->mvScreenSize = vidMode.mvScreenSize;
		pCfgHdr->mlDisplay = vidMode.mlDisplay;
		pCfgHdr->mDisplayMode = (eDisplayMode)mpCBDisplayMode->GetSelectedItem();
		pCfgHdr->mbVSync = mpChBVSync->IsChecked();
		pGfx->GetLowLevel()->SetVsyncActive(pCfgHdr->mbVSync, pCfgHdr->mbAdaptiveVSync);
		pGfx->GetLowLevel()->SetBrightness(GetGamma());
		gpBase->mpMainConfig->Save();

		// Parallax
		//int lParallax = (int)mpCBParallaxQuality->GetSelectedItem() - 1;
		//pCfgHdr->mlParallaxQuality = lParallax < 0  ? 0 : lParallax;
		//pCfgHdr->mbParallaxEnabled = lParallax <0 ? false : true;
		pCfgHdr->mbParallaxEnabled = (mpCBParallaxQuality->GetSelectedItem() == 1);


		// Texture
		pCfgHdr->mlTextureQuality = (mpCBTextureSizeLevel->GetItemNum() - 1) - mpCBTextureSizeLevel->GetSelectedItem();
		pCfgHdr->mlTextureFilter = mpCBTextureFilter->GetSelectedItem();
		pCfgHdr->mfTextureAnisotropy = GetAnisotropyFromIndex(mpCBAnisotropy->GetSelectedItem());

		pMatMgr->SetTextureAnisotropy(pCfgHdr->mfTextureAnisotropy);
		pMatMgr->SetTextureFilter((eTextureFilter)pCfgHdr->mlTextureFilter);

		// Lighting (Shadows)
		eLuxOptionsSettingsLevels shadowSetting = (eLuxOptionsSettingsLevels)mpCBShadows->GetSelectedItem();
		pCfgHdr->mbShadowsActive	= GetShadowsEnabledFromGraphicsLevel(shadowSetting);
		pCfgHdr->mlShadowRes		= GetShadowResolutionFromGraphicsLevel(shadowSetting);
		pCfgHdr->mlShadowQuality	= GetShadowQualityFromShadowRes((eShadowMapResolution)pCfgHdr->mlShadowRes);

		// Lighting (Ambient Occlusion)
		eLuxOptionsSettingsLevels ssaoSetting = (eLuxOptionsSettingsLevels)mpCBSSAO->GetSelectedItem();
		pCfgHdr->mbSSAOActive		= GetSSAOEnabledFromGraphicsLevel(ssaoSetting);
		pCfgHdr->mbSSAORangeCheck	= GetSSAORangeCheckEnabledFromGraphicsLevel(ssaoSetting);
		pCfgHdr->mlSSAOSamples		= GetSSAOSamplesFromGraphicsLevel(ssaoSetting);

		// Lighting (Light-Source)
		bool bLSCast = mpChBLightSourceShadows->IsChecked();
		gpBase->mpPlayer->GetHelperLantern()->SetCastShadows(bLSCast);
		pCfgHdr->mbPlayerLightSourceCastShadows = bLSCast;

		// Misc
		pCfgHdr->mlTranspQuality	= mpCBTranspQuality->GetSelectedItem() + 1;
;		pCfgHdr->mlRefraction		= mpCBRefraction->GetSelectedItem();
		pCfgHdr->mbFogAntiBand		= mpChBFogAntiBand->IsChecked();

		//Update the viewport stuff
		gpBase->mpMapHandler->UpdateViewportRenderProperties();

		/////////////////////
		// PostEffects
		{
			cLuxMapHandler* pMapHdlr = gpBase->mpMapHandler;
			cLuxPostEffectHandler* pPostEffects = gpBase->mpPostEffectHandler;
			
			/////////////////////////
			// FXAA
			pMapHdlr->GetPostEffect_FXAA()->SetDisabled(!mpChBFXAA->IsChecked());

			/////////////////////////
			// Sharpness
			if (cPostEffect_Sharpen* pSharpenPostfx = static_cast<cPostEffect_Sharpen*>(pMapHdlr->GetPostEffect_Sharpen()))
				pSharpenPostfx->SetSharpness(GetSharpness());

			////////////////////////////////////////////
			// Image trail & Motion blur
			eLuxOptionsSettingsLevels graphicsLevel = (eLuxOptionsSettingsLevels)mpCBMotionBlur->GetSelectedItem();

			pMapHdlr->GetPostEffect_ImageTrail()->SetDisabled(
				!GetMotionBlurEnabledFromLevel(eLuxOptionsGraphicsType_ImageTrail, graphicsLevel));

			pMapHdlr->GetPostEffect_MotionBlur()->SetDisabled(
				!GetMotionBlurEnabledFromLevel(eLuxOptionsGraphicsType_MotionBlur, graphicsLevel));

			////////////////////////////////////////////
			// Sepia & Vibrance & Darkness Desaturation
			if(cPostEffect_ColorGrade* pColGrade = static_cast<cPostEffect_ColorGrade*>(pMapHdlr->GetPostEffect_ColorGrade()))
			{ 
				eLuxOptionsSettingsLevels eColGradeSetting = (eLuxOptionsSettingsLevels)mpCBColorGrade->GetSelectedItem();

				pMapHdlr->GetPostEffect_Sepia()->SetDisabled(
					GetGraphicOptionEnabledFromLevel(eLuxOptionsGraphicsType_Sepia, eColGradeSetting) == false);

				pColGrade->SetVibranceActive(
					GetGraphicOptionEnabledFromLevel(eLuxOptionsGraphicsType_Vibrance, eColGradeSetting));

				pColGrade->SetDarknessDesaturationActive(
					GetGraphicOptionEnabledFromLevel(eLuxOptionsGraphicsType_DarknessDesat, eColGradeSetting));

				pMapHdlr->GetPostEffect_ColorBalance()->SetDisabled(
					GetGraphicOptionEnabledFromLevel(eLuxOptionsGraphicsType_ColorBalance, eColGradeSetting) == false);
			}

			////////////////////////////////////////////
			// Vignette & Chr. Aberration & Barrel Dist
			if (cPostEffect_LensDistortion* pLensDist = static_cast<cPostEffect_LensDistortion*>(pMapHdlr->GetPostEffect_LensDistortion()))
			{
				eLuxOptionsSettingsLevels eLensDistSetting = (eLuxOptionsSettingsLevels)mpCBLensDistortion->GetSelectedItem();

				pLensDist->SetVignetteActive(
					GetGraphicOptionEnabledFromLevel(eLuxOptionsGraphicsType_Vignette, eLensDistSetting));

				pLensDist->SetChromaticAberrationActive(
					GetGraphicOptionEnabledFromLevel(eLuxOptionsGraphicsType_ChrAberration, eLensDistSetting));

				pLensDist->SetBarrelDistortionActive(
					GetGraphicOptionEnabledFromLevel(eLuxOptionsGraphicsType_BarrelDist, eLensDistSetting));
			}

			// Bloom & RadialBlur & Insanity
			pMapHdlr->GetPostEffect_Bloom()->SetDisabled(!mpChBBloom->IsChecked());
			pMapHdlr->GetPostEffect_RadialBlur()->SetDisabled(!mpChBRadialBlur->IsChecked());
			pPostEffects->GetInsanity()->SetDisabled(mpChBInsanity->IsChecked() == false);
		}
	}


	//////////////////////////////
	// Input
	gpBase->mpInputHandler->SetInvertMouse(mpChBInvertMouse->IsChecked());
	gpBase->mpInputHandler->SetSmoothMouse(mpChBSmoothMouse->IsChecked());

	gpBase->mpInputHandler->SetMouseSensitivity(GetSensitivity());

	gpBase->mpInputHandler->SetGamepadLookSensitivity(GetGamepadLookSensitivity());
	gpBase->mpInputHandler->SetGamepadDeadzone(GetGamepadDeadzone());
	gpBase->mpInputHandler->SetInvertGamepadLook(mpChBGamepadInvertLook->IsChecked());
	gpBase->mpInputHandler->SetSmoothGamepadLook(mpChBSmoothGamepad->IsChecked());
	gpBase->mpInputHandler->SetGamepadIconStyle((eLuxInputGamepadIconStyle)mpCBButtonIconStyle->GetSelectedItem());
	gpBase->mpInputHandler->SetToggleRun(mpChBToggleRun->IsChecked());

	bool bRev = mpChBReverb->IsChecked();
	pCfgHdr->mbEnableReverb	= bRev;

	bool bHRTF		= mpChBHRTF->IsChecked();
	pCfgHdr->mbHRTF = bHRTF;

	bool bSoundOcc = mpChBOcclusion->IsChecked();
	pCfgHdr->mbSoundOcclusion = bSoundOcc;
	gpBase->mpEngine->GetSound()->GetSoundHandler()->SetCheckSoundOcclusion(bSoundOcc);

	//////////////////////////////////////////////////////////////
	//--- REMOVED - Language is now loaded only at startup
	//if(gpBase->LoadLanguage(cString::To8Char(mvLangFiles[mpCBLanguage->GetSelectedItem()])))
	//	gpBase->mpMainMenu->RecreateGui();
}


//-----------------------------------------------------------------------

void cLuxMainMenu_Options::SetSharpnessLabelString(float afX)
{
	SetSliderLabelString(mpLSharpness, afX, mfSharpenMin, mfSharpenMax);
}

//-----------------------------------------------------------------------

void cLuxMainMenu_Options::SetFovLabelString(float afX)
{
	SetSliderLabelString(mpLFov, afX, mfFOVMin, mfFOVMax);
}

//-----------------------------------------------------------------------

void cLuxMainMenu_Options::SetGammaLabelString(float afX)
{
	SetSliderLabelString(mpLGamma, afX, mfGammaMin, mfGammaMax);
}

//-----------------------------------------------------------------------

void cLuxMainMenu_Options::SetSensitivityLabelString(float afX)
{
	SetSliderLabelString(mpLMouseSensitivity, afX, mfMouseSensitivityMin, mfMouseSensitivityMax);
}

//-----------------------------------------------------------------------

void cLuxMainMenu_Options::SetMouseSmoothAmountLabelString(float afX)
{
	SetSliderLabelString(mpLMouseSmoothAmount, afX, mfMouseSmoothMin, mfMouseSmoothMax);
}

//-----------------------------------------------------------------------

void cLuxMainMenu_Options::SetGamepadLookSensitivityLabelString(float afX)
{
	SetSliderLabelString(mpLGamepadLookSensitivity, afX, mfGamepadLookSensitivityMin, mfGamepadLookSensitivityMax);
}

//-----------------------------------------------------------------------

void cLuxMainMenu_Options::SetGamepadDeadzoneLabelString(float afX)
{
	SetSliderLabelString(mpLGamepadDeadzone, afX, mfGamepadDeadzoneMin, mfGamepadDeadzoneMax);
}

//-----------------------------------------------------------------------

void cLuxMainMenu_Options::SetGamepadSmoothAmountLabelString(float afX)
{
	SetSliderLabelString(mpLGamepadSmoothAmount, afX, mfGamepadSmoothMin, mfGamepadSmoothMax);
}

//-----------------------------------------------------------------------

void cLuxMainMenu_Options::SetVolumeLabelString(float afX)
{
	SetSliderLabelString(mpLVolume, afX * 10.0f, mfVolumeMin * 10.0f, mfVolumeMax * 10.0f);
}

//-----------------------------------------------------------------------

void cLuxMainMenu_Options::SetMusicLabelString(float afX)
{
	SetSliderLabelString(mpLMusic, afX * 10.0f, mfMusicMin * 10.0f, mfMusicMax * 10.0f);
}

//-----------------------------------------------------------------------

void cLuxMainMenu_Options::SetVoiceLabelString(float afX)
{
	SetSliderLabelString(mpLVoice, afX * 10.0f, mfVoiceMin * 10.0f, mfVoiceMax * 10.0f);
}

//-----------------------------------------------------------------------

bool cLuxMainMenu_Options::ChangeLanguage(iWidget* apWidget, const cGuiMessageData& aData)
{
	///////////////////////////////////////////////////////
	// --- REMOVED - Language is now loaded only at startup

	//mInitialValues.AddVarBool("SettingLanguage", true);

	//DumpCurrentValues(mCurrentValues);

	//gpBase->LoadLanguage(cString::To8Char(mvLangFiles[mpCBLanguage->GetSelectedItem()]));
	//gpBase->mpMainMenu->RecreateGui();

	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu_Options, ChangeLanguage);

//-----------------------------------------------------------------------

void cLuxMainMenu_Options::PopulateLanguageList()
{
	mpCBLanguage->ClearItems();
	mvLangFiles.clear();

	tWStringList lstLangs;
	tWString sPath = cString::To16Char(gpBase->msGameLanguageFolder);
	cPlatform::FindFilesInDir(lstLangs, sPath, _W("*.lang"));

	tWStringListIt it = lstLangs.begin();
	for (; it != lstLangs.end(); ++it)
	{
		tWString sLang = *it;

		tWString sLangEntry = cString::ToLowerCaseW(cString::SubW(sLang, 0,
			cString::GetLastStringPosW(sLang, _W("."))));

		mpCBLanguage->AddItem(kTranslate("Languages", cString::To8Char(sLangEntry)));
		mvLangFiles.push_back(sLang);
	}
}

//-----------------------------------------------------------------------

void cLuxMainMenu_Options::PopulateSoundDevices()
{
	iLowLevelSound* pLowLevelSound = gpBase->mpEngine->GetSound()->GetLowLevel();
	iSoundDeviceIdentifier* pCurSndDev = pLowLevelSound->GetCurrentSoundDevice();

	mpCBSndDevice->ClearItems();
	mvSoundDevices.clear();

	mvSoundDevices = pLowLevelSound->GetFilteredSoundDevices();
	if (mvSoundDevices.empty())
	{
		cWidgetItem* pItem = mpCBSndDevice->AddItem(pCurSndDev->GetName());
		pItem->SetUserData(pCurSndDev);
	}
	else
	{
		bool bCurrentDevFound = false;
		for (int i = 0; i < (int)mvSoundDevices.size(); ++i)
		{
			iSoundDeviceIdentifier* pSndDev = mvSoundDevices[i];
			if (bCurrentDevFound == false && pSndDev == pCurSndDev)
				bCurrentDevFound = true;

			cWidgetItem* pItem = mpCBSndDevice->AddItem(pSndDev->GetName());
			pItem->SetUserData(pSndDev);
		}
		if (bCurrentDevFound == false)
		{
			cWidgetItem* pItem = mpCBSndDevice->AddItem("(Unsupported) " + pCurSndDev->GetName());
			pItem->SetUserData(pCurSndDev);
		}
	}
}

//-----------------------------------------------------------------------

void cLuxMainMenu_Options::SetUpSlider(cWidgetSlider* apSlider, float afMinValue, float afMaxValue, float afStepValue, tGuiCallbackFunc apCallback, cWidgetLabel** apValueDisplay)
{
	int lMaxValue = cMath::RoundToInt((afMaxValue - afMinValue) / afStepValue);
	apSlider->SetMaxValue(lMaxValue);
	apSlider->SetBarValueSize(cMath::RoundToInt(0.25f * (float)lMaxValue));

	if (apCallback)
	{
		apSlider->AddCallback(eGuiMessage_SliderMove, this, apCallback);
	}

	if (apValueDisplay)
	{
		cWidgetLabel* pLabel = mpGuiSet->CreateWidgetLabel(cVector3f(apSlider->GetSize().x * 0.5f, 2, 1), -1, _W(""), apSlider);
		pLabel->SetTextAlign(eFontAlign_Center);

		*apValueDisplay = pLabel;
	}
}

//-----------------------------------------------------------------------

void cLuxMainMenu_Options::SetSliderValue(cWidgetSlider* apSlider, float afValue, bool abGenCallback, float afMinValue, float afMaxValue)
{
	afValue = cMath::Clamp(afValue, afMinValue, afMaxValue);

	float fMaxSliderValue = (float)apSlider->GetMaxValue();
	float fRange = afMaxValue - afMinValue;

	int lValue = cMath::RoundToInt((afValue - afMinValue) * fMaxSliderValue / fRange);

	apSlider->SetValue(lValue, abGenCallback);
}

//-----------------------------------------------------------------------

float cLuxMainMenu_Options::GetSliderValue(cWidgetSlider* apSlider, float afMinValue, float afMaxValue)
{
	float fSliderRelValue = ((float)apSlider->GetValue()) / (float)apSlider->GetMaxValue();
	float fRange = afMaxValue - afMinValue;

	return afMinValue + fRange * fSliderRelValue;
}

//-----------------------------------------------------------------------

void cLuxMainMenu_Options::SetSliderLabelString(cWidgetLabel* apLabel, float afValue,
	float afMinValue, float afMaxValue,
	const tWString& asMin, const tWString& asMax)
{
	tWString sText;

	if (afValue <= afMinValue)
	{
		if (asMin.empty())
			afValue = afMinValue;
		else
			sText = asMin;
	}
	else if (afValue >= afMaxValue)
	{
		if (asMax.empty())
			afValue = afMaxValue;
		else
			sText = asMax;
	}

	if (sText.empty())
		sText = cString::ToStringW(afValue, 3, true);

	apLabel->SetText(sText);
}

//-----------------------------------------------------------------------

void cLuxMainMenu_Options::DumpInitialValues(cResourceVarsObject& aObj)
{
	////////////////////////////////
	// Game options
	{
		// Show hints
		aObj.AddVarBool("ShowHints", gpBase->mpHintHandler->IsActive());
		aObj.AddVarBool("ShowDeathHints", gpBase->mpPlayer->GetHelperDeath()->ShowHint());
		aObj.AddVarBool("ShowSubtitles", gpBase->mpMessageHandler->ShowSubtitles());
		//aObj.AddVarBool("ShowEffectSubtitles", gpBase->mpMessageHandler->ShowEffectSubtitles());		//Old
		aObj.AddVarBool("ShowEffectSubtitles", gpBase->mpMessageHandler->AnimateSubtitles());			//Repurposed for subtitle anim.

		aObj.AddVarBool("ShowCrosshair", gpBase->mpPlayer->GetShowCrosshair());
		aObj.AddVarInt("FocusIconStyle", gpBase->mpPlayer->GetFocusIconStyle());
		aObj.AddVarBool("CompensateCrosshair", gpBase->mpPlayer->GetCompensateCrosshair());
		aObj.AddVarBool("ShowCommentary", gpBase->mpMapHandler->GetShowCommentary());

		aObj.AddVarInt(GetStringFromOptionsGraphicsType(eLuxOptionsGraphicsType_ItemPickUpStyle), (int)gpBase->mpMessageHandler->GetItemPickUpMessageStyle());

		// Language
		aObj.AddVarString("Language", gpBase->mpConfigHandler->msLangFile);
	}
	////////////////////////////////
	// Graphics options
	{
		/////////////////////////
		// Resolution
		const cVector2l& vResolution = gpBase->mpConfigHandler->mvScreenSize;
		cVector2f vResolutionf = cVector2f((float)vResolution.x, (float)vResolution.y);
		aObj.AddVarVector2f("Resolution", vResolutionf);
		aObj.AddVarInt("Display", gpBase->mpConfigHandler->mlDisplay);

		/////////////////////////
		// Display Mode & vsync
		aObj.AddVarInt(GetStringFromOptionsGraphicsType(eLuxOptionsGraphicsType_DisplayMode), (int)gpBase->mpConfigHandler->mDisplayMode);
		aObj.AddVarBool("VSync", gpBase->mpConfigHandler->mbVSync);
		aObj.AddVarBool("AdaptiveVsync", gpBase->mpConfigHandler->mbAdaptiveVSync);

		/////////////////////////
		// Texture quality and filtering
		aObj.AddVarInt("TextureQuality", gpBase->mpConfigHandler->mlTextureQuality);
		aObj.AddVarInt("TextureFilter", gpBase->mpConfigHandler->mlTextureFilter);
		aObj.AddVarFloat("TextureAnisotropy", gpBase->mpConfigHandler->mfTextureAnisotropy);

		/////////////////////////
		// Lighting
		aObj.AddVarBool(GetStringFromOptionsGraphicsType(eLuxOptionsGraphicsType_Shadows)+"_Active", gpBase->mpConfigHandler->mbShadowsActive);
		aObj.AddVarInt(GetStringFromOptionsGraphicsType(eLuxOptionsGraphicsType_Shadows), gpBase->mpConfigHandler->mlShadowRes);
		aObj.AddVarBool(GetStringFromOptionsGraphicsType(eLuxOptionsGraphicsType_AmbientOcclusion)+"_Active", gpBase->mpConfigHandler->mbSSAOActive);
		aObj.AddVarInt(GetStringFromOptionsGraphicsType(eLuxOptionsGraphicsType_AmbientOcclusion), gpBase->mpConfigHandler->mlSSAOSamples);
		aObj.AddVarBool(GetStringFromOptionsGraphicsType(eLuxOptionsGraphicsType_LightSourceShadows), gpBase->mpConfigHandler->mbPlayerLightSourceCastShadows);

		/////////////////////////
		// Parallax
		aObj.AddVarBool("ParallaxEnabled", gpBase->mpConfigHandler->mbParallaxEnabled);
		aObj.AddVarInt("ParallaxQuality", gpBase->mpConfigHandler->mlParallaxQuality);

		/////////////////////////
		// Misc
		aObj.AddVarInt(GetStringFromOptionsGraphicsType(eLuxOptionsGraphicsType_Transparent),	gpBase->mpConfigHandler->mlTranspQuality);
		aObj.AddVarInt(GetStringFromOptionsGraphicsType(eLuxOptionsGraphicsType_Refraction),	gpBase->mpConfigHandler->mlRefraction);
		aObj.AddVarBool(GetStringFromOptionsGraphicsType(eLuxOptionsGraphicsType_FogAntiBand),	gpBase->mpConfigHandler->mbFogAntiBand);

		/////////////////
		// PostEffects
		cLuxMapHandler* pMapHdlr = gpBase->mpMapHandler;
		cLuxPostEffectHandler* pPostEffects = gpBase->mpPostEffectHandler;
		
		// FXAA
		aObj.AddVarBool(GetStringFromOptionsGraphicsType(eLuxOptionsGraphicsType_FXAA), pMapHdlr->GetPostEffect_FXAA()->IsDisabled() == false);
		
		// Image trail & motion blur
		aObj.AddVarBool(GetStringFromOptionsGraphicsType(eLuxOptionsGraphicsType_ImageTrail), pMapHdlr->GetPostEffect_ImageTrail()->IsDisabled() == false);
		aObj.AddVarBool(GetStringFromOptionsGraphicsType(eLuxOptionsGraphicsType_MotionBlur), pMapHdlr->GetPostEffect_MotionBlur()->IsDisabled() == false);

		if (cPostEffect_ImageTrail* pMotBlur = static_cast<cPostEffect_ImageTrail*>(pMapHdlr->GetPostEffect_MotionBlur()))
			aObj.AddVarFloat(GetStringFromOptionsGraphicsType(eLuxOptionsGraphicsType_MotionBlur) + "_Strength", pMotBlur->GetAmount());

		// Color-grading
		if (cPostEffect_ColorGrade* pColGrade = static_cast<cPostEffect_ColorGrade*>(pMapHdlr->GetPostEffect_ColorGrade()))
		{
			aObj.AddVarBool(GetStringFromOptionsGraphicsType(eLuxOptionsGraphicsType_Sepia),			pMapHdlr->GetPostEffect_Sepia()->IsDisabled() == false);
			aObj.AddVarBool(GetStringFromOptionsGraphicsType(eLuxOptionsGraphicsType_Vibrance),			pColGrade->GetVibranceActive());
			aObj.AddVarBool(GetStringFromOptionsGraphicsType(eLuxOptionsGraphicsType_DarknessDesat),	pColGrade->GetDarknessDesaturationActive());
			aObj.AddVarBool(GetStringFromOptionsGraphicsType(eLuxOptionsGraphicsType_ColorBalance),		pMapHdlr->GetPostEffect_ColorBalance()->IsDisabled() == false);
		}

		// Lens Distortion
		if (cPostEffect_LensDistortion* pLensDist = static_cast<cPostEffect_LensDistortion*>(pMapHdlr->GetPostEffect_LensDistortion()))
		{
			aObj.AddVarBool(GetStringFromOptionsGraphicsType(eLuxOptionsGraphicsType_Vignette),			pLensDist->GetVignetteActive());
			aObj.AddVarBool(GetStringFromOptionsGraphicsType(eLuxOptionsGraphicsType_ChrAberration),	pLensDist->GetChromaticAberrationActive());
			aObj.AddVarBool(GetStringFromOptionsGraphicsType(eLuxOptionsGraphicsType_BarrelDist),		pLensDist->GetBarrelDistortionActive());
		}

		// Bloom & RadialBlur & Insanity
		aObj.AddVarBool(GetStringFromOptionsGraphicsType(eLuxOptionsGraphicsType_Bloom),		pMapHdlr->GetPostEffect_Bloom()->IsDisabled() == false);
		aObj.AddVarBool(GetStringFromOptionsGraphicsType(eLuxOptionsGraphicsType_RadialBlur),	pMapHdlr->GetPostEffect_RadialBlur()->IsDisabled() == false);
		aObj.AddVarBool(GetStringFromOptionsGraphicsType(eLuxOptionsGraphicsType_Insanity),		pPostEffects->GetInsanity()->IsDisabled() == false);

		///////////////////
		// Gamma
		aObj.AddVarFloat("Gamma", gpBase->mpEngine->GetGraphics()->GetLowLevel()->GetBrightness());

		///////////////////
		// Fov
		aObj.AddVarFloat("Fov", gpBase->mpPlayer->GetUserFOVMul());

		///////////////////
		// Sharpness
		if (cPostEffect_Sharpen* pSharpPostFX = static_cast<cPostEffect_Sharpen*>(pMapHdlr->GetPostEffect_Sharpen()))
			aObj.AddVarFloat(GetStringFromOptionsGraphicsType(eLuxOptionsGraphicsType_Sharpness), pSharpPostFX->GetSharpness());
	}

	////////////////////////////////
	// Input
	aObj.AddVarBool("InvertMouse", gpBase->mpInputHandler->GetInvertMouse());
	aObj.AddVarBool("SmoothMouse", gpBase->mpInputHandler->GetSmoothMouse());
	aObj.AddVarFloat("MouseSensitivity", gpBase->mpInputHandler->GetMouseSensitivity());
	aObj.AddVarFloat("MouseSmoothAmount", gpBase->mpInputHandler->GetSmoothMouseStrength());

	aObj.AddVarBool("GamepadInvertLook", gpBase->mpInputHandler->GetInvertGamepadLook());
	aObj.AddVarBool("SmoothGamepad", gpBase->mpInputHandler->GetSmoothGamepadLook());
	aObj.AddVarFloat("GamepadLookSensitivity", gpBase->mpInputHandler->GetGamepadLookSensitivity());
	aObj.AddVarFloat("GamepadDeadZone", gpBase->mpInputHandler->GetGamepadDeadzone());
	aObj.AddVarFloat("GamepadSmoothAmount", gpBase->mpInputHandler->GetSmoothGamepadLookStrength());
	aObj.AddVarInt("GamepadIconStyle", (int)gpBase->mpInputHandler->GetGamepadIconStyle());
	aObj.AddVarBool("ToggleRun", gpBase->mpInputHandler->GetToggleRun());

	////////////////////////////////
	// Sound
	aObj.AddVarFloat("SoundVolume", gpBase->mpEngine->GetSound()->GetLowLevel()->GetVolume());
	aObj.AddVarFloat("MusicVolume", gpBase->mpMusicHandler->GetUserMusicVolume());
	aObj.AddVarFloat("VoiceVolume", gpBase->mpEngine->GetSound()->GetSoundHandler()->GetVoiceVolume());

	aObj.AddVarInt("SoundDeviceID", gpBase->mpConfigHandler->mlSoundDevID);
	

	aObj.AddVarBool(GetStringFromOptionsSoundType(eLuxOptionsSoundType_Reverb),		gpBase->mpConfigHandler->mbEnableReverb);
	aObj.AddVarBool(GetStringFromOptionsSoundType(eLuxOptionsSoundType_HRTF),		gpBase->mpConfigHandler->mbHRTF);
	aObj.AddVarBool(GetStringFromOptionsSoundType(eLuxOptionsSoundType_Occlusion),  gpBase->mpConfigHandler->mbSoundOcclusion);
}

//-----------------------------------------------------------------------

void cLuxMainMenu_Options::DumpCurrentValues(cResourceVarsObject& aObj)
{
	////////////////////////////////
	// Game options
	{
		aObj.AddVarBool("ShowHints", mpChBShowHints->IsChecked());
		aObj.AddVarBool("ShowDeathHints", mpChBShowDeathHints->IsChecked());
		aObj.AddVarBool("ShowSubtitles", mpChBShowSubtitles->IsChecked());
		aObj.AddVarBool("ShowEffectSubtitles", mpChBAnimateSubtitles->IsChecked());

		aObj.AddVarBool("ShowCrosshair", mpChBShowCrosshair->IsChecked());
		aObj.AddVarInt("FocusIconStyle", mpCBFocusIconStyle->GetSelectedItem());
		aObj.AddVarBool("CompensateCrosshair", mpChBCompensateCrosshair->IsChecked());

		aObj.AddVarInt(GetStringFromOptionsGraphicsType(eLuxOptionsGraphicsType_ItemPickUpStyle), mpCBItemPickupStyle->GetSelectedItem());

		aObj.AddVarString("Language", cString::To8Char(mvLangFiles[mpCBLanguage->GetSelectedItem()]));
	}

	////////////////////////////////
	// Graphics options
	{
		/////////////////////////
		// Resolution
		const cVideoMode& vResolution = mvScreenSizes[mpCBResolution->GetSelectedItem()];
		cVector2f vResolutionf = cVector2f((float)vResolution.mvScreenSize.x, (float)vResolution.mvScreenSize.y);
		aObj.AddVarVector2f("Resolution", vResolutionf);
		aObj.AddVarInt("Display", vResolution.mlDisplay);

		/////////////////////////
		// Display Mode & vsync
		aObj.AddVarInt(GetStringFromOptionsGraphicsType(eLuxOptionsGraphicsType_DisplayMode), mpCBDisplayMode->GetSelectedItem());
		aObj.AddVarBool("VSync", mpChBVSync->IsChecked());

		/////////////////////////
		// Texture quality and filtering
		aObj.AddVarInt("TextureQuality", (mpCBTextureSizeLevel->GetItemNum() - 1) - mpCBTextureSizeLevel->GetSelectedItem());
		aObj.AddVarInt("TextureFilter", mpCBTextureFilter->GetSelectedItem());
		aObj.AddVarFloat("TextureAnisotropy", GetAnisotropyFromIndex(mpCBAnisotropy->GetSelectedItem()));

		/////////////////////////
		// Lighting
		aObj.AddVarInt(GetStringFromOptionsGraphicsType(eLuxOptionsGraphicsType_Shadows), mpCBShadows->GetSelectedItem());
		aObj.AddVarInt(GetStringFromOptionsGraphicsType(eLuxOptionsGraphicsType_AmbientOcclusion), mpCBSSAO->GetSelectedItem());
		aObj.AddVarBool(GetStringFromOptionsGraphicsType(eLuxOptionsGraphicsType_LightSourceShadows), mpChBLightSourceShadows->IsChecked());

		/////////////////////////
		// Parallax
		aObj.AddVarBool("ParallaxEnabled", mpCBParallaxQuality->GetSelectedItem() == 1);
		//aObj.AddVarInt("ParallaxQuality",  mpCBParallaxQuality->GetSelectedItem()-1);

		/////////////////////////
		// Misc
		aObj.AddVarBool(GetStringFromOptionsGraphicsType(eLuxOptionsGraphicsType_Transparent),	mpCBTranspQuality->GetSelectedItem());
		aObj.AddVarInt(GetStringFromOptionsGraphicsType(eLuxOptionsGraphicsType_Refraction),	mpCBRefraction->GetSelectedItem());
		aObj.AddVarInt(GetStringFromOptionsGraphicsType(eLuxOptionsGraphicsType_FogAntiBand),		mpChBFogAntiBand->IsChecked());

		/////////////////////////
		// PostEffects

		// FXAA
		aObj.AddVarBool(GetStringFromOptionsGraphicsType(eLuxOptionsGraphicsType_FXAA), mpChBFXAA->IsChecked());

		// Motion blur/image trail
		static const eLuxOptionsGraphicsType motionBlurTypes[] =
		{
			eLuxOptionsGraphicsType_ImageTrail,
			eLuxOptionsGraphicsType_MotionBlur,
		};
		eLuxOptionsSettingsLevels motionBlurOption = (eLuxOptionsSettingsLevels)mpCBMotionBlur->GetSelectedItem();

		for(eLuxOptionsGraphicsType type : motionBlurTypes)
		{
			aObj.AddVarBool(
				GetStringFromOptionsGraphicsType(type),
				GetMotionBlurEnabledFromLevel(type,
					motionBlurOption));
		}
		
		// Color-grade
		static const eLuxOptionsGraphicsType colGradeTypes[] = 
		{ 
			eLuxOptionsGraphicsType_Sepia,
			eLuxOptionsGraphicsType_Vibrance,
			eLuxOptionsGraphicsType_DarknessDesat,
			eLuxOptionsGraphicsType_ColorBalance

		};
		eLuxOptionsSettingsLevels colGradeOption = (eLuxOptionsSettingsLevels)mpCBColorGrade->GetSelectedItem();

		for(eLuxOptionsGraphicsType type : colGradeTypes)
			aObj.AddVarBool(
				GetStringFromOptionsGraphicsType(type),
				GetGraphicOptionEnabledFromLevel(type,
					colGradeOption));

		// Lens Dist
		static const eLuxOptionsGraphicsType lensDistTypes[] =
		{
			eLuxOptionsGraphicsType_Vignette,
			eLuxOptionsGraphicsType_ChrAberration,
			eLuxOptionsGraphicsType_BarrelDist
		};
		eLuxOptionsSettingsLevels lensDistOption = (eLuxOptionsSettingsLevels)mpCBLensDistortion->GetSelectedItem();

		for(eLuxOptionsGraphicsType type : lensDistTypes)
			aObj.AddVarBool(
				GetStringFromOptionsGraphicsType(type),
				GetGraphicOptionEnabledFromLevel(type,
					lensDistOption));

		//Bloom & Radial blur & Insanity
		aObj.AddVarBool(GetStringFromOptionsGraphicsType(eLuxOptionsGraphicsType_Bloom),		mpChBBloom->IsChecked());
		aObj.AddVarBool(GetStringFromOptionsGraphicsType(eLuxOptionsGraphicsType_RadialBlur),	mpChBRadialBlur->IsChecked());
		aObj.AddVarBool(GetStringFromOptionsGraphicsType(eLuxOptionsGraphicsType_Insanity),		mpChBInsanity->IsChecked());

		///////////////////
		// Gamma
		aObj.AddVarFloat("Gamma", GetGamma());

		///////////////////
		// Fov
		aObj.AddVarFloat("Fov", GetFov());

		///////////////////
		// Sharpness
		aObj.AddVarFloat(GetStringFromOptionsGraphicsType(eLuxOptionsGraphicsType_Sharpness), GetSharpness());
	}

	////////////////////////////////
	// Input
	aObj.AddVarBool("InvertMouse", mpChBInvertMouse->IsChecked());
	aObj.AddVarBool("SmoothMouse", mpChBSmoothMouse->IsChecked());
	aObj.AddVarFloat("MouseSensitivity", GetSensitivity());
	aObj.AddVarFloat("MouseSmoothAmount", GetMouseSmoothAmount());

	aObj.AddVarBool("GamepadInvertLook", mpChBGamepadInvertLook->IsChecked());
	aObj.AddVarBool("SmoothGamepad", mpChBSmoothGamepad->IsChecked());
	aObj.AddVarFloat("GamepadLookSensitivity", GetGamepadLookSensitivity());
	aObj.AddVarFloat("GamepadDeadZone", GetGamepadDeadzone());
	aObj.AddVarFloat("GamepadSmoothAmount", GetGamepadSmoothAmount());
	aObj.AddVarInt("GamepadIconStyle", mpCBButtonIconStyle->GetSelectedItem());
	aObj.AddVarBool("ToggleRun", mpChBToggleRun->IsChecked());

	////////////////////////////////
	// Sound
	aObj.AddVarFloat("SoundVolume", GetVolume());
	aObj.AddVarFloat("MusicVolume", GetMusicVolume());
	aObj.AddVarFloat("VoiceVolume", GetVoiceVolume());

	cWidgetItem* pItem = mpCBSndDevice->GetItem(mpCBSndDevice->GetSelectedItem());
	int lDevID = -1;
	if (pItem)
	{
		iSoundDeviceIdentifier* pSndDev = (iSoundDeviceIdentifier*)pItem->GetUserData();
		lDevID = pSndDev->GetID();
	}

	aObj.AddVarInt("SoundDeviceID", lDevID);

	aObj.AddVarBool(GetStringFromOptionsSoundType(eLuxOptionsSoundType_Reverb),		mpChBReverb->IsChecked());
	aObj.AddVarBool(GetStringFromOptionsSoundType(eLuxOptionsSoundType_HRTF),		mpChBHRTF->IsChecked());
	aObj.AddVarBool(GetStringFromOptionsSoundType(eLuxOptionsSoundType_Occlusion),	mpChBOcclusion->IsChecked());
}


//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// CALLBACKS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

bool cLuxMainMenu_Options::Window_OnUpdate(iWidget* apWidget, const cGuiMessageData& aData)
{
	///////////////////////////////////////////////////
	// If there is a popup active, dont update tips
	if (mpGuiSet->PopUpIsActive())
		return true;

	////////////////////////////////////////////////////
	// Update Tip label fade
	cColor labelCol = mpLTip->GetDefaultFontColor();
	
	// Make fully opaque
	if (mbTipFadeRestart)
	{
		if (mbTipTextReset)
		{
			mbTipTextReset = false;
			mpLTip->SetScrollOffset(0);
		}
		labelCol = labelCol + cColor(0, aData.mfVal * 3);
		if (labelCol.a >= 1.0f)
		{
			labelCol.a = 1.0f;
			//mbTipFadeRestart = false;
		}
		mpLTip->SetDefaultFontColor(labelCol);
	}
	// Fade out
	else
	{
		if (labelCol.a > 0.0f)
		{
			mpLTip->SetDefaultFontColor(labelCol - cColor(0, aData.mfVal * 0.8f));
		}
		else if (mbTipTextReset == false)
		{
			mbTipTextReset = true;
		}
	}

	///////////////////////////////////////////////////
	// Update Tip label text

	if (mbTipWidgetUpdated)
	{
		mbTipWidgetUpdated = false;

		if (mpCurrentTipWidget && mpCurrentTipWidget->GetUserData())
		{
			cLuxOption_ExtData* pData = (cLuxOption_ExtData*)mpCurrentTipWidget->GetUserData();
			tWString sRestart = pData->mbNeedsRestart ? _W(" (") + kTranslate("OptionsMenu", "ReqRestart") + _W(")") : _W("");

			mpLTip->SetText(pData->msMessage + sRestart);
		}
	}

	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu_Options, Window_OnUpdate);

//-----------------------------------------------------------------------

bool cLuxMainMenu_Options::Option_OnMouseEnter(iWidget* apWidget, const cGuiMessageData& aData)
{
	if (apWidget->GetUserData() == NULL)
		return true;

	SetCurrentTipWidget(apWidget);

	/////////////
	// Make sure the focused widget is visible
	if (aData.mMessage == eGuiMessage_GetUINavFocus)
	{
		iWidget* pParent = apWidget->GetParent();

		if (pParent)
		{
			iWidget* pParent2 = pParent->GetParent();
			cWidgetFrame* pFrame = dynamic_cast<cWidgetFrame*>(pParent2);

			if (pFrame == NULL
				&& pParent2 != NULL)
			{
				pFrame = dynamic_cast<cWidgetFrame*>(pParent2->GetParent());
			}

			if (pFrame)
			{
				cVector3f vFramePos = pFrame->GetGlobalPosition();
				cVector3f vWidgedPos = apWidget->GetGlobalPosition();
				cVector3f vScrollAmount = pFrame->GetScrollAmount();
				cVector3f vScrollPos = vWidgedPos + vScrollAmount - vFramePos;
				vScrollPos.y -= 150;
				pFrame->ScrollToPosition(cVector2f(vScrollPos.x, vScrollPos.y));
			}
		}
	}
	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu_Options, Option_OnMouseEnter);

//-----------------------------------------------------------------------

bool cLuxMainMenu_Options::Option_OnMouseLeave(iWidget* apWidget, const cGuiMessageData& aData)
{
	SetCurrentTipWidget(NULL);
	mbTipFadeRestart = false;
	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu_Options, Option_OnMouseLeave);

//-----------------------------------------------------------------------

bool cLuxMainMenu_Options::Option_OnChangeValue(iWidget* apWidget, const cGuiMessageData& aData)
{
	if (mbSettingInitialValues)
		return true;

	if (apWidget == mpCBDisplayMode)
		mpCBResolution->SetEnabled(mpCBDisplayMode->GetSelectedItem() != eDisplayMode_Borderless);

	if (apWidget->GetUserData())
	{
		cLuxOption_ExtData* pData = (cLuxOption_ExtData*)apWidget->GetUserData();
		if (pData->mbNeedsRestart)
			gpBase->mpConfigHandler->SetGameNeedsRestart();
	}

	if(apWidget != mpSVolume && apWidget != mpSMusic && apWidget != mpSMouseSensitivity && apWidget != mpSVoice)
		gpBase->mpSoundHandler->PlayUI(eLuxUISound_MenuPositive);

	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu_Options, Option_OnChangeValue);

//-----------------------------------------------------------------------

bool cLuxMainMenu_Options::SharpnessSlider_OnMove(iWidget* apWidget, const cGuiMessageData& aData)
{
	float fSharpness = GetSharpness();
	SetSharpnessLabelString(fSharpness);
	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu_Options, SharpnessSlider_OnMove);


//-----------------------------------------------------------------------

bool cLuxMainMenu_Options::GammaSlider_OnMove(iWidget* apWidget, const cGuiMessageData& aData)
{
	float fGamma = GetGamma();
	SetGammaLabelString(fGamma);

	iLowLevelGraphics* pLowGfx = gpBase->mpEngine->GetGraphics()->GetLowLevel();

	pLowGfx->SetBrightness(fGamma);

	for(int i=0; i<2; i++)
	{
		float fMul = (i == 0) ? pLowGfx->GetBrightness() : cMath::Max(pLowGfx->GetBrightness() - 1.0f, 0.0f);
		mpGammaImage[i]->SetColorMul(fMul);
	}

	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu_Options, GammaSlider_OnMove);

//-----------------------------------------------------------------------

bool cLuxMainMenu_Options::FovSlider_OnMove(iWidget* apWidget, const cGuiMessageData& aData)
{
	float fFov = GetFov();
	SetFovLabelString(fFov);
	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu_Options, FovSlider_OnMove);

//-----------------------------------------------------------------------

bool cLuxMainMenu_Options::MouseSensitivitySlider_OnMove(iWidget* apWidget, const cGuiMessageData& aData)
{
	float fSensitivity = GetSensitivity();
	SetSensitivityLabelString(fSensitivity);

	gpBase->mpInputHandler->SetMouseSensitivity(fSensitivity);

	gpBase->mpSoundHandler->PlayUI(eLuxUISound_MenuPositive);

	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu_Options, MouseSensitivitySlider_OnMove);

//-----------------------------------------------------------------------

bool cLuxMainMenu_Options::MouseSmoothAmountSlider_OnMove(iWidget* apWidget, const cGuiMessageData& aData)
{
	float fAmount = GetMouseSmoothAmount();
	SetMouseSmoothAmountLabelString(fAmount);

	gpBase->mpInputHandler->SetSmoothMouseStrength(fAmount);
	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu_Options, MouseSmoothAmountSlider_OnMove);

//-----------------------------------------------------------------------

bool cLuxMainMenu_Options::GamepadLookSensitivitySlider_OnMove(iWidget* apWidget, const cGuiMessageData& aData)
{
	float fSensitivity = GetGamepadLookSensitivity();
	SetGamepadLookSensitivityLabelString(fSensitivity);

	gpBase->mpInputHandler->SetGamepadLookSensitivity(fSensitivity);
	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu_Options, GamepadLookSensitivitySlider_OnMove);

bool cLuxMainMenu_Options::GamepadDeadzoneSlider_OnMove(iWidget* apWidget, const cGuiMessageData& aData)
{
	float fSensitivity = GetGamepadDeadzone();
	SetGamepadDeadzoneLabelString(fSensitivity);

	gpBase->mpInputHandler->SetGamepadDeadzone(fSensitivity);
	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu_Options, GamepadDeadzoneSlider_OnMove);

//-----------------------------------------------------------------------

bool cLuxMainMenu_Options::GamepadSmoothAmountSlider_OnMove(iWidget* apWidget, const cGuiMessageData& aData)
{
	float fSmoothAmount = GetGamepadSmoothAmount();
	SetGamepadSmoothAmountLabelString(fSmoothAmount);

	gpBase->mpInputHandler->SetSmoothGamepadLookStrength(fSmoothAmount);
	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu_Options, GamepadSmoothAmountSlider_OnMove);

//-----------------------------------------------------------------------

bool cLuxMainMenu_Options::SoundSlider_OnMove(iWidget* apWidget, const cGuiMessageData& aData)
{
	float fSndVol = GetVolume();
	SetVolumeLabelString(fSndVol);

	gpBase->mpEngine->GetSound()->GetLowLevel()->SetVolume(fSndVol);
	gpBase->mpSoundHandler->PlayUI(eLuxUISound_VolumeSliderChange);

	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu_Options, SoundSlider_OnMove);

//-----------------------------------------------------------------------

bool cLuxMainMenu_Options::MusicSlider_OnMove(iWidget* apWidget, const cGuiMessageData& aData)
{
	float fMusicVol = GetMusicVolume();
	SetMusicLabelString(fMusicVol);

	gpBase->mpMusicHandler->SetUserMusicVolume(fMusicVol);
	gpBase->mpSoundHandler->PlayUI(eLuxUISound_VolumeSliderChange);

	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu_Options, MusicSlider_OnMove);

//-----------------------------------------------------------------------

bool cLuxMainMenu_Options::VoiceSlider_OnMove(iWidget* apWidget, const cGuiMessageData& aData)
{
	float fVoiceVol = GetVoiceVolume();
	SetVoiceLabelString(fVoiceVol);

	cSoundHandler* pSound = gpBase->mpEngine->GetSound()->GetSoundHandler();

	pSound->SetVoiceVolume(fVoiceVol);
	gpBase->mpSoundHandler->PlayUI(eLuxUISound_VolumeSliderChange);

	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu_Options, VoiceSlider_OnMove);

//-----------------------------------------------------------------------

bool cLuxMainMenu_Options::PressToggleShowGfxOptions(iWidget* apWidget, const cGuiMessageData& aData)
{
	bool bBasicVisible = mpDBasicGfxOptions->IsVisible();
	tWString sText[] = { kTranslate("OptionsMenu", "BasicOptions"), kTranslate("OptionsMenu", "AdvancedOptions") };

	mpDBasicGfxOptions->SetVisible(bBasicVisible == false);
	mpDBasicGfxOptions->SetEnabled(bBasicVisible == false);

	mpDAdvancedGfxOptions->SetVisible(bBasicVisible);
	mpDAdvancedGfxOptions->SetEnabled(bBasicVisible);

	cWidgetTab* pTab = mpTabGraphics;

	if (bBasicVisible)
	{
		mpBToggleShowGfxOptions->SetFocusNavigation(eUIArrow_Up, mpCBRefraction);
		mpBToggleShowGfxOptions->SetFocusNavigation(eUIArrow_Down, mpBOK);
		
		pTab->GetTabLabel()->SetUserData(mpBToggleShowGfxOptions);
	}
	else
	{
		mpBToggleShowGfxOptions->SetFocusNavigation(eUIArrow_Up, mpSGamma);
		mpBToggleShowGfxOptions->SetFocusNavigation(eUIArrow_Left, mpSGamma);
		mpBToggleShowGfxOptions->SetFocusNavigation(eUIArrow_Right, mpSFOV);
		mpBToggleShowGfxOptions->SetFocusNavigation(eUIArrow_Down, mpBOK);

		pTab->GetTabLabel()->SetUserData(mpCBResolution);
	}

	apWidget->SetText(sText[bBasicVisible == false]);

	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu_Options, PressToggleShowGfxOptions);

//-----------------------------------------------------------------------

bool cLuxMainMenu_Options::PressKeyConfig(iWidget* apWidget, const cGuiMessageData& aData)
{
	mbKeyConfigOpen = true;
	gpBase->mpMainMenu->SetWindowActive(eLuxMainMenuWindow_KeyConfig);

	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu_Options, PressKeyConfig);

//-----------------------------------------------------------------------

bool cLuxMainMenu_Options::PressOK(iWidget* apWidget, const cGuiMessageData& aData)
{
	ApplyChanges();
	gpBase->SaveConfig();
	//If some major stuff (that needs restart) have been changed. Then say so!
	if (gpBase->mpConfigHandler->ShowRestartWarning(mpGuiSet, this, kGuiCallback(MessageBoxCallback)) == false)
		gpBase->mpMainMenu->SetWindowActive(eLuxMainMenuWindow_LastEnum);

	gpBase->mpSoundHandler->PlayUI(eLuxUISound_MenuPositive);

	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu_Options, PressOK);

//-----------------------------------------------------------------------

bool cLuxMainMenu_Options::PressCancel(iWidget* apWidget, const cGuiMessageData& aData)
{
	///////////////////////////////
	//Cancel any changes made

	if (cPostEffect_Sharpen* pSharpenPostfx = static_cast<cPostEffect_Sharpen*>(gpBase->mpMapHandler->GetPostEffect_Sharpen()))
	{
		pSharpenPostfx->SetSharpness(mInitialValues.GetVarFloat(GetStringFromOptionsGraphicsType(eLuxOptionsGraphicsType_Sharpness)));
	}

	gpBase->mpEngine->GetGraphics()->GetLowLevel()->SetBrightness(mInitialValues.GetVarFloat("Gamma"));
	gpBase->mpPlayer->FadeUserFOVMulTo(mInitialValues.GetVarFloat("Fov"));
	gpBase->mpInputHandler->SetMouseSensitivity(mInitialValues.GetVarFloat("MouseSensitivity"));
	gpBase->mpInputHandler->SetSmoothMouseStrength(mInitialValues.GetVarFloat("MouseSmoothAmount"));

	gpBase->mpInputHandler->SetGamepadLookSensitivity(mInitialValues.GetVarFloat("GamepadLookSensitivity"));
	gpBase->mpInputHandler->SetGamepadDeadzone(mInitialValues.GetVarFloat("GamepadDeadZone"));
	gpBase->mpInputHandler->SetSmoothGamepadLookStrength(mInitialValues.GetVarFloat("GamepadSmoothAmount"));

	gpBase->mpEngine->GetSound()->GetLowLevel()->SetVolume(mInitialValues.GetVarFloat("SoundVolume"));
	gpBase->mpMusicHandler->SetUserMusicVolume(mInitialValues.GetVarFloat("MusicVolume"));
	gpBase->mpEngine->GetSound()->GetSoundHandler()->SetVoiceVolume(mInitialValues.GetVarFloat("VoiceVolume"));

	gpBase->mpConfigHandler->mbEnableReverb = mInitialValues.GetVarBool(GetStringFromOptionsSoundType(eLuxOptionsSoundType_Reverb));
	gpBase->mpConfigHandler->mbHRTF = mInitialValues.GetVarBool(GetStringFromOptionsSoundType(eLuxOptionsSoundType_HRTF));
	gpBase->mpConfigHandler->mbSoundOcclusion = mInitialValues.GetVarBool(GetStringFromOptionsSoundType(eLuxOptionsSoundType_Occlusion));

	MessageBoxCallback(apWidget, aData);

	gpBase->mpSoundHandler->PlayUI(eLuxUISound_MenuNegative);

	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu_Options, PressCancel);

//-----------------------------------------------------------------------

bool cLuxMainMenu_Options::UIPressCancel(iWidget* apWidget, const cGuiMessageData& aData)
{
	if (aData.mlVal == eUIButton_Secondary)
	{
		return PressCancel(apWidget, aData);
	}

	return false;
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu_Options, UIPressCancel);


//-----------------------------------------------------------------------

void cLuxMainMenu_Options::OnSetActive(bool abX)
{
	// If the key config menu is open, dont touch anything. Else, set up initial values.
	if (abX)
	{
		SetTabNavigation(mpTabGame->GetParentTabFrame()->GetTabOnTop(), true);

		if (mbKeyConfigOpen == false)
		{
			if (mInitialValues.GetVarBool("SettingLanguage", false))
			{
				SetInputValues(mCurrentValues);
				mInitialValues.AddVarBool("SettingLanguage", false);
			}
			else
			{
				if (mInitialValues.GetVarBool("InitialValuesSet") == false)
					DumpInitialValues(mInitialValues);

				SetInputValues(mInitialValues);
				mInitialValues.AddVarBool("InitialValuesSet", true);
			}
		}
		else
			mbKeyConfigOpen = false;
	}

	eUserInputType inputType = gpBase->mpInputHandler->GetLastUserInputType();

	bool bShowGamepad = gpBase->mpInputHandler->IsGamepadPresent() && inputType == eUserInputType_Gamepad;

	bool bShowKeyboard = inputType == eUserInputType_Keyboard;

	for (int i = 0; i < 2; ++i)
	{
		mpKeyboardHint[i]->SetVisible(bShowKeyboard);
	}

	eLuxInputGamepadIconStyle eStyle = gpBase->mpInputHandler->GetGamepadIconStyle();

	if (mpShoulderHint[0])
	{
		mpShoulderHint[0]->SetVisible(bShowGamepad && (eStyle == eLuxInputGamepadIconStyle_Default));
		mpShoulderHint[1]->SetVisible(bShowGamepad && (eStyle == eLuxInputGamepadIconStyle_Default));
	}
	if (mpShoulderHint[2])
	{
		mpShoulderHint[2]->SetVisible(bShowGamepad && (eStyle == eLuxInputGamepadIconStyle_Alternate));
		mpShoulderHint[3]->SetVisible(bShowGamepad && (eStyle == eLuxInputGamepadIconStyle_Alternate));
	}
}

//-----------------------------------------------------------------------

bool cLuxMainMenu_Options::MessageBoxCallback(iWidget* apWidget, const cGuiMessageData& aData)
{
	gpBase->mpMainMenu->SetWindowActive(eLuxMainMenuWindow_LastEnum);
	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu_Options, MessageBoxCallback);

//-----------------------------------------------------------------------

bool cLuxMainMenu_Options::TabFrame_OnPageChange(iWidget* apWidget, const cGuiMessageData& aData)
{
	cWidgetTabFrame* pTabFrame = static_cast<cWidgetTabFrame*>(apWidget);
	cWidgetTab* pTab = pTabFrame->GetTab(aData.mlVal);

	SetTabNavigation(pTab, true);
	gpBase->mpSoundHandler->PlayUI(eLuxUISound_MenuPositive);

	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu_Options, TabFrame_OnPageChange);

//-----------------------------------------------------------------------

bool cLuxMainMenu_Options::TabFrame_OnKeyPress(iWidget* apWidget, const cGuiMessageData& aData)
{
	if (mpGuiSet->PopUpIsActive())
		return false;

	if (aData.mKeyPress.mlModifier != eKeyModifier_None)
		return false;

	int lButton;

	switch (aData.mKeyPress.mKey)
	{
	case eKey_Q:
		lButton = eUIButton_PrevPage;
		break;
	case eKey_E:
		lButton = eUIButton_NextPage;
		break;
	default:
		return false;
	}

	return apWidget->ProcessMessage(eGuiMessage_UIButtonPress, cGuiMessageData(lButton));
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu_Options, TabFrame_OnKeyPress);

//-----------------------------------------------------------------------

void cLuxMainMenu_Options::SetTabNavigation(cWidgetTab* apTab, bool abSetFocus)
{
	iWidget* pFirstWidget = static_cast<iWidget*>(apTab->GetTabLabel()->GetUserData());
	iWidget* pLastWidget = static_cast<iWidget*>(apTab->GetUserData());

	mpGuiSet->SetDefaultFocusNavWidget(pFirstWidget);
	if (abSetFocus)
		mpGuiSet->SetFocusedWidget(pFirstWidget);

	mpBOK->SetFocusNavigation(eUIArrow_Up, pLastWidget);
	mpBCancel->SetFocusNavigation(eUIArrow_Up, pLastWidget);
}

//-----------------------------------------------------------------------
