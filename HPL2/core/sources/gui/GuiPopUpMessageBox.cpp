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

#include "gui/GuiPopUpMessageBox.h"

#include "system/LowLevelSystem.h"

#include "math/Math.h"

#include "graphics/FontData.h"

#include "gui/Gui.h"
#include "gui/GuiSkin.h"
#include "gui/GuiSet.h"

#include "gui/WidgetButton.h"
#include "gui/WidgetLabel.h"
#include "gui/WidgetWindow.h"

namespace hpl {

	//////////////////////////////////////////////////////////////////////////
	// CONSTRUCTORS
	//////////////////////////////////////////////////////////////////////////

	//-----------------------------------------------------------------------

	cGuiPopUpMessageBox::cGuiPopUpMessageBox(cGuiSet *apSet,
											const tWString& asLabel, const tWString& asText,
											const tWString& asButton1, const tWString& asButton2,
											void *apCallbackObject, tGuiCallbackFunc apCallback) 
											: iGuiPopUp(apSet, false, 0)
	{
		//////////////////////////
		// Set up variables
		mpCallback = apCallback;
		mpCallbackObject = apCallbackObject;


		cGuiSkinFont *pFont = mpSkin->GetFont(eGuiSkinFont_Default);
		cGuiSkinFont *pLabelFont = mpSkin->GetFont(eGuiSkinFont_WindowLabel);
		
		float fLabelSize = pLabelFont->mpFont->GetLength(pLabelFont->mvSize,asLabel.c_str());
		float fTextSize  = pFont->mpFont->GetLength(pFont->mvSize,asText.c_str());
		
		const float fStartY = pLabelFont->mvSize.y+mfUIPadding;

		cVector2f vButtonSize;
		vButtonSize.y = pFont->mvSize.y * 2.0f;
		vButtonSize.x = 75.0f * mfUIScale;

		cVector2f vWinSize;
		vWinSize.x = cMath::Max(fLabelSize, fTextSize);
		vWinSize.x += mfUIPadding * 2;
		vWinSize.x = cMath::Max(vWinSize.x, (vButtonSize.x*2) + (mfUIPadding*3));
		vWinSize.y = pLabelFont->mvSize.y + pFont->mvSize.y + vButtonSize.y + mfUIPadding;

		cVector2f vVirtSize = mpSet->GetVirtualSize();
		cVector3f vPos = cVector3f(vVirtSize.x/2 - vWinSize.x/2,vVirtSize.y/2- vWinSize.y/2,100);

		//////////////////////////
		// Window
		mpWindow->SetText(asLabel);
		mpWindow->SetPosition(vPos);
		mpWindow->SetSize(vWinSize);
		
		//////////////////////////
		// Label (text)
		mpLabel = mpSet->CreateWidgetLabel(0,-1, asText, mpWindow);
		mpLabel->SetAutogenerateSize(true);
		vPos.x = (vWinSize.x / 2) - (mpLabel->GetSize().x / 2);
		vPos.y = fStartY;
		vPos.z = 1.0f;
		mpLabel->SetPosition(vPos);
		
		vPos.y = mpLabel->GetLocalPosition().y + mpLabel->GetSize().y + mfUIPadding;

		//////////////////////////
		// Buttons
		vButtonSize.x = cMath::Min((vWinSize.x - mfUIPadding * 3) / 2, vButtonSize.x);

		if(asButton2 == _W(""))
		{
			vPos.x = (vWinSize.x / 2) - (vButtonSize.x / 2);

			mvButtons[0] = mpSet->CreateWidgetButton(vPos,vButtonSize,asButton1,mpWindow);
			mvButtons[0]->AddCallback(eGuiMessage_ButtonPressed,this, kGuiCallback(ButtonPress));
			mvButtons[0]->AddCallback(eGuiMessage_UIButtonPress,this, kGuiCallback(GamepadButtonPress));
			mvButtons[0]->SetGlobalUIInputListener(true);

			mvButtons[1] = NULL;
		}
		else
		{
			vPos.x = (vWinSize.x / 2) - ((mfUIPadding / 2) + vButtonSize.x);

			mvButtons[0] = mpSet->CreateWidgetButton(vPos, vButtonSize,asButton1,mpWindow);
			mvButtons[0]->AddCallback(eGuiMessage_ButtonPressed,this, kGuiCallback(ButtonPress));
			mvButtons[0]->AddCallback(eGuiMessage_UIButtonPress,this, kGuiCallback(GamepadButtonPress));
			mvButtons[0]->SetGlobalUIInputListener(true);
			
			vPos.x += vButtonSize.x + mfUIPadding;

			mvButtons[1] = mpSet->CreateWidgetButton(vPos, vButtonSize,asButton2,mpWindow);
			mvButtons[1]->AddCallback(eGuiMessage_ButtonPressed,this, kGuiCallback(ButtonPress));
			mvButtons[1]->AddCallback(eGuiMessage_UIButtonPress,this, kGuiCallback(GamepadButtonPress));
			mvButtons[1]->SetGlobalUIInputListener(true);
			
			mvButtons[0]->SetFocusNavigation(eUIArrow_Right, mvButtons[1]);
			mvButtons[1]->SetFocusNavigation(eUIArrow_Left, mvButtons[0]);

		}

		vWinSize = mpWindow->GetSize();
		vWinSize.y = mvButtons[0]->GetLocalPosition().y + mvButtons[0]->GetSize().y + mfUIPadding;
		mpWindow->SetSize(vWinSize);

		SetUpDefaultFocus(mvButtons[0]);
	}

	//-----------------------------------------------------------------------

	cGuiPopUpMessageBox::~cGuiPopUpMessageBox()
	{
		if(mvButtons[0]) mpSet->DestroyWidget(mvButtons[0]);
		if(mvButtons[1]) mpSet->DestroyWidget(mvButtons[1]);
		if(mpLabel) mpSet->DestroyWidget(mpLabel);
	}

	//-----------------------------------------------------------------------

	//////////////////////////////////////////////////////////////////////////
	// PUBLIC METHODS
	//////////////////////////////////////////////////////////////////////////

	//-----------------------------------------------------------------------
	

	//-----------------------------------------------------------------------


	//////////////////////////////////////////////////////////////////////////
	// PROTECTED METHODS
	//////////////////////////////////////////////////////////////////////////

	//-----------------------------------------------------------------------
	
	bool cGuiPopUpMessageBox::ButtonPress(iWidget* apWidget,const cGuiMessageData& aData)
	{
		int lButton = apWidget == mvButtons[0] ? 0 : 1;

		RunCallback(mpCallbackObject, mpCallback, apWidget, cGuiMessageData(lButton), true);

		SelfDestruct();
		
		return true;
	}
	kGuiCallbackDeclaredFuncEnd(cGuiPopUpMessageBox,ButtonPress)

	
	//-----------------------------------------------------------------------

	bool cGuiPopUpMessageBox::GamepadButtonPress(iWidget* apWidget,const cGuiMessageData& aData)
	{
		if(!(aData.mlVal == eUIButton_Primary || aData.mlVal == eUIButton_Secondary)) return false;

		if(aData.mlVal == eUIButton_Secondary && mvButtons[1]) apWidget = mvButtons[1];

		return ButtonPress(apWidget, aData);
	}
	kGuiCallbackDeclaredFuncEnd(cGuiPopUpMessageBox,GamepadButtonPress)

	
	//-----------------------------------------------------------------------


}
