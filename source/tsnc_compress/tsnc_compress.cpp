// Copyright (C) 2026 Intel Corporation

// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files (the "Software"),
// to deal in the Software without restriction, including without limitation
// the rights to use, copy, modify, merge, publish, distribute, sublicense,
// and/or sell copies of the Software, and to permit persons to whom
// the Software is furnished to do so, subject to the following conditions:

// The above copyright notice and this permission notice shall be included
// in all copies or substantial portions of the Software.

// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS
// OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL
// THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES
// OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE,
// ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE
// OR OTHER DEALINGS IN THE SOFTWARE.

#include "tsnc_compress_private.h"

#include <host/tsnc_compress/tsnc_compress.h>
#include <host/tsnc_shared/tsnc_error.h>

TSNC_INTERFACE tsncCompressGetOptionsForPreset(TsncCompressQualityPreset preset, TsncCompressParameters* outOptions)
{
    return tsncCompressPrivateGetOptionsForPreset(preset, outOptions);
}

TSNC_INTERFACE tsncCompressGetCompressedBufferSize(const TsncCompressTextureDescription* description, size_t* outSize)
{
    return tsncCompressPrivateGetCompressedBufferSize(description, outSize);
}

TSNC_INTERFACE tsncCompressContextCreate(const TsncContextParameters* contextParameters, TsncCompressContext* outContext)
{
    return tsncCompressPrivateContextCreate(contextParameters, outContext);
}

TSNC_INTERFACE tsncCompressGetCompressedBundleDataSize(const TsncCompressParameters* parameters, const TsncCompressTextureCollection* inputTextures, size_t* outSize)
{
    return tsncCompressPrivateGetCompressedBundleDataSize(parameters, inputTextures, outSize);
}

TSNC_INTERFACE tsncCompressAsync(TsncCompressContext* context, const TsncCompressParameters* parameters, const TsncCompressTextureCollection* inputTextures)
{
    TsncReturnCode returnCode = tsncCompressPrivatePrepare(context, parameters, inputTextures, false);
    if (returnCode != TSNC_OK)
    {
        if (context)
        {
            TsncCompressContext_Private* contextPrivate = (TsncCompressContext_Private*)context;
            if (contextPrivate->compressionResourcesCreated)
            {
                tsncCompressPrivateReleaseCompressionResources(contextPrivate);
            }
        }
        return returnCode;
    }

    TsncCompressContext_Private* contextPrivate = (TsncCompressContext_Private*)context;
    returnCode                                  = tsncCompressPrivateRecordIterations(contextPrivate, parameters->iterationCount, false);
    if (returnCode == TSNC_OK)
    {
        contextPrivate->completedIterationCount = parameters->iterationCount;
        returnCode                              = tsncCompressPrivateSubmit(contextPrivate, false);
    }
    if (returnCode != TSNC_OK)
    {
        tsncCompressPrivateReleaseCompressionResources(contextPrivate);
        return returnCode;
    }

    contextPrivate->gpuKicked = true;
    return TSNC_OK;
}

TSNC_INTERFACE tsncCompressWaitAsync(TsncCompressContext* context, void* dataBuffer, size_t dataBufferSize, TsncTextureBundle* outTextureBundle)
{
    TSNC_RETURN_ON_ERROR(context, TSNC_ERROR_NULL_POINTER);
    TSNC_RETURN_ON_ERROR(dataBuffer, TSNC_ERROR_NULL_POINTER);
    TSNC_RETURN_ON_ERROR(outTextureBundle, TSNC_ERROR_NULL_POINTER);
    TSNC_RETURN_ON_ERROR(dataBufferSize > 0, TSNC_ERROR_INVALID_ARGUMENT);

    TsncCompressContext_Private* contextPrivate = (TsncCompressContext_Private*)context;
    TSNC_RETURN_ON_ERROR(contextPrivate->gpuKicked, TSNC_ERROR_INVALID_ARGUMENT);

    TsncReturnCode returnCode = tsncCompressPrivateWait(contextPrivate);
    if (returnCode != TSNC_OK)
    {
        contextPrivate->compressionFailed = true;
        return returnCode;
    }

    returnCode = tsncCompressPrivateCreateTextureBundle(contextPrivate, outTextureBundle, dataBuffer, dataBufferSize);
    if (returnCode != TSNC_OK)
    {
        return returnCode;
    }

    tsncCompressPrivateReleaseCompressionResources(contextPrivate);
    return TSNC_OK;
}

TSNC_INTERFACE tsncCompress(TsncCompressContext*                 context,
                            const TsncCompressParameters*        parameters,
                            const TsncCompressTextureCollection* inputTextures,
                            void*                                dataBuffer,
                            size_t                               dataBufferSize,
                            TsncTextureBundle*                   outTextureBundle)
{
    TsncReturnCode returnCode = tsncCompressAsync(context, parameters, inputTextures);
    TSNC_RETURN_ON_ERROR(returnCode == TSNC_OK, returnCode);

    return tsncCompressWaitAsync(context, dataBuffer, dataBufferSize, outTextureBundle);
}

TSNC_INTERFACE tsncCompressContextDestroy(TsncCompressContext* context)
{
    TSNC_RETURN_ON_ERROR(context, TSNC_ERROR_NULL_POINTER);

    TsncCompressContext_Private* contextPrivate = (TsncCompressContext_Private*)context;
    if (contextPrivate->commandSubmissionPending)
    {
        TsncReturnCode returnCode = tsncCompressPrivateWait(contextPrivate);
        TSNC_RETURN_ON_ERROR(returnCode == TSNC_OK, returnCode);
    }

    if (contextPrivate->compressionResourcesCreated)
    {
        tsncCompressPrivateReleaseCompressionResources(contextPrivate);
    }

    return tsncCompressPrivateReleaseContext(context);
}
