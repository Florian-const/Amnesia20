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

#include "gui/WidgetListBox.h"

#include "system/LowLevelSystem.h"

#include "math/Math.h"

#include "gui/Gui.h"
#include "gui/GuiSkin.h"
#include "gui/GuiSet.h"
#include "gui/GuiGfxElement.h"

#include "gui/WidgetSlider.h"
#include "gui/WidgetCheckBox.h"

#include <algorithm>

namespace hpl {

	//////////////////////////////////////////////////////////////////////////
	// CONSTRUCTORS
	//////////////////////////////////////////////////////////////////////////

	//-----------------------------------------------------------------------

	cWidgetListBox::cWidgetListBox(cGuiSet *apSet, cGuiSkin *apSkin) : iWidgetListBoxBase(apSet, apSkin)
	{
		mpCheckBox = apSet->CreateWidgetCheckBox(0, -1, L"", this->GetParent(), "");
		mpCheckBox->SetVisible(false);
		mpCheckBox->SetInputEnabled(false);

		mfRowHeight = -1;
	}

	//-----------------------------------------------------------------------

	cWidgetListBox::~cWidgetListBox()
	{
	}

	//-----------------------------------------------------------------------

	//////////////////////////////////////////////////////////////////////////
	// PUBLIC METHODS
	//////////////////////////////////////////////////////////////////////////

	//-----------------------------------------------------------------------

	void cWidgetListBox::SetItemImage(int lIdx, cGuiGfxElement* apIcon) 
	{
		if (lIdx >= 0 && lIdx < (int)mvItems.size())
		{
			mvItems[lIdx]->SetIcon(apIcon);
		}
	}
	
	//-----------------------------------------------------------------------

	float cWidgetListBox::GetItemRowHeight(int lIdx) const
	{
		cWidgetItem* it = (lIdx >= 0 && lIdx < (int)mvItems.size()) ? mvItems[lIdx] : nullptr;
		if (it && it->GetRowHeightOverride() > 0.f) return it->GetRowHeightOverride();
		return GetRowHeight();
	}

	//-----------------------------------------------------------------------

	//////////////////////////////////////////////////////////////////////////
	// PROTECTED METHODS
	//////////////////////////////////////////////////////////////////////////

	//-----------------------------------------------------------------------

	void cWidgetListBox::DrawItems(float afTimeStep, cGuiClipRegion* apClipRegion)
	{
		////////////////////////
		// Variables
		const float fCheckBoxTextPad = 
			mpCheckBox && mbDrawCheckBoxes ?
			(3.0f + mpCheckBox->GetSize().x + 6.0f) : 
			0.0f;

		////////////////////////
		// Draw
		cVector3f vPosition = GetItemStartPos()+cVector3f(fCheckBoxTextPad,0,mfBackgroundZ+0.1f);

		for(int i=mlFirstItem; i < (int)mvItems.size(); ++i)
		{
			if (i - mlFirstItem >= mlMaxItems) break;
			cWidgetItem* pItem = mvItems[i];
			if(!pItem) continue;

			cVector3f vRowPos = vPosition;
			float fRowHeight = GetItemRowHeight(i);

			////////////////////////
			// Entry
			if(pItem->IsSelectable()==false)
			{
				mpSet->DrawGfx( mpGfxBackground, vPosition - cVector3f(fCheckBoxTextPad,0,0.01f), cVector2f(mvSize.x, fRowHeight), cColor(0.82f,0.81f,0.79f,1));
			}

			////////////////////////
			// Selection
			if (pItem->IsSelected())
			{
				mpSet->DrawGfx(mpGfxSelection, vRowPos - cVector3f(3, 0, 0.01f),
					cVector2f(mvSize.x, fRowHeight));
			}

			////////////////////////
			// Graphic
			float fIconPosOffset = 0.0f;
			if (cGuiGfxElement* pIcon = pItem->GetIcon())
			{
				float fIconSize = fRowHeight;
				mpSet->DrawGfx(pIcon, vRowPos, cVector2f(fIconSize, fIconSize), cColor(1, 1, 1, 1));
				fIconPosOffset = fIconSize + 4.0f;
			}

			////////////////////////
			// Text
			cVector3f vTextPos = vRowPos + cVector3f(fIconPosOffset, 0, 0);
			if (pItem->IsSelected())
			DrawDefaultTextHighlight(pItem->GetText(), vTextPos, eFontAlign_Left);
			else
			DrawDefaultText(pItem->GetText(), vTextPos, eFontAlign_Left);

			////////////////////////
			// Sub-Text
			const tWString& sSubText = pItem->GetSubText();
			if (!sSubText.empty())
			{
				const cVector3f vSubTextPos = vRowPos + cVector3f(fIconPosOffset, 0.55f * GetRowHeight(), 0);
				if (pItem->IsSelected())
				DrawDefaultTextHighlight(sSubText, vSubTextPos, eFontAlign_Left);
				else
				DrawDefaultText(sSubText, vSubTextPos, eFontAlign_Left);

			}

			////////////////////////
			// Check Boxes
			if (mbDrawCheckBoxes && mpCheckBox)
			{
				const bool bChecked = pItem->GetUserValue() > 0;
				if(mpCheckBox->IsChecked() != bChecked)
				{
					mpCheckBox->SetChecked(bChecked);
				}

				cVector2f vCheckBoxSize = mpCheckBox->GetSize();
				cVector3f vCheckBoxPos =
					vRowPos -
					cVector3f(fCheckBoxTextPad, 0, 0) +
					cVector3f(3.0f, 0.5f * (fRowHeight - vCheckBoxSize.y), 0.2f);

				mpCheckBox->SetPosition(vCheckBoxPos);
				mpCheckBox->SetVisible(true);
				mpCheckBox->Draw(afTimeStep, apClipRegion);
				mpCheckBox->SetVisible(false);
			}

			vPosition.y += fRowHeight +2;
		}
	}
	
	//-----------------------------------------------------------------------

}
