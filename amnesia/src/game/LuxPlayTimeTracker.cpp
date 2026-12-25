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

#include "LuxPlayTimeTracker.h"
#include "LuxInputHandler.h"

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// CONSTRUCTORS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

cLuxPlayTimeTracker::cLuxPlayTimeTracker() : iLuxUpdateable("LuxPlayTimeTracker")
{
	Reset();
}

//-----------------------------------------------------------------------

cLuxPlayTimeTracker::~cLuxPlayTimeTracker()
{
	
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// PUBLIC METHODS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

void cLuxPlayTimeTracker::OnGameStart()
{
	if (IsPlaytimeState(gpBase->mpInputHandler->GetState()))
	{
		mfPlaySessionStart = GetCurrentTime();
		mbCounting = true;
	}
}

//-----------------------------------------------------------------------

void cLuxPlayTimeTracker::OnInputStateChange(cLuxInputStateChangeData* apData)
{
	if (apData == NULL) return;

	const bool bWasCounting = IsPlaytimeState(apData->mOldState);
	const bool bIsCounting  = IsPlaytimeState(apData->mNewState);

	if (bWasCounting == bIsCounting)
		return;

	if (bIsCounting)
	{
		mfPlaySessionStart = GetCurrentTime();
		mbCounting = true;
	}
	else
	{
		mfPlayTime += GetCurrentTime() - mfPlaySessionStart;
		mbCounting = false;
	}
}

//-----------------------------------------------------------------------

float cLuxPlayTimeTracker::GetPlayTime() const
{
	if (mbCounting)
	{
		return mfPlayTime + (GetCurrentTime() - mfPlaySessionStart);
	}

	return mfPlayTime;
}

//-----------------------------------------------------------------------

tWString cLuxPlayTimeTracker::GetFormattedPlayTime(int alPlayTimeSeconds)
{
	int lHours		= alPlayTimeSeconds / 3600;
	int lMinutes	= (alPlayTimeSeconds % 3600) / 60;
	int lSeconds	= alPlayTimeSeconds % 60;

	tWString sTitle		= kTranslate("Save", "PlayTime");
	tWString sHours		= cString::ToStringW(lHours);
	tWString sMinutes	= cString::ToStringW(lMinutes);
	tWString sSeconds	= cString::ToStringW(lSeconds);

	if (sMinutes.size() == 1) sMinutes = _W("0") + sMinutes;
	if (sSeconds.size() == 1) sSeconds = _W("0") + sSeconds;

	return sTitle + _W(" ") + sHours + _W(":") + sMinutes + _W(":") + sSeconds;
}

//-----------------------------------------------------------------------

void cLuxPlayTimeTracker::LoadFromSaveData(cLuxPlayTime_SaveData& apData)
{
	mfPlayTime = apData.mfPlayTime;
	mfPlaySessionStart = 0.0;
	mbCounting = false;

	if (IsPlaytimeState(gpBase->mpInputHandler->GetState()))
	{
		mfPlaySessionStart = GetCurrentTime();
		mbCounting = true;
	}
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// PRIVATE METHODS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

void cLuxPlayTimeTracker::Reset()
{
	mfPlayTime = 0.0;
	mfPlaySessionStart = 0.0;
	mbCounting = false;
}

//-----------------------------------------------------------------------

bool cLuxPlayTimeTracker::IsPlaytimeState(eLuxInputState aState) const
{
	switch (aState)
	{
		case eLuxInputState_Game:
		case eLuxInputState_Inventory:
		case eLuxInputState_Journal:
			return true;
	}

	return false;
}

//-----------------------------------------------------------------------

float cLuxPlayTimeTracker::GetCurrentTime() const
{
	return cPlatform::GetApplicationTime() * 0.001f;
}

//-----------------------------------------------------------------------