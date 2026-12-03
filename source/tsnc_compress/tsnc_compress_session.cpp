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

#include <host/tsnc_compress/tsnc_compress_session.h>
#include <host/tsnc_shared/tsnc_assert.h>
#include <host/tsnc_shared/tsnc_error.h>
#include <math.h>

static TsncReturnCode getSessionStatus(const TsncCompressContext_Private* context, TsncCompressSessionStatus* outStatus)
{
    TSNC_RETURN_ON_ERROR(context, TSNC_ERROR_NULL_POINTER);
    TSNC_RETURN_ON_ERROR(outStatus, TSNC_ERROR_NULL_POINTER);
    TSNC_RETURN_ON_ERROR(!context->gpuKicked, TSNC_ERROR_CONTEXT_IN_USE);

    if (context->compressionFailed)
    {
        outStatus->state = TSNC_COMPRESS_SESSION_STATE_FAILED;
    }
    else if (!context->compressionResourcesCreated)
    {
        outStatus->state = TSNC_COMPRESS_SESSION_STATE_IDLE;
    }
    else if (context->completedIterationCount == context->parameters.iterationCount)
    {
        outStatus->state = TSNC_COMPRESS_SESSION_STATE_COMPLETE;
    }
    else
    {
        outStatus->state = TSNC_COMPRESS_SESSION_STATE_READY;
    }

    outStatus->completedIterationCount      = context->completedIterationCount;
    outStatus->totalIterationCount          = context->parameters.iterationCount;
    outStatus->currentLearningRateForMlp    = context->currentLearningRateForMlp;
    outStatus->currentLearningRateForLatent = context->currentLearningRateForLatent;
    return TSNC_OK;
}

TSNC_INTERFACE tsncCompressSessionBegin(TsncCompressContext* context, const TsncCompressParameters* parameters, const TsncCompressTextureCollection* inputTextures, TsncCompressSessionTelemetryMode telemetryMode)
{
    TSNC_RETURN_ON_ERROR(context, TSNC_ERROR_NULL_POINTER);
    TSNC_RETURN_ON_ERROR(telemetryMode == TSNC_COMPRESS_SESSION_TELEMETRY_DISABLED || telemetryMode == TSNC_COMPRESS_SESSION_TELEMETRY_ENABLED, TSNC_ERROR_INVALID_ARGUMENT);

    TsncCompressContext_Private* contextPrivate = (TsncCompressContext_Private*)context;
    TSNC_RETURN_ON_ERROR(!contextPrivate->gpuKicked && !contextPrivate->compressionResourcesCreated, TSNC_ERROR_CONTEXT_IN_USE);

    const bool     enableTelemetry = telemetryMode == TSNC_COMPRESS_SESSION_TELEMETRY_ENABLED;
    TsncReturnCode returnCode      = tsncCompressPrivatePrepare(context, parameters, inputTextures, enableTelemetry);
    if (returnCode != TSNC_OK)
    {
        contextPrivate->compressionFailed = contextPrivate->compressionResourcesCreated;
        return returnCode;
    }

    returnCode = tsncCompressPrivateSubmit(contextPrivate, true);
    if (returnCode != TSNC_OK)
    {
        contextPrivate->compressionFailed = true;
    }
    return returnCode;
}

TSNC_INTERFACE tsncCompressSessionRunIterations(TsncCompressContext* context, uint32_t iterationCount, TsncCompressSessionStatus* outStatus)
{
    TSNC_RETURN_ON_ERROR(context, TSNC_ERROR_NULL_POINTER);
    TSNC_RETURN_ON_ERROR(outStatus, TSNC_ERROR_NULL_POINTER);
    TSNC_RETURN_ON_ERROR(iterationCount > 0, TSNC_ERROR_INVALID_ARGUMENT);

    TsncCompressContext_Private* contextPrivate = (TsncCompressContext_Private*)context;
    TSNC_RETURN_ON_ERROR(!contextPrivate->gpuKicked, TSNC_ERROR_CONTEXT_IN_USE);
    TSNC_RETURN_ON_ERROR(contextPrivate->compressionResourcesCreated, TSNC_ERROR_NOT_INITIALIZED);
    TSNC_RETURN_ON_ERROR(!contextPrivate->compressionFailed, TSNC_ERROR_INVALID_ARGUMENT);
    TSNC_RETURN_ON_ERROR(contextPrivate->completedIterationCount < contextPrivate->parameters.iterationCount, TSNC_ERROR_INVALID_ARGUMENT);

    const uint32_t remainingIterationCount = contextPrivate->parameters.iterationCount - contextPrivate->completedIterationCount;
    const uint32_t chunkIterationCount     = iterationCount < remainingIterationCount ? iterationCount : remainingIterationCount;

    TsncReturnCode returnCode = tsncCompressPrivateResetCommandRecording(contextPrivate);
    if (returnCode == TSNC_OK)
    {
        returnCode = tsncCompressPrivateRecordIterations(contextPrivate, chunkIterationCount, true);
    }
    if (returnCode == TSNC_OK)
    {
        returnCode = tsncCompressPrivateSubmit(contextPrivate, true);
    }
    if (returnCode != TSNC_OK)
    {
        contextPrivate->compressionFailed = true;
        return returnCode;
    }

    contextPrivate->completedIterationCount += chunkIterationCount;
    return getSessionStatus(contextPrivate, outStatus);
}

TSNC_INTERFACE tsncCompressSessionGetStatus(const TsncCompressContext* context, TsncCompressSessionStatus* outStatus)
{
    return getSessionStatus((const TsncCompressContext_Private*)context, outStatus);
}

TSNC_INTERFACE tsncCompressSessionGetTelemetryLayout(const TsncCompressContext* context, TsncCompressTelemetryLayout* outLayout)
{
    TSNC_RETURN_ON_ERROR(context, TSNC_ERROR_NULL_POINTER);
    TSNC_RETURN_ON_ERROR(outLayout, TSNC_ERROR_NULL_POINTER);

    const TsncCompressContext_Private* contextPrivate = (const TsncCompressContext_Private*)context;
    TSNC_RETURN_ON_ERROR(!contextPrivate->gpuKicked, TSNC_ERROR_CONTEXT_IN_USE);
    TSNC_RETURN_ON_ERROR(contextPrivate->compressionResourcesCreated && contextPrivate->optimizerSnapshotEnabled, TSNC_ERROR_NOT_INITIALIZED);

    memset(outLayout, 0, sizeof(TsncCompressTelemetryLayout));
    outLayout->valueCount    = contextPrivate->optimizerElementCount;
    outLayout->mlpLayerCount = TSNC_TEXTURE_BUNDLE_MAX_LAYERS;
    outLayout->latentCount   = contextPrivate->outputTextures.textureCount;

    const uint32_t mlpInputCounts[TSNC_TEXTURE_BUNDLE_MAX_LAYERS] = {12, contextPrivate->parameters.depth, contextPrivate->parameters.depth};
    for (uint32_t currentLayerIndex = 0; currentLayerIndex < TSNC_TEXTURE_BUNDLE_MAX_LAYERS; ++currentLayerIndex)
    {
        TsncCompressMlpTelemetryLayout* layer = &outLayout->mlpLayers[currentLayerIndex];
        layer->inputCount                     = mlpInputCounts[currentLayerIndex];
        layer->outputCount                    = contextPrivate->mlpLayerElementCount[currentLayerIndex] / (layer->inputCount + 1);
        layer->weights.firstValueIndex        = contextPrivate->mlpOptimizerOffsets[currentLayerIndex];
        layer->weights.valueCount             = layer->inputCount * layer->outputCount;
        layer->biases.firstValueIndex         = layer->weights.firstValueIndex + layer->weights.valueCount;
        layer->biases.valueCount              = layer->outputCount;
    }

    for (uint32_t currentLatentIndex = 0; currentLatentIndex < outLayout->latentCount; ++currentLatentIndex)
    {
        const TsncCompressTextureDescription* description = &contextPrivate->outputTextures.textures[currentLatentIndex].description;
        TsncCompressLatentTelemetryLayout*    latent      = &outLayout->latents[currentLatentIndex];
        latent->width                                     = description->width;
        latent->height                                    = description->height;
        latent->mipCount                                  = description->mipLevels;
        latent->values.firstValueIndex                    = contextPrivate->latentOptimizerOffsets[currentLatentIndex];
        latent->values.valueCount                         = contextPrivate->latents[currentLatentIndex].dataElements;

        uint32_t valueOffset = 0;
        for (uint32_t currentMipIndex = 0; currentMipIndex < latent->mipCount; ++currentMipIndex)
        {
            latent->mipValueOffsets[currentMipIndex] = valueOffset;

            const uint32_t mipWidth          = tsncTextureGetMipDimension(latent->width, currentMipIndex);
            const uint32_t mipHeight         = tsncTextureGetMipDimension(latent->height, currentMipIndex);
            const uint32_t mipWidthInBlocks  = TSNC_ALIGN_UP(mipWidth, TSNC_BC1_BLOCK_WIDTH) / TSNC_BC1_BLOCK_WIDTH;
            const uint32_t mipHeightInBlocks = TSNC_ALIGN_UP(mipHeight, TSNC_BC1_BLOCK_HEIGHT) / TSNC_BC1_BLOCK_HEIGHT;
            valueOffset += mipWidthInBlocks * mipHeightInBlocks * LATENT_BC_BLOCK_SIZE;
        }
    }

    return TSNC_OK;
}

TSNC_INTERFACE tsncCompressSessionReadTelemetry(TsncCompressContext* context, TsncCompressTelemetryValue* outValues, uint32_t valueCapacity, TsncCompressTelemetryCheckpoint* outCheckpoint)
{
    TSNC_RETURN_ON_ERROR(context, TSNC_ERROR_NULL_POINTER);
    TSNC_RETURN_ON_ERROR(outValues, TSNC_ERROR_NULL_POINTER);
    TSNC_RETURN_ON_ERROR(outCheckpoint, TSNC_ERROR_NULL_POINTER);

    TsncCompressContext_Private* contextPrivate = (TsncCompressContext_Private*)context;
    TSNC_RETURN_ON_ERROR(!contextPrivate->gpuKicked, TSNC_ERROR_CONTEXT_IN_USE);
    TSNC_RETURN_ON_ERROR(contextPrivate->compressionResourcesCreated && contextPrivate->optimizerSnapshotEnabled, TSNC_ERROR_NOT_INITIALIZED);
    TSNC_RETURN_ON_ERROR(!contextPrivate->compressionFailed && contextPrivate->completedIterationCount > 0, TSNC_ERROR_NOT_INITIALIZED);
    TSNC_RETURN_ON_ERROR(valueCapacity >= contextPrivate->optimizerElementCount, TSNC_ERROR_NOT_ENOUGH_MEMORY);

    const BufferGradient* optimizerValues = NULL;
    TsncReturnCode        returnCode      = tsncCompressPrivateMapOptimizerSnapshot(contextPrivate, &optimizerValues);
    TSNC_RETURN_ON_ERROR(returnCode == TSNC_OK, returnCode);

    const float    beta1        = 0.9f;
    const float    beta2        = 0.999f;
    const float    iteration    = (float)contextPrivate->completedIterationCount;
    const float    inverseBias1 = 1.0f / (1.0f - powf(beta1, iteration));
    const float    inverseBias2 = 1.0f / (1.0f - powf(beta2, iteration));
    const uint32_t latentBase   = contextPrivate->latentOptimizerOffsets[0];

    for (uint32_t valueIndex = 0; valueIndex < contextPrivate->optimizerElementCount; ++valueIndex)
    {
        float gradient = 0.0f;
        memcpy(&gradient, &optimizerValues[valueIndex].y, sizeof(float));

        const float firstMoment  = (1.0f - beta1) * gradient + beta1 * optimizerValues[valueIndex].z;
        const float secondMoment = (1.0f - beta2) * gradient * gradient + beta2 * optimizerValues[valueIndex].w;
        const float learningRate = valueIndex < latentBase ? contextPrivate->currentLearningRateForMlp : contextPrivate->currentLearningRateForLatent;
        const float delta        = -learningRate * ((firstMoment * inverseBias1) / (sqrtf(secondMoment * inverseBias2) + 1.0e-8f));

        outValues[valueIndex].value        = optimizerValues[valueIndex].x + delta;
        outValues[valueIndex].gradient     = gradient;
        outValues[valueIndex].firstMoment  = firstMoment;
        outValues[valueIndex].secondMoment = secondMoment;
        outValues[valueIndex].delta        = delta;
    }

    tsncCompressPrivateUnmapOptimizerSnapshot(contextPrivate);

    outCheckpoint->completedIterationCount      = contextPrivate->completedIterationCount;
    outCheckpoint->valueCount                   = contextPrivate->optimizerElementCount;
    outCheckpoint->currentLearningRateForMlp    = contextPrivate->currentLearningRateForMlp;
    outCheckpoint->currentLearningRateForLatent = contextPrivate->currentLearningRateForLatent;
    return TSNC_OK;
}

TSNC_INTERFACE tsncCompressSessionCreateCheckpoint(TsncCompressContext* context, void* dataBuffer, size_t dataBufferSize, TsncTextureBundle* outTextureBundle)
{
    TSNC_RETURN_ON_ERROR(context, TSNC_ERROR_NULL_POINTER);
    TSNC_RETURN_ON_ERROR(dataBuffer, TSNC_ERROR_NULL_POINTER);
    TSNC_RETURN_ON_ERROR(outTextureBundle, TSNC_ERROR_NULL_POINTER);
    TSNC_RETURN_ON_ERROR(dataBufferSize > 0, TSNC_ERROR_INVALID_ARGUMENT);

    TsncCompressContext_Private* contextPrivate = (TsncCompressContext_Private*)context;
    TSNC_RETURN_ON_ERROR(!contextPrivate->gpuKicked, TSNC_ERROR_CONTEXT_IN_USE);
    TSNC_RETURN_ON_ERROR(contextPrivate->compressionResourcesCreated, TSNC_ERROR_NOT_INITIALIZED);
    TSNC_RETURN_ON_ERROR(!contextPrivate->compressionFailed, TSNC_ERROR_INVALID_ARGUMENT);
    TSNC_RETURN_ON_ERROR(contextPrivate->completedIterationCount > 0, TSNC_ERROR_INVALID_ARGUMENT);

    return tsncCompressPrivateCreateTextureBundle(contextPrivate, outTextureBundle, dataBuffer, dataBufferSize);
}

TSNC_INTERFACE tsncCompressSessionFinish(TsncCompressContext* context, void* dataBuffer, size_t dataBufferSize, TsncTextureBundle* outTextureBundle)
{
    TSNC_RETURN_ON_ERROR(context, TSNC_ERROR_NULL_POINTER);
    TSNC_RETURN_ON_ERROR(dataBuffer, TSNC_ERROR_NULL_POINTER);
    TSNC_RETURN_ON_ERROR(outTextureBundle, TSNC_ERROR_NULL_POINTER);
    TSNC_RETURN_ON_ERROR(dataBufferSize > 0, TSNC_ERROR_INVALID_ARGUMENT);

    TsncCompressContext_Private* contextPrivate = (TsncCompressContext_Private*)context;
    TSNC_RETURN_ON_ERROR(!contextPrivate->gpuKicked, TSNC_ERROR_CONTEXT_IN_USE);
    TSNC_RETURN_ON_ERROR(contextPrivate->compressionResourcesCreated, TSNC_ERROR_NOT_INITIALIZED);
    TSNC_RETURN_ON_ERROR(!contextPrivate->compressionFailed, TSNC_ERROR_INVALID_ARGUMENT);
    TSNC_RETURN_ON_ERROR(contextPrivate->completedIterationCount == contextPrivate->parameters.iterationCount, TSNC_ERROR_INVALID_ARGUMENT);

    TsncReturnCode returnCode = tsncCompressPrivateCreateTextureBundle(contextPrivate, outTextureBundle, dataBuffer, dataBufferSize);
    if (returnCode == TSNC_OK)
    {
        tsncCompressPrivateReleaseCompressionResources(contextPrivate);
    }
    return returnCode;
}

TSNC_INTERFACE tsncCompressSessionCancel(TsncCompressContext* context)
{
    TSNC_RETURN_ON_ERROR(context, TSNC_ERROR_NULL_POINTER);

    TsncCompressContext_Private* contextPrivate = (TsncCompressContext_Private*)context;
    TSNC_RETURN_ON_ERROR(!contextPrivate->gpuKicked, TSNC_ERROR_CONTEXT_IN_USE);

    if (contextPrivate->commandSubmissionPending)
    {
        TsncReturnCode returnCode = tsncCompressPrivateWait(contextPrivate);
        TSNC_RETURN_ON_ERROR(returnCode == TSNC_OK, returnCode);
    }

    if (contextPrivate->compressionResourcesCreated)
    {
        tsncCompressPrivateReleaseCompressionResources(contextPrivate);
    }
    contextPrivate->compressionFailed = false;
    return TSNC_OK;
}
