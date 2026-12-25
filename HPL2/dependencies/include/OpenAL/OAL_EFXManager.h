#ifndef _OAL_EFXMANAGER_H
#define _OAL_EFXMANAGER_H

#include "OpenAL/OAL_Types.h"
#include "OpenAL/OAL_Helper.h"
#include "OpenAL/OAL_LoggerObject.h"

#include <SDL2/SDL.h>

typedef enum
{
	OAL_Effect_Type_Reverb,
	OAL_Effect_Type_Default
} OAL_Effect_Type;

typedef enum 
{
	OAL_Filter_Type_LowPass,
	OAL_Filter_Type_HighPass,
	OAL_Filter_Type_BandPass,
	OAL_Filter_Type_Default
} OAL_Filter_Type;


class cOAL_EFXManager : public iOAL_LoggerObject
{
public:
	cOAL_EFXManager();
	~cOAL_EFXManager();

	cOAL_EffectSlot* GetEffectSlot(int alSlotHandle) const
	{
		if (!mpvSlots) return NULL;
		if (alSlotHandle < 0) return NULL;
		if (alSlotHandle >= (int)mpvSlots->size()) return NULL;
		return (*mpvSlots)[alSlotHandle];
	}

	bool Initialize(int alNumSlotsHint, int alNumSends, bool abUseThread, int alSlotUpdateFreq);
	void Destroy();

	//cOAL_Effect_Reverb* CreateReverbEffect();
	cOAL_Effect* CreateEffect(eOALEffectType aType, const string& asName);

	cOAL_Filter*			CreateFilter();
	/*
	cOAL_Filter_LowPass*	CreateLowPassFilter ();
	cOAL_Filter_HighPass*	CreateHighPassFilter ();
	cOAL_Filter_BandPass*	CreateBandPassFilter ();
*/

	void DestroyEffect ( cOAL_Effect* apEffect );
	void DestroyFilter ( cOAL_Filter* apFilter );

	int AssignSlot( cOAL_Effect* apEffect );

	inline int GetNumSlots() { return mlNumSlots; }
	inline int GetNumSends() { return mlNumSends; }

	int UseEffect ( cOAL_Effect *apEffect );

	void UpdateSlots();

	inline bool IsThreadAlive () { return mbUsingThread; }
	int	GetThreadWaitTime();

	string GetIDString();

private:

	int mlNumSlots;
	int mlNumSends;
	
	tSlotVector*	mpvSlots;
	tOALEffectList*	mplstEffectList;
	tOALFilterList* mplstFilterList;

	bool mbUsingThread;
	SDL_Thread*		mpUpdaterThread;
	int				mlThreadWaitTime;

};


#endif	// _OAL_EFXMANAGER_H
