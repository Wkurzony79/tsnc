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

// clang-format off
#include "tsnc_test_decompress.h"

#include <host/tsnc.h>
#include <host/tsnc_shared/tsnc_error.h>
#include <host/tsnc_decompress/tsnc_decompress.h>
// clang-format on

TsncTextureBundle        TestTsncDecompress::m_textureBundle{};
TsncDecompressionContext TestTsncDecompress::m_decompressionContext{};

void TestTsncDecompress::SetUp() {}

void TestTsncDecompress::SetUpTestSuite()
{
    std::unique_ptr<FILE, decltype(&fclose)> file(fopen(TEST_DATA_DIR "test2.tsnc", "rb"), &fclose);

    ASSERT_NE(file.get(), nullptr);
    ASSERT_EQ(fseek(file.get(), 0, SEEK_END), 0);
    ASSERT_GE((m_fileBufferSize = ftell(file.get())), 0);
    ASSERT_EQ(fseek(file.get(), 0, SEEK_SET), 0);
    ASSERT_NE((m_fileBuffer = malloc(m_fileBufferSize)), nullptr);
    ASSERT_NE(fread_s(m_fileBuffer, m_fileBufferSize, m_fileBufferSize, 1, file.get()), 0);
    ASSERT_EQ(tsncTextureBundleCreateFromBuffer(m_fileBuffer, m_fileBufferSize, &m_textureBundle), TSNC_OK);
    ASSERT_EQ(tsncDecompressCreateContext(&m_textureBundle, &m_decompressionContext), TSNC_OK);
}

void TestTsncDecompress::TearDownTestSuite()
{
    if (m_fileBuffer)
        free(m_fileBuffer);
}

TEST_F(TestTsncDecompress, CreateContext)
{
    TsncDecompressionContext context{};
    TsncReturnCode           returnCode = tsncDecompressCreateContext(&m_textureBundle, &context);
    EXPECT_EQ(returnCode, TSNC_OK);
}

TEST_F(TestTsncDecompress, DecompressPixelUncompressed)
{
    TsncReturnCode returnCode = TSNC_OK;
    TsncColorRgba8 samplesIn[TSNC_TEXTURE_BUNDLE_MAX_LATENTS];
    TsncColorRgba8 samplesOut[TSNC_TEXTURE_BUNDLE_MAX_LATENTS];

    for (uint32_t currentLatentIndex = 0; currentLatentIndex < TSNC_TEXTURE_BUNDLE_MAX_LATENTS; ++currentLatentIndex)
    {
        TsncLatentSurface* latentSurface = nullptr;
        returnCode                       = tsncTextureBundleGetLatentSurfaceAtIndex(&m_textureBundle, currentLatentIndex, &latentSurface);
        EXPECT_EQ(returnCode, TSNC_OK);
        EXPECT_NE(latentSurface, nullptr);

        void* mipData = nullptr;
        returnCode    = tsncLatentSurfaceGetDataForMipLevel(latentSurface, 0, &mipData);
        EXPECT_EQ(returnCode, TSNC_OK);
        EXPECT_NE(mipData, nullptr);

        samplesIn[currentLatentIndex].r = ((uint8_t*)mipData)[0];
        samplesIn[currentLatentIndex].g = ((uint8_t*)mipData)[1];
        samplesIn[currentLatentIndex].b = ((uint8_t*)mipData)[2];
        samplesIn[currentLatentIndex].a = 255;
    }

    returnCode = tsncDecompressPixelUncompressed(&m_decompressionContext, samplesIn[0], samplesIn[1], samplesIn[2], samplesIn[3], &samplesOut[0], &samplesOut[1], &samplesOut[2], &samplesOut[3]);

    EXPECT_EQ(returnCode, TSNC_OK);

    EXPECT_EQ(samplesOut[0].value, 4288122996);
    EXPECT_EQ(samplesOut[1].value, 4294934398);
    EXPECT_EQ(samplesOut[2].value, 4278207988);
    EXPECT_EQ(samplesOut[3].value, 4278190080);
}

TEST_F(TestTsncDecompress, DecompressPixelUsesCanonicalGelu)
{
    const uint32_t layerInputCounts[TSNC_TEXTURE_BUNDLE_MAX_LAYERS]  = {12, 16, 16};
    const uint32_t layerOutputCounts[TSNC_TEXTURE_BUNDLE_MAX_LAYERS] = {16, 16, 6};

    float layer0Weights[12 * 16] = {};
    float layer0Biases[16]       = {-4.0f, -2.0f, -1.0f, 1.0f, 2.0f, 4.0f};
    float layer1Weights[16 * 16] = {};
    float layer1Biases[16]       = {};
    float layer2Weights[16 * 6]  = {};
    float layer2Biases[6]        = {0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f};

    for (uint32_t channelIndex = 0; channelIndex < 16; ++channelIndex)
    {
        layer1Weights[channelIndex * 16 + channelIndex] = 1.0f;
    }

    for (uint32_t channelIndex = 0; channelIndex < 6; ++channelIndex)
    {
        layer2Weights[channelIndex * 6 + channelIndex] = 0.1f;
    }

    float* layerWeights[TSNC_TEXTURE_BUNDLE_MAX_LAYERS] = {layer0Weights, layer1Weights, layer2Weights};
    float* layerBiases[TSNC_TEXTURE_BUNDLE_MAX_LAYERS]  = {layer0Biases, layer1Biases, layer2Biases};

    TsncTextureBundle textureBundle = {};
    ASSERT_EQ(tsncTextureBundleSetActivationFunction(&textureBundle, TSNC_ACTIVATION_FUNCTION_GELU), TSNC_OK);
    ASSERT_EQ(tsncTextureBundleSetNetworkFormat(&textureBundle, TSNC_VALUE_FORMAT_FLOAT32), TSNC_OK);
    ASSERT_EQ(tsncTextureBundleSetNetworkLayerCount(&textureBundle, TSNC_TEXTURE_BUNDLE_MAX_LAYERS), TSNC_OK);

    for (uint32_t layerIndex = 0; layerIndex < TSNC_TEXTURE_BUNDLE_MAX_LAYERS; ++layerIndex)
    {
        TsncNetworkLayer* layer = nullptr;
        ASSERT_EQ(tsncTextureBundleGetNetworkLayerAtIndex(&textureBundle, layerIndex, &layer), TSNC_OK);
        ASSERT_EQ(tsncNetworkLayerSetInputCount(layer, layerInputCounts[layerIndex]), TSNC_OK);
        ASSERT_EQ(tsncNetworkLayerSetOutputCount(layer, layerOutputCounts[layerIndex]), TSNC_OK);
        ASSERT_EQ(tsncNetworkLayerSetFormat(layer, TSNC_VALUE_FORMAT_FLOAT32), TSNC_OK);
        ASSERT_EQ(tsncNetworkLayerSetWeights(layer, layerWeights[layerIndex], layerInputCounts[layerIndex] * layerOutputCounts[layerIndex]), TSNC_OK);
        ASSERT_EQ(tsncNetworkLayerSetBiases(layer, layerBiases[layerIndex], layerOutputCounts[layerIndex]), TSNC_OK);
    }

    TsncDecompressionContext decompressionContext = {};
    ASSERT_EQ(tsncDecompressCreateContext(&textureBundle, &decompressionContext), TSNC_OK);

    const TsncColorRgba8 latentSample                            = {};
    TsncColorRgba8       output[TSNC_TEXTURE_BUNDLE_MAX_LATENTS] = {};
    ASSERT_EQ(tsncDecompressPixelUncompressed(&decompressionContext, latentSample, latentSample, latentSample, latentSample, &output[0], &output[1], &output[2], &output[3]), TSNC_OK);

    EXPECT_EQ(output[0].r, 127);
    EXPECT_EQ(output[0].g, 127);
    EXPECT_EQ(output[0].b, 126);
    EXPECT_EQ(output[1].r, 148);
    EXPECT_EQ(output[1].g, 175);
    EXPECT_EQ(output[1].b, 228);
}

TEST_F(TestTsncDecompress, DecompressBlockBC1)
{
    TsncReturnCode returnCode = TSNC_OK;
    TsncBc1Block   blocks[TSNC_TEXTURE_BUNDLE_MAX_LATENTS];

    for (uint32_t currentLatentIndex = 0; currentLatentIndex < TSNC_TEXTURE_BUNDLE_MAX_LATENTS; ++currentLatentIndex)
    {
        TsncLatentSurface* currentLatentSurface = nullptr;
        returnCode                              = tsncTextureBundleGetLatentSurfaceAtIndex(&m_textureBundle, currentLatentIndex, &currentLatentSurface);
        ASSERT_EQ(returnCode, TSNC_OK);
        ASSERT_NE(currentLatentSurface, nullptr);

        void* mipDataRaw = nullptr;
        returnCode       = tsncLatentSurfaceGetDataForMipLevel(currentLatentSurface, 0, &mipDataRaw);
        ASSERT_EQ(returnCode, TSNC_OK);
        ASSERT_NE(mipDataRaw, nullptr);

        const uint64_t currentBlockData = ((const uint64_t*)mipDataRaw)[0];

        blocks[currentLatentIndex].value = currentBlockData;
    }

    TsncColorRgba8 mip0Colors[TSNC_TEXTURE_BUNDLE_MAX_LATENTS * TSNC_BC1_BLOCK_PIXELS]{0};
    returnCode = tsncDecompressBlockBC1(&m_decompressionContext, blocks[0], blocks[1], blocks[2], blocks[3], mip0Colors);
    EXPECT_EQ(returnCode, TSNC_OK);

    EXPECT_EQ(mip0Colors[0].value, 4288715642);
    EXPECT_EQ(mip0Colors[1].value, 4285486869);
    EXPECT_EQ(mip0Colors[2].value, 4286475306);
    EXPECT_EQ(mip0Colors[3].value, 4285486609);
    EXPECT_EQ(mip0Colors[4].value, 4289118922);
    EXPECT_EQ(mip0Colors[5].value, 4287333173);
    EXPECT_EQ(mip0Colors[6].value, 4286013977);
    EXPECT_EQ(mip0Colors[7].value, 4290365643);
    EXPECT_EQ(mip0Colors[8].value, 4288386902);
    EXPECT_EQ(mip0Colors[9].value, 4287992132);
}

TEST_F(TestTsncDecompress, DecompressMipLevel)
{
    TsncReturnCode     returnCode    = TSNC_OK;
    TsncLatentSurface* latentSurface = nullptr;
    returnCode                       = tsncTextureBundleGetLatentSurfaceAtIndex(&m_textureBundle, 0, &latentSurface);
    EXPECT_EQ(returnCode, TSNC_OK);

    uint32_t width    = 0;
    uint32_t height   = 0;
    uint32_t mipCount = 0;
    returnCode        = tsncLatentSurfaceGetMipCount(latentSurface, &mipCount);
    EXPECT_EQ(returnCode, TSNC_OK);

    uint32_t outputImageCount = 0;
    ASSERT_EQ(tsncTextureBundleGetOutputTextureCount(&m_textureBundle, &outputImageCount), TSNC_OK);

    for (uint32_t currentImageIndex = 0; currentImageIndex < outputImageCount; ++currentImageIndex)
    {
        for (uint32_t currentMipLevel = 0; currentMipLevel < mipCount; currentMipLevel++)
        {
            returnCode = tsncGetMipDimensionsForMipLevel(latentSurface, currentMipLevel, &width, &height);
            EXPECT_EQ(returnCode, TSNC_OK);

            const size_t bufferSize = (size_t)width * (size_t)height * sizeof(TsncColorRgba8);

            std::unique_ptr<void, decltype(&free)> outBuffer(malloc(bufferSize), &free);
            ASSERT_NE(outBuffer, nullptr);
            memset(outBuffer.get(), 0, bufferSize);

            returnCode = tsncDecompressMipLevel(&m_decompressionContext, currentImageIndex, currentMipLevel, outBuffer.get(), bufferSize);
            EXPECT_EQ(returnCode, TSNC_OK);
        }
    }

    TsncColorRgba8 invalidOutput = {};
    EXPECT_EQ(tsncDecompressMipLevel(&m_decompressionContext, outputImageCount, 0, &invalidOutput, sizeof(invalidOutput)), TSNC_ERROR_OUT_OF_BOUNDS);
}