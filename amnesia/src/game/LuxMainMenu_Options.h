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

#ifndef LUX_MAIN_MENU_OPTIONS_H
#define LUX_MAIN_MENU_OPTIONS_H

 //----------------------------------------------

#include "LuxMainMenu.h"

//----------------------------------------------

class cLuxOption_ExtData
{
public:
	cLuxOption_ExtData(bool abNeedsRestart, const tWString& asMessage) { mbNeedsRestart = abNeedsRestart; msMessage = asMessage; }

	bool mbNeedsRestart;
	tWString msMessage;
};

typedef std::vector<cLuxOption_ExtData*> tOptionDataVec;
typedef tOptionDataVec::iterator		 tOptionDataVecIt;

//----------------------------------------------

class cLuxMainMenu_Options : public iLuxMainMenuWindow
{
public:
	cLuxMainMenu_Options(cGuiSet* apGuiSet, cGuiSkin* apGuiSkin);
	~cLuxMainMenu_Options();

	void CreateGui();

	void ExitPressed();

private:
	void OnSetActive(bool abX);

	void CreateMainGui();

	void AddGameOptions(cWidgetTab* apTab);
	void AddGraphicsOptions(cWidgetTab* apTab);
	void AddInputOptions(cWidgetTab* apTab);
	void AddSoundOptions(cWidgetTab* apTab);

	void AddBasicGfxOptions(cWidgetDummy* apDummy);
	void AddAdvancedGfxOptions(cWidgetDummy* apDummy);

	void SetInputValues(cResourceVarsObject& pObj);

	void SetUpInput(cWidgetLabel* apLabel, iWidget* apInput, bool abNeedsRestart, const tWString& asMessage);
	cLuxOption_ExtData* AddOptionData(bool abNeedsRestart, const tWString& asMessage);
	void SetCurrentTipWidget(iWidget* apWidget);

	void ApplyChanges();
	
	float GetSharpness() { return GetSliderValue(mpSSharpness, mfSharpenMin, mfSharpenMax); }
	float GetFov() { return GetSliderValue(mpSFOV, mfFOVMin, mfFOVMax); }
	float GetGamma() { return GetSliderValue(mpSGamma, mfGammaMin, mfGammaMax); }
	float GetSensitivity() { return GetSliderValue(mpSMouseSensitivity, mfMouseSensitivityMin, mfMouseSensitivityMax); }
	float GetMouseSmoothAmount() { return GetSliderValue(mpSMouseSmoothAmount, mfMouseSmoothMin, mfMouseSmoothMax); }
	float GetGamepadLookSensitivity() { return GetSliderValue(mpSGamepadLookSensitivity, mfGamepadLookSensitivityMin, mfGamepadLookSensitivityMax); }
	float GetGamepadDeadzone() { return GetSliderValue(mpSGamepadDeadzone, mfGamepadDeadzoneMin, mfGamepadDeadzoneMax); }
	float GetGamepadSmoothAmount() { return GetSliderValue(mpSGamepadSmoothAmount, mfGamepadSmoothMin, mfGamepadSmoothMax); }
	float GetVolume() { return GetSliderValue(mpSVolume, mfVolumeMin, mfVolumeMax); }
	float GetMusicVolume() { return GetSliderValue(mpSMusic, mfMusicMin, mfMusicMax); }
	float GetVoiceVolume() { return GetSliderValue(mpSVoice, mfVoiceMin, mfVoiceMax); }

	void SetSharpnessLabelString(float afX);
	void SetGammaLabelString(float afX);
	void SetFovLabelString(float afX);
	void SetSensitivityLabelString(float afX);
	void SetMouseSmoothAmountLabelString(float afX);
	void SetGamepadLookSensitivityLabelString(float afX);
	void SetGamepadDeadzoneLabelString(float afX);
	void SetGamepadSmoothAmountLabelString(float afX);
	void SetVolumeLabelString(float afX);
	void SetMusicLabelString(float afX);
	void SetVoiceLabelString(float afX);

	bool ChangeLanguage(iWidget* apWidget, const cGuiMessageData& aData);
	kGuiCallbackDeclarationEnd(ChangeLanguage);

	void PopulateLanguageList();

	void PopulateSoundDevices();

	////////////////////////
	// Slider value helpers
	void SetUpSlider(cWidgetSlider* apSlider, float afMinValue, float afMaxValue, float afStepValue,
		tGuiCallbackFunc apCallback = NULL, cWidgetLabel** apValueDis  = NULL);
	void SetSliderValue(cWidgetSlider* apSlider, float afValue, bool abGenCallback, float afMinValue, float afMaxValue);
	float GetSliderValue(cWidgetSlider* apSlider, float afMinValue, float afMaxValue);

	void SetSliderLabelString(cWidgetLabel* apLabel, float afValue,
		float afMinValue, float afMaxValue,
		const tWString& asMin = _W(""), const tWString& asMax = _W(""));

	////////////////////////
	// Persistence of vars
	void DumpInitialValues(cResourceVarsObject& aObj);
	void DumpCurrentValues(cResourceVarsObject& aObj);

	////////////////////////
	// Callbacks
	bool TabFrame_OnPageChange(iWidget* apWidget, const cGuiMessageData& aData);
	kGuiCallbackDeclarationEnd(TabFrame_OnPageChange);
	
	bool TabFrame_OnKeyPress(iWidget* apWidget, const cGuiMessageData& aData);
	kGuiCallbackDeclarationEnd(TabFrame_OnKeyPress);


	void SetTabNavigation(cWidgetTab* apTab, bool abSetFocus);

	////////////////////////
	// Properties
	cVector2f mvWindowSize;
	bool mbShowCommentary;

	///////////////////////
	// Data and variables

	//0,1 = ms | 2,3 = sony
	iWidget* mpShoulderHint[4];
	cWidgetLabel* mpKeyboardHint[2];

	tWStringVec mvLangFiles;

	cWidgetTab* mpTabGame;
	cWidgetTab* mpTabGraphics;
	cWidgetTab* mpTabInput;
	cWidgetTab* mpTabSound;

	cWidgetButton* mpBOK;
	cWidgetButton* mpBCancel;

	// Tip Label
	cWidgetLabel* mpLTip;

	// Game
	cWidgetCheckBox* mpChBShowSubtitles;
	cWidgetCheckBox* mpChBAnimateSubtitles;
	cWidgetComboBox* mpCBLanguage;
	cWidgetCheckBox* mpChBShowHints;
	cWidgetCheckBox* mpChBShowDeathHints;
	cWidgetCheckBox* mpChBShowCrosshair;
	cWidgetCheckBox* mpChBCompensateCrosshair;
	cWidgetComboBox* mpCBFocusIconStyle;
	cWidgetComboBox* mpCBItemPickupStyle;
	cWidgetCheckBox* mpChBShowCommentary;

	// Graphics
	cWidgetDummy* mpDBasicGfxOptions;
	cWidgetComboBox* mpCBResolution;
	cWidgetComboBox* mpCBDisplayMode;
	cWidgetCheckBox* mpChBVSync;
	// cWidgetCheckBox *mpChBAdaptiveVSync;

	cWidgetComboBox* mpCBTextureSizeLevel;

	cWidgetButton* mpBToggleShowGfxOptions;
	cWidgetDummy* mpDAdvancedGfxOptions;
	cWidgetComboBox* mpCBTextureFilter;

	cWidgetComboBox* mpCBShadows;
	cWidgetCheckBox* mpChBLightSourceShadows;

	cWidgetComboBox* mpCBTranspQuality;
	cWidgetCheckBox* mpChBFogAntiBand;
	cWidgetComboBox* mpCBRefraction;
	cWidgetSlider*	 mpSSharpness;

	cWidgetComboBox* mpCBAnisotropy;
	cWidgetCheckBox* mpChBParallax;
	cWidgetComboBox* mpCBParallaxQuality;

	cWidgetCheckBox* mpChBFXAA;

	cWidgetComboBox* mpCBMotionBlur;
	cWidgetComboBox* mpCBColorGrade;
	cWidgetComboBox* mpCBLensDistortion;
	
	cWidgetCheckBox* mpChBRadialBlur;
	cWidgetCheckBox* mpChBInsanity;
	cWidgetCheckBox* mpChBBloom;

	cWidgetComboBox* mpCBSSAO;

	//0=alpha, 1=add
	cWidgetImage* mpGammaImage[2];
	cWidgetLabel* mpLGamma;
	cWidgetSlider* mpSGamma;

	cWidgetLabel* mpLSharpness;
	cWidgetLabel* mpLFov;
	cWidgetSlider* mpSFOV;

	iWidget* mpLastFocusedWidget;
	bool mbHideWindow;

	// Input
	cWidgetCheckBox* mpChBInvertMouse;
	cWidgetCheckBox* mpChBSmoothMouse;
	cWidgetLabel* mpLMouseSmoothAmount;
	cWidgetSlider* mpSMouseSmoothAmount;

	cWidgetLabel* mpLMouseSensitivity;
	cWidgetSlider* mpSMouseSensitivity;

	cWidgetCheckBox* mpChBSmoothGamepad;
	cWidgetSlider* mpSGamepadSmoothAmount;
	cWidgetCheckBox* mpChBGamepadInvertLook;
	cWidgetLabel* mpLGamepadLookSensitivity;
	cWidgetSlider* mpSGamepadLookSensitivity;

	cWidgetLabel* mpLGamepadSmoothAmount;
	cWidgetLabel* mpLGamepadDeadzone;
	cWidgetSlider* mpSGamepadDeadzone;

	cWidgetComboBox* mpCBButtonIconStyle;

	cWidgetCheckBox* mpChBToggleRun;

	cWidgetButton* mpBKeyConfig;

	// Sound
	cWidgetLabel* mpLVolume;
	cWidgetSlider* mpSVolume;

	cWidgetLabel* mpLMusic;
	cWidgetSlider* mpSMusic;

	cWidgetLabel* mpLVoice;
	cWidgetSlider* mpSVoice;

	cWidgetLabel* mpLSndDevice;
	cWidgetComboBox* mpCBSndDevice;

	cWidgetCheckBox* mpChBReverb;
	cWidgetCheckBox* mpChBHRTF;
	cWidgetCheckBox* mpChBOcclusion;

	float mfSharpenMin;
	float mfSharpenMax;
	float mfSharpenStep;

	float mfGammaMin;
	float mfGammaMax;
	float mfGammaStep;

	float mfFOVMin;
	float mfFOVStep;
	float mfFOVMax;

	float mfMouseSensitivityMin;
	float mfMouseSensitivityMax;
	float mfMouseSensitivityStep;

	float mfMouseSmoothMin;
	float mfMouseSmoothMax;
	float mfMouseSmoothStep;

	float mfGamepadLookSensitivityMin;
	float mfGamepadLookSensitivityMax;
	float mfGamepadLookSensitivityStep;

	float mfGamepadSmoothMin;
	float mfGamepadSmoothMax;
	float mfGamepadSmoothStep;

	float mfGamepadDeadzoneMin;
	float mfGamepadDeadzoneMax;
	float mfGamepadDeadzoneStep;

	float mfVolumeMin;
	float mfVolumeMax;
	float mfVolumeStep;

	float mfMusicMin;
	float mfMusicMax;
	float mfMusicStep;

	float mfVoiceMin;
	float mfVoiceMax;
	float mfVoiceStep;

	// Old values
	tString msOldLanguage;
	float mfOldGamma;
	float mfOldSensitivity;
	float mfOldVolume;

	bool mbTipFadeRestart;
	bool mbTipWidgetUpdated;
	bool mbTipTextReset;
	iWidget* mpCurrentTipWidget;
	tOptionDataVec mvOptionData;

	bool mbSettingInitialValues;

	bool mbKeyConfigOpen;

	tVideoModeVec mvScreenSizes;

	tSoundDeviceVec mvSoundDevices;

	// Initial config
	static cResourceVarsObject mInitialValues;
	static cResourceVarsObject mCurrentValues;

	///////////////////////
	// Widget callbacks
	bool Window_OnUpdate(iWidget* apWidget, const cGuiMessageData& aData);
	kGuiCallbackDeclarationEnd(Window_OnUpdate);

	bool Option_OnMouseEnter(iWidget* apWidget, const cGuiMessageData& aData);
	kGuiCallbackDeclarationEnd(Option_OnMouseEnter);

	bool Option_OnMouseLeave(iWidget* apWidget, const cGuiMessageData& aData);
	kGuiCallbackDeclarationEnd(Option_OnMouseLeave);

	bool Option_OnChangeValue(iWidget* apWidget, const cGuiMessageData& aData);
	kGuiCallbackDeclarationEnd(Option_OnChangeValue);

	bool SharpnessSlider_OnMove(iWidget* apWidget, const cGuiMessageData& aData);
	kGuiCallbackDeclarationEnd(SharpnessSlider_OnMove);

	bool GammaSlider_OnMove(iWidget* apWidget, const cGuiMessageData& aData);
	kGuiCallbackDeclarationEnd(GammaSlider_OnMove);

	bool FovSlider_OnMove(iWidget* apWidget, const cGuiMessageData& aData);
	kGuiCallbackDeclarationEnd(FovSlider_OnMove);

	bool MouseSensitivitySlider_OnMove(iWidget* apWidget, const cGuiMessageData& aData);
	kGuiCallbackDeclarationEnd(MouseSensitivitySlider_OnMove);

	bool MouseSmoothAmountSlider_OnMove(iWidget* apWidget, const cGuiMessageData& aData);
	kGuiCallbackDeclarationEnd(MouseSmoothAmountSlider_OnMove);

	bool GamepadLookSensitivitySlider_OnMove(iWidget* apWidget, const cGuiMessageData& aData);
	kGuiCallbackDeclarationEnd(GamepadLookSensitivitySlider_OnMove);

	bool GamepadDeadzoneSlider_OnMove(iWidget* apWidget, const cGuiMessageData& aData);
	kGuiCallbackDeclarationEnd(GamepadDeadzoneSlider_OnMove);

	bool GamepadSmoothAmountSlider_OnMove(iWidget* apWidget, const cGuiMessageData& aData);
	kGuiCallbackDeclarationEnd(GamepadSmoothAmountSlider_OnMove);

	bool SoundSlider_OnMove(iWidget* apWidget, const cGuiMessageData& aData);
	kGuiCallbackDeclarationEnd(SoundSlider_OnMove);

	bool MusicSlider_OnMove(iWidget* apWidget, const cGuiMessageData& aData);
	kGuiCallbackDeclarationEnd(MusicSlider_OnMove);	
	
	bool VoiceSlider_OnMove(iWidget* apWidget, const cGuiMessageData& aData);
	kGuiCallbackDeclarationEnd(VoiceSlider_OnMove);

	bool PressToggleShowGfxOptions(iWidget* apWidget, const cGuiMessageData& aData);
	kGuiCallbackDeclarationEnd(PressToggleShowGfxOptions);

	bool PressKeyConfig(iWidget* apWidget, const cGuiMessageData& aData);
	kGuiCallbackDeclarationEnd(PressKeyConfig);

	bool PressOK(iWidget* apWidget, const cGuiMessageData& aData);
	kGuiCallbackDeclarationEnd(PressOK);

	bool PressCancel(iWidget* apWidget, const cGuiMessageData& aData);
	kGuiCallbackDeclarationEnd(PressCancel);

	bool UIPressCancel(iWidget* apWidget, const cGuiMessageData& aData);
	kGuiCallbackDeclarationEnd(UIPressCancel);

	bool MessageBoxCallback(iWidget* apWidget, const cGuiMessageData& aData);
	kGuiCallbackDeclarationEnd(MessageBoxCallback);
};

//----------------------------------------------


#endif // LUX_MAIN_MENU_OPTIONS_H
