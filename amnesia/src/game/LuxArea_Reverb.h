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

#ifndef LUX_AREA_REVERB_H
#define LUX_AREA_REVERB_H

 //----------------------------------------------

#include "LuxArea.h"

//----------------------------------------------

class cLuxArea_Reverb_SaveData : public iLuxArea_SaveData
{
	kSerializableClassInit(cLuxArea_Reverb_SaveData)
public:
	iLuxArea* CreateArea(cLuxMap* apMap);
	eLuxReverbSize mReverbSize;
	int mlReverbPriority;
};

//----------------------------------------------

class cLuxArea_Reverb : public iLuxArea
{
	typedef iLuxArea super_class;
	friend class cLuxAreaLoader_Reverb;
public:
	cLuxArea_Reverb(const tString& asName, int alID, cLuxMap* apMap);
	virtual ~cLuxArea_Reverb();

	void SetupAfterLoad(cWorld* apWorld);
	cLuxArea_Reverb* GetReverbArea() { return mpReverbArea; }
	
	eLuxReverbSize GetReverbSize() { return mReverbSize; }
	int GetPriority() { return mlReverbPriority; }
	bool GetCollidesWithPlayer() { return CollidesWithPlayer(); }

	//////////////////////
	//Connection callbacks
	void OnConnectionStateChange(iLuxEntity* apEntity, int alState) {}

	//////////////////////
	//Save data stuff
	iLuxEntity_SaveData* CreateSaveData();
	virtual void SaveToSaveData(iLuxEntity_SaveData* apSaveData);
	virtual void LoadFromSaveData(iLuxEntity_SaveData* apSaveData);
	virtual void SetupSaveData(iLuxEntity_SaveData* apSaveData);

private:
	cLuxArea_Reverb* mpReverbArea;
	eLuxReverbSize mReverbSize;
	int mlReverbPriority;
};

//----------------------------------------------

class cLuxAreaLoader_Reverb : public iLuxAreaLoader
{
public:
	cLuxAreaLoader_Reverb(const tString& asName);
	~cLuxAreaLoader_Reverb();

	iLuxArea* CreateArea(const tString& asName, int alID, cLuxMap* apMap);

	void LoadVariables(iLuxArea* apArea, cWorld* apWorld);
	void SetupArea(iLuxArea* apArea, cWorld* apWorld){};

};

//----------------------------------------------



#endif // LUX_AREA_REVERB_H