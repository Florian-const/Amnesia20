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

#include "EditorWindowOptions.h"
#include "EditorWorld.h"
#include "EditorWindowViewport.h"
#include "EditorActionHandler.h"
#include "EditorSelection.h"
#include "EngineEntity.h"
#include "EditorHelper.h"

//-----------------------------------------------------------------

cEditorWindowOptions::cEditorWindowOptions(iEditorBase* apEditor) : iEditorWindowPopUp(apEditor, "Options Window", true, false, false, cVector2f(-1))
{
}

//-----------------------------------------------------------------

void cEditorWindowOptions::OnInitLayout()
{
	eEditor editorType = mpEditor->GetEditorType();
	iEditorWindowPopUp::OnInitLayout();
	const float fPadding = mpEditor->GetUserInterfacePadding();

	/////////////////////////////////////////////////////////
	// Setup Window
	cVector2f vWindowSize = cVector2f(640,400);
	vWindowSize.x *= mpEditor->GetUserInterfaceScale();
	vWindowSize.y *= mpEditor->GetUserInterfaceScale();

	mpWindow->SetText(_W("Options"));
	mpWindow->SetSize(vWindowSize);

	cWidgetTabFrame* pFrame = mpSet->CreateWidgetTabFrame(cVector3f(fPadding*2,fPadding*3,0.1f), mpWindow->GetSize()-cVector2f(fPadding*4,fPadding*6), _W(""), mpWindow);
	cWidgetTab* pTab = NULL;
	cVector3f vPos;
	float fTabToPos;
	float fInputWidth;

	/////////////////////////////////////////////////////////
	// General options
	{
		tWStringList lstLabels;
		lstLabels.push_back(_W("Width  "));
		lstLabels.push_back(_W("  Height  "));

		pTab = pFrame->AddTab(_W("General"));
		vPos = cVector3f(fPadding,fPadding,0.1f);

		fInputWidth = pTab->GetSize().x * (2.0f/5.0f);

		// Resolution
		mpInpResolution = CreateInputVec2(vPos, _W("Resolution"), "", pTab, fInputWidth, lstLabels, eEditorInputLayoutStyle_RowLabelOnTop);
		cVector2f vLowerBound = cVector2f(1600.0f * mpEditor->GetUserInterfaceScale(), 900.0f * mpEditor->GetUserInterfaceScale());
		mpInpResolution->SetLowerBound(0, true, vLowerBound.x);
		mpInpResolution->SetLowerBound(1, true, vLowerBound.y);

		mpInpResolution->GetInputWidget(0)->SetToolTip(_W("Defines the window size for the editor in pixels. Min. value: ") + cString::ToStringW((int)vLowerBound.x));
		mpInpResolution->GetInputWidget(1)->SetToolTip(_W("Defines the window size for the editor in pixels. Min. value: ") + cString::ToStringW((int)vLowerBound.y));

		vPos.y += mpInpResolution->GetSize().y + fPadding;

		// UI Scale
		mpInpUIScale = CreateInputNumber(vPos, _W("UI Scaling (%)"), "", pTab, fInputWidth * 0.5f, 1);
		mpInpUIScale->SetLayoutStyle(eEditorInputLayoutStyle_RowLabelOnLeft);
		mpInpUIScale->UpdateLayout();
		mpInpUIScale->SetDecimals(0);
		mpInpUIScale->SetLowerBound(true, 50.0f);
		mpInpUIScale->SetUpperBound(true, 200.0f);
		mpInpUIScale->GetInputWidget()->SetToolTip(_W("Scales user interface elements. Default: 100%"));

		vPos.y += mpInpUIScale->GetSize().y + fPadding * 2;


		// Undo stack
		if(editorType == eEditor_Level || editorType == eEditor_Entity)
		{
			mpInpUndoStackSize = CreateInputNumber(vPos, _W("Undo stack size"), "", pTab, fInputWidth, 10);
			mpInpUndoStackSize->SetLayoutStyle(eEditorInputLayoutStyle_RowLabelOnLeft);
			mpInpUndoStackSize->UpdateLayout();
			const float fLowerBound = 5;
			mpInpUndoStackSize->SetLowerBound(true, fLowerBound);
			mpInpUndoStackSize->GetInputWidget()->SetToolTip(_W("Number of stored 'undo' states the editor keeps in memory. Min. value: ") + cString::ToStringW((int)fLowerBound));

			vPos.y += mpInpUndoStackSize->GetSize().y + fPadding;
		}

		// Autosave interval
		mpInpAutoSaveIntervalMinutes = CreateInputNumber(vPos, _W("Auto-save interval (minutes)"), "", pTab, fInputWidth, 1);
		mpInpAutoSaveIntervalMinutes->SetLayoutStyle(eEditorInputLayoutStyle_RowLabelOnLeft);
		mpInpAutoSaveIntervalMinutes->UpdateLayout();
		mpInpAutoSaveIntervalMinutes->SetLowerBound(true, 0);
		mpInpAutoSaveIntervalMinutes->GetInputWidget()->SetToolTip(_W("Frequency of auto-saves in minutes. '0' disables auto-saving."));
		
		vPos.y += mpInpAutoSaveIntervalMinutes->GetSize().y + fPadding;

		// Autosave max files
		mpInpMaxAutoSaves = CreateInputNumber(vPos, _W("Max auto-saves"), "", pTab, fInputWidth, 1);
		mpInpMaxAutoSaves->SetLayoutStyle(eEditorInputLayoutStyle_RowLabelOnLeft);
		mpInpMaxAutoSaves->UpdateLayout();
		mpInpMaxAutoSaves->SetLowerBound(true, 0);
		mpInpMaxAutoSaves->GetInputWidget()->SetToolTip(_W("Maximum automatically saved backup files per each individual separate project (.map/.ps/.ent)."));

		vPos.y += mpInpMaxAutoSaves->GetSize().y + fPadding;

		// Disabled mesh coverage
		if(editorType == eEditor_Level)
		{
			mpInpDisabledCoverage = CreateInputNumber(vPos, _W("Disabled mesh coverage"), "", pTab, fInputWidth, 0.1f);
			mpInpDisabledCoverage->SetLayoutStyle(eEditorInputLayoutStyle_RowLabelOnLeft);
			mpInpDisabledCoverage->UpdateLayout();
			mpInpDisabledCoverage->SetLowerBound(true, 0);
			mpInpDisabledCoverage->SetUpperBound(true, 1);
			mpInpDisabledCoverage->GetInputWidget()->SetToolTip(_W("Controls the transparency of inactive mesh entities in the editor. '0' invisible, '1' opaque."));

			vPos.y += mpInpDisabledCoverage->GetSize().y + fPadding;
		}

		fTabToPos = mpInpResolution->GetInputWidget(1)->GetLocalPosition().x + fPadding;
		
		//Apply to all 
		cVector2f vButtonSize = cVector2f(fInputWidth, pTab->GetDefaultFontSize().y * 2);
		vPos.x = fTabToPos;
		mpButtonApplyToAllEditors = mpSet->CreateWidgetButton(vPos, vButtonSize, _W("Apply to all editors"), pTab);
		mpButtonApplyToAllEditors->SetToolTip(_W("Copy applicable settings to all editors."));
		mpButtonApplyToAllEditors->AddCallback(eGuiMessage_ButtonPressed, this, kGuiCallback(PressApplyToAll));

		if (mpInpUIScale)					cEditorHelper::TabInputToPos(mpInpUIScale, fTabToPos);
		if (mpInpUndoStackSize)				cEditorHelper::TabInputToPos(mpInpUndoStackSize, fTabToPos);
		if (mpInpAutoSaveIntervalMinutes)	cEditorHelper::TabInputToPos(mpInpAutoSaveIntervalMinutes, fTabToPos);
		if (mpInpMaxAutoSaves)				cEditorHelper::TabInputToPos(mpInpMaxAutoSaves, fTabToPos);
		if (mpInpDisabledCoverage)			cEditorHelper::TabInputToPos(mpInpDisabledCoverage, fTabToPos);
	}

	/////////////////////////////////////////////////////////
	// Performance options
	if (editorType != eEditor_Material)
	{
		pTab = pFrame->AddTab(_W("Rendering"));
		vPos = cVector3f(fPadding, fPadding,0.1f);

		// Clip Planes
		tWStringList lstPlaneLabels;
		lstPlaneLabels.push_back(_W("Near "));
		lstPlaneLabels.push_back(_W(" Far "));
		mpInpCamPlanes = CreateInputVec2(vPos, _W("Camera Clip Planes:"), "", pTab, fInputWidth, lstPlaneLabels, eEditorInputLayoutStyle_RowLabelOnTop, 1);
		vPos.y += mpInpCamPlanes->GetSize().y + fPadding;

		if(editorType != eEditor_Particle)
		{
			// Render Invisible Meshes
			mpInpRenderInvisible = CreateInputBool(vPos, _W("Render Invisible"), "", pTab);
			mpInpRenderInvisible->GetInputWidget()->SetToolTip(_W("Toggles visibility of objects invisible during gameplay, e.g. block boxes, bodies, shapes."));
			vPos.y += mpInpRenderInvisible->GetSize().y + fPadding;

			// Render Lights
			mpInpLightsActive = CreateInputBool(vPos, _W("Render Lights"), "", pTab);
			mpInpLightsActive->GetInputWidget()->SetToolTip(_W("Toggles visibility of lights."));
			vPos.y += mpInpLightsActive->GetSize().y + fPadding;

			// Render Particle
			mpInpPSActive = CreateInputBool(vPos, _W("Render Particle"), "", pTab);
			mpInpPSActive->GetInputWidget()->SetToolTip(_W("Toggles visibility of particle systems."));
			vPos.y += mpInpPSActive->GetSize().y + fPadding;

			// Render World reflection
			mpInpWorldReflection = CreateInputBool(vPos, _W("Render World Reflection"), "", pTab);
			mpInpWorldReflection->GetInputWidget()->SetToolTip(_W("Toggles visibility of planar reflections."));
			vPos.y += mpInpWorldReflection->GetSize().y + fPadding;

			if (editorType == eEditor_Level)
			{
				//Skybox
				mpInpShowSkybox = CreateInputBool(vPos, _W("Render Skybox"), "", pTab);
				vPos.y += mpInpShowSkybox->GetSize().y + fPadding;

				//Fog
				mpInpShowFog = CreateInputBool(vPos, _W("Render Fog"), "", pTab);
				vPos.y += mpInpShowFog->GetSize().y + fPadding;

				//Tex Quality
				mpInpTextureQuality = CreateInputEnum(vPos, _W("Texture Quality"), "", tWStringList(), pTab, fInputWidth);
				mpInpTextureQuality->SetLayoutStyle(eEditorInputLayoutStyle_RowLabelOnLeft);
				mpInpTextureQuality->UpdateLayout();
				mpInpTextureQuality->AddValue(_W("High"));
				mpInpTextureQuality->AddValue(_W("Medium"));
				mpInpTextureQuality->AddValue(_W("Low"));

				vPos.y += mpInpTextureQuality->GetSize().y + fPadding;
			}
		}
	}

	/////////////////////////////////////////////////////////
	// Input options
	if (editorType != eEditor_Material)
	{
		pTab = pFrame->AddTab(_W("Input"));
		vPos = cVector3f(fPadding,fPadding,0.1f);

		fInputWidth = pTab->GetSize().x * (1.0f/3.0f);
		fInputWidth -= fPadding * 2;

		mpInpTumbleFactor = CreateInputNumber(vPos, _W("Tumble Sensitivity"), "", pTab, fInputWidth, 0.001f);
		mpInpTumbleFactor->GetInputWidget()->SetToolTip(_W("Tumble speed. Applies to: (ALT) + (LEFT MOUSE)"));
		const float fNumericButtonAdd = (mpInpTumbleFactor->GetSize().y + 1) * 2;
		vPos.x += fInputWidth + fPadding;

		mpInpTrackFactor = CreateInputNumber(vPos, _W("Track Sensitivity"), "", pTab, fInputWidth, 0.01f);
		mpInpTrackFactor->GetInputWidget()->SetToolTip(_W("Track speed. Applies when not locked-to-grid: (ALT) + (MIDDLE MOUSE)"));
		vPos.x += fInputWidth + fPadding;

		mpInpZoomFactor = CreateInputNumber(vPos, _W("Zoom Sensitivity"), "", pTab, fInputWidth, 0.001f);
		mpInpZoomFactor->GetInputWidget()->SetToolTip(_W("Zoom speed. Applies to: (ALT) + (RIGHT MOUSE)"));
		vPos.x = fPadding;
		vPos.y = mpInpZoomFactor->GetSize().y + mpInpZoomFactor->GetLabelWidget()->GetSize().y + fPadding;

		mpInpMouseWheelZoom = CreateInputNumber(vPos, _W("Scroll Zoom Sensitivity"), "", pTab, fInputWidth, 0.01f);
		mpInpMouseWheelZoom->GetInputWidget()->SetToolTip(_W("Zoom speed. Applies to: (SCROLL UP) / (SCROLL DOWN)"));
		vPos.x += fInputWidth + fPadding;

		if (editorType != eEditor_Particle)
		{
			mpInpRotateSnap = CreateInputNumber(vPos, _W("Rotate Snap Degrees"), "", pTab, fInputWidth, 1);
			mpInpRotateSnap->GetInputWidget()->SetToolTip(_W("Snaps to set degrees when rotating objects. Applies when snap-to-grid enabled."));
			mpInpRotateSnap->SetLowerBound(true, 0);
			mpInpRotateSnap->SetDecimals(3);
			vPos.x += fInputWidth + fPadding;

			mpInpScaleSnap = CreateInputNumber(vPos, _W("Scale Snap Units"), "", pTab, fInputWidth, 0.25f);
			mpInpScaleSnap->GetInputWidget()->SetToolTip(_W("Snaps to set unit when resizing objects. Applies when snap-to-grid enabled."));
			mpInpScaleSnap->SetLowerBound(true, 0);
			mpInpScaleSnap->SetDecimals(3);
			vPos.x += fInputWidth + fPadding;
		}
	}

	/////////////////////////////////////////////////////////
	// Personalization options
	pTab = pFrame->AddTab(_W("Personalization"));
	vPos = cVector3f(fPadding, fPadding, 0.1f);

	// Skin
	mpInpSkin = CreateInputFile(vPos, _W("Style (.skin)"), "", pTab, fInputWidth);
	mpInpSkin->SetBrowserType(eEditorResourceType_Skin);
	vPos.y += mpInpSkin->GetSize().y + fPadding * 2;

	if (editorType != eEditor_Material)
	{
		// BG color
		mpInpBackgroundColor = CreateInputColorFrame(vPos, _W("Background Color"), "", pTab);
		
		cVector3f vSkinCol = mpSkin->GetAttribute(eGuiSkinAttribute_GeneralBackgroundColor);
		cColor defBg = cColor(vSkinCol.x, vSkinCol.y, vSkinCol.z, 1.0f);
		mpInpBackgroundColor->GetInputWidget()->SetToolTip(_W("Default: ") + cString::To16Char(defBg.ToString(3)));
		vPos.y += mpInpBackgroundColor->GetSize().y + fPadding * 2;

		//Grid
		mpInpGridColor = CreateInputColorFrame(vPos, _W("Grid Color"), "", pTab);
		mpInpGridColor->GetInputWidget()->SetToolTip(_W("Grid lines color. Default: ") + cString::To16Char(cColor(0.6f, 0.3f).ToString(3)));
		vPos.y += mpInpGridColor->GetSize().y + fPadding * 0.5f;
		
		mpInpGridSize = CreateInputNumber(vPos, _W("Grid Size"), "", pTab, fInputWidth, 1);
		mpInpGridSize->SetLowerBound(true, 5.0f);
		mpInpGridSize->GetInputWidget()->SetToolTip(_W("Total grid size across. Default: 40.0"));
		vPos.y += mpInpGridSize->GetSize().y + fPadding * 0.5f;
		
		mpInpGridThickness = CreateInputNumber(vPos, _W("Grid Thickness"), "", pTab, fInputWidth, 1);
		mpInpGridThickness->SetLowerBound(true, 1.0f);
		mpInpGridThickness->SetUpperBound(true, 5.0f);
		mpInpGridThickness->GetInputWidget()->SetToolTip(_W("Individual grid line thickness. Default: 1.0"));

	}
}

//-----------------------------------------------------------------

void cEditorWindowOptions::PostInitLayout()
{
	OnUpdate(0);
}

//-----------------------------------------------------------------


void cEditorWindowOptions::OnUpdate(float afTimeStep)
{
	iEditorWorld* pWorld = mpEditor->GetEditorWorld();

	////////////////////////////////////
	//General
	const cVector2f vScreenSize = cVector2f(cString::ToFloat(mpEditor->GetSetting("ScreenWidth").c_str(),1024),
										cString::ToFloat(mpEditor->GetSetting("ScreenHeight").c_str(),768));
	if(mpInpResolution)					mpInpResolution->SetValue(vScreenSize, false);

	const float lUIscale = cString::ToFloat(mpEditor->GetSetting("UIScale").c_str(), 100.0f);
	if(mpInpUIScale)					mpInpUIScale->SetValue(lUIscale, false);
	
	if(mpInpDisabledCoverage)			mpInpDisabledCoverage->SetValue(iEngineEntityMesh::GetDisabledCoverage(), false);
	if(mpInpAutoSaveIntervalMinutes)	mpInpAutoSaveIntervalMinutes->SetValue((float)mpEditor->GetAutoSaveIntervalMinutes(), false);
	if(mpInpMaxAutoSaves)				mpInpMaxAutoSaves->SetValue((float)mpEditor->GetMaxAutoSaves(), false);
	if(mpInpUndoStackSize)				mpInpUndoStackSize->SetValue((float)mpEditor->GetActionHandler()->GetMaxUndoSize(), false);

	////////////////////////////////////
	//Rendering
	if (mpInpRenderInvisible)	mpInpRenderInvisible->SetValue(pWorld->GetShowInvisibleMeshes(), false);
	if (mpInpLightsActive)		mpInpLightsActive->SetValue(pWorld->GetTypeActive(eEditorEntityType_Light), false);
	if (mpInpPSActive)			mpInpPSActive->SetValue(pWorld->GetTypeActive(eEditorEntityType_ParticleSystem), false);
	if (mpInpWorldReflection)	mpInpWorldReflection->SetValue(mpEditor->GetWorldReflectionActive(), false);
	if (mpInpShowSkybox)		mpInpShowSkybox->SetValue(pWorld->GetShowSkybox(), false);
	if (mpInpShowFog)			mpInpShowFog->SetValue(pWorld->GetShowFog(), false);
	if (mpInpTextureQuality)	mpInpTextureQuality->SetValue(cString::ToInt(mpEditor->GetSetting("TexQuality").c_str(), 0), false);
	if (mpInpCamPlanes)			mpInpCamPlanes->SetValue(cEditorWindowViewport::GetCamPlanes(), false);

	////////////////////////////////////
	//Input
	if(mpInpTumbleFactor)	mpInpTumbleFactor->SetValue(cString::ToFloat(mpEditor->GetSetting("TumbleFactor").c_str(), 0.005f), false);
	if(mpInpTrackFactor)	mpInpTrackFactor->SetValue(cString::ToFloat(mpEditor->GetSetting("TrackFactor").c_str(), 0.01f), false);
	if(mpInpZoomFactor)		mpInpZoomFactor->SetValue(cString::ToFloat(mpEditor->GetSetting("ZoomFactor").c_str(), 0.001f), false);
	if(mpInpMouseWheelZoom)	mpInpMouseWheelZoom->SetValue(cString::ToFloat(mpEditor->GetSetting("MouseWheelZoom").c_str(), 0.1f), false);
	if(mpInpRotateSnap)		mpInpRotateSnap->SetValue(cMath::ToDeg(cEditorSelection::GetRotateSnap()), false);
	if(mpInpScaleSnap)		mpInpScaleSnap->SetValue(cEditorSelection::GetScaleSnap(), false);

	////////////////////////////////////
	//Skin
	tString sSkin = mpEditor->GetSetting("Skin");
	if(mpInpSkin) mpInpSkin->SetValue(cString::To16Char(sSkin), false);
	
	////////////////////////////////////
	//Background
	if (mpInpBackgroundColor)
	{
		cColor cBGCol = mpEditor->GetBGColor();
		mpInpBackgroundColor->SetValue(cBGCol, false);
	}

	if (mpInpGridColor) mpInpGridColor->SetValue(cString::ToColor(mpEditor->GetSetting("GridColor").c_str(), cColor(0.6f,0.3f)), false);
	if (mpInpGridSize) mpInpGridSize->SetValue(cString::ToFloat(mpEditor->GetSetting("GridSize").c_str(), 40.0f), false);
	if (mpInpGridThickness) mpInpGridThickness->SetValue(cString::ToFloat(mpEditor->GetSetting("GridThickness").c_str(), 1.0f), false);

	////////////////////////////////////
	//MISC//////////////////////////////
	////////////////////////////////////
	//Autosave info
	cEditorInputNumber* pWidgets[2] = { mpInpAutoSaveIntervalMinutes, mpInpMaxAutoSaves };

	float fSecs = mpEditor->GetSecondsUntilAutoSave();
	int lMins = (fSecs > 0) ? (int)(fSecs / 60.0f) : 0;

	for (cEditorInputNumber* pInpWidget : pWidgets)
	{
		if (!pInpWidget) continue;

		tWString sTooltip = pInpWidget->GetInputWidget()->GetToolTip();
		size_t lPos = sTooltip.find('|');
		if (lPos != tWString::npos)
			sTooltip = sTooltip.substr(0, lPos);

		if (lMins < 1)
		{
			pInpWidget->GetInputWidget()->SetToolTip(sTooltip);
			continue;
		}

		tWString sInfo = cString::To16Char(" | Next auto-save in: " + cString::ToString(lMins) + tString(" minutes."));
		tWString sNewTooltip = sTooltip + sInfo;
		pInpWidget->GetInputWidget()->SetToolTip(sNewTooltip);
	}
}

//-----------------------------------------------------------------

bool cEditorWindowOptions::WindowSpecificInputCallback(iEditorInput* apInput)
{
	iEditorWorld* pWorld = mpEditor->GetEditorWorld();
	if (apInput == mpInpResolution)
	{
		const cVector2f vScreenSize = mpInpResolution->GetValue();
		mpEditor->SetSettingValue("ScreenWidth", cString::ToString(vScreenSize.x));
		mpEditor->SetSettingValue("ScreenHeight", cString::ToString(vScreenSize.y));
	}

	if (apInput == mpInpUIScale)
	{
		const float fUIScale = mpInpUIScale->GetValue();
		mpEditor->SetSettingValue("UIScale", cString::ToString(fUIScale));
	}

	else if (apInput == mpInpDisabledCoverage)
	{
		iEngineEntityMesh::SetDisabledCoverage(mpInpDisabledCoverage->GetValue());
		pWorld->SetVisibilityUpdated();
		pWorld->UpdateVisibility();
	}

	else if (apInput == mpInpUndoStackSize)
		mpEditor->GetActionHandler()->SetMaxUndoSize((int)mpInpUndoStackSize->GetValue());

	else if (apInput == mpInpAutoSaveIntervalMinutes)
		mpEditor->SetAutoSaveIntervalMinutes((int)mpInpAutoSaveIntervalMinutes->GetValue());

	else if (apInput == mpInpMaxAutoSaves)
		mpEditor->SetMaxAutoSaves((int)mpInpMaxAutoSaves->GetValue());

	else if (apInput == mpInpRenderInvisible)
		pWorld->SetShowInvisibleMeshes(mpInpRenderInvisible->GetValue());

	else if(apInput==mpInpLightsActive)
		pWorld->SetTypeActive(eEditorEntityType_Light, mpInpLightsActive->GetValue());
	
	else if(apInput==mpInpPSActive)
		pWorld->SetTypeActive(eEditorEntityType_ParticleSystem, mpInpPSActive->GetValue());

	else if(apInput==mpInpWorldReflection)
		mpEditor->SetWorldReflectionActive(mpInpWorldReflection->GetValue());

	else if(apInput==mpInpCamPlanes)
		cEditorWindowViewport::SetCamPlanes(mpInpCamPlanes->GetValue());

	else if(apInput==mpInpShowFog)
		pWorld->SetShowFog(mpInpShowFog->GetValue());

	else if(apInput==mpInpShowSkybox)
		pWorld->SetShowSkybox(mpInpShowSkybox->GetValue());

	else if(apInput==mpInpTextureQuality)
		mpEditor->SetSettingValue("TexQuality", cString::ToString(mpInpTextureQuality->GetValue()));

	else if(apInput==mpInpTumbleFactor)
		mpEditor->SetSettingValue("TumbleFactor", cString::ToString(mpInpTumbleFactor->GetValue()));

	else if(apInput==mpInpTrackFactor)
		mpEditor->SetSettingValue("TrackFactor", cString::ToString(mpInpTrackFactor->GetValue()));

	else if(apInput==mpInpZoomFactor)
		mpEditor->SetSettingValue("ZoomFactor", cString::ToString(mpInpZoomFactor->GetValue()));

	else if(apInput==mpInpMouseWheelZoom)
		mpEditor->SetSettingValue("MouseWheelZoom", cString::ToString(mpInpMouseWheelZoom->GetValue()));

	else if(apInput==mpInpRotateSnap)
		cEditorSelection::SetRotateSnap(cMath::ToRad(mpInpRotateSnap->GetValue()));

	else if(apInput==mpInpScaleSnap)
		cEditorSelection::SetScaleSnap(mpInpScaleSnap->GetValue());
	
	else if(apInput==mpInpSkin)
	{
		tWString sSkin = mpInpSkin->GetValue();
		mpEditor->SetSettingValue("Skin", cString::To8Char(sSkin));
	}

	else if (apInput == mpInpBackgroundColor)
	{
		//pWorld->SetBGDefaultColor(mpInpBackgroundColor->GetValue());
		cColor cBGCol = mpInpBackgroundColor->GetValue();
		mpEditor->SetSettingValue("BGColor", cBGCol.ToFileString());
		pWorld->SetBGDefaultColor(cBGCol);
	}

	else if (apInput == mpInpGridColor) 
	{
		mpEditor->SetSettingValue("GridColor", mpInpGridColor->GetValue().ToFileString());
		mpEditor->UpdateViewportsGridProperties();
	}
	else if (apInput == mpInpGridSize) 
	{
		mpEditor->SetSettingValue("GridSize", cString::ToString(mpInpGridSize->GetValue()));
		mpEditor->UpdateViewportsGridProperties();
	}
	else if (apInput == mpInpGridThickness) 
	{
		mpEditor->SetSettingValue("GridThickness", cString::ToString(mpInpGridThickness->GetValue()));
		mpEditor->UpdateViewportsGridProperties();
	}

	tEditorViewportVec& vViewports = mpEditor->GetViewports();
	for(int i=0;i<(int)vViewports.size();++i)
	{
		cEditorWindowViewport* pViewport = vViewports[i];
		pViewport->GetVCamera()->FetchSettings();
	}

	mpEditor->SetLayoutNeedsUpdate(true);

	return true;		
}

bool cEditorWindowOptions::PressApplyToAll(iWidget* apWidget, const cGuiMessageData& aData)
{
	mpEditor->CopyCfgToAll();
	return true;
}
kGuiCallbackDeclaredFuncEnd(cEditorWindowOptions, PressApplyToAll);

//-----------------------------------------------------------------
