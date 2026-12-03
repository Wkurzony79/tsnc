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

#include <d3d12.h>
#include <host/tsnc_shared/tsnc_error.h>
#include <math.h>
#include <stdio.h>

#include <gtest/gtest.h>

class EditorDocumentTest : public ::testing::Test
{
public:
    static void SetUpTestSuite() { ASSERT_EQ(D3D12CreateDevice(NULL, D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&device)), S_OK); }

    static void TearDownTestSuite()
    {
        if (device)
            device->Release();
        device = NULL;
    }

protected:
    static ID3D12Device* device;
};

ID3D12Device* EditorDocumentTest::device = NULL;

static void addMaterialImages(EditorDocument* document)
{
    ASSERT_EQ(editorDocumentAddImagePath(document, TEST_DATA_DIR "default_mat_0_ref_diff_256x256.bmp"), TSNC_OK);
    ASSERT_EQ(editorDocumentAddImagePath(document, TEST_DATA_DIR "default_mat_0_ref_arm_256x256.bmp"), TSNC_OK);
    ASSERT_EQ(editorDocumentAddImagePath(document, TEST_DATA_DIR "default_mat_0_ref_norm_256x256.bmp"), TSNC_OK);
}

typedef struct AddImageThreadContext
{
    EditorDocument* document;
    HANDLE          startEvent;
    const char*     path;
    TsncReturnCode  result;
} AddImageThreadContext;

static DWORD WINAPI addImageThread(void* parameter)
{
    AddImageThreadContext* context = (AddImageThreadContext*)parameter;
    WaitForSingleObject(context->startEvent, INFINITE);
    context->result = editorDocumentAddImagePath(context->document, context->path);
    return 0;
}

static bool waitForCompressionProgress(EditorDocument* document, uint32_t expectedIterationCount, uint32_t expectedCheckpointCount, DWORD timeoutMilliseconds)
{
    const ULONGLONG deadline = GetTickCount64() + timeoutMilliseconds;
    for (;;)
    {
        editorDocumentLock(document);
        const bool reached = document->sessionStatus.completedIterationCount == expectedIterationCount && document->telemetryCheckpointCount == expectedCheckpointCount;
        editorDocumentUnlock(document);
        if (reached)
            return true;

        const ULONGLONG now = GetTickCount64();
        if (now >= deadline)
            return false;

        const ULONGLONG remaining = deadline - now;
        const DWORD     waitTime  = (DWORD)TSNC_MIN(remaining, 50ull);
        if (WaitForSingleObject(document->workerThread, waitTime) != WAIT_TIMEOUT)
            return false;
    }
}

static void stopCompression(EditorDocument* document)
{
    editorDocumentCancelCompression(document);
    ASSERT_EQ(WaitForSingleObject(document->workerThread, INFINITE), WAIT_OBJECT_0);
    editorDocumentUpdate(document);
    editorDocumentShutdown(document);
}

TEST(EditorTelemetryTest, DetectsStableValueWindows)
{
    TsncCompressTelemetryValue values[6] = {};
    values[0].value                      = 0.5f;
    values[1].value                      = 1.0f;
    values[2].value                      = 1.0001f;
    values[3].value                      = 1.0002f;
    values[4].value                      = 1.0003f;
    values[5].value                      = 1.0004f;

    EXPECT_FALSE(editorTelemetryValueIsStable(values, 6, 2, 4));
    EXPECT_TRUE(editorTelemetryValueIsStable(values, 6, 5, 4));
    values[4].value = 1.1f;
    EXPECT_FALSE(editorTelemetryValueIsStable(values, 6, 5, 4));
}

TEST_F(EditorDocumentTest, LoadsCompatibleImagesAndEstimatesHistory)
{
    EditorDocument document;
    editorDocumentInitialize(&document, device);
    addMaterialImages(&document);

    EXPECT_EQ(document.mode, EDITOR_DOCUMENT_IMAGES);
    EXPECT_EQ(document.imageCount, 3);
    EXPECT_EQ(document.images[0].width, 256);
    EXPECT_EQ(document.images[0].height, 256);
    EXPECT_EQ(document.images[0].sourceChannels, 4);
    EXPECT_EQ(document.images[0].mipLevels, 1);
    EXPECT_FALSE(document.bundleValid);
    EXPECT_FALSE(document.trainingHistoryAvailable);
    EXPECT_TRUE(document.emitCheckpoints);
    EXPECT_TRUE(document.collectMlpHistory);
    EXPECT_TRUE(document.collectLatentHistory);
    EXPECT_GT(editorDocumentEstimateTelemetryBytes(&document), 0);

    const EditorStorageFormat inputFormats[EDITOR_MAX_IMAGES] = {
        EDITOR_STORAGE_FORMAT_BC7,
        EDITOR_STORAGE_FORMAT_BC5,
        EDITOR_STORAGE_FORMAT_BC1,
        EDITOR_STORAGE_FORMAT_BC7,
    };
    EditorFootprintComparison footprint = {};
    ASSERT_TRUE(editorDocumentCalculateFootprints(&document, inputFormats, &footprint));
    EXPECT_EQ(footprint.inputCount, 3);
    EXPECT_EQ(footprint.inputBytes[0], 65536);
    EXPECT_EQ(footprint.inputBytes[1], 65536);
    EXPECT_EQ(footprint.inputBytes[2], 32768);
    EXPECT_EQ(footprint.inputTotalBytes, 163840);
    EXPECT_EQ(footprint.latentCount, 4);
    EXPECT_EQ(footprint.latentWidths[0], 256);
    EXPECT_EQ(footprint.latentWidths[3], 32);
    EXPECT_EQ(footprint.tsncTotalBytes, 44792);

    for (int32_t format = EDITOR_STORAGE_FORMAT_RAW_RGBA8; format < EDITOR_STORAGE_FORMAT_COUNT; ++format)
    {
        EditorStorageFormat uniformFormats[EDITOR_MAX_IMAGES] = {
            (EditorStorageFormat)format,
            (EditorStorageFormat)format,
            (EditorStorageFormat)format,
            (EditorStorageFormat)format,
        };
        ASSERT_TRUE(editorDocumentCalculateFootprints(&document, uniformFormats, &footprint));
        const uint64_t expectedBytesPerTexture = format == EDITOR_STORAGE_FORMAT_RAW_RGBA8 ? 262144 : (format == EDITOR_STORAGE_FORMAT_BC1 || format == EDITOR_STORAGE_FORMAT_BC4) ? 32768 : 65536;
        EXPECT_EQ(footprint.inputBytes[0], expectedBytesPerTexture) << "Format " << format;
        EXPECT_EQ(footprint.inputTotalBytes, expectedBytesPerTexture * document.imageCount) << "Format " << format;
    }

    char firstImageName[EDITOR_NAME_CAPACITY];
    strcpy_s(firstImageName, document.images[0].name);
    ASSERT_EQ(editorDocumentMoveImage(&document, 0, 2), TSNC_OK);
    EXPECT_STREQ(document.images[2].name, firstImageName);
    EXPECT_TRUE(editorDocumentConsumePreviewReset(&document));
    for (uint32_t imageIndex = 0; imageIndex < document.imageCount; ++imageIndex)
    {
        EditorPreview reorderedPreview = {};
        ASSERT_TRUE(editorDocumentConsumePreview(&document, imageIndex, &reorderedPreview));
        EXPECT_EQ(reorderedPreview.width, document.images[imageIndex].width);
        EXPECT_EQ(memcmp(reorderedPreview.pixels, document.images[imageIndex].rgbaPixels, 4), 0);
        free(reorderedPreview.pixels);
    }

    EXPECT_EQ(editorDocumentAddImagePath(&document, TEST_DATA_DIR "default_mat_0_ref_diff.bmp"), TSNC_ERROR_INVALID_ARGUMENT);
    EXPECT_EQ(document.imageCount, 3);
    editorDocumentShutdown(&document);
}

TEST_F(EditorDocumentTest, SerializesConcurrentImageAdditions)
{
    HANDLE startEvent = CreateEventW(NULL, TRUE, FALSE, NULL);
    ASSERT_NE(startEvent, nullptr);

    EditorDocument document;
    editorDocumentInitialize(&document, device);
    addMaterialImages(&document);

    AddImageThreadContext contexts[2] = {
        {&document, startEvent, TEST_DATA_DIR "default_mat_0_ref_diff_256x256.bmp", TSNC_OK},
        {&document, startEvent, TEST_DATA_DIR "default_mat_0_ref_diff_256x256.bmp", TSNC_OK},
    };
    HANDLE threads[2] = {
        CreateThread(NULL, 0, addImageThread, &contexts[0], 0, NULL),
        CreateThread(NULL, 0, addImageThread, &contexts[1], 0, NULL),
    };
    ASSERT_NE(threads[0], nullptr);
    ASSERT_NE(threads[1], nullptr);

    ASSERT_TRUE(SetEvent(startEvent));
    ASSERT_EQ(WaitForMultipleObjects(TSNC_ARRAY_ELEMENT_COUNT(threads), threads, TRUE, INFINITE), WAIT_OBJECT_0);

    uint32_t successCount     = 0;
    uint32_t outOfBoundsCount = 0;
    for (uint32_t index = 0; index < TSNC_ARRAY_ELEMENT_COUNT(contexts); ++index)
    {
        successCount += contexts[index].result == TSNC_OK ? 1 : 0;
        outOfBoundsCount += contexts[index].result == TSNC_ERROR_OUT_OF_BOUNDS ? 1 : 0;
        CloseHandle(threads[index]);
    }
    CloseHandle(startEvent);

    EXPECT_EQ(successCount, 1);
    EXPECT_EQ(outOfBoundsCount, 1);
    EXPECT_EQ(document.imageCount, EDITOR_MAX_IMAGES);
    editorDocumentShutdown(&document);
}

TEST_F(EditorDocumentTest, EstimatesLargeMlpHistoryWithoutNarrowOverflow)
{
    EditorDocument document;
    editorDocumentInitialize(&document, device);
    document.imageCount                = EDITOR_MIN_IMAGES;
    document.parameters.iterationCount = 1;
    document.checkpointCadence         = 1;
    document.collectMlpHistory         = true;
    document.collectLatentHistory      = false;

    document.parameters.depth   = 0;
    const uint64_t baseEstimate = editorDocumentEstimateTelemetryBytes(&document);

    const uint32_t depth         = 65536;
    document.parameters.depth    = depth;
    const uint64_t largeEstimate = editorDocumentEstimateTelemetryBytes(&document);

    const uint64_t outputCount        = (uint64_t)document.imageCount * EDITOR_CHANNEL_COUNT;
    const uint64_t expectedValueCount = 13ull * depth + (uint64_t)depth * depth + depth + (uint64_t)depth * outputCount + outputCount;
    EXPECT_EQ(largeEstimate - baseEstimate, (expectedValueCount - outputCount) * sizeof(TsncCompressTelemetryValue));
    editorDocumentShutdown(&document);
}

TEST_F(EditorDocumentTest, BrowsesExistingBundleWithoutHistory)
{
    EditorDocument document;
    editorDocumentInitialize(&document, device);
    ASSERT_EQ(editorDocumentOpenBundlePath(&document, TEST_DATA_DIR "test2.tsnc"), TSNC_OK);

    EXPECT_EQ(document.mode, EDITOR_DOCUMENT_BUNDLE);
    EXPECT_TRUE(document.bundleValid);
    EXPECT_FALSE(document.trainingHistoryAvailable);
    EXPECT_GT(document.previewCount, 0);

    EditorPreview preview = {};
    EXPECT_TRUE(editorDocumentConsumePreview(&document, 0, &preview));
    EXPECT_NE(preview.pixels, nullptr);
    EXPECT_GT(preview.width, 0);
    EXPECT_GT(preview.height, 0);
    free(preview.pixels);

    const uint32_t mipCount = editorDocumentGetPreviewMipCount(&document, 0);
    ASSERT_GT(mipCount, 1);
    EditorPreview smallestMip = {};
    ASSERT_EQ(editorDocumentDecodePreviewMip(&document, 0, mipCount - 1, &smallestMip), TSNC_OK);
    EXPECT_GT(smallestMip.width, 0);
    EXPECT_GT(smallestMip.height, 0);
    EXPECT_LT(smallestMip.width, preview.width);
    free(smallestMip.pixels);

    ASSERT_EQ(editorDocumentBeginDecodePreviewMip(&document, 0, mipCount - 1), TSNC_OK);
    EXPECT_EQ(document.compressionState, EDITOR_COMPRESSION_DECODING_PREVIEW);
    ASSERT_EQ(WaitForSingleObject(document.workerThread, INFINITE), WAIT_OBJECT_0);
    editorDocumentUpdate(&document);
    EditorPreview asynchronousMip = {};
    ASSERT_TRUE(editorDocumentConsumePreview(&document, 0, &asynchronousMip));
    EXPECT_EQ(asynchronousMip.mipIndex, mipCount - 1);
    free(asynchronousMip.pixels);
    editorDocumentShutdown(&document);
}

TEST_F(EditorDocumentTest, CompressesCheckpointsAndRoundTripsBundle)
{
    EditorDocument document;
    editorDocumentInitialize(&document, device);
    addMaterialImages(&document);
    document.parameters.depth          = 16;
    document.parameters.window         = 16;
    document.parameters.iterationCount = 2;
    document.chunkIterationCount       = 1;
    document.emitCheckpoints           = false;
    document.checkpointCadence         = 1;

    EXPECT_FALSE(editorDocumentConsumePreviewReset(&document));
    editorDocumentLock(&document);
    ASSERT_EQ(editorDocumentStartCompression(&document), TSNC_OK);
    EXPECT_TRUE(editorDocumentConsumePreviewReset(&document));
    EXPECT_FALSE(editorDocumentConsumePreviewReset(&document));
    EXPECT_FALSE(document.bundleValid);
    EXPECT_EQ(document.previewCount, 0);
    editorDocumentUnlock(&document);
    ASSERT_TRUE(document.workerThread != NULL);
    ASSERT_EQ(WaitForSingleObject(document.workerThread, INFINITE), WAIT_OBJECT_0);
    editorDocumentUpdate(&document);

    EXPECT_EQ(document.compressionState, EDITOR_COMPRESSION_COMPLETE);
    EXPECT_EQ(document.lastResult, TSNC_OK);
    EXPECT_TRUE(document.bundleValid);
    EXPECT_TRUE(document.trainingHistoryAvailable);
    EXPECT_EQ(document.telemetryCheckpointCount, 2);
    EXPECT_EQ(document.sessionStatus.completedIterationCount, 2);

    EditorTelemetrySeries series = {};
    ASSERT_TRUE(editorDocumentReadTelemetrySeries(&document, document.telemetryLayout.mlpLayers[0].weights.firstValueIndex, &series));
    ASSERT_EQ(series.count, 2);
    EXPECT_EQ(series.iterations[0], 1);
    EXPECT_EQ(series.iterations[1], 2);
    EXPECT_TRUE(isfinite(series.values[0].value));
    EXPECT_TRUE(isfinite(series.values[0].gradient));
    editorTelemetrySeriesDestroy(&series);

    uint8_t stableValues[4] = {};
    EXPECT_TRUE(editorDocumentReadStabilityRange(&document, document.telemetryLayout.mlpLayers[0].weights.firstValueIndex, 4, 2, stableValues));
    for (uint32_t valueIndex = 0; valueIndex < 4; ++valueIndex)
        EXPECT_LE(stableValues[valueIndex], 1);

    ASSERT_EQ(editorDocumentClearTelemetryHistory(&document), TSNC_OK);
    EXPECT_EQ(document.telemetryFile, nullptr);
    EXPECT_EQ(document.telemetryCheckpointCount, 0);
    EXPECT_FALSE(document.trainingHistoryAvailable);

    const char* outputPath = "tsnc_editor_test_output.tsnc";
    ASSERT_EQ(editorDocumentSaveBundlePath(&document, outputPath), TSNC_OK);

    EditorDocument loadedDocument;
    editorDocumentInitialize(&loadedDocument, device);
    ASSERT_EQ(editorDocumentBeginOpenBundlePath(&loadedDocument, outputPath), TSNC_OK);
    EXPECT_EQ(loadedDocument.compressionState, EDITOR_COMPRESSION_LOADING);
    ASSERT_NE(loadedDocument.workerThread, nullptr);
    ASSERT_EQ(WaitForSingleObject(loadedDocument.workerThread, INFINITE), WAIT_OBJECT_0);
    editorDocumentUpdate(&loadedDocument);
    EXPECT_EQ(loadedDocument.workerThread, nullptr);
    EXPECT_EQ(loadedDocument.lastResult, TSNC_OK);
    EXPECT_TRUE(loadedDocument.bundleValid);
    EXPECT_FALSE(loadedDocument.trainingHistoryAvailable);
    EXPECT_GT(loadedDocument.previewCount, 0);
    editorDocumentShutdown(&loadedDocument);
    remove(outputPath);

    editorDocumentShutdown(&document);
}

TEST_F(EditorDocumentTest, StepsPausedCompressionAndClearsHistory)
{
    EditorDocument document;
    editorDocumentInitialize(&document, device);
    addMaterialImages(&document);
    document.parameters.depth          = 16;
    document.parameters.window         = 16;
    document.parameters.iterationCount = 100;
    document.chunkIterationCount       = 5;
    document.checkpointCadence         = 25;

    ASSERT_EQ(editorDocumentStartCompression(&document), TSNC_OK);
    editorDocumentSetPaused(&document, true);
    ASSERT_EQ(WaitForSingleObject(document.workerThread, 100), WAIT_TIMEOUT);

    uint32_t completedBeforeStep = 0;
    editorDocumentLock(&document);
    completedBeforeStep = document.sessionStatus.completedIterationCount;
    editorDocumentUnlock(&document);

    editorDocumentRequestSingleStep(&document);
    if (!waitForCompressionProgress(&document, completedBeforeStep + 1, 1, 60000))
    {
        editorDocumentLock(&document);
        const uint32_t       completedIterationCount  = document.sessionStatus.completedIterationCount;
        const uint32_t       telemetryCheckpointCount = document.telemetryCheckpointCount;
        const TsncReturnCode lastResult               = document.lastResult;
        editorDocumentUnlock(&document);
        ADD_FAILURE() << "Timed out waiting for first paused step; completed iterations: " << completedIterationCount << ", checkpoints: " << telemetryCheckpointCount << ", result: " << lastResult;
        stopCompression(&document);
        return;
    }

    ASSERT_EQ(editorDocumentClearTelemetryHistory(&document), TSNC_OK);
    EXPECT_NE(document.telemetryFile, nullptr);
    EXPECT_EQ(document.telemetryCheckpointCount, 0);
    EXPECT_FALSE(document.trainingHistoryAvailable);

    editorDocumentRequestSingleStep(&document);
    if (!waitForCompressionProgress(&document, completedBeforeStep + 2, 1, 60000))
    {
        editorDocumentLock(&document);
        const uint32_t       completedIterationCount  = document.sessionStatus.completedIterationCount;
        const uint32_t       telemetryCheckpointCount = document.telemetryCheckpointCount;
        const TsncReturnCode lastResult               = document.lastResult;
        editorDocumentUnlock(&document);
        ADD_FAILURE() << "Timed out waiting for second paused step; completed iterations: " << completedIterationCount << ", checkpoints: " << telemetryCheckpointCount << ", result: " << lastResult;
        stopCompression(&document);
        return;
    }
    EXPECT_TRUE(document.trainingHistoryAvailable);

    stopCompression(&document);
}

TEST_F(EditorDocumentTest, SelectivelyCollectsTrainingHistory)
{
    for (uint32_t mode = 0; mode < 3; ++mode)
    {
        EditorDocument document;
        editorDocumentInitialize(&document, device);
        addMaterialImages(&document);
        document.parameters.depth          = 16;
        document.parameters.window         = 16;
        document.parameters.iterationCount = 1;
        document.chunkIterationCount       = 1;
        document.checkpointCadence         = 1;
        document.collectMlpHistory         = mode == 0;
        document.collectLatentHistory      = mode == 1;

        const uint64_t estimatedBytes = editorDocumentEstimateTelemetryBytes(&document);
        EXPECT_EQ(estimatedBytes > 0, mode < 2);

        ASSERT_EQ(editorDocumentStartCompression(&document), TSNC_OK);
        ASSERT_EQ(WaitForSingleObject(document.workerThread, INFINITE), WAIT_OBJECT_0);
        editorDocumentUpdate(&document);
        ASSERT_EQ(document.lastResult, TSNC_OK);

        const bool historyExpected = mode < 2;
        EXPECT_EQ(document.trainingHistoryAvailable, historyExpected);
        EXPECT_EQ(document.mlpHistoryAvailable, mode == 0);
        EXPECT_EQ(document.latentHistoryAvailable, mode == 1);
        EXPECT_EQ(document.telemetryFile != nullptr, historyExpected);
        EXPECT_EQ(document.telemetryCheckpointCount, historyExpected ? 1u : 0u);
        if (historyExpected)
        {
            ASSERT_EQ(fseek(document.telemetryFile, 0, SEEK_END), 0);
            const long archiveBytes = ftell(document.telemetryFile);
            ASSERT_GE(archiveBytes, 0);
            EXPECT_EQ((uint64_t)archiveBytes, estimatedBytes);
        }

        EditorTelemetrySeries mlpSeries     = {};
        const uint32_t        mlpValueIndex = document.telemetryLayout.mlpLayers[0].weights.firstValueIndex;
        EXPECT_EQ(editorDocumentReadTelemetrySeries(&document, mlpValueIndex, &mlpSeries), mode == 0);
        editorTelemetrySeriesDestroy(&mlpSeries);

        EditorTelemetrySeries latentSeries     = {};
        const uint32_t        latentValueIndex = document.telemetryLayout.latents[0].values.firstValueIndex;
        EXPECT_EQ(editorDocumentReadTelemetrySeries(&document, latentValueIndex, &latentSeries), mode == 1);
        editorTelemetrySeriesDestroy(&latentSeries);
        editorDocumentShutdown(&document);
    }
}
