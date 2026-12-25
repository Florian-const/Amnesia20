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

#include "LuxItemType.h"

#include "LuxInventory.h"
#include "LuxPlayer.h"
#include "LuxPlayerHelpers.h"
#include "LuxPlayerState.h"
#include "LuxMapHandler.h"
#include "LuxMap.h"
#include "LuxEntity.h"
#include "LuxJournal.h"
#include "LuxCompletionCountHandler.h"
#include "LuxHelpFuncs.h"
#include "LuxHintHandler.h"
#include "LuxEffectHandler.h"

//////////////////////////////////////////////////////////////////////////
// INTERFACE
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

iLuxItemType::iLuxItemType(const tString& asName, eLuxItemType aType)
{
	msName = asName;
	mType = aType;
	mbHasCount = false;
	mbShowPickUpMessage = true;

	mlMaxCount = 999;
	mlDifficultyMaxCount = mlMaxCount;

	const int lMaxCountDiff = gpBase->mpGameCfg->GetInt("Inventory", "ItemMaxCount_MinDifficulty", (int)eLuxDifficultyLevel_LastEnum);
	mMaxCountMinDifficulty = (eLuxDifficultyLevel)cMath::Clamp(lMaxCountDiff, (int)eLuxDifficultyLevel_None, (int)eLuxDifficultyLevel_LastEnum-1);
}

//-----------------------------------------------------------------------

iLuxItemType::~iLuxItemType()
{
	
}

//-----------------------------------------------------------------------

int iLuxItemType::GetMaxCount()
{
	if (gpBase->GetDifficulty() >= mMaxCountMinDifficulty)
		return mlDifficultyMaxCount;

	return mlMaxCount;
}

//-----------------------------------------------------------------------

void iLuxItemType::SetupMaxCount(int alMaxCount)
{
	mbHasCount = true;
	mlMaxCount = alMaxCount;

	mlDifficultyMaxCount = gpBase->mpGameCfg->GetInt("Inventory", msName + "_MaxAmount", alMaxCount);
}

//-----------------------------------------------------------------------

void iLuxItemType::OnUse(cLuxInventory_Item* apItem, int alSlotIndex)
{
	tString sItemName = apItem ? apItem->GetName() : "";
	if (sItemName == "") return;

	if (OnUseImpl(apItem, alSlotIndex) == false) return;

	if (cLuxMap* pMap = gpBase->mpMapHandler->GetCurrentMap())
		pMap->RunItemActionScript(sItemName);
}

//-----------------------------------------------------------------------

void iLuxItemType::AddCompletionAmount(int alAmount)
{
	cLuxMap *pMap = gpBase->mpMapHandler->GetCurrentMap();
	if(pMap==NULL) return;

	pMap->AddCompletionAmount(alAmount);
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// PUZZLE
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

cLuxItemType_Puzzle::cLuxItemType_Puzzle() : iLuxItemType("Puzzle", eLuxItemType_Puzzle)
{
	
}


//-----------------------------------------------------------------------

bool cLuxItemType_Puzzle::BeforeAddItem(cLuxInventory_Item *apItem)
{
	ProgLog(eLuxProgressLogLevel_Medium, "Picked up puzzle item "+ apItem->GetName());

	AddCompletionAmount(gpBase->mpCompletionCountHandler->mlItemCompletionValue);
	return false;
}

bool cLuxItemType_Puzzle::OnUseImpl(cLuxInventory_Item *apItem, int alSlotIndex)
{
	if(gpBase->mpPlayer->GetCurrentState()==eLuxPlayerState_UseItem)
	{
		gpBase->mpPlayer->ChangeState(eLuxPlayerState_Normal);
	}

	cLuxPlayerStateVars::SetupUseItem(apItem);

	gpBase->mpPlayer->ChangeState(eLuxPlayerState_UseItem);

	gpBase->mpInventory->ExitPressed();

	return true;
}


//////////////////////////////////////////////////////////////////////////
// COINS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

cLuxItemType_Coins::cLuxItemType_Coins() : iLuxItemType("Coins", eLuxItemType_Coins)
{

}

//-----------------------------------------------------------------------

bool cLuxItemType_Coins::BeforeAddItem(cLuxInventory_Item *apItem)
{
	int lCoins = gpBase->mpPlayer->GetCoins();
	lCoins += (int)apItem->GetAmount();
	gpBase->mpPlayer->SetCoins(lCoins);

	gpBase->mpHintHandler->Add("PickCoin", kTranslate("Hints", "PickCoin"), 0);

	return true;
}

//-----------------------------------------------------------------------

bool cLuxItemType_Coins::OnUseImpl(cLuxInventory_Item *apItem, int alSlotIndex)
{
	return false;
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// NOTE
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

cLuxItemType_Note::cLuxItemType_Note() : iLuxItemType("Note", eLuxItemType_Note)
{
	mbShowPickUpMessage = false;
}

//-----------------------------------------------------------------------

bool cLuxItemType_Note::BeforeAddItem(cLuxInventory_Item *apItem)
{
	cLuxNote *pNote = gpBase->mpJournal->AddNote(apItem->GetStringVal(), apItem->GetImageName());
	if(pNote==NULL)return true;

	ProgLog(eLuxProgressLogLevel_Medium, "Picked up note "+ apItem->GetStringVal());

	if(apItem->GetAmount() > 0)
	{
		gpBase->SetContainer("Journal");
		gpBase->mpJournal->SetForceInstantExit(true);
		if(apItem->GetAmount() >= 2)
			gpBase->mpJournal->OpenNote(pNote, true);
		else
			gpBase->mpJournal->OpenNote(pNote, false);
	}

	AddCompletionAmount(gpBase->mpCompletionCountHandler->mlNoteCompletionValue);

	return true;
}

//-----------------------------------------------------------------------

bool cLuxItemType_Note::OnUseImpl(cLuxInventory_Item *apItem, int alSlotIndex)
{
	return false;
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// DIARY
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

bool cLuxItemType_Diary::mbShowJournalOnPickup = true;

//-----------------------------------------------------------------------

cLuxItemType_Diary::cLuxItemType_Diary() : iLuxItemType("Diary", eLuxItemType_Diary)
{
	mbShowPickUpMessage = false;
}

//-----------------------------------------------------------------------

bool cLuxItemType_Diary::BeforeAddItem(cLuxInventory_Item *apItem)
{
	int lDiaryIdx;
	cLuxDiary *pDiary = gpBase->mpJournal->AddDiary(apItem->GetStringVal(), apItem->GetImageName(), lDiaryIdx);
	if(pDiary==NULL) return true;

	ProgLog(eLuxProgressLogLevel_Medium, "Picked up diary "+ apItem->GetStringVal());

	mbShowJournalOnPickup = true;
	const tString &sCallbackFunc = apItem->GetExtraStringVal();
	if(sCallbackFunc != "")
	{
		cLuxMap *pMap = gpBase->mpMapHandler->GetCurrentMap();
	
		pMap->RunScript(sCallbackFunc+"(\""+apItem->GetName()+ "\","+ cString::ToString(lDiaryIdx)+")" );
	}

	if(mbShowJournalOnPickup)
	{
		gpBase->SetContainer("Journal");
		gpBase->mpJournal->SetForceInstantExit(true);
		gpBase->mpJournal->OpenDiary(pDiary, apItem->GetAmount() >= 2.0f);
	}
	else
	{
		gpBase->mpJournal->SetDiaryAsLastRead(pDiary);
	}

	AddCompletionAmount(gpBase->mpCompletionCountHandler->mlDiaryCompletionValue);

	return true;
}

//-----------------------------------------------------------------------

bool cLuxItemType_Diary::OnUseImpl(cLuxInventory_Item *apItem, int alSlotIndex)
{
	return false;
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// LANTERN
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

cLuxItemType_Lantern::cLuxItemType_Lantern() : iLuxItemType("Lantern", eLuxItemType_Lantern)
{

}

//-----------------------------------------------------------------------

bool cLuxItemType_Lantern::BeforeAddItem(cLuxInventory_Item *apItem)
{
	ProgLog(eLuxProgressLogLevel_Medium, "Picked up latern");

	gpBase->mpHintHandler->Add("PickLantern", kTranslate("Hints", "PickLantern"), 0);

	return false;
}

//-----------------------------------------------------------------------

bool cLuxItemType_Lantern::OnUseImpl(cLuxInventory_Item *apItem, int alSlotIndex)
{
	if (cLuxPlayerLantern* pLantern = gpBase->mpPlayer->GetHelperLantern())
	{
		pLantern->ForceSetActive(!pLantern->IsActive());

		return true;
	}
	return false;
}

//-----------------------------------------------------------------------

tWString cLuxItemType_Lantern::GetDisplayedNameAdd(cLuxInventory_Item *apItem)
{
	cLuxPlayerLantern *pLantern = gpBase->mpPlayer->GetHelperLantern();
	tWString sStr = pLantern->IsActive() ? kTranslate("Inventory", "LanternOn"): kTranslate("Inventory", "LanternOff");
	return _W(" (") +sStr + _W(")");
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// HEALTH
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

cLuxItemType_Health::cLuxItemType_Health() : iLuxItemType("Health", eLuxItemType_Health)
{
	mUseEffectColor = gpBase->mpGameCfg->GetColor("Player_General", "HealthGain_Color", cColor(0.3f, 0.4f, 0.3f, 1.0f));
	SetupMaxCount(99);
}

bool cLuxItemType_Health::BeforeAddItem(cLuxInventory_Item *apItem)
{
	gpBase->mpHintHandler->Add("PickHealthPotion", kTranslate("Hints", "PickHealthPotion"), 0);

	return false;
}

bool cLuxItemType_Health::OnUseImpl(cLuxInventory_Item *apItem, int alSlotIndex)
{
	bool bHard = gpBase->GetDifficulty() == eLuxDifficultyLevel_Hard;
	float fHealth = gpBase->mpPlayer->GetHealth();
	
	if(fHealth >= 100 && !bHard) return false;

	if (gpBase->GetDifficulty() == eLuxDifficultyLevel_Easy && 
		fHealth + apItem->GetAmount() > 100.0f) return false;

	fHealth += apItem->GetAmount();
	if(fHealth > 100) fHealth = 100;
	
	if (!bHard)
	{
		gpBase->mpPlayer->SetHealth(fHealth);
		gpBase->mpPlayer->GiveSanityBoost(eLuxPlayerSanityBoost_Healed);
	}
	else
		gpBase->mpPlayer->HealTo(fHealth);

	gpBase->mpInventory->RemoveItem(apItem);
	gpBase->mpHelpFuncs->PlayGuiSoundData("ui_use_health", eSoundEntryType_Gui, true);

	cLuxEffect_Flash* pFlash = gpBase->mpEffectHandler->GetFlash();
	pFlash->DrawVignette(true);
	pFlash->SetColor(mUseEffectColor);
	pFlash->Start(
		bHard ? 3.5f : 0.5f, 
		1.0f, 
		bHard ? 7.0f : 2.0f + (1.0f + apItem->GetAmount() * 0.01f));

	return true;
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// SANITY
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

cLuxItemType_Sanity::cLuxItemType_Sanity() : iLuxItemType("Sanity", eLuxItemType_Sanity)
{
	SetupMaxCount(99);
}

bool cLuxItemType_Sanity::BeforeAddItem(cLuxInventory_Item *apItem)
{
	gpBase->mpHintHandler->Add("PickSanityPotion", kTranslate("Hints", "PickSanityPotion"), 0);

	return false;
}

bool cLuxItemType_Sanity::OnUseImpl(cLuxInventory_Item *apItem, int alSlotIndex)
{
	float fSanity = gpBase->mpPlayer->GetSanity();
	if(fSanity >= 100) return false;

	gpBase->mpPlayer->AddSanity(apItem->GetAmount());
	gpBase->mpInventory->RemoveItem(apItem);

	gpBase->mpHelpFuncs->PlayGuiSoundData("ui_use_sanity", eSoundEntryType_Gui, true);

	return true;
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// LAMP OIL
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

cLuxItemType_LampOil::cLuxItemType_LampOil()  : iLuxItemType("LampOil", eLuxItemType_LampOil)
{
	SetupMaxCount(99);
}

bool cLuxItemType_LampOil::BeforeAddItem(cLuxInventory_Item *apItem)
{
	gpBase->mpHintHandler->Add("PickOil", kTranslate("Hints", "PickOil"), 0);

	return false;
}

bool cLuxItemType_LampOil::OnUseImpl(cLuxInventory_Item *apItem, int alSlotIndex)
{
	cLuxInventory *pInventory = gpBase->mpInventory;
	if(pInventory->HasItemOfType(eLuxItemType_Lantern)==false)
	{
		pInventory->SetMessageText(kTranslate("Inventory","OilNeedsLantern"),0);
		return false;
	}

	float fLampOil = gpBase->mpPlayer->GetLampOil();
	bool bTooMuchOil =
		gpBase->GetDifficulty() == eLuxDifficultyLevel_Easy ?
		fLampOil + apItem->GetAmount() > 100 :
		fLampOil >= 100;

	if(bTooMuchOil && gpBase->GetDifficulty() != eLuxDifficultyLevel_Hard)
	{
		return false;
	}

	if (!bTooMuchOil)
	{
		gpBase->mpPlayer->GiveSanityBoost(eLuxPlayerSanityBoost_LanternRefill);
	}

	fLampOil += apItem->GetAmount();
	if (fLampOil > 100)
	{
		fLampOil = 100;
	}

	gpBase->mpPlayer->SetLampOil(fLampOil);
	pInventory->RemoveItem(apItem);

	gpBase->mpHelpFuncs->PlayGuiSoundData("ui_use_oil", eSoundEntryType_Gui, true);

	return true;
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// TINDERBOX
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

cLuxItemType_Tinderbox::cLuxItemType_Tinderbox()  : iLuxItemType("Tinderbox", eLuxItemType_Tinderbox)
{
	SetupMaxCount(999);
}

bool cLuxItemType_Tinderbox::GetHasMaxAmount()
{
	if (gpBase->GetDifficulty() < mMaxCountMinDifficulty)
		return false;

	return gpBase->mpPlayer->GetTinderboxes() >= GetMaxCount();
}

bool cLuxItemType_Tinderbox::BeforeAddItem(cLuxInventory_Item *apItem)
{
	gpBase->mpHintHandler->Add("PickTinderbox", kTranslate("Hints", "PickTinderbox"), 0);

	gpBase->mpPlayer->AddTinderboxes(1);

	return true;
}

bool cLuxItemType_Tinderbox::OnUseImpl(cLuxInventory_Item *apItem, int alSlotIndex)
{
    cLuxPlayerStateVars::SetupUseItem(apItem);

	gpBase->mpPlayer->ChangeState(eLuxPlayerState_UseItem);

	gpBase->mpInventory->ExitPressed();

	return false; // not used through the inventory
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// HAND OBJECT
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

cLuxItemType_HandObject::cLuxItemType_HandObject() : iLuxItemType("HandObject", eLuxItemType_HandObject)
{

}

//-----------------------------------------------------------------------

bool cLuxItemType_HandObject::BeforeAddItem(cLuxInventory_Item *apItem)
{
	if(gpBase->mpInventory->GetEquippedHandItem() == NULL)
	{
		gpBase->mpInventory->SetEquippedHandItem(apItem);
	}

    return false;
}

//-----------------------------------------------------------------------

bool cLuxItemType_HandObject::OnUseImpl(cLuxInventory_Item *apItem, int alSlotIndex)
{
	return gpBase->mpInventory->SetEquippedHandItem(apItem);
}

//-----------------------------------------------------------------------



