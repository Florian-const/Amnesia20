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

#ifndef LUX_HAND_OBJECT_LIGHT_SOURCE_H
#define LUX_HAND_OBJECT_LIGHT_SOURCE_H

//----------------------------------------------

#include "LuxHandObject.h"


//----------------------------------------------

class cLuxHandObject_LightSource : public iLuxHandObject
{
public:	
	cLuxHandObject_LightSource(const tString& asName, cLuxPlayerHands *apHands);
	~cLuxHandObject_LightSource();
	
	void LoadImplementedVars(cXmlElement *apVarsElem);

	void ImplementedCreateEntity(cLuxMap *apMap);
	void ImplementedDestroyEntity(cLuxMap *apMap);
	void ImplementedBeforeDestroyEntity(cLuxMap* apMap) override;

	void ImplementedReset();

	void Update(float afTimeStep);

	bool DoAction(eLuxPlayerAction aAction, bool abPressed);
	bool AnimationIsOver();

	void SetCastShadows(bool abX);
	bool GetCastShadows() { return mbCastShadows; }

	tLightVec GetLights() const { return mvLights; }

	void SetLightBrightnessMulTemp(float afX, float afTime);
	void SetLightBrightnessMul(float afX) { mfBrightnessMulGoal = afX; }

	float GetFadeInTime() const { return 1.0f / mfFadeInSpeed; }
	const float GetLightBrightnessMulTemp() { return mfBrightnessMulTemp; }

	void UpdateVisuals() override { mbUpdateVisuals = true; }
private:
	void UpdateSwayPhysics(float afTimeStep);
	void UpdateBrightnessMul(float afTimeStep);

	float mfFadeInSpeed;
	float mfFadeOutSpeed;
	
	bool mbHasSwayPhysics;
	float mfMaxSwayVel;
	cVector2f mvSwayAngleLimits;
	cVector2f mvSwayDownAngleLimits;
	cVector3f mvSwayPinDir;
	float mfSwayGravity;
	float mfSwayFriction;
	float mfSwayPlayerSpeedMul;
	float mfSwayCameraRollMul;
	tString msSkipSwaySubMesh;
	
	float mfSwayAngle;
	float mfSwayVel;

	float mfBrightnessMul;
	float mfBrightnessMulGoal;
	float mfBrightnessMulTemp;
	float mfBrightnessMulTempGoal;
	float mfBrightnessMulTime;
	int mlT;

	bool mbCastShadows;
	bool mbUpdateVisuals;

	std::vector<cColor> mvLightFadeOutColor;
	std::vector<cColor> mvDefaultLightColors;
	std::vector<bool> mvDefaultLightFlicker;

	std::vector<cMatrixf> mvDefaultSubMeshMatrix;
	std::vector<cLightSpot*> mvLightsShadowCasters;
};

//----------------------------------------------



#endif // LUX_HAND_OBJECT_LIGHT_SOURCE_H
