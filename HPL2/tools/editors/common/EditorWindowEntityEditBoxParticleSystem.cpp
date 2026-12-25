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

#include "EditorWindowEntityEditBoxParticleSystem.h"
#include "EntityWrapperParticleSystem.h"
#include "EditorEditModeSelect.h"

#include "EditorWorld.h"
#include "EditorInput.h"
#include "EditorHelper.h"

//----------------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////////
// CONSTRUCTORS
//////////////////////////////////////////////////////////////////////////////

//----------------------------------------------------------------------------

cEditorWindowEntityEditBoxParticleSystem::cEditorWindowEntityEditBoxParticleSystem(cEditorEditModeSelect* apEditMode, cEntityWrapperParticleSystem* apPS) : cEditorWindowEntityEditBox(apEditMode,apPS)
{
	mpEntity = apPS;
}

//----------------------------------------------------------------------------

cEditorWindowEntityEditBoxParticleSystem::~cEditorWindowEntityEditBoxParticleSystem()
{
}

//----------------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////////
// PUBLIC METHODS
//////////////////////////////////////////////////////////////////////////////

//----------------------------------------------------------------------------

void cEditorWindowEntityEditBoxParticleSystem::Create()
{
	const float fPadding = mpEditor->GetUserInterfacePadding();
	const float fTabLabelWidth = (mpTabs->GetSize().x - (fPadding * 2)) / 2;


	////////////////////////////////////////
	// Properties in Tab 'General'
	mpTabGeneral = mpTabs->AddTab(_W("General"));
	mpTabGeneral->GetTabLabel()->SetSize(cVector2f(fTabLabelWidth, mpTabGeneral->GetTabLabel()->GetSize().y));

	AddPropertyName(mpTabGeneral);
	AddPropertyActive(mpTabGeneral);
	mpInpActive->SetLabel(_W("Visible"));
	mpInpActive->GetInputWidget()->SetToolTip(_W("Only affects visibility in the editor."));
	AddPropertyPosition(mpTabGeneral);
	AddPropertyRotation(mpTabGeneral);
	AddPropertyScale(mpTabGeneral);

	cVector3f vPos = cVector3f(fPadding, fPadding, 0.1f);
	mpInpName->SetPosition(vPos);
	vPos.y += mpInpName->GetSize().y + fPadding;
	mpInpActive->SetPosition(vPos);
	vPos.y += mpInpActive->GetSize().y + fPadding;
	mpInpPosition->SetPosition(vPos);
	vPos.y += mpInpPosition->GetSize().y + fPadding;
	mpInpRotation->SetPosition(vPos);
	vPos.y += mpInpRotation->GetSize().y + fPadding;
	mpInpScale->SetPosition(vPos);

    ////////////////////////////////////////
	// Properties in Tab 'Specific'
	mpTabPS = mpTabs->AddTab(_W("Particle System"));
	mpTabPS->GetTabLabel()->SetSize(cVector2f(fTabLabelWidth, mpTabPS->GetTabLabel()->GetSize().y));
	AddPropertySetPS(mpTabPS);
}

//----------------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////////
// PROTECTED METHODS
//////////////////////////////////////////////////////////////////////////////

//----------------------------------------------------------------------------

void cEditorWindowEntityEditBoxParticleSystem::AddPropertySetPS(cWidgetTab* apParentTab)
{
	const float fPadding = mpEditor->GetUserInterfacePadding();
	const float fTextInputWidthReserve = (mpEditor->GetUserInterfacePadding() * 2) + mpSkin->GetAttribute(eGuiSkinAttribute_SliderButtonSize).x;
	const float fInputWidth = apParentTab->GetSize().x - fTextInputWidthReserve;
	cVector3f vPos = cVector3f(fPadding, fPadding,0.1f);

	mpLabelFile = mpSet->CreateWidgetLabel(vPos, 0, _W("Particle System file"), apParentTab);
	vPos.y += mpSkin->GetFont(eGuiSkinFont_Default)->mvSize.y;
	
	mpInputFile = mpSet->CreateWidgetTextBox(vPos, cVector2f(fInputWidth,25), _W(""), apParentTab);
	const float fTbSize = fInputWidth - ((mpInputFile->GetSize().y * 2) + ((fPadding * 0.5f) * 2));
	mpInputFile->SetSize(cVector2f(fTbSize, -1));
	mpInputFile->AddCallback(eGuiMessage_TextBoxEnter, this, kGuiCallback(InputCallback));
	vPos.x += fTbSize + fPadding * 0.5f;

	mpButtonPSBrowse = mpSet->CreateWidgetButton(vPos, mpInputFile->GetSize().y, _W("..."), apParentTab);
	mpButtonPSBrowse->AddCallback(eGuiMessage_ButtonPressed, this, kGuiCallback(BrowseButton_OnPressed));
	vPos.x += mpInputFile->GetSize().y + fPadding * 0.5f;

	mpButtonPSNew = mpSet->CreateWidgetButton(vPos, mpInputFile->GetSize().y, _W("+"), apParentTab);
	mpButtonPSNew->AddCallback(eGuiMessage_ButtonPressed, this, kGuiCallback(NewButton_OnPressed));
	vPos.x = fPadding;
	vPos.y += mpInputFile->GetSize().y + fPadding;

	mpInpColor = CreateInputColorFrame(vPos, _W("Color"), "", apParentTab);
	vPos.y += mpInpColor->GetSize().y + fPadding * 2;

	mpInpFadeAtDistance = CreateInputBool(vPos, _W("Fade at Distance"), "", apParentTab);
	vPos.y += mpInpFadeAtDistance->GetSize().y+fPadding*0.5f;
	
	mpInpMinFadeDistanceEnd = CreateInputNumber(vPos, _W("Min. End"), "", apParentTab, fInputWidth, 1);
	mpInpMinFadeDistanceEnd->GetInputWidget()->SetToolTip(_W("Below this distance, the particle system is no longer visible."));
	vPos.y += mpInpMinFadeDistanceEnd->GetSize().y;
	
	mpInpMinFadeDistanceStart = CreateInputNumber(vPos, _W("Min. Start"), "", apParentTab, fInputWidth, 1);
	mpInpMinFadeDistanceStart->GetInputWidget()->SetToolTip(_W("Below this distance, the particle system is fading."));
	vPos.y += mpInpMinFadeDistanceStart->GetSize().y + fPadding;

	mpInpMaxFadeDistanceStart = CreateInputNumber(vPos, _W("Max. Start"), "", apParentTab, fInputWidth, 1);
	mpInpMaxFadeDistanceStart->GetInputWidget()->SetToolTip(_W("Above this distance, the particle system is fading."));
	vPos.y += mpInpMaxFadeDistanceStart->GetSize().y;

	mpInpMaxFadeDistanceEnd = CreateInputNumber(vPos, _W("Max. End"), "", apParentTab, fInputWidth, 1);
	mpInpMaxFadeDistanceEnd->GetInputWidget()->SetToolTip(_W("Above this distance, the particle system is no longer visible."));

	vPos.y += mpInpMaxFadeDistanceStart->GetSize().y + fPadding;

	mpInpDisableAffectedByLights = CreateInputBool(vPos, _W("Disable Affected by Lights"), "", apParentTab);
	mpInpDisableAffectedByLights->GetInputWidget(0)->SetToolTip(_W("If enabled by the renderer and the material, this toggle overrides it."));
}


//----------------------------------------------------------------------------

void cEditorWindowEntityEditBoxParticleSystem::OnUpdate(float afTimeStep)
{
	cEditorWindowEntityEditBox::OnUpdate(afTimeStep);

	tWString sDisplayText = cString::To16Char(mpEntity->GetFile());
	sDisplayText = cString::GetPathLevelsW(sDisplayText, 1);
	sDisplayText = cString::RemoveSlashAtEndW(sDisplayText);

	if(mpInputFile) mpInputFile->SetText(sDisplayText);
	if (mpInpColor) mpInpColor->SetValue(mpEntity->GetColor(), false);
	
	bool bFade = false;
	if (mpInpFadeAtDistance)
	{
		bFade = mpEntity->GetFadeAtDistance();
		mpInpFadeAtDistance->SetValue(bFade, false);
	}
	
	if (mpInpMinFadeDistanceStart)
	{
		mpInpMinFadeDistanceStart->SetValue(mpEntity->GetMinFadeDistanceStart(), false);
		mpInpMinFadeDistanceStart->SetEnabled(bFade);
	}
	if (mpInpMinFadeDistanceEnd) 
	{
		mpInpMinFadeDistanceEnd->SetValue(mpEntity->GetMinFadeDistanceEnd(), false);
		mpInpMinFadeDistanceEnd->SetEnabled(bFade);
	}
	if (mpInpMaxFadeDistanceStart)
	{
		mpInpMaxFadeDistanceStart->SetValue(mpEntity->GetMaxFadeDistanceStart(), false);
		mpInpMaxFadeDistanceStart->SetEnabled(bFade);
	}
	if (mpInpMaxFadeDistanceEnd)
	{
		mpInpMaxFadeDistanceEnd->SetValue(mpEntity->GetMaxFadeDistanceEnd(), false);
		mpInpMaxFadeDistanceEnd->SetEnabled(bFade);
	} 
	if (mpInpDisableAffectedByLights)
	{
		mpInpDisableAffectedByLights->SetValue(!mpEntity->GetAffectedByLights(), false);
	}
}

//----------------------------------------------------------------------------

bool cEditorWindowEntityEditBoxParticleSystem::InputCallback(iWidget* apWidget, const cGuiMessageData& aData)
{
	iEditorAction* pAction = NULL;
	int lID = mpEntity->GetID();
	iEditorWorld* pEditorWorld = mpEditor->GetEditorWorld();
	
	if(apWidget==mpInputFile)
	{
		tString sPSFile = cString::To8Char(mpInputFile->GetText());

		cParticleSystem* pPS = pEditorWorld->GetWorld()->CreateParticleSystem("Temp", sPSFile,1);

		if(sPSFile!="" && pPS==NULL)
		{
			mpInputFile->SetText(_W(""));
		}
		else
		{
			pAction = mpEntity->CreateSetPropertyActionString(eParticleSystemStr_File, sPSFile);
			//pAction = hplNew( cEditorActionParticleSystemSetStringProperty,(lID, pEditorWorld, eParticleSystemStringProperty_File, sPSFile));
			if(pPS) pEditorWorld->GetWorld()->DestroyParticleSystem(pPS);
		}
	}
	
	mpEditor->AddAction(pAction);

	return true;
}
kGuiCallbackDeclaredFuncEnd(cEditorWindowEntityEditBoxParticleSystem, InputCallback);

//----------------------------------------------------------------------------

bool cEditorWindowEntityEditBoxParticleSystem::WindowSpecificInputCallback(iEditorInput* apInput)
{
	if(cEditorWindowEntityEditBox::WindowSpecificInputCallback(apInput)==true)
		return true;

	iEditorAction* pAction = NULL;
	int lID = mpEntity->GetID();
	iEditorWorld* pWorld = mpEditor->GetEditorWorld();

	if(apInput==mpInpFadeAtDistance)
	{
		pAction = mpEntity->CreateSetPropertyActionBool(eParticleSystemBool_FadeAtDistance, mpInpFadeAtDistance->GetValue());
	}
	else if(apInput==mpInpMinFadeDistanceEnd)
	{
		pAction = mpEntity->CreateSetPropertyActionFloat(eParticleSystemFloat_MinFadeDistanceEnd, mpInpMinFadeDistanceEnd->GetValue());
	}
	else if(apInput==mpInpMinFadeDistanceStart)
	{
		pAction = mpEntity->CreateSetPropertyActionFloat(eParticleSystemFloat_MinFadeDistanceStart, mpInpMinFadeDistanceStart->GetValue());
	}
	else if(apInput==mpInpMaxFadeDistanceStart)
	{
		pAction = mpEntity->CreateSetPropertyActionFloat(eParticleSystemFloat_MaxFadeDistanceStart, mpInpMaxFadeDistanceStart->GetValue());
	}
	else if(apInput==mpInpMaxFadeDistanceEnd)
	{
		pAction = mpEntity->CreateSetPropertyActionFloat(eParticleSystemFloat_MaxFadeDistanceEnd, mpInpMaxFadeDistanceEnd->GetValue());
	}
	else if(apInput==mpInpColor)
	{
		pAction = mpEntity->CreateSetPropertyActionColor(eParticleSystemCol_Color, mpInpColor->GetValue());
	}
	else if (apInput == mpInpDisableAffectedByLights)
	{
		pAction = mpEntity->CreateSetPropertyActionBool(eParticleSystemBool_AffectedByLights, !mpInpDisableAffectedByLights->GetValue());
	}

	mpEditor->AddAction(pAction);

	return true;
}

//----------------------------------------------------------------------------

bool cEditorWindowEntityEditBoxParticleSystem::BrowseButton_OnPressed(iWidget* apWidget, const cGuiMessageData& aData)
{
	if(apWidget == mpButtonPSBrowse)
	{
		tWString sLookUp = msLastPath;

		if(sLookUp.empty())
			sLookUp = mpEditor->GetMainLookUpDir(eDir_Particles);

		mpEditor->ShowLoadFilePicker(mvLoadedFiles, sLookUp,this,kGuiCallback(FilePSCallback), _W("Particle Systems"), tWStringList(1,_W("*.ps")));
	}
	return true;
}
kGuiCallbackDeclaredFuncEnd(cEditorWindowEntityEditBoxParticleSystem, BrowseButton_OnPressed);

bool cEditorWindowEntityEditBoxParticleSystem::NewButton_OnPressed(iWidget* apWidget, const cGuiMessageData& aData)
{
	if (apWidget == mpButtonPSNew)
		cEditorHelper::OpenEditor(eEditor_Particle, cString::To16Char(mpEntity->GetFile()));

	return true;
}
kGuiCallbackDeclaredFuncEnd(cEditorWindowEntityEditBoxParticleSystem, NewButton_OnPressed);

//----------------------------------------------------------------------------

bool cEditorWindowEntityEditBoxParticleSystem::FilePSCallback(iWidget* apWidget, const cGuiMessageData& aData)
{
	if(aData.mlVal==1)
	{
		msLastPath = cString::GetFilePathW(mvLoadedFiles.front());
		tWString sFilename = cString::GetFileNameW(mvLoadedFiles.front());

		mpInputFile->SetText(sFilename);
		InputCallback(mpInputFile, cGuiMessageData());
	}

	return true;
}
kGuiCallbackDeclaredFuncEnd(cEditorWindowEntityEditBoxParticleSystem, FilePSCallback);


//----------------------------------------------------------------------------

//----------------------------------------------------------------------------
