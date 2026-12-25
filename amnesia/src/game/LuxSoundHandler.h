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

#ifndef LUX_SOUNDHANDLER_H
#define LUX_SOUNDHANDLER_H

//----------------------------------------------

#include "LuxBase.h"

//----------------------------------------------

enum eLuxUISound
{
	eLuxUISound_MenuPositive,
	eLuxUISound_MenuNegative,
	eLuxUISound_TopMenuHover,
	eLuxUISound_TopMenuClick,
	eLuxUISound_VolumeSliderChange,

	eLuxUISound_LastEnum
};

//----------------------------------------------

class cLuxSoundHandler : public iLuxUpdateable
{
public:
	cLuxSoundHandler();
	~cLuxSoundHandler();

	void LoadMainConfig() override;

	////////////////////////
	// UI sounds are one at a time
	void PlayUI(eLuxUISound aSound, float afVolMul = 1.0f, bool abInterrupt=true);

private:

	//////////////////////
	// UI / Menu
	tString mvSoundsUI[eLuxUISound_LastEnum];
	cSoundEntry* mpUISoundEntry;
	int mlUISoundEntryID;
};

#endif // LUX_SOUNDHANDLER_H