#ifndef _OAL_EFFECT_H
#define _OAL_EFFECT_H

#include "OpenAL/OAL_LowLevelObject.h"

#include <SDL2/SDL.h>

class cOAL_Effect : public iOAL_LowLevelObject
{
public:
	cOAL_Effect();
	~cOAL_Effect();

	bool CreateLowLevelID();
	bool DestroyLowLevelID();

	void SaveObjectState(){}
	void RestoreObjectState(){}

	bool IsValidObject();

	inline ALuint GetEffectID() { return mlEffectId; }

	inline bool	NeedsUpdate () { return mbNeedsUpdate; }
	inline void SetUpdated() { mbNeedsUpdate = false; }

	//virtual void SetParams( cOAL_Effect_Params& aParams ){}
	//virtual cOAL_Effect_Params GetParams(){};

	void Lock();
	void Unlock();
    
	void SetName(const string& asName) { msName = asName; }
	const string& GetName() { return msName;}
	const eOALEffectType GetType() { return mType; }

protected:
	ALuint	mlEffectId;
	bool	mbNeedsUpdate;

	eOALEffectType mType;
	string msName;

	SDL_mutex* mpMutex;
};

#endif	// _OAL_EFFECT_H


