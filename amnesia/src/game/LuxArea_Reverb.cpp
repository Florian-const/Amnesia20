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

#include "LuxArea_Reverb.h"

#include "LuxMap.h"
#include "LuxPlayer.h"
#include "LuxPlayerState.h"
#include "LuxEffectHandler.h"
#include "LuxHelpFuncs.h"
#include "LuxMessageHandler.h"
#include "LuxMapHandler.h"
#include "LuxBase.h"

#include "LuxTypes.h"

//-----------------------------------------------------------------------

static eLuxReverbSize FromStringToReverbSize(tString aSize)
{
	if (aSize == "Small")	return eLuxReverbSize_Small;
	if (aSize == "Medium")	return eLuxReverbSize_Medium;
	if (aSize == "Large")	return eLuxReverbSize_Large;
							return eLuxReverbSize_None;
}

static int FromReverbSizeToPrio(eLuxReverbSize aSize)
{
	switch (aSize)
	{
	case eLuxReverbSize_Small:	return 3;
	case eLuxReverbSize_Medium: return 2;
	case eLuxReverbSize_Large:	return 1;
	}
	return 0;
}


//////////////////////////////////////////////////////////////////////////
// LOADER
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

cLuxAreaLoader_Reverb::cLuxAreaLoader_Reverb(const tString& asName) : iLuxAreaLoader(asName)
{

}

cLuxAreaLoader_Reverb::~cLuxAreaLoader_Reverb()
{

}

//-----------------------------------------------------------------------

iLuxArea* cLuxAreaLoader_Reverb::CreateArea(const tString& asName, int alID, cLuxMap* apMap)
{
	cLuxArea_Reverb* pArea = hplNew(cLuxArea_Reverb, (asName, alID, apMap));
	return pArea;
}

//-----------------------------------------------------------------------

void cLuxAreaLoader_Reverb::LoadVariables(iLuxArea* apArea, cWorld* apWorld)
{
	cLuxArea_Reverb* pReverbArea = static_cast<cLuxArea_Reverb*>(apArea);

	eLuxReverbSize eRevSize			= FromStringToReverbSize(GetVarString("ReverbSize", ""));
	pReverbArea->mReverbSize		= eRevSize;
	pReverbArea->mlReverbPriority	= FromReverbSizeToPrio(eRevSize);
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// CONSTRUCTORS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

cLuxArea_Reverb::cLuxArea_Reverb(const tString& asName, int alID, cLuxMap* apMap) : iLuxArea(asName, alID, apMap, eLuxAreaType_Reverb)
{
	mReverbSize = eLuxReverbSize_None;
	mlReverbPriority = -1;
}

//-----------------------------------------------------------------------

cLuxArea_Reverb::~cLuxArea_Reverb(){}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// PUBLIC METHODS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

//-----------------------------------------------------------------------

void cLuxArea_Reverb::SetupAfterLoad(cWorld* apWorld){}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// PRIVATE METHODS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// SAVE DATA STUFF
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

kBeginSerialize(cLuxArea_Reverb_SaveData, iLuxArea_SaveData)
kSerializeVar(mReverbSize, eSerializeType_Int32)
kSerializeVar(mlReverbPriority, eSerializeType_Int32)
kEndSerialize()

//-----------------------------------------------------------------------

iLuxArea* cLuxArea_Reverb_SaveData::CreateArea(cLuxMap* apMap)
{
	cLuxArea_Reverb* pArea = hplNew(cLuxArea_Reverb, (msName, mlID, apMap));
	return pArea;
}

//-----------------------------------------------------------------------

iLuxEntity_SaveData* cLuxArea_Reverb::CreateSaveData()
{
	return hplNew(cLuxArea_Reverb_SaveData, ());
}

//-----------------------------------------------------------------------

void cLuxArea_Reverb::SaveToSaveData(iLuxEntity_SaveData* apSaveData)
{
	super_class::SaveToSaveData(apSaveData);
	cLuxArea_Reverb_SaveData* pData = static_cast<cLuxArea_Reverb_SaveData*>(apSaveData);
	
	kCopyToVar(pData, mReverbSize);
	kCopyToVar(pData, mlReverbPriority);
}

//-----------------------------------------------------------------------

void cLuxArea_Reverb::LoadFromSaveData(iLuxEntity_SaveData* apSaveData)
{
	super_class::LoadFromSaveData(apSaveData);
	cLuxArea_Reverb_SaveData* pData = static_cast<cLuxArea_Reverb_SaveData*>(apSaveData);

	kCopyFromVar(pData, mReverbSize);
	kCopyFromVar(pData, mlReverbPriority);
}

//-----------------------------------------------------------------------

void cLuxArea_Reverb::SetupSaveData(iLuxEntity_SaveData* apSaveData)
{
	super_class::SetupSaveData(apSaveData);

}

//-----------------------------------------------------------------------

