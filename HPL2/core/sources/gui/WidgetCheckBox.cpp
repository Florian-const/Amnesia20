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

#include "gui/WidgetCheckBox.h"

#include "system/LowLevelSystem.h"

#include "system/String.h"

#include "math/Math.h"

#include "graphics/FontData.h"

#include "gui/Gui.h"
#include "gui/GuiSkin.h"
#include "gui/GuiSet.h"
#include "gui/GuiGfxElement.h"
#include "gui/WidgetLabel.h"

namespace hpl {

	//////////////////////////////////////////////////////////////////////////
	// CONSTRUCTORS
	//////////////////////////////////////////////////////////////////////////

	//-----------------------------------------------------------------------

	cWidgetCheckBox::cWidgetCheckBox(cGuiSet *apSet, cGuiSkin *apSkin) : iWidget(eWidgetType_CheckBox,apSet, apSkin)
	{
        mbChecked = false;
		mbPressed = false;
		mbEnableInput = true;

		mpLabel = mpSet->CreateWidgetLabel(	0,-1,_W(""), this);
		mpLabel->SetAutogenerateSize(true);

		mvBoxSize = mpLabel->GetDefaultFontSize().y;

		mfCheckBoxLabelPadding = apSkin->GetFont(eGuiSkinFont_Default)->mpFont->GetLength(apSkin->GetFont(eGuiSkinFont_Default)->mvSize, _W("A"));
		
		LoadGraphics();
	}

	//-----------------------------------------------------------------------

	cWidgetCheckBox::~cWidgetCheckBox()
	{
		if(mpSet->IsDestroyingSet()==false)
		{
			mpSet->DestroyWidget(mpLabel);
		}
	}

	//-----------------------------------------------------------------------

	//////////////////////////////////////////////////////////////////////////
	// PUBLIC METHODS
	//////////////////////////////////////////////////////////////////////////

	//-----------------------------------------------------------------------
	
	void cWidgetCheckBox::SetChecked(bool abX, bool abGenCallback)
	{
		if(mbChecked == abX) return;

		mbChecked = abX;
        
		if(abGenCallback) {
			ProcessMessage(eGuiMessage_CheckChange, cGuiMessageData(mbChecked));
		}
	}
	
	//-----------------------------------------------------------------------

	void cWidgetCheckBox::SetDefaultFontColor(const cColor& aColor)
	{
		iWidget::SetDefaultFontColor(aColor);

		mpLabel->SetDefaultFontColor(aColor);
	}

	//-----------------------------------------------------------------------

	void cWidgetCheckBox::SetDefaultFontSize(const cVector2f& avSize)
	{
		iWidget::SetDefaultFontSize(avSize);

		mpLabel->SetDefaultFontSize(avSize);
		UpdateLabel();
	}

	//-----------------------------------------------------------------------

	void cWidgetCheckBox::SetDefaultFontType(iFontData* apFont)
	{
		iWidget::SetDefaultFontType(apFont);

		mpLabel->SetDefaultFontType(apFont);
		UpdateLabel();
	}

	//-----------------------------------------------------------------------

	//////////////////////////////////////////////////////////////////////////
	// PROTECTED METHODS
	//////////////////////////////////////////////////////////////////////////

	//-----------------------------------------------------------------------

	bool cWidgetCheckBox::Label_MouseDown(iWidget *apWidget, const cGuiMessageData& aData)
	{
		if((aData.mlVal&eGuiMouseButton_Left)==0 && (aData.mlVal&eGuiMouseButton_Right)==0)
			return false;

		if(mbEnabled)
			ProcessMessage(eGuiMessage_MouseDown,aData);
		return true;
	}
	kGuiCallbackDeclaredFuncEnd(cWidgetCheckBox, Label_MouseDown);

	//-----------------------------------------------------------------------

	bool cWidgetCheckBox::Label_MouseUp(iWidget *apWidget, const cGuiMessageData& aData)
	{
		if((aData.mlVal&eGuiMouseButton_Left)==0 && (aData.mlVal&eGuiMouseButton_Right)==0)
			return false;

		if(mbEnabled)
			ProcessMessage(eGuiMessage_MouseUp,aData);
		return true;
	}
	kGuiCallbackDeclaredFuncEnd(cWidgetCheckBox, Label_MouseUp);

	//-----------------------------------------------------------------------

	void cWidgetCheckBox::UpdateLabel()
	{
		mpLabel->SetText(msText);
		UpdateLabelLayout();
	}

	//-----------------------------------------------------------------------

	void cWidgetCheckBox::OnInit()
	{
		mpLabel->AddCallback(eGuiMessage_MouseDown, this, kGuiCallback(Label_MouseDown));
		mpLabel->AddCallback(eGuiMessage_MouseUp, this, kGuiCallback(Label_MouseUp));

		UpdateLabel();
	}

	//-----------------------------------------------------------------------

	void cWidgetCheckBox::OnLoadGraphics()
	{
		mvGfxBox[1][0] = mpSkin->GetGfx(eGuiSkinGfx_CheckBoxEnabledUnchecked);
		mvGfxBox[1][1] = mpSkin->GetGfx(eGuiSkinGfx_CheckBoxEnabledChecked);
		mvGfxBox[0][0] = mpSkin->GetGfx(eGuiSkinGfx_CheckBoxDisabledUnchecked);
		mvGfxBox[0][1] = mpSkin->GetGfx(eGuiSkinGfx_CheckBoxDisabledChecked);
	}
	
	//-----------------------------------------------------------------------

	void cWidgetCheckBox::OnChangeSize()
	{
		UpdateLabelLayout();
	}

	//-----------------------------------------------------------------------

	void cWidgetCheckBox::OnChangeText()
	{
		UpdateLabel();
	}

	//-----------------------------------------------------------------------

	void cWidgetCheckBox::OnDraw(float afTimeStep, cGuiClipRegion *apClipRegion)
	{
		const cVector2f vBoxSize = mvBoxSize;
		mpSet->DrawGfx(mvGfxBox[IsEnabled()][mbChecked],GetGlobalPosition() + cVector3f(0, (mvSize.y - vBoxSize.y) * 0.5f, 0),vBoxSize);
	}

	//-----------------------------------------------------------------------
	
	bool cWidgetCheckBox::OnMouseMove(const cGuiMessageData& aData)
	{
		return true;
	}

	//-----------------------------------------------------------------------

	bool cWidgetCheckBox::OnMouseDown(const cGuiMessageData& aData)
	{
		if (!mbEnableInput) return false;

		if((aData.mlVal&eGuiMouseButton_Left)==0)
			return false;

		mbPressed = true;
		return true;
	}

	//-----------------------------------------------------------------------

	bool cWidgetCheckBox::OnMouseUp(const cGuiMessageData& aData)
	{
		if (!mbEnableInput) return false;

		if(mbPressed) SetChecked(!mbChecked);
		
		mbPressed = false;
		return true;
	}

	//-----------------------------------------------------------------------

	bool cWidgetCheckBox::OnMouseEnter(const cGuiMessageData& aData)
	{
		if (!mbEnableInput) return false;

		if (!mpPointerGfx && mbEnabled)
			mpGui->SetSystemCursor(eSystemCursorType_HandPointer);

		return false;
	}
	
	//-----------------------------------------------------------------------
	
	bool cWidgetCheckBox::OnMouseLeave(const cGuiMessageData& aData)
	{
		if (!mbEnableInput) return false;

		mpGui->SetSystemCursor(eSystemCursorType_Normal);

		mbPressed = false;
		return false;
	}

	//-----------------------------------------------------------------------

	bool cWidgetCheckBox::OnUIButtonPress(const cGuiMessageData& aData)
	{
		if (!mbEnableInput) return false;

		if(HasFocus())
		{
			if(aData.mlVal==eUIButton_Primary)
				return OnMouseDown(cGuiMessageData(eGuiMouseButton_Left));
		}
		
		return false;
	}

	bool cWidgetCheckBox::OnUIButtonRelease(const cGuiMessageData& aData)
	{
		if (!mbEnableInput) return false;

		if(HasFocus())
		{
			if(aData.mlVal==eUIButton_Primary)
			return OnMouseUp(cGuiMessageData(eGuiMouseButton_Left));
		}

		return false;
	}

	//-----------------------------------------------------------------------

	void cWidgetCheckBox::UpdateLabelLayout()
	{
		const cVector2f vBoxSize = mvBoxSize;
		const cVector2f vLabelSize = mpLabel->GetSize();

		float fHeight = vBoxSize.y;
		
		if (vLabelSize.y > fHeight)
		{
			fHeight = vLabelSize.y;
		}

		mpLabel->SetPosition(cVector3f(vBoxSize.x + mfCheckBoxLabelPadding,	(fHeight - vLabelSize.y) * 0.5f, 0));

		mvSize.x = vBoxSize.x + mfCheckBoxLabelPadding + vLabelSize.x;
		mvSize.y = fHeight;
	}

	//-----------------------------------------------------------------------

}
