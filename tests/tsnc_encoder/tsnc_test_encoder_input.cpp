#include <host/tsnc_shared/tsnc_error.h>
#include <stb_image/stb_image_write.h>
#include <tsnc_encoder_input.h>
#include <windows.h>

#include <gtest/gtest.h>

class EncoderInputTest : public testing::Test
{
protected:
    const char* createImage(int32_t width, int32_t height, int32_t channelCount, uint8_t firstValue)
    {
        if (m_pathCount >= TSNC_ARRAY_ELEMENT_COUNT(m_paths))
            return NULL;

        char temporaryDirectory[MAX_PATH];
        if (!GetTempPathA(TSNC_ARRAY_ELEMENT_COUNT(temporaryDirectory), temporaryDirectory) || !GetTempFileNameA(temporaryDirectory, "tmi", 0, m_paths[m_pathCount]))
            return NULL;

        const size_t dataSize = (size_t)width * height * channelCount;
        uint8_t*     data     = (uint8_t*)malloc(dataSize);
        if (!data)
            return NULL;
        for (size_t byteIndex = 0; byteIndex < dataSize; ++byteIndex)
            data[byteIndex] = (uint8_t)(firstValue + byteIndex);

        const bool written = stbi_write_png(m_paths[m_pathCount], width, height, channelCount, data, width * channelCount) != 0;
        free(data);
        if (!written)
            return NULL;

        return m_paths[m_pathCount++];
    }

    const char* createBmpImage(int32_t width, int32_t height, int32_t channelCount, uint8_t firstValue)
    {
        if (m_pathCount >= TSNC_ARRAY_ELEMENT_COUNT(m_paths))
            return NULL;

        char temporaryDirectory[MAX_PATH];
        if (!GetTempPathA(TSNC_ARRAY_ELEMENT_COUNT(temporaryDirectory), temporaryDirectory) || !GetTempFileNameA(temporaryDirectory, "tmi", 0, m_paths[m_pathCount]))
            return NULL;

        const size_t dataSize = (size_t)width * height * channelCount;
        uint8_t*     data     = (uint8_t*)malloc(dataSize);
        if (!data)
            return NULL;
        for (size_t byteIndex = 0; byteIndex < dataSize; ++byteIndex)
            data[byteIndex] = (uint8_t)(firstValue + byteIndex);

        const bool written = stbi_write_bmp(m_paths[m_pathCount], width, height, channelCount, data) != 0;
        free(data);
        if (!written)
            return NULL;

        return m_paths[m_pathCount++];
    }

    void expectImageBytes(const uint8_t* actual, size_t byteCount, uint8_t firstValue)
    {
        for (size_t byteIndex = 0; byteIndex < byteCount; ++byteIndex)
            EXPECT_EQ(actual[byteIndex], (uint8_t)(firstValue + byteIndex));
    }

    void expectRgbaImageRgbBytes(const uint8_t* actual, size_t pixelCount, uint8_t firstValue)
    {
        for (size_t pixelIndex = 0; pixelIndex < pixelCount; ++pixelIndex)
        {
            for (size_t channelIndex = 0; channelIndex < 3; ++channelIndex)
                EXPECT_EQ(actual[pixelIndex * 3 + channelIndex], (uint8_t)(firstValue + pixelIndex * 4 + channelIndex));
        }
    }

    void TearDown() override
    {
        for (uint32_t pathIndex = 0; pathIndex < m_pathCount; ++pathIndex)
            DeleteFileA(m_paths[pathIndex]);
    }

private:
    char     m_paths[8][MAX_PATH] = {};
    uint32_t m_pathCount          = 0;
};

TEST_F(EncoderInputTest, AcceptsIndexedMipsBeforeBasePaths)
{
    EncoderInputPathSet pathSet = {};
    char                errorMessage[256];

    EXPECT_EQ(encoderInputAddMipPath(&pathSet, 1, 1, "normal-mip1.png", errorMessage, sizeof(errorMessage)), TSNC_OK);
    EXPECT_EQ(encoderInputAddBasePath(&pathSet, "albedo.png", errorMessage, sizeof(errorMessage)), TSNC_OK);
    EXPECT_EQ(encoderInputAddBasePath(&pathSet, "normal.png", errorMessage, sizeof(errorMessage)), TSNC_OK);
    EXPECT_EQ(encoderInputAddMipPath(&pathSet, 0, 1, "albedo-mip1.png", errorMessage, sizeof(errorMessage)), TSNC_OK);
    EXPECT_EQ(encoderInputValidatePathSet(&pathSet, false, errorMessage, sizeof(errorMessage)), TSNC_OK);
    EXPECT_TRUE(encoderInputHasMipPaths(&pathSet));
    EXPECT_EQ(encoderInputGetMipCount(&pathSet, 0), 2U);
    EXPECT_EQ(encoderInputGetMipCount(&pathSet, 1), 2U);
}

TEST_F(EncoderInputTest, RejectsInvalidAndDuplicateMipSlots)
{
    EncoderInputPathSet pathSet = {};
    char                errorMessage[256];

    EXPECT_EQ(encoderInputAddMipPath(&pathSet, -1, 1, "mip.png", errorMessage, sizeof(errorMessage)), TSNC_ERROR_OUT_OF_BOUNDS);
    EXPECT_EQ(encoderInputAddMipPath(&pathSet, 0, 0, "mip.png", errorMessage, sizeof(errorMessage)), TSNC_ERROR_OUT_OF_BOUNDS);
    EXPECT_EQ(encoderInputAddMipPath(&pathSet, 0, TSNC_TEXTURE_MAX_MIP_LEVELS, "mip.png", errorMessage, sizeof(errorMessage)), TSNC_ERROR_OUT_OF_BOUNDS);
    EXPECT_EQ(encoderInputAddMipPath(&pathSet, 0, 1, "mip.png", errorMessage, sizeof(errorMessage)), TSNC_OK);
    EXPECT_EQ(encoderInputAddMipPath(&pathSet, 0, 1, "other.png", errorMessage, sizeof(errorMessage)), TSNC_ERROR_DUPLICATE_COMMAND);
}

TEST(EncoderInputDimensions, RejectsUnsupportedMetadata)
{
    EXPECT_TRUE(encoderInputDimensionsAreSupported(4, 4));
    EXPECT_TRUE(encoderInputDimensionsAreSupported(TSNC_TEXTURE_MAX_WIDTH, TSNC_TEXTURE_MAX_HEIGHT));
    EXPECT_FALSE(encoderInputDimensionsAreSupported(0, 4));
    EXPECT_FALSE(encoderInputDimensionsAreSupported(4, -1));
    EXPECT_FALSE(encoderInputDimensionsAreSupported(TSNC_TEXTURE_MAX_WIDTH + 4, 4));
    EXPECT_FALSE(encoderInputDimensionsAreSupported(6, 4));
}

TEST_F(EncoderInputTest, RejectsMipGapsAndUnknownInputIndexes)
{
    EncoderInputPathSet pathSet = {};
    char                errorMessage[256];

    ASSERT_EQ(encoderInputAddBasePath(&pathSet, "base.png", errorMessage, sizeof(errorMessage)), TSNC_OK);
    ASSERT_EQ(encoderInputAddMipPath(&pathSet, 0, 2, "mip2.png", errorMessage, sizeof(errorMessage)), TSNC_OK);
    EXPECT_EQ(encoderInputValidatePathSet(&pathSet, false, errorMessage, sizeof(errorMessage)), TSNC_ERROR_INVALID_ARGUMENT);
    EXPECT_NE(strstr(errorMessage, "missing mip level 1"), nullptr);

    pathSet = {};
    ASSERT_EQ(encoderInputAddBasePath(&pathSet, "base.png", errorMessage, sizeof(errorMessage)), TSNC_OK);
    ASSERT_EQ(encoderInputAddMipPath(&pathSet, 1, 1, "mip1.png", errorMessage, sizeof(errorMessage)), TSNC_OK);
    EXPECT_EQ(encoderInputValidatePathSet(&pathSet, false, errorMessage, sizeof(errorMessage)), TSNC_ERROR_INVALID_ARGUMENT);
    EXPECT_NE(strstr(errorMessage, "input index 1"), nullptr);
}

TEST_F(EncoderInputTest, RejectsDifferentMipCountsAndGeneratedMipCombination)
{
    EncoderInputPathSet pathSet = {};
    char                errorMessage[256];

    ASSERT_EQ(encoderInputAddBasePath(&pathSet, "albedo.png", errorMessage, sizeof(errorMessage)), TSNC_OK);
    ASSERT_EQ(encoderInputAddBasePath(&pathSet, "normal.png", errorMessage, sizeof(errorMessage)), TSNC_OK);
    ASSERT_EQ(encoderInputAddMipPath(&pathSet, 0, 1, "albedo-mip1.png", errorMessage, sizeof(errorMessage)), TSNC_OK);
    EXPECT_EQ(encoderInputValidatePathSet(&pathSet, false, errorMessage, sizeof(errorMessage)), TSNC_ERROR_INVALID_ARGUMENT);
    EXPECT_NE(strstr(errorMessage, "every input must supply 2"), nullptr);

    ASSERT_EQ(encoderInputAddMipPath(&pathSet, 1, 1, "normal-mip1.png", errorMessage, sizeof(errorMessage)), TSNC_OK);
    EXPECT_EQ(encoderInputValidatePathSet(&pathSet, true, errorMessage, sizeof(errorMessage)), TSNC_ERROR_INVALID_ARGUMENT);
    EXPECT_NE(strstr(errorMessage, "mutually exclusive"), nullptr);
}

TEST_F(EncoderInputTest, LoadsPartialMipChainsInMipOrder)
{
    const char* firstBase  = createImage(4, 4, 3, 1);
    const char* firstMip   = createImage(2, 2, 3, 101);
    const char* secondBase = createImage(4, 4, 4, 17);
    const char* secondMip  = createImage(2, 2, 4, 117);
    ASSERT_NE(firstBase, nullptr);
    ASSERT_NE(firstMip, nullptr);
    ASSERT_NE(secondBase, nullptr);
    ASSERT_NE(secondMip, nullptr);

    EncoderInputPathSet pathSet = {};
    char                errorMessage[512];
    ASSERT_EQ(encoderInputAddBasePath(&pathSet, firstBase, errorMessage, sizeof(errorMessage)), TSNC_OK);
    ASSERT_EQ(encoderInputAddBasePath(&pathSet, secondBase, errorMessage, sizeof(errorMessage)), TSNC_OK);
    ASSERT_EQ(encoderInputAddMipPath(&pathSet, 0, 1, firstMip, errorMessage, sizeof(errorMessage)), TSNC_OK);
    ASSERT_EQ(encoderInputAddMipPath(&pathSet, 1, 1, secondMip, errorMessage, sizeof(errorMessage)), TSNC_OK);

    TsncCompressTextureCollection textures = {};
    uint32_t                      totalChannelCount;
    ASSERT_EQ(encoderInputLoadTextureCollection(&pathSet, &textures, &totalChannelCount, errorMessage, sizeof(errorMessage)), TSNC_OK) << errorMessage;
    ASSERT_EQ(textures.textureCount, 2U);
    EXPECT_EQ(totalChannelCount, 6U);
    EXPECT_EQ(textures.textures[0].description.mipLevels, 2U);
    EXPECT_EQ(textures.textures[0].dataSize, 60U);
    expectImageBytes((const uint8_t*)textures.textures[0].data, 48, 1);
    expectImageBytes((const uint8_t*)textures.textures[0].data + 48, 12, 101);
    EXPECT_EQ(textures.textures[1].description.channelCount, 3U);
    EXPECT_EQ(textures.textures[1].dataSize, 60U);
    expectRgbaImageRgbBytes((const uint8_t*)textures.textures[1].data, 16, 17);
    expectRgbaImageRgbBytes((const uint8_t*)textures.textures[1].data + 48, 4, 117);
    encoderInputReleaseTextureCollection(&textures);
}

TEST_F(EncoderInputTest, ConvertsRgbaPngInputToRgb)
{
    const char* diffuse = createImage(4, 4, 4, 1);
    const char* normal  = createImage(4, 4, 3, 81);
    const char* arm     = createImage(4, 4, 3, 161);
    ASSERT_NE(diffuse, nullptr);
    ASSERT_NE(normal, nullptr);
    ASSERT_NE(arm, nullptr);

    EncoderInputPathSet pathSet = {};
    char                errorMessage[512];
    ASSERT_EQ(encoderInputAddBasePath(&pathSet, diffuse, errorMessage, sizeof(errorMessage)), TSNC_OK);
    ASSERT_EQ(encoderInputAddBasePath(&pathSet, normal, errorMessage, sizeof(errorMessage)), TSNC_OK);
    ASSERT_EQ(encoderInputAddBasePath(&pathSet, arm, errorMessage, sizeof(errorMessage)), TSNC_OK);

    TsncCompressTextureCollection textures = {};
    uint32_t                      totalChannelCount;
    ASSERT_EQ(encoderInputLoadTextureCollection(&pathSet, &textures, &totalChannelCount, errorMessage, sizeof(errorMessage)), TSNC_OK) << errorMessage;
    ASSERT_EQ(textures.textureCount, 3U);
    EXPECT_EQ(totalChannelCount, 9U);
    EXPECT_EQ(textures.textures[0].description.channelCount, 3U);
    EXPECT_EQ(textures.textures[0].dataSize, 48U);
    EXPECT_EQ(textures.textures[1].description.channelCount, 3U);
    EXPECT_EQ(textures.textures[2].description.channelCount, 3U);

    if (textures.textures[0].description.channelCount == 3U && textures.textures[0].dataSize == 48U)
        expectRgbaImageRgbBytes((const uint8_t*)textures.textures[0].data, 16, 1);
    expectImageBytes((const uint8_t*)textures.textures[1].data, 48, 81);
    expectImageBytes((const uint8_t*)textures.textures[2].data, 48, 161);
    encoderInputReleaseTextureCollection(&textures);
}

TEST_F(EncoderInputTest, RejectsWrongMipDimensions)
{
    const char* base = createImage(4, 4, 3, 1);
    const char* mip  = createImage(4, 2, 3, 65);
    ASSERT_NE(base, nullptr);
    ASSERT_NE(mip, nullptr);

    EncoderInputPathSet pathSet = {};
    char                errorMessage[512];
    ASSERT_EQ(encoderInputAddBasePath(&pathSet, base, errorMessage, sizeof(errorMessage)), TSNC_OK);
    ASSERT_EQ(encoderInputAddMipPath(&pathSet, 0, 1, mip, errorMessage, sizeof(errorMessage)), TSNC_OK);

    TsncCompressTextureCollection textures = {};
    uint32_t                      totalChannelCount;
    EXPECT_EQ(encoderInputLoadTextureCollection(&pathSet, &textures, &totalChannelCount, errorMessage, sizeof(errorMessage)), TSNC_ERROR_INVALID_ARGUMENT);
    EXPECT_NE(strstr(errorMessage, "must be 2x2"), nullptr);
}

TEST_F(EncoderInputTest, RejectsChangedChannelLayout)
{
    const char* base = createImage(4, 4, 3, 1);
    const char* mip  = createImage(2, 2, 2, 65);
    ASSERT_NE(base, nullptr);
    ASSERT_NE(mip, nullptr);

    EncoderInputPathSet pathSet = {};
    char                errorMessage[512];
    ASSERT_EQ(encoderInputAddBasePath(&pathSet, base, errorMessage, sizeof(errorMessage)), TSNC_OK);
    ASSERT_EQ(encoderInputAddMipPath(&pathSet, 0, 1, mip, errorMessage, sizeof(errorMessage)), TSNC_OK);

    TsncCompressTextureCollection textures = {};
    uint32_t                      totalChannelCount;
    EXPECT_EQ(encoderInputLoadTextureCollection(&pathSet, &textures, &totalChannelCount, errorMessage, sizeof(errorMessage)), TSNC_ERROR_INVALID_ARGUMENT);
    EXPECT_NE(strstr(errorMessage, "mip 0 has 3"), nullptr);
}

TEST_F(EncoderInputTest, RejectsDifferentBaseDimensions)
{
    const char* firstBase  = createImage(4, 4, 3, 1);
    const char* firstMip   = createImage(2, 2, 3, 65);
    const char* secondBase = createImage(8, 4, 3, 17);
    const char* secondMip  = createImage(4, 2, 3, 81);
    ASSERT_NE(firstBase, nullptr);
    ASSERT_NE(firstMip, nullptr);
    ASSERT_NE(secondBase, nullptr);
    ASSERT_NE(secondMip, nullptr);

    EncoderInputPathSet pathSet = {};
    char                errorMessage[512];
    ASSERT_EQ(encoderInputAddBasePath(&pathSet, firstBase, errorMessage, sizeof(errorMessage)), TSNC_OK);
    ASSERT_EQ(encoderInputAddBasePath(&pathSet, secondBase, errorMessage, sizeof(errorMessage)), TSNC_OK);
    ASSERT_EQ(encoderInputAddMipPath(&pathSet, 0, 1, firstMip, errorMessage, sizeof(errorMessage)), TSNC_OK);
    ASSERT_EQ(encoderInputAddMipPath(&pathSet, 1, 1, secondMip, errorMessage, sizeof(errorMessage)), TSNC_OK);

    TsncCompressTextureCollection textures = {};
    uint32_t                      totalChannelCount;
    EXPECT_EQ(encoderInputLoadTextureCollection(&pathSet, &textures, &totalChannelCount, errorMessage, sizeof(errorMessage)), TSNC_ERROR_INVALID_ARGUMENT);
    EXPECT_NE(strstr(errorMessage, "input 0 is 4x4"), nullptr);
}

TEST_F(EncoderInputTest, TreatsBiRgbStorageByteAsReservedAcrossMipChain)
{
    const char* base = createBmpImage(4, 4, 4, 1);
    const char* mip  = createBmpImage(2, 2, 4, 65);
    ASSERT_NE(base, nullptr);
    ASSERT_NE(mip, nullptr);

    EncoderInputPathSet pathSet = {};
    char                errorMessage[512];
    ASSERT_EQ(encoderInputAddBasePath(&pathSet, base, errorMessage, sizeof(errorMessage)), TSNC_OK);
    ASSERT_EQ(encoderInputAddMipPath(&pathSet, 0, 1, mip, errorMessage, sizeof(errorMessage)), TSNC_OK);

    TsncCompressTextureCollection textures = {};
    uint32_t                      totalChannelCount;
    ASSERT_EQ(encoderInputLoadTextureCollection(&pathSet, &textures, &totalChannelCount, errorMessage, sizeof(errorMessage)), TSNC_OK) << errorMessage;
    EXPECT_EQ(totalChannelCount, 3U);
    EXPECT_EQ(textures.textures[0].description.channelCount, 3U);
    EXPECT_EQ(textures.textures[0].dataSize, 60U);
    encoderInputReleaseTextureCollection(&textures);
}