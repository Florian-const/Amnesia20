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

#include "EditorWindowEntityEditBoxSound.h"
#include "EntityWrapperSound.h"

#include "EditorEditModeSelect.h"
#include "EditorHelper.h"

//----------------------------------------------------------------------------

tWString cEditorWindowEntityEditBoxSound::msLastPath = _W("");

//----------------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////////
// CONSTRUCTORS
//////////////////////////////////////////////////////////////////////////////

//----------------------------------------------------------------------------

cEditorWindowEntityEditBoxSound::cEditorWindowEntityEditBoxSound(cEditorEditModeSelect* apEditMode, cEntityWrapperSound* apSound) : cEditorWindowEntityEditBox(apEditMode,apSound)
{
	mpEntity = apSound;
	if(msLastPath==_W(""))
		msLastPath = mpEditor->GetMainLookUpDir(eDir_Sounds);
}

//----------------------------------------------------------------------------

cEditorWindowEntityEditBoxSound::~cEditorWindowEntityEditBoxSound()
{
	msLastPath = cString::GetFilePathW(mpInpSoundEntity->GetFullPath());
}

//----------------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////////
// PUBLIC METHODS
//////////////////////////////////////////////////////////////////////////////

//----------------------------------------------------------------------------

void cEditorWindowEntityEditBoxSound::Create()
{
	const float fPadding = mpEditor->GetUserInterfacePadding();
	const float fTabLabelWidth = (mpTabs->GetSize().x - (fPadding * 2)) / 2;

	////////////////////////////////////////
	// Properties in Tab 'General'
	mpTabGeneral = mpTabs->AddTab(_W("General"));
	mpTabGeneral->GetTabLabel()->SetSize(cVector2f(fTabLabelWidth, mpTabGeneral->GetTabLabel()->GetSize().y));

	AddPropertyName(mpTabGeneral);
	AddPropertyActive(mpTabGeneral);
	AddPropertyPosition(mpTabGeneral);

	cVector3f vPos = cVector3f(fPadding, fPadding, 0.1f);
	mpInpName->SetPosition(vPos);
	vPos.y += mpInpName->GetSize().y + fPadding;
	mpInpActive->SetPosition(vPos);
	vPos.y += mpInpActive->GetSize().y + fPadding;
	mpInpPosition->SetPosition(vPos);
	vPos.y += mpInpPosition->GetSize().y + fPadding;

    ////////////////////////////////////////
	// Properties in Tab 'Specific'
	mpTabSound = mpTabs->AddTab(_W("Sound"));
	mpTabSound->GetTabLabel()->SetSize(cVector2f(fTabLabelWidth, mpTabSound->GetTabLabel()->GetSize().y));
	AddPropertySetSound(mpTabSound);
}

//----------------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////////
// PROTECTED METHODS
//////////////////////////////////////////////////////////////////////////////

//----------------------------------------------------------------------------

void cEditorWindowEntityEditBoxSound::AddPropertySetSound(cWidgetTab* apParentTab)
{
	const float fPadding = mpEditor->GetUserInterfacePadding();
	const float fTextInputWidthReserve = (mpEditor->GetUserInterfacePadding() * 2) + mpSkin->GetAttribute(eGuiSkinAttribute_SliderButtonSize).x;
	const float fInputWidth = apParentTab->GetSize().x - fTextInputWidthReserve;
	cVector3f vPos = cVector3f(fPadding, fPadding,0.1f);

	mpInpSoundEntity = CreateInputFile(vPos, _W("Sound Entity file"), "", apParentTab, fInputWidth);
	mpInpSoundEntity->SetBrowserType(eEditorResourceType_Sound);
	mpInpSoundEntity->SetInitialPath(msLastPath);
	vPos.y += mpInpSoundEntity->GetSize().y+ fPadding;

	mpInpUseDefault = CreateInputBool(vPos, _W("Use Default"), "", apParentTab);
	vPos.y += mpInpUseDefault->GetSize().y+ fPadding;

	tWStringVec vMinMax = { _W("Min."), _W("Max.") };
	tFloatVec fMinMax = {
		apParentTab->GetDefaultFontType()->GetLength(apParentTab->GetDefaultFontSize(), vMinMax[0].c_str()),
		apParentTab->GetDefaultFontType()->GetLength(apParentTab->GetDefaultFontSize(), vMinMax[1].c_str())
	};
	tWStringList lstMinMax = { vMinMax[0], vMinMax[1] };
	const float fVec2Width = fInputWidth - (fMinMax[0] + fMinMax[1]);

	mpInpDistance = CreateInputVec2(vPos, _W("Distance"), "", apParentTab, fVec2Width, lstMinMax, eEditorInputLayoutStyle_RowLabelOnTop, 0.5f);
	mpInpDistance->SetLowerBound(true, 0);
	mpInpDistance->GetInputWidget(0)->SetToolTip(_W("Inside this distance, sound is heard at full volume."));
	mpInpDistance->GetInputWidget(1)->SetToolTip(_W("Above this distance, sounds is no longer audible."));
	vPos.y += mpInpDistance->GetSize().y+fPadding;

	mpInpVolume = CreateInputNumber(vPos, _W("Volume"), "", apParentTab, fInputWidth, 0.1f);
}


//----------------------------------------------------------------------------

void cEditorWindowEntityEditBoxSound::OnUpdate(float afTimeStep)
{
	cEditorWindowEntityEditBox::OnUpdate(afTimeStep);

	mpInpSoundEntity->SetValue(cString::To16Char(mpEntity->GetSoundEntityFile()),false);

	const bool bDefault = mpEntity->GetUseDefault();
	mpInpUseDefault->SetValue(bDefault,false);
	
	mpInpDistance->SetValue(cVector2f(mpEntity->GetMinDistance(), mpEntity->GetMaxDistance()), false);
	mpInpDistance->SetEnabled(!bDefault);
	
	mpInpVolume->SetValue(mpEntity->GetVolume(), false);
	mpInpVolume->SetEnabled(!bDefault);
}

//----------------------------------------------------------------------------

bool cEditorWindowEntityEditBoxSound::WindowSpecificInputCallback(iEditorInput* apInput)
{
	if(cEditorWindowEntityEditBox::WindowSpecificInputCallback(apInput))
		return true;

	iEditorAction* pAction = NULL;
	iEditorWorld* pWorld = mpEditor->GetEditorWorld();
	int lID = mpEntity->GetID();

	if(apInput==mpInpSoundEntity)
	{
		tString sSoundEntFile = cString::To8Char(mpInpSoundEntity->GetValue());

		if(cEditorHelper::LoadResourceFile(eEditorResourceType_Sound, sSoundEntFile)==false)
		{
			sSoundEntFile = "";
		}

		pAction = mpEntity->CreateSetPropertyActionString( eSoundStr_Filename, sSoundEntFile);
	}
	else if(apInput==mpInpUseDefault)
	{
		pAction = mpEntity->CreateSetPropertyActionBool(eSoundBool_UseDefault, mpInpUseDefault->GetValue());
	}
	else if(apInput==mpInpDistance)
	{
		int lTBIdx = mpInpDistance->GetModifiedTextBoxId();
		float fValue = mpInpDistance->GetValue().v[lTBIdx];
		int vProps[] = {
			eSoundFloat_MinDist,
			eSoundFloat_MaxDist
		};

		pAction = mpEntity->CreateSetPropertyActionFloat(vProps[lTBIdx], fValue);
	}
	else if(apInput==mpInpVolume)
	{
		pAction = mpEntity->CreateSetPropertyActionFloat(eSoundFloat_Volume, mpInpVolume->GetValue());
	}

	mpEditor->AddAction(pAction);

	return true;
}

//----------------------------------------------------------------------------
