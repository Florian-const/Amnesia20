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

//#include <vld.h>
//Use this to check for memory leaks!

#ifdef _WIN32
#pragma comment(lib, "angelscript.lib")
#define UNICODE
#include <windows.h>
#include <shlobj.h>
#endif

#define _UNICODE

#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <time.h>
#include <sys/stat.h>
#include <sstream>
#include <fstream>
#include <string>

#include "impl/LowLevelSystemSDL.h"
#include "impl/SqScript.h"
#include "system/Platform.h"
#include "angelscript_addons.h"

#include "SDL2/SDL.h"

#include "impl/scriptstring.h"

#include "system/String.h"
#include "system/JSON.h"

#ifndef _WIN32
#include <clocale>
#include <langinfo.h>
#include <unistd.h>
#endif

// Include for using the versioning header
//#include "BuildID_HPL2_0.h"

// @todo redo this prototype to take a tStringVec instead

#ifndef IGNORE_HPL_MAIN
extern int hplMain(const hpl::tString &asCommandLine);

#ifdef _WIN32
#include <windows.h>
int WINAPI WinMain(
		_In_ HINSTANCE hInstance,
		_In_opt_ HINSTANCE hPrevInstance,
		_In_ LPSTR lpCmdLine,
		_In_ int nCmdShow)
{
	return hplMain(lpCmdLine);
}
#else
int main(int argc, char *argv[])
{
#ifdef __linux__
	if(!std::setlocale(LC_CTYPE, "")) {
		fprintf(stderr, "Can't set the specified locale! Check LANG, LC_CTYPE, LC_ALL.\n");
		return 1;
	}
	char *charset = nl_langinfo(CODESET);
	bool utf8_mode = (strcasecmp(charset, "UTF-8") == 0);
	if (!utf8_mode) {
		fprintf(stderr, "UTF-8 Charset %s available.\nCurrent LANG is %s\nCharset: %s\n",
			utf8_mode ? "is" : "not",
			getenv("LANG"), charset);
	}
#endif

	bool cwd = false;
	hpl::tString cmdline = "";
	for (int i=1; i < argc; i++) {
        if (strcmp(argv[i], "-cwd") == 0) {
            cwd = true;
        } else if (strncmp(argv[i], "-psn", 4) == 0) {
            // skip "finder" process number
		} else {
			if (cmdline.length()>0) {
				cmdline.append(" ").append(argv[i]);
			} else {
				cmdline.append(argv[i]);
			}
		}
	}

	if (!cwd) {
        hpl::tString dataDir = hpl::cPlatform::GetDataDir();

        chdir(dataDir.c_str());
	}

	return hplMain(cmdline);
}
#endif
#endif

namespace hpl {

	//-----------------------------------------------------------------------

	//////////////////////////////////////////////////////////////////////////
	// LOG WRITER
	//////////////////////////////////////////////////////////////////////////

	//-----------------------------------------------------------------------

	static cLogWriter gLogWriter(_W("hpl.log"));
	static cLogWriter gUpdateLogWriter(_W("hpl_update.log"));

	static tStringVec gvEmptyString = tStringVec();

	//-----------------------------------------------------------------------
	
	cLogWriter::cLogWriter(const tWString& asFileName)
	{
		msFileName = asFileName;
		mpFile = NULL;
	}

	cLogWriter::~cLogWriter()
	{
		if(mpFile) fclose(mpFile);
	}

	void cLogWriter::Write(const tString& asMessage)
	{
#ifdef _WIN32
		OutputDebugStringA(asMessage.c_str());
#endif

		if(!mpFile) ReopenFile();
		
		if(mpFile)
		{
			fprintf(mpFile, "%s", asMessage.c_str());
			fflush(mpFile);
		}
	}

	void cLogWriter::Clear()
	{
		ReopenFile();
		if(mpFile) fflush(mpFile);
	}

	//-----------------------------------------------------------------------


	void cLogWriter::SetFileName(const tWString& asFile)
	{
		if(msFileName == asFile) return;

		msFileName = asFile;
		if(mpFile) ReopenFile();
	}

	//-----------------------------------------------------------------------


	void cLogWriter::ReopenFile()
	{
		if(mpFile) fclose(mpFile);
						
		#ifdef _WIN32
			mpFile = _wfopen(msFileName.c_str(),_W("w"));
		#else
			mpFile = fopen(cString::To8Char(msFileName).c_str(),"w");
		#endif
	}


	//-----------------------------------------------------------------------

	//////////////////////////////////////////////////////////////////////////
	// LOG FUNCTIONS
	//////////////////////////////////////////////////////////////////////////
	
	//-----------------------------------------------------------------------

	static tLogMessageCallbackFunc gpLogMessageCallbackFunc=NULL;

	//-----------------------------------------------------------------------
	
	void SetLogFile(const tWString &asFile)
	{
		gLogWriter.SetFileName(asFile);
	}

	//-----------------------------------------------------------------------

	void FatalError(const char* fmt,... )
	{
		char text[4096];
		va_list ap;	
		if (fmt == NULL)
			return;	
		va_start(ap, fmt);
		vsprintf(text, fmt, ap);
		va_end(ap);

		tString sMess = "FATAL ERROR: ";
		sMess += text;
		gLogWriter.Write(sMess);

		if(gpLogMessageCallbackFunc) gpLogMessageCallbackFunc(eLogOutputType_FatalError, sMess.c_str());

#if defined(__APPLE__) || defined(__linux__)
		SDL_Quit();
#endif
		cPlatform::CreateMessageBox(eMsgBoxType_Error, _W("FATAL ERROR"), _W("%ls"), cString::To16Char(sMess).c_str());

		exit(1);
	}

	//-----------------------------------------------------------------------

	void Error(const char* fmt, ...)
	{
		char text[2048];

		if (fmt == NULL)
			return;

		va_list ap;
		va_start(ap, fmt);

		vsnprintf(text, sizeof(text), fmt, ap);

		va_end(ap);

		tString sMess = "ERROR: ";
		sMess += text;
		gLogWriter.Write(sMess);

		if (gpLogMessageCallbackFunc)
			gpLogMessageCallbackFunc(
				eLogOutputType_Error, sMess.c_str());
	}

	//-----------------------------------------------------------------------


	void Warning(const char* fmt, ...)
	{
		char text[2048];
		va_list ap;	
		if (fmt == NULL)
			return;	
		va_start(ap, fmt);
		vsprintf(text, fmt, ap);
		va_end(ap);

		tString sMess = "WARNING: ";
		sMess += text;
		gLogWriter.Write(sMess);

		if(gpLogMessageCallbackFunc) gpLogMessageCallbackFunc(eLogOutputType_Warning, sMess.c_str());
	}

	//-----------------------------------------------------------------------


	void Log(const char* fmt, ...)
	{
		char text[4096];
		va_list ap;	
		if (fmt == NULL)
			return;	
		va_start(ap, fmt);
		vsprintf(text, fmt, ap);
		va_end(ap);

		tString sMess = "";
		sMess += text;
		gLogWriter.Write(sMess);

		if(gpLogMessageCallbackFunc) gpLogMessageCallbackFunc(eLogOutputType_Normal, sMess.c_str());
	}

	//-----------------------------------------------------------------------

	static bool gbUpdateLogIsActive;
	void SetUpdateLogFile(const tWString &asFile)
	{
		gUpdateLogWriter.SetFileName(asFile);
	}

	void ClearUpdateLogFile()
	{
		if(!gbUpdateLogIsActive) return;

		gUpdateLogWriter.Clear();
	}

	void SetUpdateLogActive(bool abX)
	{
		gbUpdateLogIsActive =abX;
	}

	bool GetUpdateLogActive()
	{
		return gbUpdateLogIsActive;
	}

	//-----------------------------------------------------------------------

	void LogUpdate(const char* fmt, ...)
	{
		if(!gbUpdateLogIsActive) return;

		char text[2048];
		va_list ap;	
		if (fmt == NULL)
			return;	
		va_start(ap, fmt);
		vsprintf(text, fmt, ap);
		va_end(ap);

		tString sMess = "";
		sMess += text;
		gUpdateLogWriter.Write(sMess);
	}

	//-----------------------------------------------------------------------

	extern void SetLogMessageCallback(tLogMessageCallbackFunc apFunc)
	{
		gpLogMessageCallbackFunc = apFunc;
	}

	//-----------------------------------------------------------------------
	
	//////////////////////////////////////////////////////////////////////////
	// SCRIPT OUTPUT
	//////////////////////////////////////////////////////////////////////////

	//-----------------------------------------------------------------------

	void cScriptOutput::AddMessage(const asSMessageInfo* msg)
	{
		const tString sMessage = msg->message ? msg->message : "";

		////////////////////////////////
		// Candidate information belongs to the preceding error
		if (msg->type == asMSGTYPE_INFORMATION)
		{
			if (sMessage == "Candidates are:")
			{
				mbCandidateList = true;

				msMessage += "\t";
				msMessage += sMessage;
				msMessage += "\n";

				return;
			}

			if (mbCandidateList)
			{
				msMessage += "\t\t";
				msMessage += sMessage;
				msMessage += "\n";

				return;
			}
		}

		// Any normal diagnostic ends a candidate list
		mbCandidateList = false;

		char sMess[1024];

		tString type = "ERROR";
		if (msg->type == asMSGTYPE_WARNING)
			type = "WARN";
		else if (msg->type == asMSGTYPE_INFORMATION)
			type = "INFO";

		tString sSection = msg->section ? msg->section : "";

		int lFileExtPos = cString::GetFirstStringPos(sSection, ".hps");
		int lExtLen = 4;

		if (lFileExtPos == -1)
		{
			lFileExtPos = cString::GetFirstStringPos(sSection, ".chps");
			lExtLen = 5;
		}

		if (lFileExtPos != -1)
		{
			sSection = cString::GetFileName(cString::Sub(sSection, 0, lFileExtPos + lExtLen));
		}

		if (msMessage.empty() == false)
		{
			msMessage += "\n";
		}

		snprintf(sMess, sizeof(sMess),
			"%s in '%s' at line %d, column %d:\n\t%s\n",
			type.c_str(), sSection.c_str(),
			msg->row, msg->col, sMessage.c_str());

		msMessage += sMess;
	}

	//-----------------------------------------------------------------------

	void cScriptOutput::Display()
	{
		if(msMessage.size()>500)
		{
			while(msMessage.size() > 500)
			{
				tString sSub = msMessage.substr(0,500);
				msMessage = msMessage.substr(500);
				Log(sSub.c_str());
			}
			Log(msMessage.c_str());
		}
		else
		{
			Log(msMessage.c_str());
		}
	}
	//-----------------------------------------------------------------------

	void cScriptOutput::Clear()
	{
		msMessage = "";
		mbCandidateList = false;
	}
	
	//-----------------------------------------------------------------------

	
	//////////////////////////////////////////////////////////////////////////
	// CONSTRUCTORS
	//////////////////////////////////////////////////////////////////////////

	//-----------------------------------------------------------------------

	cLowLevelSystemSDL::cLowLevelSystemSDL()
	{
		mpScriptEngine = asCreateScriptEngine(ANGELSCRIPT_VERSION);
		if(mpScriptEngine==NULL)
		{
			Error("Failed to start angel script!\n");
		}
		
		mpScriptOutput = hplNew( cScriptOutput, () );
		mpScriptEngine->SetMessageCallback(asMETHOD(cScriptOutput,AddMessage), mpScriptOutput, asCALL_THISCALL);

		RegisterScriptString(mpScriptEngine);
		RegisterScriptArray(mpScriptEngine);

		mlHandleCount = 0;

		Log("-------- THE HPL ENGINE LOG ------------\n");
		//Log("Engine build ID %s\n\n", 
		//	GetBuildID_HPL2_0());

		//const char* pASLibOptions = asGetLibraryOptions();
		//Log(" AngelScript options: '%s'\n", pASLibOptions);
	}

	//-----------------------------------------------------------------------

	cLowLevelSystemSDL::~cLowLevelSystemSDL()
	{
		/*Release all runnings contexts */
		
		mpScriptEngine->Release();
		hplDelete(mpScriptOutput);

		//perhaps not the best thing to skip :)
		//if(gpLogWriter)	hplDelete(gpLogWriter);
		//gpLogWriter = NULL;
	}

	//-----------------------------------------------------------------------

	//////////////////////////////////////////////////////////////////////////
	// PUBLIC METHODS
	//////////////////////////////////////////////////////////////////////////
	
	//-----------------------------------------------------------------------

	
	iScript* cLowLevelSystemSDL::CreateScript(const tString& asName)
	{
		return hplNew( cSqScript, (asName,mpScriptEngine,mpScriptOutput,mlHandleCount++) );
	}

	//-----------------------------------------------------------------------

	bool cLowLevelSystemSDL::AddScriptFunc(const cScriptFuncDefinition& aDefinition, void* apFunc)
	{
		///////////////
		// Register
		const int lFuncId = mpScriptEngine->RegisterGlobalFunction(aDefinition.GetDeclaration().c_str(), asFUNCTION(apFunc), asCALL_STDCALL);

		///////////////
		// Fail
		if (lFuncId < 0)
		{
			Error("Couldn't add func '%s'\n", aDefinition.GetDeclaration().c_str());
			return false;
		}

		///////////////
		// Get params
		cScriptFuncDefinition scriptDef = aDefinition;

		tStringVec vParams;

		if (GetScriptParameterNames(scriptDef.GetDeclaration(), vParams))
		{
			scriptDef.SetParameterNames(vParams);
		}

		///////////////
		// Get params
		mvScriptFuncDefinitions.push_back(scriptDef);
		return true;
	}

	//-----------------------------------------------------------------------

	bool cLowLevelSystemSDL::AddScriptVar(const tString& asVarDecl, void *pVar)
	{
		if(mpScriptEngine->RegisterGlobalProperty(asVarDecl.c_str(),pVar)<0)
		{
			Error("Couldn't add var '%s'\n",asVarDecl.c_str());
			return false;
		}

		return true;
	}

	//-----------------------------------------------------------------------

	void WrappedScriptInfoText(std::ofstream& aOutput, const tString& asTag, const tString& asText)
	{
		if (asText.empty()) return;

		size_t lStart = 0;
		bool bFirstLine = true;

		while (lStart < asText.size())
		{
			const tString sRemainingText = cString::Sub(asText, (int)lStart);

			const int lNewLine = cString::GetFirstStringPos(sRemainingText, "\n");

			const tString sLine = (lNewLine < 0) ? sRemainingText : cString::Sub(sRemainingText, 0, lNewLine);

			if (bFirstLine)
			{
				aOutput << "/// "
					<< asTag.c_str()
					<< sLine.c_str()
					<< '\n';

				bFirstLine = false;
			}
			else
			{
				aOutput << "///   "
					<< sLine.c_str()
					<< '\n';
			}

			if (lNewLine < 0)
			{
				break;
			}

			lStart += static_cast<size_t>(lNewLine) + 1;
		}
	}

	bool cLowLevelSystemSDL::WriteScriptPredefined(const tWString& asOutputPath) const
	{
		if (asOutputPath.empty())
		{
			return false;
		}

		cPlatform::CreateDirectories(asOutputPath);

		const tString outputPath = cString::To8Char(cString::AddSlashAtEndW(asOutputPath, _W('\\')) + _W("as.predefined"));
		
		std::ofstream output(outputPath.c_str(), std::ios::out | std::ios::trunc);

		if (!output.is_open())
		{
			return false;
		}

		output	<< "\n\n"
				<< "//////////////////////////////////////////////////////\n"
				<< "// This file was generated automatically. Do not edit.\n\n";

		for (const cScriptFuncDefinition& sDef : mvScriptFuncDefinitions)
		{
			/////////////////////
			// Print func description
			WrappedScriptInfoText(output, "", sDef.GetDescription());

			/////////////////////
			// Print param descriptions
			const tStringVec& vParamNames = sDef.GetParameterNames();
			const tStringVec& vParamDescs = sDef.GetParameterDescriptions();

			const bool bValidParamDescs = !vParamDescs.empty() && (vParamNames.size() == vParamDescs.size());

			if (bValidParamDescs)
			{
				for (size_t i = 0; i < vParamNames.size(); ++i)
				{
					const tString sTag =
						"@param " + vParamNames[i] + " ";

					WrappedScriptInfoText(output, sTag, vParamDescs[i]);
				}
			}
			else if (!vParamDescs.empty())
			{
				Warning("Can't write parameter info for script function '%s': %d parameters, %d descriptions.\n",
					sDef.GetDeclaration().c_str(), static_cast<int>(vParamNames.size()), static_cast<int>(vParamDescs.size()));
			}

			/////////////////////
			// Print additional info
			if (!sDef.GetRemarks().empty())
			{
				WrappedScriptInfoText(output, "@remarks ",sDef.GetRemarks());
			}

			/////////////////////
			// Print declaration
			const tString& sDecl = sDef.GetDeclaration();
			output << sDecl.c_str();

			/////////////////////
			// Trailing ;
			if (sDecl.empty() || sDecl[sDecl.size() - 1] != ';')
			{
				output << ';';
			}

			output << "\n\n";
		}
		output.close();
		return !output.fail();
	}

	//-----------------------------------------------------------------------

	//////////////////////////////////////////////////////////////////////////
	// JSON SNIPPET GENERATOR
	//////////////////////////////////////////////////////////////////////////

	//-----------------------------------------------------------------------

	namespace
	{
		struct cSnippetParameter
		{
			tString msType;
			tString msName;
		};

		typedef std::vector<cSnippetParameter> tSnippetParameterVec;

		//-----------------------------------------------------------------------

		bool ShouldQuoteParameter(const tString& asType)
		{
			const tString sType = cString::ToLowerCase(cString::RemoveWhitespace(asType));
			return cString::GetFirstStringPos(sType, "string") >= 0;
		}

		//-----------------------------------------------------------------------

		bool ParseScriptDeclaration(const tString& asDeclaration, tString& asFunctionName, tString& asSnippetPrefix, tSnippetParameterVec& avParameters)
		{
			asFunctionName.clear();
			asSnippetPrefix.clear();
			avParameters.clear();

			/////////////////////
			// Find parameter list
			const int lOpenParen = cString::GetFirstStringPos(asDeclaration, "(");

			if (lOpenParen < 0)
			{
				return false;
			}

			const tString sAfterOpenParen = cString::Sub(asDeclaration, lOpenParen + 1);
			const int lCloseParenRelative = cString::GetFirstStringPos(sAfterOpenParen, ")");

			if (lCloseParenRelative < 0)
			{
				return false;
			}

			const int lCloseParen = lOpenParen + 1 + lCloseParenRelative;

			/////////////////////
			// Get function name
			size_t lNameEnd = lOpenParen;

			while (lNameEnd > 0 && cString::IsSpace(static_cast<unsigned char>(asDeclaration[lNameEnd - 1])))
			{
				--lNameEnd;
			}

			size_t lNameBegin = lNameEnd;

			while (lNameBegin > 0 && cString::IsAlNum(asDeclaration[lNameBegin - 1], true))
			{
				--lNameBegin;
			}

			if (lNameBegin == lNameEnd)
			{
				return false;
			}

			asFunctionName = cString::Sub(asDeclaration, (int)lNameBegin, (int)(lNameEnd - lNameBegin));

			/////////////////////
			// Completion prefix
			//asSnippetPrefix = asFunctionName + cString::Sub(asDeclaration, lOpenParen, lCloseParen - lOpenParen + 1) + ";";
			asSnippetPrefix = asFunctionName;

			const tString sParameterText = cString::Trim(cString::Sub(asDeclaration, lOpenParen + 1, lCloseParen - lOpenParen - 1));

			if (sParameterText.empty() || sParameterText == "void")
			{
				return true;
			}

			/////////////////////
			// Get parameters
			size_t lParameterStart = 0;

			while (lParameterStart < sParameterText.size())
			{
				const tString sRemainingParameters = cString::Sub(sParameterText, static_cast<int>(lParameterStart));

				const int lCommaRelative = cString::GetFirstStringPos(sRemainingParameters, ",");

				const tString sParameter = cString::Trim(lCommaRelative < 0 ? sRemainingParameters : cString::Sub(sRemainingParameters, 0, lCommaRelative));

				if (sParameter.empty())
				{
					return false;
				}

				/////////////////////
				// Separate parameter type and name
				size_t lNameEndInParameter = sParameter.size();

				while (lNameEndInParameter > 0 && cString::IsSpace(static_cast<unsigned char>(sParameter[lNameEndInParameter - 1])))
				{
					--lNameEndInParameter;
				}

				size_t lNameBeginInParameter = lNameEndInParameter;

				while (lNameBeginInParameter > 0 && cString::IsAlNum(sParameter[lNameBeginInParameter - 1], true))
				{
					--lNameBeginInParameter;
				}

				if (lNameBeginInParameter == lNameEndInParameter)
				{
					return false;
				}

				cSnippetParameter parameter;

				parameter.msName = cString::Sub(sParameter, static_cast<int>(lNameBeginInParameter), static_cast<int>(lNameEndInParameter - lNameBeginInParameter));

				parameter.msType = cString::Trim(cString::Sub(sParameter, 0, static_cast<int>(lNameBeginInParameter)));

				if (parameter.msType.empty())
				{
					return false;
				}

				avParameters.push_back(parameter);

				if (lCommaRelative < 0)
				{
					break;
				}

				lParameterStart += static_cast<size_t>(lCommaRelative) + 1;
			}

			return true;
		}

		//-----------------------------------------------------------------------

		/////////////////////
		// Example: AddTimer("${1:asName}", ${2:afTime}, "${3:asFunction}");$0
		tString BuildSnippetBody(const tString& asFunctionName, const tSnippetParameterVec& avParameters)
		{
			tString body = asFunctionName + "(";

			for (size_t i = 0; i < avParameters.size(); ++i)
			{
				if (i > 0)
				{
					body += ", ";
				}

				const cSnippetParameter& parameter = avParameters[i];

				const tString placeholder = "${" + cString::ToString((int)i + 1) + ":" + parameter.msName + "}";

				if (ShouldQuoteParameter(parameter.msType))
				{
					body += "\"" + placeholder + "\"";
				}
				else
				{
					body += placeholder;
				}
			}

			body += ");$0";

			return body;
		}

		//-----------------------------------------------------------------------

		void BuildParameterDescriptions(std::ofstream& aOutput, const tSnippetParameterVec& avParameters, const tStringVec& avDescriptions)
		{
			const bool bValid = avDescriptions.empty() || (avDescriptions.size() == avParameters.size());

			aOutput << "\t\t\"parameters\": [";

			if (!avParameters.empty())
			{
				aOutput << '\n';
			}

			for (size_t i = 0; i < avParameters.size(); ++i)
			{
				const cSnippetParameter& parameter = avParameters[i];

				const tString sLabel =
					parameter.msType + " " + parameter.msName;

				const tString sDescription = bValid && !avDescriptions.empty() ? avDescriptions[i] : "";

				aOutput
					<< "\t\t\t{\n"

					<< "\t\t\t\t\"name\": \""
					<< cJSON::EscapeString(parameter.msName).c_str()
					<< "\",\n"

					<< "\t\t\t\t\"label\": \""
					<< cJSON::EscapeString(sLabel).c_str()
					<< "\",\n"

					<< "\t\t\t\t\"description\": \""
					<< cJSON::EscapeString(sDescription).c_str()
					<< "\"\n"

					<< "\t\t\t}";

				if (i + 1 < avParameters.size())
				{
					aOutput << ',';
				}

				aOutput << '\n';
			}

			if (!avParameters.empty())
			{
				aOutput << "\t\t";
			}

			aOutput << ']';
		}

		//-----------------------------------------------------------------------

		tString BuildSnippetDescription(const cScriptFuncDefinition& aDefinition, const tSnippetParameterVec& avParameters)
		{
			tString sDesc = aDefinition.GetDeclaration();

			if (!aDefinition.GetDescription().empty())
			{
				if (!sDesc.empty())
				{
					sDesc += "\n\n";
				}

				sDesc += aDefinition.GetDescription();
			}

			const tStringVec& vParameterDescs = aDefinition.GetParameterDescriptions();

			if (!vParameterDescs.empty() && vParameterDescs.size() == avParameters.size())
			{
				for (size_t i = 0; i < avParameters.size(); ++i)
				{
					sDesc += "\n";
					sDesc += avParameters[i].msName;
					sDesc += ": ";
					sDesc += vParameterDescs[i];
				}
			}

			if (!aDefinition.GetRemarks().empty())
			{
				if (!sDesc.empty())
				{
					sDesc += "\n\n";
				}

				sDesc += aDefinition.GetRemarks();
			}

			return sDesc;
		}
	}

	//-----------------------------------------------------------------------

	bool cLowLevelSystemSDL::WriteScriptSnippets(const tWString& asOutputPath, bool abWriteParamSnippets) const
	{
		if (asOutputPath.empty())
		{
			return false;
		}

		cPlatform::CreateDirectories(asOutputPath);

		const tWString sFileName = abWriteParamSnippets ? _W("hpl20-script-api.json") : _W("hpl20.code-snippets");
		const tString sOutputPath = cString::To8Char(cString::AddSlashAtEndW(asOutputPath, _W('\\')) + sFileName);

		std::ofstream output(sOutputPath.c_str(), std::ios::out | std::ios::trunc);

		if (!output.is_open())
		{
			Error("Couldn't open snippet output file '%s'\n",sOutputPath.c_str());
			return false;
		}

		/////////////////////
		// Begin JSON
		output << "{\n";

		bool bFirstSnippet = true;

		for (const cScriptFuncDefinition& scriptDef : mvScriptFuncDefinitions)
		{
			tString sFunctionName;
			tString sSnippetPrefix;
			tSnippetParameterVec vParameters;

			if (!ParseScriptDeclaration(scriptDef.GetDeclaration(), sFunctionName, sSnippetPrefix, vParameters))
			{
				Warning("Couldn't generate snippet for declaration '%s'\n", scriptDef.GetDeclaration().c_str());

				continue;
			}
			/////////////////////
			// Build snippets
			const tString sBody = BuildSnippetBody(sFunctionName, vParameters);
			
			/////////////////////
			// Separate entries
			if (!bFirstSnippet)
			{
				output << ",\n";
			}

			bFirstSnippet = false;

			////////////////
			// Custom structure
			if (abWriteParamSnippets)
			{
				const tStringVec& vParamDescs = scriptDef.GetParameterDescriptions();

				const bool bValidParamDescs = vParamDescs.empty() || (vParamDescs.size() == vParameters.size());

				if (!bValidParamDescs)
				{
					Warning(
						"Can't write parameter descriptions for script function '%s': "
						"%d parameters, %d descriptions.\n",
						scriptDef.GetDeclaration().c_str(),
						static_cast<int>(vParameters.size()),
						static_cast<int>(vParamDescs.size()));
				}

				output
					<< "\t\""
					<< cJSON::EscapeString(scriptDef.GetDeclaration()).c_str()
					<< "\": {\n"

					<< "\t\t\"scope\": \"cpp\",\n"

					<< "\t\t\"prefix\": \""
					<< cJSON::EscapeString(sSnippetPrefix).c_str()
					<< "\",\n"

					<< "\t\t\"body\": \""
					<< cJSON::EscapeString(sBody).c_str()
					<< "\",\n"

					<< "\t\t\"description\": \""
					<< cJSON::EscapeString(scriptDef.GetDescription()).c_str()
					<< "\",\n";

				BuildParameterDescriptions(output, vParameters, (bValidParamDescs ? vParamDescs : gvEmptyString) );

				output
					<< ",\n"

					<< "\t\t\"remarks\": \""
					<< cJSON::EscapeString(scriptDef.GetRemarks()).c_str()
					<< "\"\n"

					<< "\t}";
				
			}
			////////////////
			// VSCode supported snippets
			else
			{
				const tString sDescription = BuildSnippetDescription(scriptDef, vParameters);
				const tString sSnippetKey = scriptDef.GetDeclaration();

				/////////////////////
				// Write entry
				output
					<< "\t\""
					<< cJSON::EscapeString(sSnippetKey).c_str()
					<< "\": {\n"

					<< "\t\t\"scope\": \"cpp\",\n"

					<< "\t\t\"prefix\": \""
					<< cJSON::EscapeString(sSnippetPrefix).c_str()
					<< "\",\n"

					<< "\t\t\"body\": [\n"
					<< "\t\t\t\""
					<< cJSON::EscapeString(sBody).c_str()
					<< "\"\n"
					<< "\t\t],\n"

					<< "\t\t\"description\": \""
					<< cJSON::EscapeString(sDescription).c_str()
					<< "\"\n"

					<< "\t}";
			}
		}

		output << "\n}\n";
		output.close();
		return !output.fail();
	}

	//-----------------------------------------------------------------------

	void cLowLevelSystemSDL::ClearScriptPredefinedDeclarations()
	{
		mvScriptFuncDefinitions.clear();
	}

	//-----------------------------------------------------------------------

	bool cLowLevelSystemSDL::GetScriptParameterNames(const tString& asDeclaration, tStringVec& avParameterNames) const
	{
		avParameterNames.clear();

		const int lOpenParen = cString::GetFirstStringPos(asDeclaration, "(");
		if (lOpenParen < 0) return false;

		const tString sAfterOpenParen = cString::Sub(asDeclaration, lOpenParen + 1);
		
		const int lCloseParen = cString::GetFirstStringPos(sAfterOpenParen, ")");
		if (lCloseParen < 0) return false;

		const tString sParams = cString::Sub(sAfterOpenParen, 0, lCloseParen);

		if (sParams.find_first_not_of(" \t\r\n") == tString::npos)
		{
			return true;
		}

		int lParamStart = 0;

		while (lParamStart < sParams.size())
		{
			const tString sRemainingParams = cString::Sub(sParams, lParamStart);

			const int lCommaPos = cString::GetFirstStringPos(sRemainingParams, ",");

			const tString sParameter = (lCommaPos < 0) ? sRemainingParams : cString::Sub(sRemainingParams, 0, lCommaPos);

			const size_t lParamEnd = sParameter.find_last_not_of(" \t\r\n");

			if (lParamEnd == tString::npos)
			{
				avParameterNames.clear();
				return false;
			}

			const char cLast = sParameter[lParamEnd];

			if (!(	(cLast >= 'a' && cLast <= 'z') ||
					(cLast >= 'A' && cLast <= 'Z') ||
					(cLast >= '0' && cLast <= '9') ||
					 cLast == '_')	)
			{
				avParameterNames.clear();
				return false;
			}

			size_t lParamBegin = lParamEnd;

			while (lParamBegin > 0)
			{
				const char c = sParameter[lParamBegin - 1];

				if ((c >= 'a' && c <= 'z') ||
					(c >= 'A' && c <= 'Z') ||
					(c >= '0' && c <= '9') ||
					 c == '_')
				{
					--lParamBegin;
				}
				else
				{
					break;
				}
			}

			const tString sName = cString::Sub(sParameter, lParamBegin, lParamEnd - lParamBegin + 1);

			if (sName.empty() || (sName[0] >= '0' && sName[0] <= '9'))
			{
				avParameterNames.clear();
				return false;
			}

			avParameterNames.push_back(sName);

			if (lCommaPos < 0)
			{
				break;
			}

			lParamStart += lCommaPos + 1;
		}

		return true;
	}

	//-----------------------------------------------------------------------
	
	//////////////////////////////////////////////////////////////////////////
	// PRIVATE METHODS
	//////////////////////////////////////////////////////////////////////////
	
	//-----------------------------------------------------------------------
	

	//-----------------------------------------------------------------------
}
