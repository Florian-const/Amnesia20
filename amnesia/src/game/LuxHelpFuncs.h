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

#ifndef LUX_HELP_FUNCS_H
#define LUX_HELP_FUNCS_H

//----------------------------------------------

#include "LuxBase.h"

//----------------------------------------------

class cLuxSoundExtraData
{
public:
	float mfMinDistance;
	float mfMaxDistance;
	float mfVolume;
	cSoundEntry *mpSoundEntry;
};

//-------------------------------------

class cLuxModelCache
{
public:
	cLuxModelCache();
	~cLuxModelCache();

	void Create();
	void Destroy();

private:
	std::list<cMesh*> mlstMeshCache;
	std::list<cAnimation*> mlstAnimationCache;
	std::list<iTexture*> mlstTextureCache;
};

//-------------------------------------

class cLuxHelpFuncs : public iLuxUpdateable
{
public:	
	cLuxHelpFuncs();
	~cLuxHelpFuncs();

	void LoadFonts();

		
	bool PlayGuiSoundData(	const tString& asName, eSoundEntryType aDestType, bool abAllowReverb=true, float afVolMul=1.0f,
							eSoundEntityType aSoundType= eSoundEntityType_Main, bool abSkipPreviousRandom=true,
							cLuxSoundExtraData *apOutputData= NULL);

	void DrawSetToScreen(bool abClearScreen=true, const cColor& aCol = cColor(0,0), cGuiSet* apSet=NULL);
	
	void CleanupData();

	tWString ParseString(const tWString& asInput);
	/**
	* Parses action buttons from lang file and 
	  collects appropriate gfx elements into a vector.
	*/
	void ParseStringWithInputGfx(const tWString& asInput,tWString& asOutText,std::vector<cTextInlineGfx>& avOutGfx);

	float GetStringDuration(const tWString& asStr);

	void CreateAndBlurScreenCapture(bool abDrawFullHUD);
	cGuiGfxElement* GetScreenCapture() { return mpScreenGfx; }
	cGuiGfxElement* GetBlurredScreenCapture() { return mpScreenBlurGfx; }
	/**
	 * To be used in journal and inventory, renders the screen without icons and such.
	 */
	void RenderBackgroundScreen(bool abDrawFullHUD);
	void InitBlurPrograms();
	void RenderBlur(iTexture* apInputTexture, iTexture* apTempTexture, iFrameBuffer** apBlurBuffers);

	cGuiSet* GetSet(){ return mpSet;}
private:
	tWString ParseStringCommand(const tWString& asCommand);
	void ParseStringCommandWithInputGfx(const tWString& asCommand, tWString& asOutText, std::vector<cTextInlineGfx>& avOutGfx);

	/////////////////////////
	// Screen capture & Blur render
	void RenderBlurTexture();
	void DestroyScreenCaptures();
	iGpuProgram* mpBlurProgram[2]; //0=Hori, 1=Vert
	iTexture* mpScreenTexture;
	cGuiGfxElement* mpScreenGfx;
	iTexture* mpScreenBlurTexture;
	cGuiGfxElement* mpScreenBlurGfx;

	cGuiSet *mpSet;
	iLowLevelGraphics *mpLowLevelGfx;

	iFontData *mpFontDefault;

	float mfTextDuration_StartTime;
	float mfTextDuration_MinTime;
	float mfTextDuration_CharTime;
};

//----------------------------------------------


#endif // LUX_HELP_FUNCS_H
