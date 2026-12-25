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

#ifndef LUX_PLAYTIME_TRACKER_H
#define LUX_PLAYTIME_TRACKER_H

 //----------------------------------------------

#include "LuxBase.h"

//-------------------------------------

struct cLuxInputStateChangeData;

//-------------------------------------

class cLuxPlayTimeTracker : public iLuxUpdateable
{
public:
	cLuxPlayTimeTracker();
	~cLuxPlayTimeTracker();

	virtual void OnGameStart();
	virtual void OnInputStateChange(cLuxInputStateChangeData* apData);

	float GetPlayTime() const;
	tWString GetFormattedPlayTime(int alPlayTimeSeconds);

	void LoadFromSaveData(cLuxPlayTime_SaveData& apData);

private:
	virtual void Reset();

	bool IsPlaytimeState(eLuxInputState aState) const;
	float GetCurrentTime() const;

	float mfPlayTime;
	float mfPlaySessionStart;
	bool mbCounting;
};

//----------------------------------------------


#endif // LUX_PLAYTIME_TRACKER_H
