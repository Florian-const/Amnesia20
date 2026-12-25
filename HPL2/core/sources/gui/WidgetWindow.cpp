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

#include "gui/WidgetWindow.h"

#include "system/LowLevelSystem.h"

#include "math/Math.h"

#include "gui/Gui.h"
#include "gui/GuiSkin.h"
#include "gui/GuiSet.h"
#include "gui/GuiGfxElement.h"

#include "gui/WidgetButton.h"

#include "resources/Resources.h"
#include "resources/FontManager.h"

namespace hpl {

	//////////////////////////////////////////////////////////////////////////
	// CONSTRUCTORS
	//////////////////////////////////////////////////////////////////////////

	//-----------------------------------------------------------------------

	cWidgetWindow::cWidgetWindow(cGuiSet* apSet, cGuiSkin* apSkin, tWidgetWindowButtonFlag alFlags) : iWidget(eWidgetType_Window, apSet, apSkin)
	{
		mpPrevAttention = NULL;
		mvRelMousePos = 0;
		mbMoving = false;
		mbStatic = false;
		mbFocused = false;
		mbCloseButtonDisablesWindow = true;
		mbCloseOnEscapeKey = false;
		mlFlags = alFlags;

		mbDrawLabel = true;
		mvLabelTextCustomOffset = 0;

		cVector3f vAtt = mpSkin->GetAttribute(eGuiSkinAttribute_WindowCrossHoverSetColor);
		mWindowCrossHoverSetColor = cColor(vAtt.x, vAtt.y, vAtt.z, 1.0f);

		SetGlobalKeyPressListener(true);

		for (int i = 0; i < 1; ++i) mvButtons[i] = NULL;

		LoadGraphics();
	}

	//-----------------------------------------------------------------------

	cWidgetWindow::~cWidgetWindow()
	{
		mpSet->RemoveWindow(this);

		if (mpSet->IsDestroyingSet() == false)
		{
			for (int i = 0; i < 1; ++i) if (mvButtons[i]) mpSet->DestroyWidget(mvButtons[i]);
		}
	}

	//-----------------------------------------------------------------------

	//////////////////////////////////////////////////////////////////////////
	// PUBLIC METHODS
	//////////////////////////////////////////////////////////////////////////

	//-----------------------------------------------------------------------

	void cWidgetWindow::SetStatic(bool abX)
	{
		mbStatic = abX;

		if (mbStatic == false)
		{
			mbMoving = false;
		}
	}

	//-----------------------------------------------------------------------

	void cWidgetWindow::SetDrawLabel(bool abX)
	{
		mbDrawLabel = abX;
	}

	//-----------------------------------------------------------------------

	cVector2f cWidgetWindow::GetDefaultLabelFontSize()
	{
		if (!mpLabelFont) return -1;
		return mpLabelFont->mvSize;
	}

	//-----------------------------------------------------------------------

	cVector3f cWidgetWindow::GetCloseButtonLocalPosition()
	{
		if (mvButtons[0])
			return mvButtons[0]->GetLocalPosition();
		else
			return -1;
	}
	cVector2f cWidgetWindow::GetCloseButtonSize()
	{
		if (mvButtons[0])
			return mvButtons[0]->GetSize();
		else
			return -1;
	}

	//-----------------------------------------------------------------------

	cRect2f cWidgetWindow::GetLabelRect(bool abGlobal)
	{
		cRect2f rect;

		const float fScale = mpSkin->GetScale();

		// We need to scale these for calculations
		const float fCornerLX = mvGfxCorners[0]->GetActiveSize().x * fScale;
		const float fCornerRX = mvGfxCorners[1]->GetActiveSize().x * fScale;
		const float fCornerY = mvGfxCorners[0]->GetActiveSize().y * fScale;

		rect.x = fCornerLX;
		rect.y = fCornerY;
		rect.w = mvSize.x - (fCornerLX + fCornerRX);
		rect.h = mpLabelFont->mvSize.y + mvLabelTextOffset.y * 2.0f;

		if (abGlobal)
		{
			rect.x += GetGlobalPosition().x;
			rect.y += GetGlobalPosition().y;
		}

		return rect;
	}

	//-----------------------------------------------------------------------

	//////////////////////////////////////////////////////////////////////////
	// PROTECTED METHODS
	//////////////////////////////////////////////////////////////////////////


	//-----------------------------------------------------------------------

	bool cWidgetWindow::ButtonPressed(iWidget* apWidget, const cGuiMessageData& aData)
	{	
		int i;
		for(i=0; i<1; ++i) if(mvButtons[i] == apWidget) break;

		///////////////////////
		// Close Button
		if(i == 0) 
		{

			switch (aData.mMessage)
			{
				case eGuiMessage_ButtonPressed:
				{
					ProcessMessage(eGuiMessage_WindowClose, cGuiMessageData());

					if (mbCloseButtonDisablesWindow)
					{
						SetEnabled(false);
						SetVisible(false);
						if (mpSet->GetAttentionWidget() == this) mpSet->SetAttentionWidget(NULL);
					}

					break;
				}
				case eGuiMessage_MouseEnter: case eGuiMessage_MouseLeave:
				{
					if (cWidgetButton* pButton = static_cast<cWidgetButton*>(apWidget))
					{
						if (cGuiGfxElement* pImg = pButton->GetImage())
							pImg->SetColor(aData.mMessage == eGuiMessage_MouseEnter ? mWindowCrossHoverSetColor : cColor(1.0f));
					}
					break;
				}
			}
		}
		
		return true;
	}
	kGuiCallbackDeclaredFuncEnd(cWidgetWindow,ButtonPressed)

	//-----------------------------------------------------------------------

	void cWidgetWindow::OnInit()
	{
		if(mlFlags & eWidgetWindowButtonFlag_ButtonClose)
		{
			mvButtons[0] = mpSet->CreateWidgetButton(0,0,_W(""), this);
			
			const cVector2f vButtonSize = mfButtonSize;
			mvButtons[0]->SetSize(vButtonSize);
			
			if (mpGfxButtonCross)
			{
				mpGfxButtonCross->SetActiveSize(vButtonSize * (2.0f/3.0f));
				mvButtons[0]->SetImage(mpGfxButtonCross, true);
			}
			else
			{
				mvButtons[0]->SetText(_W("X"));
				mvButtons[0]->SetDefaultFontSize(mvDefaultFontSize);
			}

			mvButtons[0]->AddCallback(eGuiMessage_ButtonPressed,this,kGuiCallback(ButtonPressed));
			mvButtons[0]->AddCallback(eGuiMessage_MouseEnter,this,kGuiCallback(ButtonPressed));
			mvButtons[0]->AddCallback(eGuiMessage_MouseLeave,this,kGuiCallback(ButtonPressed));

			OnChangeSize();
		}
	}

	//-----------------------------------------------------------------------

	void cWidgetWindow::OnLoadGraphics()
	{
		mpGfxBackground = mpSkin->GetGfx(eGuiSkinGfx_WindowBackground);

		mpGfxLabel = mpSkin->GetGfx(eGuiSkinGfx_WindowLabel);

		mvGfxBorders[0] = mpSkin->GetGfx(eGuiSkinGfx_WindowBorderRight);
		mvGfxBorders[1] = mpSkin->GetGfx(eGuiSkinGfx_WindowBorderLeft);
		mvGfxBorders[2] = mpSkin->GetGfx(eGuiSkinGfx_WindowBorderUp);
		mvGfxBorders[3] = mpSkin->GetGfx(eGuiSkinGfx_WindowBorderDown);

		mvGfxCorners[0] = mpSkin->GetGfx(eGuiSkinGfx_WindowCornerLU);
		mvGfxCorners[1] = mpSkin->GetGfx(eGuiSkinGfx_WindowCornerRU);
		mvGfxCorners[2] = mpSkin->GetGfx(eGuiSkinGfx_WindowCornerRD);
		mvGfxCorners[3] = mpSkin->GetGfx(eGuiSkinGfx_WindowCornerLD);

		mpLabelFont = mpSkin->GetFont(eGuiSkinFont_WindowLabel);

		mvLabelTextOffset = mpSkin->GetAttribute(eGuiSkinAttribute_WindowLabelTextOffset);

		cGuiGfxElement* pImg = hplNew(cGuiGfxElement, (*mpSkin->GetGfx(eGuiSkinGfx_WindowButtonCross)));
		mpGfxButtonCross = pImg;

		mfButtonSize = mpSkin->GetAttribute(eGuiSkinAttribute_WindowButtonSize).x;

		mbDrawBordersOutside = (mpSkin->GetAttribute(eGuiSkinAttribute_WindowBordersOutside).x==1);
	}

	//-----------------------------------------------------------------------

	void cWidgetWindow::OnAttachChild(iWidget* apChild)
	{
		if(apChild->GetType()==eWidgetType_MainMenu)
		{
			////////////////////////////////
			// Calc label size
			cVector2f vLabelSize;
			vLabelSize.x = mvSize.x - (mvGfxCorners[0]->GetActiveSize().x + mvGfxCorners[1]->GetActiveSize().x);
			vLabelSize.y = mpLabelFont->mvSize.y + mvLabelTextOffset.y*2;

			apChild->SetPosition(cVector3f(0, vLabelSize.y + (3 * mpSkin->GetScale()), 0.1f));
		}
	}

	//-----------------------------------------------------------------------

	void cWidgetWindow::OnChangeSize()
	{
		if (mvButtons[0])
		{
			const cRect2f labelRect = GetLabelRect(false);

			const float fPadding = mfButtonSize * (1.0f / 6.0f);

			float fButtonSize = mfButtonSize;
			fButtonSize = cMath::Min(fButtonSize, labelRect.h - fPadding * 2.0f);
			fButtonSize = cMath::Max(fButtonSize, 1.0f);

			cVector3f vButtonPos;
			vButtonPos.x = labelRect.x + labelRect.w - fButtonSize - fPadding;
			vButtonPos.y = labelRect.y + (labelRect.h - fButtonSize) * 0.5f;
			vButtonPos.z = 0.2f;

			mvButtons[0]->SetPosition(vButtonPos);
			mvButtons[0]->SetSize(cVector2f(fButtonSize));

			if (mpGfxButtonCross)
				mpGfxButtonCross->SetActiveSize(cVector2f(fButtonSize * (2.0f / 3.0f)));
		}
	}

	//-----------------------------------------------------------------------

	void cWidgetWindow::OnDraw(float afTimeStep, cGuiClipRegion *apClipRegion)
	{

		////////////////////////////////
		// Calc label size
		cVector2f vLabelSize;
		vLabelSize.x = mvSize.x - (mvGfxCorners[0]->GetActiveSize().x + mvGfxCorners[1]->GetActiveSize().x);
		vLabelSize.y = mpLabelFont->mvSize.y + mvLabelTextOffset.y*2;

		////////////////////////////////
		// Label
		const cRect2f labelRect = GetLabelRect(false);

		if (mbDrawLabel)
		{
			cColor col = mbFocused ? cColor(1, 1) : cColor(0.6f, 0.3f);
			mpSet->DrawGfx(mpGfxLabel, GetGlobalPosition() + cVector3f(labelRect.x, labelRect.y, 0.2f),cVector2f(labelRect.w, labelRect.h), col);
		}

		////////////////////////////////
		// Label text
		DrawSkinText( msText, eGuiSkinFont_WindowLabel, GetGlobalPosition() + cVector3f(
				labelRect.x + mvLabelTextOffset.x + mvLabelTextCustomOffset.x,
				labelRect.y + mvLabelTextOffset.y + mvLabelTextCustomOffset.y, 0.4f ) );

		////////////////////////////////
		// Borders and background
		DrawBordersAndCorners(	mpGfxBackground, mvGfxBorders, mvGfxCorners, GetGlobalPosition(), mvSize, mbDrawBordersOutside);
	}

	//-----------------------------------------------------------------------
	
	bool cWidgetWindow::OnMouseMove(const cGuiMessageData& aData)
	{
		if(mbMoving) SetGlobalPosition(mvRelMousePos + cVector3f(aData.mvPos.x, aData.mvPos.y,0));
		return true;
	}

	//-----------------------------------------------------------------------

	bool cWidgetWindow::OnMouseDown(const cGuiMessageData& aData)
	{
		if(mbStatic) return false;

		////////////////////////////////
		// Calculate label rectangle
		cRect2f labelRect = GetLabelRect(true);
		
		////////////////////////////////
		// Check for collision
		if (cMath::CheckPointInRectIntersection(aData.mvPos, labelRect) && aData.mlVal & eGuiMouseButton_Left)
		{
			mbMoving = true;
			mpPrevAttention = mpSet->GetAttentionWidget();
			mpSet->SetAttentionWidget(this);
			mvRelMousePos = GetPosRelativeToMouse(aData);
			mvRelMousePos.z = GetGlobalPosition().z;
		}
		
		return true;
	}

	//-----------------------------------------------------------------------

	bool cWidgetWindow::OnMouseUp(const cGuiMessageData& aData)
	{
		if(aData.mlVal & eGuiMouseButton_Left)
		{
			if(mbMoving)
			{
				mpSet->SetAttentionWidget(mpPrevAttention);
				mpSet->SetFocusedWidget(this);
				mbMoving = false;
			}
		}
		
		return true;
	}

	//-----------------------------------------------------------------------

	bool cWidgetWindow::OnMouseEnter(const cGuiMessageData& aData)
	{
		return false;
	}
	
	//-----------------------------------------------------------------------
	
	bool cWidgetWindow::OnMouseLeave(const cGuiMessageData& aData)
	{
		cVector3f vLastGlobal = GetGlobalPosition();
		
		if(mbMoving)
		{
			SetGlobalPosition(mvRelMousePos + cVector3f(aData.mvPos.x, aData.mvPos.y,0));

			//Check so that mouse is not outside of clip area.
			if(PointIsInside(aData.mvPos, false)==false)
			{
				SetGlobalPosition(vLastGlobal);
				mbMoving = false;
			}
		}
		
		return false;
	}

	//-----------------------------------------------------------------------

	bool cWidgetWindow::OnKeyPress(const cGuiMessageData& aData)
	{
		if(mbFocused==false || mbCloseOnEscapeKey==false)
			return false;

		if(aData.mKeyPress.mKey==eKey_Escape && aData.mKeyPress.mlModifier==eKeyModifier_None)
			return ProcessMessage(eGuiMessage_WindowClose, aData);

		return false;
	}

	//-----------------------------------------------------------------------

	bool cWidgetWindow::OnGotFocus(const cGuiMessageData& aData)
	{
		OnChildGotFocus(NULL, aData);
		return true;
	}

	//-----------------------------------------------------------------------

	bool cWidgetWindow::OnLostFocus(const cGuiMessageData& aData)
	{
		if(mbMoving)
			return true;

		OnChildLostFocus(NULL, aData);

		return true;
	}

	//-----------------------------------------------------------------------

	void cWidgetWindow::OnChildGotFocus(iWidget* apChild, const cGuiMessageData& aData)
	{
		mpSet->SetWindowOnTop(this);

		mbFocused = true;
	}

	//-----------------------------------------------------------------------

	void cWidgetWindow::OnChildLostFocus(iWidget* apChild, const cGuiMessageData& aData)
	{
		iWidget* pWidget = mpSet->GetFocusedWidget();
		if(pWidget==NULL || IsConnectedTo(pWidget,false)==false && pWidget->IsConnectedTo(this, false)==false)
			mbFocused = false;
	}

	//-----------------------------------------------------------------------


}
