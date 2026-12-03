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

#pragma once

#include <Windows.h>
#include <host/tsnc_compress/tsnc_compress_session.h>
#include <host/tsnc_decompress/tsnc_decompress.h>
#include <stdio.h>

#define EDITOR_PATH_CAPACITY    (4096)
#define EDITOR_NAME_CAPACITY    (256)
#define EDITOR_MESSAGE_CAPACITY (512)
#define EDITOR_MIN_IMAGES       (3)
#define EDITOR_MAX_IMAGES       (4)
#define EDITOR_CHANNEL_COUNT    (3)

typedef enum EditorDocumentMode
{
    EDITOR_DOCUMENT_EMPTY = 0,
    EDITOR_DOCUMENT_IMAGES,
    EDITOR_DOCUMENT_BUNDLE
} EditorDocumentMode;

typedef enum EditorCompressionState
{
    EDITOR_COMPRESSION_IDLE = 0,
    EDITOR_COMPRESSION_LOADING,
    EDITOR_COMPRESSION_DECODING_PREVIEW,
    EDITOR_COMPRESSION_RUNNING,
    EDITOR_COMPRESSION_PAUSED,
    EDITOR_COMPRESSION_COMPLETE,
    EDITOR_COMPRESSION_CANCELLED,
    EDITOR_COMPRESSION_FAILED
} EditorCompressionState;

typedef struct EditorImage
{
    char     path[EDITOR_PATH_CAPACITY];
    char     name[EDITOR_NAME_CAPACITY];
    uint8_t* rgbPixels;
    uint8_t* rgbaPixels;
    uint32_t width;
    uint32_t height;
    uint32_t sourceChannels;
    uint32_t mipLevels;
} EditorImage;

typedef struct EditorPreview
{
    uint8_t* pixels;
    uint32_t width;
    uint32_t height;
    uint32_t mipIndex;
    uint64_t generation;
} EditorPreview;

typedef struct EditorTelemetrySeries
{
    uint32_t                    count;
    uint32_t                    capacity;
    uint32_t*                   iterations;
    TsncCompressTelemetryValue* values;
} EditorTelemetrySeries;

typedef struct EditorTelemetrySet
{
    uint32_t                    seriesCount;
    uint32_t                    pointCount;
    uint32_t*                   iterations;
    TsncCompressTelemetryValue* values;
} EditorTelemetrySet;

typedef enum EditorStorageFormat
{
    EDITOR_STORAGE_FORMAT_RAW_RGBA8 = 0,
    EDITOR_STORAGE_FORMAT_BC1,
    EDITOR_STORAGE_FORMAT_BC2,
    EDITOR_STORAGE_FORMAT_BC3,
    EDITOR_STORAGE_FORMAT_BC4,
    EDITOR_STORAGE_FORMAT_BC5,
    EDITOR_STORAGE_FORMAT_BC6H,
    EDITOR_STORAGE_FORMAT_BC7,
    EDITOR_STORAGE_FORMAT_COUNT
} EditorStorageFormat;

typedef struct EditorFootprintComparison
{
    uint32_t inputCount;
    uint64_t inputBytes[EDITOR_MAX_IMAGES];
    uint64_t inputTotalBytes;

    uint32_t latentCount;
    uint32_t latentWidths[TSNC_TEXTURE_BUNDLE_MAX_LATENTS];
    uint32_t latentHeights[TSNC_TEXTURE_BUNDLE_MAX_LATENTS];
    uint64_t latentBytes[TSNC_TEXTURE_BUNDLE_MAX_LATENTS];
    uint64_t networkBytes;
    uint64_t tsncTotalBytes;
} EditorFootprintComparison;

typedef struct EditorDocument
{
    ID3D12Device*          device;
    CRITICAL_SECTION       lock;
    HANDLE                 workerThread;
    HANDLE                 runEvent;
    volatile LONG          cancelRequested;
    volatile LONG          checkpointRequested;
    volatile LONG          singleStepRequested;
    char                   workerPath[EDITOR_PATH_CAPACITY];
    uint32_t               workerPreviewImageIndex;
    uint32_t               workerPreviewMipIndex;
    EditorCompressionState workerReturnState;

    EditorDocumentMode     mode;
    EditorCompressionState compressionState;
    TsncReturnCode         lastResult;
    char                   statusMessage[EDITOR_MESSAGE_CAPACITY];

    EditorImage images[EDITOR_MAX_IMAGES];
    uint32_t    imageCount;

    TsncCompressParameters    parameters;
    uint32_t                  chunkIterationCount;
    uint32_t                  checkpointCadence;
    bool                      emitCheckpoints;
    bool                      collectMlpHistory;
    bool                      collectLatentHistory;
    TsncCompressSessionStatus sessionStatus;

    void*             bundleData;
    size_t            bundleDataSize;
    TsncTextureBundle bundle;
    bool              bundleValid;
    bool              trainingHistoryAvailable;
    bool              mlpHistoryAvailable;
    bool              latentHistoryAvailable;

    EditorPreview pendingPreviews[EDITOR_MAX_IMAGES];
    uint32_t      previewCount;
    uint64_t      previewGeneration;
    bool          previewResetPending;

    TsncCompressTelemetryLayout telemetryLayout;
    FILE*                       telemetryFile;
    uint32_t                    telemetryCheckpointCount;
    uint64_t                    estimatedTelemetryBytes;
} EditorDocument;

void           editorDocumentInitialize(EditorDocument* document, ID3D12Device* device);
void           editorDocumentShutdown(EditorDocument* document);
TsncReturnCode editorDocumentAddImagePath(EditorDocument* document, const char* path);
TsncReturnCode editorDocumentMoveImage(EditorDocument* document, uint32_t fromIndex, uint32_t toIndex);
TsncReturnCode editorDocumentOpenBundlePath(EditorDocument* document, const char* path);
TsncReturnCode editorDocumentBeginOpenBundlePath(EditorDocument* document, const char* path);
TsncReturnCode editorDocumentSaveBundlePath(EditorDocument* document, const char* path);
TsncReturnCode editorDocumentStartCompression(EditorDocument* document);
void           editorDocumentSetPaused(EditorDocument* document, bool paused);
void           editorDocumentRequestSingleStep(EditorDocument* document);
void           editorDocumentRequestCheckpoint(EditorDocument* document);
TsncReturnCode editorDocumentClearTelemetryHistory(EditorDocument* document);
void           editorDocumentCancelCompression(EditorDocument* document);
void           editorDocumentUpdate(EditorDocument* document);
bool           editorDocumentConsumePreview(EditorDocument* document, uint32_t imageIndex, EditorPreview* outPreview);
bool           editorDocumentConsumePreviewReset(EditorDocument* document);
uint32_t       editorDocumentGetPreviewMipCount(EditorDocument* document, uint32_t imageIndex);
TsncReturnCode editorDocumentDecodePreviewMip(EditorDocument* document, uint32_t imageIndex, uint32_t mipIndex, EditorPreview* outPreview);
TsncReturnCode editorDocumentBeginDecodePreviewMip(EditorDocument* document, uint32_t imageIndex, uint32_t mipIndex);
bool           editorDocumentReadTelemetrySeries(EditorDocument* document, uint32_t valueIndex, EditorTelemetrySeries* outSeries);
bool           editorDocumentReadTelemetrySet(EditorDocument* document, const uint32_t* valueIndices, uint32_t valueIndexCount, EditorTelemetrySet* outSet);
bool           editorDocumentReadStabilityRange(EditorDocument* document, uint32_t firstValueIndex, uint32_t valueCount, uint32_t duration, uint8_t* outStableValues);
bool           editorTelemetryValueIsStable(const TsncCompressTelemetryValue* values, uint32_t pointCount, uint32_t pointIndex, uint32_t duration);
void           editorTelemetrySeriesDestroy(EditorTelemetrySeries* series);
void           editorTelemetrySetDestroy(EditorTelemetrySet* set);
uint64_t       editorDocumentEstimateTelemetryBytes(const EditorDocument* document);
bool           editorDocumentCalculateFootprints(const EditorDocument* document, const EditorStorageFormat inputFormats[EDITOR_MAX_IMAGES], EditorFootprintComparison* outComparison);
void           editorDocumentLock(EditorDocument* document);
void           editorDocumentUnlock(EditorDocument* document);
