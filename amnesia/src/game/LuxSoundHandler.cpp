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

#include "LuxSoundHandler.h"

 //-----------------------------------------------------------------------

 //////////////////////////////////////////////////////////////////////////
 // CONSTRUCTORS
 //////////////////////////////////////////////////////////////////////////

 //-----------------------------------------------------------------------

cLuxSoundHandler::cLuxSoundHandler() : iLuxUpdateable("LuxSoundHandler")
{
	mpUISoundEntry = NULL;
	mlUISoundEntryID = -1;
}

//-----------------------------------------------------------------------

cLuxSoundHandler::~cLuxSoundHandler()
{

}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// PUBLIC METHODS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

void cLuxSoundHandler::LoadMainConfig()
{
	//////////////
	// UI / menu sounds																									    
	mvSoundsUI[eLuxUISound_MenuPositive]			= gpBase->mpMenuCfg->GetString("Main",		"MenuMouseClickPositiveSound",  "");
	mvSoundsUI[eLuxUISound_MenuNegative]			= gpBase->mpMenuCfg->GetString("Main",		"MenuMouseClickNegativeSound",  "");
	mvSoundsUI[eLuxUISound_TopMenuHover]			= gpBase->mpMenuCfg->GetString("Main",		"TopMenuLabelMouseEnterSound",  "");
	mvSoundsUI[eLuxUISound_TopMenuClick]			= gpBase->mpMenuCfg->GetString("Main",		"TopMenuLabelMouseClickSound",  "");
	mvSoundsUI[eLuxUISound_VolumeSliderChange]		= gpBase->mpMenuCfg->GetString("Options",	"VolumeSliderChangeValueSound", "");
}

//-----------------------------------------------------------------------

void cLuxSoundHandler::PlayUI(eLuxUISound aSound, float afVolMul, bool abInterrupt)
{
	if (aSound < 0 || aSound >= eLuxUISound_LastEnum) 
		return;

	cSoundHandler* pSoundHandler = gpBase->mpEngine->GetSound()->GetSoundHandler();

	//////////////////
	// Check if one already playing
	if (pSoundHandler->IsValid(mpUISoundEntry, mlUISoundEntryID))
	{
		if (!abInterrupt) 
			return;
		
		mpUISoundEntry->FadeOut(20.0f);
	}

	mpUISoundEntry = NULL;
	mlUISoundEntryID = -1;

	//////////////////
	// Play UI sound
	const tString& sSound = mvSoundsUI[aSound];

	if (sSound == "") 
		return;

	mpUISoundEntry = pSoundHandler->PlayGui(sSound, true, false, afVolMul);

	if (mpUISoundEntry)
		mlUISoundEntryID = mpUISoundEntry->GetId();
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// PRIVATE METHODS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

//-----------------------------------------------------------------------