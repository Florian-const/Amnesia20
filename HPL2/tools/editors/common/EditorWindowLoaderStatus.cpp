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

#include "EditorWindowLoaderStatus.h"

//--------------------------------------------------------------------------

//////////////////////////////////////////////////////////////////
// CONSTRUCTORS
//////////////////////////////////////////////////////////////////

//--------------------------------------------------------------------------

cEditorWindowLoaderStatus::cEditorWindowLoaderStatus(iEditorBase* apEditor) : iEditorWindowPopUp(apEditor, "Loader Status Window")
{
}

//--------------------------------------------------------------------------

cEditorWindowLoaderStatus::~cEditorWindowLoaderStatus()
{
}

//--------------------------------------------------------------------------

//////////////////////////////////////////////////////////////////
// PUBLIC METHODS
//////////////////////////////////////////////////////////////////

//--------------------------------------------------------------------------

void cEditorWindowLoaderStatus::SetCaption(const tWString& asCaption)
{
	if(mpWindow) mpWindow->SetText(asCaption);
}

//--------------------------------------------------------------------------

void cEditorWindowLoaderStatus::SetStatusString(const tWString& asStatus)
{
	if (!mpLabelCurrentStatus)
		return;

	const float fScale = mpEditor->GetUserInterfaceScale();
	const float fPadding = mpEditor->GetUserInterfacePadding();

	const float fWidth = mpWindow->GetSize().x - (fPadding * 2);

	tWStringVec vRows;

	cVector2f vFontSize = mpLabelCurrentStatus->GetDefaultFontSize();
	iFontData* pFont = mpLabelCurrentStatus->GetDefaultFontType();

	pFont->GetWordWrapRows(fWidth, vFontSize.y, vFontSize, asStatus, &vRows);

	const float fLineHeight = vFontSize.y + 2;
	const float fTextHeight = fLineHeight * vRows.size();

	mpLabelCurrentStatus->SetSize(cVector2f(fWidth, fTextHeight));

	mpWindow->SetSize(cVector2f(mpWindow->GetSize().x, 40 * fScale + fTextHeight + fPadding));

	mpLabelCurrentStatus->SetText(asStatus);

	cVector3f vPos = (mpSet->GetVirtualSize() - mpWindow->GetSize()) * 0.5f;

	vPos.z = 100;
	mpWindow->SetPosition(vPos);
}

//--------------------------------------------------------------------------

void cEditorWindowLoaderStatus::Draw()
{
		SetEnabled(true);
		SetVisible(true);

		cGuiClipRegion clipRegion;
		iLowLevelGraphics* pGfx = mpEditor->GetEngine()->GetGraphics()->GetLowLevel();

		iFrameBuffer* pFB = pGfx->GetCurrentFrameBuffer();
		pGfx->SetCurrentFrameBuffer(NULL);
		pGfx->ClearFrameBuffer(eClearFrameBufferFlag_Color);

		mpEditor->GetEngine()->GetScene()->Render(0,0);
		mpSet->DrawAll(0);
		mpSet->Render(NULL);

		pGfx->WaitAndFinishRendering();
		pGfx->SwapBuffers();
		mpEditor->GetEngine()->GetGui()->OnPostBufferSwap();

		SetEnabled(false);
		SetVisible(false);

		pGfx->SetCurrentFrameBuffer(pFB);
}

//--------------------------------------------------------------------------

void cEditorWindowLoaderStatus::Hide()
{
	SetEnabled(false);
	SetVisible(false);
}

//--------------------------------------------------------------------------

//////////////////////////////////////////////////////////////////
// PROTECTED METHODS
//////////////////////////////////////////////////////////////////

//--------------------------------------------------------------------------

void cEditorWindowLoaderStatus::OnInitLayout()
{
	mpBGFrame->SetClipActive(false);
	mpBGFrame->SetSize(0);

	const float fScale = mpEditor->GetUserInterfaceScale();
	const float fPadding = mpEditor->GetUserInterfacePadding();

	mpWindow = mpSet->CreateWidgetWindow(eWidgetWindowButtonFlag_None, 0, cVector2f(320 * fScale, 200 * fScale), _W(""), mpBGFrame);
	mpWindow->SetEscapeKeyClosesWindow(false);

	cVector3f vPos = (mpSet->GetVirtualSize() - mpWindow->GetSize()) * 0.5f;
	vPos.z = 100;
	mpWindow->SetPosition(vPos);

	const float fY = 40 * fScale;

	cVector2f vSize;
	vSize.x = mpWindow->GetSize().x - (fPadding * 2);
	vSize.y = mpWindow->GetSize().y - fY - fPadding;

	mpLabelCurrentStatus = mpSet->CreateWidgetLabel(cVector3f(fPadding, fY, 0.1f), vSize,_W(""), mpWindow);

	mpLabelCurrentStatus->SetWordWrap(true);
}

//--------------------------------------------------------------------------
