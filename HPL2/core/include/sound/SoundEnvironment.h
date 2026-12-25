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

#ifndef HPL_SOUNDENVIRONMENT_H
#define HPL_SOUNDENVIRONMENT_H

#include "system/String.h"
#include "SoundTypes.h"

namespace hpl
{
	class cSoundManager;

	struct iSoundEffectParams
	{
		virtual ~iSoundEffectParams() {}
		virtual eSoundEffectType GetType() const = 0;
	};

	struct cSoundEffect_ReverbParams : iSoundEffectParams
	{
		eSoundEffectType GetType() const override { return eSoundEffectType_Reverb; }

		float mfDensity = 1.0f;
		float mfDiffusion = 1.0f;

		float mfGain = 0.32f;
		float mfGainHF = 0.89f;
		float mfGainLF = 0.0f;

		float mfDecayTime = 1.49f;
		float mfDecayHFRatio = 0.83f;
		float mfDecayLFRatio = 1.0f;

		float mfReflectionsGain = 0.05f;
		float mfReflectionsDelay = 0.007f;

		float mfLateReverbGain = 1.25f;
		float mfLateReverbDelay = 0.011f;

		float mfEchoTime = 0.25f;
		float mfEchoDepth = 0.0f;
		float mfModulationTime = 0.25f;
		float mfModulationDepth = 0.0f;

		float mfAirAbsorptionGainHF = 0.994f;

		float mfHFReference = 5000.0f;
		float mfLFReference = 250.0f;

		float mfRoomRolloffFactor = 0.0f;

		bool mbDecayHFLimit = false;
	};

	//---------------------------------------

	class iSoundEnvironment
	{
	public:
		iSoundEnvironment ( ){}		
		virtual ~iSoundEnvironment () {}

		virtual bool CreateFromFile(const tString &asFile){ return false;}

		tString& GetName() { return mstrName; }
		tString& GetFileName() { return msFileName; }
		void SetFileName(const tString & asFileName){ msFileName = asFileName; }

	protected:
		tString mstrName;
		tString msFileName;
	};
	
}


#endif	// HPL_SOUNDENVIRONMENT_H

