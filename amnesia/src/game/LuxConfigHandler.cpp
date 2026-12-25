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

#include "LuxConfigHandler.h"

#include "LuxMap.h"
#include "LuxMapHandler.h"
#include "LuxInputHandler.h"
#include "LuxHintHandler.h"
#include "LuxHelpFuncs.h"
#include "LuxSoundHandler.h"

// TODO: there is some cleanup to do here

//////////////////////////////////////////////////////////////////////////
// CONSTRUCTORS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

cLuxConfigHandler::cLuxConfigHandler()
{
	mbGameNeedsRestart = false;
	mbRestartDialogShown = false;
}

//-----------------------------------------------------------------------

cLuxConfigHandler::~cLuxConfigHandler()
{
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// PUBLIC METHODS
//////////////////////////////////////////////////////////////////////////

eDisplayMode GetLegacyDisplayModeMapping(bool abFullscreen, int alDisplayMode, const cVector2l& avScreenSize)
{
	if (alDisplayMode >= eDisplayMode_Windowed && alDisplayMode < eDisplayMode_LastEnum)
	{
		return (eDisplayMode)alDisplayMode;
	}

	if (!abFullscreen)
	{
		return eDisplayMode_Windowed;
	}

	if (avScreenSize.x == 0 && avScreenSize.y == 0)
	{
		return eDisplayMode_Borderless;
	}

	return eDisplayMode_Fullscreen;
}

//-----------------------------------------------------------------------

void cLuxConfigHandler::LoadMainConfig()
{
	////////////////////////////////////////////////////////////////////////////////
	// Purpose of this is loading variables that need to be set on engine creation,
	// or set to restart.

	/////////////////////
	// Main
	mbLoadDebugMenu		= gpBase->mpMainConfig->GetBool("Main","LoadDebugMenu", false);
	msLoadDebugMenuSkin = gpBase->mpMainConfig->GetString("Main", "DebugMenuSkin", "gui_default_2.0.skin");
	mbFirstStart		= gpBase->CheckFirstStartFlag()==false;

	msLangFile		= gpBase->mpMainConfig->GetString("Main", "StartLanguage", gpBase->msDefaultGameLanguage);

	msScreenShotExt	= gpBase->mpMainConfig->GetString("Main","ScreenShotExt", "jpg");

	mbForceCacheLoadingAndSkipSaving = gpBase->mpMainConfig->GetBool("Main","ForceCacheLoadingAndSkipSaving", true);
	//mbCreateAndLoadCompressedMaps = gpBase->mpMainConfig->GetBool("Main","CreateAndLoadCompressedMaps", false);

	/////////////////////
	// Scripts
	mbGenerateAngelScriptPredefined = gpBase->mpMainConfig->GetBool("Scripts", "GenerateAngelScriptPredefined", false);
	mbGenerateCodeSnippets			= gpBase->mpMainConfig->GetBool("Scripts", "GenerateCodeSnippets", false);
	mbGenerateScriptApiJson			= gpBase->mpMainConfig->GetBool("Scripts", "GenerateScriptApiJson", false);

	/////////////////////
	// Engine init variables
	mvScreenSize.x		= gpBase->mpMainConfig->GetInt("Screen","Width", 800);
	mvScreenSize.y		= gpBase->mpMainConfig->GetInt("Screen","Height", 600);
    mlDisplay			= gpBase->mpMainConfig->GetInt("Screen","Display", 0);
	mDisplayMode		= GetLegacyDisplayModeMapping(
							gpBase->mpMainConfig->GetBool("Screen", "FullScreen", true), 
							gpBase->mpMainConfig->GetInt("Screen", "DisplayMode", -1),
							mvScreenSize);

	mbVSync				= gpBase->mpMainConfig->GetBool("Screen","Vsync", false);
	mbAdaptiveVSync		= gpBase->mpMainConfig->GetBool("Screen","AdaptiveVsync", false);

	mbFastPhysicsLoad	= gpBase->mpMainConfig->GetBool("MapLoad","FastPhysicsLoad", false);
	mbFastStaticLoad	= gpBase->mpMainConfig->GetBool("MapLoad","FastStaticLoad", false);
	mbFastEntityLoad	= gpBase->mpMainConfig->GetBool("MapLoad","FastEntityLoad", false);

	/////////////////////
	// Graphics variables

	// General
	mbOcclusionTestLights = gpBase->mpMainConfig->GetBool("Graphics", "OcclusionTestLights", true);

	// Shadows
	mbShadowsActive		= gpBase->mpMainConfig->GetBool("Graphics", "ShadowsActive", true);
	mlShadowQuality		= gpBase->mpMainConfig->GetInt("Graphics", "ShadowQuality", eShadowMapQuality_High);
	mlShadowRes			= gpBase->mpMainConfig->GetInt("Graphics", "ShadowResolution", eShadowMapResolution_High);
	mbPlayerLightSourceCastShadows = gpBase->mpMainConfig->GetBool("Graphics", "PlayerLightSourceShadows", true);

	// Misc
	mlTranspQuality		= gpBase->mpMainConfig->GetInt("Graphics", "TranspQuality", 3);
	mlRefraction		= gpBase->mpMainConfig->GetInt("Graphics", "Refraction", 3);
	mbFogAntiBand		= gpBase->mpMainConfig->GetBool("Graphics", "FogAntiBand", true);

	// SSAO
	mbSSAOActive		= gpBase->mpMainConfig->GetBool("Graphics","SSAOActive", true);
	mbSSAORangeCheck	= gpBase->mpMainConfig->GetBool("Graphics","SSAORangeCheck", true);
	mlSSAOSamples		= gpBase->mpMainConfig->GetInt("Graphics","SSAOSamples", 8);
	
	// Parallax
	mbParallaxEnabled	= gpBase->mpMainConfig->GetBool("Graphics", "ParallaxEnabled", true);
	mlParallaxQuality	= gpBase->mpMainConfig->GetInt("Graphics", "ParallaxQuality", 2);
	
	// Texture
	mlTextureQuality	= gpBase->mpMainConfig->GetInt("Graphics", "TextureQuality", 0);
	mlTextureFilter		= gpBase->mpMainConfig->GetInt("Graphics", "TextureFilter", eTextureFilter_Trilinear);
	mfTextureAnisotropy = gpBase->mpMainConfig->GetFloat("Graphics", "TextureAnisotropy", 16.0f);

	mbForceShaderModel3And4Off = gpBase->mpMainConfig->GetBool("Graphics", "ForceShaderModel3And4Off", false);

	/////////////////////
	// Sound variables
	mlSoundDevID = gpBase->mpMainConfig->GetInt("Sound", "Device", -1);
	mlMaxSoundChannels = gpBase->mpMainConfig->GetInt("Sound", "MaxChannels", 64);
	mlSoundStreamBuffers = gpBase->mpMainConfig->GetInt("Sound", "StreamBuffers", 4);
	mlSoundStreamBufferSize = gpBase->mpMainConfig->GetInt("Sound", "StreamBufferSize", 262144);

	mbEnableReverb = gpBase->mpMainConfig->GetBool("Sound", "Reverb", true);
	mbHRTF = gpBase->mpMainConfig->GetBool("Sound", "HRTF", true);
	mbSoundOcclusion = gpBase->mpMainConfig->GetBool("Sound", "Occlusion", true);
}

//-----------------------------------------------------------------------

void cLuxConfigHandler::SaveMainConfig()
{
	/////////////////////
	// Main
	gpBase->mpMainConfig->SetBool("Main","LoadDebugMenu", mbLoadDebugMenu);
	if(mbFirstStart) gpBase->RaiseFirstStartFlag();

	gpBase->mpMainConfig->SetString("Main", "StartLanguage", msLangFile);

	gpBase->mpMainConfig->SetString("Main","ScreenShotExt", msScreenShotExt);

	gpBase->mpMainConfig->SetBool("Main","ForceCacheLoadingAndSkipSaving", mbForceCacheLoadingAndSkipSaving);

	/////////////////////
	// Engine init variables
	gpBase->mpMainConfig->SetInt("Screen","Width", mvScreenSize.x);
	gpBase->mpMainConfig->SetInt("Screen","Height", mvScreenSize.y);
	gpBase->mpMainConfig->SetInt("Screen","DisplayMode", (int)mDisplayMode);
	gpBase->mpMainConfig->SetBool("Screen","Vsync", mbVSync);
	gpBase->mpMainConfig->SetBool("MapLoad","FastPhysicsLoad", mbFastPhysicsLoad);
	gpBase->mpMainConfig->SetBool("MapLoad","FastStaticLoad", mbFastStaticLoad);
	gpBase->mpMainConfig->SetBool("MapLoad","FastEntityLoad", mbFastEntityLoad);

	/////////////////////
	// Graphics variables
	cMaterialManager* pMatMgr = gpBase->mpEngine->GetResources()->GetMaterialManager();
	cRenderSettings* pRenderSettings = gpBase->mpMapHandler->GetViewport()->GetRenderSettings();

	gpBase->mpMainConfig->SetFloat("Graphics","Gamma",gpBase->mpEngine->GetGraphics()->GetLowLevel()->GetBrightness());
	gpBase->mpMainConfig->SetInt("Graphics","GBufferType", cRendererDeferred::GetGBufferType());
	gpBase->mpMainConfig->SetInt("Graphics","NumOfGBufferTextures", cRendererDeferred::GetNumOfGBufferTextures());
	
	gpBase->mpMainConfig->SetBool("Graphics", "OcclusionTestLights", mbOcclusionTestLights);

	gpBase->mpMainConfig->SetInt("Graphics","TextureQuality", mlTextureQuality);
	gpBase->mpMainConfig->SetInt("Graphics","TextureFilter", mlTextureFilter);
	gpBase->mpMainConfig->SetFloat("Graphics","TextureAnisotropy", mfTextureAnisotropy);

	gpBase->mpMainConfig->SetBool("Graphics","SSAOActive",mbSSAOActive);
	gpBase->mpMainConfig->SetBool("Graphics","SSAORangeCheck",mbSSAORangeCheck);
	gpBase->mpMainConfig->SetInt("Graphics","SSAOSamples",mlSSAOSamples);
	
	gpBase->mpMainConfig->SetInt("Graphics", "TranspQuality", mlTranspQuality);
	gpBase->mpMainConfig->SetInt("Graphics", "Refraction", mlRefraction);
	gpBase->mpMainConfig->SetBool("Graphics", "FogAntiBand", mbFogAntiBand);
	
	gpBase->mpMainConfig->SetBool("Graphics", "ShadowsActive", mbShadowsActive);
	gpBase->mpMainConfig->SetInt("Graphics","ShadowQuality", mlShadowQuality);
	gpBase->mpMainConfig->SetInt("Graphics","ShadowResolution", mlShadowRes);
	gpBase->mpMainConfig->SetBool("Graphics", "PlayerLightSourceShadows", mbPlayerLightSourceCastShadows);

	gpBase->mpMainConfig->SetInt("Graphics","ParallaxQuality", mlParallaxQuality);
	gpBase->mpMainConfig->SetBool("Graphics", "ParallaxEnabled", mbParallaxEnabled);

	gpBase->mpMainConfig->SetBool("Graphics", "ForceShaderModel3And4Off", mbForceShaderModel3And4Off);

	/////////////////////
	// Sound variables
	cSound *pSound = gpBase->mpEngine->GetSound();
	gpBase->mpMainConfig->SetInt("Sound", "Device", mlSoundDevID);
	gpBase->mpMainConfig->SetFloat("Sound","Volume", pSound->GetLowLevel()->GetVolume());
	gpBase->mpMainConfig->SetFloat("Sound", "VoiceVolume", pSound->GetSoundHandler()->GetVoiceVolume());
	gpBase->mpMainConfig->SetInt("Sound", "MaxChannels", mlMaxSoundChannels);
	gpBase->mpMainConfig->SetInt("Sound", "StreamBuffers", mlSoundStreamBuffers);
	gpBase->mpMainConfig->SetInt("Sound", "StreamBufferSize", mlSoundStreamBufferSize);
	
	gpBase->mpMainConfig->SetBool("Sound", "Reverb", mbEnableReverb);
	gpBase->mpMainConfig->SetBool("Sound", "HRTF", mbHRTF);
	gpBase->mpMainConfig->SetBool("Sound", "Occlusion", mbSoundOcclusion);

	/////////////////////
	// Engine properties
	gpBase->mpMainConfig->SetBool("Engine","SleepWhenOutOfFocus",gpBase->mpEngine->GetWaitIfAppOutOfFocus());
}

//-----------------------------------------------------------------------

bool cLuxConfigHandler::ShowRestartWarning(cGuiSet* apSet, void* apObject, tGuiCallbackFunc apCallback)
{
	///////////////////////////////////////////////////////////////////////////////////
	// This will show a popup if really needed, once per "restarting" setting changed.
	// Also, will return true if the popup was actually shown.
	if(mbGameNeedsRestart && mbRestartDialogShown==false)
	{
		mbRestartDialogShown = true;

		cGuiPopUpMessageBox* pPopUp =
			apSet->CreatePopUpMessageBox(
				_W(""),
				kTranslate("OptionsMenu", "ReqRestartLabel"),
				kTranslate("MainMenu", "Yes"),
				kTranslate("MainMenu", "No"),
				this,
				kGuiCallback(ClickedRestartPopup));

		pPopUp->GetGuiSet()->SetDrawFocus(true);
		return true;
	}

	return false;
}

//-----------------------------------------------------------------------

bool cLuxConfigHandler::ClickedRestartPopup(iWidget* apWidget, const cGuiMessageData& aData)
{
	bool bRestart = (aData.mlVal == 0) ? true : false;
	
	if (bRestart)
	{
		tWString sArg = _W("");

		if (gpBase->DeveloperMode() && !gpBase->GetDeveloperMap().empty())
		{
			sArg = cString::SetFileExtW(cString::To16Char(gpBase->GetDeveloperMap()), _W("map"));
		}

		gpBase->Relaunch(sArg);
		return true;
	}

	gpBase->mpSoundHandler->PlayUI(eLuxUISound_MenuNegative);

	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxConfigHandler, ClickedRestartPopup)

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// PRIVATE METHODS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

//-----------------------------------------------------------------------
