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

#include "graphics/Color.h"
#include "math/MathTypes.h"

namespace hpl {

	//////////////////////////////////////////////////////////////////////////
	// CONSTRUCTORS
	//////////////////////////////////////////////////////////////////////////

	//-----------------------------------------------------------------------

	cColor::cColor(float afR, float afG, float afB, float afA)
	{
		r = afR; g = afG; b = afB; a = afA;
	}
	
	//-----------------------------------------------------------------------

	cColor::cColor(float afR, float afG, float afB)
	{
		r = afR; g = afG; b = afB; a = 1;
	}

	//-----------------------------------------------------------------------

	cColor::cColor()
	{
		r = 0; g = 0; b = 0; a = 1;
	}
	
	//-----------------------------------------------------------------------

	cColor::cColor(float afVal)
	{
		r = afVal; g = afVal; b = afVal; a = 1;
	}
	
	//-----------------------------------------------------------------------

	cColor::cColor(float afVal, float afA)
	{
		r = afVal; g = afVal; b = afVal; a = afA;
	}

	//-----------------------------------------------------------------------

	//////////////////////////////////////////////////////////////////////////
	// PUBLIC METHODS
	//////////////////////////////////////////////////////////////////////////
	
	//-----------------------------------------------------------------------

	void cColor::FromVec(float *apV)
	{
		r = apV[0];
		g = apV[1];
		b = apV[2];
		a = apV[3];
	}

	//-----------------------------------------------------------------------
	
	cColor cColor::operator*(float afVal) const
	{
		cColor col;
		col.r = r * afVal;
		col.g = g * afVal;
		col.b = b * afVal;
		col.a = a * afVal;
		return col;
	}

	cColor cColor::operator/(float afVal) const
	{
		cColor col;
		col.r = r / afVal;
		col.g = g / afVal;
		col.b = b / afVal;
		col.a = a / afVal;
		return col;
	}

	//-----------------------------------------------------------------------

	
	cColor cColor::operator+(const cColor &aCol) const
	{
		return cColor(
			r + aCol.r,
			g + aCol.g,
			b + aCol.b,
			a + aCol.a
			);
	}

	cColor cColor::operator-(const cColor &aCol) const
	{
		return cColor(
			r - aCol.r,
			g - aCol.g,
			b - aCol.b,
			a - aCol.a
			);
	}

	cColor cColor::operator*(const cColor &aCol) const
	{
		return cColor(
			r * aCol.r,
			g * aCol.g,
			b * aCol.b,
			a * aCol.a
			);
	}

	cColor cColor::operator/(const cColor &aCol) const
	{
		return cColor(
			r / aCol.r,
			g / aCol.g,
			b / aCol.b,
			a / aCol.a
			);
	}

	//-----------------------------------------------------------------------

	cColor& cColor::operator+=(const cColor& aCol)
	{
		r += aCol.r;
		g += aCol.g;
		b += aCol.b;
		a += aCol.a;

		return *this;
	}

	//-----------------------------------------------------------------------

	bool cColor::operator==(cColor aCol) const
	{
		if(r == aCol.r && g == aCol.g && b == aCol.b && a == aCol.a) 
			return true;
        else 
			return false;
	}

	bool cColor::operator!=(cColor& aCol) const
	{
		return !(*this == aCol);
	}

	//-----------------------------------------------------------------------
	
	tString cColor::ToString(int alDecimals) const
	{
		char buf[512];

		if (alDecimals < 0) alDecimals = 0;
		if (alDecimals > 9) alDecimals = 9;

		snprintf(
			buf,
			sizeof(buf),
			"%.*f : %.*f : %.*f : %.*f",
			alDecimals, r,
			alDecimals, g,
			alDecimals, b,
			alDecimals, a
		);

		return tString(buf);
	}


	//-----------------------------------------------------------------------

	tString cColor::ToFileString() const
	{
		char buf[512];
		sprintf(buf,"%g %g %g %g",r,g,b,a);
		tString str = buf;
		return str;
	}

	//-----------------------------------------------------------------------

	tString cColor::ToHex(const cColor& aCol)
	{
		float fR = aCol.r;
		if		(fR > 1.0f)	fR = 1.0f;
		else if (fR < 0.0f) fR = 0.0f;

		float fG = aCol.g;
		if		(fG > 1.0f)	fG = 1.0f;
		else if (fG < 0.0f) fG = 0.0f;

		float fB = aCol.b;
		if		(fB > 1.0f)	fB = 1.0f;
		else if (fB < 0.0f) fB = 0.0f;

		float fA = aCol.a;
		if		(fA > 1.0f)	fA = 1.0f;
		else if (fA < 0.0f) fA = 0.0f;

		unsigned int lR = (unsigned int)(fR * 255.0f + 0.5f);
		unsigned int lG = (unsigned int)(fG * 255.0f + 0.5f);
		unsigned int lB = (unsigned int)(fB * 255.0f + 0.5f);
		unsigned int lA = (unsigned int)(fA * 255.0f + 0.5f);

		char buf[9];
		snprintf(buf, sizeof(buf), "%02x%02x%02x%02x", lR, lG, lB, lA);
		return tString(buf);
	}

	//-----------------------------------------------------------------------

	static bool IsHex(char aChar)
	{
		return	(aChar >= '0' && aChar <= '9') || 
				(aChar >= 'a' && aChar <= 'f') ;
	}

	cColor cColor::FromHex(const tString& asHex)
	{
		tString sHex = asHex;
		if (!sHex.empty() && sHex[0] == '#') sHex.erase(0, 1);

		for (size_t i = 0; i < sHex.size(); ++i)
		{
			sHex[i] = (char)tolower((unsigned char)sHex[i]);
		}

		// 6 chars: set alpha to 1.0
		if (sHex.size() == 6) 
		{
			unsigned int lR, lG, lB;

			if (sscanf(sHex.c_str(), "%02x%02x%02x", &lR, &lG, &lB) == 3)
			{
				return cColor(lR / 255.0f, lG / 255.0f, lB / 255.0f, 1.0f);
			}
			
			return cColor(1, 1, 1, 1);
		}

		// Autofill
		if (!sHex.empty()) 
		{
			bool bAllSame = true;

			for (size_t i = 1; i < sHex.size(); ++i)
			{
			
				if (sHex[i] != sHex[0]) 
				{ 
					bAllSame = false; 
					break; 
				}
			}
			
			if (bAllSame && IsHex(sHex[0]))
			{
				sHex.assign(8, sHex[0]);
			}
		}

		if (sHex.size() != 8)
		{
			return cColor(1, 1, 1, 1);
		}

		unsigned int lR, lG, lB, lA;
		if (sscanf(sHex.c_str(), "%02x%02x%02x%02x", &lR, &lG, &lB, &lA) != 4)
		{
			return cColor(1, 1, 1, 1);
		}

		return cColor(lR / 255.0f, lG / 255.0f, lB / 255.0f, lA / 255.0f);
	}

	//-----------------------------------------------------------------------

}
