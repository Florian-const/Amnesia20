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

#include "impl/SqScript.h"
#include "system/String.h"
#include "math/Math.h"
#include "system/Platform.h"
#include "impl/scripthelper.h"

namespace hpl {


	//////////////////////////////////////////////////////////////////////////
	// STATIC FUNCS
	//////////////////////////////////////////////////////////////////////////

	static int IncludeCallback(const char* alInclude, const char* alFrom, CScriptBuilder* apCSBuilder, void*)
	{
		tString sBase = alFrom ? alFrom : "";
		size_t p1 = sBase.find_last_of('/');
		size_t p2 = sBase.find_last_of('\\');
		size_t lPos = (p1 == tString::npos) ? p2 : (p2 == tString::npos ? p1 : (p1 > p2 ? p1 : p2));
		tString sDirectory = (lPos == tString::npos) ? "" : sBase.substr(0, lPos + 1);
		tString sPath = sDirectory + alInclude;

		tWString sPathW = cString::To16Char(sPath);
		FILE* pFile = cPlatform::OpenFile(sPathW, _W("rb"));
		if (!pFile) {
			Error("Couldn't include script file '%s'!\n", sPath.c_str());
			return -1;
		}

		fseek(pFile, 0, SEEK_END);
		long lLen = ftell(pFile);
		if (lLen < 0) { 
			Error("Include read failed: ftell() error for '%s'\n", sPath.c_str());
			fclose(pFile); 
			return -1; 
		}
		fseek(pFile, 0, SEEK_SET);

		tString sCode;  
		sCode.resize((size_t)lLen + 1, '\0');
		if (lLen && fread(&sCode[0], (size_t)lLen, 1, pFile) != 1) { 
			Error("Include read failed: fread() error for '%s'\n", sPath.c_str());
			fclose(pFile); 
			return -1; 
		}
		fclose(pFile);

		return apCSBuilder->AddSectionFromMemory(sCode.c_str(), sPath.c_str()) < 0 ? -1 : 0;
	}

	//-----------------------------------------------------------------------

	//////////////////////////////////////////////////////////////////////////
	// CONSTRUCTORS
	//////////////////////////////////////////////////////////////////////////

	//-----------------------------------------------------------------------

	cSqScript::cSqScript(const tString& asName,asIScriptEngine *apScriptEngine,
							cScriptOutput *apScriptOutput, int alHandle)
		: iScript(asName, _W(""))
	{
		mpScriptEngine = apScriptEngine;
		mpScriptOutput = apScriptOutput;
		mlHandle = alHandle;

		mpScriptBuilder = hplNew(CScriptBuilder, ());
		mpScriptBuilder->SetIncludeCallback(IncludeCallback, nullptr);

		mpContext = mpScriptEngine->CreateContext();

		//Create a unique module name
		msModuleName = "Module_"+cString::ToString(cMath::RandRectl(0,1000000))+
						"_"+cString::ToString(mlHandle);

	}

	cSqScript::~cSqScript()
	{
		hplDelete(mpScriptBuilder);
		mpScriptEngine->DiscardModule(msModuleName.c_str());
		mpContext->Release();
	}

	//-----------------------------------------------------------------------

	//////////////////////////////////////////////////////////////////////////
	// PUBLIC METHODS
	//////////////////////////////////////////////////////////////////////////

	//-----------------------------------------------------------------------
	
	bool cSqScript::CreateFromFile(const tWString& asFileName, tString *apCompileMessages)
	{
		SetFullPath(asFileName);

		if (apCompileMessages)
			apCompileMessages->clear();

		mpScriptOutput->Clear();

		if (mpScriptEngine->GetModule(msModuleName.c_str(), asGM_ONLY_IF_EXISTS))
			mpScriptEngine->DiscardModule(msModuleName.c_str());

		if (mpScriptBuilder->StartNewModule(mpScriptEngine, msModuleName.c_str()) < 0)
		{
			if (apCompileMessages) *apCompileMessages = mpScriptOutput->GetMessage();
			Error("Couldn't start new module '%s'!\n", msModuleName.c_str());
			mpScriptOutput->Clear();
			return false;
		}

		tString sFileName8 = cString::To8Char(asFileName);
		if (mpScriptBuilder->AddSectionFromFile(sFileName8.c_str()) < 0)
		{
			if (apCompileMessages) *apCompileMessages = mpScriptOutput->GetMessage();
			Error("Couldn't add script '%s'!\n", sFileName8.c_str());
			mpScriptOutput->Clear();
			return false;
		}

		if (mpScriptBuilder->BuildModule() < 0)
		{
			if (apCompileMessages)
				*apCompileMessages = mpScriptOutput->GetMessage();

			Error("Couldn't build script '%s'!\n", sFileName8.c_str());
			Log("------- SCRIPT OUTPUT BEGIN --------------------------\n");
			mpScriptOutput->Display();
			mpScriptOutput->Clear();
			Log("------- SCRIPT OUTPUT END ----------------------------\n");
			return false;
		}

		mpModule = mpScriptEngine->GetModule(msModuleName.c_str(), asGM_ONLY_IF_EXISTS);
		if (!mpModule)
		{
			if (apCompileMessages) *apCompileMessages = mpScriptOutput->GetMessage();
			Error("Couldn't create script module '%s'!\n", msModuleName.c_str());
			mpScriptOutput->Clear();
			return false;
		}

		if (apCompileMessages)
			*apCompileMessages = mpScriptOutput->GetMessage();

		mpScriptOutput->Clear();
		return true;
	}

	//-----------------------------------------------------------------------

	int cSqScript::GetFuncHandle(const tString& asFunc)
	{
		return mpModule->GetFunctionIdByName(asFunc.c_str());
	}

	//-----------------------------------------------------------------------

	void cSqScript::AddArg(const tString& asArg)
	{

	}

	//-----------------------------------------------------------------------

	bool cSqScript::Run(const tString& asFuncLine)
	{
		ExecuteString(mpScriptEngine, asFuncLine.c_str(), mpModule);

		return true;
	}

	
	//-----------------------------------------------------------------------

	bool cSqScript::RunFuncFloat(const tString& asFuncName, float asFloatArg0)
	{
		int alHandle = mpModule->GetFunctionIdByName(asFuncName.c_str());
		if (alHandle == asNO_FUNCTION) {
			return false;
		}

		mpContext->Prepare(alHandle);
		mpContext->SetArgFloat(0, asFloatArg0);
		mpContext->Execute();

		return true;
	}

	//-----------------------------------------------------------------------

	bool cSqScript::Run(int alHandle)
	{
		mpContext->Prepare(alHandle);

		/* Set all the args here */

		mpContext->Execute();

		return true;
	}

	//-----------------------------------------------------------------------

	//////////////////////////////////////////////////////////////////////////
	// PRIVATE METHODS
	//////////////////////////////////////////////////////////////////////////


	//-----------------------------------------------------------------------

	//////////////////////////////////////////////////////////////////////////
	// STATIC PRIVATE METHODS
	//////////////////////////////////////////////////////////////////////////

	//-----------------------------------------------------------------------

	//-----------------------------------------------------------------------

}
