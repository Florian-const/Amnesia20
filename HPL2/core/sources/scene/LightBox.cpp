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

#include "scene/LightBox.h"

#include "graphics/LowLevelGraphics.h"
#include "scene/Camera.h"
#include "math/Math.h"

#include "scene/World.h"
#include "scene/Scene.h"
#include "engine/Engine.h"


namespace hpl {

	//////////////////////////////////////////////////////////////////////////
	// CONSTRUCTORS
	//////////////////////////////////////////////////////////////////////////

	//-----------------------------------------------------------------------

	cLightBox::cLightBox(tString asName, cResources *apResources) : iLight(asName,apResources)
	{
		mLightType = eLightType_Box;

		mvSize = 1;
		mvInvSize = 1;
		mBlendFunc = eLightBoxBlendFunc_Replace;
		mfFadeDistance = 0.0f;
		mlBoxLightPrio =0;

		UpdateBoundingVolume();
	}

	//-----------------------------------------------------------------------

	//////////////////////////////////////////////////////////////////////////
	// PUBLIC METHODS
	//////////////////////////////////////////////////////////////////////////

	//-----------------------------------------------------------------------

	void cLightBox::SetSize(const cVector3f& avSize)
	{ 
		mvSize = avSize;

		mvInvSize.x = mvSize.x != 0.0f ? 1.0f / mvSize.x : 0.0f;
		mvInvSize.y = mvSize.y != 0.0f ? 1.0f / mvSize.y : 0.0f;
		mvInvSize.z = mvSize.z != 0.0f ? 1.0f / mvSize.z : 0.0f;

		mbUpdateBoundingVolume = true;

		//This is so that the render container is updated.
		SetTransformUpdated();
	}

	//-----------------------------------------------------------------------

	bool cLightBox::IsVisible()
	{
		if(mDiffuseColor.r <=0 && mDiffuseColor.g <=0 && mDiffuseColor.b <=0 && mDiffuseColor.a <=0) 
			return false;
		
		return mbIsVisible; 
	}
	
	//-----------------------------------------------------------------------

	cColor cLightBox::GetContributionAtPoint(const cVector3f& avPoint)
	{
		if (!mbIsVisible) return cColor(0);
		if (mvSize.x <= 0.0f || mvSize.y <= 0.0f || mvSize.z <= 0.0f)
			return cColor(0);

		const cVector3f vLocalPos = avPoint - GetWorldPosition();

		const cVector3f vBoxPosition( vLocalPos.x * mvInvSize.x, vLocalPos.y * mvInvSize.y, vLocalPos.z * mvInvSize.z );

		if (fabs(vBoxPosition.x) > 0.5f || fabs(vBoxPosition.y) > 0.5f || fabs(vBoxPosition.z) > 0.5f)
			return cColor(0);

		float fFade = 1.0f;

		if (mfFadeDistance > 0.0f)
		{
			const float fX = 1.0f - fabs(vBoxPosition.x * 2.0f);
			const float fY = 1.0f - fabs(vBoxPosition.y * 2.0f);
			const float fZ = 1.0f - fabs(vBoxPosition.z * 2.0f);

			const float fNearestFaceDistance = cMath::Min(fX, cMath::Min(fY, fZ));

			const float fT = cMath::Clamp(fNearestFaceDistance / mfFadeDistance, 0.0f, 1.0f);

			// GLSL smoothstep
			fFade = fT * fT * (3.0f - 2.0f * fT);
		}

		return mDiffuseColor * fFade;
	}

	//-----------------------------------------------------------------------

	//////////////////////////////////////////////////////////////////////////
	// PRIVATE METHODS
	//////////////////////////////////////////////////////////////////////////
	
	//-----------------------------------------------------------------------

	void cLightBox::UpdateBoundingVolume()
	{
		mBoundingVolume.SetSize(mvSize);
		mBoundingVolume.SetPosition(GetWorldPosition());
	}
	//-----------------------------------------------------------------------

}
