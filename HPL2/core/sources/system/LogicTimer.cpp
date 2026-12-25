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

#include "system/LogicTimer.h"

#include "system/LowLevelSystem.h"
#include "system/Platform.h"

#include "engine/Engine.h"

namespace hpl {

	//////////////////////////////////////////////////////////////////////////
	// CONSTRUCTORS
	//////////////////////////////////////////////////////////////////////////

	//-----------------------------------------------------------------------

	cLogicTimer::cLogicTimer(float afMaxStep)
	{
		mfSpeedMul		= 1.0f;
		mfStepSize		= 0.0f;

		mfMaxTimeStep = afMaxStep;

		Reset();
	}

	//-----------------------------------------------------------------------

	cLogicTimer::~cLogicTimer()
	{
	}

	//-----------------------------------------------------------------------

	//////////////////////////////////////////////////////////////////////////
	// PUBLIC METHODS
	//////////////////////////////////////////////////////////////////////////

	//-----------------------------------------------------------------------
	void cLogicTimer::Reset()
	{
		mlLocalTime		= (double)cPlatform::GetApplicationTimeDouble();
		mfStepSize		= 0.0f;
	}

	//-----------------------------------------------------------------------

	bool cLogicTimer::WantUpdate()
	{
		const double dAppTime = cPlatform::GetApplicationTimeDouble();
		const double dElapsed = dAppTime - mlLocalTime;

		float fStep = static_cast<float>(dElapsed);

		if (fStep > mfMaxTimeStep)
			fStep = mfMaxTimeStep;

		mfStepSize = fStep * mfSpeedMul;
		mlLocalTime = dAppTime;

		return true;
	}

	//-----------------------------------------------------------------------
	
	//////////////////////////////////////////////////////////////////////////
	// PRIVATE METHODS
	//////////////////////////////////////////////////////////////////////////

	//-----------------------------------------------------------------------

}
