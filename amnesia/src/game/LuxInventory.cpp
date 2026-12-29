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

#include "LuxInventory.h"

#include "LuxPlayer.h"
#include "LuxInputHandler.h"
#include "LuxMapHandler.h"
#include "LuxMap.h"
#include "LuxItemType.h"
#include "LuxEntity.h"
#include "LuxMessageHandler.h"
#include "LuxHintHandler.h"
#include "LuxHelpFuncs.h"
#include "LuxEffectHandler.h"
#include "LuxJournal.h"
#include "LuxGlobalDataHandler.h"


//////////////////////////////////////////////////////////////////////////
// CONSTRUCTORS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

cLuxInventory::cLuxInventory() : iLuxUpdateable("LuxInventory")
{
	///////////////////////////////
	//Get Engine
	mpGui = gpBase->mpEngine->GetGui();
	mpScene = gpBase->mpEngine->GetScene();
	mpGraphics = gpBase->mpEngine->GetGraphics();
	
	///////////////////////////////
	//Setup GUI stuff
	mpGuiSkin = mpGui->CreateSkin("gui_main_menu.skin", gpBase->GetSkinScaleMul());
	mpGuiSet = mpGui->CreateSet("Inventory",mpGuiSkin);
	mpGuiSet->SetFocusDrawCallback(this, kGuiCallback(InventoryDrawFocus));
	AppDeviceWasPlugged(); // Sets up focus draw

	mvScreenSize = gpBase->mpEngine->GetGraphics()->GetLowLevel()->GetScreenSizeFloat();

	mvGuiSetCenterSize = gpBase->mvHudVirtualCenterSize;
	LuxCalcGuiSetScreenOffset(mvGuiSetCenterSize, mvGuiSetSize, mvGuiSetOffset);
	mvGuiSetStartPos = cVector3f(-mvGuiSetOffset.x,-mvGuiSetOffset.y,0);

	mpGuiSet->SetVirtualSize(mvGuiSetSize, -1000,1000, mvGuiSetOffset);
	mpGuiSet->SetActive(false);
	mpGuiSet->SetDrawMouse(false);

	///////////////////////////////
	//Load settings
	mfFadeInTime = gpBase->mpMenuCfg->GetFloat("Inventory","FadeInTime", 1);
	mfFadeOutTime = gpBase->mpMenuCfg->GetFloat("Inventory","FadeOutTime",0.3f);

	mbDifficultyLayoutInitialized = false;
	mbReducedDifficultyLayout = false;

	mfSmoothPlayerOil = 0;

	///////////////////////////////
	// Inventory overlay
	mpInventoryOverlay = NULL;
	mfInventoryOverlayAlpha = 0.0f;

	///////////////////////////////
	//Create Viewport
	mpViewport = mpScene->CreateViewport();
	mpViewport->SetActive(false);
	mpViewport->SetVisible(false);

	mpViewport->AddGuiSet(mpGuiSet);

	///////////////////////////////
	//Add item types
	mvItemTypes.resize(eLuxItemType_LastEnum);

	mvItemTypes[eLuxItemType_Puzzle] = hplNew( cLuxItemType_Puzzle, ());
	mvItemTypes[eLuxItemType_HandObject] = hplNew( cLuxItemType_HandObject, ());
	mvItemTypes[eLuxItemType_Note] = hplNew( cLuxItemType_Note, ());
	mvItemTypes[eLuxItemType_Diary] = hplNew( cLuxItemType_Diary, ());
	mvItemTypes[eLuxItemType_Coins] = hplNew( cLuxItemType_Coins, ());
	mvItemTypes[eLuxItemType_Lantern] = hplNew( cLuxItemType_Lantern, ());
	mvItemTypes[eLuxItemType_Health] = hplNew( cLuxItemType_Health, ());
	mvItemTypes[eLuxItemType_Sanity] = hplNew( cLuxItemType_Sanity, ());
	mvItemTypes[eLuxItemType_LampOil] = hplNew( cLuxItemType_LampOil, ());
	mvItemTypes[eLuxItemType_Tinderbox] = hplNew( cLuxItemType_Tinderbox, ());

	mfPickedUpAt = -1;
	mbPickedObjectMoved = false;

	
	///////////////////////////////
	//Set up variables
	for(int i=0; i<eLuxInventoryFader_LastEnum; ++i)
	{
		mvAlphaFader[i].mfFadeInSpeed = 1.0f;
		mvAlphaFader[i].mfFadeOutSpeed = 1.0f;
	}

	///////////////////////////////
	//Load Data

	/////////////////
	// Sanity frame
	// Corners
	mpFrameSanityCorners[0] = mpGui->CreateGfxImage(gpBase->GetHudFolder() + "inventory_frame_sanity_corner_lu.tga", eGuiMaterial_Alpha);
	mpFrameSanityCorners[1] = mpGui->CreateGfxImage(gpBase->GetHudFolder() + "inventory_frame_sanity_corner_ru.tga", eGuiMaterial_Alpha);
	mpFrameSanityCorners[2] = mpGui->CreateGfxImage(gpBase->GetHudFolder() + "inventory_frame_sanity_corner_rd.tga", eGuiMaterial_Alpha);
	mpFrameSanityCorners[3] = mpGui->CreateGfxImage(gpBase->GetHudFolder() + "inventory_frame_sanity_corner_ld.tga", eGuiMaterial_Alpha);

	// Borders
	mpFrameSanityBorders[0] = mpGui->CreateGfxImage(gpBase->GetHudFolder() + "inventory_frame_sanity_border_u.tga", eGuiMaterial_Alpha);
	mpFrameSanityBorders[1] = mpGui->CreateGfxImage(gpBase->GetHudFolder() + "inventory_frame_sanity_border_r.tga", eGuiMaterial_Alpha);
	mpFrameSanityBorders[2] = mpGui->CreateGfxImage(gpBase->GetHudFolder() + "inventory_frame_sanity_border_d.tga", eGuiMaterial_Alpha);
	mpFrameSanityBorders[3] = mpGui->CreateGfxImage(gpBase->GetHudFolder() + "inventory_frame_sanity_border_l.tga", eGuiMaterial_Alpha);

	/////////////////
	// Health frame
	// Corners
	mpFrameHealthCorners[0] = mpGui->CreateGfxImage(gpBase->GetHudFolder() + "inventory_frame_health_corner_lu.tga", eGuiMaterial_Alpha);
	mpFrameHealthCorners[1] = mpGui->CreateGfxImage(gpBase->GetHudFolder() + "inventory_frame_health_corner_ru.tga", eGuiMaterial_Alpha);
	mpFrameHealthCorners[2] = mpGui->CreateGfxImage(gpBase->GetHudFolder() + "inventory_frame_health_corner_rd.tga", eGuiMaterial_Alpha);
	mpFrameHealthCorners[3] = mpGui->CreateGfxImage(gpBase->GetHudFolder() + "inventory_frame_health_corner_ld.tga", eGuiMaterial_Alpha);

	// Borders
	mpFrameHealthBorders[0] = mpGui->CreateGfxImage(gpBase->GetHudFolder() + "inventory_frame_health_border_u.tga", eGuiMaterial_Alpha);
	mpFrameHealthBorders[1] = mpGui->CreateGfxImage(gpBase->GetHudFolder() + "inventory_frame_health_border_r.tga", eGuiMaterial_Alpha);
	mpFrameHealthBorders[2] = mpGui->CreateGfxImage(gpBase->GetHudFolder() + "inventory_frame_health_border_d.tga", eGuiMaterial_Alpha);
	mpFrameHealthBorders[3] = mpGui->CreateGfxImage(gpBase->GetHudFolder() + "inventory_frame_health_border_l.tga", eGuiMaterial_Alpha);

	//////////////////
	// Generic frame
	// Corners
	mpFrameGenericCorners[0] = mpGui->CreateGfxImage(gpBase->GetHudFolder() + "inventory_frame_generic_corner_lu.tga", eGuiMaterial_Alpha);
	mpFrameGenericCorners[1] = mpGui->CreateGfxImage(gpBase->GetHudFolder() + "inventory_frame_generic_corner_ru.tga", eGuiMaterial_Alpha);
	mpFrameGenericCorners[2] = mpGui->CreateGfxImage(gpBase->GetHudFolder() + "inventory_frame_generic_corner_rd.tga", eGuiMaterial_Alpha);
	mpFrameGenericCorners[3] = mpGui->CreateGfxImage(gpBase->GetHudFolder() + "inventory_frame_generic_corner_ld.tga", eGuiMaterial_Alpha);

	// Borders
	mpFrameGenericBorders[0] = mpGui->CreateGfxImage(gpBase->GetHudFolder() + "inventory_frame_generic_border_u.tga", eGuiMaterial_Alpha);
	mpFrameGenericBorders[1] = mpGui->CreateGfxImage(gpBase->GetHudFolder() + "inventory_frame_generic_border_r.tga", eGuiMaterial_Alpha);
	mpFrameGenericBorders[2] = mpGui->CreateGfxImage(gpBase->GetHudFolder() + "inventory_frame_generic_border_d.tga", eGuiMaterial_Alpha);
	mpFrameGenericBorders[3] = mpGui->CreateGfxImage(gpBase->GetHudFolder() + "inventory_frame_generic_border_l.tga", eGuiMaterial_Alpha);

	mpWhiteGfx = mpGui->CreateGfxFilledRect(cColor(1,1), eGuiMaterial_Alpha);

	mpFontDefault = NULL;
	mpFontHeader = NULL;
	mpFontCounter = NULL;

	mpScript = NULL;
	msScriptFileFullPath = _W("");

	ClearScriptError();

	CreateGui();

	mfTimer = 0;
}

//-----------------------------------------------------------------------

cLuxInventory::~cLuxInventory()
{
	STLDeleteAll(mlstCombineCallbacks);

	STLDeleteAll(mvSlots);
	STLDeleteAll(mvItems);
	STLDeleteAll(mvItemTypes);

	if(mpScript)
	{
		gpBase->mpEngine->GetResources()->GetScriptManager()->Destroy(mpScript);
	}
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// ITEM
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

cLuxInventory_Item::cLuxInventory_Item(const tString& asName, eLuxItemType aType, const tString& asSubType, cLuxInventory *apInventory)
{
	mpInventory = apInventory;

	msName = asName;
	mType = aType;
	msSubType = asSubType;

	mlCount = 1;
	mfAmount = 1;

	mpImage = NULL;
}

cLuxInventory_Item::~cLuxInventory_Item()
{
	if(mpImage){
		mpInventory->mpGui->DestroyGfx(mpImage);
	}

}



//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// SLOT
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

cLuxInventory_Slot::cLuxInventory_Slot(cLuxInventory *apInventory, cWidgetImage* apImage, int alIdx)
{
	mpInventory = apInventory;
	cGui* pGui = mpInventory->mpGui;

	cGuiGfxElement* pGfx = NULL;
	
	if(mpInventory->msLayout_SlotGfx!="" && mpInventory->mbDrawInventorySlot==true)
	{
		pGfx = pGui->CreateGfxImage(mpInventory->msLayout_SlotGfx, eGuiMaterial_Alpha);
	}

	if(pGfx==NULL)
		pGfx = pGui->CreateGfxFilledRect(cColor(1), eGuiMaterial_Alpha);

	pGfx->SetColor(mpInventory->mLayout_SlotColor);

	mpImage = apImage;
	mpImage->SetImage(pGfx);

	if(mpInventory->mvLayout_SlotSize==cVector2f(-1))
		mpInventory->mvLayout_SlotSize = mpImage->GetSize();
	else
		mpImage->SetSize(mpInventory->mvLayout_SlotSize);

	mpImage->AddCallback(eGuiMessage_MouseDown,			this, kGuiCallback(OnMouseDown));
	mpImage->AddCallback(eGuiMessage_MouseEnter,		this, kGuiCallback(OnMouseEnter));
	mpImage->AddCallback(eGuiMessage_MouseLeave,		this, kGuiCallback(OnMouseLeave));
	mpImage->AddCallback(eGuiMessage_OnUpdate,			this, kGuiCallback(OnUpdate));
	mpImage->AddCallback(eGuiMessage_OnDraw,			this, kGuiCallback(OnDraw));
	mpImage->AddCallback(eGuiMessage_GetUINavFocus,		this, kGuiCallback(OnGetUINavFocus));
	mpImage->AddCallback(eGuiMessage_LoseUINavFocus,	this, kGuiCallback(OnLoseUINavFocus));
	mpImage->AddCallback(eGuiMessage_UIButtonPress,		this, kGuiCallback(OnUIButtonPress));

	mpGlowGfx = NULL;

	if(mpInventory->msLayout_SlotMouseOverGfx!="" && mpInventory->mbDrawInventorySlotGlow ==true)
		mpGlowGfx = mpInventory->mpGui->CreateGfxImage(mpInventory->msLayout_SlotMouseOverGfx,eGuiMaterial_Alpha);

	if(mpGlowGfx)
	mpGlowGfx->SetActiveSize(mpImage->GetSize());

	if(mpGlowGfx==NULL)
	{
		mpGlowGfx = pGui->CreateGfxFilledRect(cColor(1), eGuiMaterial_Alpha);
		mpGlowGfx->SetActiveSize(mpInventory->mvLayout_SlotSize);
	}
	mpGlowGfx->SetColor(mpInventory->mLayout_SlotMouseOverColor);

	mlIdx = alIdx;

	mfGlowAlpha = 0;
}

cLuxInventory_Slot::~cLuxInventory_Slot()
{

}

//-----------------------------------------------------------------------

cLuxInventory_Item* cLuxInventory_Slot::GetItem()
{
	if((int)mpInventory->mvItems.size() <= mlIdx) 
		return NULL;
	else
		return mpInventory->mvItems[mlIdx];

}

//-----------------------------------------------------------------------

bool cLuxInventory_Slot::OnMouseDown(iWidget* apWidget, const cGuiMessageData& aData)
{
	if ((aData.mlVal & eGuiMouseButton_Left) == 0)
		return false;

	mpInventory->ActivateItem(GetItem(), mlIdx);
	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxInventory_Slot, OnMouseDown);

//-----------------------------------------------------------------------

bool cLuxInventory_Slot::OnMouseEnter(iWidget* apWidget, const cGuiMessageData& aData)
{
	cLuxInventory_Item *pPickedItem = mpInventory->GetPickedItem();
	cLuxInventory_Item *pItem = GetItem();

	mpInventory->SetCurrentWidget(apWidget);

	if(pItem && mpInventory->mbMessageActive==false)
	{
		///////////////////////////
		//Display combine info
		if(pPickedItem && pPickedItem != pItem)
		{
			tWString sCombine = kTranslate("Inventory", "Combine") + _W(" ") + kTranslate("Inventory",pPickedItem->GetGameNameEntry())  + _W(" ") +
								kTranslate("Inventory", "with") + _W(" ") + kTranslate("Inventory",pItem->GetGameNameEntry()) + _W(".");
			mpInventory->SetDescText(_W(""), sCombine);
		}
		///////////////////////////
		//Display item info
		else
		{
			mpInventory->SetDescTextFromItem(pItem);
		}
	}
	else if(pPickedItem==NULL)
	{
		mpInventory->SetDescText(_W(""), _W(""));
	}
	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxInventory_Slot, OnMouseEnter);

//-----------------------------------------------------------------------

bool cLuxInventory_Slot::OnMouseLeave(iWidget* apWidget, const cGuiMessageData& aData)
{
	if(mpInventory->GetCurrentWidget() == apWidget)
		mpInventory->SetCurrentWidget(NULL);

	cLuxInventory_Item *pItem = GetItem();
	if(pItem==NULL) return true;

	if(mpInventory->GetCurrentWidget() == NULL)
	{
		mpInventory->SetDescText(_W(""), _W(""));
	}
	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxInventory_Slot, OnMouseLeave);

//-----------------------------------------------------------------------

bool cLuxInventory_Slot::OnGetUINavFocus(iWidget* apWidget, const cGuiMessageData& aData)
{
	OnMouseEnter(apWidget, aData);

	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxInventory_Slot, OnGetUINavFocus);

bool cLuxInventory_Slot::OnLoseUINavFocus(iWidget* apWidget, const cGuiMessageData& aData)
{
	OnMouseLeave(apWidget, aData);

	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxInventory_Slot, OnLoseUINavFocus);

//-----------------------------------------------------------------------

bool cLuxInventory_Slot::OnUIButtonPress(iWidget* apWidget, const cGuiMessageData& aData)
{
	if ((aData.mlVal & eUIButton_Primary) == 0)
		return false;

	mpInventory->ActivateItem(GetItem(), mlIdx);

	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxInventory_Slot, OnUIButtonPress);

//-----------------------------------------------------------------------

bool cLuxInventory_Slot::OnUpdate(iWidget* apWidget, const cGuiMessageData& aData)
{
	float fTimeStep = aData.mfVal;

	if (mpInventory->GetCurrentWidget() == mpImage && mpInventory->mbMessageActive == false)
	{
		mfGlowAlpha += fTimeStep * mpInventory->mfSlotMouseOverFadeInMul;
		if(mfGlowAlpha > 1.0f) mfGlowAlpha = 1.0f;
	}
	else
	{
		mfGlowAlpha -= fTimeStep * mpInventory->mfSlotMouseOverFadeOutMul;
		if(mfGlowAlpha < 0.0f) mfGlowAlpha = 0.0f;
	}


	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxInventory_Slot, OnUpdate);

//-----------------------------------------------------------------------

bool cLuxInventory_Slot::OnDraw(iWidget* apWidget, const cGuiMessageData& aData)
{
	float fTimeStep = aData.mfVal;

	const cVector2f &vSize = apWidget->GetSize();

	///////////////////////////////////
	//Glow
	if (mfGlowAlpha > 0)
	{
		cColor cCol = mpInventory->mLayout_SlotMouseOverColor;
		cCol.a = mfGlowAlpha * mpInventory->mfAlpha;

		mpInventory->mpGuiSet->DrawGfx(mpGlowGfx, apWidget->GetGlobalPosition() + mpInventory->mvLayout_SlotMouseOverOffset,
			mpGlowGfx->GetActiveSize(), cCol);
	}

	//////////////////////////////////
	//Item
	cLuxInventory_Item *pItem = GetItem();
	if (pItem && pItem != mpInventory->GetPickedItem() && (mpInventory->mbActive || pItem != mpInventory->mpUsedWorldItem))
	{
		cVector2f vImgSize = mpInventory->GetItemDrawSize(pItem);

		cVector3f vItemPos = apWidget->GetGlobalPosition() + cVector3f((vSize - vImgSize) * 0.5f);
		vItemPos.z += 0.1f;

		mpInventory->mpGuiSet->DrawGfx(	pItem->GetImage(), vItemPos, vImgSize,cColor(1,mpInventory->mfAlpha) );

		/////////////////////////////////////////////////////
		// Draw "outline" - TODO: this looks really bad right now
		if(mfGlowAlpha > 0 && mpInventory->msLayout_SlotMouseOverGfx == "")
		{
			float fMin = mpInventory->mfLayout_SlotPulsatingMin;
			float fAmp = mpInventory->mfLayout_SlotPulsatingAmp;
			float fFreq = mpInventory->mfLayout_SlotPulsatingFreq;

			float fPulseAlpha = fMin + (1.0f-fMin)*(cos(mpInventory->mfTimer*fFreq)*0.5f+0.5f);
			
			for(int i=0; i<2; ++i)
				mpInventory->mpGuiSet->DrawGfx(pItem->GetImage(), vItemPos+cVector3f(0,0,0.1f), vImgSize, cColor(fPulseAlpha*mfGlowAlpha*mpInventory->mfAlpha, 1), eGuiMaterial_Additive);
		}

		///////////////
		//Draw count
		iLuxItemType *pType = mpInventory->mvItemTypes[pItem->GetType()];
		if(pType->HasCount())
		{
			cVector3f vPos = apWidget->GetGlobalPosition() + cVector3f(vSize.x,0,0) + mpInventory->mvLayout_ItemCountOffset;

			mpInventory->mpGuiSet->DrawFont(mpInventory->mpFontCounter, vPos,mpInventory->mvLayout_FontSize_ItemCount,
											cColor(1,mpInventory->mfAlpha),eFontAlign_Center, eGuiMaterial_FontNormal,
											_W("x%d"), pItem->GetCount());
		}
	}
	
	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxInventory_Slot, OnDraw);

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// PUBLIC METHODS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

void cLuxInventory::OnClearFonts()
{

}

void cLuxInventory::LoadFonts()
{
	tString sFontDefaultFile = gpBase->mpMenuCfg->GetString("Inventory","DefaultFont","game_default.fnt");
	mpFontDefault = LoadFont(sFontDefaultFile);

	if(mpFontDefault == NULL)
		mpFontDefault = LoadFont("game_default.fnt");

	tString sFontHeaderFile = gpBase->mpMenuCfg->GetString("Inventory","HeaderFont","game_header.fnt");
	mpFontHeader = LoadFont(sFontHeaderFile);

	if (mpFontHeader == NULL)
		mpFontHeader = LoadFont("game_header.fnt");

	tString sFontCounterFile = gpBase->mpMenuCfg->GetString("Inventory", "CounterFont", "game_default.fnt");
	mpFontCounter = LoadFont(sFontCounterFile);

	if (mpFontCounter == NULL)
		mpFontCounter = LoadFont("game_default.fnt");

}

void cLuxInventory::OnStart()
{
	
}

//-----------------------------------------------------------------------

void cLuxInventory::Reset()
{
	///////////////////////////////
	//Reset variables
	mfAlpha =0;	

	mbActive = false;
	mbDisabled = false;

	mbExitToJournal = false;
	mbEnterFromJournal = false;

	mbMessageActive = false;

	mpEquippedItem = NULL;
	
	ResetSessionVars();

	///////////////////////////////
	//Reset data
	if(mpScript) gpBase->mpEngine->GetResources()->GetScriptManager()->Destroy(mpScript);
	mpScript = NULL;

	STLDeleteAll(mvItems);
	STLDeleteAll(mlstCombineCallbacks);
}

//-----------------------------------------------------------------------

void cLuxInventory::OnGameStart()
{
	LoadScript();
	
	RunScript("OnGameStart()");
}

//-----------------------------------------------------------------------

void cLuxInventory::Update(float afTimeStep)
{
	UpdateInventoryOverlay(afTimeStep);

	/////////////////////////////
	/// Update main alpha
	if(mbActive)
	{
		if(mfAlpha < 1)
		{
			mfAlpha += (1.0f/mfFadeInTime) * afTimeStep;			
			if(mfAlpha > 1)
			{
				mfAlpha =1;
				mbEnterFromJournal = false;
			}
		}
	}
	else
	{
		mfAlpha -= (1.0f/mfFadeOutTime) * afTimeStep;
		if(mfAlpha < 0)
		{
			mfAlpha =0;
			if(mbExitToJournal)
			{
				gpBase->mpJournal->SetOpenedFromInventory(true);
				gpBase->SetContainer("Journal");
			}
			else
			{
				gpBase->SetContainer("Default");
				gpBase->mpInputHandler->ChangeState(eLuxInputState_Game);
			}
		}
	}

	/////////////////////////////
	/// Update misc alpha faders
	for(int i=0; i<eLuxInventoryFader_LastEnum; ++i)
	{
		mvAlphaFader[i].Update(afTimeStep);
	}

	mfTimer += afTimeStep;

	/////////////////////////////
	/// Update old desc text alpha
	if(mfOldDescTextAlpha > 0)
	{
		mfOldDescTextAlpha -= afTimeStep * 2.2f;
		if(mfOldDescTextAlpha < 0)
		{
			mfOldDescTextAlpha =0;
		}
	}

	/////////////////////////////
	/// Update message text life and alpha
	if(mbMessageActive) // mfMessageTextLife>0
	{
		mfMessageTextAlpha += afTimeStep * 3.5f;
		if(mfMessageTextAlpha > 1) mfMessageTextAlpha =1;

		//mfMessageTextLife -= afTimeStep;
	}
	if(mbMessageActive==false && mfMessageTextAlpha > 0) // mfMessageTextLife <=0
	{
		mfMessageTextAlpha -= afTimeStep * 1.5f;
		if(mfMessageTextAlpha < 0) mfMessageTextAlpha =0;
	}
	


	/////////////////////////////
	/// Update image widget alpha
	for(size_t i=0; i<mvImageWidgets.size(); ++i)
	{
		cColor col = mvImageWidgets[i]->GetColorMul();
		col.a = mfAlpha;
        mvImageWidgets[i]->SetColorMul(col);
	}

	/////////////////////////////
	/// Reduced layout
	const bool bReducedLayout = !CanShowPlayerStatus();

	if (!mbDifficultyLayoutInitialized || mbReducedDifficultyLayout != bReducedLayout)
	{
		mbDifficultyLayoutInitialized = true;
		mbReducedDifficultyLayout = bReducedLayout;

		mpOilWidget->SetVisible(!bReducedLayout);
		mpHealthWidget->SetVisible(!bReducedLayout);
		mpSanityWidget->SetVisible(!bReducedLayout);

		const cVector3f& vJournalCenter = bReducedLayout ? mvLayout_JournalCenterHardDifficulty : mvLayout_JournalCenter;
		mpJournalWidget->SetPosition(vJournalCenter - cVector2f(mpJournalWidget->GetSize()) * 0.5f);
		
		const cVector3f& vTinderboxCenter = bReducedLayout ? mvLayout_TinderboxesCenterHardDifficulty : mvLayout_TinderboxesCenter;
		mpTinderboxWidget->SetPosition(vTinderboxCenter - cVector2f(mpTinderboxWidget->GetSize()) * 0.5f);

		SetupFocusNavigation();
	}

	////////////////////////
	//Update hints and effects
	gpBase->mpHintHandler->UpdateHintText(afTimeStep);
	gpBase->mpEffectHandler->GetSanityGainFlash()->Update(afTimeStep);
	gpBase->mpEffectHandler->GetFlash()->Update(afTimeStep);

	////////////////////////
	//Update cursor
	UpdateDrawCursor();
}



//-----------------------------------------------------------------------

void cLuxInventory::OnEnterContainer(const tString& asOldContainer)
{
	gpBase->mpHintHandler->SetPlayerInInventory(true);

	////////////////////////
	//If player has use item state, change that
	if(gpBase->mpPlayer->GetCurrentState() == eLuxPlayerState_UseItem)
	{	
		gpBase->mpPlayer->ChangeState(eLuxPlayerState_Normal);
	}

	////////////////////////////
	//Create overlay
	tString sPauseMenuOverlay = "inventory_gradient.tga";
	mpInventoryOverlay = mpGui->CreateGfxTexture("graphics/inventory/" + sPauseMenuOverlay, eGuiMaterial_Modulative, eTextureType_2D);
	iTexture* pOverlayTex = mpInventoryOverlay->GetTexture();
	pOverlayTex->SetUseMipMaps(false);

	////////////////////////////
	//Set up states and viewport
	mbActive = true;

	gpBase->mpInputHandler->ChangeState(eLuxInputState_Inventory);
	
	mpViewport->SetActive(true);
	mpViewport->SetVisible(true);
	mpGuiSet->SetActive(true);

	mpGuiSet->ResetMouseOver();
	mpGui->SetFocus(mpGuiSet);

	gpBase->mpMapHandler->ResumeSoundsAndMusic();

	for(int i=0; i<eLuxInventoryFader_LastEnum; ++i) mvAlphaFader[i].Reset();


	/////////////////////
	//Effects
	gpBase->mpMapHandler->GetCurrentMap()->GetPhysicsWorld()->FadeoutAllLoopSounds(1.0f);
	gpBase->mpPlayer->StopTerrorSound();

	///////////////////////////
	//Pause voices and turn down volume on world sounds
	if(mbEnterFromJournal == false)
	{
		gpBase->mpEffectHandler->GetPlayVoice()->PauseCurrentVoices();

		cSoundHandler *pSoundHandler = gpBase->mpEngine->GetSound()->GetSoundHandler();
		pSoundHandler->FadeGlobalVolume(0.5f, 0.5f,eSoundEntryType_World,eLuxGlobalVolumeType_GameMenu, false);
	}

	/////////////////////
	//Reset variables
	ResetSessionVars();
	UpdateDrawCursor();

	if(mpLastCurrentWidget)
	{
		SetCurrentWidget(mpLastCurrentWidget);
	}
	else
	{
		mpLastCurrentWidget = mpHealthWidget;
		SetCurrentWidget(mpLastCurrentWidget);
	}
	if(mpLastCurrentWidget && gpBase->mpInputHandler->IsGamepadPresent())
	{
		mpLastCurrentWidget->ProcessMessage(eGuiMessage_GetUINavFocus, cGuiMessageData());
	}
}

void cLuxInventory::OnLeaveContainer(const tString& asNewContainer)
{
	gpBase->mpHintHandler->SetPlayerInInventory(false);

	///////////////////////////
	//Pause voices and turn down volume on world sounds
	if(mbExitToJournal == false)
	{
		gpBase->mpEffectHandler->GetPlayVoice()->UnpauseCurrentVoices();

		cSoundHandler *pSoundHandler = gpBase->mpEngine->GetSound()->GetSoundHandler();
		pSoundHandler->FadeGlobalVolume(1.0f, 0.5f,eSoundEntryType_World,eLuxGlobalVolumeType_GameMenu, false);
	}

	////////////////////////////
	//Set up states
	mpViewport->SetActive(false);
	mpViewport->SetVisible(false);
	mpGuiSet->SetActive(false);

	mbExitToJournal = false;
	mbEnterFromJournal = false;

	mpLastCurrentWidget = mpCurrentWidget;

	if (mpInventoryOverlay) mpGui->DestroyGfx(mpInventoryOverlay);
	mpInventoryOverlay = NULL;
}

//-----------------------------------------------------------------------

static int StatusToIndex(float afX)
{
	if(afX < 25.0f) return 0;
	if(afX < 50.0f) return 1;
	if(afX < 75.0f) return 2;
	return 3;
}

void cLuxInventory::OnDraw(float afFrameTime)
{
	////////////////////////
	//Draw background
	//Overlay
	if (mpInventoryOverlay)
		mpGuiSet->DrawGfx(mpInventoryOverlay, mvGuiSetStartPos + cVector3f(0, 0, 0.4f), mvGuiSetSize, cColor(1, mfInventoryOverlayAlpha));

	// Blur texture
	cGuiGfxElement* pScreenGfx = gpBase->mpHelpFuncs->GetScreenCapture();
	if(pScreenGfx && mfAlpha<1)
		mpGuiSet->DrawGfx(pScreenGfx,mvGuiSetStartPos+cVector3f(0,0,0),mvGuiSetSize);

	cGuiGfxElement* pBlurScreenGfx = gpBase->mpHelpFuncs->GetBlurredScreenCapture();
	if(pBlurScreenGfx)
		mpGuiSet->DrawGfx(pBlurScreenGfx,mvGuiSetStartPos+cVector3f(0,0,0.2f),mvGuiSetSize,cColor(1, mfAlpha));

	//////////////////////////////////
	//Fade
	if(mbExitToJournal || mbEnterFromJournal)
	{
		mpGuiSet->DrawGfx(mpWhiteGfx,mvGuiSetStartPos+cVector3f(0,0,20),mvGuiSetSize,cColor(0, 1.0f - mfAlpha*mfAlpha));
	}

	////////////////////////
	//Picked item
	if (mpPickedItem && mpPickedItem->GetImage())
	{
		const bool bGamepad = gpBase->mpInputHandler->GetLastUserInputType() == eUserInputType_Gamepad;

		cVector3f vPointerPos;
		bool bCanDraw = true;

		if (bGamepad)
		{
			if (mpCurrentWidget)
				vPointerPos = mpCurrentWidget->GetGlobalPosition() + cVector3f(mpCurrentWidget->GetSize() * 0.5f);
			else
				bCanDraw = false;
		}
		else
		{
			const cVector2f vMousePos = mpGuiSet->GetMousePos();
			vPointerPos = cVector3f(vMousePos.x, vMousePos.y, 0);
		}

		if (bCanDraw)
		{
			const cVector2f vImgSize = GetItemDrawSize(mpPickedItem);

			cVector3f vDrawPos = vPointerPos - cVector3f(vImgSize * 0.5f);
			vDrawPos.z = 40.0f;

			mpGuiSet->DrawGfx(mpPickedItem->GetImage(), vDrawPos, vImgSize, cColor(1, mfAlpha * 0.8f));

			bool bCombine = false;

			for (size_t i = 0; i < mvSlots.size(); ++i)
			{
				cLuxInventory_Slot* pSlot = mvSlots[i];

				if (pSlot->GetImageWidget() == mpCurrentWidget)
				{
					cLuxInventory_Item* pTarget = pSlot->GetItem();

					bCombine = pTarget && pTarget != mpPickedItem;
					break;
				}
			}

			const bool bGamepad = gpBase->mpInputHandler->IsGamepadPresent() && gpBase->mpInputHandler->GetLastUserInputType() == eUserInputType_Gamepad;
			const tString sEntry = bGamepad ? (bCombine ? "PickedCombineGamepad" : "PickedUseGamepad") : (bCombine ? "PickedCombineMouse" : "PickedUseMouse");

			tWString sPrompt;
			std::vector<cTextInlineGfx> vPromptGfx;

			gpBase->mpHelpFuncs->ParseStringWithInputGfx(kTranslate("Inventory", sEntry), sPrompt, vPromptGfx);

			const float fFontSize = mvLayout_FontSize_Description.y * 0.7f;

			cVector3f vPromptPos = cVector3f(vPointerPos.x, vPointerPos.y + vImgSize.y * 0.5f + fFontSize, 41.0f);

			mpGuiSet->DrawFontWithGfx(mpFontDefault, vPromptPos, fFontSize, cColor(1, mfAlpha*0.8f), eFontAlign_Center, eGuiMaterial_FontNormal, sPrompt, vPromptGfx);
		}
	}
		
	////////////////////////
	//Draw Message text
	if(mfMessageTextAlpha > 0)
	{
		if(msMessageText != _W(""))
		{
			float fAlpha = mfMessageTextAlpha*mfAlpha;
			mpGuiSet->DrawFont(msMessageText, mpFontDefault, mvLayout_PopUpMessageCenter,mvLayout_FontSize_Message, 
								cColor(1,fAlpha),eFontAlign_Center);
			
			mpGuiSet->DrawGfx(	mpWhiteGfx, cVector3f(mvGuiSetStartPos.x, mvLayout_PopUpMessageCenter.y - 20, mvLayout_PopUpMessageCenter.z-0.1f),
								cVector2f(mvGuiSetSize.x, mvLayout_FontSize_Message.y+20*2),cColor(1.0f - fAlpha*0.8f), eGuiMaterial_Modulative );
		}
	}				

	////////////////////////
	//Draw text
	const cVector3f& vHeaderCenter = mvLayout_ItemHeaderCenter;
    if(msHeaderText != _W(""))
		mpGuiSet->DrawFont(msHeaderText, mpFontHeader, vHeaderCenter,mvLayout_FontSize_Header,cColor(1,mfAlpha),eFontAlign_Center);
	
	if(msNormalText != _W(""))
		DrawDescTextRow(msNormalText, mvNormalTextGfx, cColor(1, 1));

	////////////////////////
	//Draw frame around text
	{
		// Set frame start pos using corner size, padding and frame size
		cVector3f vTextFramePos = vHeaderCenter - 
			cVector3f(mvLayout_ItemTextFrameSize.x, 0, 0)*0.5f - 
			cVector3f(mpFrameGenericCorners[0]->GetActiveSize()) -
			cVector3f(mvLayout_ItemTextFrameHPadding.x, mvLayout_ItemTextFrameVPadding.y, 0) + 
			mvLayout_ItemTextFrameOffset;

		if (mbItemTextDrawFrame)
		{
			DrawFrame(mpFrameGenericCorners, mpFrameGenericBorders, vTextFramePos, mvLayout_ItemTextFrameSize);
		}
	}

	////////////////////////
	//Draw old text
	if(mfOldDescTextAlpha > 0)
	{
		if(msOldHeaderText != _W(""))
			mpGuiSet->DrawFont(msOldHeaderText, mpFontHeader, vHeaderCenter,mvLayout_FontSize_Header,cColor(1,mfAlpha*mfOldDescTextAlpha),eFontAlign_Center);

		if(msOldNormalText != _W(""))
			DrawDescTextRow(msOldNormalText, mvOldNormalTextGfx, cColor(1, mfOldDescTextAlpha));
	}	

	////////////////////////
	//Draw extra effects and hints
	gpBase->mpHintHandler->DrawHintText(afFrameTime, mpGuiSet);
	gpBase->mpEffectHandler->GetSanityGainFlash()->DrawFlash(mpGuiSet, afFrameTime);
	gpBase->mpEffectHandler->GetFlash()->DrawFlash(mpGuiSet, afFrameTime);
}

//-----------------------------------------------------------------------

void cLuxInventory::ExitPressed()
{
	if(mbActive==false) return;

	//////////////////////////////////
	// Message is active, remove it
	if(mbMessageActive)
	{
		mbMessageActive = false;
	}
	///////////////////////////
	// Exit the inventory
	else
	{
		mpPickedItem = NULL;

		gpBase->mpInputHandler->ChangeState(eLuxInputState_Null);

		mpGuiSet->SetDrawMouse(false);

		mpGui->SetFocus(NULL);
		
		mbActive = false;
		mbEnterFromJournal = false;
	}
}

//-----------------------------------------------------------------------

void cLuxInventory::LoadScript()
{
	/////////////////////
	// Destroy old
	if(mpScript)
	{
		gpBase->mpEngine->GetResources()->GetScriptManager()->Destroy(mpScript);
		mpScript = NULL;
	}

	/////////////////////
	// Load script
	tString sScriptFile = gpBase->mpMapHandler->GetMapFolder() + "inventory.hps";
	msScriptFileFullPath = gpBase->mpEngine->GetResources()->GetFileSearcher()->GetFilePath(sScriptFile);
	if (msScriptFileFullPath != _W(""))
	{
		tString sCompileMessages = "";
		mpScript = gpBase->mpEngine->GetResources()->GetScriptManager()->CreateScript(sScriptFile, &sCompileMessages);
		if (mpScript == NULL)
		{
			mbScriptCompileFailed = true;
			msScriptErrorMessage = sCompileMessages;
		}
	}
	else
	{
		Error("Script file %s does not exist!\n", sScriptFile.c_str());
	}
}

//-----------------------------------------------------------------------


cLuxInventory_Item * cLuxInventory::AddItem(const tString& asName, eLuxItemType aType,
											const tString& asSubTypeName, const tString& asImageName,
											float afAmount, const tString& asVal, const tString& asExtraVal,
											bool* apRemoveItemProp)
{
	////////////
	// First Init
	iLuxItemType *pItemType = mvItemTypes[aType];

	if(apRemoveItemProp) *apRemoveItemProp = false;

	////////////
	// Check if has max amount
	if(pItemType->GetHasMaxAmount())
	{
		gpBase->mpMessageHandler->SetMessage(kTranslate("Inventory", "TooManyItemsOfSort"),0); 
		return NULL;
	}

	////////////
	// If item type has count then check for 
	if(pItemType->HasCount())
	{
		cLuxInventory_Item* pItem = GetItemFromSubType(asSubTypeName);
		if(pItem)
		{
			/////////////////////////////////
			//Check if there are too many
			if(pItem->GetCount() >= pItemType->GetMaxCount())
			{
				gpBase->mpMessageHandler->SetMessage(kTranslate("Inventory", "TooManyItemsOfSort"),0); 
				return NULL;
			}
			else
			{
				pItem->AddCount(1);
				
				if(apRemoveItemProp) *apRemoveItemProp = true;
				return pItem;
			}
		}
	}
	
	////////////
	// Create item and its data
	cLuxInventory_Item *pItem = hplNew( cLuxInventory_Item, (asName,aType, asSubTypeName,this));

	pItem->SetGameNameEntry("ItemName_"+asSubTypeName);
	pItem->SetGameDescEntry("ItemDesc_"+asSubTypeName);
	pItem->SetAmount(afAmount);

	// Build the full path using the bare image name
	tString sFullImageName = "graphics/item" + gpBase->GetHudFolder() + asImageName.substr(asImageName.find_last_of("/\\") + 1);
	pItem->SetImageName(sFullImageName);
	pItem->SetStringVal(asVal);
	pItem->SetExtraStringVal(asExtraVal);

	//////////////////////////
	//Check if something else should be done with the item (like adding to notebook).
	if(pItemType->BeforeAddItem(pItem))
	{
		if(apRemoveItemProp) *apRemoveItemProp = true;
		hplDelete(pItem);
		return NULL;
	}

	////////////////////////
	//Load graphics for item
	cGuiGfxElement *pImage = mpGui->CreateGfxImage(sFullImageName,eGuiMaterial_Alpha);
	if(pImage ==NULL)
	{
		//The image does not exist.
		Error("Could not create image '%s'! Not adding item '%s'!\n", asImageName.c_str(), asName.c_str());
		hplDelete(pItem);
		return NULL;
	}
	pItem->SetImage(pImage);

	////////////
	// Add item to inventory
	if(apRemoveItemProp) *apRemoveItemProp = true;
	mvItems.push_back(pItem);  
	return pItem;
}

//-----------------------------------------------------------------------

void cLuxInventory::RemoveItem(const tString& asName)
{
	std::vector<cLuxInventory_Item*>::iterator it = mvItems.begin();
	for(; it != mvItems.end(); ++it)
	{
		cLuxInventory_Item *pItem = *it;
		if(pItem->GetName() == asName)
		{
			if (mpPickedItem == pItem) mpPickedItem = NULL;
			if (mpEquippedItem == pItem) mpEquippedItem = NULL;
			if (mpUsedWorldItem == pItem) mpUsedWorldItem = NULL;

			hplDelete(pItem);
			mvItems.erase(it);
			return;
		}

	}
	Warning("Item '%s' could not be found when trying to remove it!\n", asName.c_str());
}

void cLuxInventory::RemoveItem(cLuxInventory_Item *apItem)
{
	iLuxItemType *pType = mvItemTypes[apItem->GetType()];

    if(pType->HasCount())
	{
		apItem->AddCount(-1);
		if(apItem->GetCount()>0) return;
	}

	if (mpPickedItem == apItem) mpPickedItem = NULL;
	if (mpEquippedItem == apItem) mpEquippedItem = NULL;
	if (mpUsedWorldItem == apItem) mpUsedWorldItem = NULL;

	std::vector<cLuxInventory_Item*>::iterator it = mvItems.begin();
	for(; it != mvItems.end(); ++it)
	{
		cLuxInventory_Item *pItem = *it;
		if(pItem == apItem)
		{
			hplDelete(pItem);
			mvItems.erase(it);
			return;
		}
	}
}

//-----------------------------------------------------------------------

void cLuxInventory::RemoveItemOfType(eLuxItemType aType)
{
	for(size_t i=0; i<mvItems.size(); ++i)
	{
		cLuxInventory_Item *pItem = mvItems[i];
        if(pItem->GetType() == aType)
		{
			RemoveItem(pItem);
			return;
		}
	}
}

//-----------------------------------------------------------------------

void cLuxInventory::RemoveAllItems()
{
	while (!mvItems.empty())
		if (cLuxInventory_Item* pItem = mvItems.back())
			RemoveItem(pItem);
}

//-----------------------------------------------------------------------

int cLuxInventory::GetItemIndex(cLuxInventory_Item *apItem)
{
	for(size_t i=0; i<mvItems.size(); ++i)
	{
		if(mvItems[i] == apItem) return (int)i;
	}
	return -1;
}

//-----------------------------------------------------------------------

cLuxInventory_Item* cLuxInventory::GetItem(const tString& asName)
{
	std::vector<cLuxInventory_Item*>::iterator it = mvItems.begin();
	for(; it != mvItems.end(); ++it)
	{
		cLuxInventory_Item *pItem = *it;
		if(pItem->GetName() == asName) return pItem;
	}
	return NULL;
}

//-----------------------------------------------------------------------

cLuxInventory_Item* cLuxInventory::GetItemFromSubType(const tString& asSubType)
{
	std::vector<cLuxInventory_Item*>::iterator it = mvItems.begin();
	for(; it != mvItems.end(); ++it)
	{
		cLuxInventory_Item *pItem = *it;
		if(pItem->GetSubType() == asSubType) return pItem;
	}
	return NULL;
}

//-----------------------------------------------------------------------

bool cLuxInventory::HasItemOfType(eLuxItemType aType)
{
	std::vector<cLuxInventory_Item*>::iterator it = mvItems.begin();
	for(; it != mvItems.end(); ++it)
	{
		cLuxInventory_Item *pItem = *it;
		if(pItem->GetType() == aType) return true;
	}
	return false;
}

//-----------------------------------------------------------------------

int cLuxInventory::GetItemsOfTypeCount(eLuxItemType aType)
{
	int lCount = 0;
	std::vector<cLuxInventory_Item*>::iterator it = mvItems.begin();
	for (; it != mvItems.end(); ++it)
	{
		cLuxInventory_Item* pItem = *it;
		if (pItem->GetType() == aType)
		{
			lCount+=pItem->GetCount();
		}
	}
	return lCount;
}

//-----------------------------------------------------------------------

void cLuxInventory::AddCombineCallback(	const tString& asName,
										const tString& asItemA, const tString& asItemB,
										const tString& asFunction, bool abAutoDestroy)
{
	cLuxCombineItemsCallback *pCombCallback = hplNew( cLuxCombineItemsCallback, () );
    
	pCombCallback->msName = asName;
	pCombCallback->msItemA = asItemA;
	pCombCallback->msItemB = asItemB;
	pCombCallback->msFunction = asFunction;
	pCombCallback->mbAutoDestroy = abAutoDestroy;

	mlstCombineCallbacks.push_back(pCombCallback);
}

void cLuxInventory::RemoveCombineCallback(const tString& asName)
{
	tLuxCombineItemsCallbackListIt it = mlstCombineCallbacks.begin(); 
	for (; it != mlstCombineCallbacks.end(); ++it)
	{
		cLuxCombineItemsCallback *pCombCallback = *it;
        if(pCombCallback->msName == asName)
		{
			hplDelete(pCombCallback);
			mlstCombineCallbacks.erase(it);
			return;
		}
	}

	Warning("Inventory combination callback '%s' could not be found!\n", asName.c_str());
}

cLuxCombineItemsCallback*  cLuxInventory::GetCombineCallback(const tString& asItemA, const tString& asItemB)
{
	tLuxCombineItemsCallbackListIt it = mlstCombineCallbacks.begin(); 
	for(; it != mlstCombineCallbacks.end(); ++it)
	{
		cLuxCombineItemsCallback *pCombCallback = *it;
		
		if( (pCombCallback->msItemA == asItemA && pCombCallback->msItemB == asItemB) ||
			(pCombCallback->msItemA == asItemB && pCombCallback->msItemB == asItemA))
		{
			return pCombCallback;
		}
	}

	return NULL;
}

//-----------------------------------------------------------------------

void cLuxInventory::RunScript(const tString& asCommand)
{
	if(mpScript==NULL) return;

    mpScript->Run(asCommand);
}

bool cLuxInventory::RecompileScript(tString *apOutput)
{
	if (mpScript)
		gpBase->mpEngine->GetResources()->GetScriptManager()->Destroy(mpScript);
	mpScript = NULL;
	
	tString sScriptFile = gpBase->mpMapHandler->GetMapFolder() + "inventory.hps";
	msScriptFileFullPath = gpBase->mpEngine->GetResources()->GetFileSearcher()->GetFilePath(sScriptFile);
	if (msScriptFileFullPath != _W(""))
	{
		mpScript = gpBase->mpEngine->GetResources()->GetScriptManager()->CreateScript(sScriptFile, apOutput);

		return mpScript != NULL;
	}
	else
	{
		Error("Script file %s does not exist!\n", sScriptFile.c_str());
		return true;
	}
}

//-----------------------------------------------------------------------

void cLuxInventory::ClearScriptError()
{
	mbScriptCompileFailed = false;
	msScriptErrorMessage.clear();
}

//-----------------------------------------------------------------------

void cLuxInventory::SetDescTextFromItem(cLuxInventory_Item *apItem)
{
	if(apItem)
	{
		iLuxItemType *pItemType = GetItemTypeData(apItem->GetType());

		SetDescText(kTranslate("Inventory",apItem->GetGameNameEntry())+pItemType->GetDisplayedNameAdd(apItem),
					kTranslate("Inventory",apItem->GetGameDescEntry()) );
	}
	else
	{
		SetDescText(_W(""), _W(""));
	}
}

//-----------------------------------------------------------------------

void cLuxInventory::SetDescText(const tWString& asHeader, const tWString& asNormal)
{
	if (asHeader == _W("") && asNormal == _W(""))
	{
		msOldHeaderText = msHeaderText;
		msOldNormalText = msNormalText;
		mvOldNormalTextGfx = mvNormalTextGfx;
		mfOldDescTextAlpha = 1.0f;
	}
	else
	{
		mfOldDescTextAlpha = 0.0f;
		msOldHeaderText = _W("");
		msOldNormalText = _W("");
		mvOldNormalTextGfx.clear();
	}

	msHeaderText = gpBase->mpHelpFuncs->ParseString(asHeader);
	gpBase->mpHelpFuncs->ParseStringWithInputGfx(asNormal, msNormalText, mvNormalTextGfx);
}

//-----------------------------------------------------------------------

void cLuxInventory::OpenJournal()
{
	if (mbActive == false) return;

	ExitPressed();
	mbExitToJournal = true;
}

//-----------------------------------------------------------------------

void cLuxInventory::ActivateItem(cLuxInventory_Item* apItem, int alSlotIndex)
{
	if (!mbActive || mbMessageActive)
		return;

	/* First press equips it 
	 */
	if (mpPickedItem == NULL)
	{
		if (apItem == NULL || apItem->GetImage() == NULL)
			return;

		SetPickedItem(apItem, cVector2f(0, 0));
		return;
	}

	cLuxInventory_Item* pEquippedItem = mpPickedItem;
	mpPickedItem = NULL;
	UpdateDrawCursor();

	/* Second press (occupied slot)
	 */
	if (apItem && apItem != pEquippedItem)
	{
		CombineItems(pEquippedItem, apItem, alSlotIndex);
		return;
	}

	/* Second press (same/empty slot)
	 */
	const int lIndex = GetItemIndex(pEquippedItem);

	if (lIndex >= 0)
	{
		iLuxItemType* pType = GetItemTypeData(pEquippedItem->GetType());

		if (pType->GetType() == eLuxItemType_Puzzle)
		{
			mpUsedWorldItem = pEquippedItem;
		}

		UpdateDrawCursor();
		pType->OnUse(pEquippedItem, lIndex);
	}

	if (mbActive)
		RefreshDesc();
}

//-----------------------------------------------------------------------

bool cLuxInventory::CancelPickedItem()
{
	if (mpPickedItem == NULL) return false;

	mpPickedItem = NULL;
	UpdateDrawCursor();
	RefreshDesc();

	return true;
}

//-----------------------------------------------------------------------

void cLuxInventory::CombineItems(cLuxInventory_Item* apEquippedItem, cLuxInventory_Item* apItemB, int alSlotIndex)
{
	cLuxInventory_Item* pPickedItem = apEquippedItem;
	cLuxInventory_Item* pItem = apItemB;

	if (pItem && pPickedItem && pPickedItem != pItem)
	{
		if (CheckSpecialCombineAction(pItem, pPickedItem, alSlotIndex) == false)
		{
			cLuxCombineItemsCallback* pComb = GetCombineCallback(pItem->GetName(), pPickedItem->GetName());
			if (pComb)
			{
				bool bAutoDestroy = pComb->mbAutoDestroy;
				tString sCombName = pComb->msName;
				RunScript(pComb->msFunction + "(\"" + pComb->msItemA + "\", \"" + pComb->msItemB + "\")");

				if (bAutoDestroy)
				{
					tLuxCombineItemsCallbackListIt combIt = mlstCombineCallbacks.begin();
					for (; combIt != mlstCombineCallbacks.end(); ++combIt)
					{
						cLuxCombineItemsCallback* pCombCallback = *combIt;
						if (pCombCallback == pComb && sCombName == pCombCallback->msName)
						{
							mlstCombineCallbacks.erase(combIt);
							hplDelete(pComb);
							break;
						}
					}
				}
			}
			else
			{
				SetMessageText(kTranslate("Inventory", "CombinationDoesNotWork"), 0);
			}
		}

		////////////////////////////////
		// Set back the normal description,
		// Need to get item again in case there have been changes.
		cLuxInventory_Item* pItemAfter = NULL;

		if (alSlotIndex >= 0 && alSlotIndex < (int)mvItems.size())
			pItemAfter = mvItems[alSlotIndex];

		RefreshDesc();
	}
}

//-----------------------------------------------------------------------

void cLuxInventory::SetMessageText(const tWString &asText, float afLifeTime)
{
	msMessageText = gpBase->mpHelpFuncs->ParseString(asText);
	mfMessageTextLife = afLifeTime <=0 ? gpBase->mpHelpFuncs->GetStringDuration(msMessageText) : afLifeTime;
	mfMessageTextAlpha = 0.0f;
	mbMessageActive = true;
}

//-----------------------------------------------------------------------

void cLuxInventory::SetPickedItem(cLuxInventory_Item *apItem, const cVector2f& avOffset)
{ 
	mfPickedUpAt = gpBase->mpEngine->GetGameTime();
	mbPickedObjectMoved = false;
	mpPickedItem = apItem;
	mvPickedItemOffset = avOffset;
}

//-----------------------------------------------------------------------

void cLuxInventory::SetCurrentWidget(iWidget *apWidget)
{ 
	if(mfPickedUpAt + 1.0f/60.0f < gpBase->mpEngine->GetGameTime())
	{
		mbPickedObjectMoved = true;
	}

	mpCurrentWidget = apWidget;
	mpGuiSet->SetFocusedWidget(apWidget);
}

//-----------------------------------------------------------------------

bool cLuxInventory::SetEquippedHandItem(cLuxInventory_Item *apItem)
{
	if(mpEquippedItem == apItem) return false;

	mpEquippedItem = apItem;
	return true;
}

//-----------------------------------------------------------------------

eLuxItemType cLuxInventory::GetItemTypeFromString(const tString& asType)
{
	tString sLowType = cString::ToLowerCase(asType);

	for(size_t i=0; i<mvItemTypes.size(); ++i)
	{
		iLuxItemType *pItemType = mvItemTypes[i];
        if(cString::ToLowerCase(pItemType->GetName()) == sLowType)
		{
			return pItemType->GetType();
		}
	}

	Error("Item type '%s' does not exist!\n", asType.c_str());

    return eLuxItemType_Puzzle;
}

//-----------------------------------------------------------------------

bool cLuxInventory::CanShowPlayerStatus() const
{
	return gpBase->GetDifficulty() <= mShowPlayerStatusMaxDiff;
}

//-----------------------------------------------------------------------

void cLuxInventory::AppDeviceWasPlugged()
{
	mpGuiSet->SetDrawFocus(gpBase->mpInputHandler->IsGamepadPresent());
}

//-----------------------------------------------------------------------

void cLuxInventory::AppDeviceWasRemoved()
{
	AppDeviceWasPlugged();
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// PRIVATE METHODS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

void cLuxInventory::DrawDescTextRow(const tWString& asText, const std::vector<cTextInlineGfx>& avGfx, const cColor& aCol)
{
	cColor finalCol = aCol;
	finalCol.a *= mfAlpha;

	const cVector3f& vMessageBodyCenter = mvLayout_ItemDescCenter;
	tWStringVec vRows;
	float fStartY = vMessageBodyCenter.y + 30;
	cVector2f vFontSize = mvLayout_FontSize_Description;

	mpFontDefault->GetWordWrapRows(
		mfLayout_ItemDescTextWidth,
		vFontSize.y + 1,
		vFontSize.y,
		asText,
		&vRows);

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

		for (size_t j = 0; j < lRowGfxCount && (lGfxStart + j) < avGfx.size(); ++j)
		{
			vRowGfx.push_back(avGfx[lGfxStart + j]);
		}

		float fY = fStartY + (float)i * (vFontSize.y + 1);

		mpGuiSet->DrawFontWithGfx(
			mpFontDefault,
			cVector3f(vMessageBodyCenter.x, fY, 1),
			vFontSize,
			finalCol,
			eFontAlign_Center,
			eGuiMaterial_FontNormal,
			vRows[i],
			vRowGfx);;

		lGfxStart += lRowGfxCount;
	}
}

//-----------------------------------------------------------------------

void cLuxInventory::ResetSessionVars()
{
	mfOldDescTextAlpha =0;

	mbMessageActive = false;

	mfOilMovementT =0;

	msHeaderText = _W("");
	msNormalText = _W("");

	mvNormalTextGfx.clear();
	mvOldNormalTextGfx.clear();

	mpPickedItem = NULL;
	mpCurrentWidget = NULL;
	mpUsedWorldItem = NULL;

	msMessageText = _W("");
	mfMessageTextLife =0;
	mfMessageTextAlpha =0;
}

static bool CheckItemTypeCombo(cLuxInventory_Item *apItemA, cLuxInventory_Item *apItemB, eLuxItemType aTypeA, eLuxItemType aTypeB)
{
	return	(apItemA->GetType() == aTypeA && apItemB->GetType() == aTypeB) ||
			(apItemA->GetType() == aTypeB && apItemB->GetType() == aTypeA);
}

bool cLuxInventory::CheckSpecialCombineAction(cLuxInventory_Item *apItemA, cLuxInventory_Item *apItemB, int alSlotIndex)
{
	/////////////////////////////
	//Combine lantern and oil
	if(CheckItemTypeCombo(apItemA, apItemB, eLuxItemType_Lantern, eLuxItemType_LampOil))
	{
		cLuxInventory_Item *pOilItem = apItemA->GetType()==eLuxItemType_LampOil ? apItemA : apItemB;
        
		GetItemTypeData(eLuxItemType_LampOil)->OnUse(pOilItem, alSlotIndex);
		return true;
	}

	
	return false;
}

//-----------------------------------------------------------------------

void cLuxInventory::UpdateInventoryOverlay(float afTimeStep)
{
	const float fWantedAlpha  = mbActive  ? 0.1f : 0.0f;

	if (mfFadeInTime > 0.0f && mfInventoryOverlayAlpha < fWantedAlpha)
		mfInventoryOverlayAlpha += afTimeStep / mfFadeInTime;
	else if (mfFadeOutTime > 0.0f && mfInventoryOverlayAlpha > fWantedAlpha)
		mfInventoryOverlayAlpha -= afTimeStep / mfFadeOutTime;

	mfInventoryOverlayAlpha = cMath::Clamp(mfInventoryOverlayAlpha, 0.0f, 1.0f);
}

//-----------------------------------------------------------------------

void cLuxInventory::CreateGui()
{
	cGui *pGui = gpBase->mpEngine->GetGui();
	cWidgetImage *pImage = NULL;

	/* To catch mouse down outside the inventory
	 */
	cWidgetDummy* pBgDummy = mpGuiSet->CreateWidgetDummy(mvGuiSetStartPos + cVector3f(0, 0, -900.0f));
	pBgDummy->SetSize(mvGuiSetSize);
	pBgDummy->AddCallback(eGuiMessage_MouseDown, this, kGuiCallback(InventoryBgDummyMouseDown));

	cConfigFile *pMenuCfg = gpBase->mpMenuCfg;

	/////////////////////////////////
	// Load settings
	mvLayout_PopUpMessageCenter = pMenuCfg->GetVector3f("Inventory", "PopUpMessageCenter", cVector3f(400,200,5));

	int lMaxDiff = gpBase->mpMenuCfg->GetInt("Inventory", "ShowPlayerStatusMaxDifficulty", (int)eLuxDifficultyLevel_Normal);
	mShowPlayerStatusMaxDiff = (eLuxDifficultyLevel)cMath::Clamp(lMaxDiff, (int)0, (int)eLuxDifficultyLevel_LastEnum - 1);

	// Journal
	mvLayout_JournalCenter = pMenuCfg->GetVector3f("Inventory", "JournalCenter", cVector3f(720, 472, 1));
	mvLayout_JournalLabelCenter = pMenuCfg->GetVector3f("Inventory", "JournalLabelCenter", cVector3f(720, 512, 5));
	mbJournalDrawFrame = pMenuCfg->GetBool("Inventory", "JournalDrawFrame", true);
	mvLayout_JournalFrameSize = pMenuCfg->GetVector2f("Inventory", "JournalFrameSize", cVector2f(100,-1));
	mvLayout_JournalFrameHPadding = pMenuCfg->GetVector2f("Inventory", "JournalFrameHPadding", 0);
	mvLayout_JournalFrameVPadding = pMenuCfg->GetVector2f("Inventory", "JournalFrameVPadding", 0);
	mvLayout_JournalFrameOffset = pMenuCfg->GetVector3f("Inventory", "JournalFrameOffset", cVector3f(-5,0,0));

	mvLayout_JournalCenterHardDifficulty = pMenuCfg->GetVector3f("Inventory", "JournalCenterHardDifficulty", cVector3f(75,300,1));
	mvLayout_JournalLabelCenterHardDifficulty = pMenuCfg->GetVector3f("Inventory", "JournalLabelCenterHardDifficulty", cVector3f(75,347,2));
	mvLayout_TinderboxesCenterHardDifficulty = pMenuCfg->GetVector3f("Inventory", "TinderboxesCenterHardDifficulty", cVector3f(720,300,1));
	mvLayout_TinderboxesLabelCenterHardDifficulty = pMenuCfg->GetVector3f("Inventory", "TinderboxesLabelCenterHardDifficulty", cVector3f(720,347,10));

	// Item slot
	mbDrawInventorySlot = pMenuCfg->GetBool("Inventory", "SlotDrawImage", false);
	msLayout_SlotGfx = pMenuCfg->GetString("Inventory", "SlotImage", "inventory_slot.tga");
	tString sTempSlot = msLayout_SlotGfx;
	msLayout_SlotGfx = "inventory"+ gpBase->GetHudFolder() + sTempSlot;
	mvLayout_SlotSize = pMenuCfg->GetVector2f("Inventory", "SlotSize", cVector2f(74, 99));
	mLayout_SlotColor = pMenuCfg->GetColor("Inventory", "SlotColor", cColor(0.4f, 0.4f, 0.4f, 0.25f));

	msLayout_SlotMouseOverGfx = pMenuCfg->GetString("Inventory", "SlotMouseOverImage", "");
	mLayout_SlotMouseOverColor = pMenuCfg->GetColor("Inventory", "SlotMouseOverColor", cColor(1,1));
	mvLayout_SlotMouseOverOffset = pMenuCfg->GetVector3f("Inventory", "SlotMouseOverOffset", 0);
	mbDrawInventorySlotGlow = pMenuCfg->GetBool("Inventory", "SlotDrawMouseOverImage", false);
	mfSlotMouseOverFadeInMul = pMenuCfg->GetFloat("Inventory", "SlotMouseOverImageFadeInMul", 2.0);
	mfSlotMouseOverFadeOutMul = pMenuCfg->GetFloat("Inventory", "SlotMouseOverImageFadeOutMul", 1.5);

	mfLayout_SlotPulsatingMin = pMenuCfg->GetFloat("Inventory", "SlotPulsatingMin", 0.5);
	mfLayout_SlotPulsatingAmp = pMenuCfg->GetFloat("Inventory", "SlotPulsatingAmp", 1);
	mfLayout_SlotPulsatingFreq = pMenuCfg->GetFloat("Inventory", "SlotPulsatingFreq", 4);

	// Item slots
	mlLayout_SlotsRows = pMenuCfg->GetInt("Inventory", "SlotsRows", 3);
	mlLayout_SlotsColumns = pMenuCfg->GetInt("Inventory", "SlotsColumns", 6);
	mLayout_SlotsGridColor = pMenuCfg->GetColor("Inventory", "SlotsGridColor", cColor(0.4f, 0.4f, 0.4f, 0.25f));
	mvLayout_SlotsStart = pMenuCfg->GetVector3f("Inventory", "SlotsStart", cVector3f(172, 62, 2));
	mvLayout_SlotsSeparation = pMenuCfg->GetVector3f("Inventory", "SlotsSeparation", cVector3f(2,2,0));
	mvLayout_SlotFrameSize = pMenuCfg->GetVector2f("Inventory", "SlotsFrameSize", -1);
	mvLayout_SlotFrameHPadding = pMenuCfg->GetVector2f("Inventory", "SlotsFrameHPadding", 0);
	mvLayout_SlotFrameVPadding = pMenuCfg->GetVector2f("Inventory", "SlotsFrameVPadding", 0);
	mvLayout_SlotFrameOffset = pMenuCfg->GetVector3f("Inventory", "SlotsFrameOffset", 0);
	mbLayout_DrawSlotsGrid = pMenuCfg->GetBool("Inventory", "SlotsDrawGrid", true);
	mbLayout_DrawSlotsFrame = pMenuCfg->GetBool("Inventory", "SlotsDrawFrame", true);
	mvLayout_SlotGridHExtension = pMenuCfg->GetVector2f("Inventory", "SlotsGridHExtension", 12);
	mvLayout_SlotGridVExtension = pMenuCfg->GetVector2f("Inventory", "SlotsGridVExtension", 12);
	mvLayout_SlotsGridOffset = pMenuCfg->GetVector3f("Inventory", "SlotsGridOffset", cVector3f(0,0,-0.5));
	
	// Coins
	mvLayout_CoinsCenter = pMenuCfg->GetVector3f("Inventory", "CoinsCenter", cVector3f(260, 137, 1));
	mvLayout_CoinsLabelStartPos = pMenuCfg->GetVector3f("Inventory", "CoinsLabelStartPos", cVector3f(283, 137, 2));
	mbCoinsDrawFrame = pMenuCfg->GetBool("Inventory", "CoinsDrawFrame", false);
	mbDrawCoins = pMenuCfg->GetBool("Inventory", "CoinsDraw", false);
	mvLayout_CoinsFrameSize = pMenuCfg->GetVector2f("Inventory", "CoinsFrameSize", cVector2f(59, -1));
	mvLayout_CoinsFrameHPadding = pMenuCfg->GetVector2f("Inventory", "CoinsFrameHPadding", cVector2f(19, 0));
	mvLayout_CoinsFrameVPadding = pMenuCfg->GetVector2f("Inventory", "CoinsFrameVPadding", 0);
	mvLayout_CoinsFrameOffset = pMenuCfg->GetVector3f("Inventory", "CoinsFrameOffset", cVector3f(18, 0, 0));

	// Health
	mvLayout_HealthCenter = pMenuCfg->GetVector3f("Inventory", "HealthCenter", cVector3f(75,168,1));
	mvLayout_HealthLabelCenter = pMenuCfg->GetVector3f("Inventory", "HealthLabelCenter", cVector3f(75, 239, 2));
	mbHealthDrawFrame = pMenuCfg->GetBool("Inventory", "HealthDrawFrame", true);
	mvLayout_HealthFrameSize = pMenuCfg->GetVector2f("Inventory", "HealthFrameSize", cVector2f(100, -1));
	mvLayout_HealthFrameHPadding = pMenuCfg->GetVector2f("Inventory", "HealthFrameHPadding", 0);
	mvLayout_HealthFrameVPadding = pMenuCfg->GetVector2f("Inventory", "HealthFrameVPadding", 0);
	mvLayout_HealthFrameOffset = pMenuCfg->GetVector3f("Inventory", "HealthFrameOffset", cVector3f(18, 0, 0));

	// Sanity
	mvLayout_SanityCenter = pMenuCfg->GetVector3f("Inventory", "SanityCenter", cVector3f(75,418,1));
	mvLayout_SanityLabelCenter = pMenuCfg->GetVector3f("Inventory", "SanityLabelCenter", cVector3f(75,471,2));
	mbSanityDrawFrame = pMenuCfg->GetBool("Inventory", "SanityDrawFrame", true);
	mvLayout_SanityFrameSize = pMenuCfg->GetVector2f("Inventory", "SanityFrameSize", (100.0f,-1.0f));
	mvLayout_SanityFrameHPadding = pMenuCfg->GetVector2f("Inventory", "SanityFrameHPadding", 0);
	mvLayout_SanityFrameVPadding = pMenuCfg->GetVector2f("Inventory", "SanityFrameVPadding", 0);
	mvLayout_SanityFrameOffset = pMenuCfg->GetVector3f("Inventory", "SanityFrameOffset", cVector3f(7,0,0));

	// Tinderboxes
	mvLayout_TinderboxesCenter = pMenuCfg->GetVector3f("Inventory", "TinderboxesCenter", cVector3f(720,127,1));
	mvLayout_TinderboxesLabelCenter = pMenuCfg->GetVector3f("Inventory", "TinderboxesLabelCenter", cVector3f(720,160,5));
	mbTinderboxesDrawFrame = pMenuCfg->GetBool("Inventory", "TinderboxesDrawFrame", true);
	mvLayout_TinderboxesFrameSize = pMenuCfg->GetVector2f("Inventory", "TinderboxesFrameSize", cVector2f(100,90));
	mvLayout_TinderboxesFrameHPadding = pMenuCfg->GetVector2f("Inventory", "TinderboxesFrameHPadding", 0);
	mvLayout_TinderboxesFrameVPadding = pMenuCfg->GetVector2f("Inventory", "TinderboxesFrameVPadding", 0);
	mvLayout_TinderboxesFrameOffset = pMenuCfg->GetVector3f("Inventory", "TinderboxesFrameOffset", cVector3f(-28,-15,1));

	// Oil
	mvLayout_OilCenter = pMenuCfg->GetVector3f("Inventory", "OilCenter", cVector3f(720,293,0));
	mvLayout_OilLabelCenter = pMenuCfg->GetVector3f("Inventory", "OilLabelCenter", cVector3f(720,340,5));
	mbOilDrawFrame = pMenuCfg->GetBool("Inventory", "OilDrawFrame", true);
	mvLayout_OilFrameSize = pMenuCfg->GetVector2f("Inventory", "OilFrameSize", cVector2f(100,100));
	mvLayout_OilFrameHPadding = pMenuCfg->GetVector2f("Inventory", "OilFrameHPadding",0 );
	mvLayout_OilFrameVPadding = pMenuCfg->GetVector2f("Inventory", "OilFrameVPadding", cVector2f(10,15));
	mvLayout_OilFrameOffset = pMenuCfg->GetVector3f("Inventory", "OilFrameOffset", cVector3f(-35,-5,-1));
	mfLayout_OilBubblesSpeed= pMenuCfg->GetFloat("Inventory", "OilBubblesSpeed",40);
	mfLayout_OilBubblesRandPos= pMenuCfg->GetFloat("Inventory", "OilBubblesRandPos", 10);
	mfOilLiquidUpdateSpeedMul = pMenuCfg->GetFloat("Inventory", "OilLiquidUpdateSpeedMul", 2.8f);

	for(int i=0; i<3; ++i)
	{
		mvOilBubbleSpeed[i] = mfLayout_OilBubblesSpeed;
		mvOilBubblePos[i] = 
			mvLayout_OilCenter + 
			cVector3f(0,0,0.7f) + 
			cMath::RandRectVector3f(
				cVector3f(
					-mfLayout_OilBubblesRandPos,-mfLayout_OilBubblesRandPos, 0), 
				cVector3f(
					mfLayout_OilBubblesRandPos, mfLayout_OilBubblesRandPos, 0));
	}

	// Item text
	mvLayout_ItemHeaderCenter = pMenuCfg->GetVector3f("Inventory", "ItemHeaderCenter", cVector3f(400,420,1));
	mvLayout_ItemDescCenter = pMenuCfg->GetVector3f("Inventory", "ItemDescCenter", cVector3f(400,440,1));
	mbItemTextDrawFrame = pMenuCfg->GetBool("Inventory", "ItemTextDrawFrame", true);
	mvLayout_ItemTextFrameSize = pMenuCfg->GetVector2f("Inventory", "ItemTextFrameSize", -1);
	mvLayout_ItemTextFrameHPadding = pMenuCfg->GetVector2f("Inventory", "ItemTextFrameHPadding", 0);
	mvLayout_ItemTextFrameVPadding = pMenuCfg->GetVector2f("Inventory", "ItemTextFrameVPadding", 0);
	mvLayout_ItemTextFrameOffset = pMenuCfg->GetVector3f("Inventory", "ItemTextFrameOffset", 0);

	mfLayout_ItemDescTextWidth = pMenuCfg->GetFloat("Inventory", "ItemDescTextWidth", 456);
	
	if(mvLayout_ItemTextFrameSize.x <= -1 || mvLayout_ItemTextFrameSize.y <= -1)
		mvLayout_ItemTextFrameSize = cVector2f(mfLayout_ItemDescTextWidth, mfLayout_ItemDescTextWidth*0.25f);

	mvLayout_ItemCountOffset = pMenuCfg->GetVector3f("Inventory", "ItemCountOffset", 0);

	// Font size
	mvLayout_FontSize_ItemCount = pMenuCfg->GetVector2f("Inventory", "FontSize_ItemCount", 17);
	mvLayout_FontSize_Label = pMenuCfg->GetVector2f("Inventory", "FontSize_Label", 20);
	mvLayout_FontSize_Header = pMenuCfg->GetVector2f("Inventory", "FontSize_Header", 24);
	mvLayout_FontSize_Description = pMenuCfg->GetVector2f("Inventory", "FontSize_Description", 18);
	mvLayout_FontSize_Message = pMenuCfg->GetVector2f("Inventory", "FontSize_Message", 22);
	

	/////////////////////////////////
	// Create Sanity and Health status
	tString sStatusSuffix[4] = {"25", "50", "75", "100"};
	float fGlowPulseMiddle[4] = { 0.5f, 0.55f, 0.65f, 0.7f };
	float fGlowPulseFreq[4] = { 1.5f, 1.4f, 1.2f, 1.0f };

    for(int i=0; i<4; ++i)
	{
		mpSanityStatus[i] = pGui->CreateGfxImage("inventory" + gpBase->GetHudFolder() + "inventory_sanity_" + sStatusSuffix[i] + ".tga", eGuiMaterial_Alpha);
		mpSanityGlow[i] = pGui->CreateGfxImage("inventory" + gpBase->GetHudFolder() + "inventory_sanity_glow_"+sStatusSuffix[i]+".tga", eGuiMaterial_Alpha);

		mpHealthStatus[i] = pGui->CreateGfxImage("inventory" + gpBase->GetHudFolder() + "inventory_health_"+sStatusSuffix[i]+".tga", eGuiMaterial_Alpha);
		mpHealthGlow[i] = pGui->CreateGfxImage("inventory" + gpBase->GetHudFolder() + "inventory_health_glow_"+sStatusSuffix[i]+".tga", eGuiMaterial_Alpha);

		mvPulseMiddle.push_back(fGlowPulseMiddle[i]);
		mvPulseFreq.push_back(fGlowPulseFreq[i]);
	}

	/////////////////////////////////
	// Create Coins widget
	pImage = mpGuiSet->CreateWidgetImage("inventory" + gpBase->GetHudFolder() + "inventory_coins.tga", 0, -1, eGuiMaterial_Alpha, false);
	pImage->SetPosition(mvLayout_CoinsCenter - cVector2f(pImage->GetSize()) * 0.5f);
	pImage->SetUserValue(eLuxInventoryFader_Coins);
	if(mbDrawCoins)
	{
		pImage->AddCallback(eGuiMessage_OnDraw, this, kGuiCallback(CoinsOnDraw));
		pImage->AddCallback(eGuiMessage_OnUpdate, this, kGuiCallback(CoinsOnUpdate));
		pImage->AddCallback(eGuiMessage_MouseEnter, this, kGuiCallback(InventoryWidgetMouseEnter));
		pImage->AddCallback(eGuiMessage_MouseLeave, this, kGuiCallback(InventoryWidgetMouseLeave));
		pImage->SetGlobalUIInputListener(true);
	}
	mvImageWidgets.push_back(pImage);
	iWidget* pCoins = mpCoinsWidget = pImage;
	mpCoinsWidget->SetVisible(mbDrawCoins);
	mpCoinsWidget->SetEnabled(mbDrawCoins);

	/////////////////////////////////
	// Create Sanity widget
	pImage = mpGuiSet->CreateWidgetImage("", 0, -1, eGuiMaterial_Alpha, false);
	pImage->SetUserValue(eLuxInventoryFader_Sanity);
	pImage->AddCallback(eGuiMessage_OnDraw, this, kGuiCallback(SanityOnDraw));
	pImage->AddCallback(eGuiMessage_OnUpdate,this, kGuiCallback(SanityOnUpdate));
	pImage->AddCallback(eGuiMessage_MouseEnter,this, kGuiCallback(InventoryWidgetMouseEnter));
	pImage->AddCallback(eGuiMessage_MouseLeave,this, kGuiCallback(InventoryWidgetMouseLeave));
	pImage->AddCallback(eGuiMessage_UIButtonPress, this, kGuiCallback(UIButtonPress));
	pImage->SetGlobalUIInputListener(true);
	mvImageWidgets.push_back(pImage);
	iWidget* pSanity = mpSanityWidget = pImage;

	/////////////////////////////////
	// Create Health widget
	pImage = mpGuiSet->CreateWidgetImage("", 0, -1, eGuiMaterial_Alpha, false);
	pImage->SetUserValue(eLuxInventoryFader_Health);
	pImage->AddCallback(eGuiMessage_OnDraw, this, kGuiCallback(HealthOnDraw));
	pImage->AddCallback(eGuiMessage_OnUpdate,this, kGuiCallback(HealthOnUpdate));
	pImage->AddCallback(eGuiMessage_MouseEnter,this, kGuiCallback(InventoryWidgetMouseEnter));
	pImage->AddCallback(eGuiMessage_MouseLeave,this, kGuiCallback(InventoryWidgetMouseLeave));
	mvImageWidgets.push_back(pImage);
	iWidget* pHealth = mpHealthWidget = pImage;

	/////////////////////////////////
	// Create remaining oil display
	mpRemainingOilFG = pGui->CreateGfxImage("inventory"+gpBase->GetHudFolder()+"inventory_oil_fg.tga", eGuiMaterial_Alpha);
	for(int i=0; i<3; ++i)
		mpOilBubble[i] = pGui->CreateGfxImage("inventory"+gpBase->GetHudFolder()+"inventory_oil_bubble_"+cString::ToString(i+1)+".tga", eGuiMaterial_Alpha);
	mpOilLiquid = pGui->CreateGfxImage("inventory"+gpBase->GetHudFolder()+"inventory_oil_liquid.tga", eGuiMaterial_Alpha);

	pImage = mpGuiSet->CreateWidgetImage("inventory"+gpBase->GetHudFolder()+"inventory_oil_bg.tga", eGuiMaterial_Alpha);
	pImage->SetPosition(mvLayout_OilCenter-cVector2f(pImage->GetSize())*0.5f);
	pImage->SetUserValue(eLuxInventoryFader_Oil);
	pImage->AddCallback(eGuiMessage_OnDraw, this, kGuiCallback(OilOnDraw));
	pImage->AddCallback(eGuiMessage_OnUpdate,this, kGuiCallback(OilOnUpdate));
	pImage->AddCallback(eGuiMessage_MouseEnter,this, kGuiCallback(InventoryWidgetMouseEnter));
	pImage->AddCallback(eGuiMessage_MouseLeave,this, kGuiCallback(InventoryWidgetMouseLeave));
	pImage->AddCallback(eGuiMessage_MouseDown,this, kGuiCallback(OilOnMouseDown));
	pImage->AddCallback(eGuiMessage_UIButtonPress,this, kGuiCallback(OilUIButtonPress));
	mvImageWidgets.push_back(pImage);

	iWidget* pOil = mpOilWidget = pImage;

	/////////////////////////////////
	// Create tinderbox icon
	pImage = mpGuiSet->CreateWidgetImage("inventory"+gpBase->GetHudFolder()+"inventory_tinderboxes.tga", 0, -1, eGuiMaterial_Alpha, false);
	pImage->SetUserValue(eLuxInventoryFader_Tinderbox);
	pImage->SetPosition(mvLayout_TinderboxesCenter -cVector2f(pImage->GetSize())*0.5f);
	pImage->AddCallback(eGuiMessage_OnDraw, this, kGuiCallback(TinderboxOnDraw));
	pImage->AddCallback(eGuiMessage_OnUpdate,this, kGuiCallback(TinderboxOnUpdate));
	pImage->AddCallback(eGuiMessage_MouseEnter,this, kGuiCallback(InventoryWidgetMouseEnter));
	pImage->AddCallback(eGuiMessage_MouseLeave,this, kGuiCallback(InventoryWidgetMouseLeave));
	mvImageWidgets.push_back(pImage);

	iWidget* pTinderbox = mpTinderboxWidget = pImage;
	
	/////////////////////////////////
	// Journal
	mpJournalMouseOverGfx = pGui->CreateGfxImage("inventory"+gpBase->GetHudFolder()+"inventory_journal_mouse_over.tga",eGuiMaterial_Alpha);

	pImage = mpGuiSet->CreateWidgetImage("inventory"+gpBase->GetHudFolder()+"inventory_journal.tga", 0,-1,eGuiMaterial_Alpha,false);
	pImage->SetPosition(mvLayout_JournalCenter-cVector2f(pImage->GetSize())*0.5f);
	pImage->SetUserValue(eLuxInventoryFader_Journal);
	pImage->AddCallback(eGuiMessage_OnDraw,this, kGuiCallback(JournalOnDraw));
	pImage->AddCallback(eGuiMessage_OnUpdate,this, kGuiCallback(JournalOnUpdate));
	pImage->AddCallback(eGuiMessage_MouseDown,this, kGuiCallback(JournalMouseDown));
	pImage->AddCallback(eGuiMessage_UIButtonPress, this, kGuiCallback(JournalUIButtonPress));
	pImage->AddCallback(eGuiMessage_MouseEnter,this, kGuiCallback(InventoryWidgetMouseEnter));
	pImage->AddCallback(eGuiMessage_MouseLeave,this, kGuiCallback(InventoryWidgetMouseLeave));
	mvImageWidgets.push_back(pImage);

	for(size_t i=0; i<mvImageWidgets.size(); ++i)
	{
		iWidget* pWidget = mvImageWidgets[i];

		
		pWidget->AddCallback(eGuiMessage_GetUINavFocus, this, kGuiCallback(InventoryWidgetOnGetUINavFocus));
		pWidget->AddCallback(eGuiMessage_LoseUINavFocus, this, kGuiCallback(InventoryWidgetOnLoseUINavFocus));
	}

	iWidget* pJournal = mpJournalWidget = pImage;


	/////////////////////////////////
	// Create Slot group
	//check if to center
	if(mvLayout_SlotsStart.x < 0)
	{
		const float fTotal = mlLayout_SlotsColumns * mvLayout_SlotSize.x + (mlLayout_SlotsColumns - 1) * mvLayout_SlotsSeparation.x;
		mvLayout_SlotsStart.x = (mvGuiSetCenterSize.x / 2) - (fTotal / 2);
	}
	if (mvLayout_SlotsStart.y < 0)
	{
		const float fTotal = mlLayout_SlotsRows * mvLayout_SlotSize.y + (mlLayout_SlotsRows - 1) * mvLayout_SlotsSeparation.y;
		mvLayout_SlotsStart.y = (mvGuiSetCenterSize.y / 2) - (fTotal / 2);
	}

	const cVector3f& vSlotStart = mvLayout_SlotsStart;
    cWidgetDummy *pSlotGroup = mpGuiSet->CreateWidgetDummy(vSlotStart);
	pSlotGroup->AddCallback(eGuiMessage_OnDraw, this, kGuiCallback(ItemSlotsOnDraw));

	/////////////////////////////////
	// Create slots

	const cVector3f& vSlotSeparation = mvLayout_SlotsSeparation;
	for(int y=0; y<mlLayout_SlotsRows; ++y)
	for(int x=0; x<mlLayout_SlotsColumns; ++x)
	{
		pImage = mpGuiSet->CreateWidgetImage("", 0, -1,eGuiMaterial_Alpha,false,pSlotGroup);

        cLuxInventory_Slot *pSlot = hplNew( cLuxInventory_Slot, (this, pImage, (int)mvSlots.size()));

		cVector3f vPos = cVector3f( (float)x * (pImage->GetSize().x + vSlotSeparation.x), 
									(float)y * (pImage->GetSize().y + vSlotSeparation.y), 
									0);
		pImage->SetPosition(vPos);

		mvSlots.push_back(pSlot);
		mvImageWidgets.push_back(pImage);
	}

	mpLastCurrentWidget = mvSlots[0]->GetImageWidget();
	
	//////////////////////////////////////////////////////////////
	// Set up navigation
	for(int y=0; y<mlLayout_SlotsRows; ++y)
	for(int x=0; x<mlLayout_SlotsColumns; ++x)
	{
		cLuxInventory_Slot *pSlot = mvSlots[y*mlLayout_SlotsColumns + x];
		iWidget* pSlotWidget = pSlot->GetImageWidget();

		iWidget* pWidgetAtLeft = NULL;
		iWidget* pWidgetAtRight = NULL;
		iWidget* pWidgetAbove = NULL;
		iWidget* pWidgetBelow = NULL;
		
		// Check boundaries for validity of adjacent widgets
		if(x-1>=0)
			pWidgetAtLeft = mvSlots[y*mlLayout_SlotsColumns + x-1]->GetImageWidget();

		if(x+1<mlLayout_SlotsColumns)
			pWidgetAtRight = mvSlots[y*mlLayout_SlotsColumns + x+1]->GetImageWidget();

		if(y-1>=0)
			pWidgetAbove = mvSlots[(y-1)*mlLayout_SlotsColumns + x]->GetImageWidget();

		if(y+1<mlLayout_SlotsRows)
			pWidgetBelow = mvSlots[(y+1)*mlLayout_SlotsColumns + x]->GetImageWidget();


		////////////////////////////////////////////////
		// Set up navigation for current slot
		pSlotWidget->SetFocusNavigation(eUIArrow_Up,	pWidgetAbove);
		pSlotWidget->SetFocusNavigation(eUIArrow_Right, pWidgetAtRight);
		pSlotWidget->SetFocusNavigation(eUIArrow_Down,	pWidgetBelow);
		pSlotWidget->SetFocusNavigation(eUIArrow_Left,	pWidgetAtLeft);
	}

	SetupFocusNavigation();
}

//-----------------------------------------------------------------------

void cLuxInventory::DrawElementAtCenter(const cVector3f& avCenter, cGuiGfxElement* apGfx, float afAlpha, const cVector2f& avSize, bool abMulColWithAlpha)
{
	cVector2f vSize = avSize;
	if(vSize==-1)
		vSize = apGfx->GetImageSize();

	cColor col = abMulColWithAlpha ? cColor(afAlpha, afAlpha) : cColor(1, afAlpha);
	mpGuiSet->DrawGfx(apGfx, avCenter-vSize*0.5f, vSize,  col);
}

//-----------------------------------------------------------------------

cVector2f cLuxInventory::GetProperImgSize(cVector2f avOrigSize, float afTargetX)
{
	if (avOrigSize.x <= kEpsilonf)
		return avOrigSize;

	float fScale = afTargetX / avOrigSize.x;
	return cVector2f(afTargetX, avOrigSize.y * fScale);
}

//-----------------------------------------------------------------------

bool cLuxInventory::CoinsOnDraw(iWidget* apWidget, const cGuiMessageData& aData)
{
	float fAlpha = mvAlphaFader[eLuxInventoryFader_Coins].mfAlpha * mfAlpha;

	cVector2f vCountFontSize(mvLayout_FontSize_ItemCount);

	/////////////////////////////////////////
	// Draw label
	cVector3f vTitlePos = mvLayout_CoinsLabelStartPos;

	mpGuiSet->DrawFont(
		mpFontDefault, 
		cVector3f(
			vTitlePos.x,
			(vTitlePos.y + (fAlpha * fAlpha * (3 - 2 * fAlpha)) * 10) - mvLayout_FontSize_Label.y*.5f,
			vTitlePos.z),
		mvLayout_FontSize_Label, 
		cColor(1, (1 - fAlpha) * (mfAlpha * mfAlpha * mfAlpha)), 
		eFontAlign_Left, 
		eGuiMaterial_FontNormal,
		_W("%ls"), kTranslate("Inventory", "Thalers").c_str());

	/////////////////////////////////////////
	// Draw counter
	cVector3f vTextPos = mpCoinsWidget->GetGlobalPosition() + mpCoinsWidget->GetSize() * 0.5f;
	vTextPos.y -= vCountFontSize.y * 0.5f;
	vTextPos.z = vTitlePos.z;

	mpGuiSet->DrawFont(
		mpFontCounter,
		vTextPos,
		vCountFontSize,
		cColor(1, mfAlpha),
		eFontAlign_Center,
		eGuiMaterial_FontNormal,
		_W("x %d"),
		gpBase->mpPlayer->GetCoins());

	/////////////////////////////////////////
	// Draw frame
	if (mbCoinsDrawFrame)
	{
		DrawFrameAroundWidget(mpFrameGenericCorners, mpFrameGenericBorders, apWidget,
			mvLayout_CoinsFrameHPadding, mvLayout_CoinsFrameVPadding,
			mvLayout_CoinsFrameOffset, mvLayout_CoinsFrameSize);
	}

	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxInventory, CoinsOnDraw);

bool cLuxInventory::CoinsOnUpdate(iWidget* apWidget, const cGuiMessageData& aData)
{
	MouseOverWidgetUpdate(apWidget, kTranslate("Inventory", "Thalers"), kTranslate("Inventory", "ThalersDesc"));
	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxInventory, CoinsOnUpdate);

//-----------------------------------------------------------------------

bool cLuxInventory::SanityOnDraw(iWidget* apWidget, const cGuiMessageData& aData)
{
	float fAlpha = mvAlphaFader[eLuxInventoryFader_Sanity].mfAlpha * mfAlpha;

	int lSanityStatus = StatusToIndex(gpBase->mpPlayer->GetSanity());
	const cVector3f& vSanityPos = mvLayout_SanityCenter;

	/////////////////////////////////////////
	// Draw glow
	StatusWidgetDraw(vSanityPos, lSanityStatus, mpSanityGlow); 
	
	/////////////////////////////////////////
	// Draw label
	mpGuiSet->DrawFont(mpFontDefault, cVector3f(mvLayout_SanityLabelCenter.x,
		mvLayout_SanityLabelCenter.y + (fAlpha * fAlpha * (3 - 2 * fAlpha)) * 10,
		mvLayout_SanityLabelCenter.z),
		mvLayout_FontSize_Label, cColor(1, (1 - fAlpha) * (mfAlpha * mfAlpha * mfAlpha)), eFontAlign_Center, eGuiMaterial_FontNormal,
		_W("%ls"), kTranslate("Inventory", "Sanity").c_str());

	/////////////////////////////////////////
	// Draw frame
	if (mbSanityDrawFrame)
	{
		DrawFrameAroundWidget(mpFrameSanityCorners, mpFrameSanityBorders, apWidget,
			mvLayout_SanityFrameHPadding, mvLayout_SanityFrameVPadding,
			mvLayout_SanityFrameOffset, mvLayout_SanityFrameSize);
	}
	
	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxInventory, SanityOnDraw);

//-----------------------------------------------------------------------

bool cLuxInventory::SanityOnUpdate(iWidget* apWidget, const cGuiMessageData& aData)
{
	int lSanityStatus = StatusToIndex(gpBase->mpPlayer->GetSanity());
	StatusWidgetUpdate(apWidget, lSanityStatus, mpSanityStatus, mvLayout_SanityCenter);
	
	tString sSanityDesc = "SanityDesc"+cString::ToString(lSanityStatus);
	MouseOverWidgetUpdate(apWidget, kTranslate("Inventory", "Sanity"), kTranslate("Inventory", sSanityDesc));
	
	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxInventory, SanityOnUpdate);

//-----------------------------------------------------------------------

bool cLuxInventory::HealthOnDraw(iWidget* apWidget, const cGuiMessageData& aData)
{
	float fAlpha = mvAlphaFader[eLuxInventoryFader_Health].mfAlpha * mfAlpha;

	int lHealthStatus = StatusToIndex(gpBase->mpPlayer->GetHealth());
	const cVector3f& vHealthPos = mvLayout_HealthCenter;

	/////////////////////////////////////////
	// Draw glow
	StatusWidgetDraw(vHealthPos, lHealthStatus, mpHealthGlow);

	/////////////////////////////////////////
	// Draw label
	mpGuiSet->DrawFont(mpFontDefault, cVector3f(mvLayout_HealthLabelCenter.x,
		mvLayout_HealthLabelCenter.y + (fAlpha * fAlpha * (3 - 2 * fAlpha)) * 10,
		mvLayout_HealthLabelCenter.z),
		mvLayout_FontSize_Label, cColor(1, (1 - fAlpha) * (mfAlpha * mfAlpha * mfAlpha)), eFontAlign_Center, eGuiMaterial_FontNormal,
		_W("%ls"), kTranslate("Inventory", "Health").c_str());

	/////////////////////////////////////////
	// Draw frame
	if (mbHealthDrawFrame)
	{
		DrawFrameAroundWidget(mpFrameHealthCorners, mpFrameHealthBorders, apWidget, 
							mvLayout_HealthFrameHPadding, mvLayout_HealthFrameVPadding,
							mvLayout_HealthFrameOffset, mvLayout_HealthFrameSize);
	}
	
	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxInventory, HealthOnDraw);

//-----------------------------------------------------------------------

bool cLuxInventory::HealthOnUpdate(iWidget* apWidget, const cGuiMessageData& aData)
{
	int lHealthStatus = StatusToIndex(gpBase->mpPlayer->GetHealth());
	StatusWidgetUpdate(apWidget, lHealthStatus, mpHealthStatus, mvLayout_HealthCenter);
	
	tString sHealthDesc = "HealthDesc"+cString::ToString(lHealthStatus);
	MouseOverWidgetUpdate(apWidget, kTranslate("Inventory", "Health"), kTranslate("Inventory", sHealthDesc));
	
	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxInventory, HealthOnUpdate);

//-----------------------------------------------------------------------

/*
	*Uses the size of inventory_oil_bg.tga to determine the liquid size and mask.
	*/
bool cLuxInventory::OilOnDraw(iWidget* apWidget, const cGuiMessageData& aData)
{
	float fAlpha = mvAlphaFader[eLuxInventoryFader_Oil].mfAlpha * mfAlpha;

	const cVector3f& vOilCenter = mvLayout_OilCenter;

	////////////////////////
	//Oil container with remaining oil
	const cVector2f& vFullOilSize = apWidget->GetSize();
	float fRemainingOilHeight = gpBase->mpPlayer->GetLampOil()*0.01f * vFullOilSize.y;
	fRemainingOilHeight = mfSmoothPlayerOil;

	cVector3f vOilStart = vOilCenter-cVector3f(vFullOilSize)*0.5f;
	cVector2f vSize = cVector2f(vFullOilSize.x, fRemainingOilHeight);

	////////////////////////////////////
	// Set clip region so nothing is drawn outside the oil height
	cGuiClipRegion* pOldClipRegion = mpGuiSet->GetCurrentClipRegion();
	cGuiClipRegion* pChildClipRegion = pOldClipRegion->CreateChild(vOilStart + cVector3f(0,vFullOilSize.y-fRemainingOilHeight, 0.6f),
																	cVector2f(vFullOilSize.x,fRemainingOilHeight));
	
	mpGuiSet->SetCurrentClipRegion(pChildClipRegion);

	//////////////////////////////
	// Draw oil liquid
	cVector2f vLiguidSize = apWidget->GetSize()*2;
	cVector3f vLiquidPos = apWidget->GetGlobalPosition() - cVector3f(vLiguidSize.x*0.25f, vLiguidSize.y*0.25f, 0);

	cVector3f vLiquidPosAdd1 = cVector3f(	sin(mfOilMovementT*0.3f) * apWidget->GetSize().x*0.5f, 
											cos(mfOilMovementT*0.2f) * apWidget->GetSize().y*0.2f, 0.6f);
	cVector3f vLiquidPosAdd2 = cVector3f(  cos(mfOilMovementT*0.2f) * apWidget->GetSize().x*0.3f, 
											sin(mfOilMovementT*0.15f) * apWidget->GetSize().y*0.15f, 0.6f);
	
	mpGuiSet->DrawGfx(mpOilLiquid, vLiquidPos + vLiquidPosAdd1, vLiguidSize, cColor(1,0.75f*mfAlpha));
	mpGuiSet->DrawGfx(mpOilLiquid, vLiquidPos + vLiquidPosAdd2, vLiguidSize, cColor(1,0.25f*mfAlpha));

	//////////////////////////////
	// Draw bubbles
	for(int i=0; i<3; ++i)
		mpGuiSet->DrawGfx(mpOilBubble[i], mvOilBubblePos[i], mpOilBubble[i]->GetActiveSize(), cColor(1, mfAlpha));


	///////////////////////////////
	// Return to normal
	mpGuiSet->SetCurrentClipRegion(pOldClipRegion);
	
	///////////////////////////////
	// Draw frame
	DrawElementAtCenter(vOilCenter+cVector3f(0,0,1), mpRemainingOilFG, mfAlpha);
	
	/////////////////////////////////////////
	// Draw label
	mpGuiSet->DrawFont(mpFontDefault, cVector3f(mvLayout_OilLabelCenter.x,
		mvLayout_OilLabelCenter.y + (fAlpha * fAlpha * (3 - 2 * fAlpha)) * 10,
		mvLayout_OilLabelCenter.z),
		mvLayout_FontSize_Label, cColor(1, (1 - fAlpha) * (mfAlpha * mfAlpha * mfAlpha)), eFontAlign_Center, eGuiMaterial_FontNormal,
		_W("%ls"), kTranslate("Inventory", "LampOil").c_str());

	if(mbOilDrawFrame)
	{
		DrawFrameAroundWidget(mpFrameGenericCorners, mpFrameGenericBorders, apWidget, 
							mvLayout_OilFrameHPadding, mvLayout_OilFrameVPadding,
							mvLayout_OilFrameOffset, mvLayout_OilFrameSize);
	}

	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxInventory, OilOnDraw);

//-----------------------------------------------------------------------


bool cLuxInventory::OilOnUpdate(iWidget* apWidget, const cGuiMessageData& aData)
{
	MouseOverWidgetUpdate(apWidget, kTranslate("Inventory", "LampOil"), kTranslate("Inventory", "LampOilDesc"));

	const cVector2f& vFullOilSize = apWidget->GetSize();
	float fRemainingOilHeight = gpBase->mpPlayer->GetLampOil()*0.01f * vFullOilSize.y;

	//Animate lantern refill
	float fDiff = fRemainingOilHeight - mfSmoothPlayerOil;
	if (fRemainingOilHeight != mfSmoothPlayerOil)
	{
		if (fRemainingOilHeight > mfSmoothPlayerOil)
		{
			float fStep = fDiff * mfOilLiquidUpdateSpeedMul * aData.mfVal;
			mfSmoothPlayerOil = cMath::Min(fRemainingOilHeight, mfSmoothPlayerOil + fStep);
		}
		else
		{
			mfSmoothPlayerOil = fRemainingOilHeight;
		}
	}

	if(fRemainingOilHeight<kEpsilonf)
		return true;


	///////////////////////////////////
	// Update a var used to move oil
	mfOilMovementT += aData.mfVal;

	///////////////////////////////////
	// Update bubble position
	int lOutsideCount = 0; //The number of bubbles that reached the top
	const cVector3f& vOilPos=  apWidget->GetGlobalPosition();
	for(int i=0; i<3; ++i)
	{
		if(mvOilBubblePos[i].y < vOilPos.y-30) 
		{
			lOutsideCount++;
			continue;
		}
		
		mvOilBubblePos[i].y -= aData.mfVal*mvOilBubbleSpeed[i];
	}
	
	//If all outside, start over.
	if(lOutsideCount==3)
	{
		for(int i=0; i<3; ++i)
		{
			mvOilBubbleSpeed[i] = vFullOilSize.y*0.5f * cMath::RandRectf(0.5f, 1.25f);

			mvOilBubblePos[i].y = vOilPos.y+vFullOilSize.y;
			mvOilBubblePos[i].x = cMath::RandRectf(vOilPos.x, vOilPos.x+vFullOilSize.x);
		}
	}
	
	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxInventory, OilOnUpdate);

//-----------------------------------------------------------------------

bool cLuxInventory::OilOnMouseDown(iWidget* apWidget, const cGuiMessageData& aData)
{
	if ((aData.mlVal & eGuiMouseButton_Left) == 0 || mbMessageActive)
		return false;

	if (mpPickedItem && mpPickedItem->GetType() == eLuxItemType_LampOil)
	{
		cLuxInventory_Item* pOil = mpPickedItem;
		mpPickedItem = NULL;

		GetItemTypeData(eLuxItemType_LampOil)->OnUse(pOil, 0);
	}

	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxInventory, OilOnMouseDown);

bool cLuxInventory::OilUIButtonPress(iWidget* apWidget, const cGuiMessageData& aData)
{
	if ((aData.mlVal & eUIButton_Primary) == 0 || mbMessageActive)
		return false;

	if (mpPickedItem && mpPickedItem->GetType() == eLuxItemType_LampOil)
	{
		cLuxInventory_Item* pOil = mpPickedItem;
		mpPickedItem = NULL;

		GetItemTypeData(eLuxItemType_LampOil)->OnUse(pOil, 0);
	}

	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxInventory, OilUIButtonPress);

//-----------------------------------------------------------------------

bool cLuxInventory::TinderboxOnDraw(iWidget* apWidget, const cGuiMessageData& aData)
{
	float fAlpha = mvAlphaFader[eLuxInventoryFader_Tinderbox].mfAlpha * mfAlpha;

	cVector2f vCountFontSize(mvLayout_FontSize_ItemCount);

	bool bReducedLayout = !CanShowPlayerStatus();

	const cVector3f& vTinderboxCenter = bReducedLayout ? mvLayout_TinderboxesCenterHardDifficulty : mvLayout_TinderboxesCenter;
	mpGuiSet->DrawFont( mpFontCounter, vTinderboxCenter+cVector3f(0,-vCountFontSize.y*0.5f,1), 
						vCountFontSize, cColor(1,mfAlpha), eFontAlign_Center, eGuiMaterial_FontNormal, 
						_W("x %d"), gpBase->mpPlayer->GetTinderboxes());

	/////////////////////////////////////////
	// Draw label
	cVector3f vPos(bReducedLayout ? mvLayout_TinderboxesLabelCenterHardDifficulty : mvLayout_TinderboxesLabelCenter);

	mpGuiSet->DrawFont(mpFontDefault, cVector3f(vPos.x,
		vPos.y + (fAlpha * fAlpha * (3 - 2 * fAlpha)) * 10,
		vPos.z),
		mvLayout_FontSize_Label, cColor(1, (1 - fAlpha) * (mfAlpha * mfAlpha * mfAlpha)), eFontAlign_Center, eGuiMaterial_FontNormal,
		_W("%ls"), kTranslate("Inventory", "Tinderboxes").c_str());

	if(mbTinderboxesDrawFrame)
	{
		DrawFrameAroundWidget(mpFrameGenericCorners, mpFrameGenericBorders, apWidget, 
							mvLayout_TinderboxesFrameHPadding, mvLayout_TinderboxesFrameVPadding,
							mvLayout_TinderboxesFrameOffset, mvLayout_TinderboxesFrameSize);
	}

	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxInventory, TinderboxOnDraw);

//-----------------------------------------------------------------------


bool cLuxInventory::TinderboxOnUpdate(iWidget* apWidget, const cGuiMessageData& aData)
{
	MouseOverWidgetUpdate(apWidget, kTranslate("Inventory", "Tinderboxes"), kTranslate("Inventory", "TinderboxesDesc"));
	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxInventory, TinderboxOnUpdate);

//-----------------------------------------------------------------------

bool cLuxInventory::JournalOnDraw(iWidget* apWidget, const cGuiMessageData& aData)
{
	float fAlpha = mvAlphaFader[eLuxInventoryFader_Journal].mfAlpha * mfAlpha;

	cVector2f vSizeAdd = (mpJournalMouseOverGfx->GetActiveSize() - apWidget->GetSize()) * 0.5f;

	mpGuiSet->DrawGfx(mpJournalMouseOverGfx, apWidget->GetGlobalPosition()+cVector3f(vSizeAdd.x,vSizeAdd.y,0.5f),-1, cColor(1, fAlpha));

	cVector3f vLayout_JournalLabelCenter = !CanShowPlayerStatus() ? mvLayout_JournalLabelCenterHardDifficulty : mvLayout_JournalLabelCenter;

	mpGuiSet->DrawFont(	mpFontDefault, cVector3f(vLayout_JournalLabelCenter.x,
		vLayout_JournalLabelCenter.y + (fAlpha * fAlpha * (3 - 2 * fAlpha)) * 10 ,
		vLayout_JournalLabelCenter.z),
								mvLayout_FontSize_Label, cColor(1, (1- fAlpha) * (mfAlpha * mfAlpha * mfAlpha) ), eFontAlign_Center, eGuiMaterial_FontNormal,
								_W("%ls"),kTranslate("Inventory", "Journal").c_str());

	/////////////////////////////////////////
	// Draw frame
	if (mbJournalDrawFrame)
	{

		DrawFrameAroundWidget(mpFrameGenericCorners, mpFrameGenericBorders, apWidget, 
							mvLayout_JournalFrameHPadding, mvLayout_JournalFrameVPadding,
							mvLayout_JournalFrameOffset, mvLayout_JournalFrameSize);
	}

	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxInventory, JournalOnDraw);

//-----------------------------------------------------------------------

bool cLuxInventory::JournalOnUpdate(iWidget* apWidget, const cGuiMessageData& aData)
{
	MouseOverWidgetUpdate(apWidget, kTranslate("Inventory", "Journal"), kTranslate("Inventory", "JournalDesc"));
	
	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxInventory, JournalOnUpdate);

//-----------------------------------------------------------------------

bool cLuxInventory::JournalMouseDown(iWidget* apWidget, const cGuiMessageData& aData)
{
	OpenJournal();

	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxInventory, JournalMouseDown);

//-----------------------------------------------------------------------

bool cLuxInventory::JournalUIButtonPress(iWidget* apWidget, const cGuiMessageData& aData)
{
	if(aData.mlVal==eUIButton_Primary)
		OpenJournal();
	else
		return false;

	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxInventory, JournalUIButtonPress);

//-----------------------------------------------------------------------


bool cLuxInventory::ItemSlotsOnDraw(iWidget* apWidget, const cGuiMessageData& aData)
{
	if(mbLayout_DrawSlotsFrame)
	{
		DrawFrameAroundWidget(mpFrameGenericCorners, mpFrameGenericBorders, apWidget, 
								mvLayout_SlotFrameHPadding, mvLayout_SlotFrameVPadding, 
								mvLayout_SlotFrameOffset, mvLayout_SlotFrameSize);
	}

	if(mbLayout_DrawSlotsGrid)
	{
		// Get grid lines size
		cVector2f vHoriSize = cVector2f(apWidget->GetSize().x + mvLayout_SlotGridHExtension.x + mvLayout_SlotGridHExtension.y, 
										mvLayout_SlotsSeparation.y);
		cVector2f vVertSize = cVector2f(mvLayout_SlotsSeparation.x, 
										apWidget->GetSize().y + mvLayout_SlotGridVExtension.x + mvLayout_SlotGridVExtension.y);

		// Get grid lines separation
		cVector2f vLineSeparation = mvLayout_SlotSize + 
									cVector2f(mvLayout_SlotsSeparation.x, mvLayout_SlotsSeparation.y);

		// Get grid start point
		cVector3f vPos = mvLayout_SlotsStart - 
							cVector3f(mvLayout_SlotFrameHPadding.x, mvLayout_SlotFrameVPadding.x, 0) +
							mvLayout_SlotFrameOffset + mvLayout_SlotsGridOffset;

		// Get line color
		cColor lineColor = mLayout_SlotsGridColor;
		lineColor.a *= mfAlpha;

		// Draw crossed lines
		for(int i=1;i<mlLayout_SlotsRows;++i)
			mpGuiSet->DrawGfx(mpWhiteGfx, vPos + cVector3f(-mvLayout_SlotGridHExtension.x,vLineSeparation.y*i,0), vHoriSize, lineColor);

		for(int i=1;i<mlLayout_SlotsColumns;++i)
			mpGuiSet->DrawGfx(mpWhiteGfx, vPos + cVector3f(vLineSeparation.x*i,-mvLayout_SlotGridVExtension.x,0), vVertSize, lineColor);
	}

	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxInventory, ItemSlotsOnDraw);

//-----------------------------------------------------------------------

bool cLuxInventory::ItemSlotsOnFocusNav(iWidget* apWidget, const cGuiMessageData& aData)
{
	SetCurrentWidget(apWidget);

	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxInventory, ItemSlotsOnFocusNav);

//-----------------------------------------------------------------------

bool cLuxInventory::UIButtonPress(iWidget* apWidget, const cGuiMessageData& aData)
{
	iWidget* pWidget = mpGuiSet->GetFocusedWidget();

	////////////////
	// Switch category based on which category we are in
	int lUserValue = pWidget == NULL ? 0 : pWidget->GetUserValue();

	if(lUserValue == 0) return false;

	switch(aData.mlVal)
	{
	case eUIButton_NextPage:
		switch(lUserValue)
		{
		case 1:
		case 2: SetCurrentWidget(mpTinderboxWidget); return true;
		case 3: SetCurrentWidget(mpOilWidget); return true;
		case 4: SetCurrentWidget(mpJournalWidget); return true;
		default: SetCurrentWidget(mpTinderboxWidget); return true;
		}
		break;
	case eUIButton_PrevPage:
		switch(lUserValue)
		{
		case 2: SetCurrentWidget(mpSanityWidget); return true;
		case 3: 
		case 4: 
		case 5: SetCurrentWidget(mpHealthWidget); return true;
		default: SetCurrentWidget(mpHealthWidget); return true;
		}
		break;
	}

	return false;
}
kGuiCallbackDeclaredFuncEnd(cLuxInventory, UIButtonPress);


//-----------------------------------------------------------------------

void cLuxInventory::StatusWidgetUpdate(iWidget* apWidget, int alStatusIdx, cGuiGfxElement** avStatusGfx, const cVector3f &avPos)
{
	////////////////////////////////////////////////////////////
	// Helper for updating status widgets

	cWidgetImage* pImage = (cWidgetImage*)apWidget;
	cGuiGfxElement* pOldGfx = pImage->GetImage();
	cGuiGfxElement* pNewGfx = avStatusGfx[alStatusIdx];
	if(pNewGfx!=pOldGfx)
	{
		pImage->SetImage(pNewGfx);
		pImage->SetPosition(avPos-cVector3f(pNewGfx->GetImageSize())*0.5f);
		pImage->SetSize(pNewGfx->GetImageSize());
	}
}

void cLuxInventory::StatusWidgetDraw(const cVector3f& avPos, int alStatusIdx, cGuiGfxElement** apStatusGlowGfx)
{
	cGuiGfxElement* pGlow = apStatusGlowGfx[alStatusIdx];

	//////////////////////////////////////////////////////////////////////////////////////
	// Get an alpha value oscillating between fPulseMid-fPulseAmp and fPulseMid+fPulseAmp, 
	// with fPulseAmp being the distance between fPulseMid and 1

	float fPulseMid = mvPulseMiddle[alStatusIdx];
	float fPulseAmp = 1.0f - fPulseMid;
	float fGlowAlpha = fPulseMid + fPulseAmp*(cos(mfTimer*mvPulseFreq[alStatusIdx]));

	DrawElementAtCenter(avPos+cVector3f(0,0,0.1f), pGlow, mfAlpha*fGlowAlpha, pGlow->GetActiveSize(), false);
}

//-----------------------------------------------------------------------

void cLuxInventory::MouseOverWidgetUpdate(iWidget* apWidget, const tWString& asDescHeader, const tWString& asDescMsg)
{
	int lFaderID = apWidget->GetUserValue();
	if (lFaderID >= eLuxInventoryFader_LastEnum) {
		Warning("Invalid InventoryFader %d\n", lFaderID);
		return;
	}
	if(mbMessageActive==false && apWidget==mpCurrentWidget && mvAlphaFader[lFaderID].mbActive==false)
	{
		mvAlphaFader[lFaderID].mbActive=true;
		SetDescText(asDescHeader, asDescMsg);
	}
	
	if( (apWidget!=mpCurrentWidget || mbMessageActive) && mvAlphaFader[lFaderID].mbActive)
	{
		mvAlphaFader[lFaderID].mbActive=false;
		if(msHeaderText==asDescHeader && msNormalText==asDescMsg)
			SetDescText(_W(""), _W(""));
	}
}

//-----------------------------------------------------------------------


bool cLuxInventory::InventoryWidgetMouseEnter(iWidget* apWidget, const cGuiMessageData& aData)
{
	return InventoryWidgetOnGetUINavFocus(apWidget, aData);
}
kGuiCallbackDeclaredFuncEnd(cLuxInventory, InventoryWidgetMouseEnter);


bool cLuxInventory::InventoryWidgetMouseLeave(iWidget* apWidget, const cGuiMessageData& aData)
{
	return InventoryWidgetOnLoseUINavFocus(apWidget, aData);
}
kGuiCallbackDeclaredFuncEnd(cLuxInventory, InventoryWidgetMouseLeave);

bool cLuxInventory::InventoryWidgetOnGetUINavFocus(iWidget* apWidget, const cGuiMessageData& aData)
{
	SetCurrentWidget(apWidget);

	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxInventory, InventoryWidgetOnGetUINavFocus);


bool cLuxInventory::InventoryWidgetOnLoseUINavFocus(iWidget* apWidget, const cGuiMessageData& aData)
{
	if(GetCurrentWidget()==apWidget)
		SetCurrentWidget(NULL);
	
	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxInventory, InventoryWidgetOnLoseUINavFocus);

//-----------------------------------------------------------------------

bool cLuxInventory::InventoryBgDummyMouseDown(iWidget* apWidget, const cGuiMessageData& aData)
{
	if ((aData.mlVal & eGuiMouseButton_Left) == 0 || !mbActive || mbMessageActive || !mpPickedItem)
		return false;

	ActivateItem(NULL, -1);
	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxInventory, InventoryBgDummyMouseDown);

//-----------------------------------------------------------------------

bool cLuxInventory::InventoryDrawFocus(iWidget* apWidget, const cGuiMessageData& aData)
{
	////////////////////////
	//Picked item
	if (mpPickedItem)
		return true;

	if (mpCurrentWidget)
	{
		cVector3f vCursorPos = mpCurrentWidget->GetGlobalPosition() + mpCurrentWidget->GetSize() * 0.5f;

		vCursorPos.z = mpGuiSet->GetMouseZ() - 1.0f;

		cGuiGfxElement* pCursor = mpGuiSet->GetCurrentPointer();

		if(pCursor)
			mpGuiSet->DrawGfx(pCursor, vCursorPos, mpGuiSet->GetCurrentPointerSize(), cColor(1.0f, mfAlpha));
	}

	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxInventory, InventoryDrawFocus);

//-----------------------------------------------------------------------

void cLuxInventory::DrawFrameAroundWidget(cGuiGfxElement** apGfxCorners, cGuiGfxElement** apGfxBorders,
										  iWidget* apWidget, 
										  const cVector2f& avHPadding, const cVector2f& avVPadding, 
										  const cVector3f& avOffset, const cVector2f& avSize)
{

	// Get Base Rectangle
	const cVector3f& vPosition = apWidget->GetGlobalPosition();
	cVector2f vWidgetSize = apWidget->GetSize();
	cVector2f vSize = cVector2f( avSize.x<=-1? vWidgetSize.x : avSize.x,
								 avSize.y<=-1? vWidgetSize.y : avSize.y);

	// Wrap frame around rectangle with added padding 
	DrawFrame(apGfxCorners, apGfxBorders, 
				vPosition-cVector3f(apGfxCorners[0]->GetActiveSize().x+avHPadding.x, apGfxCorners[0]->GetActiveSize().y+avVPadding.x, 0) + avOffset, 
				vSize + cVector2f(avHPadding.x+avHPadding.y, avVPadding.x+avVPadding.y));
}


//-----------------------------------------------------------------------

void cLuxInventory::DrawFrame(cGuiGfxElement** apGfxCorners, cGuiGfxElement** apGfxBorders,
								const cVector3f& avPosition, const cVector2f& avSize)
{
	/////////////////////////////////////////
	// Draw frame
	cVector3f vPos = avPosition;

	// Left part
	{
		// Draw Upper left corner
		mpGuiSet->DrawGfx(apGfxCorners[0], 
							vPos, -1, cColor(1,mfAlpha));

		// Draw Left border
		mpGuiSet->DrawGfx(apGfxBorders[3], 
							vPos + cVector3f(0, apGfxCorners[0]->GetActiveSize().y, 0), 
							cVector2f( apGfxCorners[0]->GetActiveSize().x, avSize.y),
							cColor(1,mfAlpha));

		// Draw Lower left corner
		mpGuiSet->DrawGfx(apGfxCorners[3],
							vPos + cVector3f(0, apGfxCorners[0]->GetActiveSize().y+ avSize.y, 0),
							-1, cColor(1,mfAlpha));

	}

	// Move vPos to the right
	vPos.x += apGfxCorners[0]->GetActiveSize().x;

	// Middle part
	{
		// Draw Upper border
		mpGuiSet->DrawGfx(apGfxBorders[0], 
							vPos, 
							cVector2f(avSize.x, 
										apGfxCorners[0]->GetActiveSize().y),
							cColor(1,mfAlpha));

		// Draw Lower border
		mpGuiSet->DrawGfx(apGfxBorders[2], 
							vPos+cVector3f(0, apGfxCorners[0]->GetActiveSize().y + avSize.y,0), 
							cVector2f(avSize.x, apGfxCorners[3]->GetActiveSize().y),
							cColor(1,mfAlpha));
	}

	// Move vPos to the right
	vPos.x += avSize.x;

	// Right part
	{
		// Draw Upper right corner
		mpGuiSet->DrawGfx(apGfxCorners[1],
							vPos,
							-1,cColor(1,mfAlpha));

		// Draw Right border
		mpGuiSet->DrawGfx(apGfxBorders[1], 
							vPos + cVector3f(0, apGfxCorners[1]->GetActiveSize().y, 0), 
							cVector2f( apGfxCorners[1]->GetActiveSize().x, avSize.y),
							cColor(1,mfAlpha));

		// Draw Lower right corner
		mpGuiSet->DrawGfx(apGfxCorners[2],
							vPos + cVector3f(0, apGfxCorners[1]->GetActiveSize().y + avSize.y, 0),
							-1, cColor(1,mfAlpha));
	}

}


//-----------------------------------------------------------------------

void cLuxInventory::SetupFocusNavigation()
{
	ResetWidgetFocusNavigation();

	const int lLeftMostColumn = 1;
	const int lRightMostColumn = mlLayout_SlotsColumns;

	const int lUpMostRow = 1;
	const int lDownMostRow = mlLayout_SlotsRows;

	const int lMiddleRow = (mlLayout_SlotsRows + 1) / 2;

	if(!CanShowPlayerStatus())
	{
		for (int i = lUpMostRow; i <= lDownMostRow; i++)
		{
			Slot(lLeftMostColumn, i)->GetImageWidget()->SetFocusNavigation(eUIArrow_Left, mpJournalWidget);
			
			Slot(lRightMostColumn, i)->GetImageWidget()->SetFocusNavigation(eUIArrow_Right, mpTinderboxWidget);
		}

		mpTinderboxWidget->SetFocusNavigation(eUIArrow_Left, Slot(lRightMostColumn, lMiddleRow)->GetImageWidget());
		mpJournalWidget->SetFocusNavigation(eUIArrow_Right, Slot(lLeftMostColumn, lMiddleRow)->GetImageWidget());
	}
	else
	{
		for (int i = lUpMostRow; i <= lMiddleRow; i++)
			Slot(lLeftMostColumn, i)->GetImageWidget()->SetFocusNavigation(eUIArrow_Left, mpHealthWidget);

		mpHealthWidget->SetFocusNavigation(eUIArrow_Right, Slot(lLeftMostColumn, lUpMostRow)->GetImageWidget());
		mpHealthWidget->SetFocusNavigation(eUIArrow_Down, mpSanityWidget);

		for (int i = lMiddleRow + 1; i <= lDownMostRow; i++)
			Slot(lLeftMostColumn, i)->GetImageWidget()->SetFocusNavigation(eUIArrow_Left, mpSanityWidget);

		mpSanityWidget->SetFocusNavigation(eUIArrow_Right, Slot(lLeftMostColumn, lDownMostRow)->GetImageWidget());
		mpSanityWidget->SetFocusNavigation(eUIArrow_Up, mpHealthWidget);

		for (int i = lUpMostRow; i < lMiddleRow; i++)
			Slot(lRightMostColumn, i)->GetImageWidget()->SetFocusNavigation(eUIArrow_Right, mpTinderboxWidget);

		mpTinderboxWidget->SetFocusNavigation(eUIArrow_Left, Slot(lRightMostColumn, lUpMostRow)->GetImageWidget());
		mpTinderboxWidget->SetFocusNavigation(eUIArrow_Down, mpOilWidget);
		mpOilWidget->SetFocusNavigation(eUIArrow_Up, mpTinderboxWidget);
		mpOilWidget->SetFocusNavigation(eUIArrow_Down, mpJournalWidget);
		mpJournalWidget->SetFocusNavigation(eUIArrow_Up, mpOilWidget);

		Slot(lRightMostColumn, lMiddleRow)->GetImageWidget()->SetFocusNavigation(eUIArrow_Right, mpOilWidget);
		mpOilWidget->SetFocusNavigation(eUIArrow_Left, Slot(lRightMostColumn, lMiddleRow)->GetImageWidget());

		for (int i = lMiddleRow + 1; i <= lDownMostRow; i++)
			Slot(lRightMostColumn, i)->GetImageWidget()->SetFocusNavigation(eUIArrow_Right, mpJournalWidget);

		mpJournalWidget->SetFocusNavigation(eUIArrow_Left, Slot(lRightMostColumn, lDownMostRow)->GetImageWidget());
	
		if (mbDrawCoins)
		{
			mpCoinsWidget->SetFocusNavigation(eUIArrow_Left, mpHealthWidget);
			mpHealthWidget->SetFocusNavigation(eUIArrow_Up, mpCoinsWidget);
		}
	}

	if (mbDrawCoins)
	{
		for (int i = lLeftMostColumn; i <= lRightMostColumn; i++)
			Slot(i, lUpMostRow)->GetImageWidget()->SetFocusNavigation(eUIArrow_Up, mpCoinsWidget);

		mpCoinsWidget->SetFocusNavigation(eUIArrow_Down, Slot(lLeftMostColumn, lUpMostRow)->GetImageWidget());
	}
}

void cLuxInventory::ResetWidgetFocusNavigation()
{
	const eUIArrow vArrows[] =
	{
		eUIArrow_Up,
		eUIArrow_Right,
		eUIArrow_Down,
		eUIArrow_Left
	};

	for (int i = 0; i < 4; ++i)
	{
		eUIArrow navArrow = vArrows[i];

		mpHealthWidget->SetFocusNavigation(navArrow, NULL);
		mpJournalWidget->SetFocusNavigation(navArrow, NULL);
		mpOilWidget->SetFocusNavigation(navArrow, NULL);
		mpSanityWidget->SetFocusNavigation(navArrow, NULL);
		mpTinderboxWidget->SetFocusNavigation(navArrow, NULL);
		
		if (mbDrawCoins)
			mpCoinsWidget->SetFocusNavigation(navArrow, NULL);
	}
}

//-----------------------------------------------------------------------

void cLuxInventory::UpdateDrawCursor()
{
	if (!mbActive) return;

	const bool bEquipped	= mpPickedItem && mpPickedItem->GetImage();
	const bool bGamepad		= gpBase->mpInputHandler->GetLastUserInputType() == eUserInputType_Gamepad;

	mpGuiSet->SetDrawMouse(!bGamepad && !bEquipped);
	mpGuiSet->SetDrawFocus(bGamepad && !bEquipped);
	mpGuiSet->SetMouseMovementEnabled(!bGamepad);
}

//-----------------------------------------------------------------------

void cLuxInventory::RefreshDesc()
{
	for (size_t i = 0; i < mvSlots.size(); ++i)
	{
		cLuxInventory_Slot* pSlot = mvSlots[i];

		if (pSlot->GetImageWidget() == mpCurrentWidget)
		{
			SetDescTextFromItem(pSlot->GetItem());
			return;
		}
	}

	SetDescTextFromItem(NULL);
}

//-----------------------------------------------------------------------

cVector2f cLuxInventory::GetItemDrawSize(cLuxInventory_Item* apItem)
{
	if (!apItem || !apItem->GetImage())
		return cVector2f(0, 0);

	return GetProperImgSize(apItem->GetImage()->GetImageSize(), mvLayout_SlotSize.x * (2.0f/3.0f));
}

//-----------------------------------------------------------------------