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

#include "LuxHelpFuncs.h"

#include "LuxMapHandler.h"
#include "LuxPlayer.h"
#include "LuxEffectHandler.h"
#include "LuxMap.h"
#include "LuxEntity.h"
#include "LuxInputHandler.h"

//-----------------------------------------------------------------------

cLuxModelCache::cLuxModelCache()
{

}

//-----------------------------------------------------------------------

cLuxModelCache::~cLuxModelCache()
{
	Destroy();
}

//-----------------------------------------------------------------------

void cLuxModelCache::Create()
{
	if(gpBase->mpMapHandler->GetCurrentMap()==NULL) return;

	///////////////////////////////
	// Textures
	cResourceBaseIterator texIt = gpBase->mpEngine->GetResources()->GetTextureManager()->GetResourceBaseIterator();
	while(texIt.HasNext())
	{
		iTexture *pTex = static_cast<iTexture*>(texIt.Next());
        pTex->IncUserCount();
		mlstTextureCache.push_back(pTex);
	}

	///////////////////////////////
	// Meshes and animations
	cLuxEntityIterator entIt = gpBase->mpMapHandler->GetCurrentMap()->GetEntityIterator();
	while(entIt.HasNext())
	{
		iLuxEntity *pEntity = entIt.Next();

		//Add mesh to list and increase user count.
		if(pEntity->GetMeshEntity())
		{
			cMeshEntity *pMeshEntity = pEntity->GetMeshEntity();
			cMesh *pMesh = pEntity->GetMeshEntity()->GetMesh();

			pMesh->IncUserCount();
			mlstMeshCache.push_back(pMesh);

			for(int i=0; i<pMeshEntity->GetAnimationStateNum(); ++i)
			{
				cAnimationState *pAnimState =pMeshEntity->GetAnimationState(i);
				if(pAnimState->DataIsInMeshFile()) continue; //Data will be saved with mesh!

				cAnimation *pAnim = pAnimState->GetAnimation();

				pAnim->IncUserCount();
				mlstAnimationCache.push_back(pAnim);
			}
		}
	}
}
//-----------------------------------------------------------------------

void cLuxModelCache::Destroy()
{
	for(std::list<cMesh*>::iterator it = mlstMeshCache.begin(); it != mlstMeshCache.end(); ++it)
	{
		gpBase->mpEngine->GetResources()->GetMeshManager()->Destroy(*it);
	}
    
	for(std::list<cAnimation*>::iterator it = mlstAnimationCache.begin(); it != mlstAnimationCache.end(); ++it)
	{
		gpBase->mpEngine->GetResources()->GetAnimationManager()->Destroy(*it);
	}

	for(std::list<iTexture*>::iterator it = mlstTextureCache.begin(); it != mlstTextureCache.end(); ++it)
	{
		gpBase->mpEngine->GetResources()->GetTextureManager()->Destroy(*it);
	}

	mlstMeshCache.clear();
	mlstAnimationCache.clear();
	mlstTextureCache.clear();
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// CONSTRUCTORS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

cLuxHelpFuncs::cLuxHelpFuncs() : iLuxUpdateable("LuxHelpFuncs")
{
	mpSet = gpBase->mpEngine->GetGui()->CreateSet("DirectToScree", NULL);
	mpSet->SetActive(false);
	mpSet->SetVirtualSize(gpBase->mvHudVirtualSize,-1000, 1000, gpBase->mvHudVirtualOffset);

	mpLowLevelGfx = gpBase->mpEngine->GetGraphics()->GetLowLevel();

	mpFontDefault = NULL;

	mfTextDuration_StartTime = gpBase->mpMenuCfg->GetFloat("General", "TextDuration_StartTime",0);
	mfTextDuration_MinTime = gpBase->mpMenuCfg->GetFloat("General", "TextDuration_MinTime",0);
	mfTextDuration_CharTime = gpBase->mpMenuCfg->GetFloat("General", "TextDuration_CharTime",0);

	mpBlurProgram[0] = NULL;
	mpBlurProgram[1] = NULL;
	mpScreenTexture = NULL;
	mpScreenGfx = NULL;
	mpScreenBlurTexture = NULL;
	mpScreenBlurGfx = NULL;

	Reset();
}

//-----------------------------------------------------------------------

cLuxHelpFuncs::~cLuxHelpFuncs()
{
	DestroyScreenCaptures();

	if (mpBlurProgram[0]) gpBase->mpEngine->GetGraphics()->DestroyGpuProgram(mpBlurProgram[0]);
	if (mpBlurProgram[1]) gpBase->mpEngine->GetGraphics()->DestroyGpuProgram(mpBlurProgram[1]);

	mpBlurProgram[0] = NULL;
	mpBlurProgram[1] = NULL;
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// PUBLIC METHODS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

void cLuxHelpFuncs::LoadFonts()
{
	mpFontDefault = LoadFont("game_default.fnt");
}

//-----------------------------------------------------------------------

bool cLuxHelpFuncs::PlayGuiSoundData(const tString& asName,eSoundEntryType aDestType, bool abAllowReverb, float afVolMul, eSoundEntityType aSoundType, bool abSkipPreviousRandom,
									cLuxSoundExtraData *apOutputData)
{
	if(asName=="") return false;

	cSoundHandler *pSoundHandler = gpBase->mpEngine->GetSound()->GetSoundHandler();
	cResources *pResources = gpBase->mpEngine->GetResources();
	
	cSoundEntityData *pSoundData = pResources->GetSoundEntityManager()->CreateSoundEntity(asName);
	if(pSoundData == NULL) return false;
	
	tString sSoundName = pSoundData->GetRandomSoundName(aSoundType, abSkipPreviousRandom);
	const bool bReverberate = (abAllowReverb && pSoundData->GetReverberate());

	cSoundEntry *pSound = pSoundHandler->PlayGui(sSoundName, bReverberate, false, pSoundData->GetVolume()*afVolMul,
		pSoundData->GetMinDistance(), pSoundData->GetMaxDistance(), cVector3f(0,0,1),aDestType);

	if(apOutputData)
	{
		apOutputData->mfMinDistance = pSoundData->GetMinDistance();
		apOutputData->mfMaxDistance = pSoundData->GetMaxDistance();
		apOutputData->mfVolume = pSoundData->GetVolume();
		apOutputData->mpSoundEntry = pSound;
	}

	return true;
}

//-----------------------------------------------------------------------

void cLuxHelpFuncs::DrawSetToScreen(bool abClearScreen, const cColor& aCol, cGuiSet* apSet)
{
	///////////////////////////
	// Clear screen
	if(abClearScreen)
	{
		mpLowLevelGfx->SetClearColor(aCol);
        mpLowLevelGfx->ClearFrameBuffer(eClearFrameBufferFlag_Color);		
	}

	///////////////////////////
	// Draw set
	cGuiSet* pSet = mpSet;
	if(apSet!=NULL)
		pSet = apSet;
		
	pSet->Render(NULL);
	pSet->ClearRenderObjects();
	
	mpLowLevelGfx->FlushRendering();
	mpLowLevelGfx->SwapBuffers();
}

//-----------------------------------------------------------------------

void cLuxHelpFuncs::CleanupData()
{
	//Destroy particle systems and sounds that are not in use.
	gpBase->mpEngine->GetResources()->GetSoundManager()->DestroyUnused(20);
	gpBase->mpEngine->GetResources()->GetParticleManager()->DestroyUnused(10);

}

//-----------------------------------------------------------------------

tWString cLuxHelpFuncs::ParseString(const tWString& asInput)
{
	tWString sOutput=_W("");
	tWString sCommand =_W("");
	bool bParseVar = false;

    for(size_t i=0; i<asInput.size(); ++i)
	{
		wchar_t lChar = asInput[i];
		
		////////////////////////
		// Parse variable
		if(bParseVar)
		{
			// Add character to command
			if( (lChar >= 'a' && lChar <= 'z') || (lChar >= 'A' && lChar <= 'Z') )
			{
				sCommand += lChar;
			}
			//Parse command
			else
			{
				sOutput += ParseStringCommand(sCommand);
				sOutput += lChar;
				bParseVar = false;
			}

		}
		////////////////////////
		// Normal parsing
		else
		{
			if(lChar == '$')
			{
                bParseVar = true;
				sCommand = _W("");
			}
			else
			{
				sOutput += lChar;
			}
		}
	}

	return sOutput;
}

//-----------------------------------------------------------------------

void cLuxHelpFuncs::ParseStringWithInputGfx(const tWString& asInput, tWString& asOutText, std::vector<cTextInlineGfx>& avOutGfx)
{
	asOutText = _W("");
	avOutGfx.clear();

	tWString sCommand = _W("");
	bool bParseVar = false;

	for (size_t i = 0; i < asInput.size(); ++i)
	{
		wchar_t lChar = asInput[i];

		if (bParseVar)
		{
			if ((lChar >= 'a' && lChar <= 'z') || (lChar >= 'A' && lChar <= 'Z'))
			{
				sCommand += lChar;
			}
			else
			{
				ParseStringCommandWithInputGfx(sCommand, asOutText, avOutGfx);
				asOutText += lChar;
				bParseVar = false;
			}
		}
		else
		{
			if (lChar == '$')
			{
				bParseVar = true;
				sCommand = _W("");
			}
			else
			{
				asOutText += lChar;
			}
		}
	}

	if (bParseVar)
	{
		ParseStringCommandWithInputGfx(sCommand, asOutText, avOutGfx);
	}
}

void cLuxHelpFuncs::ParseStringCommandWithInputGfx(const tWString& asCommand, tWString& asOutText, std::vector<cTextInlineGfx>& avOutGfx)
{
	tWString sPrefix = cString::SubW(asCommand, 0, 3);

	///////////////
	// But[Action]
	if (sPrefix == _W("But"))
	{
		tString sAction = cString::To8Char(cString::SubW(asCommand, 3));

		cAction* pAction = gpBase->mpEngine->GetInput()->GetAction(sAction);
		if (pAction == NULL || pAction->GetSubActionNum() == 0)
		{
			Error("String parser could not find action '%s' invalid!\n", sAction.c_str());
			asOutText += _W("BADACTION");
			return;
		}

		///////////////
		// Get the appropriate action, and button gfx
		tString sType = "";
		tString sName = "";

		bool bWantGamepad = gpBase->mpInputHandler->IsGamepadPresent() && gpBase->mpInputHandler->GetLastUserInputType() == eUserInputType_Gamepad;
		bool bFoundPreferredInput = false;

		if (pAction->GetSubActionNum() > 0)
		{
			iSubAction* pSubAction = pAction->GetSubAction(0);
			sType = pSubAction->GetInputType();
			sName = pSubAction->GetInputName();

			for (size_t i = 0; i < pAction->GetSubActionNum(); ++i)
			{
				iSubAction* pSubAction = pAction->GetSubAction(i);

				tString sCandidateType = pSubAction->GetInputType();
				tString sCandidateName = pSubAction->GetInputName();

				bool bGamepadInput = (cString::GetFirstStringPos(sCandidateType, "Gamepad") != -1);

				if ((bWantGamepad && bGamepadInput) || (!bWantGamepad && !bGamepadInput))
				{
					sType = sCandidateType;
					sName = sCandidateName;
					bFoundPreferredInput = true;
					break;
				}
			}
		}

		//////////////////////////////
		// Gamepad Buttons
		if (sType == "GamepadButton")
		{
			eGamepadButton button = iGamepad::StringToButton(sName);
			cGuiGfxElement* pIcon = gpBase->mpInputHandler->GetGamepadButtonIcon(button);

			if (pIcon)
			{
				asOutText += _W("{gfx}");
				avOutGfx.push_back(pIcon);
			}
			else
			{
				asOutText += kTranslate("ButtonNames", sName);
			}
		}
		else if (sType == "GamepadHat")
		{
			eGamepadHatState state = iGamepad::StringToHatState(sName);
			cGuiGfxElement* pIcon = gpBase->mpInputHandler->GetGamepadHatIcon(state);

			if (pIcon)
			{
				asOutText += _W("{gfx}");
				avOutGfx.push_back(pIcon);
			}
			else
			{
				asOutText += kTranslate("ButtonNames", sName);
			}
		}
		else if (sType == "GamepadAxis")
		{
			eGamepadAxis axis = eGamepadAxis_LastEnum;
			eGamepadAxisRange range = eGamepadAxisRange_Positive;

			if (sName == "LeftTrigger" || cString::GetFirstStringPos(sName, "LeftTrigger") != -1)
				axis = eGamepadAxis_LeftTrigger;
			else if (sName == "RightTrigger" || cString::GetFirstStringPos(sName, "RightTrigger") != -1)
				axis = eGamepadAxis_RightTrigger;

			if (axis != eGamepadAxis_LastEnum)
			{
				cGuiGfxElement* pIcon = gpBase->mpInputHandler->GetGamepadAxisIcon(axis, range);

				if (pIcon)
				{
					asOutText += _W("{gfx}");
					avOutGfx.push_back(pIcon);
				}
				else
				{
					asOutText += kTranslate("ButtonNames", sName);
				}
			}
			else
			{
				asOutText += kTranslate("ButtonNames", sName);
			}
		}
		else

		//////////////////////////////
		// Mouse Buttons
		if (sType == "MouseButton")
		{
			eMouseButton mouseButton = gpBase->mpEngine->GetInput()->GetMouse()->StringToButton(sName);

			if (mouseButton != eMouseButton_LastEnum)
			{
				cGuiGfxElement* pIcon = gpBase->mpInputHandler->GetMouseButtonIcon(mouseButton);

				if (pIcon)
				{
					asOutText += _W("{gfx}");
					avOutGfx.push_back(pIcon);
				}
				else
				{
					asOutText += kTranslate("ButtonNames", sName);
				}
			}
			else
			{
				asOutText += kTranslate("ButtonNames", sName);
			}
		}

		//////////////////////////////
		// Keyboard Buttons
		else if (sType == "Keyboard")
		{
			eKey key = gpBase->mpEngine->GetInput()->GetKeyboard()->StringToKey(sName);

			if (key != eKey_LastEnum)
			{
				cGuiGfxElement* pFallbackIcon = gpBase->mpInputHandler->GetKeyboardButtonIcon(eKey_None);
				cGuiGfxElement* pIcon = gpBase->mpInputHandler->GetKeyboardButtonIcon(key);
				const bool bUsedFallback = (pIcon == pFallbackIcon);

				if (pIcon)
				{
					asOutText += _W("{gfx}");

					if (bUsedFallback)
						avOutGfx.push_back(cTextInlineGfx(pIcon, kTranslate("ButtonNames", sName)));
					else
						avOutGfx.push_back(cTextInlineGfx(pIcon));
				}
				else
				{
					asOutText += kTranslate("ButtonNames", sName);
				}
			}
			else
			{
				asOutText += kTranslate("ButtonNames", sName);
			}
		}

		return;
	}
	//////////////////////////////
	// Special
	else if (asCommand == _W("Rotate"))
	{
		const eGamepadButton vDpadButtons[4] =
		{
			eGamepadButton_DpadUp,
			eGamepadButton_DpadDown,
			eGamepadButton_DpadLeft,
			eGamepadButton_DpadRight
		};

		bool bFoundIcon = false;

		for (int i = 0; i < 4; ++i)
		{
			cGuiGfxElement* pIcon = gpBase->mpInputHandler->GetGamepadButtonIcon(vDpadButtons[i]);

			if (pIcon)
			{
				asOutText += _W("{gfx}");
				avOutGfx.push_back(pIcon);
				bFoundIcon = true;
			}
		}

		if (!bFoundIcon)
		{
			asOutText += kTranslate("Hints", "Dpad");
		}
		return;
	}
	else if (asCommand == _W("Look"))
	{
	bool bWantGamepad = gpBase->mpInputHandler->IsGamepadPresent() &&
	gpBase->mpInputHandler->GetLastUserInputType() == eUserInputType_Gamepad;

		if (bWantGamepad)
		{
			cGuiGfxElement* pIcon = gpBase->mpInputHandler->GetGamepadButtonIcon(eGamepadButton_RightStick);

			if (pIcon)
			{
				asOutText += _W("{gfx}");
				avOutGfx.push_back(pIcon);
			} 
			else
			{
				asOutText += kTranslate("Hints", "Thumbstick");
			}
		}
		else
		{
			cGuiGfxElement* pIcon = gpBase->mpInputHandler->GetMouseButtonIcon(eMouseButton_None);

			if (pIcon)
			{
				asOutText += _W("{gfx}");
				avOutGfx.push_back(pIcon);
			}
			else
			{
				asOutText += kTranslate("Hints", "Mouse");
			}
		}

	return;
	}
	else if (asCommand == _W("Move"))
	{
	bool bWantGamepad = gpBase->mpInputHandler->IsGamepadPresent() &&
		gpBase->mpInputHandler->GetLastUserInputType() == eUserInputType_Gamepad;

	if (bWantGamepad)
	{
		cGuiGfxElement* pIcon = gpBase->mpInputHandler->GetGamepadButtonIcon(eGamepadButton_LeftStick);

		if (pIcon)
		{
			asOutText += _W("{gfx}");
			avOutGfx.push_back(pIcon);
		}
		else
		{
			asOutText += kTranslate("Hints", "Thumbstick");
		}
	}
	else
	{
		tString sMoveButName[4];
		cGuiGfxElement* vMoveIcons[4];
		cGuiGfxElement* pFallbackIcon = gpBase->mpInputHandler->GetKeyboardButtonIcon(eKey_None);

		sMoveButName[0] = gpBase->mpEngine->GetInput()->GetAction("Forward")->GetSubAction(eInputDeviceType_Keyboard)->GetInputName();
		vMoveIcons[0] = gpBase->mpInputHandler->GetKeyboardButtonIcon(gpBase->mpEngine->GetInput()->GetKeyboard()->StringToKey(sMoveButName[0]));

		sMoveButName[1] = gpBase->mpEngine->GetInput()->GetAction("Left")->GetSubAction(eInputDeviceType_Keyboard)->GetInputName();
		vMoveIcons[1] = gpBase->mpInputHandler->GetKeyboardButtonIcon(gpBase->mpEngine->GetInput()->GetKeyboard()->StringToKey(sMoveButName[1]));

		sMoveButName[2] = gpBase->mpEngine->GetInput()->GetAction("Backward")->GetSubAction(eInputDeviceType_Keyboard)->GetInputName();
		vMoveIcons[2] = gpBase->mpInputHandler->GetKeyboardButtonIcon(gpBase->mpEngine->GetInput()->GetKeyboard()->StringToKey(sMoveButName[2]));

		sMoveButName[3] = gpBase->mpEngine->GetInput()->GetAction("Right")->GetSubAction(eInputDeviceType_Keyboard)->GetInputName();
		vMoveIcons[3] = gpBase->mpInputHandler->GetKeyboardButtonIcon(gpBase->mpEngine->GetInput()->GetKeyboard()->StringToKey(sMoveButName[3]));

		for (int i = 0; i < 4; i++)
		{
			if (vMoveIcons[i])
			{
				asOutText += _W("{gfx}");

				if (vMoveIcons[i] == pFallbackIcon)
					avOutGfx.push_back(cTextInlineGfx(vMoveIcons[i], kTranslate("ButtonNames", sMoveButName[i])));
				else											
					avOutGfx.push_back(cTextInlineGfx(vMoveIcons[i]));
			}
			else
			{
				asOutText += kTranslate("ButtonNames", sMoveButName[i]);
			}
		}
	}

	return;
	}

	Error("String parser command prefix '%s' in command '%s' invalid!\n", cString::To8Char(sPrefix).c_str(), cString::To8Char(asCommand).c_str());

	asOutText += _W("BADCOMMAND");
}

//-----------------------------------------------------------------------

float cLuxHelpFuncs::GetStringDuration(const tWString& asStr)
{
	float fTime = mfTextDuration_StartTime + (float)asStr.length() * mfTextDuration_CharTime;
	if(fTime < mfTextDuration_MinTime) fTime = mfTextDuration_MinTime;
	return fTime;
}

//-----------------------------------------------------------------------

void cLuxHelpFuncs::CreateAndBlurScreenCapture(bool abDrawFullHUD)
{
	iLowLevelGraphics* pLowGfx = gpBase->mpEngine->GetGraphics()->GetLowLevel();
	cVector3l vTexSize = pLowGfx->GetScreenSizeInt();
	vTexSize.z = 0;

	mpScreenTexture = gpBase->mpEngine->GetGraphics()->CreateTexture("Screen", eTextureType_Rect, eTextureUsage_RenderTarget);
	mpScreenTexture->CreateFromRawData(vTexSize, ePixelFormat_RGBA, NULL);
	mpScreenTexture->SetWrapSTR(eTextureWrap_ClampToEdge);

	mpScreenBlurTexture = gpBase->mpEngine->GetGraphics()->CreateTexture("ScreenBlur", eTextureType_Rect, eTextureUsage_RenderTarget);
	mpScreenBlurTexture->CreateFromRawData(vTexSize, ePixelFormat_RGBA, NULL);

	mpScreenGfx = gpBase->mpEngine->GetGui()->CreateGfxTexture(mpScreenTexture, false, eGuiMaterial_Diffuse);
	mpScreenBlurGfx = gpBase->mpEngine->GetGui()->CreateGfxTexture(mpScreenBlurTexture, false, eGuiMaterial_Alpha);

	RenderBackgroundScreen(abDrawFullHUD);
	RenderBlurTexture();
}

//-----------------------------------------------------------------------

void cLuxHelpFuncs::DestroyScreenCaptures()
{
	cGui* pGui = gpBase->mpEngine->GetGui();
	cGraphics* pGraphics = gpBase->mpEngine->GetGraphics();

	if (mpScreenGfx) pGui->DestroyGfx(mpScreenGfx);
	if (mpScreenTexture) pGraphics->DestroyTexture(mpScreenTexture);
	if (mpScreenBlurGfx) pGui->DestroyGfx(mpScreenBlurGfx);
	if (mpScreenBlurTexture) pGraphics->DestroyTexture(mpScreenBlurTexture);

	mpScreenGfx = NULL;
	mpScreenTexture = NULL;
	mpScreenBlurTexture = NULL;
	mpScreenBlurGfx = NULL;
}

//-----------------------------------------------------------------------

void cLuxHelpFuncs::RenderBlurTexture()
{
	iLowLevelGraphics* pLowGfx = gpBase->mpEngine->GetGraphics()->GetLowLevel();
	cVector2f vScreenSize = pLowGfx->GetScreenSizeFloat();

	//////////////////////////////
	// Create frame buffers
	iTexture* pTempBlurTexture = gpBase->mpEngine->GetGraphics()->CreateTexture("TempBlur", eTextureType_Rect, eTextureUsage_RenderTarget);
	pTempBlurTexture->CreateFromRawData(cVector3l((int)vScreenSize.x, (int)vScreenSize.y, 0), ePixelFormat_RGBA, NULL);
	pTempBlurTexture->SetWrapSTR(eTextureWrap_ClampToEdge);

	iFrameBuffer* pBlurBuffer[2];
	for (int i = 0; i < 2; ++i)
	{
		pBlurBuffer[i] = gpBase->mpEngine->GetGraphics()->CreateFrameBuffer("MainMenuBlurBuffer" + cString::ToString(i));
		if (i == 0) pBlurBuffer[i]->SetTexture2D(0, pTempBlurTexture);
		else	pBlurBuffer[i]->SetTexture2D(0, mpScreenBlurTexture);

		pBlurBuffer[i]->CompileAndValidate();
	}

	//////////////////////////////
	// Render
	//Set up main states
	pLowGfx->SetBlendActive(false);
	pLowGfx->SetDepthTestActive(false);
	pLowGfx->SetDepthWriteActive(false);

	pLowGfx->SetOrthoProjection(vScreenSize, -1000, 1000);
	pLowGfx->SetIdentityMatrix(eMatrix_ModelView);

	//Copy screen to screen texture
	pLowGfx->CopyFrameBufferToTexure(mpScreenTexture, 0, pLowGfx->GetScreenSizeInt(), 0);

	RenderBlur(mpScreenTexture, pTempBlurTexture, pBlurBuffer);

	for (int i = 0; i < 6; ++i)
		RenderBlur(mpScreenBlurTexture, pTempBlurTexture, pBlurBuffer);

	///////////////////////
	// Exit

	//Render states
	pLowGfx->SetTexture(0, NULL);
	pLowGfx->SetCurrentFrameBuffer(NULL);
	pLowGfx->SetDepthTestActive(true);

	//Flush the rendering
	pLowGfx->FlushRendering();
	pLowGfx->WaitAndFinishRendering();

	//Destroy data
	gpBase->mpEngine->GetGraphics()->DestroyTexture(pTempBlurTexture);
	for (int i = 0; i < 2; ++i)
	{
		gpBase->mpEngine->GetGraphics()->DestroyFrameBuffer(pBlurBuffer[i]);
	}
}

//-----------------------------------------------------------------------

void cLuxHelpFuncs::RenderBlur(iTexture* apInputTexture, iTexture* apTempTexture, iFrameBuffer** apBlurBuffers)
{
	InitBlurPrograms();

	iLowLevelGraphics* pLowGfx = gpBase->mpEngine->GetGraphics()->GetLowLevel();

	cVector2f vInputSize((float)apInputTexture->GetSize().x, (float)apInputTexture->GetSize().y);
	cVector2f vBlurSize((float)apTempTexture->GetSize().x,(float)apTempTexture->GetSize().y);

	pLowGfx->SetBlendActive(false);
	pLowGfx->SetDepthTestActive(false);
	pLowGfx->SetDepthWriteActive(false);

	pLowGfx->SetOrthoProjection(vBlurSize, -1000, 1000);
	pLowGfx->SetIdentityMatrix(eMatrix_ModelView);

	mpBlurProgram[0]->Bind();
	pLowGfx->SetCurrentFrameBuffer(apBlurBuffers[0]);
	pLowGfx->SetTexture(0, apInputTexture);
	pLowGfx->DrawQuad(0, vBlurSize, cVector2f(0, vInputSize.y), cVector2f(vInputSize.x, 0), cColor(1, 1));
	mpBlurProgram[0]->UnBind();

	mpBlurProgram[1]->Bind();
	pLowGfx->SetCurrentFrameBuffer(apBlurBuffers[1]);
	pLowGfx->SetTexture(0, apTempTexture);
	pLowGfx->DrawQuad(0, vBlurSize, cVector2f(0, vBlurSize.y), cVector2f(vBlurSize.x, 0), cColor(1, 1));

	mpBlurProgram[1]->UnBind();
}

//-----------------------------------------------------------------------

void cLuxHelpFuncs::RenderBackgroundScreen(bool abDrawFullHUD)
{
	gpBase->mpMapHandler->GetViewport()->SetVisible(true);
	gpBase->mpGameHudSet->ClearRenderObjects();

	if(abDrawFullHUD==false)
	{
		gpBase->mpPlayer->RunHelperMessage(eUpdateableMessage_OnDraw,0.0001f);
	}
	else
	{
		gpBase->mpPlayer->OnDraw(0.01f);
		gpBase->mpEffectHandler->OnDraw(0.01f);
	}
	
    tFlag lFlags = tSceneRenderFlag_World | tSceneRenderFlag_PostEffects;
	if(abDrawFullHUD) lFlags |= tSceneRenderFlag_Gui;
	
	gpBase->mpEngine->GetScene()->Render(0.0001f, lFlags);
	
	if(abDrawFullHUD==false)
		gpBase->mpGameHudSet->Render(NULL);

	gpBase->mpGameHudSet->ClearRenderObjects();
	gpBase->mpMapHandler->GetViewport()->SetVisible(false);
}

//-----------------------------------------------------------------------

void cLuxHelpFuncs::InitBlurPrograms()
{
	for (int i = 0; i < 2; ++i)
	{
		if (mpBlurProgram[i] == NULL)
		{
			cParserVarContainer vars;
			vars.Add("UseUv");

			if (i == 0) vars.Add("BlurHorizontal");

			mpBlurProgram[i] = gpBase->mpEngine->GetGraphics()->CreateGpuProgramFromShaders("HelpFuncBlur" + cString::ToString(i), 
				"deferred_base_vtx.glsl", "posteffect_gaussian_blur_frag.glsl", &vars);
		}
	}
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// PRIVATE METHODS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------


tWString cLuxHelpFuncs::ParseStringCommand(const tWString& asCommand)
{
	tWString sPrefix = cString::SubW(asCommand, 0, 3);
	
	////////////////////////////////
	// Button
	if(sPrefix == _W("But") )
	{
		tString sAction = cString::To8Char(cString::SubW(asCommand, 3));

		///////////////////////////
		// Get action
        cAction *pAction = gpBase->mpEngine->GetInput()->GetAction(sAction);
		if(pAction==NULL || pAction->GetSubActionNum()==0)
		{
			Error("String parser could not find action '%s' invalid!\n", sAction.c_str());
			return _W("BADACTION");			
		}

		///////////////////////////
		// Create string from action
		tWString sOutput = _W("");
		for(size_t i=0; i<pAction->GetSubActionNum(); ++i)
		{
			iSubAction *pSubAction = pAction->GetSubAction(i);
			if(i!=0) sOutput += _W(" / ");


			tString sType = pSubAction->GetInputType();
			////////////
			// 
			if(sType == "GamepadButton"
			|| sType == "GamepadAxis"
			|| sType == "GamepadHat")
			{
				tWString sConverted;

				///////////
				// Add a new format containing the gamepad type and button
				sOutput += _W("$");

				//////////
				// Convert the type to wstring and append
				size_t lSize = sType.length() + 1;
				sConverted.resize(lSize);
				std::copy(sType.begin(), sType.end(), sConverted.begin());

				sOutput += cString::SubW(sConverted, 0, (int)lSize-1);
				sOutput += _W(".");

				//////////
				// Convert name to wstring and append
				tString sName = pSubAction->GetInputName();
				lSize = sName.length() + 1;
				sConverted.resize(lSize);
				std::copy(sName.begin(), sName.end(), sConverted.begin());

				sOutput += cString::SubW(sConverted, 0, (int)lSize-1);
				
				//////
				// Enclose it with a $, since "." and " " is used in the names
				sOutput += _W("$");
			}
			else
			{
				sOutput += kTranslate("ButtonNames", pSubAction->GetInputName());
			}
		}


		return sOutput;
	}
	else if(asCommand == _W("Look"))
	{
		tWString sOutput = _W("");
		sOutput += kTranslate("Hints", "Mouse");

		if(gpBase->mpInputHandler->IsGamepadPresent())
		{
			sOutput += +_W(" / ")+kTranslate("Hints", "Thumbstick");
		}
		return sOutput;
	}

	////////////////////////////////
	// Unknown Command
	Error("String parser command prefix '%s' in command '%s' invalid!\n", cString::To8Char(sPrefix).c_str(), cString::To8Char(asCommand).c_str());
	return _W("BADCOMMAND");
}

//-----------------------------------------------------------------------



