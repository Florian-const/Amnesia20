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

#include "LuxMusicHandler.h"

#include "LuxMap.h"
#include "LuxMapHandler.h"
#include "LuxPlayer.h"
#include "LuxEnemy.h"


//////////////////////////////////////////////////////////////////////////
// MUSIC
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

cLuxMusic::cLuxMusic()
{
	Reset();
}

void cLuxMusic::Reset()
{
	msFile = "";
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// CONSTRUCTORS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

cLuxMusicHandler::cLuxMusicHandler() : iLuxUpdateable("LuxMusicHandler")
{
	mpMusicHandler = gpBase->mpEngine->GetSound()->GetMusicHandler();

	mlMaxPrio = 8 + eLuxEnemyMusic_LastEnum;

	mvGameMusic.resize(mlMaxPrio+1);

	mfBaseGameMusicVolume = gpBase->mpGameCfg->GetFloat("Sound", "BaseGameMusicVolume", 
							gpBase->mpGameCfg->GetFloat("Sound", "InGameMusicVolume", 0.75f));
	
	mfUserGameMusicVolume = 1.0f;
}

//-----------------------------------------------------------------------

cLuxMusicHandler::~cLuxMusicHandler()
{
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// PUBLIC METHODS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

void cLuxMusicHandler::SaveMainConfig()
{
	gpBase->mpMainConfig->SetFloat("Sound", "MusicVolume", mfUserGameMusicVolume);
}

void cLuxMusicHandler::LoadMainConfig()
{
	SetUserMusicVolume( gpBase->mpMainConfig->GetFloat("Sound", "MusicVolume", 0.8f) );
}

//-----------------------------------------------------------------------

void cLuxMusicHandler::OnStart()
{
	
}

//-----------------------------------------------------------------------

void cLuxMusicHandler::Reset()
{
	for(size_t i=0; i< mvGameMusic.size(); ++i)
	{
		mvGameMusic[i].Reset();
	}

	mlCurrentMaxPrio = -1;

	for(int i=0; i<eLuxEnemyMusic_LastEnum; ++i)
	{
		m_setEnemies[i].clear();

		mbEnemyPlaying[i] = false;
		mfEnemyPlayCount[i] = 0;
		mfEnemyStopCount[i] = 0;
	}

	gpBase->mpEngine->GetSound()->GetMusicHandler()->ResetResumeData();

	mbEnemyClosePlaying = false;
	mfEnemyCloseCount =0;
	mfEnemyGoneCount =0;

	mfUpdateDangerCount = 0;
	mfUpdateAttackCount = 0;
}

//-----------------------------------------------------------------------

float cLuxMusicHandler::GetUserMusicVolume()
{
	return mfUserGameMusicVolume;
}

float cLuxMusicHandler::GetGlobalMusicVolume()
{
	return mfUserGameMusicVolume * mfBaseGameMusicVolume;
}

//-----------------------------------------------------------------------

void cLuxMusicHandler::SetUserMusicVolume(float afX)
{
	mfUserGameMusicVolume = afX;
	mpMusicHandler->SetGlobalVolumeMul(GetGlobalMusicVolume());
}

//-----------------------------------------------------------------------

void cLuxMusicHandler::Update(float afTimeStep)
{
	if(gpBase->mpPlayer->IsDead()) return;

	///////////////////////////////////
	//Check if close by music should be played.
	UpdateDangerMusic(afTimeStep);	

	///////////////////////////////////
	//Check if attack music should be played.
	UpdateEnemyMusic(afTimeStep, eLuxEnemyMusic_Search);
	UpdateEnemyMusic(afTimeStep, eLuxEnemyMusic_Attack);
	
	///////////////////////////////////
	//Check if current song is over
	if (mlCurrentMaxPrio >= 0)
	{
		cLuxMusic& music = mvGameMusic[mlCurrentMaxPrio];

		const bool bEnemyMusic = mlCurrentMaxPrio == 5 || (mlCurrentMaxPrio >= 8 && mlCurrentMaxPrio < 8 + eLuxEnemyMusic_LastEnum);
		
		if (bEnemyMusic && music.mbLoop && music.msFile != "" && mpMusicHandler->GetCurrentSongName() != music.msFile)
		{
			Log("\n\nLuxMusicHandler.cpp");
			Warning("Music: Recovering '%s' (priority %d), engine playing '%s'.\n", music.msFile.c_str(), mlCurrentMaxPrio, mpMusicHandler->GetCurrentSongName().c_str());

			mpMusicHandler->Play(music.msFile, music.mfVolume, 0.3f, true, false);
		}
		else if (mpMusicHandler->GetCurrentSong() == NULL)
		{
			music.msFile = "";
			mlCurrentMaxPrio = -1;
			PlayHighestPriority();
		}
	}
}


//-----------------------------------------------------------------------

void cLuxMusicHandler::Play(const tString &asFile, bool abLoop,float afVolume, float afFadeTime, int alPrio, bool abResume, bool abSpecialEffect)
{
	if(alPrio> mlMaxPrio) alPrio = mlMaxPrio;

	if (mvGameMusic[alPrio].msFile == asFile)
	{
		if (mlCurrentMaxPrio == alPrio && mpMusicHandler->GetCurrentSongName() != asFile)
		{
			Warning("Music: Track '%s' (priority %d) is registered as current but differs from the engine song '%s'.\n",	asFile.c_str(),
																															alPrio,
																															mpMusicHandler->GetCurrentSongName().c_str());
		}

		return;
	}

	//If higher or equal to song playing, start playing
	if(mlCurrentMaxPrio <= alPrio)
	{
		float fFadeSpeed = afVolume / afFadeTime;
		
		if (!mpMusicHandler->Play(asFile, afVolume, fFadeSpeed, abLoop, abResume))
		{
			Warning("Music: Failed to play '%s' (priority %d).\n", asFile.c_str(), alPrio);
		}

		mlCurrentMaxPrio = alPrio;
	}

	//Set game music properites
	mvGameMusic[alPrio].mbSpecialEffect = abSpecialEffect;
	mvGameMusic[alPrio].mbLoop = abLoop;
	mvGameMusic[alPrio].mbResume = abResume;
	mvGameMusic[alPrio].mfVolume = afVolume;
	mvGameMusic[alPrio].msFile = asFile;
}

//-----------------------------------------------------------------------

void cLuxMusicHandler::Stop(float afFadeTime, int alPrio)
{
	if(alPrio> mlMaxPrio) alPrio = mlMaxPrio;

	//Check if there is any song playing at this prio
	if(mvGameMusic[alPrio].msFile != "")
	{
		mvGameMusic[alPrio].msFile = "";

		//Check the current song playing is this
		if(alPrio == mlCurrentMaxPrio)
		{
			float fFadeSpeed = mvGameMusic[alPrio].mfVolume / afFadeTime;
			mpMusicHandler->Stop(fFadeSpeed);

			//Play next song in priority if there is any.
			mlCurrentMaxPrio = -1;
			PlayHighestPriority();
		}
	}
}

//-----------------------------------------------------------------------

void cLuxMusicHandler::AddEnemy(eLuxEnemyMusic aType, iLuxEnemy *apEntity)
{
	m_setEnemies[aType].insert(apEntity);
}

//-----------------------------------------------------------------------

void cLuxMusicHandler::RemoveEnemy(eLuxEnemyMusic aType, iLuxEnemy *apEntity)
{
	m_setEnemies[aType].erase(apEntity);
}

bool cLuxMusicHandler::EnemyExist(eLuxEnemyMusic aType, iLuxEnemy *apEntity)
{
	tLuxEnemySetIt it = m_setEnemies[aType].find(apEntity);
	if(it == m_setEnemies[aType].end()) return false;

	return true;
}

//-----------------------------------------------------------------------

void cLuxMusicHandler::OnMapEnter(cLuxMap *apMap)
{
	for(int i=0; i<eLuxEnemyMusic_LastEnum; ++i)
	{
		m_setEnemies[i].clear();
		Stop(2.0f, 8+i);
	}

	//Update(2.0f);
}

void cLuxMusicHandler::OnMapLeave(cLuxMap *apMap)
{
	for(int i=0; i<eLuxEnemyMusic_LastEnum; ++i)
	{
		m_setEnemies[i].clear();
		Stop(2.0f, 8+i);
	}


	for(int i=0; i<60; ++i)Update(0.1f);
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// PRIVATE METHODS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

void cLuxMusicHandler::UpdateDangerMusic(float afTimeStep)
{
	for (int i = 0; i < eLuxEnemyMusic_LastEnum; ++i)
	{
		if (mbEnemyPlaying[i]) return;
	}

	cLuxMap* pMap = gpBase->mpMapHandler->GetCurrentMap();
	if (pMap == NULL) return;

	////////////////////////////
	//Music not playing
	if (mbEnemyClosePlaying == false)
	{
		iLuxEnemy* pMusicEnemy=NULL;
		tString sMusic = "";
		int lHighestPrio = -1;
		cLuxEnemyIterator enemyIt = pMap->GetEnemyIterator();
		while (enemyIt.HasNext())
		{
			iLuxEnemy* pEnemy = enemyIt.Next();

			if (pEnemy->GetHealth() <= 0) continue;
			if (pEnemy->IsActive() == false) continue;
			if (pEnemy->GetDangerMusicEnabled() == false) continue;

			if (pEnemy->GetPlayerInRange())
			{
				iCharacterBody* pPlayerBody = gpBase->mpPlayer->GetCharacterBody();

				bool bSeenByPlayer = pEnemy->GetIsSeenByPlayer();
				float fDisToPlayer = pPlayerBody ? cMath::Vector3Dist(pEnemy->GetCharacterBody()->GetFeetPosition(),pPlayerBody->GetFeetPosition()) : 0.0f;

				bool bProceed = false;

				if(gpBase->GetDifficulty() == eLuxDifficultyLevel_Hard)
				{					
					if (!pEnemy->GetDangerMusicPlayed() && (bSeenByPlayer || fDisToPlayer < pEnemy->GetDangerMusicActivationDistance()))
					{
						bProceed = true;
					}
				}
				// Easy, Normal..
				else
				{
					bProceed = true;
				}

				if(bProceed)
				{
					if (pEnemy->GetDangerMusic() != "" && (sMusic == "" || lHighestPrio < pEnemy->GetDangerMusicPrio()))
					{
						sMusic = pEnemy->GetDangerMusic();
						lHighestPrio = pEnemy->GetDangerMusicPrio();
						pMusicEnemy = pEnemy;
					}
				}
			}
		}

		if (sMusic != "")
		{
			mfEnemyGoneCount = 0;
			mfEnemyCloseCount += afTimeStep;
			if (mfEnemyCloseCount > 2.0f)
			{
				float fFadeTime = gpBase->GetDifficulty() == eLuxDifficultyLevel_Hard ? 12.0f : 6.0f;

				Play(sMusic, true, 1.0f, fFadeTime, 5, true, true);
				mbEnemyClosePlaying = true;

				if (gpBase->GetDifficulty() == eLuxDifficultyLevel_Hard && pMusicEnemy)
				{
					pMusicEnemy->SetDangerMusicPlayed(true);
				}
			}
		}
		else
		{
			mfEnemyCloseCount = 0.0f;
		}
	}
	/////////////////////////
	//Music playing
	else
	{
		bool bFound = false;
		cLuxEnemyIterator enemyIt = pMap->GetEnemyIterator();
		while (enemyIt.HasNext())
		{
			iLuxEnemy* pEnemy = enemyIt.Next();

			if (pEnemy->GetHealth() <= 0) continue;
			if (pEnemy->IsActive() == false) continue;
			if (pEnemy->GetDangerMusicEnabled() == false) continue;

			if (pEnemy->GetPlayerInRange())
			{
				iCharacterBody* pPlayerBody = gpBase->mpPlayer->GetCharacterBody();

				bool bSeenByPlayer = pEnemy->GetIsSeenByPlayer();
				float fEnemySightRange = pEnemy->GetSightRange();
				float fDisToPlayer = pPlayerBody ? 
					cMath::Vector3Dist(pEnemy->GetCharacterBody()->GetFeetPosition(),  pPlayerBody->GetFeetPosition()) : 0.0f;

				if (gpBase->GetDifficulty() == eLuxDifficultyLevel_Hard)
				{
					if (bSeenByPlayer || fDisToPlayer < fEnemySightRange)
					{
						bFound = true;
					}
				}
				// Easy, Normal..
				else
				{
					bFound = true;
				}
			}
		}

		if (bFound)
		{
			mfEnemyGoneCount = 0.0f;
		}
		else
		{
			mfEnemyCloseCount = 0;
			mfEnemyGoneCount += afTimeStep;
			if (mfEnemyGoneCount > 6.0f)
			{
				float fFadeTime = gpBase->GetDifficulty() == eLuxDifficultyLevel_Hard ? 12.0f : 6.0f;

				Stop(fFadeTime, 5);
				mbEnemyClosePlaying = false;
				mfEnemyGoneCount = 0.0f;
			}
		}
	}
}

//-----------------------------------------------------------------------

void cLuxMusicHandler::UpdateEnemyMusic(float afTimeStep, eLuxEnemyMusic aType)
{
	cLuxMap *pMap = gpBase->mpMapHandler->GetCurrentMap();
	if(pMap==NULL) return;

	for(int i=aType+1; i<eLuxEnemyMusic_LastEnum; ++i)
	{
		if (mbEnemyPlaying[i])
		{
			mfEnemyPlayCount[aType] = 0.0f;
			mfEnemyStopCount[aType] = 0.0f;
			return;
		}
	}

	const bool bHasEnemies = !m_setEnemies[aType].empty();

	////////////////////////////////////////
	//Attack not playing and attackers active
	if(bHasEnemies)
	{
		mfEnemyStopCount[aType] =0;

		if (mbEnemyPlaying[aType] == false)
		{

			mfEnemyPlayCount[aType] += afTimeStep;

			if(mfEnemyPlayCount[aType] > 0.1f)
			{
				//////////////////////
				// Go through attackers and get music with highest priority
				tString sMusic = "";
				int lMaxPrio = -9999;

				tLuxEnemySetIt it = m_setEnemies[aType].begin();
				for(; it != m_setEnemies[aType].end(); ++it)
				{
					iLuxEnemy *pEnemy = *it;

					if(pEnemy->GetMusic(aType) != "" && pEnemy->GetMusicPrio(aType) > lMaxPrio)
					{
						sMusic = pEnemy->GetMusic(aType);
						lMaxPrio = pEnemy->GetMusicPrio(aType);
					}
				}

				//////////////////////
				// Play music if found
				if(sMusic != "")
				{
					//Stop close music
					if(mbEnemyClosePlaying)
					{
						mbEnemyClosePlaying = false;
						Stop(2.0f, 5);
					}

					//Stop lower prio
					for (int i = 0; i < aType; ++i)
					{
						mbEnemyPlaying[i] = false;
						Stop(2.0f, 8 + i);
					}

					Play(sMusic, true, 1.0f, 1.5f, 8+aType, true, true);
					mbEnemyPlaying[aType] = true;
					//Log("Play!");
					mfEnemyPlayCount[aType] =0;
				}
			}
		}
	}
	////////////////////////////////////////
	//Attack playing and no attackers active
	else
	{
		mfEnemyPlayCount[aType] =0;

		if (mbEnemyPlaying[aType])
		{
			mfEnemyStopCount[aType] += afTimeStep;

			if(mfEnemyStopCount[aType] > 1.2f)
			{
				mbEnemyPlaying[aType] = false;
				Stop(5.0f, 8+aType);
				//Log("Stop!");
				mfEnemyStopCount[aType] =0;
			}
		}
		else
		{
			mfEnemyStopCount[aType] = 0.0f;
		}

	}
}

//-----------------------------------------------------------------------

void cLuxMusicHandler::PlayHighestPriority()
{
	for(int i= mlMaxPrio; i>=0; --i)
	{
		if(mvGameMusic[i].msFile != "")
		{
			//If looped, play
			if(mvGameMusic[i].mbLoop)
			{
				if (!mpMusicHandler->Play(mvGameMusic[i].msFile, mvGameMusic[i].mfVolume, 0.3f, true, mvGameMusic[i].mbResume))
				{
					Warning("Music: Failed to restore '%s' (priority %d).\n", mvGameMusic[i].msFile.c_str(), (int)i);
				}

				mlCurrentMaxPrio = (int)i;
				break;
			}
			//If not looped remove
			else
			{
				mvGameMusic[i].msFile = "";
			}
		}
	}
}

//-----------------------------------------------------------------------

