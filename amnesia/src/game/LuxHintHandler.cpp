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

#include "LuxHintHandler.h"

#include "LuxHelpFuncs.h"
#include "input/Gamepad.h"
#include "LuxInputHandler.h"

#include <stdarg.h>
#include <stdlib.h>

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// CONSTRUCTORS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

cLuxHintHandler::cLuxHintHandler() : iLuxUpdateable("LuxHintHandler")
{
	mpFont = NULL;	

	mfYPos = gpBase->mpMenuCfg->GetFloat("Hints", "YPos", 40);
	mfStoredYPos = mfYPos;
	mvFontSize = gpBase->mpMenuCfg->GetVector2f("Hints", "FontSize", 15);

	mfTextDurationMul = gpBase->mpMenuCfg->GetFloat("Hints","TextDurationMul",1.5);
	mfTextMaxWidth = gpBase->mpMenuCfg->GetFloat("Hints", "TextMaxWidth", 680);
	mfTextYieldSpeed = gpBase->mpMenuCfg->GetFloat("Hints", "TextYieldSpeed", 5);

	mHintOscill.SetUp(0, 1, 0, 1, 1);
}

//-----------------------------------------------------------------------

cLuxHintHandler::~cLuxHintHandler()
{
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// PUBLIC METHODS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

void cLuxHintHandler::LoadFonts()
{
	tString sFontFile = gpBase->mpMenuCfg->GetString("Hints","DefaultFont","game_hints.fnt");

	mpFont = LoadFont(sFontFile);
	if(mpFont == NULL)
		mpFont = LoadFont("game_hints.fnt");
}

//-----------------------------------------------------------------------

void cLuxHintHandler::OnStart()
{
	
}

//-----------------------------------------------------------------------

void cLuxHintHandler::Reset()
{
	mfAlpha =0;
	mfShowTextCount =0;
	msCurrentText = _W("");
	m_setHintsGiven.clear();
	m_setHintsBlocked.clear();
}

//-----------------------------------------------------------------------

void cLuxHintHandler::LoadUserConfig()
{
	mbActive = gpBase->mpUserConfig->GetBool("Game", "ShowHints", true);
}

//-----------------------------------------------------------------------

void cLuxHintHandler::SaveUserConfig()
{
	gpBase->mpUserConfig->SetBool("Game", "ShowHints", mbActive);
}

//-----------------------------------------------------------------------

void cLuxHintHandler::Update(float afTimeStep)
{
	UpdateHintText(afTimeStep);
}

//-----------------------------------------------------------------------

void cLuxHintHandler::OnDraw(float afFrameTime)
{
	DrawHintText(afFrameTime, gpBase->mpGameHudSet);
}

//-----------------------------------------------------------------------

void cLuxHintHandler::DrawHintText(float afFrameTime, cGuiSet* apGuiSet)
{
	if (mbActive == false || mfAlpha <= 0) return;

	float fX = mHintOscill.val * 0.5f;
	cColor hintCol(1, fX, fX, mfAlpha);

	apGuiSet->DrawFont(mpFont, cVector3f(gpBase->mvHudVirtualCenterSize.x / 2,
		mfYPos,
		20),
		mvFontSize * 1.125f, 
		hintCol, 
		eFontAlign_Center, eGuiMaterial_FontNormal,
		_W(" %ls"), 
		kTranslate("Hints", "HINT:").c_str());

	tWStringVec vRows;
	float fMaxWidth = mfTextMaxWidth;
	float fStartY = mfYPos + mvFontSize.y + 3.0f;
	mpFont->GetWordWrapRows(fMaxWidth, 15, mvFontSize, msCurrentText, &vRows);

	////////////////////////// 
	// Single line
	if (vRows.size() == 1)
	{
		apGuiSet->DrawFontWithGfx(
			mpFont,
			cVector3f(gpBase->mvHudVirtualCenterSize.x / 2, fStartY, 20),
			mvFontSize,
			cColor(1, mfAlpha),
			eFontAlign_Center,
			eGuiMaterial_FontNormal,
			msCurrentText,
			mvHintButtonsGfx);
	}
	////////////////////////// 
	// Multiple lines
	else
	{
		size_t lGfxStart = 0;

		for (size_t i = 0; i < vRows.size(); ++i)
		{
			std::vector<cTextInlineGfx> vRowGfx;

			size_t lPos = 0;
			size_t lRowGfxCount = 0;
			while ((lPos = vRows[i].find(_W("{gfx}"), lPos)) != tWString::npos)
			{
				++lRowGfxCount;
				lPos += 5;
			}

			for (size_t j = 0; j < lRowGfxCount && (lGfxStart + j) < mvHintButtonsGfx.size(); ++j)
			{
				vRowGfx.push_back(mvHintButtonsGfx[lGfxStart + j]);
			}

			// Render individual lines with own gfx's
			apGuiSet->DrawFontWithGfx(
				mpFont,
				cVector3f((gpBase->mvHudVirtualCenterSize.x / 2) - fMaxWidth * 0.5f,
					fStartY + (float)i * (mvFontSize.y + 2.0f),
					20),
				mvFontSize,
				cColor(1, mfAlpha),
				eFontAlign_Left,
				eGuiMaterial_FontNormal,
				vRows[i],
				vRowGfx);

			lGfxStart += lRowGfxCount;
		}
	}
}

void cLuxHintHandler::UpdateHintText(float afTimeStep)
{
	if(mbActive==false) return;

	/////////////////////
	//Text pos
	if(mfAlpha>0)
	{	
		mHintOscill.Update(afTimeStep);

		//Move hints
		float fTargetYPos = 
			mbInsideInventory ? 
			mfStoredYPos * 0.5f : 
			mfStoredYPos;
		float fMoveDeltaY = fTargetYPos - mfStoredYPos;

		mfYPos += (fTargetYPos - mfYPos) * afTimeStep * mfTextYieldSpeed;
	}
	else
	{
		mfYPos = mfStoredYPos;
	}

	/////////////////////
	//Decrease alpha
	if(mfShowTextCount<=0 && mfAlpha>0)
	{
		mfAlpha -= 0.5f * afTimeStep;
		if(mfAlpha <0) mfAlpha =0;
		return;
	}
	/////////////////////
	//Increase alpha
	if(mfShowTextCount > 0)
	{
		mfAlpha += 1.2f * afTimeStep;
		if(mfAlpha >1) mfAlpha =1;

		mfShowTextCount -= afTimeStep;
	}
}

//-----------------------------------------------------------------------

void cLuxHintHandler::SetPlayerInInventory(bool abX)
{
	mbInsideInventory = abX;
}

//-----------------------------------------------------------------------

void cLuxHintHandler::SetActive(bool abX)
{
	mbActive = abX;

	if(mbActive==false)
	{
		mfAlpha =0;
		mfShowTextCount =0;
		msCurrentText = _W("");
	}
}

//-----------------------------------------------------------------------

bool cLuxHintHandler::Add(const tString& asName, const tWString& asMessage, float afTimeShown)
{
	if (asMessage.empty()) return false;
	if (mfShowTextCount > 0) return false;
	if (m_setHintsBlocked.count(asName) > 0) return false;

	tStringSetIt it = m_setHintsGiven.find(asName);
	if (it != m_setHintsGiven.end()) return false;

	m_setHintsGiven.insert(asName);

	gpBase->mpHelpFuncs->ParseStringWithInputGfx(asMessage, msCurrentText, mvHintButtonsGfx);

	mfShowTextCount = afTimeShown <= 0 ?
		gpBase->mpHelpFuncs->GetStringDuration(msCurrentText) * mfTextDurationMul :
		afTimeShown;

	mfAlpha = 0;

	return true;
}

//-----------------------------------------------------------------------

bool cLuxHintHandler::Remove(const tString &asName)
{
	tStringSetIt it = m_setHintsGiven.find(asName);
	if(it == m_setHintsGiven.end()) return false;

    m_setHintsGiven.erase(it);
	return true;
}

//-----------------------------------------------------------------------

void cLuxHintHandler::Block(const tString &asName)
{
	m_setHintsBlocked.insert(asName);
}

void cLuxHintHandler::UnBlock(const tString &asName)
{
	m_setHintsBlocked.erase(asName);
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// PRIVATE METHODS
//////////////////////////////////////////////////////////////////////////



//-----------------------------------------------------------------------