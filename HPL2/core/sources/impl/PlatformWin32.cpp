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

#include "system/Platform.h"

#include "system/String.h"

#include "system/LowLevelSystem.h"

#define UNICODE
#include <windows.h>
#include <shlobj.h>

#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <time.h>
#include <sys/stat.h>
#include <fstream>
#include <string>
#include <io.h>
#include <direct.h>

#include <SDL2/SDL.h>

#include "impl/TimerSDL.h"
#include "impl/ThreadWin32.h"
#include "impl/MutexWin32.h"

#include <algorithm>

namespace hpl {

	//////////////////////////////////////////////////////////////////////////
	// FILE HANDLING
	//////////////////////////////////////////////////////////////////////////

	//-----------------------------------------------------------------------

	unsigned long cPlatform::GetFileSize(const tWString& asFileName)
	{
		/*__stat64 fileStat; 
		int lErr = _wstat64( asFileName.c_str(), &fileStat ); 
		if (lErr != 0) return 0; 
		return (unsigned long)fileStat.st_size; */

		FILE *pFile = _wfopen(asFileName.c_str(),_W("rb"));
		if(pFile==NULL)	return 0;
		
		fseek(pFile,0,SEEK_END);
		long lFileSize = ftell(pFile);
		rewind(pFile);

		fclose(pFile);
		return (unsigned long)lFileSize;
	}
	
	//-----------------------------------------------------------------------

	bool cPlatform::CopyFileToBuffer(const tWString& asFileName, void *apBuffer, unsigned long alSize)
	{
		FILE *pFile = _wfopen(asFileName.c_str(),_W("rb"));
		if(pFile==NULL)	return false;
		
		fread(apBuffer, sizeof(char), alSize, pFile);
		
		fclose(pFile);
		return true;
	}

	//-----------------------------------------------------------------------

	bool cPlatform::FileExists(const tWString& asFileName)
	{
		FILE *f = _wfopen(asFileName.c_str(),_W("rb"));
		if(f==NULL)
		{
			return false;
		}

		fclose(f);
		return true;
	}

	//-----------------------------------------------------------------------

	void cPlatform::RemoveFile(const tWString& asFilePath)
	{
		_wremove(asFilePath.c_str());
	}

	//-----------------------------------------------------------------------

	bool cPlatform::CloneFile(	const tWString& asSrcFileName,const tWString& asDestFileName,
		bool abFailIfExists)
	{
		return CopyFile(asSrcFileName.c_str(),asDestFileName.c_str(),abFailIfExists)==TRUE;
	}

	//-----------------------------------------------------------------------

	bool cPlatform::CreateFolder(const tWString& asPath)
	{
		tWString sPath = cString::ReplaceCharToW(asPath,_W("/"), _W("\\"));

		return CreateDirectory(sPath.c_str(),NULL)==TRUE;
	}
	
	//-----------------------------------------------------------------------

	bool cPlatform::RemoveFolder(const tWString& asPath, bool abDeleteAllFiles, bool abDeleteAllSubFolders)
	{
		tWString sPath = cString::ReplaceCharToW(asPath,_W("/"), _W("\\"));

		////////////////////
		// Remove any files in the directory
		if(abDeleteAllFiles)
		{
			tWStringList lstFiles;
            FindFilesInDir(lstFiles,sPath,_W("*.*"), true);
			for(tWStringListIt it = lstFiles.begin(); it != lstFiles.end(); ++it)
			{
				tWString sFilePath = cString::SetFilePathW(*it, sPath);
				RemoveFile(sFilePath);
			}
		}

		////////////////////
		// Remove any sub folders in the directory
		if(abDeleteAllSubFolders)
		{
			tWStringList lstFolders;
			FindFoldersInDir(lstFolders, sPath,true, false);
			for(tWStringListIt it = lstFolders.begin(); it != lstFolders.end(); ++it)
			{
				tWString sFolderPath = cString::SetFilePathW(*it, sPath);
				RemoveFolder(sFolderPath, abDeleteAllFiles,abDeleteAllSubFolders);
			}
		}

		if(RemoveDirectory(sPath.c_str())!=TRUE)
		{
			wchar_t sTempString[2048];
			FormatMessage(FORMAT_MESSAGE_FROM_SYSTEM,0,GetLastError(),0,sTempString,2048,NULL);
			Error("Could not remove folder: '%s': %s",cString::To8Char(sPath).c_str(), cString::To8Char(sTempString).c_str());
			return false;
		}
		return true;

	}

	//-----------------------------------------------------------------------

	bool cPlatform::FolderExists(const tWString& asPath)
	{
		tWString sDir = cString::ReplaceCharToW(asPath, _W("/"), _W("\\"));
		DWORD lFileAttributes = GetFileAttributes(sDir.c_str());
		
		return (lFileAttributes != INVALID_FILE_ATTRIBUTES && (lFileAttributes & FILE_ATTRIBUTE_DIRECTORY) !=0);
	}

	//-----------------------------------------------------------------------

	void cPlatform::CreateDirectories(const tWString& asPath)
	{
		if (asPath.empty()) return;

		size_t tPos = 0;
		while (true)
		{
			tPos = asPath.find_first_of(L"/\\", tPos);

			tWString sSub = 
				(tPos == tWString::npos) ? 
				asPath : 
				asPath.substr(0, tPos);

			// skip "C: / D: ..."
			if (!(sSub.size() == 2 
				&& sSub[1] == L':') 
				&& !sSub.empty())
			{
				if (!cPlatform::FolderExists(sSub))
				{
					cPlatform::CreateFolder(sSub);
				}
			}

			if (tPos == tWString::npos) break;
			++tPos;
		}
	}

	//-----------------------------------------------------------------------

	tWString cPlatform::GetFullFilePath(const tWString& asFilePath)
	{
		wchar_t sOutFilePath[2048];
		int x = GetFullPathNameW(asFilePath.c_str(),2048,sOutFilePath,NULL);
		
		return sOutFilePath;
	}
	
	//-----------------------------------------------------------------------
	
	FILE *cPlatform::OpenFile(const tWString& asFileName, const tWString asMode)
	{
		return _wfopen(asFileName.c_str(), asMode.c_str());
	}

	//-----------------------------------------------------------------------

	static cDate DateFromGMTime(struct tm* apClock)
	{
		cDate date;

		date.seconds = apClock->tm_sec;
		date.minutes = apClock->tm_min;
		date.hours = apClock->tm_hour;
		date.month_day = apClock->tm_mday;
		date.month = apClock->tm_mon;
		date.year = 1900 + apClock->tm_year;
		date.week_day = apClock->tm_wday;
		date.year_day = apClock->tm_yday;

		return date;
	}

	cDate cPlatform::FileModifiedDate(const tWString& asFilePath)
	{
		struct tm* pClock;

		struct _stat attrib;
		_wstat(asFilePath.c_str(), &attrib);

		pClock = gmtime(&(attrib.st_mtime));	// Get the last modified time and put it into the time structure

		cDate date = DateFromGMTime(pClock);

		return date;
	}

	//-----------------------------------------------------------------------

	cDate cPlatform::FileCreationDate(const tWString& asFilePath)
	{
		struct tm* pClock;
		struct _stat attrib;
		_wstat(asFilePath.c_str(), &attrib);

		pClock = gmtime(&(attrib.st_ctime));	// Get the last modified time and put it into the time structure

		cDate date = DateFromGMTime(pClock);

		return date;
	}

	//-----------------------------------------------------------------------

	tWString cPlatform::FileOriginalName(const tWString& asFilePath)
	{
		DWORD dummy = 0;
		DWORD size = GetFileVersionInfoSizeW(asFilePath.c_str(), &dummy);
		if (!size) return L"";

		std::vector<BYTE> data(size);
		if (!GetFileVersionInfoW(asFilePath.c_str(), 0, size, data.data()))
			return L"";

		void* value = nullptr; UINT len = 0;

		struct LANGANDCODEPAGE { WORD wLanguage, wCodePage; } *lpTrans = nullptr;
		UINT cbTrans = 0;
		if (VerQueryValueW(data.data(), L"\\VarFileInfo\\Translation", (LPVOID*)&lpTrans, &cbTrans))
		{
			const UINT count = cbTrans / sizeof(LANGANDCODEPAGE);

			for (UINT i = 0; i < count; ++i)
			{
				wchar_t sub[128];

				swprintf_s(sub, L"\\StringFileInfo\\%04x%04x\\OriginalFilename", lpTrans[i].wLanguage, lpTrans[i].wCodePage);

				if (VerQueryValueW(data.data(), sub, &value, &len) && value && len > 1)
				{
					return tWString(static_cast<const wchar_t*>(value), len - 1);
				}
			}
		}

		if (VerQueryValueW(data.data(), L"\\StringFileInfo\\040904b0\\OriginalFilename", &value, &len) && len > 1)
			return tWString(static_cast<const wchar_t*>(value), len - 1);
		if (VerQueryValueW(data.data(), L"\\StringFileInfo\\040904e4\\OriginalFilename", &value, &len) && len > 1)
			return tWString(static_cast<const wchar_t*>(value), len - 1);

		return L"";
	}

	//-----------------------------------------------------------------------

	void cPlatform::FindFilesInDir(tWStringList& alstStrings, const tWString& asDir, const tWString& asMask, bool abAddHidden)
	{
		//these windows functions only works with "\".. sucks ...
		tWString sDir = cString::ReplaceCharToW(asDir,_W("/"),_W("\\"));

		int lLastMaskAsteriskPos = cString::GetLastStringPosW(asMask, _W("*"));
		tWString sMaskExt = cString::ToLowerCaseW(cString::SubW(asMask,lLastMaskAsteriskPos+2));
		bool bMaskNotNull = (sMaskExt!=_W(""));

		//Get the search string
		wchar_t sSpec[256];

		if (sDir.empty())
			swprintf(sSpec, 256, _W("%s"), asMask.c_str());
		else
		{
			wchar_t end = sDir[sDir.size() - 1];
			if (end == _W('\\') || end == _W('/'))
				swprintf(sSpec, 256, _W("%s%s"), sDir.c_str(), asMask.c_str());
			else
			{
				//these windows functions only works with "\".. sucks ...
				swprintf(sSpec, 256, _W("%s\\%s"), sDir.c_str(), asMask.c_str());
			}
		}

		//The needed structs
		intptr_t lHandle;
		struct _wfinddata_t FileInfo;
		

		//Find the first file:
		lHandle = _wfindfirst(sSpec, &FileInfo );
		if(lHandle==-1L)return;

		//Check so it is not a subdir
		if((FileInfo.attrib & _A_SUBDIR)==0 && (abAddHidden || (FileInfo.attrib & _A_HIDDEN)==0) )
		{
			if(bMaskNotNull)
			{
				if(cString::ToLowerCaseW(cString::GetFileExtW(FileInfo.name))==sMaskExt) alstStrings.push_back(FileInfo.name);
			}
			else
				alstStrings.push_back(FileInfo.name);
		}

		//Get the other files.
		while( _wfindnext( lHandle, &FileInfo ) == 0 )
		{
			if((FileInfo.attrib & _A_SUBDIR)==0 && (abAddHidden || (FileInfo.attrib & _A_HIDDEN)==0) )
			{
				if(bMaskNotNull)
				{
					if(cString::ToLowerCaseW(cString::GetFileExtW(FileInfo.name))==sMaskExt) alstStrings.push_back(FileInfo.name);
				}
				else
					alstStrings.push_back(FileInfo.name);
			}
		}

		//Close the handle to release reosuces and unlock files
		_findclose(lHandle);
	}

	//-----------------------------------------------------------------------

	tWString cPlatform::FindFileInDir(const tWString& asDirectory, const tWString& asFilename)
	{
		tWString sDirectory = asDirectory;

		if (sDirectory.empty())
			sDirectory = _W(".");

		sDirectory = cPlatform::GetFullFilePath(sDirectory);

		// Search files in this directory
		tWStringList lstFiles;
		cPlatform::FindFilesInDir(lstFiles, sDirectory, _W("*.*"), false);

		tWString sWantedFile = cString::ToLowerCaseW(asFilename);

		for (tWStringList::iterator it = lstFiles.begin(); it != lstFiles.end(); ++it)
		{
			if (cString::ToLowerCaseW(*it) == sWantedFile)
			{
				tWString sFilePath = sDirectory;

				if (sFilePath[sFilePath.size() - 1] != _W('\\') &&
					sFilePath[sFilePath.size() - 1] != _W('/'))
				{
					sFilePath += _W("\\");
				}

				sFilePath += *it;

				return cPlatform::GetFullFilePath(sFilePath);
			}
		}

		// Search subfolders
		tWStringList lstFolders;
		cPlatform::FindFoldersInDir(lstFolders, sDirectory, false, false);

		for (tWStringList::iterator it = lstFolders.begin(); it != lstFolders.end(); ++it)
		{
			if (*it == _W(".") || *it == _W(".."))
				continue;

			tWString sSubDirectory = sDirectory;

			if (sSubDirectory[sSubDirectory.size() - 1] != _W('\\') &&
				sSubDirectory[sSubDirectory.size() - 1] != _W('/'))
			{
				sSubDirectory += _W("\\");
			}

			sSubDirectory += *it;
			sSubDirectory = cPlatform::GetFullFilePath(sSubDirectory);

			tWString sFoundPath = cPlatform::FindFileInDir(sSubDirectory, asFilename);

			if (sFoundPath.empty() == false)
				return sFoundPath;
		}

		return _W("");
	}

	//-----------------------------------------------------------------------

	static bool IsGoodFolder(struct _wfinddata_t* pFileInfo, bool abAddHidden, bool abAddUpFolder)
	{
		if( (pFileInfo->attrib & _A_SUBDIR) ==0) return false;
		if( abAddHidden==false && (pFileInfo->attrib & _A_HIDDEN)) return false;

		tWString sName = pFileInfo->name;
		if( sName == _W("..") ) return abAddUpFolder;
		if( sName == _W(".") ) return false;

		return true;
	}

	void cPlatform::FindFoldersInDir(tWStringList &alstStrings,const tWString& asDir, bool abAddHidden, bool abAddUpFolder)
	{
		//these windows functions only works with "\".. sucks ...
		tWString sDir = cString::ReplaceCharToW(asDir,_W("/"),_W("\\"));

		//Get the search string
		wchar_t sSpec[256];
		wchar_t end = sDir[sDir.size()-1];

		if(end == _W('\\') || end== _W('/'))
			swprintf(sSpec,256,_W("%s%s"),sDir.c_str(),_W("*.*"));
		else
		{
			//these windows functions only works with "\".. sucks ...
			swprintf(sSpec,256,_W("%s\\%s"),sDir.c_str(),_W("*.*"));
		}

		//The needed structs
		intptr_t lHandle;
		struct _wfinddata_t FileInfo;

		//Find the first file:
		lHandle = _wfindfirst(sSpec, &FileInfo );
		if(lHandle==-1L)return;

		//Check so it IS a sub dir
		if( IsGoodFolder(&FileInfo, abAddHidden, abAddUpFolder))
		{
			alstStrings.push_back(FileInfo.name);
		}

		//Get the other files.
		while( _wfindnext( lHandle, &FileInfo ) == 0 )
		{
			if( IsGoodFolder(&FileInfo, abAddHidden, abAddUpFolder) )
			{
				alstStrings.push_back(FileInfo.name);
			}

		}
		
		//Close the handle to release reosuces and unlock files
		_findclose(lHandle);
	}

	//-----------------------------------------------------------------------

	tWStringList cPlatform::FindExecutablesInDir(const tWString& asDir)
	{
		tWStringList lstAll;
		FindFilesInDir(lstAll, asDir, L"*", false);

		tWStringList lstExe;
		for (const tWString& sPath : lstAll)
		{
			if (cString::GetFileExtW(sPath) == _W("exe"))
				lstExe.push_back(sPath);
		}
		return lstExe;
	}

	tWString cPlatform::FindExecutableByOriginalName(const tWString& asExeName, const tWString& asDir)
	{
		tWStringList lstExes = cPlatform::FindExecutablesInDir(asDir);

		for (const tWString& sPath : lstExes)
		{
			if (_wcsicmp(cString::GetFileNameW(sPath).c_str(), asExeName.c_str()) == 0)
				return sPath;

			tWString sOrig = cPlatform::FileOriginalName(sPath);

			if (_wcsicmp(sOrig.c_str(), asExeName.c_str()) == 0)
				return sPath;
		}
		return L"";
	}

	//-----------------------------------------------------------------------

	tWString cPlatform::FindParentDirectoryContainingFile(const tWString& asPath, const tWString& asFileName)
	{
		if (asPath.empty() || asFileName.empty())
			return _W("");

		tWString sPath = cString::ReplaceCharToW(asPath, _W("\\"), _W("/"));

		bool bDrive = sPath.size() >= 2 && sPath[1] == L':';

		if (bDrive && (sPath.size() < 3 || sPath[2] != L'/'))
			return _W("");

		if (!bDrive && sPath[0] != L'/')
		{
			tWString sWorkingDir = cString::ReplaceCharToW(GetWorkingDir(), _W("\\"), _W("/"));

			if (sWorkingDir.empty())
				return _W("");

			sPath = cString::AddSlashAtEndW(sWorkingDir) + sPath;
		}

		size_t lRootSize = 0;

		if (sPath.size() >= 3 && sPath[1] == L':' && sPath[2] == L'/')
		{
			// Drive
			lRootSize = 3;
		}
		else if (sPath.size() >= 2 && sPath[0] == L'/' && sPath[1] == L'/')
		{
			// UNC
			size_t lServerEnd = sPath.find(L'/', 2);

			if (lServerEnd == tWString::npos || lServerEnd == 2 || lServerEnd + 1 >= sPath.size())
				return _W("");

			size_t lShareEnd = sPath.find(L'/', lServerEnd + 1);

			if (lShareEnd == lServerEnd + 1)
				return _W("");

			lRootSize = lShareEnd == tWString::npos ? sPath.size() : lShareEnd + 1;
		}
		else if (sPath[0] == L'/')
		{
			lRootSize = 1;
		}
		else
		{
			return _W("");
		}

		tWString sDir = sPath.substr(0, lRootSize);

		for (size_t i = lRootSize; i < sPath.size();)
		{
			size_t lEnd = sPath.find(L'/', i);

			if (lEnd == tWString::npos)
				lEnd = sPath.size();

			tWString sPart = sPath.substr(i, lEnd - i);

			if (sPart == _W(".."))
			{
				if (sDir.size() > lRootSize)
				{
					size_t lParent = sDir.find_last_of(L'/');
					sDir.resize(lParent < lRootSize ? lRootSize : lParent);
				}
			}
			else if (!sPart.empty() && sPart != _W("."))
			{
				sDir = cString::AddSlashAtEndW(sDir) + sPart;
			}

			i = lEnd + 1;
		}

		// If a file, begin in its directory
		if (FileExists(sDir))
		{
			size_t lSlash = sDir.find_last_of(L'/');

			if (lSlash == tWString::npos)
				return _W("");

			sDir.resize(lSlash < lRootSize ? lRootSize : lSlash);
		}
		else if (!FolderExists(sDir))
		{
			return _W("");
		}

		// Search upward for the specified file
		while (!sDir.empty())
		{
			tWString sFolder = cString::AddSlashAtEndW(sDir);

			if (FileExists(sFolder + asFileName))
				return sFolder;

			if (sDir.size() <= lRootSize)
				break;

			size_t lSlash = sDir.find_last_of(L'/');

			if (lSlash == tWString::npos)
				break;

			sDir.resize(lSlash < lRootSize ? lRootSize : lSlash);
		}

		return _W("");
	}

	//-----------------------------------------------------------------------

	tWString cPlatform::GetWorkingDir()
	{
		wchar_t* buffer;
		if((buffer = _wgetcwd(NULL, 0)) == NULL)
			return tWString();
		
		auto result = tWString(buffer);
		free(buffer);
		return result;
	}

	//-----------------------------------------------------------------------

	//////////////////////////////////////////////////////////////////////////
	// APPLICATION
	//////////////////////////////////////////////////////////////////////////


	//-----------------------------------------------------------------------

	unsigned long cPlatform::GetApplicationTime()
	{
		return SDL_GetTicks();
	}

	double cPlatform::GetApplicationTimeDouble()
	{
		static const Uint64 lStart  = SDL_GetPerformanceCounter();
		const Uint64 lNow			= SDL_GetPerformanceCounter();
		const Uint64 fFreq			= SDL_GetPerformanceFrequency();

		return (double)(lNow - lStart) / (double)fFreq;
	}

	//-----------------------------------------------------------------------

	void cPlatform::Sleep ( const unsigned int alMillisecs )
	{
		SDL_Delay ( alMillisecs );
	}

	//-----------------------------------------------------------------------

	//////////////////////////////////////////////////////////////////////////
	// DIALOG
	//////////////////////////////////////////////////////////////////////////

	//-----------------------------------------------------------------------
	
	void cPlatform::CreateMessageBoxBase(eMsgBoxType eType, const wchar_t* asCaption, const wchar_t* fmt, va_list ap)
	{
		wchar_t text[2048];

		if (fmt == NULL)
			return;	
		vswprintf(text, 2047, fmt, ap);

		tWString sMess = _W("");

		sMess += text;

		UINT lType = MB_OK;

		switch (eType)
		{
		case eMsgBoxType_Info:
			lType += MB_ICONINFORMATION;
			break;
		case eMsgBoxType_Error:
			lType += MB_ICONERROR;
			break;
		case eMsgBoxType_Warning:
			lType += MB_ICONWARNING;
			break;
		default:
			break;
		}

		MessageBox( NULL, sMess.c_str(), asCaption, lType );
	}
	
	//-----------------------------------------------------------------------

	//////////////////////////////////////////////////////////////////////////
	// SYSTEM STATS
	//////////////////////////////////////////////////////////////////////////

	//-----------------------------------------------------------------------

	ePlatform cPlatform::GetPlatform()
	{
		return ePlatform_Win32;
	}

	//-----------------------------------------------------------------------

	tString cPlatform::msName = "Win32";

	//-----------------------------------------------------------------------

	iTimer * cPlatform::CreateTimer()
	{
		return hplNew(cTimerSDL, () );
	}
	
	//-----------------------------------------------------------------------

	cDate cPlatform::GetDate()
	{
		time_t lTime;
		time(&lTime);

		struct tm* pClock;
		pClock = localtime(&lTime);

		return DateFromGMTime(pClock);		
	}

	//-----------------------------------------------------------------------

	void cPlatform::CopyTextToClipboard(const tWString &asText)
	{
		if(!OpenClipboard(NULL))
			return;

		EmptyClipboard();

		HGLOBAL clipbuffer = GlobalAlloc(GMEM_MOVEABLE, (asText.size()+1) * sizeof(wchar_t));
		if(clipbuffer)
		{
			wchar_t* pBuffer = (wchar_t*)GlobalLock(clipbuffer);
			if(pBuffer)
			{
				wcscpy(pBuffer, asText.c_str());
				GlobalUnlock(clipbuffer);
				SetClipboardData(CF_UNICODETEXT, clipbuffer);
			}
		}

		CloseClipboard();
	}

	//-----------------------------------------------------------------------

	tWString cPlatform::LoadTextFromClipboard()
	{
		tWString sText=_W("");
		OpenClipboard(NULL);

		HGLOBAL clipbuffer = GetClipboardData(CF_UNICODETEXT);

		wchar_t *pBuffer = (wchar_t*)GlobalLock(clipbuffer);

		if(pBuffer != NULL) sText = pBuffer;

		GlobalUnlock(clipbuffer); 

		CloseClipboard();

		return sText;
	}

	//-----------------------------------------------------------------------

	tWString cPlatform::GetSystemSpecialPath(eSystemPath aPathType)
	{
		tWString sOutput = _W("");
		
		///////////////////////////
		//Get the correction WIN32 varaible
		int type;
		switch(aPathType)
		{
		case eSystemPath_Personal:	type = CSIDL_PERSONAL;
			break;
		default: return _W("");
		}

		///////////////////////////
		//Get string
		TCHAR sPath[2048];
		if(SUCCEEDED(SHGetFolderPath(NULL, type | CSIDL_FLAG_CREATE, NULL,0,sPath))) 
		{
			sOutput = tWString(sPath);
		}
		else
		{
			return _W("");
		}
		
		///////////////////////////////////////
		//Make sure the last char is a separator
		if(	cString::GetLastCharW(sOutput) != _W("/") && 
			cString::GetLastCharW(sOutput) != _W("\\"))
		{
			sOutput += _W("/");
		}

		return sOutput;
	}

	//-----------------------------------------------------------------------

	unsigned long cPlatform::GetSystemAvailableDrives()
	{
		return _getdrives();
	}

	//-----------------------------------------------------------------------

	void cPlatform::GetAvailableVideoModes(tVideoModeVec &avDestVidModes, int alMinBpp, int alMinRefreshRate)
	{
		bool bSkipBppCheck = (alMinBpp==-1);
		bool bSkipRateCheck = (alMinRefreshRate==-1);

		avDestVidModes.clear();

		DEVMODE mode = {};
		mode.dmSize = sizeof(DEVMODE);
		int lModeCounter=0;
		while(EnumDisplaySettings(NULL, lModeCounter, &mode))
		{
			if((bSkipBppCheck || alMinBpp<=(int)mode.dmBitsPerPel) &&
				(bSkipRateCheck || alMinRefreshRate<=(int)mode.dmDisplayFrequency))
			{
				avDestVidModes.push_back(cVideoMode(cVector2l(mode.dmPelsWidth, mode.dmPelsHeight),
													mode.dmBitsPerPel,
													mode.dmDisplayFrequency));
			}

			++lModeCounter;
		}

		sort(avDestVidModes.begin(), avDestVidModes.end(), VideoComp());
	}

	tWString cPlatform::GetDisplayName(int alDisplay)
	{
		return _W("");
	}
	
	void cPlatform::GetDisplayResolution(int alDisplay, int& alHorizontal, int& alVertical)
	{
		if(alDisplay != 0) 
		{
			///////////
			// Only main monitor supported
			alHorizontal = -1;
			alVertical = -1;
		}
		else
		{
			///////////
			// Get current screen resolution
			RECT desktop;
			HWND pDesktop = GetDesktopWindow();
			GetWindowRect(pDesktop, &desktop);

			alHorizontal = desktop.right;
			alVertical = desktop.bottom;
		}
	}

	//-----------------------------------------------------------------------

	//////////////////////////////////////////////////////////////////////////
	// SYSTEM COMMANDS
	//////////////////////////////////////////////////////////////////////////

	//-----------------------------------------------------------------------

	void cPlatform::OpenBrowserWindow ( const tWString& asURL )
	{
		ShellExecute ( NULL, _W("open"), asURL.c_str(), NULL, NULL, SW_SHOWNORMAL );
	}

	//-----------------------------------------------------------------------

	bool cPlatform::RunProgram( const tWString& asPath, const tWString& asParams )
	{
		PROCESS_INFORMATION pi;
		STARTUPINFO si;
		
		memset(&si,0,sizeof(si));
		si.cb= sizeof(si);
		si.wShowWindow = SW_SHOW;

		tWString sCommandLine = asPath + _W(" ") + asParams;

		bool result = CreateProcess(asPath.c_str(), (LPWSTR)sCommandLine.c_str(), NULL, NULL, false, 0, NULL, NULL, &si, &pi) == TRUE;

		CloseHandle(pi.hProcess);
		CloseHandle(pi.hThread);

		return result;
	}

	//-----------------------------------------------------------------------

	bool cPlatform::RunCloneProgram(const tWString& asArgs)
	{
		wchar_t exePath[MAX_PATH];
		GetModuleFileNameW(nullptr, exePath, MAX_PATH);

		tWString cmd = L"\"";
		cmd += exePath;
		cmd += L"\" ";
		cmd += asArgs;

		STARTUPINFOW si = { sizeof(si) };
		PROCESS_INFORMATION pi{};
		BOOL ok = CreateProcessW(nullptr, &cmd[0], nullptr, nullptr, FALSE, 0, nullptr, nullptr, &si, &pi);
		if (ok) {
			CloseHandle(pi.hThread);
			CloseHandle(pi.hProcess);
		}
		return ok == TRUE;
	}

	//-----------------------------------------------------------------------

	bool cPlatform::OpenFileOnShell( const tWString& asPath, bool abOpenMaximized )
	{

		auto lStatusCode = (uintptr_t)ShellExecute(NULL, _W("open"), asPath.c_str(), NULL, NULL, abOpenMaximized ? SW_SHOWMAXIMIZED : SW_SHOWNORMAL);
		bool bRet = (lStatusCode > 32);

		tWString sMessage = _W("Cannot open file '") + asPath + _W("' - \n");
		switch(lStatusCode)
		{
		case SE_ERR_NOASSOC:
			sMessage += _W("No associated app found to open files of type: ") + cString::ToUpperCaseW(cString::GetFileExtW(asPath));
			break;
		case ERROR_FILE_NOT_FOUND:
		case ERROR_PATH_NOT_FOUND:
			sMessage += _W("File not found");
			break;
		};

		if(bRet==false)
			cPlatform::CreateMessageBox(eMsgBoxType_Error, _W("Error"), sMessage.c_str());

		return bRet;
	}

	//-----------------------------------------------------------------------

	//////////////////////////////////////////////////////////////////////////
	// THREADING
	//////////////////////////////////////////////////////////////////////////

	//-----------------------------------------------------------------------

	iThread* cPlatform::CreateThread(iThreadClass* apThreadClass)
	{
		iThread* pThread = hplNew(cThreadWin32, ());
		pThread->SetThreadClass(apThreadClass);

		return pThread;
	}

	//-----------------------------------------------------------------------

	iMutex* cPlatform::CreateMutEx()
	{
		return hplNew(cMutexWin32, ());
	}


	//-----------------------------------------------------------------------



}
