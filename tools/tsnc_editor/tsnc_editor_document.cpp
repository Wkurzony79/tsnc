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

#include "tsnc_editor_document.h"

#include <float.h>
#include <host/tsnc_shared/tsnc_bc1.h>
#include <host/tsnc_shared/tsnc_error.h>
#include <host/tsnc_shared/tsnc_half.h>
#include <host/tsnc_shared/tsnc_texture.h>
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image/stb_image.h>

#define EDITOR_HISTORY_MAGIC                (0x48534E54)
#define EDITOR_HISTORY_VERSION              (2)
#define EDITOR_STABILITY_ABSOLUTE_TOLERANCE (1.0e-5f)
#define EDITOR_STABILITY_RELATIVE_TOLERANCE (1.0e-3f)

typedef struct EditorHistoryHeader
{
    uint32_t magic;
    uint32_t version;
    uint32_t sourceValueCount;
    uint32_t storedValueCount;
    uint32_t mlpFirstValueIndex;
    uint32_t mlpValueCount;
    uint32_t latentFirstValueIndex;
    uint32_t latentValueCount;
} EditorHistoryHeader;

typedef struct EditorHistoryRecord
{
    TsncCompressTelemetryCheckpoint checkpoint;
} EditorHistoryRecord;

static void freeImage(EditorImage* image)
{
    free(image->rgbPixels);
    free(image->rgbaPixels);
    memset(image, 0, sizeof(EditorImage));
}

static void clearImages(EditorDocument* document)
{
    for (uint32_t index = 0; index < EDITOR_MAX_IMAGES; ++index)
        freeImage(&document->images[index]);
    document->imageCount = 0;
}

static void clearPendingPreviews(EditorDocument* document)
{
    for (uint32_t index = 0; index < EDITOR_MAX_IMAGES; ++index)
    {
        free(document->pendingPreviews[index].pixels);
        memset(&document->pendingPreviews[index], 0, sizeof(EditorPreview));
    }
    document->previewCount = 0;
}

static void clearBundle(EditorDocument* document)
{
    free(document->bundleData);
    document->bundleData     = NULL;
    document->bundleDataSize = 0;
    document->bundleValid    = false;
    memset(&document->bundle, 0, sizeof(TsncTextureBundle));
}

static bool readFile(const char* path, void** outData, size_t* outSize)
{
    *outData = NULL;
    *outSize = 0;

    FILE* file = fopen(path, "rb");
    if (!file)
        return false;

    if (fseek(file, 0, SEEK_END) != 0)
    {
        fclose(file);
        return false;
    }

    const long fileSize = ftell(file);
    if (fileSize <= 0 || fseek(file, 0, SEEK_SET) != 0)
    {
        fclose(file);
        return false;
    }

    void* data = malloc((size_t)fileSize);
    if (!data)
    {
        fclose(file);
        return false;
    }

    if (fread(data, 1, (size_t)fileSize, file) != (size_t)fileSize)
    {
        free(data);
        fclose(file);
        return false;
    }

    fclose(file);
    *outData = data;
    *outSize = (size_t)fileSize;
    return true;
}

static bool writeFileAtomically(const char* path, const void* data, size_t size)
{
    char temporaryPath[EDITOR_PATH_CAPACITY];
    if (strlen(path) + sizeof(".tmp") > sizeof(temporaryPath))
        return false;
    if (snprintf(temporaryPath, sizeof(temporaryPath), "%s.tmp", path) < 0)
        return false;

    FILE* file = fopen(temporaryPath, "wb");
    if (!file)
        return false;

    const bool writeSucceeded = fwrite(data, 1, size, file) == size;
    const bool flushSucceeded = fflush(file) == 0;
    const bool closeSucceeded = fclose(file) == 0;
    const bool succeeded      = writeSucceeded && flushSucceeded && closeSucceeded;

    if (succeeded)
    {
        remove(path);
        if (rename(temporaryPath, path) == 0)
            return true;
    }

    remove(temporaryPath);
    return false;
}

static void setImageName(EditorImage* image)
{
    const char* name = strrchr(image->path, '\\');
    if (!name)
        name = strrchr(image->path, '/');
    name = name ? name + 1 : image->path;
    strcpy_s(image->name, name);
}

static TsncReturnCode loadImage(const char* path, EditorImage* outImage)
{
    void*  fileData = NULL;
    size_t fileSize = 0;
    if (!readFile(path, &fileData, &fileSize))
        return TSNC_ERROR_IO;
    if (fileSize > INT32_MAX)
    {
        free(fileData);
        return TSNC_ERROR_IO;
    }

    int      width          = 0;
    int      height         = 0;
    int      sourceChannels = 0;
    stbi_uc* decoded        = stbi_load_from_memory((const stbi_uc*)fileData, (int)fileSize, &width, &height, &sourceChannels, 4);
    free(fileData);
    if (!decoded || width <= 0 || height <= 0)
    {
        stbi_image_free(decoded);
        return TSNC_ERROR_INVALID_FORMAT;
    }
    if ((width % 4) != 0 || (height % 4) != 0)
    {
        stbi_image_free(decoded);
        return TSNC_ERROR_INVALID_ALIGNMENT;
    }

    const size_t pixelCount = (size_t)width * height;
    uint8_t*     rgba       = (uint8_t*)malloc(pixelCount * 4);
    uint8_t*     rgb        = (uint8_t*)malloc(pixelCount * 3);
    if (!rgba || !rgb)
    {
        free(rgba);
        free(rgb);
        stbi_image_free(decoded);
        return TSNC_ERROR_OUT_OF_MEMORY;
    }

    memcpy(rgba, decoded, pixelCount * 4);
    for (size_t pixelIndex = 0; pixelIndex < pixelCount; ++pixelIndex)
    {
        rgb[pixelIndex * 3 + 0] = decoded[pixelIndex * 4 + 0];
        rgb[pixelIndex * 3 + 1] = decoded[pixelIndex * 4 + 1];
        rgb[pixelIndex * 3 + 2] = decoded[pixelIndex * 4 + 2];
    }
    stbi_image_free(decoded);

    memset(outImage, 0, sizeof(EditorImage));
    strcpy_s(outImage->path, path);
    outImage->rgbPixels      = rgb;
    outImage->rgbaPixels     = rgba;
    outImage->width          = (uint32_t)width;
    outImage->height         = (uint32_t)height;
    outImage->sourceChannels = (uint32_t)sourceChannels;
    outImage->mipLevels      = 1;
    setImageName(outImage);
    return TSNC_OK;
}

static bool queueOriginalPreviews(EditorDocument* document)
{
    clearPendingPreviews(document);
    const uint64_t generation = ++document->previewGeneration;
    for (uint32_t imageIndex = 0; imageIndex < document->imageCount; ++imageIndex)
    {
        const EditorImage* image       = &document->images[imageIndex];
        const size_t       previewSize = (size_t)image->width * image->height * 4;
        uint8_t*           previewCopy = (uint8_t*)malloc(previewSize);
        if (!previewCopy)
        {
            clearPendingPreviews(document);
            return false;
        }
        memcpy(previewCopy, image->rgbaPixels, previewSize);
        document->pendingPreviews[imageIndex].pixels     = previewCopy;
        document->pendingPreviews[imageIndex].width      = image->width;
        document->pendingPreviews[imageIndex].height     = image->height;
        document->pendingPreviews[imageIndex].mipIndex   = 0;
        document->pendingPreviews[imageIndex].generation = generation;
    }
    document->previewCount = document->imageCount;
    return true;
}

static TsncReturnCode decodeBundle(const TsncTextureBundle* bundle, EditorPreview outPreviews[EDITOR_MAX_IMAGES], uint32_t* outPreviewCount)
{
    uint32_t       outputTextureCount = 0;
    TsncReturnCode result             = tsncTextureBundleGetOutputTextureCount(bundle, &outputTextureCount);
    TSNC_RETURN_ON_ERROR(result == TSNC_OK, result);
    const uint32_t outputCount = TSNC_MIN(outputTextureCount, EDITOR_MAX_IMAGES);

    TsncLatentSurface* baseLatent = NULL;
    result                        = tsncTextureBundleGetLatentSurfaceAtIndex(bundle, 0, &baseLatent);
    TSNC_RETURN_ON_ERROR(result == TSNC_OK, result);

    uint32_t width  = 0;
    uint32_t height = 0;
    result          = tsncLatentSurfaceGetWidth(baseLatent, &width);
    TSNC_RETURN_ON_ERROR(result == TSNC_OK, result);
    result = tsncLatentSurfaceGetHeight(baseLatent, &height);
    TSNC_RETURN_ON_ERROR(result == TSNC_OK, result);

    TsncDecompressionContext decompressionContext = {};
    result                                        = tsncDecompressCreateContext((TsncTextureBundle*)bundle, &decompressionContext);
    TSNC_RETURN_ON_ERROR(result == TSNC_OK, result);

    for (uint32_t outputIndex = 0; outputIndex < outputCount; ++outputIndex)
    {
        const size_t outputSize         = (size_t)width * height * sizeof(TsncColorRgba8);
        outPreviews[outputIndex].pixels = (uint8_t*)malloc(outputSize);
        if (!outPreviews[outputIndex].pixels)
        {
            for (uint32_t cleanupIndex = 0; cleanupIndex < outputIndex; ++cleanupIndex)
                free(outPreviews[cleanupIndex].pixels);
            return TSNC_ERROR_OUT_OF_MEMORY;
        }

        result = tsncDecompressMipLevel(&decompressionContext, outputIndex, 0, outPreviews[outputIndex].pixels, outputSize);
        if (result != TSNC_OK)
        {
            for (uint32_t cleanupIndex = 0; cleanupIndex <= outputIndex; ++cleanupIndex)
                free(outPreviews[cleanupIndex].pixels);
            return result;
        }
        outPreviews[outputIndex].width    = width;
        outPreviews[outputIndex].height   = height;
        outPreviews[outputIndex].mipIndex = 0;
    }

    *outPreviewCount = outputCount;
    return TSNC_OK;
}

static void publishBundle(EditorDocument* document, void* bundleData, size_t bundleDataSize, const TsncTextureBundle* bundle, EditorPreview previews[EDITOR_MAX_IMAGES], uint32_t previewCount, bool trainingHistoryAvailable)
{
    EnterCriticalSection(&document->lock);
    clearBundle(document);
    clearPendingPreviews(document);
    document->bundleData               = bundleData;
    document->bundleDataSize           = bundleDataSize;
    document->bundle                   = *bundle;
    document->bundleValid              = true;
    document->trainingHistoryAvailable = trainingHistoryAvailable;
    document->previewCount             = previewCount;
    document->previewGeneration++;
    for (uint32_t previewIndex = 0; previewIndex < previewCount; ++previewIndex)
    {
        document->pendingPreviews[previewIndex]            = previews[previewIndex];
        document->pendingPreviews[previewIndex].generation = document->previewGeneration;
    }
    LeaveCriticalSection(&document->lock);
}

static bool appendTelemetry(EditorDocument* document, const TsncCompressTelemetryCheckpoint* checkpoint, const TsncCompressTelemetryValue* values)
{
    if (!document->telemetryFile || fseek(document->telemetryFile, 0, SEEK_END) != 0)
        return false;

    const uint32_t                           mlpFirstValueIndex    = document->telemetryLayout.mlpLayerCount ? document->telemetryLayout.mlpLayers[0].weights.firstValueIndex : 0;
    const TsncCompressMlpTelemetryLayout*    lastMlpLayer          = document->telemetryLayout.mlpLayerCount ? &document->telemetryLayout.mlpLayers[document->telemetryLayout.mlpLayerCount - 1] : NULL;
    const uint32_t                           mlpRangeEnd           = lastMlpLayer ? lastMlpLayer->biases.firstValueIndex + lastMlpLayer->biases.valueCount : mlpFirstValueIndex;
    const uint32_t                           latentFirstValueIndex = document->telemetryLayout.latentCount ? document->telemetryLayout.latents[0].values.firstValueIndex : mlpRangeEnd;
    const TsncCompressLatentTelemetryLayout* lastLatent            = document->telemetryLayout.latentCount ? &document->telemetryLayout.latents[document->telemetryLayout.latentCount - 1] : NULL;
    const uint32_t                           latentRangeEnd        = lastLatent ? lastLatent->values.firstValueIndex + lastLatent->values.valueCount : latentFirstValueIndex;
    const uint32_t                           mlpValueCount         = document->collectMlpHistory ? mlpRangeEnd - mlpFirstValueIndex : 0;
    const uint32_t                           latentValueCount      = document->collectLatentHistory ? latentRangeEnd - latentFirstValueIndex : 0;

    EditorHistoryRecord record = {};
    record.checkpoint          = *checkpoint;
    const bool succeeded       = fwrite(&record, sizeof(record), 1, document->telemetryFile) == 1 &&
                           (!mlpValueCount || fwrite(values + mlpFirstValueIndex, sizeof(TsncCompressTelemetryValue), mlpValueCount, document->telemetryFile) == mlpValueCount) &&
                           (!latentValueCount || fwrite(values + latentFirstValueIndex, sizeof(TsncCompressTelemetryValue), latentValueCount, document->telemetryFile) == latentValueCount) &&
                           fflush(document->telemetryFile) == 0;
    if (succeeded)
    {
        document->telemetryCheckpointCount++;
        document->trainingHistoryAvailable = true;
        document->mlpHistoryAvailable      = mlpValueCount > 0;
        document->latentHistoryAvailable   = latentValueCount > 0;
    }
    return succeeded;
}

static void configureHistoryHeader(const EditorDocument* document, EditorHistoryHeader* outHeader)
{
    memset(outHeader, 0, sizeof(EditorHistoryHeader));
    outHeader->magic            = EDITOR_HISTORY_MAGIC;
    outHeader->version          = EDITOR_HISTORY_VERSION;
    outHeader->sourceValueCount = document->telemetryLayout.valueCount;

    if (document->telemetryLayout.mlpLayerCount)
    {
        const TsncCompressMlpTelemetryLayout* firstLayer = &document->telemetryLayout.mlpLayers[0];
        const TsncCompressMlpTelemetryLayout* lastLayer  = &document->telemetryLayout.mlpLayers[document->telemetryLayout.mlpLayerCount - 1];
        outHeader->mlpFirstValueIndex                    = firstLayer->weights.firstValueIndex;
        if (document->collectMlpHistory)
            outHeader->mlpValueCount = lastLayer->biases.firstValueIndex + lastLayer->biases.valueCount - outHeader->mlpFirstValueIndex;
    }

    if (document->telemetryLayout.latentCount)
    {
        const TsncCompressLatentTelemetryLayout* firstLatent = &document->telemetryLayout.latents[0];
        const TsncCompressLatentTelemetryLayout* lastLatent  = &document->telemetryLayout.latents[document->telemetryLayout.latentCount - 1];
        outHeader->latentFirstValueIndex                     = firstLatent->values.firstValueIndex;
        if (document->collectLatentHistory)
            outHeader->latentValueCount = lastLatent->values.firstValueIndex + lastLatent->values.valueCount - outHeader->latentFirstValueIndex;
    }
    outHeader->storedValueCount = outHeader->mlpValueCount + outHeader->latentValueCount;
}

static bool mapHistoryValueIndex(const EditorHistoryHeader* header, uint32_t sourceValueIndex, uint32_t* outStoredValueIndex)
{
    if (header->mlpValueCount && sourceValueIndex >= header->mlpFirstValueIndex && sourceValueIndex < header->mlpFirstValueIndex + header->mlpValueCount)
    {
        *outStoredValueIndex = sourceValueIndex - header->mlpFirstValueIndex;
        return true;
    }
    if (header->latentValueCount && sourceValueIndex >= header->latentFirstValueIndex && sourceValueIndex < header->latentFirstValueIndex + header->latentValueCount)
    {
        *outStoredValueIndex = header->mlpValueCount + sourceValueIndex - header->latentFirstValueIndex;
        return true;
    }
    return false;
}

static bool createTelemetryArchive(EditorDocument* document)
{
    if (document->telemetryFile)
        fclose(document->telemetryFile);
    EditorHistoryHeader header = {};
    configureHistoryHeader(document, &header);
    document->telemetryFile = NULL;
    if (header.storedValueCount == 0)
        return true;

    document->telemetryFile = tmpfile();
    if (!document->telemetryFile)
        return false;
    return fwrite(&header, sizeof(header), 1, document->telemetryFile) == 1 && fflush(document->telemetryFile) == 0;
}

static DWORD WINAPI compressionWorker(void* parameter)
{
    EditorDocument*               document             = (EditorDocument*)parameter;
    TsncCompressContext           context              = {};
    TsncContextParameters         contextParameters    = {document->device, malloc, free};
    TsncCompressTextureCollection inputTextures        = {};
    TsncCompressParameters        parameters           = {};
    uint32_t                      chunkSize            = 0;
    uint32_t                      checkpointCadence    = 0;
    bool                          emitCheckpoints      = false;
    bool                          collectMlpHistory    = false;
    bool                          collectLatentHistory = false;

    EnterCriticalSection(&document->lock);
    inputTextures.textureCount = document->imageCount;
    for (uint32_t imageIndex = 0; imageIndex < document->imageCount; ++imageIndex)
    {
        inputTextures.textures[imageIndex].data                     = document->images[imageIndex].rgbPixels;
        inputTextures.textures[imageIndex].dataSize                 = (size_t)document->images[imageIndex].width * document->images[imageIndex].height * EDITOR_CHANNEL_COUNT;
        inputTextures.textures[imageIndex].description.dimensions   = TSNC_COMPRESS_TEXTURE_DIMENSIONS_2D;
        inputTextures.textures[imageIndex].description.width        = document->images[imageIndex].width;
        inputTextures.textures[imageIndex].description.height       = document->images[imageIndex].height;
        inputTextures.textures[imageIndex].description.mipLevels    = 1;
        inputTextures.textures[imageIndex].description.channelCount = EDITOR_CHANNEL_COUNT;
        inputTextures.textures[imageIndex].description.format       = TSNC_TEXTURE_FORMAT_UNCOMPRESSED;
        inputTextures.textures[imageIndex].description.valueFormat  = TSNC_VALUE_FORMAT_UINT8;
    }
    parameters           = document->parameters;
    chunkSize            = document->chunkIterationCount;
    checkpointCadence    = document->checkpointCadence;
    emitCheckpoints      = document->emitCheckpoints;
    collectMlpHistory    = document->collectMlpHistory;
    collectLatentHistory = document->collectLatentHistory;
    LeaveCriticalSection(&document->lock);

    TsncReturnCode result         = tsncCompressContextCreate(&contextParameters, &context);
    bool           contextCreated = result == TSNC_OK;
    if (result == TSNC_OK)
        result = tsncCompressSessionBegin(&context, &parameters, &inputTextures, TSNC_COMPRESS_SESSION_TELEMETRY_ENABLED);

    TsncCompressTelemetryLayout telemetryLayout = {};
    if (result == TSNC_OK)
        result = tsncCompressSessionGetTelemetryLayout(&context, &telemetryLayout);

    size_t bundleDataSize = 0;
    if (result == TSNC_OK)
        result = tsncCompressGetCompressedBundleDataSize(&parameters, &inputTextures, &bundleDataSize);

    TsncCompressTelemetryValue* telemetryValues = NULL;
    const bool                  historyEnabled  = collectMlpHistory || collectLatentHistory;
    if (result == TSNC_OK && historyEnabled)
    {
        telemetryValues = (TsncCompressTelemetryValue*)malloc((size_t)telemetryLayout.valueCount * sizeof(TsncCompressTelemetryValue));
        if (!telemetryValues)
            result = TSNC_ERROR_OUT_OF_MEMORY;
    }

    if (result == TSNC_OK)
    {
        EnterCriticalSection(&document->lock);
        document->telemetryLayout = telemetryLayout;
        const bool archiveCreated = historyEnabled ? createTelemetryArchive(document) : true;
        LeaveCriticalSection(&document->lock);
        if (!archiveCreated)
            result = TSNC_ERROR_IO;
    }

    TsncCompressSessionStatus status         = {};
    uint32_t                  nextCheckpoint = checkpointCadence;
    while (result == TSNC_OK && status.completedIterationCount < parameters.iterationCount)
    {
        WaitForSingleObject(document->runEvent, INFINITE);
        if (InterlockedCompareExchange(&document->cancelRequested, 0, 0))
            break;

        const bool singleStep = InterlockedExchange(&document->singleStepRequested, 0) != 0;
        if (singleStep)
        {
            EnterCriticalSection(&document->lock);
            if (document->compressionState == EDITOR_COMPRESSION_PAUSED)
                ResetEvent(document->runEvent);
            LeaveCriticalSection(&document->lock);
        }

        const uint32_t remaining    = parameters.iterationCount - status.completedIterationCount;
        const uint32_t toCheckpoint = nextCheckpoint > status.completedIterationCount ? nextCheckpoint - status.completedIterationCount : 1;
        const uint32_t count        = singleStep ? 1 : TSNC_MIN(chunkSize, TSNC_MIN(remaining, toCheckpoint));
        result                      = tsncCompressSessionRunIterations(&context, count, &status);
        if (result != TSNC_OK)
            break;

        EnterCriticalSection(&document->lock);
        document->sessionStatus = status;
        LeaveCriticalSection(&document->lock);

        const bool requested      = InterlockedExchange(&document->checkpointRequested, 0) != 0;
        const bool periodicDue    = status.completedIterationCount >= nextCheckpoint;
        const bool finalIteration = status.completedIterationCount == parameters.iterationCount;
        const bool telemetryDue   = singleStep || requested || periodicDue || finalIteration;
        if (!telemetryDue)
            continue;

        if (historyEnabled)
        {
            TsncCompressTelemetryCheckpoint telemetryCheckpoint = {};
            result                                              = tsncCompressSessionReadTelemetry(&context, telemetryValues, telemetryLayout.valueCount, &telemetryCheckpoint);
            if (result == TSNC_OK)
            {
                EnterCriticalSection(&document->lock);
                const bool appended = appendTelemetry(document, &telemetryCheckpoint, telemetryValues);
                LeaveCriticalSection(&document->lock);
                if (!appended)
                    result = TSNC_ERROR_IO;
            }
        }

        const bool checkpointDue = !finalIteration && (singleStep || requested || (emitCheckpoints && periodicDue));
        if (result == TSNC_OK && checkpointDue)
        {
            void* checkpointData = malloc(bundleDataSize);
            if (!checkpointData)
            {
                result = TSNC_ERROR_OUT_OF_MEMORY;
            }
            else
            {
                TsncTextureBundle checkpointBundle            = {};
                EditorPreview     previews[EDITOR_MAX_IMAGES] = {};
                uint32_t          previewCount                = 0;
                result                                        = tsncCompressSessionCreateCheckpoint(&context, checkpointData, bundleDataSize, &checkpointBundle);
                if (result == TSNC_OK)
                    result = decodeBundle(&checkpointBundle, previews, &previewCount);
                if (result == TSNC_OK)
                    publishBundle(document, checkpointData, bundleDataSize, &checkpointBundle, previews, previewCount, historyEnabled);
                else
                    free(checkpointData);
            }
        }

        while (nextCheckpoint <= status.completedIterationCount)
            nextCheckpoint += checkpointCadence;
    }

    const bool cancelled = InterlockedCompareExchange(&document->cancelRequested, 0, 0) != 0;
    if (result == TSNC_OK && !cancelled && status.completedIterationCount == parameters.iterationCount)
    {
        void*             finalData                   = malloc(bundleDataSize);
        TsncTextureBundle finalBundle                 = {};
        EditorPreview     previews[EDITOR_MAX_IMAGES] = {};
        uint32_t          previewCount                = 0;
        if (!finalData)
            result = TSNC_ERROR_OUT_OF_MEMORY;
        if (result == TSNC_OK)
            result = tsncCompressSessionFinish(&context, finalData, bundleDataSize, &finalBundle);
        if (result == TSNC_OK)
            result = decodeBundle(&finalBundle, previews, &previewCount);
        if (result == TSNC_OK)
            publishBundle(document, finalData, bundleDataSize, &finalBundle, previews, previewCount, historyEnabled);
        else
            free(finalData);
    }
    else if (contextCreated)
    {
        tsncCompressSessionCancel(&context);
    }

    if (contextCreated)
        tsncCompressContextDestroy(&context);
    free(telemetryValues);

    EnterCriticalSection(&document->lock);
    document->lastResult = result;
    if (cancelled)
    {
        document->compressionState = EDITOR_COMPRESSION_CANCELLED;
        strcpy_s(document->statusMessage, "Compression cancelled");
    }
    else if (result == TSNC_OK)
    {
        document->compressionState = EDITOR_COMPRESSION_COMPLETE;
        strcpy_s(document->statusMessage, "Compression complete");
    }
    else
    {
        document->compressionState = EDITOR_COMPRESSION_FAILED;
        sprintf_s(document->statusMessage, "Compression failed (0x%08x)", result);
    }
    LeaveCriticalSection(&document->lock);
    return result;
}

void editorDocumentInitialize(EditorDocument* document, ID3D12Device* device)
{
    memset(document, 0, sizeof(EditorDocument));
    document->device               = device;
    document->chunkIterationCount  = 5;
    document->checkpointCadence    = 25;
    document->emitCheckpoints      = true;
    document->collectMlpHistory    = true;
    document->collectLatentHistory = true;
    document->compressionState     = EDITOR_COMPRESSION_IDLE;
    InitializeCriticalSection(&document->lock);
    document->runEvent = CreateEventW(NULL, TRUE, TRUE, NULL);
    tsncCompressGetOptionsForPreset(TSNC_COMPRESS_QUALITY_PRESET_PREVIEW, &document->parameters);
    strcpy_s(document->statusMessage, "Ready");
}

void editorDocumentShutdown(EditorDocument* document)
{
    editorDocumentCancelCompression(document);
    if (document->workerThread)
    {
        WaitForSingleObject(document->workerThread, INFINITE);
        CloseHandle(document->workerThread);
    }
    if (document->runEvent)
        CloseHandle(document->runEvent);
    if (document->telemetryFile)
        fclose(document->telemetryFile);
    clearImages(document);
    clearPendingPreviews(document);
    clearBundle(document);
    DeleteCriticalSection(&document->lock);
    memset(document, 0, sizeof(EditorDocument));
}

TsncReturnCode editorDocumentAddImagePath(EditorDocument* document, const char* path)
{
    TSNC_RETURN_ON_ERROR(document, TSNC_ERROR_NULL_POINTER);
    TSNC_RETURN_ON_ERROR(path, TSNC_ERROR_NULL_POINTER);

    EditorImage    image  = {};
    TsncReturnCode result = loadImage(path, &image);
    TSNC_RETURN_ON_ERROR(result == TSNC_OK, result);

    EnterCriticalSection(&document->lock);
    TsncReturnCode validationResult = TSNC_OK;
    if (document->workerThread)
        validationResult = TSNC_ERROR_CONTEXT_IN_USE;
    else if (document->imageCount >= EDITOR_MAX_IMAGES)
        validationResult = TSNC_ERROR_OUT_OF_BOUNDS;
    else if (document->imageCount > 0 && (image.width != document->images[0].width || image.height != document->images[0].height))
        validationResult = TSNC_ERROR_INVALID_ARGUMENT;
    if (validationResult != TSNC_OK)
    {
        LeaveCriticalSection(&document->lock);
        freeImage(&image);
        return validationResult;
    }

    if (document->mode != EDITOR_DOCUMENT_IMAGES)
    {
        clearImages(document);
    }
    if (document->mode != EDITOR_DOCUMENT_IMAGES || document->bundleValid)
    {
        clearBundle(document);
        clearPendingPreviews(document);
        if (document->telemetryFile)
        {
            fclose(document->telemetryFile);
            document->telemetryFile = NULL;
        }
        memset(&document->telemetryLayout, 0, sizeof(document->telemetryLayout));
        document->telemetryCheckpointCount = 0;
    }
    document->mode                         = EDITOR_DOCUMENT_IMAGES;
    document->compressionState             = EDITOR_COMPRESSION_IDLE;
    document->trainingHistoryAvailable     = false;
    document->mlpHistoryAvailable          = false;
    document->latentHistoryAvailable       = false;
    document->images[document->imageCount] = image;
    const size_t previewSize               = (size_t)image.width * image.height * 4;
    uint8_t*     previewCopy               = (uint8_t*)malloc(previewSize);
    if (previewCopy)
    {
        memcpy(previewCopy, image.rgbaPixels, previewSize);
        document->pendingPreviews[document->imageCount].pixels     = previewCopy;
        document->pendingPreviews[document->imageCount].width      = image.width;
        document->pendingPreviews[document->imageCount].height     = image.height;
        document->pendingPreviews[document->imageCount].mipIndex   = 0;
        document->pendingPreviews[document->imageCount].generation = ++document->previewGeneration;
    }
    document->imageCount++;
    document->previewCount = document->imageCount;
    sprintf_s(document->statusMessage, "Loaded %u texture%s", document->imageCount, document->imageCount == 1 ? "" : "s");
    LeaveCriticalSection(&document->lock);
    return TSNC_OK;
}

TsncReturnCode editorDocumentMoveImage(EditorDocument* document, uint32_t fromIndex, uint32_t toIndex)
{
    TSNC_RETURN_ON_ERROR(document, TSNC_ERROR_NULL_POINTER);
    TSNC_RETURN_ON_ERROR(!document->workerThread, TSNC_ERROR_CONTEXT_IN_USE);
    TSNC_RETURN_ON_ERROR(document->mode == EDITOR_DOCUMENT_IMAGES, TSNC_ERROR_INVALID_ARGUMENT);
    TSNC_RETURN_ON_ERROR(fromIndex < document->imageCount && toIndex < document->imageCount, TSNC_ERROR_OUT_OF_BOUNDS);
    if (fromIndex == toIndex)
        return TSNC_OK;

    EnterCriticalSection(&document->lock);
    EditorImage movedImage = document->images[fromIndex];
    if (fromIndex < toIndex)
    {
        memmove(&document->images[fromIndex], &document->images[fromIndex + 1], (size_t)(toIndex - fromIndex) * sizeof(EditorImage));
    }
    else
    {
        memmove(&document->images[toIndex + 1], &document->images[toIndex], (size_t)(fromIndex - toIndex) * sizeof(EditorImage));
    }
    document->images[toIndex] = movedImage;

    clearBundle(document);
    if (document->telemetryFile)
        fclose(document->telemetryFile);
    document->telemetryFile            = NULL;
    document->telemetryCheckpointCount = 0;
    document->trainingHistoryAvailable = false;
    document->mlpHistoryAvailable      = false;
    document->latentHistoryAvailable   = false;
    memset(&document->telemetryLayout, 0, sizeof(document->telemetryLayout));
    memset(&document->sessionStatus, 0, sizeof(document->sessionStatus));
    document->compressionState    = EDITOR_COMPRESSION_IDLE;
    document->previewResetPending = true;
    const bool previewsQueued     = queueOriginalPreviews(document);
    strcpy_s(document->statusMessage, previewsQueued ? "Input texture order updated" : "Input order updated; preview allocation failed");
    LeaveCriticalSection(&document->lock);
    return previewsQueued ? TSNC_OK : TSNC_ERROR_OUT_OF_MEMORY;
}

static TsncReturnCode openBundlePath(EditorDocument* document, const char* path)
{
    void*  bundleData     = NULL;
    size_t bundleDataSize = 0;
    if (!readFile(path, &bundleData, &bundleDataSize))
        return TSNC_ERROR_IO;
    TsncTextureBundle bundle = {};
    TsncReturnCode    result = tsncTextureBundleCreateFromBuffer(bundleData, bundleDataSize, &bundle);
    if (result != TSNC_OK)
    {
        free(bundleData);
        return result;
    }

    EditorPreview previews[EDITOR_MAX_IMAGES] = {};
    uint32_t      previewCount                = 0;
    result                                    = decodeBundle(&bundle, previews, &previewCount);
    if (result != TSNC_OK)
    {
        free(bundleData);
        return result;
    }

    EnterCriticalSection(&document->lock);
    clearImages(document);
    clearBundle(document);
    clearPendingPreviews(document);
    if (document->telemetryFile)
    {
        fclose(document->telemetryFile);
        document->telemetryFile = NULL;
    }
    document->mode                     = EDITOR_DOCUMENT_BUNDLE;
    document->compressionState         = EDITOR_COMPRESSION_IDLE;
    document->telemetryCheckpointCount = 0;
    memset(&document->telemetryLayout, 0, sizeof(document->telemetryLayout));
    document->bundleData               = bundleData;
    document->bundleDataSize           = bundleDataSize;
    document->bundle                   = bundle;
    document->bundleValid              = true;
    document->trainingHistoryAvailable = false;
    document->mlpHistoryAvailable      = false;
    document->latentHistoryAvailable   = false;
    document->previewCount             = previewCount;
    document->previewGeneration++;
    for (uint32_t previewIndex = 0; previewIndex < previewCount; ++previewIndex)
    {
        document->pendingPreviews[previewIndex]            = previews[previewIndex];
        document->pendingPreviews[previewIndex].generation = document->previewGeneration;
    }
    strcpy_s(document->statusMessage, "Texture set loaded");
    LeaveCriticalSection(&document->lock);
    return TSNC_OK;
}

static DWORD WINAPI bundleLoadWorker(void* parameter)
{
    EditorDocument* document = (EditorDocument*)parameter;
    char            path[EDITOR_PATH_CAPACITY];
    EnterCriticalSection(&document->lock);
    strcpy_s(path, document->workerPath);
    LeaveCriticalSection(&document->lock);

    const TsncReturnCode result = openBundlePath(document, path);
    EnterCriticalSection(&document->lock);
    document->lastResult = result;
    if (result != TSNC_OK)
    {
        document->compressionState = EDITOR_COMPRESSION_IDLE;
        sprintf_s(document->statusMessage, "Open texture set failed (0x%08x)", result);
    }
    LeaveCriticalSection(&document->lock);
    return result;
}

TsncReturnCode editorDocumentOpenBundlePath(EditorDocument* document, const char* path)
{
    TSNC_RETURN_ON_ERROR(document, TSNC_ERROR_NULL_POINTER);
    TSNC_RETURN_ON_ERROR(path, TSNC_ERROR_NULL_POINTER);
    TSNC_RETURN_ON_ERROR(!document->workerThread, TSNC_ERROR_CONTEXT_IN_USE);
    return openBundlePath(document, path);
}

TsncReturnCode editorDocumentBeginOpenBundlePath(EditorDocument* document, const char* path)
{
    TSNC_RETURN_ON_ERROR(document, TSNC_ERROR_NULL_POINTER);
    TSNC_RETURN_ON_ERROR(path, TSNC_ERROR_NULL_POINTER);
    TSNC_RETURN_ON_ERROR(!document->workerThread, TSNC_ERROR_CONTEXT_IN_USE);
    TSNC_RETURN_ON_ERROR(strlen(path) < EDITOR_PATH_CAPACITY, TSNC_ERROR_OUT_OF_BOUNDS);

    EnterCriticalSection(&document->lock);
    strcpy_s(document->workerPath, path);
    document->compressionState = EDITOR_COMPRESSION_LOADING;
    strcpy_s(document->statusMessage, "Loading texture set");
    LeaveCriticalSection(&document->lock);

    document->workerThread = CreateThread(NULL, 0, bundleLoadWorker, document, 0, NULL);
    if (!document->workerThread)
    {
        EnterCriticalSection(&document->lock);
        document->compressionState = EDITOR_COMPRESSION_IDLE;
        document->lastResult       = TSNC_ERROR_OUT_OF_MEMORY;
        strcpy_s(document->statusMessage, "Unable to start texture set loader");
        LeaveCriticalSection(&document->lock);
        return TSNC_ERROR_OUT_OF_MEMORY;
    }
    return TSNC_OK;
}

TsncReturnCode editorDocumentSaveBundlePath(EditorDocument* document, const char* path)
{
    TSNC_RETURN_ON_ERROR(document, TSNC_ERROR_NULL_POINTER);
    TSNC_RETURN_ON_ERROR(path, TSNC_ERROR_NULL_POINTER);
    TSNC_RETURN_ON_ERROR(!document->workerThread, TSNC_ERROR_CONTEXT_IN_USE);

    EnterCriticalSection(&document->lock);
    size_t         serializedSize = 0;
    TsncReturnCode returnCode     = TSNC_ERROR_NOT_INITIALIZED;
    if (document->bundleValid)
        returnCode = tsncTextureBundleGetBufferSize(&document->bundle, &serializedSize);
    void* serializedData = returnCode == TSNC_OK ? malloc(serializedSize) : NULL;
    if (returnCode == TSNC_OK && !serializedData)
        returnCode = TSNC_ERROR_OUT_OF_MEMORY;
    if (returnCode == TSNC_OK)
        returnCode = tsncTextureBundleSerializeToBuffer(&document->bundle, serializedData, serializedSize);
    LeaveCriticalSection(&document->lock);

    if (returnCode == TSNC_OK && !writeFileAtomically(path, serializedData, serializedSize))
        returnCode = TSNC_ERROR_IO;
    free(serializedData);
    return returnCode;
}

TsncReturnCode editorDocumentStartCompression(EditorDocument* document)
{
    TSNC_RETURN_ON_ERROR(document, TSNC_ERROR_NULL_POINTER);
    TSNC_RETURN_ON_ERROR(document->imageCount >= EDITOR_MIN_IMAGES, TSNC_ERROR_INVALID_ARGUMENT);
    TSNC_RETURN_ON_ERROR(document->checkpointCadence > 0, TSNC_ERROR_INVALID_ARGUMENT)
    TSNC_RETURN_ON_ERROR(!document->workerThread, TSNC_ERROR_CONTEXT_IN_USE);

    InterlockedExchange(&document->cancelRequested, 0);
    InterlockedExchange(&document->checkpointRequested, 0);
    InterlockedExchange(&document->singleStepRequested, 0);
    SetEvent(document->runEvent);
    clearBundle(document);
    clearPendingPreviews(document);
    document->previewGeneration++;
    document->previewResetPending = true;
    memset(&document->sessionStatus, 0, sizeof(document->sessionStatus));
    document->telemetryCheckpointCount = 0;
    if (document->telemetryFile)
    {
        fclose(document->telemetryFile);
        document->telemetryFile = NULL;
    }
    memset(&document->telemetryLayout, 0, sizeof(document->telemetryLayout));
    document->trainingHistoryAvailable = false;
    document->mlpHistoryAvailable      = false;
    document->latentHistoryAvailable   = false;
    document->estimatedTelemetryBytes  = editorDocumentEstimateTelemetryBytes(document);
    document->compressionState         = EDITOR_COMPRESSION_RUNNING;
    strcpy_s(document->statusMessage, "Preparing compression");
    document->workerThread = CreateThread(NULL, 0, compressionWorker, document, 0, NULL);
    if (!document->workerThread)
    {
        document->compressionState = EDITOR_COMPRESSION_FAILED;
        document->lastResult       = TSNC_ERROR_OUT_OF_MEMORY;
        return document->lastResult;
    }
    return TSNC_OK;
}

void editorDocumentSetPaused(EditorDocument* document, bool paused)
{
    if (!document || !document->workerThread || (document->compressionState != EDITOR_COMPRESSION_RUNNING && document->compressionState != EDITOR_COMPRESSION_PAUSED))
        return;
    EnterCriticalSection(&document->lock);
    document->compressionState = paused ? EDITOR_COMPRESSION_PAUSED : EDITOR_COMPRESSION_RUNNING;
    LeaveCriticalSection(&document->lock);
    if (paused)
        ResetEvent(document->runEvent);
    else
        SetEvent(document->runEvent);
}

void editorDocumentRequestSingleStep(EditorDocument* document)
{
    if (!document || !document->workerThread || document->compressionState != EDITOR_COMPRESSION_PAUSED)
        return;
    InterlockedExchange(&document->singleStepRequested, 1);
    SetEvent(document->runEvent);
}

void editorDocumentRequestCheckpoint(EditorDocument* document)
{
    if (document && (document->compressionState == EDITOR_COMPRESSION_RUNNING || document->compressionState == EDITOR_COMPRESSION_PAUSED))
        InterlockedExchange(&document->checkpointRequested, 1);
}

TsncReturnCode editorDocumentClearTelemetryHistory(EditorDocument* document)
{
    TSNC_RETURN_ON_ERROR(document, TSNC_ERROR_NULL_POINTER);

    EnterCriticalSection(&document->lock);
    const bool compressionActive = document->compressionState == EDITOR_COMPRESSION_RUNNING || document->compressionState == EDITOR_COMPRESSION_PAUSED;
    bool       archiveCreated    = true;
    if (compressionActive && document->telemetryLayout.valueCount > 0)
    {
        archiveCreated                     = createTelemetryArchive(document);
        document->trainingHistoryAvailable = false;
        document->mlpHistoryAvailable      = false;
        document->latentHistoryAvailable   = false;
    }
    else
    {
        if (document->telemetryFile)
            fclose(document->telemetryFile);
        document->telemetryFile            = NULL;
        document->trainingHistoryAvailable = false;
        document->mlpHistoryAvailable      = false;
        document->latentHistoryAvailable   = false;
        document->mlpHistoryAvailable      = false;
        document->latentHistoryAvailable   = false;
    }
    document->telemetryCheckpointCount = 0;
    if (archiveCreated)
        strcpy_s(document->statusMessage, compressionActive ? "Training history cleared; recording continues" : "Training history cleared");
    else
        strcpy_s(document->statusMessage, "Unable to reset training history");
    LeaveCriticalSection(&document->lock);
    return archiveCreated ? TSNC_OK : TSNC_ERROR_IO;
}

void editorDocumentCancelCompression(EditorDocument* document)
{
    if (!document || !document->workerThread || (document->compressionState != EDITOR_COMPRESSION_RUNNING && document->compressionState != EDITOR_COMPRESSION_PAUSED))
        return;
    InterlockedExchange(&document->cancelRequested, 1);
    SetEvent(document->runEvent);
}

void editorDocumentUpdate(EditorDocument* document)
{
    if (document && document->workerThread && WaitForSingleObject(document->workerThread, 0) == WAIT_OBJECT_0)
    {
        CloseHandle(document->workerThread);
        document->workerThread = NULL;
    }
}

bool editorDocumentConsumePreview(EditorDocument* document, uint32_t imageIndex, EditorPreview* outPreview)
{
    if (!document || !outPreview || imageIndex >= EDITOR_MAX_IMAGES)
        return false;
    EnterCriticalSection(&document->lock);
    const bool available = document->pendingPreviews[imageIndex].pixels != NULL;
    if (available)
    {
        *outPreview = document->pendingPreviews[imageIndex];
        memset(&document->pendingPreviews[imageIndex], 0, sizeof(EditorPreview));
    }
    LeaveCriticalSection(&document->lock);
    return available;
}

bool editorDocumentConsumePreviewReset(EditorDocument* document)
{
    if (!document)
        return false;
    EnterCriticalSection(&document->lock);
    const bool resetPending       = document->previewResetPending;
    document->previewResetPending = false;
    LeaveCriticalSection(&document->lock);
    return resetPending;
}

static uint32_t getBundleOutputCount(const TsncTextureBundle* bundle)
{
    uint32_t outputTextureCount = 0;
    if (tsncTextureBundleGetOutputTextureCount(bundle, &outputTextureCount) != TSNC_OK)
        return 0;
    return TSNC_MIN(outputTextureCount, EDITOR_MAX_IMAGES);
}

uint32_t editorDocumentGetPreviewMipCount(EditorDocument* document, uint32_t imageIndex)
{
    if (!document)
        return 0;
    EnterCriticalSection(&document->lock);
    uint32_t mipCount = 0;
    if (document->bundleValid && imageIndex < getBundleOutputCount(&document->bundle))
    {
        TsncLatentSurface* baseLatent = NULL;
        if (tsncTextureBundleGetLatentSurfaceAtIndex(&document->bundle, 0, &baseLatent) == TSNC_OK)
            tsncLatentSurfaceGetMipCount(baseLatent, &mipCount);
    }
    else if (imageIndex < document->imageCount)
    {
        mipCount = 1;
    }
    LeaveCriticalSection(&document->lock);
    return mipCount;
}

TsncReturnCode editorDocumentDecodePreviewMip(EditorDocument* document, uint32_t imageIndex, uint32_t mipIndex, EditorPreview* outPreview)
{
    TSNC_RETURN_ON_ERROR(document, TSNC_ERROR_NULL_POINTER);
    TSNC_RETURN_ON_ERROR(outPreview, TSNC_ERROR_NULL_POINTER);
    memset(outPreview, 0, sizeof(EditorPreview));

    TsncTextureBundle bundle     = {};
    uint64_t          generation = 0;
    EnterCriticalSection(&document->lock);
    if (!document->bundleValid)
    {
        LeaveCriticalSection(&document->lock);
        return TSNC_ERROR_NOT_INITIALIZED;
    }
    bundle     = document->bundle;
    generation = document->previewGeneration;
    LeaveCriticalSection(&document->lock);
    TSNC_RETURN_ON_ERROR(imageIndex < getBundleOutputCount(&bundle), TSNC_ERROR_OUT_OF_BOUNDS);

    TsncLatentSurface* baseLatent = NULL;
    uint32_t           mipCount   = 0;
    uint32_t           width      = 0;
    uint32_t           height     = 0;
    TsncReturnCode     result     = tsncTextureBundleGetLatentSurfaceAtIndex(&bundle, 0, &baseLatent);
    if (result == TSNC_OK)
        result = tsncLatentSurfaceGetMipCount(baseLatent, &mipCount);
    if (result == TSNC_OK && mipIndex >= mipCount)
        result = TSNC_ERROR_OUT_OF_BOUNDS;
    if (result == TSNC_OK)
        result = tsncGetMipDimensionsForMipLevel(baseLatent, mipIndex, &width, &height);

    TsncDecompressionContext context = {};
    if (result == TSNC_OK)
        result = tsncDecompressCreateContext(&bundle, &context);
    if (result == TSNC_OK)
    {
        const size_t outputSize = (size_t)width * height * sizeof(TsncColorRgba8);
        outPreview->pixels      = (uint8_t*)malloc(outputSize);
        if (!outPreview->pixels)
            result = TSNC_ERROR_OUT_OF_MEMORY;
        else
            result = tsncDecompressMipLevel(&context, imageIndex, mipIndex, outPreview->pixels, outputSize);
    }
    if (result == TSNC_OK)
    {
        outPreview->width      = width;
        outPreview->height     = height;
        outPreview->mipIndex   = mipIndex;
        outPreview->generation = generation;
    }
    else
    {
        free(outPreview->pixels);
        memset(outPreview, 0, sizeof(EditorPreview));
    }
    return result;
}

static DWORD WINAPI previewMipWorker(void* parameter)
{
    EditorDocument* document = (EditorDocument*)parameter;
    uint32_t        imageIndex;
    uint32_t        mipIndex;
    EnterCriticalSection(&document->lock);
    imageIndex = document->workerPreviewImageIndex;
    mipIndex   = document->workerPreviewMipIndex;
    LeaveCriticalSection(&document->lock);

    EditorPreview        preview = {};
    const TsncReturnCode result  = editorDocumentDecodePreviewMip(document, imageIndex, mipIndex, &preview);
    EnterCriticalSection(&document->lock);
    document->compressionState = document->workerReturnState;
    document->lastResult       = result;
    if (result == TSNC_OK)
    {
        free(document->pendingPreviews[imageIndex].pixels);
        preview.generation                    = ++document->previewGeneration;
        document->pendingPreviews[imageIndex] = preview;
        sprintf_s(document->statusMessage, "Decoded image %u mip %u", imageIndex, mipIndex);
    }
    else
    {
        free(preview.pixels);
        sprintf_s(document->statusMessage, "Decode preview mip failed (0x%08x)", result);
    }
    LeaveCriticalSection(&document->lock);
    return result;
}

TsncReturnCode editorDocumentBeginDecodePreviewMip(EditorDocument* document, uint32_t imageIndex, uint32_t mipIndex)
{
    TSNC_RETURN_ON_ERROR(document, TSNC_ERROR_NULL_POINTER);
    TSNC_RETURN_ON_ERROR(!document->workerThread, TSNC_ERROR_CONTEXT_IN_USE);
    TSNC_RETURN_ON_ERROR(document->bundleValid, TSNC_ERROR_NOT_INITIALIZED);
    TSNC_RETURN_ON_ERROR(mipIndex < editorDocumentGetPreviewMipCount(document, imageIndex), TSNC_ERROR_OUT_OF_BOUNDS);

    EnterCriticalSection(&document->lock);
    document->workerPreviewImageIndex = imageIndex;
    document->workerPreviewMipIndex   = mipIndex;
    document->workerReturnState       = document->compressionState;
    document->compressionState        = EDITOR_COMPRESSION_DECODING_PREVIEW;
    strcpy_s(document->statusMessage, "Decoding preview mip");
    LeaveCriticalSection(&document->lock);

    document->workerThread = CreateThread(NULL, 0, previewMipWorker, document, 0, NULL);
    if (!document->workerThread)
    {
        EnterCriticalSection(&document->lock);
        document->compressionState = document->workerReturnState;
        document->lastResult       = TSNC_ERROR_OUT_OF_MEMORY;
        LeaveCriticalSection(&document->lock);
        return TSNC_ERROR_OUT_OF_MEMORY;
    }
    return TSNC_OK;
}

bool editorDocumentReadTelemetrySeries(EditorDocument* document, uint32_t valueIndex, EditorTelemetrySeries* outSeries)
{
    if (!document || !outSeries)
        return false;
    memset(outSeries, 0, sizeof(EditorTelemetrySeries));

    EditorTelemetrySet set = {};
    if (!editorDocumentReadTelemetrySet(document, &valueIndex, 1, &set))
        return false;

    outSeries->count      = set.pointCount;
    outSeries->capacity   = set.pointCount;
    outSeries->iterations = set.iterations;
    outSeries->values     = set.values;
    return true;
}

bool editorDocumentReadTelemetrySet(EditorDocument* document, const uint32_t* valueIndices, uint32_t valueIndexCount, EditorTelemetrySet* outSet)
{
    if (!document || !valueIndices || valueIndexCount == 0 || !outSet)
        return false;
    memset(outSet, 0, sizeof(EditorTelemetrySet));

    EnterCriticalSection(&document->lock);
    const uint32_t checkpointCount = document->telemetryCheckpointCount;
    const uint32_t valueCount      = document->telemetryLayout.valueCount;
    if (!document->trainingHistoryAvailable || !document->telemetryFile || checkpointCount == 0)
    {
        LeaveCriticalSection(&document->lock);
        return false;
    }
    for (uint32_t valueIndex = 0; valueIndex < valueIndexCount; ++valueIndex)
    {
        if (valueIndices[valueIndex] >= valueCount)
        {
            LeaveCriticalSection(&document->lock);
            return false;
        }
    }

    FILE* file = document->telemetryFile;
    rewind(file);
    clearerr(file);
    EditorHistoryHeader header = {};
    bool succeeded = fread(&header, sizeof(header), 1, file) == 1 && header.magic == EDITOR_HISTORY_MAGIC && header.version == EDITOR_HISTORY_VERSION && header.sourceValueCount == valueCount;

    uint32_t* storedValueIndices = succeeded ? (uint32_t*)malloc((size_t)valueIndexCount * sizeof(uint32_t)) : NULL;
    if (!storedValueIndices)
    {
        LeaveCriticalSection(&document->lock);
        return false;
    }
    for (uint32_t selectionIndex = 0; succeeded && selectionIndex < valueIndexCount; ++selectionIndex)
        succeeded = mapHistoryValueIndex(&header, valueIndices[selectionIndex], &storedValueIndices[selectionIndex]);

    outSet->iterations = succeeded ? (uint32_t*)malloc((size_t)checkpointCount * sizeof(uint32_t)) : NULL;
    outSet->values     = succeeded ? (TsncCompressTelemetryValue*)malloc((size_t)checkpointCount * valueIndexCount * sizeof(TsncCompressTelemetryValue)) : NULL;
    if (!outSet->iterations || !outSet->values)
        succeeded = false;

    TsncCompressTelemetryValue values[256];
    for (uint32_t checkpointIndex = 0; succeeded && checkpointIndex < checkpointCount; ++checkpointIndex)
    {
        EditorHistoryRecord record     = {};
        succeeded                      = fread(&record, sizeof(record), 1, file) == 1;
        uint32_t firstStoredValueIndex = 0;
        while (succeeded && firstStoredValueIndex < header.storedValueCount)
        {
            const uint32_t count = TSNC_MIN(header.storedValueCount - firstStoredValueIndex, (uint32_t)TSNC_ARRAY_ELEMENT_COUNT(values));
            succeeded            = fread(values, sizeof(TsncCompressTelemetryValue), count, file) == count;
            for (uint32_t selectionIndex = 0; succeeded && selectionIndex < valueIndexCount; ++selectionIndex)
            {
                const uint32_t selectedValueIndex = storedValueIndices[selectionIndex];
                if (selectedValueIndex >= firstStoredValueIndex && selectedValueIndex < firstStoredValueIndex + count)
                    outSet->values[(size_t)selectionIndex * checkpointCount + checkpointIndex] = values[selectedValueIndex - firstStoredValueIndex];
            }
            firstStoredValueIndex += count;
        }
        outSet->iterations[checkpointIndex] = record.checkpoint.completedIterationCount;
    }
    LeaveCriticalSection(&document->lock);
    free(storedValueIndices);

    if (!succeeded)
    {
        editorTelemetrySetDestroy(outSet);
        return false;
    }
    outSet->seriesCount = valueIndexCount;
    outSet->pointCount  = checkpointCount;
    return true;
}

static bool valueRangeIsStable(float minimum, float maximum)
{
    const float scale     = TSNC_MAX(fabsf(minimum), fabsf(maximum));
    const float tolerance = EDITOR_STABILITY_ABSOLUTE_TOLERANCE + EDITOR_STABILITY_RELATIVE_TOLERANCE * scale;
    return isfinite(minimum) && isfinite(maximum) && maximum - minimum <= tolerance;
}

static bool seekFileForward(FILE* file, uint64_t byteCount)
{
    while (byteCount > 0)
    {
        const long step = (long)TSNC_MIN(byteCount, (uint64_t)LONG_MAX);
        if (fseek(file, step, SEEK_CUR) != 0)
            return false;
        byteCount -= (uint64_t)step;
    }
    return true;
}

bool editorTelemetryValueIsStable(const TsncCompressTelemetryValue* values, uint32_t pointCount, uint32_t pointIndex, uint32_t duration)
{
    if (!values || duration < 2 || pointIndex >= pointCount || pointIndex + 1 < duration)
        return false;

    float          minimum    = FLT_MAX;
    float          maximum    = -FLT_MAX;
    const uint32_t firstPoint = pointIndex + 1 - duration;
    for (uint32_t currentPoint = firstPoint; currentPoint <= pointIndex; ++currentPoint)
    {
        minimum = TSNC_MIN(minimum, values[currentPoint].value);
        maximum = TSNC_MAX(maximum, values[currentPoint].value);
    }
    return valueRangeIsStable(minimum, maximum);
}

bool editorDocumentReadStabilityRange(EditorDocument* document, uint32_t firstValueIndex, uint32_t valueCount, uint32_t duration, uint8_t* outStableValues)
{
    if (!document || !outStableValues || valueCount == 0 || duration < 2)
        return false;
    memset(outStableValues, 0, valueCount);

    EnterCriticalSection(&document->lock);
    const uint32_t checkpointCount   = document->telemetryCheckpointCount;
    const uint32_t archiveValueCount = document->telemetryLayout.valueCount;
    if (!document->trainingHistoryAvailable || !document->telemetryFile || firstValueIndex >= archiveValueCount || valueCount > archiveValueCount - firstValueIndex)
    {
        LeaveCriticalSection(&document->lock);
        return false;
    }
    float* minimums = (float*)malloc((size_t)valueCount * sizeof(float));
    float* maximums = (float*)malloc((size_t)valueCount * sizeof(float));
    if (!minimums || !maximums)
    {
        free(maximums);
        free(minimums);
        LeaveCriticalSection(&document->lock);
        return false;
    }
    for (uint32_t valueIndex = 0; valueIndex < valueCount; ++valueIndex)
    {
        minimums[valueIndex] = FLT_MAX;
        maximums[valueIndex] = -FLT_MAX;
    }

    FILE* file = document->telemetryFile;
    rewind(file);
    clearerr(file);
    EditorHistoryHeader header = {};
    bool succeeded = fread(&header, sizeof(header), 1, file) == 1 && header.magic == EDITOR_HISTORY_MAGIC && header.version == EDITOR_HISTORY_VERSION && header.sourceValueCount == archiveValueCount;
    uint32_t firstStoredValueIndex = 0;
    uint32_t lastStoredValueIndex  = 0;
    if (succeeded)
        succeeded = mapHistoryValueIndex(&header, firstValueIndex, &firstStoredValueIndex) && mapHistoryValueIndex(&header, firstValueIndex + valueCount - 1, &lastStoredValueIndex) &&
                    lastStoredValueIndex - firstStoredValueIndex + 1 == valueCount;
    if (succeeded && checkpointCount < duration)
    {
        free(maximums);
        free(minimums);
        LeaveCriticalSection(&document->lock);
        return true;
    }
    const uint32_t firstCheckpoint  = checkpointCount - duration;
    const uint64_t checkpointStride = sizeof(EditorHistoryRecord) + (uint64_t)header.storedValueCount * sizeof(TsncCompressTelemetryValue);
    if (succeeded)
        succeeded = seekFileForward(file, (uint64_t)firstCheckpoint * checkpointStride);

    TsncCompressTelemetryValue values[256];
    for (uint32_t checkpointIndex = firstCheckpoint; succeeded && checkpointIndex < checkpointCount; ++checkpointIndex)
    {
        EditorHistoryRecord record = {};
        succeeded                  = fread(&record, sizeof(record), 1, file) == 1;
        if (succeeded)
            succeeded = seekFileForward(file, (uint64_t)firstStoredValueIndex * sizeof(TsncCompressTelemetryValue));

        uint32_t selectedValueIndex = 0;
        while (succeeded && selectedValueIndex < valueCount)
        {
            const uint32_t count = TSNC_MIN(valueCount - selectedValueIndex, (uint32_t)TSNC_ARRAY_ELEMENT_COUNT(values));
            succeeded            = fread(values, sizeof(TsncCompressTelemetryValue), count, file) == count;
            for (uint32_t valueIndex = 0; succeeded && valueIndex < count; ++valueIndex)
            {
                const float    value       = values[valueIndex].value;
                const uint32_t outputIndex = selectedValueIndex + valueIndex;
                minimums[outputIndex]      = TSNC_MIN(minimums[outputIndex], value);
                maximums[outputIndex]      = TSNC_MAX(maximums[outputIndex], value);
            }
            selectedValueIndex += count;
        }
        if (succeeded)
            succeeded = seekFileForward(file, (uint64_t)(header.storedValueCount - firstStoredValueIndex - valueCount) * sizeof(TsncCompressTelemetryValue));
    }
    LeaveCriticalSection(&document->lock);

    if (succeeded)
    {
        for (uint32_t valueIndex = 0; valueIndex < valueCount; ++valueIndex)
            outStableValues[valueIndex] = valueRangeIsStable(minimums[valueIndex], maximums[valueIndex]) ? 1 : 0;
    }
    free(maximums);
    free(minimums);
    return succeeded;
}

void editorTelemetrySeriesDestroy(EditorTelemetrySeries* series)
{
    if (!series)
        return;
    free(series->iterations);
    free(series->values);
    memset(series, 0, sizeof(EditorTelemetrySeries));
}

void editorTelemetrySetDestroy(EditorTelemetrySet* set)
{
    if (!set)
        return;
    free(set->iterations);
    free(set->values);
    memset(set, 0, sizeof(EditorTelemetrySet));
}

uint64_t editorDocumentEstimateTelemetryBytes(const EditorDocument* document)
{
    if (!document || document->imageCount < EDITOR_MIN_IMAGES || document->checkpointCadence == 0)
        return 0;

    const uint64_t outputCount = (uint64_t)document->imageCount * EDITOR_CHANNEL_COUNT;
    const uint64_t depth       = document->parameters.depth;
    uint64_t       valueCount  = document->collectMlpHistory ? (12 * depth + depth) + (depth * depth + depth) + (depth * outputCount + outputCount) : 0;
    if (document->collectLatentHistory)
    {
        for (uint32_t latentIndex = 0; latentIndex < TSNC_TEXTURE_BUNDLE_MAX_LATENTS; ++latentIndex)
        {
            const uint32_t width  = document->images[0].width / document->parameters.downscaleFactors[latentIndex];
            const uint32_t height = document->images[0].height / document->parameters.downscaleFactors[latentIndex];
            valueCount += (uint64_t)tsncGetBlockCount(width, height, 1) * 22;
        }
    }

    if (valueCount == 0)
        return 0;

    const uint64_t checkpointCount = ((uint64_t)document->parameters.iterationCount + document->checkpointCadence - 1) / document->checkpointCadence;
    return sizeof(EditorHistoryHeader) + checkpointCount * (sizeof(EditorHistoryRecord) + valueCount * sizeof(TsncCompressTelemetryValue));
}

static uint64_t calculateTextureStorageBytes(uint32_t width, uint32_t height, uint32_t mipCount, EditorStorageFormat format)
{
    uint64_t bytes = 0;
    for (uint32_t mipIndex = 0; mipIndex < mipCount; ++mipIndex)
    {
        const uint32_t mipWidth  = tsncTextureGetMipDimension(width, mipIndex);
        const uint32_t mipHeight = tsncTextureGetMipDimension(height, mipIndex);
        if (format == EDITOR_STORAGE_FORMAT_RAW_RGBA8)
        {
            bytes += (uint64_t)mipWidth * mipHeight * 4;
        }
        else
        {
            const uint32_t blockBytes  = format == EDITOR_STORAGE_FORMAT_BC1 || format == EDITOR_STORAGE_FORMAT_BC4 ? 8 : 16;
            const uint32_t blockWidth  = TSNC_ALIGN_UP(mipWidth, TSNC_BC1_BLOCK_WIDTH) / TSNC_BC1_BLOCK_WIDTH;
            const uint32_t blockHeight = TSNC_ALIGN_UP(mipHeight, TSNC_BC1_BLOCK_HEIGHT) / TSNC_BC1_BLOCK_HEIGHT;
            bytes += (uint64_t)blockWidth * blockHeight * blockBytes;
        }
    }
    return bytes;
}

bool editorDocumentCalculateFootprints(const EditorDocument* document, const EditorStorageFormat inputFormats[EDITOR_MAX_IMAGES], EditorFootprintComparison* outComparison)
{
    if (!document || !inputFormats || !outComparison || document->imageCount < EDITOR_MIN_IMAGES)
        return false;
    memset(outComparison, 0, sizeof(EditorFootprintComparison));

    outComparison->inputCount = document->imageCount;
    for (uint32_t inputIndex = 0; inputIndex < document->imageCount; ++inputIndex)
    {
        if (inputFormats[inputIndex] < EDITOR_STORAGE_FORMAT_RAW_RGBA8 || inputFormats[inputIndex] >= EDITOR_STORAGE_FORMAT_COUNT)
            return false;
        outComparison->inputBytes[inputIndex] = calculateTextureStorageBytes(document->images[inputIndex].width, document->images[inputIndex].height, 1, inputFormats[inputIndex]);
        outComparison->inputTotalBytes += outComparison->inputBytes[inputIndex];
    }

    const uint32_t outputCount                                        = document->imageCount * EDITOR_CHANNEL_COUNT;
    const uint32_t depth                                              = document->parameters.depth;
    const uint32_t layerElementCounts[TSNC_TEXTURE_BUNDLE_MAX_LAYERS] = {
        12 * depth + depth,
        depth * depth + depth,
        depth * outputCount + outputCount,
    };
    for (uint32_t layerIndex = 0; layerIndex < TSNC_TEXTURE_BUNDLE_MAX_LAYERS; ++layerIndex)
        outComparison->networkBytes += TSNC_ALIGN_UP((uint64_t)layerElementCounts[layerIndex] * sizeof(TsncFloat16), sizeof(uint64_t));

    outComparison->latentCount = TSNC_TEXTURE_BUNDLE_MAX_LATENTS;
    for (uint32_t latentIndex = 0; latentIndex < outComparison->latentCount; ++latentIndex)
    {
        const uint32_t factor = document->parameters.downscaleFactors[latentIndex];
        if (factor == 0)
            return false;
        outComparison->latentWidths[latentIndex]  = document->images[0].width / factor;
        outComparison->latentHeights[latentIndex] = document->images[0].height / factor;
        if (outComparison->latentWidths[latentIndex] == 0 || outComparison->latentHeights[latentIndex] == 0)
            return false;
        outComparison->latentBytes[latentIndex] = calculateTextureStorageBytes(outComparison->latentWidths[latentIndex], outComparison->latentHeights[latentIndex], 1, EDITOR_STORAGE_FORMAT_BC1);
        outComparison->tsncTotalBytes += outComparison->latentBytes[latentIndex];
    }
    outComparison->tsncTotalBytes += outComparison->networkBytes;
    return true;
}

void editorDocumentLock(EditorDocument* document)
{
    EnterCriticalSection(&document->lock);
}

void editorDocumentUnlock(EditorDocument* document)
{
    LeaveCriticalSection(&document->lock);
}
