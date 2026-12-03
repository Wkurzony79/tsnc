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
#include "tsnc_test_compress.h"
#include <host/tsnc.h>
#include <host/tsnc_compress/tsnc_compress_session.h>
#include <host/tsnc_compress/tsnc_quality.h>
#include <host/tsnc_decompress/tsnc_decompress.h>
#include <host/tsnc_shared/tsnc_error.h>
#include <host/tsnc_compress/tsnc_compress.h>

#include <math.h>

#define STBIW_ASSERT(x) TSNC_ASSERT(x)
#define STB_IMAGE_IMPLEMENTATION
#include <stb_image/stb_image.h>
// clang-format on

TsncReturnCode convertImageToFloat(const uint8_t* imageData, size_t sampleCount, float* outFloat, size_t outFloatSampleCount)
{
    TSNC_RETURN_ON_ERROR(imageData, TSNC_ERROR_NULL_POINTER);
    TSNC_RETURN_ON_ERROR(outFloat, TSNC_ERROR_NULL_POINTER);
    TSNC_RETURN_ON_ERROR(outFloatSampleCount >= sampleCount, TSNC_ERROR_NOT_ENOUGH_MEMORY);

    for (size_t currentSamplerIndex = 0; currentSamplerIndex < sampleCount; ++currentSamplerIndex)
    {
        outFloat[currentSamplerIndex] = (float)imageData[currentSamplerIndex] / 255.0f;
    }

    return TSNC_OK;
}

TEST(TsncQualityTest, UsesPackedRgbChannels)
{
    const uint8_t textureData[]   = {0, 0, 0, 0};
    const uint8_t referenceData[] = {10, 10, 10, 100};

    TsncCompressTexture texture          = {};
    texture.description.dimensions       = TSNC_COMPRESS_TEXTURE_DIMENSIONS_2D;
    texture.description.width            = 1;
    texture.description.height           = 1;
    texture.description.mipLevels        = 1;
    texture.description.channelCount     = TSNC_MAX_CHANNELS_PER_TEXTURE;
    texture.description.format           = TSNC_TEXTURE_FORMAT_UNCOMPRESSED;
    texture.description.valueFormat      = TSNC_VALUE_FORMAT_UINT8;
    texture.data                         = textureData;
    texture.dataSize                     = TSNC_MAX_CHANNELS_PER_TEXTURE;
    TsncCompressTexture referenceTexture = texture;
    referenceTexture.data                = referenceData;

    float psnr = 0.0f;
    ASSERT_EQ(tsncQualityGetPsnr(&texture, &referenceTexture, &psnr), TSNC_OK);
    EXPECT_NEAR(psnr, 28.130804f, 0.0001f);
}

void TestTsncCompress::SetUp() {}

TEST(TsncTextureTest, PixelCountPreservesOneDimensionalMipHeight)
{
    EXPECT_EQ(tsncTextureGetPixelCount(16, 1, 5), 31U);
}

void TestTsncCompress::SetUpTestSuite()
{
    HRESULT hr = D3D12CreateDevice(nullptr, D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&m_device));

    EXPECT_EQ(hr, S_OK);

    for (uint32_t currentInputImageIndex = 0; currentInputImageIndex < m_inputPathCount; ++currentInputImageIndex)
    {
        // Check the path exists.
        const char* currentInputPath = m_inputPath[currentInputImageIndex];
        FILE*       currentInputFile = NULL;
        fopen_s(&currentInputFile, currentInputPath, "rb");

        if (currentInputFile == NULL)
            continue;

        // Attempt to load the image.
        m_testDataCompress[currentInputImageIndex].m_imageData = stbi_load(currentInputPath,
                                                                           (int32_t*)&m_testDataCompress[currentInputImageIndex].m_imageWidth,
                                                                           (int32_t*)&m_testDataCompress[currentInputImageIndex].m_imageHeight,
                                                                           NULL,
                                                                           TSNC_MAX_CHANNELS_PER_TEXTURE);

        if (m_testDataCompress[currentInputImageIndex].m_imageData == NULL)
            continue;

        // Check the path exists.
        const char* prefilterInputPath = m_inputPathPrefilter[currentInputImageIndex];
        FILE*       prefilterInputFile = NULL;
        fopen_s(&prefilterInputFile, prefilterInputPath, "rb");

        if (prefilterInputFile == NULL)
            continue;

        // Attempt to load the image.
        m_testDataPrefilter[currentInputImageIndex].m_imageData = stbi_load(prefilterInputPath,
                                                                            (int32_t*)&m_testDataPrefilter[currentInputImageIndex].m_imageWidth,
                                                                            (int32_t*)&m_testDataPrefilter[currentInputImageIndex].m_imageHeight,
                                                                            NULL,
                                                                            TSNC_MAX_CHANNELS_PER_TEXTURE);

        if (m_testDataPrefilter[currentInputImageIndex].m_imageData == NULL)
            continue;
    }
}

void TestTsncCompress::TearDownTestSuite()
{
    for (uint32_t currentInputImageIndex = 0; currentInputImageIndex < m_inputPathCount; ++currentInputImageIndex)
    {
        if (m_testDataCompress[currentInputImageIndex].m_imageData != nullptr)
        {
            free(m_testDataCompress[currentInputImageIndex].m_imageData);
            m_testDataCompress[currentInputImageIndex].m_imageData = nullptr;
        }

        if (m_testDataPrefilter[currentInputImageIndex].m_imageData != nullptr)
        {
            free(m_testDataPrefilter[currentInputImageIndex].m_imageData);
            m_testDataPrefilter[currentInputImageIndex].m_imageData = nullptr;
        }
    }

    if (m_device != nullptr)
    {
        m_device->Release();
        m_device = nullptr;
    }
}

TEST_F(TestTsncCompress, CreateContext)
{
    TsncCompressContext   context;
    TsncContextParameters contextParameters{m_device, malloc, free};

    TsncReturnCode result = tsncCompressContextCreate(&contextParameters, &context);

    EXPECT_EQ(result, TSNC_OK);
}

TEST_F(TestTsncCompress, GetOptionsForPreset)
{
    TsncCompressContext    context;
    TsncContextParameters  contextParameters{m_device, malloc, free};
    TsncCompressParameters compressParameters;
    TsncReturnCode         result;

    result = tsncCompressGetOptionsForPreset(TsncCompressQualityPreset::TSNC_COMPRESS_QUALITY_PRESET_PREVIEW, &compressParameters);
    EXPECT_EQ(result, TSNC_OK);
    EXPECT_EQ(compressParameters.activationFunction, TSNC_ACTIVATION_FUNCTION_RELU);
    EXPECT_EQ(compressParameters.depth, 16);
    EXPECT_EQ(compressParameters.downscaleFactors[0], 1);
    EXPECT_EQ(compressParameters.downscaleFactors[1], 2);
    EXPECT_EQ(compressParameters.downscaleFactors[2], 4);
    EXPECT_EQ(compressParameters.downscaleFactors[3], 8);
    EXPECT_EQ(compressParameters.iterationCount, 100);
    EXPECT_EQ(compressParameters.learningRateForLatent, 0.1f);
    EXPECT_EQ(compressParameters.learningRateForMlp, 0.01f);
    EXPECT_EQ(compressParameters.window, 512);

    result = tsncCompressGetOptionsForPreset(TsncCompressQualityPreset::TSNC_COMPRESS_QUALITY_PRESET_LOW, &compressParameters);
    EXPECT_EQ(result, TSNC_OK);
    EXPECT_EQ(compressParameters.activationFunction, TSNC_ACTIVATION_FUNCTION_RELU);
    EXPECT_EQ(compressParameters.downscaleFactors[0], 1);
    EXPECT_EQ(compressParameters.downscaleFactors[1], 2);
    EXPECT_EQ(compressParameters.downscaleFactors[2], 4);
    EXPECT_EQ(compressParameters.downscaleFactors[3], 8);
    EXPECT_EQ(compressParameters.iterationCount, 10000);
    EXPECT_EQ(compressParameters.learningRateForLatent, 0.1f);
    EXPECT_EQ(compressParameters.learningRateForMlp, 0.01f);
    EXPECT_EQ(compressParameters.window, 512);

    result = tsncCompressGetOptionsForPreset(TsncCompressQualityPreset::TSNC_COMPRESS_QUALITY_PRESET_MEDIUM, &compressParameters);
    EXPECT_EQ(result, TSNC_OK);
    EXPECT_EQ(compressParameters.activationFunction, TSNC_ACTIVATION_FUNCTION_SILU);
    EXPECT_EQ(compressParameters.downscaleFactors[0], 1);
    EXPECT_EQ(compressParameters.downscaleFactors[1], 1);
    EXPECT_EQ(compressParameters.downscaleFactors[2], 2);
    EXPECT_EQ(compressParameters.downscaleFactors[3], 4);
    EXPECT_EQ(compressParameters.iterationCount, 10000);
    EXPECT_EQ(compressParameters.learningRateForLatent, 0.1f);
    EXPECT_EQ(compressParameters.learningRateForMlp, 0.01f);
    EXPECT_EQ(compressParameters.window, 512);

    result = tsncCompressGetOptionsForPreset(TsncCompressQualityPreset::TSNC_COMPRESS_QUALITY_PRESET_HIGH, &compressParameters);
    EXPECT_EQ(result, TSNC_OK);
    EXPECT_EQ(compressParameters.activationFunction, TSNC_ACTIVATION_FUNCTION_SILU);
    EXPECT_EQ(compressParameters.downscaleFactors[0], 1);
    EXPECT_EQ(compressParameters.downscaleFactors[1], 1);
    EXPECT_EQ(compressParameters.downscaleFactors[2], 2);
    EXPECT_EQ(compressParameters.downscaleFactors[3], 2);
    EXPECT_EQ(compressParameters.iterationCount, 10000);
    EXPECT_EQ(compressParameters.learningRateForLatent, 0.1f);
    EXPECT_EQ(compressParameters.learningRateForMlp, 0.01f);
    EXPECT_EQ(compressParameters.window, 512);
}

TEST_F(TestTsncCompress, GetCompressedBufferSize)
{
    size_t                         size;
    TsncReturnCode                 result;
    TsncCompressTextureDescription desc;

    desc.dimensions   = TSNC_COMPRESS_TEXTURE_DIMENSIONS_UNKNOWN;
    desc.format       = TSNC_TEXTURE_FORMAT_BC1;
    desc.height       = 1;
    desc.width        = 4096;
    desc.mipLevels    = 12;
    desc.channelCount = TSNC_MAX_CHANNELS_PER_TEXTURE;

    result = tsncCompressGetCompressedBufferSize(&desc, &size);
    EXPECT_EQ(result, TSNC_ERROR_INVALID_ARGUMENT);

    desc.dimensions   = TSNC_COMPRESS_TEXTURE_DIMENSIONS_RESERVED;
    desc.format       = TSNC_TEXTURE_FORMAT_BC1;
    desc.height       = 1;
    desc.width        = 4096;
    desc.mipLevels    = 12;
    desc.channelCount = TSNC_MAX_CHANNELS_PER_TEXTURE;

    result = tsncCompressGetCompressedBufferSize(&desc, &size);
    EXPECT_EQ(result, TSNC_ERROR_INVALID_ARGUMENT);

    desc.dimensions   = TSNC_COMPRESS_TEXTURE_DIMENSIONS_1D;
    desc.format       = TSNC_TEXTURE_FORMAT_BC1;
    desc.height       = 4096;
    desc.width        = 4096;
    desc.mipLevels    = 12;
    desc.channelCount = TSNC_MAX_CHANNELS_PER_TEXTURE;

    result = tsncCompressGetCompressedBufferSize(&desc, &size);
    EXPECT_NE(result, TSNC_OK);

    desc.dimensions   = TSNC_COMPRESS_TEXTURE_DIMENSIONS_1D;
    desc.format       = TSNC_TEXTURE_FORMAT_BC1;
    desc.height       = 1;
    desc.width        = 4096;
    desc.mipLevels    = 12;
    desc.channelCount = TSNC_MAX_CHANNELS_PER_TEXTURE;

    result = tsncCompressGetCompressedBufferSize(&desc, &size);
    EXPECT_EQ(result, TSNC_OK);
    EXPECT_EQ(size, 8192);

    desc.dimensions   = TSNC_COMPRESS_TEXTURE_DIMENSIONS_2D;
    desc.format       = TSNC_TEXTURE_FORMAT_BC1;
    desc.height       = 4096;
    desc.width        = 4096;
    desc.mipLevels    = 12;
    desc.channelCount = TSNC_MAX_CHANNELS_PER_TEXTURE;

    result = tsncCompressGetCompressedBufferSize(&desc, &size);
    EXPECT_EQ(result, TSNC_OK);
    EXPECT_EQ(size, 11184816);

    desc.dimensions   = TSNC_COMPRESS_TEXTURE_DIMENSIONS_1D;
    desc.format       = TSNC_TEXTURE_FORMAT_UNCOMPRESSED;
    desc.height       = 1;
    desc.width        = 4096;
    desc.mipLevels    = 12;
    desc.channelCount = TSNC_MAX_CHANNELS_PER_TEXTURE;

    result = tsncCompressGetCompressedBufferSize(&desc, &size);
    EXPECT_EQ(result, TSNC_OK);
    EXPECT_EQ(size, 8192);

    desc.dimensions   = TSNC_COMPRESS_TEXTURE_DIMENSIONS_2D;
    desc.format       = TSNC_TEXTURE_FORMAT_UNCOMPRESSED;
    desc.height       = 4096;
    desc.width        = 4096;
    desc.mipLevels    = 12;
    desc.channelCount = TSNC_MAX_CHANNELS_PER_TEXTURE;

    result = tsncCompressGetCompressedBufferSize(&desc, &size);
    EXPECT_EQ(result, TSNC_OK);
    EXPECT_EQ(size, 11184816);
}

TEST_F(TestTsncCompress, MipPyramidSupportsNativeChannelFormats)
{
    static const TsncPixelFormat formats[] = {
        TSNC_PIXEL_FORMAT_R8_UNORM,
        TSNC_PIXEL_FORMAT_R32_FLOAT,
        TSNC_PIXEL_FORMAT_RG8_UNORM,
        TSNC_PIXEL_FORMAT_RG32_FLOAT,
        TSNC_PIXEL_FORMAT_RGBA8_UNORM,
        TSNC_PIXEL_FORMAT_RGBA32_FLOAT,
    };

    const uint32_t sourceWidth       = 8;
    const uint32_t sourceHeight      = 8;
    const uint32_t destinationWidth  = 4;
    const uint32_t destinationHeight = 4;
    uint8_t        uint8Source[sourceWidth * sourceHeight * TSNC_COMPRESSION_MAX_CHANNELS_PER_INPUT_IMAGE];
    float          floatSource[sourceWidth * sourceHeight * TSNC_COMPRESSION_MAX_CHANNELS_PER_INPUT_IMAGE];
    uint8_t        destination[destinationWidth * destinationHeight * TSNC_COMPRESSION_MAX_CHANNELS_PER_INPUT_IMAGE * sizeof(float)];

    TsncMipPyramidGeneratorSource invalidSource = {};
    invalidSource.width                         = sourceWidth;
    invalidSource.height                        = sourceHeight;
    invalidSource.pixelFormat                   = TSNC_PIXEL_FORMAT_UNKNOWN;
    size_t invalidSize                          = 1;
    EXPECT_EQ(tsncMipPyramidGetTotalSize(&invalidSource, 1, &invalidSize), TSNC_ERROR_INVALID_ARGUMENT);

    for (uint32_t formatIndex = 0; formatIndex < TSNC_ARRAY_ELEMENT_COUNT(formats); ++formatIndex)
    {
        const TsncPixelFormat format       = formats[formatIndex];
        const uint32_t        channelCount = tsncGetPixelChannelCount(format);
        const size_t          pixelSize    = tsncGetPixelSize(format);
        const bool            floatFormat  = format == TSNC_PIXEL_FORMAT_R32_FLOAT || format == TSNC_PIXEL_FORMAT_RG32_FLOAT || format == TSNC_PIXEL_FORMAT_RGBA32_FLOAT;

        ASSERT_GE(channelCount, 1U);
        ASSERT_LE(channelCount, TSNC_COMPRESSION_MAX_CHANNELS_PER_INPUT_IMAGE);
        ASSERT_EQ(pixelSize, channelCount * (floatFormat ? sizeof(float) : sizeof(uint8_t)));

        for (uint32_t pixelIndex = 0; pixelIndex < sourceWidth * sourceHeight; ++pixelIndex)
        {
            for (uint32_t channelIndex = 0; channelIndex < channelCount; ++channelIndex)
            {
                uint8Source[pixelIndex * channelCount + channelIndex] = (uint8_t)(31U + channelIndex * 47U);
                floatSource[pixelIndex * channelCount + channelIndex] = 0.125f + (float)channelIndex * 0.1875f;
            }
        }

        TsncMipPyramidGeneratorSource source = {};
        source.imageData                     = floatFormat ? (const void*)floatSource : (const void*)uint8Source;
        source.imageDataSize                 = (size_t)sourceWidth * sourceHeight * pixelSize;
        source.width                         = sourceWidth;
        source.height                        = sourceHeight;
        source.pixelFormat                   = format;
        source.mipLevel                      = 0;

        for (uint32_t filterIndex = TSNC_PREFILTER_POINT; filterIndex < TSNC_PREFILTER_COUNT; ++filterIndex)
        {
            if (filterIndex == TSNC_PREFILTER_TOKSVIG)
                continue;

            memset(destination, 0, sizeof(destination));
            TsncMipPyramidGeneratorDestination mipDestination = {destination, (size_t)destinationWidth * destinationHeight * pixelSize};
            TsncMipPyramidDescription          description    = {};
            ASSERT_EQ(tsncMipPyramidGenerator(&source, &mipDestination, (TsncPrefilterType)filterIndex, TSNC_MIP_GENERATION_DIRECT_FROM_BASE, 1, 1, &description), TSNC_OK);
            ASSERT_EQ(description.descriptionCount, 1U);
            ASSERT_EQ(description.descriptions[0].width, destinationWidth);
            ASSERT_EQ(description.descriptions[0].height, destinationHeight);

            for (uint32_t pixelIndex = 0; pixelIndex < destinationWidth * destinationHeight; ++pixelIndex)
            {
                for (uint32_t channelIndex = 0; channelIndex < channelCount; ++channelIndex)
                {
                    if (floatFormat)
                        EXPECT_NEAR(((const float*)destination)[pixelIndex * channelCount + channelIndex], floatSource[channelIndex], 1.0e-4f);
                    else
                        EXPECT_EQ(destination[pixelIndex * channelCount + channelIndex], uint8Source[channelIndex]);
                }
            }
        }

        TsncMipPyramidGeneratorDestination mipDestination = {destination, (size_t)destinationWidth * destinationHeight * pixelSize};
        EXPECT_EQ(tsncMipPyramidGenerator(&source, &mipDestination, TSNC_PREFILTER_TOKSVIG, TSNC_MIP_GENERATION_DIRECT_FROM_BASE, 1, 1, NULL), TSNC_ERROR_INVALID_ARGUMENT);
    }
}

TEST_F(TestTsncCompress, MipPyramidGenerateDirectFromBase)
{
    TsncReturnCode result;

    for (uint32_t currentInputImageIndex = 0; currentInputImageIndex < m_inputPathCount; ++currentInputImageIndex)
    {
        EXPECT_NE(m_testDataPrefilter[currentInputImageIndex].m_imageData, nullptr);

        // Get the number of mips we are going to have in a fully generated chain.
        const uint32_t mipLevelCount = tsncTextureGetMaximumMipLevelsForResolution(m_testDataPrefilter[currentInputImageIndex].m_imageWidth, m_testDataPrefilter[currentInputImageIndex].m_imageHeight);
        const size_t baseMipSize = tsncGetPixelSize(TSNC_PIXEL_FORMAT_RGB8_UNORM) * m_testDataPrefilter[currentInputImageIndex].m_imageWidth * m_testDataPrefilter[currentInputImageIndex].m_imageHeight;

        TsncMipPyramidGeneratorSource source;
        source.imageData     = m_testDataPrefilter[currentInputImageIndex].m_imageData;
        source.imageDataSize = baseMipSize;
        source.width         = m_testDataPrefilter[currentInputImageIndex].m_imageWidth;
        source.height        = m_testDataPrefilter[currentInputImageIndex].m_imageHeight;
        source.pixelFormat   = TSNC_PIXEL_FORMAT_RGB8_UNORM;
        source.mipLevel      = 0;

        // Calculate mip pyramid size and allocate the memory for it.
        size_t totalSize = 0;
        result           = tsncMipPyramidGetTotalSize(&source, mipLevelCount, &totalSize);
        EXPECT_EQ(result, TSNC_OK);

        void* mipPyramid = malloc(totalSize);
        EXPECT_NE(mipPyramid, nullptr);

        // Copy the image data into the start of new buffer so we end up with a tightly packed
        // buffer containing all mip levels.
        memcpy(mipPyramid, m_testDataPrefilter[currentInputImageIndex].m_imageData, baseMipSize);

        TsncMipPyramidGeneratorDestination destination;
        destination.outBuffer     = TSNC_VOID_PTR_INC(mipPyramid, baseMipSize);
        destination.outBufferSize = totalSize - baseMipSize;

        // Generate the mip pyramid.
        TsncMipPyramidDescription description;
        result = tsncMipPyramidGenerator(&source, &destination, TSNC_PREFILTER_GAUSSIAN, TSNC_MIP_GENERATION_DIRECT_FROM_BASE, 1, (mipLevelCount - 1), &description);
        EXPECT_EQ(result, TSNC_OK);

        free(mipPyramid);

        if (result != TSNC_OK)
            break;
    }
}

TEST_F(TestTsncCompress, MipPyramidGenerateRecursive)
{
    TsncReturnCode result;

    for (uint32_t currentInputImageIndex = 0; currentInputImageIndex < m_inputPathCount; ++currentInputImageIndex)
    {
        EXPECT_NE(m_testDataCompress[currentInputImageIndex].m_imageData, nullptr);

        // Get the number of mips we are going to have in a fully generated chain.
        const uint32_t mipLevelCount = tsncTextureGetMaximumMipLevelsForResolution(m_testDataCompress[currentInputImageIndex].m_imageWidth, m_testDataCompress[currentInputImageIndex].m_imageHeight);
        const size_t baseMipSize = tsncGetPixelSize(TSNC_PIXEL_FORMAT_RGB8_UNORM) * m_testDataCompress[currentInputImageIndex].m_imageWidth * m_testDataCompress[currentInputImageIndex].m_imageHeight;

        TsncMipPyramidGeneratorSource source;
        source.imageData     = m_testDataCompress[currentInputImageIndex].m_imageData;
        source.imageDataSize = baseMipSize;
        source.width         = m_testDataCompress[currentInputImageIndex].m_imageWidth;
        source.height        = m_testDataCompress[currentInputImageIndex].m_imageHeight;
        source.pixelFormat   = TSNC_PIXEL_FORMAT_RGB8_UNORM;
        source.mipLevel      = 0;

        // Calculate mip pyramid size and allocate the memory for it.
        size_t totalSize = 0;
        result           = tsncMipPyramidGetTotalSize(&source, mipLevelCount, &totalSize);
        EXPECT_EQ(result, TSNC_OK);

        void* mipPyramid = malloc(totalSize);
        EXPECT_NE(mipPyramid, nullptr);

        // Copy the image data into the start of new buffer so we end up with a tightly packed
        // buffer containing all mip levels.
        memcpy(mipPyramid, m_testDataCompress[currentInputImageIndex].m_imageData, baseMipSize);

        TsncMipPyramidGeneratorDestination destination;
        destination.outBuffer     = TSNC_VOID_PTR_INC(mipPyramid, baseMipSize);
        destination.outBufferSize = totalSize - baseMipSize;

        // Generate the mip pyramid.
        TsncMipPyramidDescription description;
        result = tsncMipPyramidGenerator(&source, &destination, TSNC_PREFILTER_GAUSSIAN, TSNC_MIP_GENERATION_RECURSIVE, 1, (mipLevelCount - 1), &description);
        EXPECT_EQ(result, TSNC_OK);

        free(m_testDataCompress[currentInputImageIndex].m_imageData);
        m_testDataCompress[currentInputImageIndex].m_imageData = (uint8_t*)mipPyramid;
        m_testDataCompress[currentInputImageIndex].m_mipCount  = mipLevelCount;
    }
}

TEST_F(TestTsncCompress, CompressUInt8)
{
    TsncReturnCode                result;
    TsncCompressContext           context;
    TsncContextParameters         contextParameters{m_device, malloc, free};
    TsncCompressParameters        compressParameters;
    TsncCompressTextureCollection inputTextures;
    TsncTextureBundle             textureBundle;

    result = tsncCompressContextCreate(&contextParameters, &context);
    EXPECT_EQ(result, TSNC_OK);

    result = tsncCompressGetOptionsForPreset(TsncCompressQualityPreset::TSNC_COMPRESS_QUALITY_PRESET_PREVIEW, &compressParameters);
    EXPECT_EQ(result, TSNC_OK);

    inputTextures.textureCount = 0;

    for (uint32_t currentInputImageIndex = 0; currentInputImageIndex < m_inputPathCount; ++currentInputImageIndex)
    {
        EXPECT_NE(m_testDataCompress[currentInputImageIndex].m_imageData, nullptr);

        inputTextures.textures[currentInputImageIndex].data     = m_testDataCompress[currentInputImageIndex].m_imageData;
        inputTextures.textures[currentInputImageIndex].dataSize = (size_t)tsncTextureGetPixelCount(m_testDataCompress[currentInputImageIndex].m_imageWidth,
                                                                                                   m_testDataCompress[currentInputImageIndex].m_imageHeight,
                                                                                                   m_testDataCompress[currentInputImageIndex].m_mipCount) *
                                                                  TSNC_MAX_CHANNELS_PER_TEXTURE;
        inputTextures.textures[currentInputImageIndex].description.dimensions   = TSNC_COMPRESS_TEXTURE_DIMENSIONS_2D;
        inputTextures.textures[currentInputImageIndex].description.width        = m_testDataCompress[currentInputImageIndex].m_imageWidth;
        inputTextures.textures[currentInputImageIndex].description.height       = m_testDataCompress[currentInputImageIndex].m_imageHeight;
        inputTextures.textures[currentInputImageIndex].description.mipLevels    = m_testDataCompress[currentInputImageIndex].m_mipCount;
        inputTextures.textures[currentInputImageIndex].description.channelCount = TSNC_MAX_CHANNELS_PER_TEXTURE;
        inputTextures.textures[currentInputImageIndex].description.format       = TSNC_TEXTURE_FORMAT_UNCOMPRESSED;
        inputTextures.textures[currentInputImageIndex].description.valueFormat  = TSNC_VALUE_FORMAT_UINT8;

        inputTextures.textureCount++;
    }

    size_t dataBufferSize = 0;
    result                = tsncCompressGetCompressedBundleDataSize(&compressParameters, &inputTextures, &dataBufferSize);
    EXPECT_NE(dataBufferSize, 0);

    void* dataBuffer = malloc(dataBufferSize);
    EXPECT_NE(dataBuffer, nullptr);

    result = tsncCompress(&context, &compressParameters, &inputTextures, dataBuffer, dataBufferSize, &textureBundle);
    EXPECT_EQ(result, TSNC_OK);

    size_t bufferSize = 0;
    result            = tsncTextureBundleGetBufferSize(&textureBundle, &bufferSize);
    EXPECT_EQ(result, TSNC_OK);

    void* buffer = malloc(bufferSize);
    EXPECT_NE(buffer, nullptr);

    result = tsncTextureBundleSerializeToBuffer(&textureBundle, buffer, bufferSize);
    EXPECT_EQ(result, TSNC_OK);
}

TEST_F(TestTsncCompress, CompressFloat32)
{
    TsncReturnCode                result;
    TsncCompressContext           context;
    TsncContextParameters         contextParameters{m_device, malloc, free};
    TsncCompressParameters        compressParameters;
    TsncCompressTextureCollection inputTextures;
    TsncTextureBundle             textureBundle;

    result = tsncCompressContextCreate(&contextParameters, &context);
    EXPECT_EQ(result, TSNC_OK);

    result = tsncCompressGetOptionsForPreset(TsncCompressQualityPreset::TSNC_COMPRESS_QUALITY_PRESET_PREVIEW, &compressParameters);
    EXPECT_EQ(result, TSNC_OK);

    inputTextures.textureCount = 0;

    for (uint32_t currentInputImageIndex = 0; currentInputImageIndex < m_inputPathCount; ++currentInputImageIndex)
    {
        EXPECT_NE(m_testDataCompress[currentInputImageIndex].m_imageData, nullptr);

        const uint32_t pixelCount = tsncTextureGetPixelCount(m_testDataCompress[currentInputImageIndex].m_imageWidth,
                                                             m_testDataCompress[currentInputImageIndex].m_imageHeight,
                                                             m_testDataCompress[currentInputImageIndex].m_mipCount);

        const size_t sampleCount          = (size_t)pixelCount * TSNC_MAX_CHANNELS_PER_TEXTURE;
        const size_t imageFloatBufferSize = sampleCount * sizeof(float);
        float*       imageFloatBuffer     = (float*)malloc(imageFloatBufferSize);
        EXPECT_NE(imageFloatBuffer, nullptr);

        // Mip level agnostic conversion to normalized floating point values.
        result = convertImageToFloat(m_testDataCompress[currentInputImageIndex].m_imageData, sampleCount, imageFloatBuffer, imageFloatBufferSize);
        EXPECT_EQ(result, TSNC_OK);

        inputTextures.textures[currentInputImageIndex].data                     = imageFloatBuffer;
        inputTextures.textures[currentInputImageIndex].dataSize                 = imageFloatBufferSize;
        inputTextures.textures[currentInputImageIndex].description.dimensions   = TSNC_COMPRESS_TEXTURE_DIMENSIONS_2D;
        inputTextures.textures[currentInputImageIndex].description.width        = m_testDataCompress[currentInputImageIndex].m_imageWidth;
        inputTextures.textures[currentInputImageIndex].description.height       = m_testDataCompress[currentInputImageIndex].m_imageHeight;
        inputTextures.textures[currentInputImageIndex].description.mipLevels    = m_testDataCompress[currentInputImageIndex].m_mipCount;
        inputTextures.textures[currentInputImageIndex].description.channelCount = TSNC_MAX_CHANNELS_PER_TEXTURE;
        inputTextures.textures[currentInputImageIndex].description.format       = TSNC_TEXTURE_FORMAT_UNCOMPRESSED;
        inputTextures.textures[currentInputImageIndex].description.valueFormat  = TSNC_VALUE_FORMAT_FLOAT32;

        inputTextures.textureCount++;
    }

    size_t dataBufferSize = 0;
    result                = tsncCompressGetCompressedBundleDataSize(&compressParameters, &inputTextures, &dataBufferSize);
    EXPECT_NE(dataBufferSize, 0);

    void* dataBuffer = malloc(dataBufferSize);
    EXPECT_NE(dataBuffer, nullptr);

    result = tsncCompress(&context, &compressParameters, &inputTextures, dataBuffer, dataBufferSize, &textureBundle);
    EXPECT_EQ(result, TSNC_OK);

    size_t bufferSize = 0;
    result            = tsncTextureBundleGetBufferSize(&textureBundle, &bufferSize);
    EXPECT_EQ(result, TSNC_OK);

    void* buffer = malloc(bufferSize);
    EXPECT_NE(buffer, nullptr);

    result = tsncTextureBundleSerializeToBuffer(&textureBundle, buffer, bufferSize);
    EXPECT_EQ(result, TSNC_OK);
}

TEST_F(TestTsncCompress, EquivalentUInt8AndFloat32InputsProduceEquivalentBundles)
{
    const uint32_t width       = 16;
    const uint32_t height      = 16;
    const size_t   sampleCount = (size_t)width * height * TSNC_MAX_CHANNELS_PER_TEXTURE;
    const size_t   uint8Size   = sampleCount * sizeof(uint8_t);
    const size_t   floatSize   = sampleCount * sizeof(float);

    uint8_t* uint8Data = (uint8_t*)malloc(uint8Size);
    float*   floatData = (float*)malloc(floatSize);
    ASSERT_NE(uint8Data, nullptr);
    ASSERT_NE(floatData, nullptr);

    for (size_t sampleIndex = 0; sampleIndex < sampleCount; ++sampleIndex)
        uint8Data[sampleIndex] = (uint8_t)((sampleIndex * 37U + 11U) & 0xffU);
    ASSERT_EQ(convertImageToFloat(uint8Data, sampleCount, floatData, floatSize), TSNC_OK);

    TsncCompressTextureCollection uint8Textures = {};
    TsncCompressTextureCollection floatTextures = {};
    for (uint32_t textureIndex = 0; textureIndex < m_inputPathCount; ++textureIndex)
    {
        TsncCompressTexture* uint8Texture      = &uint8Textures.textures[textureIndex];
        uint8Texture->data                     = uint8Data;
        uint8Texture->dataSize                 = uint8Size;
        uint8Texture->description.dimensions   = TSNC_COMPRESS_TEXTURE_DIMENSIONS_2D;
        uint8Texture->description.width        = width;
        uint8Texture->description.height       = height;
        uint8Texture->description.mipLevels    = 1;
        uint8Texture->description.channelCount = TSNC_MAX_CHANNELS_PER_TEXTURE;
        uint8Texture->description.format       = TSNC_TEXTURE_FORMAT_UNCOMPRESSED;
        uint8Texture->description.valueFormat  = TSNC_VALUE_FORMAT_UINT8;

        TsncCompressTexture* floatTexture     = &floatTextures.textures[textureIndex];
        *floatTexture                         = *uint8Texture;
        floatTexture->data                    = floatData;
        floatTexture->dataSize                = floatSize;
        floatTexture->description.valueFormat = TSNC_VALUE_FORMAT_FLOAT32;

        uint8Textures.textureCount++;
        floatTextures.textureCount++;
    }

    TsncCompressParameters parameters;
    ASSERT_EQ(tsncCompressGetOptionsForPreset(TSNC_COMPRESS_QUALITY_PRESET_PREVIEW, &parameters), TSNC_OK);
    parameters.iterationCount = 0;
    parameters.window         = 1;

    size_t bundleDataSize = 0;
    ASSERT_EQ(tsncCompressGetCompressedBundleDataSize(&parameters, &uint8Textures, &bundleDataSize), TSNC_OK);
    void* uint8BundleData = malloc(bundleDataSize);
    void* floatBundleData = malloc(bundleDataSize);
    ASSERT_NE(uint8BundleData, nullptr);
    ASSERT_NE(floatBundleData, nullptr);

    TsncContextParameters uint8ContextParameters{m_device, malloc, free};
    TsncContextParameters floatContextParameters{m_device, malloc, free};
    TsncCompressContext   uint8Context = {};
    TsncCompressContext   floatContext = {};
    TsncTextureBundle     uint8Bundle  = {};
    TsncTextureBundle     floatBundle  = {};

    ASSERT_EQ(tsncCompressContextCreate(&uint8ContextParameters, &uint8Context), TSNC_OK);
    ASSERT_EQ(tsncCompress(&uint8Context, &parameters, &uint8Textures, uint8BundleData, bundleDataSize, &uint8Bundle), TSNC_OK);
    ASSERT_EQ(tsncCompressContextDestroy(&uint8Context), TSNC_OK);

    ASSERT_EQ(tsncCompressContextCreate(&floatContextParameters, &floatContext), TSNC_OK);
    ASSERT_EQ(tsncCompress(&floatContext, &parameters, &floatTextures, floatBundleData, bundleDataSize, &floatBundle), TSNC_OK);
    ASSERT_EQ(tsncCompressContextDestroy(&floatContext), TSNC_OK);

    ASSERT_EQ(tsncTextureBundleSetHash(&uint8Bundle, 0), TSNC_OK);
    ASSERT_EQ(tsncTextureBundleSetHash(&floatBundle, 0), TSNC_OK);

    size_t uint8SerializedSize = 0;
    size_t floatSerializedSize = 0;
    ASSERT_EQ(tsncTextureBundleGetBufferSize(&uint8Bundle, &uint8SerializedSize), TSNC_OK);
    ASSERT_EQ(tsncTextureBundleGetBufferSize(&floatBundle, &floatSerializedSize), TSNC_OK);
    ASSERT_EQ(uint8SerializedSize, floatSerializedSize);

    void* uint8Serialized = malloc(uint8SerializedSize);
    void* floatSerialized = malloc(floatSerializedSize);
    ASSERT_NE(uint8Serialized, nullptr);
    ASSERT_NE(floatSerialized, nullptr);
    ASSERT_EQ(tsncTextureBundleSerializeToBuffer(&uint8Bundle, uint8Serialized, uint8SerializedSize), TSNC_OK);
    ASSERT_EQ(tsncTextureBundleSerializeToBuffer(&floatBundle, floatSerialized, floatSerializedSize), TSNC_OK);
    EXPECT_EQ(memcmp(uint8Serialized, floatSerialized, uint8SerializedSize), 0);

    free(floatSerialized);
    free(uint8Serialized);
    free(floatBundleData);
    free(uint8BundleData);
    free(floatData);
    free(uint8Data);
}

TEST_F(TestTsncCompress, EquivalentSourceLayoutsProduceEquivalentPackedBundle)
{
    const uint32_t width      = 16;
    const uint32_t height     = 16;
    const size_t   pixelCount = (size_t)width * height;

    uint8_t* packedRgb  = (uint8_t*)malloc(pixelCount * 6);
    uint8_t* sourceR0   = (uint8_t*)malloc(pixelCount);
    float*   sourceRgba = (float*)malloc(pixelCount * 4 * sizeof(float));
    uint8_t* sourceR1   = (uint8_t*)malloc(pixelCount);
    uint8_t* sourceRg   = (uint8_t*)malloc(pixelCount * 6);
    ASSERT_NE(packedRgb, nullptr);
    ASSERT_NE(sourceR0, nullptr);
    ASSERT_NE(sourceRgba, nullptr);
    ASSERT_NE(sourceR1, nullptr);
    ASSERT_NE(sourceRg, nullptr);

    for (size_t pixelIndex = 0; pixelIndex < pixelCount; ++pixelIndex)
    {
        for (uint32_t channelIndex = 0; channelIndex < 6; ++channelIndex)
            packedRgb[pixelIndex * 6 + channelIndex] = (uint8_t)((pixelIndex * 29 + channelIndex * 41 + 7) & 0xff);

        sourceR0[pixelIndex] = packedRgb[pixelIndex * 6 + 0];
        for (uint32_t channelIndex = 0; channelIndex < 4; ++channelIndex)
            sourceRgba[pixelIndex * 4 + channelIndex] = (float)packedRgb[pixelIndex * 6 + channelIndex + 1] / 255.0f;
        sourceR1[pixelIndex] = packedRgb[pixelIndex * 6 + 5];

        for (uint32_t textureIndex = 0; textureIndex < 3; ++textureIndex)
        {
            sourceRg[(textureIndex * pixelCount + pixelIndex) * 2 + 0] = packedRgb[pixelIndex * 6 + textureIndex * 2 + 0];
            sourceRg[(textureIndex * pixelCount + pixelIndex) * 2 + 1] = packedRgb[pixelIndex * 6 + textureIndex * 2 + 1];
        }
    }

    TsncCompressTextureCollection packedTextures = {};
    for (uint32_t textureIndex = 0; textureIndex < 2; ++textureIndex)
    {
        TsncCompressTexture* texture      = &packedTextures.textures[textureIndex];
        texture->data                     = packedRgb + textureIndex * 3;
        texture->dataSize                 = pixelCount * 3;
        texture->description.dimensions   = TSNC_COMPRESS_TEXTURE_DIMENSIONS_2D;
        texture->description.width        = width;
        texture->description.height       = height;
        texture->description.mipLevels    = 1;
        texture->description.channelCount = 3;
        texture->description.format       = TSNC_TEXTURE_FORMAT_UNCOMPRESSED;
        texture->description.valueFormat  = TSNC_VALUE_FORMAT_UINT8;
    }
    packedTextures.textureCount = 2;

    uint8_t* firstPackedImage  = (uint8_t*)malloc(pixelCount * 3);
    uint8_t* secondPackedImage = (uint8_t*)malloc(pixelCount * 3);
    ASSERT_NE(firstPackedImage, nullptr);
    ASSERT_NE(secondPackedImage, nullptr);
    for (size_t pixelIndex = 0; pixelIndex < pixelCount; ++pixelIndex)
    {
        memcpy(firstPackedImage + pixelIndex * 3, packedRgb + pixelIndex * 6, 3);
        memcpy(secondPackedImage + pixelIndex * 3, packedRgb + pixelIndex * 6 + 3, 3);
    }
    packedTextures.textures[0].data = firstPackedImage;
    packedTextures.textures[1].data = secondPackedImage;

    TsncCompressTextureCollection splitTextures         = {};
    const void*                   sourceData[]          = {sourceR0, sourceRgba, sourceR1};
    const size_t                  sourceSizes[]         = {pixelCount, pixelCount * 4 * sizeof(float), pixelCount};
    const uint16_t                sourceChannelCounts[] = {1, 4, 1};
    const TsncValueFormat         sourceFormats[]       = {TSNC_VALUE_FORMAT_UINT8, TSNC_VALUE_FORMAT_FLOAT32, TSNC_VALUE_FORMAT_UINT8};
    for (uint32_t textureIndex = 0; textureIndex < 3; ++textureIndex)
    {
        TsncCompressTexture* texture      = &splitTextures.textures[textureIndex];
        texture->data                     = sourceData[textureIndex];
        texture->dataSize                 = sourceSizes[textureIndex];
        texture->description.dimensions   = TSNC_COMPRESS_TEXTURE_DIMENSIONS_2D;
        texture->description.width        = width;
        texture->description.height       = height;
        texture->description.mipLevels    = 1;
        texture->description.channelCount = sourceChannelCounts[textureIndex];
        texture->description.format       = TSNC_TEXTURE_FORMAT_UNCOMPRESSED;
        texture->description.valueFormat  = sourceFormats[textureIndex];
    }
    splitTextures.textureCount = 3;

    TsncCompressTextureCollection dualTextures = {};
    for (uint32_t textureIndex = 0; textureIndex < 3; ++textureIndex)
    {
        TsncCompressTexture* texture      = &dualTextures.textures[textureIndex];
        texture->data                     = sourceRg + textureIndex * pixelCount * 2;
        texture->dataSize                 = pixelCount * 2;
        texture->description.dimensions   = TSNC_COMPRESS_TEXTURE_DIMENSIONS_2D;
        texture->description.width        = width;
        texture->description.height       = height;
        texture->description.mipLevels    = 1;
        texture->description.channelCount = 2;
        texture->description.format       = TSNC_TEXTURE_FORMAT_UNCOMPRESSED;
        texture->description.valueFormat  = TSNC_VALUE_FORMAT_UINT8;
        dualTextures.textureCount++;
    }

    TsncCompressParameters parameters;
    ASSERT_EQ(tsncCompressGetOptionsForPreset(TSNC_COMPRESS_QUALITY_PRESET_PREVIEW, &parameters), TSNC_OK);
    parameters.iterationCount = 0;
    parameters.window         = 1;

    size_t bundleDataSize = 0;
    ASSERT_EQ(tsncCompressGetCompressedBundleDataSize(&parameters, &packedTextures, &bundleDataSize), TSNC_OK);
    void* packedBundleData = malloc(bundleDataSize);
    void* splitBundleData  = malloc(bundleDataSize);
    void* dualBundleData   = malloc(bundleDataSize);
    ASSERT_NE(packedBundleData, nullptr);
    ASSERT_NE(splitBundleData, nullptr);
    ASSERT_NE(dualBundleData, nullptr);

    TsncContextParameters contextParameters{m_device, malloc, free};
    TsncCompressContext   packedContext = {};
    TsncCompressContext   splitContext  = {};
    TsncCompressContext   dualContext   = {};
    TsncTextureBundle     packedBundle  = {};
    TsncTextureBundle     splitBundle   = {};
    TsncTextureBundle     dualBundle    = {};

    ASSERT_EQ(tsncCompressContextCreate(&contextParameters, &packedContext), TSNC_OK);
    ASSERT_EQ(tsncCompress(&packedContext, &parameters, &packedTextures, packedBundleData, bundleDataSize, &packedBundle), TSNC_OK);
    ASSERT_EQ(tsncCompressContextDestroy(&packedContext), TSNC_OK);

    ASSERT_EQ(tsncCompressContextCreate(&contextParameters, &splitContext), TSNC_OK);
    ASSERT_EQ(tsncCompress(&splitContext, &parameters, &splitTextures, splitBundleData, bundleDataSize, &splitBundle), TSNC_OK);
    ASSERT_EQ(tsncCompressContextDestroy(&splitContext), TSNC_OK);

    ASSERT_EQ(tsncCompressContextCreate(&contextParameters, &dualContext), TSNC_OK);
    ASSERT_EQ(tsncCompress(&dualContext, &parameters, &dualTextures, dualBundleData, bundleDataSize, &dualBundle), TSNC_OK);
    ASSERT_EQ(tsncCompressContextDestroy(&dualContext), TSNC_OK);

    ASSERT_EQ(tsncTextureBundleSetHash(&packedBundle, 0), TSNC_OK);
    ASSERT_EQ(tsncTextureBundleSetHash(&splitBundle, 0), TSNC_OK);
    ASSERT_EQ(tsncTextureBundleSetHash(&dualBundle, 0), TSNC_OK);

    size_t serializedSize = 0;
    ASSERT_EQ(tsncTextureBundleGetBufferSize(&packedBundle, &serializedSize), TSNC_OK);
    void* packedSerialized = malloc(serializedSize);
    void* splitSerialized  = malloc(serializedSize);
    void* dualSerialized   = malloc(serializedSize);
    ASSERT_NE(packedSerialized, nullptr);
    ASSERT_NE(splitSerialized, nullptr);
    ASSERT_NE(dualSerialized, nullptr);
    ASSERT_EQ(tsncTextureBundleSerializeToBuffer(&packedBundle, packedSerialized, serializedSize), TSNC_OK);
    ASSERT_EQ(tsncTextureBundleSerializeToBuffer(&splitBundle, splitSerialized, serializedSize), TSNC_OK);
    ASSERT_EQ(tsncTextureBundleSerializeToBuffer(&dualBundle, dualSerialized, serializedSize), TSNC_OK);
    EXPECT_EQ(memcmp(packedSerialized, splitSerialized, serializedSize), 0);
    EXPECT_EQ(memcmp(packedSerialized, dualSerialized, serializedSize), 0);

    TsncDecompressionContext decompressionContext = {};
    ASSERT_EQ(tsncDecompressCreateContext(&splitBundle, &decompressionContext), TSNC_OK);
    TsncColorRgba8 decompressedPixels[width * height];
    EXPECT_EQ(tsncDecompressMipLevel(&decompressionContext, 1, 0, decompressedPixels, sizeof(decompressedPixels)), TSNC_OK);
    EXPECT_EQ(tsncDecompressMipLevel(&decompressionContext, 2, 0, decompressedPixels, sizeof(decompressedPixels)), TSNC_ERROR_OUT_OF_BOUNDS);

    free(dualSerialized);
    free(splitSerialized);
    free(packedSerialized);
    free(dualBundleData);
    free(splitBundleData);
    free(packedBundleData);
    free(secondPackedImage);
    free(firstPackedImage);
    free(sourceR1);
    free(sourceRgba);
    free(sourceR0);
    free(sourceRg);
    free(packedRgb);
}

TEST_F(TestTsncCompress, TwelveSingleChannelInputsMatchFourRgbInputs)
{
    const uint32_t width      = 4;
    const uint32_t height     = 4;
    const size_t   pixelCount = (size_t)width * height;
    uint8_t        packedData[TSNC_COMPRESSION_MAX_OUTPUT_IMAGES][width * height * TSNC_MAX_CHANNELS_PER_TEXTURE];
    uint8_t        channelData[TSNC_COMPRESSION_MAX_INPUT_CHANNELS][width * height];

    for (uint32_t outputChannelIndex = 0; outputChannelIndex < TSNC_COMPRESSION_MAX_INPUT_CHANNELS; ++outputChannelIndex)
    {
        const uint32_t packedTextureIndex = outputChannelIndex / TSNC_MAX_CHANNELS_PER_TEXTURE;
        const uint32_t packedChannelIndex = outputChannelIndex % TSNC_MAX_CHANNELS_PER_TEXTURE;
        for (size_t pixelIndex = 0; pixelIndex < pixelCount; ++pixelIndex)
        {
            const uint8_t value                                                                             = (uint8_t)((outputChannelIndex * 23 + pixelIndex * 17 + 5) & 0xff);
            channelData[outputChannelIndex][pixelIndex]                                                     = value;
            packedData[packedTextureIndex][pixelIndex * TSNC_MAX_CHANNELS_PER_TEXTURE + packedChannelIndex] = value;
        }
    }

    TsncCompressTextureCollection packedTextures = {};
    for (uint32_t textureIndex = 0; textureIndex < TSNC_COMPRESSION_MAX_OUTPUT_IMAGES; ++textureIndex)
    {
        TsncCompressTexture* texture      = &packedTextures.textures[textureIndex];
        texture->data                     = packedData[textureIndex];
        texture->dataSize                 = sizeof(packedData[textureIndex]);
        texture->description.dimensions   = TSNC_COMPRESS_TEXTURE_DIMENSIONS_2D;
        texture->description.width        = width;
        texture->description.height       = height;
        texture->description.mipLevels    = 1;
        texture->description.channelCount = TSNC_MAX_CHANNELS_PER_TEXTURE;
        texture->description.format       = TSNC_TEXTURE_FORMAT_UNCOMPRESSED;
        texture->description.valueFormat  = TSNC_VALUE_FORMAT_UINT8;
        packedTextures.textureCount++;
    }

    TsncCompressTextureCollection channelTextures = {};
    for (uint32_t textureIndex = 0; textureIndex < TSNC_COMPRESSION_MAX_INPUT_IMAGES; ++textureIndex)
    {
        TsncCompressTexture* texture      = &channelTextures.textures[textureIndex];
        texture->data                     = channelData[textureIndex];
        texture->dataSize                 = sizeof(channelData[textureIndex]);
        texture->description.dimensions   = TSNC_COMPRESS_TEXTURE_DIMENSIONS_2D;
        texture->description.width        = width;
        texture->description.height       = height;
        texture->description.mipLevels    = 1;
        texture->description.channelCount = 1;
        texture->description.format       = TSNC_TEXTURE_FORMAT_UNCOMPRESSED;
        texture->description.valueFormat  = TSNC_VALUE_FORMAT_UINT8;
        channelTextures.textureCount++;
    }

    TsncCompressParameters parameters;
    ASSERT_EQ(tsncCompressGetOptionsForPreset(TSNC_COMPRESS_QUALITY_PRESET_PREVIEW, &parameters), TSNC_OK);
    parameters.iterationCount = 0;
    parameters.window         = 1;

    size_t bundleDataSize = 0;
    ASSERT_EQ(tsncCompressGetCompressedBundleDataSize(&parameters, &packedTextures, &bundleDataSize), TSNC_OK);
    void* packedBundleData  = malloc(bundleDataSize);
    void* channelBundleData = malloc(bundleDataSize);
    ASSERT_NE(packedBundleData, nullptr);
    ASSERT_NE(channelBundleData, nullptr);

    TsncContextParameters contextParameters{m_device, malloc, free};
    TsncCompressContext   packedContext  = {};
    TsncCompressContext   channelContext = {};
    TsncTextureBundle     packedBundle   = {};
    TsncTextureBundle     channelBundle  = {};

    ASSERT_EQ(tsncCompressContextCreate(&contextParameters, &packedContext), TSNC_OK);
    ASSERT_EQ(tsncCompress(&packedContext, &parameters, &packedTextures, packedBundleData, bundleDataSize, &packedBundle), TSNC_OK);
    ASSERT_EQ(tsncCompressContextDestroy(&packedContext), TSNC_OK);

    ASSERT_EQ(tsncCompressContextCreate(&contextParameters, &channelContext), TSNC_OK);
    ASSERT_EQ(tsncCompress(&channelContext, &parameters, &channelTextures, channelBundleData, bundleDataSize, &channelBundle), TSNC_OK);
    ASSERT_EQ(tsncCompressContextDestroy(&channelContext), TSNC_OK);

    ASSERT_EQ(tsncTextureBundleSetHash(&packedBundle, 0), TSNC_OK);
    ASSERT_EQ(tsncTextureBundleSetHash(&channelBundle, 0), TSNC_OK);

    size_t serializedSize = 0;
    ASSERT_EQ(tsncTextureBundleGetBufferSize(&packedBundle, &serializedSize), TSNC_OK);
    void* packedSerialized  = malloc(serializedSize);
    void* channelSerialized = malloc(serializedSize);
    ASSERT_NE(packedSerialized, nullptr);
    ASSERT_NE(channelSerialized, nullptr);
    ASSERT_EQ(tsncTextureBundleSerializeToBuffer(&packedBundle, packedSerialized, serializedSize), TSNC_OK);
    ASSERT_EQ(tsncTextureBundleSerializeToBuffer(&channelBundle, channelSerialized, serializedSize), TSNC_OK);
    EXPECT_EQ(memcmp(packedSerialized, channelSerialized, serializedSize), 0);

    free(channelSerialized);
    free(packedSerialized);
    free(channelBundleData);
    free(packedBundleData);
}

TEST_F(TestTsncCompress, PartialFinalPackedTextureDecodesZeroPadding)
{
    const uint32_t width  = 4;
    const uint32_t height = 4;
    uint8_t        rgbaData[width * height * 4];
    uint8_t        rgbData[width * height * 3];

    for (size_t sampleIndex = 0; sampleIndex < TSNC_ARRAY_ELEMENT_COUNT(rgbaData); ++sampleIndex)
        rgbaData[sampleIndex] = (uint8_t)((sampleIndex * 19 + 3) & 0xff);
    for (size_t sampleIndex = 0; sampleIndex < TSNC_ARRAY_ELEMENT_COUNT(rgbData); ++sampleIndex)
        rgbData[sampleIndex] = (uint8_t)((sampleIndex * 31 + 11) & 0xff);

    TsncCompressTextureCollection inputTextures        = {};
    const void*                   inputData[]          = {rgbaData, rgbData};
    const size_t                  inputSizes[]         = {sizeof(rgbaData), sizeof(rgbData)};
    const uint16_t                inputChannelCounts[] = {4, 3};
    for (uint32_t textureIndex = 0; textureIndex < TSNC_ARRAY_ELEMENT_COUNT(inputData); ++textureIndex)
    {
        TsncCompressTexture* texture      = &inputTextures.textures[textureIndex];
        texture->data                     = inputData[textureIndex];
        texture->dataSize                 = inputSizes[textureIndex];
        texture->description.dimensions   = TSNC_COMPRESS_TEXTURE_DIMENSIONS_2D;
        texture->description.width        = width;
        texture->description.height       = height;
        texture->description.mipLevels    = 1;
        texture->description.channelCount = inputChannelCounts[textureIndex];
        texture->description.format       = TSNC_TEXTURE_FORMAT_UNCOMPRESSED;
        texture->description.valueFormat  = TSNC_VALUE_FORMAT_UINT8;
        inputTextures.textureCount++;
    }

    TsncCompressParameters parameters;
    ASSERT_EQ(tsncCompressGetOptionsForPreset(TSNC_COMPRESS_QUALITY_PRESET_PREVIEW, &parameters), TSNC_OK);
    parameters.iterationCount = 0;
    parameters.window         = 1;

    size_t bundleDataSize = 0;
    ASSERT_EQ(tsncCompressGetCompressedBundleDataSize(&parameters, &inputTextures, &bundleDataSize), TSNC_OK);
    void* bundleData = malloc(bundleDataSize);
    ASSERT_NE(bundleData, nullptr);

    TsncContextParameters contextParameters{m_device, malloc, free};
    TsncCompressContext   context = {};
    TsncTextureBundle     bundle  = {};
    ASSERT_EQ(tsncCompressContextCreate(&contextParameters, &context), TSNC_OK);
    ASSERT_EQ(tsncCompress(&context, &parameters, &inputTextures, bundleData, bundleDataSize, &bundle), TSNC_OK);
    ASSERT_EQ(tsncCompressContextDestroy(&context), TSNC_OK);

    TsncDecompressionContext decompressionContext = {};
    ASSERT_EQ(tsncDecompressCreateContext(&bundle, &decompressionContext), TSNC_OK);

    const TsncColorRgba8 latent                                      = {127, 63, 191, 255};
    TsncColorRgba8       outputs[TSNC_COMPRESSION_MAX_OUTPUT_IMAGES] = {};
    ASSERT_EQ(tsncDecompressPixelUncompressed(&decompressionContext, latent, latent, latent, latent, &outputs[0], &outputs[1], &outputs[2], &outputs[3]), TSNC_OK);
    EXPECT_EQ(outputs[2].g, 0U);
    EXPECT_EQ(outputs[2].b, 0U);
    EXPECT_EQ(outputs[3].r, 0U);
    EXPECT_EQ(outputs[3].g, 0U);
    EXPECT_EQ(outputs[3].b, 0U);

    free(bundleData);
}

TEST_F(TestTsncCompress, BundleHashIncludesSourceOrder)
{
    const uint32_t width  = 4;
    const uint32_t height = 4;
    uint8_t        firstData[width * height * 3];
    uint8_t        secondData[width * height * 3];
    memset(firstData, 17, sizeof(firstData));
    memset(secondData, 193, sizeof(secondData));

    TsncCompressTextureCollection firstOrder = {};
    for (uint32_t textureIndex = 0; textureIndex < 2; ++textureIndex)
    {
        TsncCompressTexture* texture      = &firstOrder.textures[textureIndex];
        texture->data                     = textureIndex == 0 ? firstData : secondData;
        texture->dataSize                 = sizeof(firstData);
        texture->description.dimensions   = TSNC_COMPRESS_TEXTURE_DIMENSIONS_2D;
        texture->description.width        = width;
        texture->description.height       = height;
        texture->description.mipLevels    = 1;
        texture->description.channelCount = 3;
        texture->description.format       = TSNC_TEXTURE_FORMAT_UNCOMPRESSED;
        texture->description.valueFormat  = TSNC_VALUE_FORMAT_UINT8;
        firstOrder.textureCount++;
    }

    TsncCompressTextureCollection secondOrder = firstOrder;
    secondOrder.textures[0].data              = secondData;
    secondOrder.textures[1].data              = firstData;

    TsncCompressParameters parameters;
    ASSERT_EQ(tsncCompressGetOptionsForPreset(TSNC_COMPRESS_QUALITY_PRESET_PREVIEW, &parameters), TSNC_OK);
    parameters.iterationCount = 0;
    parameters.window         = 1;

    size_t bundleDataSize = 0;
    ASSERT_EQ(tsncCompressGetCompressedBundleDataSize(&parameters, &firstOrder, &bundleDataSize), TSNC_OK);
    void* firstBundleData  = malloc(bundleDataSize);
    void* secondBundleData = malloc(bundleDataSize);
    ASSERT_NE(firstBundleData, nullptr);
    ASSERT_NE(secondBundleData, nullptr);

    TsncContextParameters contextParameters{m_device, malloc, free};
    TsncCompressContext   firstContext  = {};
    TsncCompressContext   secondContext = {};
    TsncTextureBundle     firstBundle   = {};
    TsncTextureBundle     secondBundle  = {};

    ASSERT_EQ(tsncCompressContextCreate(&contextParameters, &firstContext), TSNC_OK);
    ASSERT_EQ(tsncCompress(&firstContext, &parameters, &firstOrder, firstBundleData, bundleDataSize, &firstBundle), TSNC_OK);
    ASSERT_EQ(tsncCompressContextDestroy(&firstContext), TSNC_OK);

    ASSERT_EQ(tsncCompressContextCreate(&contextParameters, &secondContext), TSNC_OK);
    ASSERT_EQ(tsncCompress(&secondContext, &parameters, &secondOrder, secondBundleData, bundleDataSize, &secondBundle), TSNC_OK);
    ASSERT_EQ(tsncCompressContextDestroy(&secondContext), TSNC_OK);

    uint64_t firstHash  = 0;
    uint64_t secondHash = 0;
    ASSERT_EQ(tsncTextureBundleGetHash(&firstBundle, &firstHash), TSNC_OK);
    ASSERT_EQ(tsncTextureBundleGetHash(&secondBundle, &secondHash), TSNC_OK);
    EXPECT_NE(firstHash, secondHash);

    free(secondBundleData);
    free(firstBundleData);
}

TEST_F(TestTsncCompress, CompressionRequiresSixToTwelveChannels)
{
    TsncCompressParameters parameters;
    ASSERT_EQ(tsncCompressGetOptionsForPreset(TSNC_COMPRESS_QUALITY_PRESET_PREVIEW, &parameters), TSNC_OK);

    TsncCompressTextureCollection inputTextures = {};
    for (uint32_t textureIndex = 0; textureIndex < TSNC_COMPRESS_MAX_TEXTURES; ++textureIndex)
    {
        const TsncTestData& testData = m_testDataPrefilter[textureIndex % m_inputPathCount];
        ASSERT_NE(testData.m_imageData, nullptr);

        TsncCompressTexture* texture      = &inputTextures.textures[textureIndex];
        texture->data                     = testData.m_imageData;
        texture->dataSize                 = (size_t)testData.m_imageWidth * testData.m_imageHeight * TSNC_MAX_CHANNELS_PER_TEXTURE;
        texture->description.dimensions   = TSNC_COMPRESS_TEXTURE_DIMENSIONS_2D;
        texture->description.width        = testData.m_imageWidth;
        texture->description.height       = testData.m_imageHeight;
        texture->description.mipLevels    = 1;
        texture->description.channelCount = TSNC_MAX_CHANNELS_PER_TEXTURE;
        texture->description.format       = TSNC_TEXTURE_FORMAT_UNCOMPRESSED;
        texture->description.valueFormat  = TSNC_VALUE_FORMAT_UINT8;
    }

    size_t bundleDataSize = 0;

    inputTextures.textureCount = 1;
    EXPECT_EQ(tsncCompressGetCompressedBundleDataSize(&parameters, &inputTextures, &bundleDataSize), TSNC_ERROR_INVALID_ARGUMENT);

    inputTextures.textureCount                         = 2;
    inputTextures.textures[0].description.channelCount = 2;
    inputTextures.textures[1].description.channelCount = 3;
    EXPECT_EQ(tsncCompressGetCompressedBundleDataSize(&parameters, &inputTextures, &bundleDataSize), TSNC_ERROR_INVALID_ARGUMENT);

    inputTextures.textures[1].description.channelCount = 4;
    EXPECT_EQ(tsncCompressGetCompressedBundleDataSize(&parameters, &inputTextures, &bundleDataSize), TSNC_OK);

    inputTextures.textures[0].description.channelCount = 0;
    EXPECT_EQ(tsncCompressGetCompressedBundleDataSize(&parameters, &inputTextures, &bundleDataSize), TSNC_ERROR_INVALID_ARGUMENT);
    inputTextures.textures[0].description.channelCount = 2;

    inputTextures.textures[0].description.channelCount = TSNC_COMPRESSION_MAX_CHANNELS_PER_INPUT_IMAGE + 1;
    EXPECT_EQ(tsncCompressGetCompressedBundleDataSize(&parameters, &inputTextures, &bundleDataSize), TSNC_ERROR_INVALID_ARGUMENT);
    inputTextures.textures[0].description.channelCount = 2;

    inputTextures.textures[1].description.width++;
    EXPECT_EQ(tsncCompressGetCompressedBundleDataSize(&parameters, &inputTextures, &bundleDataSize), TSNC_ERROR_INVALID_ARGUMENT);
    inputTextures.textures[1].description.width--;

    inputTextures.textures[1].description.mipLevels++;
    EXPECT_EQ(tsncCompressGetCompressedBundleDataSize(&parameters, &inputTextures, &bundleDataSize), TSNC_ERROR_INVALID_ARGUMENT);
    inputTextures.textures[1].description.mipLevels--;

    inputTextures.textures[1].description.valueFormat = TSNC_VALUE_FORMAT_FLOAT16;
    EXPECT_EQ(tsncCompressGetCompressedBundleDataSize(&parameters, &inputTextures, &bundleDataSize), TSNC_ERROR_INVALID_ARGUMENT);
    inputTextures.textures[1].description.valueFormat = TSNC_VALUE_FORMAT_UINT8;

    TsncContextParameters contextParameters{m_device, malloc, free};
    TsncCompressContext   context = {};
    ASSERT_EQ(tsncCompressContextCreate(&contextParameters, &context), TSNC_OK);

    const void* validData          = inputTextures.textures[0].data;
    inputTextures.textures[0].data = NULL;
    EXPECT_EQ(tsncCompressSessionBegin(&context, &parameters, &inputTextures, TSNC_COMPRESS_SESSION_TELEMETRY_DISABLED), TSNC_ERROR_NULL_POINTER);
    inputTextures.textures[0].data = validData;

    const size_t validDataSize         = inputTextures.textures[0].dataSize;
    inputTextures.textures[0].dataSize = 1;
    EXPECT_EQ(tsncCompressSessionBegin(&context, &parameters, &inputTextures, TSNC_COMPRESS_SESSION_TELEMETRY_DISABLED), TSNC_ERROR_NOT_ENOUGH_MEMORY);
    inputTextures.textures[0].dataSize = validDataSize;
    EXPECT_EQ(tsncCompressContextDestroy(&context), TSNC_OK);

    inputTextures.textureCount = 5;
    for (uint32_t textureIndex = 0; textureIndex < inputTextures.textureCount; ++textureIndex)
        inputTextures.textures[textureIndex].description.channelCount = 3;
    EXPECT_EQ(tsncCompressGetCompressedBundleDataSize(&parameters, &inputTextures, &bundleDataSize), TSNC_ERROR_INVALID_ARGUMENT);

    inputTextures.textureCount = TSNC_COMPRESSION_MAX_INPUT_IMAGES;
    for (uint32_t textureIndex = 0; textureIndex < inputTextures.textureCount; ++textureIndex)
        inputTextures.textures[textureIndex].description.channelCount = 1;
    EXPECT_EQ(tsncCompressGetCompressedBundleDataSize(&parameters, &inputTextures, &bundleDataSize), TSNC_OK);

    inputTextures.textureCount = TSNC_COMPRESSION_MAX_INPUT_IMAGES + 1;
    EXPECT_EQ(tsncCompressGetCompressedBundleDataSize(&parameters, &inputTextures, &bundleDataSize), TSNC_ERROR_INVALID_ARGUMENT);
}

// One entry per (depth, output count, activation function) combination the backward pass PSO table must cover.
struct TsncBackwardPsoPermutation
{
    uint32_t                depth;
    uint32_t                textureCount;
    TsncActiviationFunction activationFunction;
};

static const TsncBackwardPsoPermutation s_backwardPsoPermutations[] = {
    {16, 2, TSNC_ACTIVATION_FUNCTION_RELU}, {16, 2, TSNC_ACTIVATION_FUNCTION_SILU}, {16, 2, TSNC_ACTIVATION_FUNCTION_GELU}, {16, 3, TSNC_ACTIVATION_FUNCTION_RELU},
    {16, 3, TSNC_ACTIVATION_FUNCTION_SILU}, {16, 3, TSNC_ACTIVATION_FUNCTION_GELU}, {16, 4, TSNC_ACTIVATION_FUNCTION_RELU}, {16, 4, TSNC_ACTIVATION_FUNCTION_SILU},
    {16, 4, TSNC_ACTIVATION_FUNCTION_GELU}, {32, 2, TSNC_ACTIVATION_FUNCTION_RELU}, {32, 2, TSNC_ACTIVATION_FUNCTION_SILU}, {32, 2, TSNC_ACTIVATION_FUNCTION_GELU},
    {32, 3, TSNC_ACTIVATION_FUNCTION_RELU}, {32, 3, TSNC_ACTIVATION_FUNCTION_SILU}, {32, 3, TSNC_ACTIVATION_FUNCTION_GELU}, {32, 4, TSNC_ACTIVATION_FUNCTION_RELU},
    {32, 4, TSNC_ACTIVATION_FUNCTION_SILU}, {32, 4, TSNC_ACTIVATION_FUNCTION_GELU}, {64, 2, TSNC_ACTIVATION_FUNCTION_RELU}, {64, 2, TSNC_ACTIVATION_FUNCTION_SILU},
    {64, 2, TSNC_ACTIVATION_FUNCTION_GELU}, {64, 3, TSNC_ACTIVATION_FUNCTION_RELU}, {64, 3, TSNC_ACTIVATION_FUNCTION_SILU}, {64, 3, TSNC_ACTIVATION_FUNCTION_GELU},
    {64, 4, TSNC_ACTIVATION_FUNCTION_RELU}, {64, 4, TSNC_ACTIVATION_FUNCTION_SILU}, {64, 4, TSNC_ACTIVATION_FUNCTION_GELU},
};

class TestTsncCompressBackwardPsoPermutation
    : public TestTsncCompress
    , public ::testing::WithParamInterface<TsncBackwardPsoPermutation>
{
};

// Exercises every row of the backward pass PSO permutation table so a mis-ordered entry fails here instead of silently
// compiling the wrong shader for a caller's depth/output/activation combination.
TEST_P(TestTsncCompressBackwardPsoPermutation, TrainsWithFiniteGradients)
{
    const TsncBackwardPsoPermutation param = GetParam();

    TsncCompressParameters parameters;
    ASSERT_EQ(tsncCompressGetOptionsForPreset(TSNC_COMPRESS_QUALITY_PRESET_PREVIEW, &parameters), TSNC_OK);
    parameters.depth              = param.depth;
    parameters.activationFunction = param.activationFunction;
    parameters.iterationCount     = 1;
    parameters.window             = 16;

    TsncCompressTextureCollection inputTextures = {};
    for (uint32_t textureIndex = 0; textureIndex < param.textureCount; ++textureIndex)
    {
        const TsncTestData& testData = m_testDataPrefilter[textureIndex % m_inputPathCount];
        ASSERT_NE(testData.m_imageData, nullptr);

        TsncCompressTexture* texture      = &inputTextures.textures[textureIndex];
        texture->data                     = testData.m_imageData;
        texture->dataSize                 = (size_t)testData.m_imageWidth * testData.m_imageHeight * TSNC_MAX_CHANNELS_PER_TEXTURE;
        texture->description.dimensions   = TSNC_COMPRESS_TEXTURE_DIMENSIONS_2D;
        texture->description.width        = testData.m_imageWidth;
        texture->description.height       = testData.m_imageHeight;
        texture->description.mipLevels    = 1;
        texture->description.channelCount = TSNC_MAX_CHANNELS_PER_TEXTURE;
        texture->description.format       = TSNC_TEXTURE_FORMAT_UNCOMPRESSED;
        texture->description.valueFormat  = TSNC_VALUE_FORMAT_UINT8;
    }
    inputTextures.textureCount = param.textureCount;

    TsncContextParameters contextParameters{m_device, malloc, free};
    TsncCompressContext   context = {};
    ASSERT_EQ(tsncCompressContextCreate(&contextParameters, &context), TSNC_OK);
    ASSERT_EQ(tsncCompressSessionBegin(&context, &parameters, &inputTextures, TSNC_COMPRESS_SESSION_TELEMETRY_ENABLED), TSNC_OK);

    TsncCompressSessionStatus status = {};
    ASSERT_EQ(tsncCompressSessionRunIterations(&context, 1, &status), TSNC_OK);
    EXPECT_EQ(status.completedIterationCount, 1u);

    TsncCompressTelemetryLayout telemetryLayout = {};
    ASSERT_EQ(tsncCompressSessionGetTelemetryLayout(&context, &telemetryLayout), TSNC_OK);
    ASSERT_GT(telemetryLayout.valueCount, 0);

    TsncCompressTelemetryValue* telemetryValues = (TsncCompressTelemetryValue*)malloc((size_t)telemetryLayout.valueCount * sizeof(TsncCompressTelemetryValue));
    ASSERT_NE(telemetryValues, nullptr);

    TsncCompressTelemetryCheckpoint telemetryCheckpoint = {};
    ASSERT_EQ(tsncCompressSessionReadTelemetry(&context, telemetryValues, telemetryLayout.valueCount, &telemetryCheckpoint), TSNC_OK);

    bool foundNonZeroGradient = false;
    for (uint32_t valueIndex = 0; valueIndex < telemetryLayout.valueCount; ++valueIndex)
    {
        const TsncCompressTelemetryValue* value = &telemetryValues[valueIndex];
        EXPECT_TRUE(isfinite(value->value));
        EXPECT_TRUE(isfinite(value->gradient));
        EXPECT_TRUE(isfinite(value->firstMoment));
        EXPECT_TRUE(isfinite(value->secondMoment));
        EXPECT_TRUE(isfinite(value->delta));
        foundNonZeroGradient = foundNonZeroGradient || value->gradient != 0.0f;
    }
    EXPECT_TRUE(foundNonZeroGradient);
    free(telemetryValues);

    size_t bundleDataSize = 0;
    ASSERT_EQ(tsncCompressGetCompressedBundleDataSize(&parameters, &inputTextures, &bundleDataSize), TSNC_OK);
    void* bundleData = malloc(bundleDataSize);
    ASSERT_NE(bundleData, nullptr);

    TsncTextureBundle bundle = {};
    ASSERT_EQ(tsncCompressSessionFinish(&context, bundleData, bundleDataSize, &bundle), TSNC_OK);

    uint32_t layerCount = 0;
    ASSERT_EQ(tsncTextureBundleGetNetworkLayerCount(&bundle, &layerCount), TSNC_OK);
    ASSERT_GT(layerCount, 0);

    TsncNetworkLayer* firstLayer = nullptr;
    ASSERT_EQ(tsncTextureBundleGetNetworkLayerAtIndex(&bundle, 0, &firstLayer), TSNC_OK);
    uint32_t firstLayerOutputCount = 0;
    ASSERT_EQ(tsncNetworkLayerGetOutputCount(firstLayer, &firstLayerOutputCount), TSNC_OK);
    EXPECT_EQ(firstLayerOutputCount, param.depth);

    TsncNetworkLayer* outputLayer = nullptr;
    ASSERT_EQ(tsncTextureBundleGetNetworkLayerAtIndex(&bundle, layerCount - 1, &outputLayer), TSNC_OK);
    uint32_t outputCount = 0;
    ASSERT_EQ(tsncNetworkLayerGetOutputCount(outputLayer, &outputCount), TSNC_OK);
    EXPECT_EQ(outputCount, param.textureCount * TSNC_MAX_CHANNELS_PER_TEXTURE);

    uint32_t outputTextureCount = 0;
    ASSERT_EQ(tsncTextureBundleGetOutputTextureCount(&bundle, &outputTextureCount), TSNC_OK);
    EXPECT_EQ(outputTextureCount, param.textureCount);

    TsncActiviationFunction bundleActivationFunction = TSNC_ACTIVATION_FUNCTION_RELU;
    ASSERT_EQ(tsncTextureBundleGetActivationFunction(&bundle, &bundleActivationFunction), TSNC_OK);
    EXPECT_EQ(bundleActivationFunction, param.activationFunction);

    EXPECT_EQ(tsncCompressContextDestroy(&context), TSNC_OK);
    free(bundleData);
}

// Builds a readable test name such as "Depth16_Textures3_Relu" instead of a raw struct byte dump.
static std::string backwardPsoPermutationName(const ::testing::TestParamInfo<TsncBackwardPsoPermutation>& info)
{
    const char* activationName = "Unknown";
    switch (info.param.activationFunction)
    {
    case TSNC_ACTIVATION_FUNCTION_RELU:
        activationName = "Relu";
        break;
    case TSNC_ACTIVATION_FUNCTION_SILU:
        activationName = "Silu";
        break;
    case TSNC_ACTIVATION_FUNCTION_GELU:
        activationName = "Gelu";
        break;
    default:
        break;
    }

    char name[64];
    snprintf(name, sizeof(name), "Depth%u_Textures%u_%s", info.param.depth, info.param.textureCount, activationName);
    return name;
}

INSTANTIATE_TEST_SUITE_P(BackwardPsoPermutations, TestTsncCompressBackwardPsoPermutation, ::testing::ValuesIn(s_backwardPsoPermutations), backwardPsoPermutationName);

TEST_F(TestTsncCompress, LatentInitializationWithMipChainIsDeterministic)
{
    const uint32_t width     = 32;
    const uint32_t height    = 32;
    const uint32_t mipCount  = tsncTextureGetMaximumMipLevelsForResolution(width, height);
    const size_t   dataSize  = (size_t)tsncTextureGetPixelCount(width, height, mipCount) * TSNC_MAX_CHANNELS_PER_TEXTURE;
    uint8_t*       imageData = (uint8_t*)calloc(dataSize, 1);
    ASSERT_NE(imageData, nullptr);

    TsncCompressTextureCollection inputTextures = {};
    for (uint32_t textureIndex = 0; textureIndex < m_inputPathCount; ++textureIndex)
    {
        TsncCompressTexture* texture      = &inputTextures.textures[textureIndex];
        texture->data                     = imageData;
        texture->dataSize                 = dataSize;
        texture->description.dimensions   = TSNC_COMPRESS_TEXTURE_DIMENSIONS_2D;
        texture->description.width        = width;
        texture->description.height       = height;
        texture->description.mipLevels    = mipCount;
        texture->description.channelCount = TSNC_MAX_CHANNELS_PER_TEXTURE;
        texture->description.format       = TSNC_TEXTURE_FORMAT_UNCOMPRESSED;
        texture->description.valueFormat  = TSNC_VALUE_FORMAT_UINT8;
        inputTextures.textureCount++;
    }

    TsncCompressParameters parameters;
    ASSERT_EQ(tsncCompressGetOptionsForPreset(TSNC_COMPRESS_QUALITY_PRESET_PREVIEW, &parameters), TSNC_OK);
    parameters.iterationCount = 0;
    parameters.window         = 1;

    size_t bundleDataSize = 0;
    ASSERT_EQ(tsncCompressGetCompressedBundleDataSize(&parameters, &inputTextures, &bundleDataSize), TSNC_OK);
    void* firstBundleData  = malloc(bundleDataSize);
    void* secondBundleData = malloc(bundleDataSize);
    ASSERT_NE(firstBundleData, nullptr);
    ASSERT_NE(secondBundleData, nullptr);

    TsncContextParameters contextParameters{m_device, malloc, free};
    TsncCompressContext   firstContext  = {};
    TsncCompressContext   secondContext = {};
    TsncTextureBundle     firstBundle   = {};
    TsncTextureBundle     secondBundle  = {};

    ASSERT_EQ(tsncCompressContextCreate(&contextParameters, &firstContext), TSNC_OK);
    ASSERT_EQ(tsncCompress(&firstContext, &parameters, &inputTextures, firstBundleData, bundleDataSize, &firstBundle), TSNC_OK);
    ASSERT_EQ(tsncCompressContextDestroy(&firstContext), TSNC_OK);

    ASSERT_EQ(tsncCompressContextCreate(&contextParameters, &secondContext), TSNC_OK);
    ASSERT_EQ(tsncCompress(&secondContext, &parameters, &inputTextures, secondBundleData, bundleDataSize, &secondBundle), TSNC_OK);
    ASSERT_EQ(tsncCompressContextDestroy(&secondContext), TSNC_OK);

    size_t firstSerializedSize  = 0;
    size_t secondSerializedSize = 0;
    ASSERT_EQ(tsncTextureBundleGetBufferSize(&firstBundle, &firstSerializedSize), TSNC_OK);
    ASSERT_EQ(tsncTextureBundleGetBufferSize(&secondBundle, &secondSerializedSize), TSNC_OK);
    ASSERT_EQ(firstSerializedSize, secondSerializedSize);

    void* firstSerialized  = malloc(firstSerializedSize);
    void* secondSerialized = malloc(secondSerializedSize);
    ASSERT_NE(firstSerialized, nullptr);
    ASSERT_NE(secondSerialized, nullptr);
    ASSERT_EQ(tsncTextureBundleSerializeToBuffer(&firstBundle, firstSerialized, firstSerializedSize), TSNC_OK);
    ASSERT_EQ(tsncTextureBundleSerializeToBuffer(&secondBundle, secondSerialized, secondSerializedSize), TSNC_OK);
    EXPECT_EQ(memcmp(firstSerialized, secondSerialized, firstSerializedSize), 0);

    free(secondSerialized);
    free(firstSerialized);
    free(secondBundleData);
    free(firstBundleData);
    free(imageData);
}

TEST_F(TestTsncCompress, CompressionSessionCheckpointMatchesFinalOutput)
{
    TsncCompressParameters parameters;
    ASSERT_EQ(tsncCompressGetOptionsForPreset(TSNC_COMPRESS_QUALITY_PRESET_PREVIEW, &parameters), TSNC_OK);
    parameters.iterationCount = 3;
    parameters.window         = 32;

    TsncCompressTextureCollection inputTextures = {};
    for (uint32_t currentInputImageIndex = 0; currentInputImageIndex < m_inputPathCount; ++currentInputImageIndex)
    {
        const TsncTestData& testData = m_testDataPrefilter[currentInputImageIndex];
        ASSERT_NE(testData.m_imageData, nullptr);

        TsncCompressTexture& texture     = inputTextures.textures[currentInputImageIndex];
        texture.data                     = testData.m_imageData;
        texture.dataSize                 = (size_t)testData.m_imageWidth * testData.m_imageHeight * TSNC_MAX_CHANNELS_PER_TEXTURE;
        texture.description.dimensions   = TSNC_COMPRESS_TEXTURE_DIMENSIONS_2D;
        texture.description.width        = testData.m_imageWidth;
        texture.description.height       = testData.m_imageHeight;
        texture.description.mipLevels    = 1;
        texture.description.channelCount = TSNC_MAX_CHANNELS_PER_TEXTURE;
        texture.description.format       = TSNC_TEXTURE_FORMAT_UNCOMPRESSED;
        texture.description.valueFormat  = TSNC_VALUE_FORMAT_UINT8;
        inputTextures.textureCount++;
    }

    size_t bundleDataSize = 0;
    ASSERT_EQ(tsncCompressGetCompressedBundleDataSize(&parameters, &inputTextures, &bundleDataSize), TSNC_OK);
    ASSERT_GT(bundleDataSize, 0);

    TsncContextParameters       contextParameters{m_device, malloc, free};
    TsncCompressContext         sessionContext            = {};
    TsncTextureBundle           intermediateBundle        = {};
    TsncTextureBundle           completedCheckpointBundle = {};
    TsncTextureBundle           finalBundle               = {};
    void*                       intermediateBundleData    = malloc(bundleDataSize);
    void*                       completedCheckpointData   = malloc(bundleDataSize);
    void*                       finalBundleData           = malloc(bundleDataSize);
    TsncCompressSessionStatus   status                    = {};
    TsncCompressTelemetryLayout telemetryLayout           = {};
    ASSERT_NE(intermediateBundleData, nullptr);
    ASSERT_NE(completedCheckpointData, nullptr);
    ASSERT_NE(finalBundleData, nullptr);

    ASSERT_EQ(tsncCompressContextCreate(&contextParameters, &sessionContext), TSNC_OK);
    ASSERT_EQ(tsncCompressSessionGetStatus(&sessionContext, &status), TSNC_OK);
    EXPECT_EQ(status.state, TSNC_COMPRESS_SESSION_STATE_IDLE);
    EXPECT_EQ(tsncCompressSessionRunIterations(&sessionContext, 1, &status), TSNC_ERROR_NOT_INITIALIZED);
    EXPECT_EQ(tsncCompressSessionCreateCheckpoint(&sessionContext, intermediateBundleData, bundleDataSize, &intermediateBundle), TSNC_ERROR_NOT_INITIALIZED);
    EXPECT_EQ(tsncCompressSessionFinish(&sessionContext, finalBundleData, bundleDataSize, &finalBundle), TSNC_ERROR_NOT_INITIALIZED);
    EXPECT_EQ(tsncCompressSessionBegin(&sessionContext, &parameters, &inputTextures, (TsncCompressSessionTelemetryMode)-1), TSNC_ERROR_INVALID_ARGUMENT);

    ASSERT_EQ(tsncCompressSessionBegin(&sessionContext, &parameters, &inputTextures, TSNC_COMPRESS_SESSION_TELEMETRY_ENABLED), TSNC_OK);
    EXPECT_EQ(tsncCompressSessionBegin(&sessionContext, &parameters, &inputTextures, TSNC_COMPRESS_SESSION_TELEMETRY_ENABLED), TSNC_ERROR_CONTEXT_IN_USE);
    ASSERT_EQ(tsncCompressSessionGetStatus(&sessionContext, &status), TSNC_OK);
    EXPECT_EQ(status.state, TSNC_COMPRESS_SESSION_STATE_READY);
    EXPECT_EQ(status.completedIterationCount, 0);
    EXPECT_EQ(status.totalIterationCount, parameters.iterationCount);
    EXPECT_EQ(tsncCompressSessionRunIterations(&sessionContext, 0, &status), TSNC_ERROR_INVALID_ARGUMENT);
    EXPECT_EQ(tsncCompressSessionCreateCheckpoint(&sessionContext, intermediateBundleData, bundleDataSize, &intermediateBundle), TSNC_ERROR_INVALID_ARGUMENT);
    ASSERT_EQ(tsncCompressSessionGetTelemetryLayout(&sessionContext, &telemetryLayout), TSNC_OK);
    EXPECT_EQ(telemetryLayout.mlpLayerCount, TSNC_TEXTURE_BUNDLE_MAX_LAYERS);
    EXPECT_EQ(telemetryLayout.latentCount, TSNC_TEXTURE_BUNDLE_MAX_LATENTS);
    EXPECT_EQ(telemetryLayout.mlpLayers[2].outputCount, 9);
    EXPECT_GT(telemetryLayout.valueCount, 0);

    TsncCompressTelemetryValue* telemetryValues = (TsncCompressTelemetryValue*)malloc((size_t)telemetryLayout.valueCount * sizeof(TsncCompressTelemetryValue));
    ASSERT_NE(telemetryValues, nullptr);
    TsncCompressTelemetryCheckpoint telemetryCheckpoint = {};
    EXPECT_EQ(tsncCompressSessionReadTelemetry(&sessionContext, telemetryValues, telemetryLayout.valueCount, &telemetryCheckpoint), TSNC_ERROR_NOT_INITIALIZED);

    ASSERT_EQ(tsncCompressSessionRunIterations(&sessionContext, 1, &status), TSNC_OK);
    EXPECT_EQ(status.state, TSNC_COMPRESS_SESSION_STATE_READY);
    EXPECT_EQ(status.completedIterationCount, 1);
    ASSERT_EQ(tsncCompressSessionCreateCheckpoint(&sessionContext, intermediateBundleData, bundleDataSize, &intermediateBundle), TSNC_OK);
    EXPECT_EQ(tsncCompressSessionReadTelemetry(&sessionContext, telemetryValues, telemetryLayout.valueCount - 1, &telemetryCheckpoint), TSNC_ERROR_NOT_ENOUGH_MEMORY);
    ASSERT_EQ(tsncCompressSessionReadTelemetry(&sessionContext, telemetryValues, telemetryLayout.valueCount, &telemetryCheckpoint), TSNC_OK);
    EXPECT_EQ(telemetryCheckpoint.completedIterationCount, 1);
    EXPECT_EQ(telemetryCheckpoint.valueCount, telemetryLayout.valueCount);

    bool     foundNonZeroGradient = false;
    bool     foundNonZeroDelta    = false;
    uint32_t validatedDeltaCount  = 0;
    for (uint32_t valueIndex = 0; valueIndex < telemetryLayout.valueCount; ++valueIndex)
    {
        const TsncCompressTelemetryValue* value = &telemetryValues[valueIndex];
        EXPECT_TRUE(isfinite(value->value));
        EXPECT_TRUE(isfinite(value->gradient));
        EXPECT_TRUE(isfinite(value->firstMoment));
        EXPECT_TRUE(isfinite(value->secondMoment));
        EXPECT_TRUE(isfinite(value->delta));
        EXPECT_GE(value->secondMoment, 0.0f);

        if (value->secondMoment > 1.0e-20f)
        {
            const float learningRate = valueIndex < telemetryLayout.latents[0].values.firstValueIndex ? telemetryCheckpoint.currentLearningRateForMlp : telemetryCheckpoint.currentLearningRateForLatent;
            const float expectedDelta = -learningRate * ((value->firstMoment / 0.1f) / (sqrtf(value->secondMoment / 0.001f) + 1.0e-8f));
            EXPECT_NEAR(value->delta, expectedDelta, 1.0e-6f) << "Telemetry value " << valueIndex;
            validatedDeltaCount++;
        }
        foundNonZeroGradient = foundNonZeroGradient || value->gradient != 0.0f;
        foundNonZeroDelta    = foundNonZeroDelta || value->delta != 0.0f;
    }
    EXPECT_TRUE(foundNonZeroGradient);
    EXPECT_TRUE(foundNonZeroDelta);
    EXPECT_GT(validatedDeltaCount, 0);
    EXPECT_EQ(tsncCompressSessionFinish(&sessionContext, finalBundleData, bundleDataSize, &finalBundle), TSNC_ERROR_INVALID_ARGUMENT);

    ASSERT_EQ(tsncCompressSessionRunIterations(&sessionContext, 10, &status), TSNC_OK);
    EXPECT_EQ(status.state, TSNC_COMPRESS_SESSION_STATE_COMPLETE);
    EXPECT_EQ(status.completedIterationCount, parameters.iterationCount);
    ASSERT_EQ(tsncCompressSessionReadTelemetry(&sessionContext, telemetryValues, telemetryLayout.valueCount, &telemetryCheckpoint), TSNC_OK);
    EXPECT_EQ(telemetryCheckpoint.completedIterationCount, parameters.iterationCount);
    ASSERT_EQ(tsncCompressSessionCreateCheckpoint(&sessionContext, completedCheckpointData, bundleDataSize, &completedCheckpointBundle), TSNC_OK);
    ASSERT_EQ(tsncCompressSessionFinish(&sessionContext, finalBundleData, bundleDataSize, &finalBundle), TSNC_OK);

    ASSERT_EQ(tsncCompressSessionGetStatus(&sessionContext, &status), TSNC_OK);
    EXPECT_EQ(status.state, TSNC_COMPRESS_SESSION_STATE_IDLE);

    size_t completedSerializedSize = 0;
    size_t finalSerializedSize     = 0;
    ASSERT_EQ(tsncTextureBundleGetBufferSize(&completedCheckpointBundle, &completedSerializedSize), TSNC_OK);
    ASSERT_EQ(tsncTextureBundleGetBufferSize(&finalBundle, &finalSerializedSize), TSNC_OK);
    ASSERT_EQ(completedSerializedSize, finalSerializedSize);

    uint8_t* completedSerialized = (uint8_t*)malloc(completedSerializedSize);
    uint8_t* finalSerialized     = (uint8_t*)malloc(finalSerializedSize);
    ASSERT_NE(completedSerialized, nullptr);
    ASSERT_NE(finalSerialized, nullptr);
    ASSERT_EQ(tsncTextureBundleSerializeToBuffer(&completedCheckpointBundle, completedSerialized, completedSerializedSize), TSNC_OK);
    ASSERT_EQ(tsncTextureBundleSerializeToBuffer(&finalBundle, finalSerialized, finalSerializedSize), TSNC_OK);
    EXPECT_EQ(memcmp(completedSerialized, finalSerialized, finalSerializedSize), 0);

    ASSERT_EQ(tsncCompressSessionBegin(&sessionContext, &parameters, &inputTextures, TSNC_COMPRESS_SESSION_TELEMETRY_ENABLED), TSNC_OK);
    ASSERT_EQ(tsncCompressSessionCancel(&sessionContext), TSNC_OK);
    ASSERT_EQ(tsncCompressSessionGetStatus(&sessionContext, &status), TSNC_OK);
    EXPECT_EQ(status.state, TSNC_COMPRESS_SESSION_STATE_IDLE);
    EXPECT_EQ(tsncCompressSessionCancel(&sessionContext), TSNC_OK);

    ASSERT_EQ(tsncCompressContextDestroy(&sessionContext), TSNC_OK);
    free(finalSerialized);
    free(completedSerialized);
    free(telemetryValues);
    free(finalBundleData);
    free(completedCheckpointData);
    free(intermediateBundleData);
}

TEST_F(TestTsncCompress, CompressionSessionGeluOutputMatchesDefaultQuality)
{
    TsncCompressParameters parameters;
    ASSERT_EQ(tsncCompressGetOptionsForPreset(TSNC_COMPRESS_QUALITY_PRESET_PREVIEW, &parameters), TSNC_OK);
    parameters.depth              = 16;
    parameters.activationFunction = TSNC_ACTIVATION_FUNCTION_GELU;
    parameters.iterationCount     = 100;
    parameters.window             = 64;

    TsncCompressTextureCollection inputTextures = {};
    for (uint32_t imageIndex = 0; imageIndex < TSNC_COMPRESSION_MAX_OUTPUT_IMAGES; ++imageIndex)
    {
        const TsncTestData& testData = m_testDataPrefilter[imageIndex % m_inputPathCount];
        ASSERT_NE(testData.m_imageData, nullptr);
        TsncCompressTexture* texture      = &inputTextures.textures[imageIndex];
        texture->data                     = testData.m_imageData;
        texture->dataSize                 = (size_t)testData.m_imageWidth * testData.m_imageHeight * TSNC_MAX_CHANNELS_PER_TEXTURE;
        texture->description.dimensions   = TSNC_COMPRESS_TEXTURE_DIMENSIONS_2D;
        texture->description.width        = testData.m_imageWidth;
        texture->description.height       = testData.m_imageHeight;
        texture->description.mipLevels    = 1;
        texture->description.channelCount = TSNC_MAX_CHANNELS_PER_TEXTURE;
        texture->description.format       = TSNC_TEXTURE_FORMAT_UNCOMPRESSED;
        texture->description.valueFormat  = TSNC_VALUE_FORMAT_UINT8;
        inputTextures.textureCount++;
    }

    size_t bundleDataSize = 0;
    ASSERT_EQ(tsncCompressGetCompressedBundleDataSize(&parameters, &inputTextures, &bundleDataSize), TSNC_OK);
    void* defaultBundleData = malloc(bundleDataSize);
    void* sessionBundleData = malloc(bundleDataSize);
    ASSERT_NE(defaultBundleData, nullptr);
    ASSERT_NE(sessionBundleData, nullptr);

    TsncContextParameters contextParameters{m_device, malloc, free};
    TsncCompressContext   defaultContext = {};
    TsncCompressContext   sessionContext = {};
    TsncTextureBundle     defaultBundle  = {};
    TsncTextureBundle     sessionBundle  = {};

    ASSERT_EQ(tsncCompressContextCreate(&contextParameters, &defaultContext), TSNC_OK);
    ASSERT_EQ(tsncCompress(&defaultContext, &parameters, &inputTextures, defaultBundleData, bundleDataSize, &defaultBundle), TSNC_OK);
    ASSERT_EQ(tsncCompressContextDestroy(&defaultContext), TSNC_OK);

    ASSERT_EQ(tsncCompressContextCreate(&contextParameters, &sessionContext), TSNC_OK);
    ASSERT_EQ(tsncCompressSessionBegin(&sessionContext, &parameters, &inputTextures, TSNC_COMPRESS_SESSION_TELEMETRY_DISABLED), TSNC_OK);
    TsncCompressTelemetryLayout telemetryLayout = {};
    EXPECT_EQ(tsncCompressSessionGetTelemetryLayout(&sessionContext, &telemetryLayout), TSNC_ERROR_NOT_INITIALIZED);
    TsncCompressTelemetryValue      telemetryValue      = {};
    TsncCompressTelemetryCheckpoint telemetryCheckpoint = {};
    EXPECT_EQ(tsncCompressSessionReadTelemetry(&sessionContext, &telemetryValue, 1, &telemetryCheckpoint), TSNC_ERROR_NOT_INITIALIZED);
    void* checkpointBundleData = malloc(bundleDataSize);
    ASSERT_NE(checkpointBundleData, nullptr);
    TsncCompressSessionStatus status                 = {};
    double                    previousCheckpointPsnr = 0.0;
    while (status.completedIterationCount < parameters.iterationCount)
    {
        ASSERT_EQ(tsncCompressSessionRunIterations(&sessionContext, 5, &status), TSNC_OK);
        if ((status.completedIterationCount % 25) == 0 && status.completedIterationCount < parameters.iterationCount)
        {
            TsncTextureBundle checkpointBundle = {};
            ASSERT_EQ(tsncCompressSessionCreateCheckpoint(&sessionContext, checkpointBundleData, bundleDataSize, &checkpointBundle), TSNC_OK);

            TsncDecompressionContext checkpointDecompression = {};
            ASSERT_EQ(tsncDecompressCreateContext(&checkpointBundle, &checkpointDecompression), TSNC_OK);
            const size_t    checkpointPixelCount = (size_t)m_testDataPrefilter[0].m_imageWidth * m_testDataPrefilter[0].m_imageHeight;
            TsncColorRgba8* checkpointPixels     = (TsncColorRgba8*)malloc(checkpointPixelCount * sizeof(TsncColorRgba8));
            ASSERT_NE(checkpointPixels, nullptr);
            ASSERT_EQ(tsncDecompressMipLevel(&checkpointDecompression, 0, 0, checkpointPixels, checkpointPixelCount * sizeof(TsncColorRgba8)), TSNC_OK);
            double checkpointSquaredError = 0.0;
            for (size_t pixelIndex = 0; pixelIndex < checkpointPixelCount; ++pixelIndex)
            {
                const uint8_t* checkpointChannels = (const uint8_t*)&checkpointPixels[pixelIndex];
                const uint8_t* sourceChannels     = m_testDataPrefilter[0].m_imageData + pixelIndex * TSNC_MAX_CHANNELS_PER_TEXTURE;
                for (uint32_t channel = 0; channel < 3; ++channel)
                {
                    const int32_t difference = (int32_t)checkpointChannels[channel] - sourceChannels[channel];
                    checkpointSquaredError += (double)difference * difference;
                }
            }
            const double checkpointMse  = checkpointSquaredError / (double)(checkpointPixelCount * 3);
            const double checkpointPsnr = checkpointMse == 0.0 ? 100.0 : 10.0 * log10((255.0 * 255.0) / checkpointMse);
            EXPECT_GT(checkpointPsnr, previousCheckpointPsnr) << "Checkpoint " << status.completedIterationCount;
            previousCheckpointPsnr = checkpointPsnr;
            free(checkpointPixels);
        }
    }
    ASSERT_EQ(tsncCompressSessionFinish(&sessionContext, sessionBundleData, bundleDataSize, &sessionBundle), TSNC_OK);
    ASSERT_EQ(tsncCompressContextDestroy(&sessionContext), TSNC_OK);

    uint32_t defaultLayerCount  = 0;
    uint32_t sessionLayerCount  = 0;
    uint32_t defaultLatentCount = 0;
    uint32_t sessionLatentCount = 0;
    ASSERT_EQ(tsncTextureBundleGetNetworkLayerCount(&defaultBundle, &defaultLayerCount), TSNC_OK);
    ASSERT_EQ(tsncTextureBundleGetNetworkLayerCount(&sessionBundle, &sessionLayerCount), TSNC_OK);
    ASSERT_EQ(tsncTextureBundleGetLatentCount(&defaultBundle, &defaultLatentCount), TSNC_OK);
    ASSERT_EQ(tsncTextureBundleGetLatentCount(&sessionBundle, &sessionLatentCount), TSNC_OK);
    ASSERT_EQ(defaultLayerCount, sessionLayerCount);
    ASSERT_EQ(defaultLatentCount, sessionLatentCount);

    TsncLatentSurface* defaultLatent = nullptr;
    TsncLatentSurface* sessionLatent = nullptr;
    ASSERT_EQ(tsncTextureBundleGetLatentSurfaceAtIndex(&defaultBundle, 0, &defaultLatent), TSNC_OK);
    ASSERT_EQ(tsncTextureBundleGetLatentSurfaceAtIndex(&sessionBundle, 0, &sessionLatent), TSNC_OK);
    uint32_t defaultWidth  = 0;
    uint32_t defaultHeight = 0;
    uint32_t sessionWidth  = 0;
    uint32_t sessionHeight = 0;
    ASSERT_EQ(tsncLatentSurfaceGetWidth(defaultLatent, &defaultWidth), TSNC_OK);
    ASSERT_EQ(tsncLatentSurfaceGetHeight(defaultLatent, &defaultHeight), TSNC_OK);
    ASSERT_EQ(tsncLatentSurfaceGetWidth(sessionLatent, &sessionWidth), TSNC_OK);
    ASSERT_EQ(tsncLatentSurfaceGetHeight(sessionLatent, &sessionHeight), TSNC_OK);
    ASSERT_EQ(defaultWidth, sessionWidth);
    ASSERT_EQ(defaultHeight, sessionHeight);

    TsncDecompressionContext defaultDecompression = {};
    TsncDecompressionContext sessionDecompression = {};
    ASSERT_EQ(tsncDecompressCreateContext(&defaultBundle, &defaultDecompression), TSNC_OK);
    ASSERT_EQ(tsncDecompressCreateContext(&sessionBundle, &sessionDecompression), TSNC_OK);

    const size_t    pixelCount    = (size_t)defaultWidth * defaultHeight;
    const size_t    outputSize    = pixelCount * sizeof(TsncColorRgba8);
    TsncColorRgba8* defaultPixels = (TsncColorRgba8*)malloc(outputSize);
    TsncColorRgba8* sessionPixels = (TsncColorRgba8*)malloc(outputSize);
    ASSERT_NE(defaultPixels, nullptr);
    ASSERT_NE(sessionPixels, nullptr);

    // Repeated encodes measured a minimum default/session output PSNR of 18.63 dB.
    const double minimumPsnr       = 18.0;
    const double minimumSourcePsnr = 17.0;
    for (uint32_t imageIndex = 0; imageIndex < inputTextures.textureCount; ++imageIndex)
    {
        ASSERT_EQ(tsncDecompressMipLevel(&defaultDecompression, imageIndex, 0, defaultPixels, outputSize), TSNC_OK);
        ASSERT_EQ(tsncDecompressMipLevel(&sessionDecompression, imageIndex, 0, sessionPixels, outputSize), TSNC_OK);

        double   squaredError              = 0.0;
        double   defaultSourceSquaredError = 0.0;
        double   sessionSourceSquaredError = 0.0;
        uint32_t maximumError              = 0;
        for (size_t pixelIndex = 0; pixelIndex < pixelCount; ++pixelIndex)
        {
            const uint8_t* defaultChannels = (const uint8_t*)&defaultPixels[pixelIndex];
            const uint8_t* sessionChannels = (const uint8_t*)&sessionPixels[pixelIndex];
            const uint8_t* sourceChannels  = m_testDataPrefilter[imageIndex % m_inputPathCount].m_imageData + pixelIndex * TSNC_MAX_CHANNELS_PER_TEXTURE;
            for (uint32_t channel = 0; channel < 3; ++channel)
            {
                const int32_t  difference         = (int32_t)defaultChannels[channel] - sessionChannels[channel];
                const uint32_t absoluteDifference = (uint32_t)(difference < 0 ? -difference : difference);
                maximumError                      = TSNC_MAX(maximumError, absoluteDifference);
                squaredError += (double)difference * difference;

                const int32_t defaultSourceDifference = (int32_t)defaultChannels[channel] - sourceChannels[channel];
                const int32_t sessionSourceDifference = (int32_t)sessionChannels[channel] - sourceChannels[channel];
                defaultSourceSquaredError += (double)defaultSourceDifference * defaultSourceDifference;
                sessionSourceSquaredError += (double)sessionSourceDifference * sessionSourceDifference;
            }
        }

        const double meanSquaredError  = squaredError / (double)(pixelCount * 3);
        const double psnr              = meanSquaredError == 0.0 ? 100.0 : 10.0 * log10((255.0 * 255.0) / meanSquaredError);
        const double defaultSourceMse  = defaultSourceSquaredError / (double)(pixelCount * 3);
        const double sessionSourceMse  = sessionSourceSquaredError / (double)(pixelCount * 3);
        const double defaultSourcePsnr = defaultSourceMse == 0.0 ? 100.0 : 10.0 * log10((255.0 * 255.0) / defaultSourceMse);
        const double sessionSourcePsnr = sessionSourceMse == 0.0 ? 100.0 : 10.0 * log10((255.0 * 255.0) / sessionSourceMse);
        EXPECT_GT(psnr, minimumPsnr) << "Image " << imageIndex << ", max channel error " << maximumError;
        EXPECT_GT(sessionSourcePsnr, minimumSourcePsnr) << "Image " << imageIndex;
        EXPECT_NEAR(sessionSourcePsnr, defaultSourcePsnr, 1.0) << "Image " << imageIndex;
        if (imageIndex == 0)
            EXPECT_GT(sessionSourcePsnr, previousCheckpointPsnr);
    }

    free(sessionPixels);
    free(defaultPixels);
    free(checkpointBundleData);
    free(sessionBundleData);
    free(defaultBundleData);
}
