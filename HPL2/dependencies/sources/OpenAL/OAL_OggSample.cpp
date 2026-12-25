/**
	@file OAL_OggSample.cpp
	@author Luis Rodero
	@date 2006-10-02
	@version 0.1
	Derived class for containing Ogg Vorbis Sample data 
*/

#include "OpenAL/OAL_OggSample.h"
#include "OpenAL/OAL_Buffer.h"
#include "system/Platform.h"
#include "system/MemoryManager.h"
#include "system/LowLevelSystem.h"
#include <cstring>

//-------------------------------------------------------------------------------

extern ov_callbacks gCallbacks;

//-------------------------------------------------------------------------------

///////////////////////////////////////////////////////////
// PUBLIC METHODS
///////////////////////////////////////////////////////////

//-------------------------------------------------------------------------------

bool cOAL_OggSample::CreateFromFile(const wstring& asFilename)
{
	DEF_FUNC_NAME("cOAL_OggSample::Load()");
	FUNC_USES_AL;

	if (mbStatus == false)
		return false;

	Reset();

	char* pPCMBuffer;
	bool bEOF = false;
	int lOpenResult;
	int lCurrent_section;
	size_t lDataSize = 0;

	msFilename = asFilename;

	FILE* fileHandle = hpl::cPlatform::OpenFile(asFilename, L"rb");

	if (!fileHandle)
	{
		mbStatus = false;
		return false;
	}

	OggVorbis_File ovFileHandle;
	if ((lOpenResult = ov_open_callbacks(fileHandle, &ovFileHandle, NULL, 0, gCallbacks)) < 0)
	{
		fclose(fileHandle);
		mbStatus = false;
		return false;
	}

	// avoid library closing FILE*
	// - we will close it
	ovFileHandle.callbacks.close_func = NULL;

	vorbis_info* viFileInfo = ov_info(&ovFileHandle, -1);
	if (!viFileInfo)
	{
		ov_clear(&ovFileHandle);
		fclose(fileHandle);
		mbStatus = false;
		return false;
	}
	mlChannels = viFileInfo->channels;
	mFormat = (mlChannels == 2) ? AL_FORMAT_STEREO16 : AL_FORMAT_MONO16;
	mlFrequency = viFileInfo->rate;

	ogg_int64_t totalSamples64 = ov_pcm_total(&ovFileHandle, -1);
	if (totalSamples64 <= 0)
	{
		ov_clear(&ovFileHandle);
		fclose(fileHandle);
		mbStatus = false;
		return false;
	}
	mlSamples = (long)((totalSamples64 > LONG_MAX) ? LONG_MAX : totalSamples64);
	mfTotalTime = ov_time_total(&ovFileHandle, -1);

	uint64_t bytes64 = (uint64_t)totalSamples64 * (uint64_t)mlChannels * (uint64_t)GetBytesPerSample();
	if (bytes64 == 0 || bytes64 > SIZE_MAX)
	{
		ov_clear(&ovFileHandle);
		fclose(fileHandle);
		mbStatus = false;
		return false;
	}
	size_t lSizeInBytes = (size_t)bytes64;

	pPCMBuffer = (char*)hplMalloc(lSizeInBytes);
	if (!pPCMBuffer)
	{
		ov_clear(&ovFileHandle);
		fclose(fileHandle);
		mbStatus = false;
		return false;
	}
	memset(pPCMBuffer, 0, lSizeInBytes);

	while (!bEOF)
	{
		size_t remaining = lSizeInBytes - lDataSize;
		if (remaining == 0) break;

		long toRead = (long)((remaining < (size_t)STREAMING_BLOCK_SIZE) ? remaining : (size_t)STREAMING_BLOCK_SIZE);

		long lChunkSize = ov_read(&ovFileHandle,
			pPCMBuffer + lDataSize,
			toRead,
			SYS_ENDIANNESS,
			2, 1, &lCurrent_section);

		if (lChunkSize == 0)
			bEOF = true;
		else if (lChunkSize < 0)
		{
			hplFree(pPCMBuffer);
			ov_clear(&ovFileHandle);
			fclose(fileHandle);
			mbStatus = false;
			return false;
		}
		else
			lDataSize += (size_t)lChunkSize;
	}

	cOAL_Buffer* pBuffer = mvBuffers[0];

	if (lDataSize == 0)
	{
		hplFree(pPCMBuffer);
		ov_clear(&ovFileHandle);
		fclose(fileHandle);
		mbStatus = false;

		return false;
	}

	if (lDataSize > INT_MAX)
	{
		hplFree(pPCMBuffer);
		ov_clear(&ovFileHandle);
		fclose(fileHandle);
		mbStatus = false;

		return false;
	}

	mbStatus = pBuffer->Feed((ALvoid*)pPCMBuffer, (int)lDataSize);

	if (mbStatus)
		mlBuffersUsed = 1;

	hplFree(pPCMBuffer);
	ov_clear(&ovFileHandle);
	fclose(fileHandle);

	return mbStatus;
}

