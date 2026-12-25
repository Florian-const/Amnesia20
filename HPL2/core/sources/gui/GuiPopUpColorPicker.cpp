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

#include "gui/GuiPopUpColorPicker.h"

#include "gui/GuiTypes.h"

#include "system/LowLevelSystem.h"
#include "system/Platform.h"
#include "system/String.h"

#include "math/Math.h"
#include "math/MathTypes.h"

#include "graphics/Graphics.h"
#include "graphics/TextureCreator.h"
#include "graphics/Color.h"
#include "graphics/LowLevelGraphics.h"
#include "graphics/FontData.h"
#include "graphics/Bitmap.h"
#include "graphics/Texture.h"

#include "gui/Gui.h"
#include "gui/GuiSkin.h"
#include "gui/GuiSet.h"
#include "gui/GuiGfxElement.h"

#include "gui/WidgetCheckBox.h"
#include "gui/WidgetTextBox.h"
#include "gui/WidgetWindow.h"
#include "gui/WidgetButton.h"
#include "gui/WidgetFrame.h"
#include "gui/WidgetSlider.h"
#include "gui/WidgetLabel.h"
#include "gui/WidgetImage.h"
#include "gui/WidgetGroup.h"

#include "resources/Resources.h"
#include "resources/XmlDocument.h"


namespace hpl {

	static float EncodeHDRRange(float fV)
	{
		const float fMax = 10.0f;
		const float fOnePos = 2.0f / 3.0f; // where value "1.0" appears in preview

		fV = cMath::Clamp(fV, 0.0f, fMax);

		const float fK = (1.0f / fOnePos - 1.0f) / (fMax - 1.0f);

		return fV / (fV + fK * (fMax - fV));
	}

	static float DecodeHDRRange(float fT)
	{
		const float fMax = 10.0f;
		const float fOnePos = 2.0f / 3.0f;

		fT = cMath::Clamp(fT, 0.0f, 1.0f);

		const float fK = (1.0f / fOnePos - 1.0f) / (fMax - 1.0f);

		return (fT * fK * fMax) / (1.0f - fT * (1.0f - fK));
	}

	static cColor GetDisplayColor(const cColor& hdrCol)
	{
		cColor out = hdrCol;

		out.r = out.r / (1.0f + out.r);
		out.g = out.g / (1.0f + out.g);
		out.b = out.b / (1.0f + out.b);

		out.a = hdrCol.a;
		return out;
	}

	static unsigned char ToLDRPreviewByte(float fX)
	{
		fX = cMath::Clamp(fX, 0.0f, 1.0f);
		return FloatColorToUChar(fX);
	}

	static unsigned char ToPreviewByte(float fX)
	{
		fX = fX / (1.0f + fX);
		return FloatColorToUChar(fX);
	}

	static float EncodeSaturation(float fS)
	{
		fS = cMath::Clamp(fS, 0.0f, 1.0f);
		return sqrtf(fS);
	}

	static float DecodeSaturation(float fT)
	{
		fT = cMath::Clamp(fT, 0.0f, 1.0f);
		return fT * fT;
	}

	//-------------------------------------------------------------------------------

	/////////////////////////////////////////////////////////////////////////////////
	// GRAPHIC PICKER MODE - CONSTRUCTORS
	/////////////////////////////////////////////////////////////////////////////////

	//-------------------------------------------------------------------------------

	iGraphicPickerMode::iGraphicPickerMode(cGuiPopUpColorPicker* apPicker, 
											const tWString& asName, int alSliderParamIndex, 
											const cVector3f& avMaxValues, int alDecimals) : mpPicker(apPicker), msName(asName), mlSliderParamIndex(alSliderParamIndex), 
																							mvMaxValues(avMaxValues), mlDecimals(alDecimals)
	{
		mpBoxBmp = apPicker->mpColorBoxBitmap;
		mpBoxTex = apPicker->mpColorBoxTexture;
		mpSliderBmp = apPicker->mpColorSliderBitmap;
		mpSliderTex = apPicker->mpColorSliderTexture;

		///////////////////////////////////////////////
		// Determine row and column indices
		cVector2l vIndices;
		int j=0;
		for(int i=0; i<3; ++i)
		{
			if(i==mlSliderParamIndex) continue;

			vIndices.v[j] = i;
			++j;
		}

		mlRowIndex = vIndices.x;
		mlColIndex = vIndices.y;
	}

	//-------------------------------------------------------------------------------

	/////////////////////////////////////////////////////////////////////////////////
	// GRAPHIC PICKER MODE - PUBLIC METHODS
	/////////////////////////////////////////////////////////////////////////////////

	//-------------------------------------------------------------------------------

	bool iGraphicPickerMode::IsCurrent()
	{
		return mpPicker->mpCurrentMode==this;
	}

	//-------------------------------------------------------------------------------

	void iGraphicPickerMode::OnSetBox(const cVector2f& avX)
	{
		mvColorMapPos = avX;
	}

	void iGraphicPickerMode::OnSetSlider(float afX)
	{
		RebuildBox();
		
		mfColorSliderPos = afX;

		UpdateSliderMarkerColor();
	}

	//-------------------------------------------------------------------------------

	void iGraphicPickerMode::OnInputEnter(cWidgetTextBox* apInput)
	{
		iWidget* pParent = apInput->GetParent();
		iGraphicPickerMode* pInputMode = static_cast<iGraphicPickerMode*>(pParent->GetUserData());

		SaveSliderValue(GetSliderParamValue());
		pInputMode->OnInputEnterSpecific(apInput);
			
		if(IsCurrent() && SliderValueChanged(GetSliderParamValue()))
		{
			RebuildBox();
			RebuildSlider();
		}

		UpdateMarkers();
	}

	//-------------------------------------------------------------------------------

	void iGraphicPickerMode::UpdateMarkers()
	{
		mvColorMapPos = GetPosInMap();
		mfColorSliderPos = GetPosInSlider();

		UpdateSliderMarkerColor();
	}

	//-------------------------------------------------------------------------------

	bool iGraphicPickerMode::SetHSBValue(int alIndex, float afX, bool abUpdateInput)
	{
		return mpPicker->SetHSBValue(alIndex, afX, abUpdateInput);
	}

	bool iGraphicPickerMode::SetRGBValue(int alIndex, float afX, bool abUpdateInput)
	{
		return mpPicker->SetRGBValue(alIndex, afX, abUpdateInput);
	}

	void iGraphicPickerMode::SetRGB(float afR, float afG, float afB)
	{
		mpPicker->SetRGB(afR, afG, afB);
	}

	//-------------------------------------------------------------------------------

	/////////////////////////////////////////////////////////////////////////////////
	// GRAPHIC PICKER MODE - PROTECTED METHODS
	/////////////////////////////////////////////////////////////////////////////////

	//-------------------------------------------------------------------------------

	void iGraphicPickerMode::OnDrawBox(iWidget* apWidget)
	{
		// Draws the marker on the map
		cVector3f vPos = apWidget->GetGlobalPosition();
		vPos.z += 0.01f;

		const cVector2f& vSize = apWidget->GetSize();

		mpPicker->mpSet->DrawGfx(mpPicker->mpGfxHMarker, vPos+cVector3f(0,mvColorMapPos.y*(vSize.y-1),0), cVector2f(vSize.x,2 * mpPicker->mfUIScale), cColor(mvColorMapPos.y,1), eGuiMaterial_Diffuse);
		mpPicker->mpSet->DrawGfx(mpPicker->mpGfxVMarker, vPos+cVector3f(mvColorMapPos.x*(vSize.x-1),0,0), cVector2f(2 * mpPicker->mfUIScale,vSize.y), cColor(1,1), eGuiMaterial_Diffuse);
	}

	//-------------------------------------------------------------------------------

	void iGraphicPickerMode::OnDrawSlider(iWidget* apWidget)
	{
		cGuiGfxElement* pPointer = mpPicker->mpGfxHMarker;
		cVector3f vPos = apWidget->GetGlobalPosition();
		vPos.y += (1.0f-mfColorSliderPos)*apWidget->GetSize().y;
		vPos.z += 0.01f;

		// Draws the marker on the slider
		mpPicker->mpSet->DrawGfx(pPointer, vPos, cVector2f(apWidget->GetSize().x,2*mpPicker->mfUIScale), mSliderMarkerCol, eGuiMaterial_Alpha);
	}

	//-------------------------------------------------------------------------------

	void iGraphicPickerMode::UpdateSliderMarkerColor()
	{
		unsigned char pixelData[3];

		int lWidth = mpSliderBmp->GetSize().x;
		int lX = cMath::FastPositiveFloatToInt(mfColorSliderPos * float(lWidth - 1));

		if (lX < 0) lX = 0;
		if (lX >= lWidth) lX = lWidth - 1;

		mpSliderBmp->GetPixel(0, 0, cVector3l(lX, 0, 0), pixelData);

		mSliderMarkerCol.r = 1.0f - UCharColorToFloat(pixelData[0]);
		mSliderMarkerCol.g = 1.0f - UCharColorToFloat(pixelData[1]);
		mSliderMarkerCol.b = 1.0f - UCharColorToFloat(pixelData[2]);
	}

	//-------------------------------------------------------------------------------

	/////////////////////////////////////////////////////////////////////////////////
	// HSB MODE - CONSTRUCTORS
	/////////////////////////////////////////////////////////////////////////////////

	//-------------------------------------------------------------------------------

	cHSBMode::cHSBMode(cGuiPopUpColorPicker* apPicker, int alIndex, int alDecimals) : iGraphicPickerMode(apPicker, _W("HSB"), alIndex, 
		cVector3f(360.0f, 1.0f, 10.0f), alDecimals)
	{
	}

	//-------------------------------------------------------------------------------

	/////////////////////////////////////////////////////////////////////////////////
	// HSB MODE - PUBLIC METHODS
	/////////////////////////////////////////////////////////////////////////////////

	//-------------------------------------------------------------------------------

	void cHSBMode::OnSetBox(const cVector2f& avPos)
	{
		float fX = 0.0f;
		float fY = 0.0f;

		if		(mlRowIndex == 0)   fX = mvMaxValues.v[mlRowIndex] * avPos.x;
		else if (mlRowIndex == 1)	fX = DecodeSaturation(avPos.x);
		else						fX = DecodeHDRRange(avPos.x);

		if		(mlColIndex == 0)   fY = mvMaxValues.v[mlColIndex] * (1.0f - avPos.y);
		else if (mlColIndex == 1)	fY = DecodeSaturation(1.0f - avPos.y);
		else						fY = DecodeHDRRange(1.0f - avPos.y);

		cVector2f vMapValues(fX, fY);

		bool bUpdateBox = false;

		if (mpPicker->GetHSB().v[mlRowIndex] != vMapValues.x)
		{
			bUpdateBox = true;
			SetHSBValue(mlRowIndex, vMapValues.x);
		}

		if (mpPicker->GetHSB().v[mlColIndex] != vMapValues.y)
		{
			bUpdateBox = true;
			SetHSBValue(mlColIndex, vMapValues.y);
		}

		if (bUpdateBox) iGraphicPickerMode::OnSetBox(avPos);
	}

	//-------------------------------------------------------------------------------

	void cHSBMode::OnSetSlider(float afValue)
	{
		float fValue = 0.0f;

		if		(mlSliderParamIndex == 0) fValue = mvMaxValues.v[mlSliderParamIndex] * afValue;
		else if (mlSliderParamIndex == 1) fValue = DecodeSaturation(afValue);
		else                              fValue = DecodeHDRRange(afValue);

		if (fValue == mpPicker->GetHSB().v[mlSliderParamIndex]) return;

		if (SetHSBValue(mlSliderParamIndex, fValue))
			iGraphicPickerMode::OnSetSlider(afValue);
	}

	//-------------------------------------------------------------------------------

	void cHSBMode::OnInputEnterSpecific(cWidgetTextBox* apInput)
	{
		int lIndex = apInput->GetUserValue();
		float fValue = apInput->GetNumericValue();
		SetHSBValue(lIndex, fValue, false);
	}

	//-------------------------------------------------------------------------------

	void cHSBMode::RebuildBox()
	{
		/////////////////////////////////////////////////////////////////////////////////
		// Builds a color map for this HSB mode. If the slider param is H,
		//  the map will be built on S and B, if slider is S, on H and B and so on

		const cVector3l& vSize = mpBoxBmp->GetSize();
		cVector3f vHSB;
		cColor temp;
		unsigned char byteArray[4];
		byteArray[3] = 255;

		////////////////////////////////////////////////
		// Sets up initial values and step sizes
		vHSB.v[mlSliderParamIndex] = mpPicker->GetHSB().v[mlSliderParamIndex];
		
		////////////////////////////////////////////////////////////////
		// Build the helper bitmap
		for (int y = 0; y < vSize.y; ++y)
		{
			float fy = 1.0f - (float)y / float(vSize.y - 1);

			for (int x = 0; x < vSize.x; ++x)
			{
				float fx = (float)x / float(vSize.x - 1);

				// Row axis
				if		(mlRowIndex == 0)	vHSB.v[mlRowIndex] = mvMaxValues.v[mlRowIndex] * fx;
				else if (mlRowIndex == 1)	vHSB.v[mlRowIndex] = DecodeSaturation(fx);
				else						vHSB.v[mlRowIndex] = DecodeHDRRange(fx);

				// Col axis
				if		(mlColIndex == 0)	vHSB.v[mlColIndex] = mvMaxValues.v[mlColIndex] * fy;
				else if (mlColIndex == 1)	vHSB.v[mlColIndex] = DecodeSaturation(fy);
				else						vHSB.v[mlColIndex] = DecodeHDRRange(fy);

				cMath::HSBToRGBHelper(vHSB, temp);

				byteArray[0] = ToPreviewByte(temp.r);
				byteArray[1] = ToPreviewByte(temp.g);
				byteArray[2] = ToPreviewByte(temp.b);

				mpBoxBmp->SetPixel(0, 0, cVector3l(x, y, 0), byteArray);
			}
		}
		
		////////////////////////////////////////////////////////////
		// Dump helper bitmap onto texture
		mpBoxTex->SetRawData(0, 0, vSize, ePixelFormat_RGB, mpBoxBmp->GetData(0, 0)->mpData);
	}

	//-------------------------------------------------------------------------------

	void cHSBMode::RebuildSlider()
	{
		const cVector3l& vSize = mpSliderBmp->GetSize();
		const cVector3f& vCurrentHSB = mpPicker->GetHSB();

		cVector3f vHSB;
		cColor temp;
		unsigned char byteArray[4];
		byteArray[3] = 255;

		for (int x = 0; x < vSize.x; ++x)
		{
			float fPos = float(x) / float(vSize.x - 1);

			if (mlSliderParamIndex == 0)
			{
				vHSB.x = mvMaxValues.v[0] * fPos;
				vHSB.y = 1.0f;
				vHSB.z = 1.0f;
			}
			else if (mlSliderParamIndex == 1)
			{
				vHSB.x = vCurrentHSB.x;
				vHSB.y = DecodeSaturation(fPos);
				vHSB.z = 1.0f;
			}
			else
			{
				vHSB.x = vCurrentHSB.x;
				vHSB.y = 1.0f;
				vHSB.z = DecodeHDRRange(fPos);
			}

			cMath::HSBToRGBHelper(vHSB, temp);

			if (mlSliderParamIndex == 2)
			{
				byteArray[0] = ToPreviewByte(temp.r);
				byteArray[1] = ToPreviewByte(temp.g);
				byteArray[2] = ToPreviewByte(temp.b);
			}
			else
			{
				byteArray[0] = ToLDRPreviewByte(temp.r);
				byteArray[1] = ToLDRPreviewByte(temp.g);
				byteArray[2] = ToLDRPreviewByte(temp.b);
			}

			mpSliderBmp->SetPixel(0, 0, cVector3l(x, 0, 0), byteArray);
		}

		mpSliderTex->SetRawData(0, 0, vSize, ePixelFormat_RGB, mpSliderBmp->GetData(0, 0)->mpData);
	}

	//-------------------------------------------------------------------------------

	/////////////////////////////////////////////////////////////////////////////////
	// HSB MODE - PROTECTED METHODS
	/////////////////////////////////////////////////////////////////////////////////

	//-------------------------------------------------------------------------------

	float cHSBMode::GetSliderParamValue()
	{
		return mpPicker->GetHSB().v[mlSliderParamIndex];
	}

	//-------------------------------------------------------------------------------

	cVector2f cHSBMode::GetPosInMap()
	{
		const cVector3f& vHSB = mpPicker->GetHSB();

		float x = 0.0f;
		float y = 0.0f;

		if (mlRowIndex == 0)      x = vHSB.v[mlRowIndex] / mvMaxValues.v[mlRowIndex];
		else if (mlRowIndex == 1) x = EncodeSaturation(vHSB.v[mlRowIndex]);
		else                      x = EncodeHDRRange(vHSB.v[mlRowIndex]);

		if (mlColIndex == 0)      y = 1.0f - (vHSB.v[mlColIndex] / mvMaxValues.v[mlColIndex]);
		else if (mlColIndex == 1) y = 1.0f - EncodeSaturation(vHSB.v[mlColIndex]);
		else                      y = 1.0f - EncodeHDRRange(vHSB.v[mlColIndex]);

		x = cMath::Clamp(x, 0.0f, 1.0f);
		y = cMath::Clamp(y, 0.0f, 1.0f);

		return cVector2f(x, y);
	}

	float cHSBMode::GetPosInSlider()
	{
		const cVector3f& vHSB = mpPicker->GetHSB();

		if (mlSliderParamIndex == 0)
			return cMath::Clamp(vHSB.v[mlSliderParamIndex] / mvMaxValues.v[mlSliderParamIndex], 0.0f, 1.0f);
		else if (mlSliderParamIndex == 1)
			return EncodeSaturation(vHSB.v[mlSliderParamIndex]);
		else
			return EncodeHDRRange(vHSB.v[mlSliderParamIndex]);
	}

	//-------------------------------------------------------------------------------

	/////////////////////////////////////////////////////////////////////////////////
	// RGB MODE - CONSTRUCTORS
	/////////////////////////////////////////////////////////////////////////////////

	//-------------------------------------------------------------------------------

	cRGBMode::cRGBMode(cGuiPopUpColorPicker* apPicker, int alSliderParamIndex) : iGraphicPickerMode(apPicker, _W("RGB"), alSliderParamIndex, cVector3f(10.0f))
	{
	}

	//-------------------------------------------------------------------------------

	/////////////////////////////////////////////////////////////////////////////////
	// RGB MODE - PUBLIC METHODS
	/////////////////////////////////////////////////////////////////////////////////

	//-------------------------------------------------------------------------------

	void cRGBMode::OnSetBox(const cVector2f& avPos)
	{
		cColor colRgb = mpPicker->GetColor();

		colRgb.v[mlRowIndex] = DecodeHDRRange(avPos.x);
		colRgb.v[mlColIndex] = DecodeHDRRange(1.0f - avPos.y);

		SetRGB(colRgb.r, colRgb.g, colRgb.b);

		iGraphicPickerMode::OnSetBox(avPos);
	}

	void cRGBMode::OnSetSlider(float afValue)
	{
		float fValue = DecodeHDRRange(afValue);

		if (fValue == mpPicker->GetColor().v[mlSliderParamIndex]) return;

		if (SetRGBValue(mlSliderParamIndex, fValue))
			iGraphicPickerMode::OnSetSlider(afValue);
	}

	//-------------------------------------------------------------------------------

	/////////////////////////////////////////////////////////////////////////////////
	// RGB MODE - PROTECTED METHODS
	/////////////////////////////////////////////////////////////////////////////////

	//-------------------------------------------------------------------------------

	void cRGBMode::OnInputEnterSpecific(cWidgetTextBox* apInput)
	{
		int lIndex = apInput->GetUserValue();
		float fValue = apInput->GetNumericValue();

		SetRGBValue(lIndex, fValue, false);
	}

	//-------------------------------------------------------------------------------

	void cRGBMode::RebuildBox()
	{
		const cVector3l& vSize = mpBoxBmp->GetSize();
		cColor colRgb = mpPicker->GetColor();
		unsigned char byteArray[4];
		byteArray[3] = 255;

		for (int y = 0; y < vSize.y; ++y)
		{
			float fy = 1.0f - (float)y / float(vSize.y - 1);

			for (int x = 0; x < vSize.x; ++x)
			{
				float fx = (float)x / float(vSize.x - 1);

				colRgb.v[mlRowIndex] = DecodeHDRRange(fx);
				colRgb.v[mlColIndex] = DecodeHDRRange(fy);

				byteArray[0] = ToPreviewByte(colRgb.r);
				byteArray[1] = ToPreviewByte(colRgb.g);
				byteArray[2] = ToPreviewByte(colRgb.b);

				mpBoxBmp->SetPixel(0, 0, cVector3l(x, y, 0), byteArray);
			}
		}

		mpBoxTex->SetRawData(0, 0, vSize, ePixelFormat_RGB, mpBoxBmp->GetData(0, 0)->mpData);
	}

	//-------------------------------------------------------------------------------

	void cRGBMode::RebuildSlider()
	{
		const cVector3l& vSize = mpSliderBmp->GetSize();
		cColor colRgb = mpPicker->GetColor();
		unsigned char byteArray[4];
		byteArray[3] = 255;

		for (int x = 0; x < vSize.x; ++x)
		{
			float fPos = (float)x / float(vSize.x - 1);

			colRgb.v[mlSliderParamIndex] = DecodeHDRRange(fPos);

			byteArray[0] = ToPreviewByte(colRgb.r);
			byteArray[1] = ToPreviewByte(colRgb.g);
			byteArray[2] = ToPreviewByte(colRgb.b);

			mpSliderBmp->SetPixel(0, 0, cVector3l(x, 0, 0), byteArray);
		}

		mpSliderTex->SetRawData(0, 0, vSize, ePixelFormat_RGB, mpSliderBmp->GetData(0, 0)->mpData);
	}

	//-------------------------------------------------------------------------------

	float cRGBMode::GetSliderParamValue()
	{
		return mpPicker->GetColor().v[mlSliderParamIndex];
	}

	//-------------------------------------------------------------------------------

	cVector2f cRGBMode::GetPosInMap()
	{
		const cColor& col = mpPicker->GetColor();

		float x = EncodeHDRRange(col.v[mlRowIndex]);
		float y = 1.0f - EncodeHDRRange(col.v[mlColIndex]);

		x = cMath::Clamp(x, 0.0f, 1.0f);
		y = cMath::Clamp(y, 0.0f, 1.0f);

		return cVector2f(x, y);
	}

	float cRGBMode::GetPosInSlider()
	{
		const cColor& col = mpPicker->GetColor();
		return EncodeHDRRange(col.v[mlSliderParamIndex]);
	}

	//-------------------------------------------------------------------------------

	/////////////////////////////////////////////////////////////////////////////////
	// COLOR PICKER - CONSTRUCTORS
	/////////////////////////////////////////////////////////////////////////////////

	//-------------------------------------------------------------------------------

	size_t cGuiPopUpColorPicker::mlRecentColorNum = 10;
	tColorList cGuiPopUpColorPicker::mlstRecentColors = tColorList(mlRecentColorNum);

	//-------------------------------------------------------------------------------

	cGuiPopUpColorPicker::cGuiPopUpColorPicker(cGraphics *apGraphics,
											   cGuiSet* apSet, 
											   cColor* apDestColor, 
											   void *apCallbackObject, tGuiCallbackFunc apCallback,
											   void *apUpdateColorCallbackObject, tGuiCallbackFunc apUpdateColorCallback) : iGuiPopUp(apSet, true, cVector2f(618,350))
	{
		mpCallbackObject = apCallbackObject;
		mpCallback = apCallback;
		mpGraphics = apGraphics;

		SetUpdateColorCallback(apUpdateColorCallbackObject, apUpdateColorCallback);

		mpCurrentMode = NULL;

		mvInputFontSize = mpSkin->GetFont(eGuiSkinFont_Default)->mvSize;

		mfRecentColorsSize = 12.0f * mfUIScale;
		mfMiniPreviewSize = 50.0f * mfUIScale;
		mfSlidersWidth = 25.0f * mfUIScale;
		mfInputWidth = 200.0f * mfUIScale;

		cGraphics* pGfx = mpGraphics;
		iLowLevelGraphics* pLowLevelGfx = pGfx->GetLowLevel();

		////////////////////////////////////////////////////////////
		// Create helper bitmaps and textures

		// Color map
		mpColorBoxBitmap = hplNew(cBitmap,());
		mpColorBoxBitmap->SetUpData(1,1);
		mpColorBoxBitmap->CreateData(cVector3l(256, 256, 1), ePixelFormat_RGB, 0, 0);
		mpColorBoxBitmap->Clear(cColor(1,1,1,1), 0, 0);

		mpColorBoxTexture = pLowLevelGfx->CreateTexture("ColorBox", eTextureType_2D, eTextureUsage_Normal);
		mpColorBoxTexture->SetUseMipMaps(false);
		mpColorBoxTexture->CreateFromBitmap(mpColorBoxBitmap);
		mpColorBoxTexture->SetWrapSTR(eTextureWrap_Clamp);
		mpColorBoxTexture->SetFilter(eTextureFilter_Nearest);
		
		// Color slider
		mpColorSliderBitmap = hplNew(cBitmap,());
		mpColorSliderBitmap->SetUpData(1,1);
		mpColorSliderBitmap->CreateData(cVector3l(256, 1, 1) , ePixelFormat_RGB, 0, 0);
		mpColorSliderBitmap->Clear(cColor(1,1,1,1), 0, 0);

		mpColorSliderTexture = pLowLevelGfx->CreateTexture("ColorSlider", eTextureType_1D, eTextureUsage_Normal);
		mpColorSliderTexture->SetUseMipMaps(false);
		mpColorSliderTexture->CreateFromBitmap(mpColorSliderBitmap);
		mpColorSliderTexture->SetWrapSTR(eTextureWrap_Clamp);
		mpColorSliderTexture->SetFilter(eTextureFilter_Nearest);
		
		////////////////////////////////////////
		// Set up target color
		mpDestColor = apDestColor;
		if(mpDestColor)	mColor = *mpDestColor;
		else			mColor = cColor(1);

		mfAlpha = mColor.a;
		mfOldAlpha = mfAlpha;
		mbShowTransPreview = true;

		////////////////////////////////////////
		// Build all GUI
		cGui* pGui = mpSet->GetGui();
		mpPreviewCheckerTex =	mpGraphics->GetTextureCreator()->CreateCheckerTexture("ColorPickerPreviewChecker",
								(int)mfMiniPreviewSize, (int)mfMiniPreviewSize, 8 * (int)mfUIScale, cColor(0.75f, 1.0f), cColor(0.55f, 1.0f));

		mpGfxBGPattern = mpSet->GetGui()->CreateGfxTexture(mpPreviewCheckerTex, false, eGuiMaterial_Diffuse);
		mpGfxBG = pGui->CreateGfxFilledRect(cColor(1.0f, 1.0f), eGuiMaterial_Alpha);

		// Build horizontal line marker
		mpGfxHMarker = pGui->CreateGfxFilledRect(cColor(1,1), eGuiMaterial_Diffuse);

		// Build vertical line marker
		{
			unsigned char vByteArray[256];
			float fStep = 1.0f/255.0f;
			for(int i=0; i<256; ++i)
			{
				vByteArray[i] = FloatColorToUChar(1.0f-i*fStep);
			}

			iTexture* pHoriMarkerTexture = mpGraphics->GetLowLevel()->CreateTexture("AlphaSlider", eTextureType_1D, eTextureUsage_Normal);
			pHoriMarkerTexture->CreateFromRawData(cVector3l(256,0,0), ePixelFormat_Luminance, vByteArray);

			mpGfxVMarker = mpSet->GetGui()->CreateGfxFilledRect(cColor(1,1), eGuiMaterial_Diffuse);
			mpGfxVMarker->AddTexture(pHoriMarkerTexture, cVector2f(1,0), cVector2f(1,1), cVector2f(0,1), cVector2f(0,0));
			mpGfxVMarker->SetDestroyTexture(true);
		}
		
		Init();
		
		mbImgPressed = false;
	}

    //-------------------------------------------------------------------------------

	cGuiPopUpColorPicker::~cGuiPopUpColorPicker()
	{
		cGraphics* pGfx = mpGraphics;
		cGui* pGui = mpSet->GetGui();

		hplDelete(mpColorBoxBitmap);
		pGfx->DestroyTexture(mpColorBoxTexture);

		hplDelete(mpColorSliderBitmap);
		pGfx->DestroyTexture(mpColorSliderTexture);

		pGui->DestroyGfx(mpGfxBG);
		pGui->DestroyGfx(mpGfxBGPattern);
		pGui->DestroyGfx(mpGfxAlphaChecker);
		pGui->DestroyGfx(mpGfxHMarker);
		pGui->DestroyGfx(mpGfxVMarker);

		pGfx->DestroyTexture(mpPreviewCheckerTex);
		pGfx->DestroyTexture(mpAlphaCheckerTex);

		for (size_t i = 0; i < mvPickerModeSwitches.size(); ++i)
		{
			iWidget* pCBMode = mvPickerModeSwitches[i];
			iGraphicPickerMode* pMode = static_cast<iGraphicPickerMode*>(pCBMode->GetUserData());
			hplDelete(pMode);
		}
	}

	//-------------------------------------------------------------------------------
	
	/////////////////////////////////////////////////////////////////////////////////
	// COLOR PICKER - PUBLIC METHODS
	/////////////////////////////////////////////////////////////////////////////////

	//-------------------------------------------------------------------------------

	void cGuiPopUpColorPicker::SetColor(const cColor& aX)
	{
		if(mColor==aX && mfAlpha==aX.a) return;

		mColor = aX;
		mfAlpha = aX.a;

		UpdateRGBInputs(true);
		UpdateColorRGB();

		mpCurrentMode->RebuildBox();
		mpCurrentMode->RebuildSlider();
		mpCurrentMode->UpdateMarkers();		
	}

	//-------------------------------------------------------------------------------

	const cColor& cGuiPopUpColorPicker::GetOldColor()
	{
		return mpFPreviousColor->GetBackGroundColor();
	}

	//-------------------------------------------------------------------------------
	
	void cGuiPopUpColorPicker::SetUpdateColorCallback(void *apCallbackObject, tGuiCallbackFunc apCallback)
	{
		mpUpdateCallbackObject = apCallbackObject;
		mpUpdateCallback = apCallback;
	}

	//-------------------------------------------------------------------------------

	void cGuiPopUpColorPicker::LoadRecentColorList(cXmlElement* apElem)
	{
		mlstRecentColors.clear();
		for(int i=1; i<= mlRecentColorNum; ++i)
		{
			cColor c = apElem->GetAttributeColor("RecentColor"+cString::ToString(i, 1), cColor(0,1));
			mlstRecentColors.push_back(c);			
		}
		UpdateRecentColorList();
	}

	void cGuiPopUpColorPicker::SaveRecentColorList(cXmlElement* apElem)
	{
		int i=1;
		tColorListIt it = mlstRecentColors.begin();
		for(;it!=mlstRecentColors.end(); ++it)
		{
			const cColor& c = *it;

			apElem->SetAttributeColor("RecentColor"+cString::ToString(i, 1), c);
		}
	}

	//-------------------------------------------------------------------------------
	
	/////////////////////////////////////////////////////////////////////////////////
	// COLOR PICKER - PROTECTED METHODS
	/////////////////////////////////////////////////////////////////////////////////

	//-------------------------------------------------------------------------------

	bool cGuiPopUpColorPicker::SetHSBValue(int alIdx, float afX, bool abUpdateInput)
	{
		if(mvHSB.v[alIdx]==afX) return false;

		mvHSB.v[alIdx] = afX;
		mvHSBValueUpdated[alIdx] = abUpdateInput;

		UpdateHSBInputs();
		UpdateColorHSB();

		return true;
	}

	//-------------------------------------------------------------------------------

	bool cGuiPopUpColorPicker::SetRGBValue(int alIdx, float afX, bool abUpdateInput)
	{
		if(mColor.v[alIdx]==afX) return false;

		mColor.v[alIdx] = afX;
		mvRGBValueUpdated[alIdx] = abUpdateInput;

		UpdateRGBInputs();
		UpdateColorRGB();

		return true;
	}

	void cGuiPopUpColorPicker::SetRGB(float afR, float afG, float afB)
	{
		if(mColor.r==afR && mColor.g==afG && mColor.b==afB) 
			return;

		mColor.r = afR;
		mColor.g = afG;
		mColor.b = afB;

		UpdateRGBInputs(true);
		UpdateColorRGB();
	}

	//-------------------------------------------------------------------------------

	void cGuiPopUpColorPicker::CreateHSBInputs(iWidget* apParent, cVector3f& avPos)
	{
		tFloatVec vMin, vMax;
		tColorPickerModeVec vModes;
		vMin.resize(3);
		vMax.resize(3);

		vMin[0] = 0;	vMax[0] = 360;
		vMin[1] = 0;	vMax[1] = 1;
		vMin[2] = 0;	vMax[2] = 10;

		vModes.push_back(hplNew(cHSBMode, (this, 0, 0)));
		vModes.push_back(hplNew(cHSBMode, (this, 1)));
		vModes.push_back(hplNew(cHSBMode, (this, 2)));

		CreateInputs(apParent, avPos, kGuiCallback(Color_InputValueEnter), vMin, vMax, mvHSBInputs, mvHSBValueUpdated, vModes);
	}

	//-------------------------------------------------------------------------------

	void cGuiPopUpColorPicker::CreateRGBInputs(iWidget* apParent, cVector3f& avPos)
	{
		tColorPickerModeVec vModes;
		
		vModes.push_back(hplNew(cRGBMode,(this, 0)));
		vModes.push_back(hplNew(cRGBMode,(this, 1)));
		vModes.push_back(hplNew(cRGBMode,(this, 2)));
		
		CreateInputs(apParent, avPos, kGuiCallback(Color_InputValueEnter), tFloatVec(3, 0.0f), tFloatVec(3, 10.0f), mvRGBInputs, mvRGBValueUpdated, vModes);
	}

	//-------------------------------------------------------------------------------

	void cGuiPopUpColorPicker::CreateInputs(iWidget* apParent, cVector3f& avPos, tGuiCallbackFunc apCallback,
											const tFloatVec& avMin, const tFloatVec& avMax, std::vector<cWidgetTextBox*>& avContainer, 
											tBoolVec& avUpdatedContainer, tColorPickerModeVec avModes)
	{
		cVector3f vPos = avPos;

		float fCharW = mpSkin->GetFont(eGuiSkinFont_Default)->mpFont->GetLength(mvInputFontSize, _W("X:"));

		

		for(size_t i=0; i<avModes.size(); ++i)
		{	
			////////////////////////////////////////////////////////////////////////////////////////
			// Checkbox / radio button wannabe, sets the contained mode to current if checked
			iGraphicPickerMode* pMode = avModes[i];
			const wchar_t sSubName = pMode->GetSubname();
			cWidgetCheckBox* pCBModeSelector = mpSet->CreateWidgetCheckBox(vPos, -1, tWString(1,pMode->GetSubname()), apParent);
			pCBModeSelector->SetDefaultFontSize(mvInputFontSize);
			pCBModeSelector->AddCallback(eGuiMessage_CheckChange, this, kGuiCallback(PickerMode_OnSelect));
			pCBModeSelector->SetUserData(pMode);
			pCBModeSelector->SetUserValue((int)i);
			mvPickerModeSwitches.push_back(pCBModeSelector);
			
			vPos.x = mvInputFontSize.y + fCharW + (mfUIPadding);

			////////////////////////////////////////////////////////////////////////////////////////
			// Textbox: Amount of this param
			float fNumAdd = (sSubName == L'H') ? (360.0f / 10.0f) : 0.1f;

			cWidgetTextBox* pInput = mpSet->CreateWidgetTextBox(0, mfInputWidth, _W(""), pCBModeSelector, eWidgetTextBoxInputType_Numeric, fNumAdd);
			pInput->SetPosition(cVector3f(	vPos.x,
											0 + (pCBModeSelector->GetSize().y - pInput->GetSize().y),
											vPos.z)	);
			pInput->SetDefaultFontSize(mvInputFontSize);
			pInput->SetDecimals(avModes[i]->GetDecimals());
			pInput->SetLowerBound(true, avMin[i]);
			pInput->SetUpperBound(true, avMax[i]);
			pInput->SetUserValue((int)i);
			mpSet->AddToTabOrder(pInput);
			if(apCallback) pInput->AddCallback(eGuiMessage_TextBoxEnter, this, apCallback);

			avContainer.push_back(pInput);
			avUpdatedContainer.push_back(true);

			vPos.x = avPos.x;
			vPos.y += pInput->GetSize().y + (mfUIPadding*0.25f);
		}

		avPos = vPos;
	}

	//-------------------------------------------------------------------------------

	bool cGuiPopUpColorPicker::Button_Pressed(iWidget* apWidget, const cGuiMessageData &aData)
	{
		/////////////////////////////
		// Color picking tool ???
		if(apWidget == mvButtons[0])
		{

		}
		/////////////////////////////
		// Accept button
		if(apWidget == mvButtons[1])
		{
			AcceptPickedColor();
			SelfDestruct();
		}
		/////////////////////////////
		// Cancel button
		if(apWidget == mvButtons[2])
		{
			Window_OnClose(apWidget, aData);
		}
		return true;
	}
	kGuiCallbackDeclaredFuncEnd(cGuiPopUpColorPicker, Button_Pressed);

	//-------------------------------------------------------------------------------

	bool cGuiPopUpColorPicker::ColorFrame_OnDraw(iWidget* apWidget, const cGuiMessageData& aData)
	{
		DrawSplitColorPreview(static_cast<cWidgetFrame*>(apWidget));
		return true;
	}
	kGuiCallbackDeclaredFuncEnd(cGuiPopUpColorPicker, ColorFrame_OnDraw);

	//-------------------------------------------------------------------------------

	bool cGuiPopUpColorPicker::RecentColor_OnMouseDown(iWidget* apWidget, const cGuiMessageData& aData)
	{
		cColor col;

		cWidgetFrame* pFrame = static_cast<cWidgetFrame*>(apWidget);
		cColor* pColor = static_cast<cColor*>(apWidget->GetUserData());
		if(pColor)
			col = *pColor;
		else
			col = mpFPreviousColor->GetBackGroundColor();

		SetColor(col);
		
		return true;
	}
	kGuiCallbackDeclaredFuncEnd(cGuiPopUpColorPicker, RecentColor_OnMouseDown);

	//-------------------------------------------------------------------------------

	bool cGuiPopUpColorPicker::RecentColor_OnDraw(iWidget* apWidget, const cGuiMessageData& aData)
	{
		DrawSplitColorPreview(static_cast<cWidgetFrame*>(apWidget));
		return true;
	}
	kGuiCallbackDeclaredFuncEnd(cGuiPopUpColorPicker, RecentColor_OnDraw);

	//-------------------------------------------------------------------------------

	bool cGuiPopUpColorPicker::Color_InputValueEnter(iWidget* apWidget, const cGuiMessageData& aData)
	{
		cWidgetTextBox* pInput = static_cast<cWidgetTextBox*>(apWidget);
		mpCurrentMode->OnInputEnter(pInput);
		
		return true;
	}
	kGuiCallbackDeclaredFuncEnd(cGuiPopUpColorPicker, Color_InputValueEnter);

	//-------------------------------------------------------------------------------

	bool cGuiPopUpColorPicker::Alpha_InputValueEnter(iWidget* apWidget, const cGuiMessageData& aData)
	{
		float fValue = mpInpAlpha->GetNumericValue();

		mfAlpha = cMath::Clamp(fValue, 0.0f, 1.0f);

		UpdateColorRGB();

		return true;
	}
	kGuiCallbackDeclaredFuncEnd(cGuiPopUpColorPicker, Alpha_InputValueEnter);

	//-------------------------------------------------------------------------------

	bool cGuiPopUpColorPicker::Alpha_Toggle(iWidget* apWidget, const cGuiMessageData& aData)
	{
		UpdateColor();
		mbAlphaValueUpdated = true;
		UpdateRGBInputs();
		mpInpAlpha->SetEnabled(mpCBAlpha->IsChecked());

		return true;
	}
	kGuiCallbackDeclaredFuncEnd(cGuiPopUpColorPicker, Alpha_Toggle);

	//-------------------------------------------------------------------------------

	bool cGuiPopUpColorPicker::PickerMode_OnSelect(iWidget* apWidget, const cGuiMessageData& aData)
	{
		iGraphicPickerMode* pMode = static_cast<iGraphicPickerMode*>(apWidget->GetUserData());
		if(mpCurrentMode!=pMode)
		{
			for(size_t i=0; i<mvPickerModeSwitches.size(); ++i)
			{
				cWidgetCheckBox* pSwitch = mvPickerModeSwitches[i];

				pSwitch->SetChecked(pSwitch==apWidget, false);
			}

			mpCurrentMode = pMode;
			mpCurrentMode->RebuildSlider();
			mpCurrentMode->RebuildBox();
			mpCurrentMode->UpdateMarkers();
		}
		else
		{
			cWidgetCheckBox* pSwitch = static_cast<cWidgetCheckBox*>(apWidget);

			pSwitch->SetChecked(true, false);
		}

		return true;
	}
	kGuiCallbackDeclaredFuncEnd(cGuiPopUpColorPicker, PickerMode_OnSelect);

	//-------------------------------------------------------------------------------

	bool cGuiPopUpColorPicker::Img_OnMouseDown(iWidget* apWidget, const cGuiMessageData& aData)
	{
		if(mbImgPressed) return true;

		mpSet->PushAttentionWidget();
		mpSet->SetAttentionWidget(apWidget);
		mbImgPressed = true;

		return true;
	}
	kGuiCallbackDeclaredFuncEnd(cGuiPopUpColorPicker, Img_OnMouseDown);

	//-------------------------------------------------------------------------------

	bool cGuiPopUpColorPicker::Img_OnMouseUp(iWidget* apWidget, const cGuiMessageData& aData)
	{
		if(mbImgPressed && mpSet->GetAttentionWidget()==apWidget)
		{
			mpSet->PopAttentionWidget();
			mbImgPressed = false;
		}

		return true;
	}
	kGuiCallbackDeclaredFuncEnd(cGuiPopUpColorPicker, Img_OnMouseUp);

	//-------------------------------------------------------------------------------

	bool cGuiPopUpColorPicker::Slider_OnMouseMove(iWidget* apWidget, const cGuiMessageData& aData)
	{
		if(mbImgPressed && mpSet->GetAttentionWidget()==apWidget)
		{
			cVector3f vPos = cVector3f(aData.mvPos)-apWidget->GetGlobalPosition();
			vPos.y = vPos.y/apWidget->GetSize().y;
			vPos.y = cMath::Clamp(vPos.y, 0.0f, 1.0f);

			cGuiMessageData data(1.0f-vPos.y);

			tGuiCallbackFunc pCallback = reinterpret_cast<tGuiCallbackFunc>(apWidget->GetUserData());
			pCallback(this, apWidget, data);
		}
		
		return true;
	}
	kGuiCallbackDeclaredFuncEnd(cGuiPopUpColorPicker, Slider_OnMouseMove);

	//-------------------------------------------------------------------------------

	bool cGuiPopUpColorPicker::ColorBox_OnMouseMove(iWidget* apWidget, const cGuiMessageData& aData)
	{
		if(mbImgPressed && mpSet->GetAttentionWidget()==apWidget)
		{
			cVector3f vPos = cVector3f(aData.mvPos)-apWidget->GetGlobalPosition();

			/////////////////////////////////////////////////////////////////////////
			// Normalize mouse position in color map before passing to pick mode
			vPos.x = vPos.x/apWidget->GetSize().x;
			vPos.x = cMath::Clamp(vPos.x, 0.0f, 1.0f);
			vPos.y = vPos.y/apWidget->GetSize().y;
			vPos.y = cMath::Clamp(vPos.y, 0.0f, 1.0f);

			cVector2f vPos2D = cVector2f(vPos.x, vPos.y);

			mpCurrentMode->OnSetBox(vPos2D);
		}
		return true;
	}
	kGuiCallbackDeclaredFuncEnd(cGuiPopUpColorPicker, ColorBox_OnMouseMove);

	//-------------------------------------------------------------------------------

	bool cGuiPopUpColorPicker::ColorBox_OnDraw(iWidget* apWidget, const cGuiMessageData& aData)
	{
		mpCurrentMode->OnDrawBox(apWidget);

		return true;
	}
	kGuiCallbackDeclaredFuncEnd(cGuiPopUpColorPicker, ColorBox_OnDraw);

	//-------------------------------------------------------------------------------

	bool cGuiPopUpColorPicker::ColorSlider_OnMouseMove(iWidget* apWidget, const cGuiMessageData& aData)
	{
		mpCurrentMode->OnSetSlider(aData.mfVal);
				
		return true;
	}
	kGuiCallbackDeclaredFuncEnd(cGuiPopUpColorPicker, ColorSlider_OnMouseMove);

	//-------------------------------------------------------------------------------

	bool cGuiPopUpColorPicker::ColorSlider_OnDraw(iWidget* apWidget, const cGuiMessageData& aData)
	{
		mpCurrentMode->OnDrawSlider(apWidget);

		return true;
	}
	kGuiCallbackDeclaredFuncEnd(cGuiPopUpColorPicker, ColorSlider_OnDraw);

	//-------------------------------------------------------------------------------

	bool cGuiPopUpColorPicker::AlphaSlider_OnMouseMove(iWidget* apWidget, const cGuiMessageData& aData)
	{
		mfAlpha = aData.mfVal;
		mbAlphaValueUpdated = true;

		UpdateRGBInputs();

		UpdateColorRGB();

		return true;
	}
	kGuiCallbackDeclaredFuncEnd(cGuiPopUpColorPicker, AlphaSlider_OnMouseMove);

	//-------------------------------------------------------------------------------

	bool cGuiPopUpColorPicker::AlphaSlider_OnDraw(iWidget* apWidget, const cGuiMessageData& aData)
	{
		cVector3f vPos = apWidget->GetGlobalPosition();
		float fValue = 1.0f - mfAlpha;
		vPos.y += fValue * (apWidget->GetSize().y - 1.0f);
		vPos.z += 0.01f;

		// Draws the marker on the slider
		mpSet->DrawGfx(mpGfxHMarker, vPos, cVector2f(apWidget->GetSize().x, 2 * mfUIScale), cColor(0.0f, 1.0f), eGuiMaterial_Alpha);

		return true;
	}
	kGuiCallbackDeclaredFuncEnd(cGuiPopUpColorPicker, AlphaSlider_OnDraw);

	//-------------------------------------------------------------------------------
	
	bool cGuiPopUpColorPicker::HexInput_OnChangeText(iWidget* apWidget, const cGuiMessageData& aData)
	{
		apWidget->SetText(cString::ToUpperCaseW(apWidget->GetText()));

		return true;
	}
	kGuiCallbackDeclaredFuncEnd(cGuiPopUpColorPicker, HexInput_OnChangeText);

	//-------------------------------------------------------------------------------

	bool cGuiPopUpColorPicker::HexInput_OnEnter(iWidget* apWidget, const cGuiMessageData& aData)
	{
		cWidgetTextBox* pTB = static_cast<cWidgetTextBox*>(apWidget);

		int lMaxLength = pTB->GetMaxTextLength();
		tWString sHexW = pTB->GetText();

		int lDiff = lMaxLength - (int)sHexW.length();
		sHexW.insert(sHexW.end(), lDiff, _W('0'));

		tString sHex = cString::To8Char(sHexW);
		mColor = cColor::FromHex(sHex);

		mColor.r = cMath::Clamp(mColor.r, 0.0f, 1.0f);
		mColor.g = cMath::Clamp(mColor.g, 0.0f, 1.0f);
		mColor.b = cMath::Clamp(mColor.b, 0.0f, 1.0f);
		mColor.a = cMath::Clamp(mColor.a, 0.0f, 1.0f);

		mfAlpha = mColor.a;

		UpdateRGBInputs(true);
		UpdateColorRGB();

		return true;
	}
	kGuiCallbackDeclaredFuncEnd(cGuiPopUpColorPicker, HexInput_OnEnter);

	//-------------------------------------------------------------------------------

	static bool ToFloat(const tString& asText, float& afOut)
	{
		const char* pStart = asText.c_str();
		char* pEnd = NULL;

		afOut = strtof(pStart, &pEnd);

		return pEnd != pStart &&
			*pEnd == '\0' &&
			std::isfinite(afOut);
	}

	bool cGuiPopUpColorPicker::VecInput_OnEnter(iWidget* apWidget, const cGuiMessageData& aData)
	{
		cWidgetTextBox* pTB = static_cast<cWidgetTextBox*>(apWidget);

		tString sText = cString::To8Char(pTB->GetText());

		tStringVec vParts;
		tString sSep = ", \t\n\r";
		cString::GetStringVec(sText, vParts, &sSep);

		float fR, fG, fB, fA;

		if (vParts.size() != 3 && vParts.size() != 4)
		{
			pTB->SetText(GetVecRGBAString(mColor));
			return true;
		}

		if (!ToFloat(vParts[0], fR) ||
			!ToFloat(vParts[1], fG) ||
			!ToFloat(vParts[2], fB))
		{
			pTB->SetText(GetVecRGBAString(mColor));
			return true;
		}

		cColor newColor = mColor;

		newColor.r = cMath::Clamp(fR, 0.0f, 10.0f);
		newColor.g = cMath::Clamp(fG, 0.0f, 10.0f);
		newColor.b = cMath::Clamp(fB, 0.0f, 10.0f);

		if (vParts.size() == 4)
		{
			if (!ToFloat(vParts[3], fA))
			{
				pTB->SetText(GetVecRGBAString(mColor));
				return true;
			}

			newColor.a = cMath::Clamp(fA, 0.0f, 1.0f);
			mfAlpha = newColor.a;
			mbAlphaValueUpdated = true;
		}

		mColor = newColor;

		UpdateRGBInputs(true);
		UpdateColorRGB(true);

		mpCurrentMode->RebuildBox();
		mpCurrentMode->RebuildSlider();
		mpCurrentMode->UpdateMarkers();

		return true;
	}
	kGuiCallbackDeclaredFuncEnd(cGuiPopUpColorPicker, VecInput_OnEnter);

	//-------------------------------------------------------------------------------

	void cGuiPopUpColorPicker::OnCloseSpecific()
	{
		RestorePreviewToOldColor();
	}
	
	//-------------------------------------------------------------------------------

	/** Builds the window and sets up stuff
	 *
	 */
	void cGuiPopUpColorPicker::Init()
	{
		UpdateRecentColorList();

		/////////////////////////////////
		// Init widgets

		// Main window
		mpWindow->SetText(_W("Color Picker"));
		mpWindow->SetStatic(false);
		
		const float fStartY = 35.0f * mfUIScale;

		cVector3f vPos;
		vPos.x = mfUIPadding;
		vPos.y = fStartY;
		vPos.z = 1.0f;

		//////////////////////////////////////////////////////////////////////////////
		// Init color previews
		mpFCurrentColor = mpSet->CreateWidgetFrame(vPos, mfMiniPreviewSize, true, mpWindow);
		mpFCurrentColor->AddCallback(eGuiMessage_OnDraw, this, kGuiCallback(ColorFrame_OnDraw));
		mpFCurrentColor->SetDrawBackground(true);
		mpFCurrentColor->SetBackGroundGfx(mpGfxBG);
		mpFCurrentColor->SetBackgroundZ(0.1f);

		vPos.x += mpFCurrentColor->GetSize().x / 2;
		vPos.y += mpFCurrentColor->GetSize().y / 2;
		vPos.z -= 0.4f;

		mpFPreviousColor = mpSet->CreateWidgetFrame(vPos, mfMiniPreviewSize, true, mpWindow);
		mpFPreviousColor->AddCallback(eGuiMessage_OnDraw, this, kGuiCallback(ColorFrame_OnDraw));
		mpFPreviousColor->AddCallback(eGuiMessage_MouseDown, this, kGuiCallback(RecentColor_OnMouseDown));
		mpFPreviousColor->SetBackGroundColor(mColor);
		mpFPreviousColor->SetUserData(NULL);
		mpFPreviousColor->SetDrawBackground(true);
		mpFPreviousColor->SetBackGroundGfx(mpGfxBG);
		mpFPreviousColor->SetBackgroundZ(0.1f);

		/////////////////////////////////////////////////////////////////
		// Recent color list
		vPos.x = mpFPreviousColor->GetLocalPosition().x + mpFPreviousColor->GetSize().x + mfUIPadding;
		vPos.x /= 2;
		vPos.x -= mfRecentColorsSize / 2;
		vPos.y += mpFPreviousColor->GetSize().y + mfUIPadding;

		tColorListIt itRecent = mlstRecentColors.begin();
		for (; itRecent != mlstRecentColors.end(); ++itRecent)
		{
			cColor color = *itRecent;

			cWidgetFrame* pRecent = mpSet->CreateWidgetFrame(vPos, mfRecentColorsSize, true, mpWindow);
			pRecent->AddCallback(eGuiMessage_MouseDown, this, kGuiCallback(RecentColor_OnMouseDown));
			pRecent->AddCallback(eGuiMessage_OnDraw, this, kGuiCallback(RecentColor_OnDraw));
			pRecent->SetBackGroundColor(color);
			pRecent->SetBackGroundGfx(mpGfxBG);
			pRecent->SetUserData(&*itRecent);

			pRecent->SetDrawBackground(true);
			pRecent->SetBackgroundZ(0.1f);

			vPos.y += pRecent->GetSize().y + (mfUIPadding * 0.5f);
		}

		//////////////////////////////////////////////////////////////////////////////
		// Init Color map and slider texture
		const float fColorBoxSize = vPos.y - mpFCurrentColor->GetLocalPosition().y;
		vPos.x = mpFPreviousColor->GetLocalPosition().x + mpFPreviousColor->GetSize().x + mfUIPadding;
		vPos.y = mpFCurrentColor->GetLocalPosition().y;

		cGuiGfxElement* pImg = NULL;

		pImg = mpSet->GetGui()->CreateGfxTexture(mpColorBoxTexture, false, eGuiMaterial_Diffuse);
		mpImgColorBox = mpSet->CreateWidgetImage("", vPos, fColorBoxSize, eGuiMaterial_Diffuse, false, mpWindow);
		mpImgColorBox->AddCallback(eGuiMessage_MouseDown, this, kGuiCallback(Img_OnMouseDown));
		mpImgColorBox->AddCallback(eGuiMessage_MouseDown, this, kGuiCallback(ColorBox_OnMouseMove));
		mpImgColorBox->AddCallback(eGuiMessage_MouseUp, this, kGuiCallback(Img_OnMouseUp));
		mpImgColorBox->AddCallback(eGuiMessage_MouseMove, this, kGuiCallback(ColorBox_OnMouseMove));
		mpImgColorBox->AddCallback(eGuiMessage_OnDraw, this, kGuiCallback(ColorBox_OnDraw));
		mpImgColorBox->SetImage(pImg);
		
		vPos.x += mpImgColorBox->GetSize().x + mfUIPadding;

		//////////////////////////////////////
		const cVector2f vSlidersSize = cVector2f(mfSlidersWidth, mpImgColorBox->GetSize().y);

		pImg = mpSet->GetGui()->CreateGfxFilledRect(cColor(1,1), eGuiMaterial_Diffuse);
		pImg->AddTexture(mpColorSliderTexture, cVector2f(1,0), cVector2f(1,1), cVector2f(0,1), cVector2f(0,0));
		pImg->SetDestroyTexture(false);
		mpImgColorSlider = mpSet->CreateWidgetImage("", vPos, vSlidersSize, eGuiMaterial_Diffuse, false, mpWindow);
		mpImgColorSlider->SetUserData((void*)kGuiCallback(ColorSlider_OnMouseMove));
		mpImgColorSlider->AddCallback(eGuiMessage_MouseDown, this, kGuiCallback(Img_OnMouseDown));
		mpImgColorSlider->AddCallback(eGuiMessage_MouseDown, this, kGuiCallback(Slider_OnMouseMove));
		mpImgColorSlider->AddCallback(eGuiMessage_MouseUp, this, kGuiCallback(Img_OnMouseUp));
		mpImgColorSlider->AddCallback(eGuiMessage_MouseMove, this, kGuiCallback(Slider_OnMouseMove));
		mpImgColorSlider->AddCallback(eGuiMessage_OnDraw, this, kGuiCallback(ColorSlider_OnDraw));
		mpImgColorSlider->SetImage(pImg);
		vPos.x += mpImgColorSlider->GetSize().x + mfUIPadding;

		// Create alpha slider
		{
			unsigned char vByteArray[256 * 4];
			for (int i = 0; i < 256; ++i)
			{
				float t = float(i) / 255.0f;

				vByteArray[i * 4 + 0] = 255;
				vByteArray[i * 4 + 1] = 255;
				vByteArray[i * 4 + 2] = 255;
				vByteArray[i * 4 + 3] = FloatColorToUChar(t);
			}

			iTexture* pAlphaSliderTexture = mpGraphics->GetLowLevel()->CreateTexture("AlphaSlider", eTextureType_1D, eTextureUsage_Normal);
			pAlphaSliderTexture->CreateFromRawData(cVector3l(256,0,0), ePixelFormat_RGBA, vByteArray);

			pImg = mpSet->GetGui()->CreateGfxFilledRect(cColor(1,1), eGuiMaterial_Alpha);
			pImg->AddTexture(pAlphaSliderTexture, cVector2f(1,0), cVector2f(1,1), cVector2f(0,1), cVector2f(0,0));
			pImg->SetDestroyTexture(true);
		}

		mpAlphaCheckerTex =
			mpGraphics->GetTextureCreator()->CreateCheckerTexture("ColorPickerAlphaChecker",
				(int)vSlidersSize.x, (int)vSlidersSize.y, 5 * (int)mfUIScale,
				cColor(0.75f, 1.0f),
				cColor(0.55f, 1.0f));

		mpGfxAlphaChecker = mpSet->GetGui()->CreateGfxTexture(mpAlphaCheckerTex, false, eGuiMaterial_Diffuse);
		mpImgAlphaSliderBG = mpSet->CreateWidgetImage("", vPos, vSlidersSize, eGuiMaterial_Diffuse, false, mpWindow);
		mpImgAlphaSliderBG->SetImage(mpGfxAlphaChecker);

		vPos.z += 1;

		mpImgAlphaSlider = mpSet->CreateWidgetImage("", vPos, vSlidersSize, eGuiMaterial_Alpha, false, mpWindow);
		mpImgAlphaSlider->SetUserData((void*)kGuiCallback(AlphaSlider_OnMouseMove));
		mpImgAlphaSlider->AddCallback(eGuiMessage_MouseDown, this, kGuiCallback(Img_OnMouseDown));
		mpImgAlphaSlider->AddCallback(eGuiMessage_MouseDown, this, kGuiCallback(Slider_OnMouseMove));
		mpImgAlphaSlider->AddCallback(eGuiMessage_MouseUp, this, kGuiCallback(Img_OnMouseUp));
		mpImgAlphaSlider->AddCallback(eGuiMessage_MouseMove, this, kGuiCallback(Slider_OnMouseMove));
		mpImgAlphaSlider->AddCallback(eGuiMessage_OnDraw, this, kGuiCallback(AlphaSlider_OnDraw));

		mpImgAlphaSlider->SetImage(pImg);

		vPos.x += mpImgAlphaSlider->GetSize().x + mfUIPadding;
		
		/////////////////////////////////////////////////////////////////////////////
		// Create Group
		cWidgetGroup* pGroup = mpSet->CreateWidgetGroup(0, 0, _W("Values"), mpWindow);
		cVector3f vGroupPos = vPos;
		cVector2f vGroupSize;
		vGroupSize.y = mpImgAlphaSlider->GetSize().y;

		pGroup->SetPosition(vGroupPos);
		pGroup->SetSize(vGroupSize);

		vPos.x = mfUIPadding;
		vPos.y = mfUIPadding;

		///////////////////////////////
		// Init HSB and RGB inputs
		CreateHSBInputs(pGroup, vPos);
		vPos.y += mfUIPadding;
		CreateRGBInputs(pGroup, vPos);

		float fCharW = mpSkin->GetFont(eGuiSkinFont_Default)->mpFont->GetLength(mvInputFontSize, _W("X:"));

		// Init Alpha input 
		{
			mpCBAlpha = mpSet->CreateWidgetCheckBox(vPos, -1, _W("A"), pGroup);
			mpCBAlpha->SetDefaultFontSize(mvInputFontSize);
			mpCBAlpha->AddCallback(eGuiMessage_CheckChange, this, kGuiCallback(Alpha_Toggle));
		
			vPos.x = mvInputFontSize.y + fCharW + (mfUIPadding);

			mpInpAlpha = mpSet->CreateWidgetTextBox(-1, mfInputWidth, _W(""), mpCBAlpha, eWidgetTextBoxInputType_Numeric, 0.1f);
			mpInpAlpha->SetPosition(	cVector3f(vPos.x,
										0 + (mpCBAlpha->GetSize().y - mpInpAlpha->GetSize().y),
										vPos.z));
			mpInpAlpha->SetDefaultFontSize(mvInputFontSize);
			mpInpAlpha->SetLowerBound(true, 0.0f);
			mpInpAlpha->SetUpperBound(true, 1.0f);
			mpInpAlpha->SetDecimals(3);
			mpInpAlpha->AddCallback(eGuiMessage_TextBoxEnter, this, kGuiCallback(Alpha_InputValueEnter));
			mbAlphaValueUpdated = true;

			mpSet->AddToTabOrder(mpInpAlpha);
		}

		vPos.y += mpInpAlpha->GetSize().y + mfUIPadding;
		vPos.x = mfUIPadding;

		// Init Hexcode input
		{
			cWidgetLabel* pLabel = mpSet->CreateWidgetLabel(vPos, 0, _W("Hex"), pGroup);
			pLabel->SetDefaultFontSize(mvInputFontSize);
			pLabel->SetAutogenerateSize(true);
			vPos.x = mpCBAlpha->GetLocalPosition().x + mvInputFontSize.y + fCharW + (mfUIPadding);

			mpInpHexRGBA = mpSet->CreateWidgetTextBox(vPos, mfInputWidth, _W(""), pGroup);
			mpInpHexRGBA->SetDefaultFontSize(mvInputFontSize);
			mpInpHexRGBA->SetMaxTextLength(8);
			mpInpHexRGBA->AddCallback(eGuiMessage_TextChange, this, kGuiCallback(HexInput_OnChangeText));
			mpInpHexRGBA->AddCallback(eGuiMessage_TextBoxEnter, this, kGuiCallback(HexInput_OnEnter));
			mpInpHexRGBA->SetLegalCharCodeLimitEnabled(false);
			mpSet->AddToTabOrder(mpInpHexRGBA);
			vPos.x = mfUIPadding;
			vPos.y += mpInpHexRGBA->GetSize().y+ (mfUIPadding*0.25f);

			pLabel = mpSet->CreateWidgetLabel(vPos, 0, _W("Vec"), pGroup);
			pLabel->SetDefaultFontSize(mvInputFontSize);
			pLabel->SetAutogenerateSize(true);
			vPos.x = mpInpHexRGBA->GetLocalPosition().x;

			mpInpVecRGBA = mpSet->CreateWidgetTextBox(vPos, mfInputWidth, _W(""), pGroup);
			mpInpVecRGBA->AddCallback(eGuiMessage_TextBoxEnter, this, kGuiCallback(VecInput_OnEnter));
			mpInpVecRGBA->SetDefaultFontSize(mvInputFontSize);
			mpSet->AddToTabOrder(mpInpVecRGBA);
			//mpInpVecRGBA->SetLegalCharCodeLimitEnabled(true);
		}

		//////////////////////////////////////////
		// Resize Group & Window
		vGroupSize = pGroup->GetSize();
		vGroupSize.x = mpInpVecRGBA->GetLocalPosition().x + mpInpVecRGBA->GetSize().x + mfUIPadding;
		pGroup->SetSize(vGroupSize);

		cVector2f vWinSize = mpWindow->GetSize();
		vWinSize.x = pGroup->GetLocalPosition().x + pGroup->GetSize().x + mfUIPadding;
		vWinSize.y = pGroup->GetLocalPosition().y + pGroup->GetSize().y + fStartY;
		mpWindow->SetSize(vWinSize);

		//////////////////////////////////////////
		// Add Final Buttons
		for(int i=0; i<3; ++i)
		{
			mvButtons[i] = mpSet->CreateWidgetButton(	0,
														-1,
														_W(""), 
														pGroup);

			mvButtons[i]->AddCallback(eGuiMessage_ButtonPressed, this, kGuiCallback(Button_Pressed));
		}

		mvButtons[0]->SetEnabled(false);
		mvButtons[0]->SetVisible(false);
		mvButtons[0]->SetPosition(vPos);
		mvButtons[0]->SetSize(23);

		/////////////////////////////////////

		float fButtonsCenter = pGroup->GetSize().x / 2;
		cVector2f vButtonSize;
		vButtonSize.x = fButtonsCenter - (mfUIPadding * 1.5f);
		vButtonSize.y = pGroup->GetSize().y - (mpInpVecRGBA->GetLocalPosition().y + mpInpVecRGBA->GetSize().y + (mfUIPadding * 2));

		vPos.x = mfUIPadding;
		vPos.y = mpInpVecRGBA->GetLocalPosition().y + mpInpVecRGBA->GetSize().y + mfUIPadding;

		mvButtons[1]->SetText(_W("OK"));
		mvButtons[1]->SetPosition(vPos);
		mvButtons[1]->SetSize(vButtonSize);

		vPos.x = fButtonsCenter + (mfUIPadding * 0.5f);
		mvButtons[2]->SetText(_W("Cancel"));
		mvButtons[2]->SetPosition(vPos);
		mvButtons[2]->SetSize(vButtonSize);

		////////////////////////////////////////////////////////////////////
		// Set GUI to initial state
		mvPickerModeSwitches[0]->SetChecked(true, false);
		mpCurrentMode = static_cast<iGraphicPickerMode*>(mvPickerModeSwitches[0]->GetUserData());

		mpCBAlpha->SetChecked(true, false);
		mpInpAlpha->SetEnabled(true);

		mfAlpha = mColor.a;
		mbAlphaValueUpdated = true;

		UpdateRGBInputs(true);
		UpdateColorRGB(true);

		mpCurrentMode->RebuildSlider();
		mpCurrentMode->RebuildBox();
		mpCurrentMode->UpdateMarkers();;
	}

	//-------------------------------------------------------------------------------

	void cGuiPopUpColorPicker::AcceptPickedColor()
	{
		///////////////////////////////////////////////////////////////
		// Compare old color to new and set up stuff if different
		if((mColor == mpFPreviousColor->GetBackGroundColor()) == false)
		{
			if(mpDestColor)
				*mpDestColor = mColor;

			RestorePreviewToOldColor();

			RunCallback(mpCallbackObject, mpCallback, NULL, cGuiMessageData(), true);
			
			AddRecentColor(mColor);
		}
	}

	void cGuiPopUpColorPicker::RestorePreviewToOldColor()
	{
		//////////////////////////////////////////////////////////////////////////////////////////////
		// Restore the old color in the update, as a preview color might have been propagated
		cColor col = GetOldColor();
		cGuiMessageData data;
		data.mpData = &col;

		RunCallback(mpUpdateCallbackObject, mpUpdateCallback, NULL, data, false);
	}

	//-------------------------------------------------------------------------------

	void cGuiPopUpColorPicker::UpdateHSBInputs(bool abForce)
	{
		for (size_t i = 0; i < mvHSBInputs.size(); ++i)
		{
			if (abForce == false && mvHSBValueUpdated[i] == false) continue;

			mvHSBInputs[i]->SetNumericValue(mvHSB.v[i]);
			mvHSBValueUpdated[i] = false;
		}
	}

	//-------------------------------------------------------------------------------

	void cGuiPopUpColorPicker::UpdateRGBInputs(bool abForce)
	{
		///////////////////////////////
		// Update RGB
		for (size_t i = 0; i < mvRGBInputs.size(); ++i)
		{
			if (abForce == false && mvRGBValueUpdated[i] == false) continue;

			float fValue = mColor.v[i];

			mvRGBInputs[i]->SetNumericValue(fValue);
			mvRGBValueUpdated[i] = false;
		}

		///////////////////////////////
		// Update alpha
		if (abForce || mbAlphaValueUpdated)
		{
			mpInpAlpha->SetNumericValue(mColor.a);
			mbAlphaValueUpdated = false;
		}
	}

	//-------------------------------------------------------------------------------

	void cGuiPopUpColorPicker::UpdateColor(bool abForce)
	{
		////////////////////////////////////////////////////
		// Apply alpha if active
		bool bAlphaActive = mpCBAlpha->IsChecked();
		mColor.a = bAlphaActive ? mfAlpha : 1.0f;

		cColor displayColor = GetDisplayColor(mColor);
		if (mbShowTransPreview == false)
			displayColor.a = 1.0f;

		cColor currentDisplay = mpFCurrentColor->GetBackGroundColor();

		if (abForce == false &&
			currentDisplay.r == displayColor.r &&
			currentDisplay.g == displayColor.g &&
			currentDisplay.b == displayColor.b &&
			currentDisplay.a == displayColor.a)
		{
			return;
		}
		
		/////////////////////////////////////////////////////
		// Color has changed, GUI needs update
		mpFCurrentColor->SetBackGroundColor(displayColor);

		cColor hexColor = mColor;
		hexColor.r = cMath::Clamp(hexColor.r, 0.0f, 1.0f);
		hexColor.g = cMath::Clamp(hexColor.g, 0.0f, 1.0f);
		hexColor.b = cMath::Clamp(hexColor.b, 0.0f, 1.0f);
		hexColor.a = cMath::Clamp(hexColor.a, 0.0f, 1.0f);

		tString sHex = cColor::ToHex(hexColor);
		mpInpHexRGBA->SetText(cString::To16Char(sHex));
		
		const bool bValidHex =
			cMath::Abs(hexColor.r - mColor.r) < kEpsilonf &&
			cMath::Abs(hexColor.g - mColor.g) < kEpsilonf &&
			cMath::Abs(hexColor.b - mColor.b) < kEpsilonf;

		mpInpHexRGBA->SetEnabled(bValidHex);

		mpInpVecRGBA->SetText(GetVecRGBAString(mColor));

		cGuiMessageData data;
		data.mpData = &mColor;
		RunCallback(mpUpdateCallbackObject, mpUpdateCallback, NULL, data, false);

		mfOldAlpha = mColor.a;
	}

	void cGuiPopUpColorPicker::UpdateColorHSB(bool abForce)
	{
		cMath::HSBToRGBHelper(mvHSB, mColor);
		UpdateRGBInputs(true);

		UpdateColor(abForce);
	}

	void cGuiPopUpColorPicker::UpdateColorRGB(bool abForce)
	{
		cMath::RGBToHSBHelper(mColor, mvHSB);
		if(mvHSB.x==-1) mvHSB.x = 0; // -1 means undefined, just set some value.

		UpdateHSBInputs(true);

		UpdateColor(abForce);
	}

	//-------------------------------------------------------------------------------

	void cGuiPopUpColorPicker::AddRecentColor(const cColor& aX)
	{
		mlstRecentColors.remove(aX);
		mlstRecentColors.push_front(aX);

		UpdateRecentColorList();
	}

	//-------------------------------------------------------------------------------

	void cGuiPopUpColorPicker::UpdateRecentColorList()
	{
		while (mlstRecentColors.size() > mlRecentColorNum)
			mlstRecentColors.pop_back();

		while (mlstRecentColors.size() < mlRecentColorNum)
			mlstRecentColors.push_back(cColor(0, 1));
	}

	//-------------------------------------------------------------------------------

	void cGuiPopUpColorPicker::DrawSplitColorPreview(cWidgetFrame* apFrame)
	{
		cVector3f vPos = apFrame->GetGlobalPosition();
		cVector2f vSize = apFrame->GetSize();

		vPos.z += apFrame->GetBackgroundZ() - 0.1f;

		cColor colAlpha = apFrame->GetBackGroundColor();

		cColor colSolid = colAlpha;
		colSolid.a = 1.0f;

		// Draw checker with trasnparent color on top
		mpSet->DrawGfx(mpGfxBGPattern, vPos, vSize);
		vPos.z += 0.1f;
		mpSet->DrawGfx(mpGfxBG,	vPos,vSize,colAlpha,eGuiMaterial_Alpha);
		
		const float fDiagonal = sqrt(vSize.x * vSize.x + vSize.y * vSize.y);
		const float fRgbWidth = fDiagonal + 2.0f;
		const float fRgbHeight = cMath::Max(vSize.x, vSize.y) + 2.0f;

		vSize = cVector2f(fRgbWidth, fRgbHeight);

		// Custom bottom left pivot in bottom left of the screen
		vPos = vPos + cVector3f(0, vSize.y - fRgbHeight, 0.02f);

		mpSet->DrawGfx(mpGfxBG, vPos, vSize, colSolid, eGuiMaterial_Alpha, cMath::ToRad(-45.0f), true, cVector3f(0, fRgbHeight, 0));
	}

	//-------------------------------------------------------------------------------

	tWString cGuiPopUpColorPicker::GetVecRGBAString(const cColor& aColor)
	{
		tWString sVecRGBA;

		for (int i = 0; i < 4; ++i)
		{
			if (i > 0) sVecRGBA += _W(",");
			sVecRGBA += cString::ToStringW(aColor.v[i], 3, true);
		}

		return sVecRGBA;
	}
	//-------------------------------------------------------------------------------

};




