/**
	@file OAL_OggStream.cpp
	@author Luis Rodero
	@date 2006-10-06
	@version 0.1
	Definition of Base class for containing Ogg Vorbis streams
*/


#include "OpenAL/OAL_OggStream.h"
#include "OpenAL/OAL_Buffer.h"
#include "OpenAL/OAL_Source.h"
#include "system/Platform.h"
#include <stdio.h>

#include "system/String.h"
#include "system/LowLevelSystem.h"

extern ov_callbacks gCallbacks;

//---------------------------------------------------------------------

cOAL_OggStream::cOAL_OggStream()
{
}

//---------------------------------------------------------------------

cOAL_OggStream::~cOAL_OggStream()
{
	//hpl::Log(" OAL: Destroying ogg stream %p\n", this);
	Destroy();
}

//---------------------------------------------------------------------

///////////////////////////////////////////////////////////
//	void Stream ( const ALuint alDestBuffer )
//	-	Streams data from the Ogg file to the buffer
///////////////////////////////////////////////////////////

//---------------------------------------------------------------------

bool cOAL_OggStream::Stream(cOAL_Buffer* apDestBuffer)
{
    DEF_FUNC_NAME("cOAL_OggStream::Stream()");
    FUNC_USES_AL;

    long lDataSize = 0;
    double fStartTime = GetTime();

    bool bReadSinceRewind = true;

    while (lDataSize < (int)mlBufferSize)
    {
        long lChunkSize = ov_read(&movStreamHandle, mpPCMBuffer + lDataSize, mlBufferSize - lDataSize, SYS_ENDIANNESS, 2, 1, &mlCurrent_section);

        if (lChunkSize == 0)
        {
            if (!ShouldLoop())
            {
                mbEOF = true;
                break;
            }

            if (!bReadSinceRewind)
            {
                mbEOF = true;
                mbStatus = false;
                break;
            }

            int ret = ov_pcm_seek(&movStreamHandle, 0);

            if (ret != 0)
            {
                mbEOF = true;
                mbStatus = false;
                break;
            }

            mbEOF = false;
            bReadSinceRewind = false;
            continue;
        }

        if (lChunkSize == OV_HOLE)
            continue;

        if (lChunkSize < 0)
        {
            mbStatus = false;
            break;
        }

        lDataSize += lChunkSize;
        bReadSinceRewind = true;
    }

	if (lDataSize > 0)
	{
        apDestBuffer->Feed(mpPCMBuffer, lDataSize, fStartTime);
	}
	else
	{
        mbEOF = true;
	}

	if (AL_ERROR_OCCURED)
	{
        mbStatus = false;
	}

    return lDataSize > 0;
}

//---------------------------------------------------------------------

///////////////////////////////////////////////////////////
// void Seek(float afWhere)
//
///////////////////////////////////////////////////////////

//---------------------------------------------------------------------

void cOAL_OggStream::Seek(float afWhere, bool abForceRebuffer)
{
	mbEOF = false;
	
	if(afWhere < 0)
		afWhere = 0;
	if(afWhere > 1)
		afWhere = 1;

	afWhere = afWhere*mlSamples;

    // Move the pointer to the desired offset
	int ret = ov_pcm_seek(&movStreamHandle, (ogg_int64_t)afWhere);

	if (ret != 0)
	{
		hpl::Error("OGG seek failed! Error: %d\n", ret);
	}

	if (abForceRebuffer)
	{
		mbNeedsRebuffering = true;
	}
}

//---------------------------------------------------------------------

double cOAL_OggStream::GetTime()
{
	return ov_time_tell(&movStreamHandle);
}

//---------------------------------------------------------------------

///////////////////////////////////////////////////////////
//
//
///////////////////////////////////////////////////////////

//---------------------------------------------------------------------

bool cOAL_OggStream::CreateFromFile(const wstring &asFilename)
{
	DEF_FUNC_NAME("cOAL_OggStream::Load()");
	
	if(mbStatus==false)
		return false;
	
	int lOpenResult;
	FILE *pStreamFile = hpl::cPlatform::OpenFile(asFilename,L"rb");

	if (pStreamFile == NULL)
		return false;

	msFilename = asFilename;

	// If not an Ogg file, set status and exit

	lOpenResult = ov_open_callbacks(pStreamFile, &movStreamHandle,
									NULL, 0, gCallbacks);
	if(lOpenResult<0)	
	{
		fclose(pStreamFile);
		mbIsValidHandle = false;
		mbStatus = false;
		return false;
	}
	mbIsValidHandle = true;

	// Get file info
	vorbis_info *viFileInfo = ov_info ( &movStreamHandle, -1 );

	mlChannels = viFileInfo->channels;
	mlFrequency = viFileInfo->rate;
	mlSamples = (long) ov_pcm_total ( &movStreamHandle, -1 );
	mFormat = (mlChannels == 2) ? AL_FORMAT_STEREO16 : AL_FORMAT_MONO16;

	mfTotalTime = ov_time_total( &movStreamHandle, -1 );

	return true;
}

//---------------------------------------------------------------------

///////////////////////////////////////////////////////////
//
//
///////////////////////////////////////////////////////////

//---------------------------------------------------------------------

void cOAL_OggStream::Destroy()
{
	DEF_FUNC_NAME("cOAL_OggStream::Unload()");
	
	// If we loaded a stream, clear the handle to the Ogg Vorbis file
	if(mbIsValidHandle)
		ov_clear(&movStreamHandle);
}

//---------------------------------------------------------------------

