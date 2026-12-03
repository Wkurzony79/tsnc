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
#include "gtest/gtest.h"

#include <host/tsnc.h>
#include <host/tsnc_shared/tsnc_error.h>

#include <stdint.h>
#include <string.h>
// clang-format on

static uint32_t expand5To8Reference(uint32_t value)
{
    return (value << 3) | (value >> 2);
}

static uint32_t expand6To8Reference(uint32_t value)
{
    return (value << 2) | (value >> 4);
}

static uint32_t packRgba8Reference(uint32_t red, uint32_t green, uint32_t blue, uint32_t alpha)
{
    return red | (green << 8) | (blue << 16) | (alpha << 24);
}

static void getBc1PaletteReference(const TsncBc1Block* block, uint32_t palette[4], bool opaqueBlack)
{
    const uint32_t red0   = expand5To8Reference((block->color0 >> 11) & 31);
    const uint32_t green0 = expand6To8Reference((block->color0 >> 5) & 63);
    const uint32_t blue0  = expand5To8Reference(block->color0 & 31);
    const uint32_t red1   = expand5To8Reference((block->color1 >> 11) & 31);
    const uint32_t green1 = expand6To8Reference((block->color1 >> 5) & 63);
    const uint32_t blue1  = expand5To8Reference(block->color1 & 31);

    palette[0] = packRgba8Reference(red0, green0, blue0, 255);
    palette[1] = packRgba8Reference(red1, green1, blue1, 255);

    if (block->color0 > block->color1)
    {
        palette[2] = packRgba8Reference((2 * red0 + red1) / 3, (2 * green0 + green1) / 3, (2 * blue0 + blue1) / 3, 255);
        palette[3] = packRgba8Reference((red0 + 2 * red1) / 3, (green0 + 2 * green1) / 3, (blue0 + 2 * blue1) / 3, 255);
    }
    else
    {
        palette[2] = packRgba8Reference((red0 + red1) / 2, (green0 + green1) / 2, (blue0 + blue1) / 2, 255);
        palette[3] = opaqueBlack ? packRgba8Reference(0, 0, 0, 255) : 0;
    }
}

static void decodeBc1BlockReference(const TsncBc1Block* block, TsncColorRgba8 output[TSNC_BC1_BLOCK_PIXELS])
{
    uint32_t palette[4];
    getBc1PaletteReference(block, palette, true);

    for (uint32_t pixelIndex = 0; pixelIndex < TSNC_BC1_BLOCK_PIXELS; ++pixelIndex)
    {
        const uint32_t paletteIndex = (block->indices >> (pixelIndex * 2)) & 3;
        output[pixelIndex].value    = palette[paletteIndex];
    }
}

static void decodeBc1ImageReference(const TsncBc1Block* blocks, uint32_t width, uint32_t height, TsncColorRgba8* output)
{
    const uint32_t blocksWide = width / TSNC_BC1_BLOCK_WIDTH;

    for (uint32_t pixelY = 0; pixelY < height; ++pixelY)
    {
        for (uint32_t pixelX = 0; pixelX < width; ++pixelX)
        {
            const uint32_t blockX     = pixelX / TSNC_BC1_BLOCK_WIDTH;
            const uint32_t blockY     = pixelY / TSNC_BC1_BLOCK_HEIGHT;
            const uint32_t blockIndex = blockY * blocksWide + blockX;
            const uint32_t localX     = pixelX % TSNC_BC1_BLOCK_WIDTH;
            const uint32_t localY     = pixelY % TSNC_BC1_BLOCK_HEIGHT;
            const uint32_t localIndex = localY * TSNC_BC1_BLOCK_WIDTH + localX;
            uint32_t       palette[4];

            getBc1PaletteReference(&blocks[blockIndex], palette, false);
            output[pixelY * width + pixelX].value = palette[(blocks[blockIndex].indices >> (localIndex * 2)) & 3];
        }
    }
}

static uint64_t hashBytes(const void* data, size_t byteCount)
{
    const uint8_t* bytes = (const uint8_t*)data;
    uint64_t       hash  = 14695981039346656037ULL;

    for (size_t byteIndex = 0; byteIndex < byteCount; ++byteIndex)
    {
        hash ^= bytes[byteIndex];
        hash *= 1099511628211ULL;
    }

    return hash;
}

TEST(TsncIspcOutputTest, Bc1BlockMatchesReference)
{
    TsncBc1Block blocks[4] = {};
    blocks[0].color0       = 0xffff;
    blocks[0].color1       = 0x0000;
    blocks[0].indices      = 0xe4e4e4e4;
    blocks[1].color0       = 0x0000;
    blocks[1].color1       = 0xffff;
    blocks[1].indices      = 0xe4e4e4e4;
    blocks[2].color0       = 0xf81f;
    blocks[2].color1       = 0x07e0;
    blocks[2].indices      = 0x1b1b1b1b;
    blocks[3].color0       = 0x001f;
    blocks[3].color1       = 0x07ff;
    blocks[3].indices      = 0xb1b1b1b1;

    for (uint32_t blockIndex = 0; blockIndex < TSNC_ARRAY_ELEMENT_COUNT(blocks); ++blockIndex)
    {
        TsncColorRgba8 expected[TSNC_BC1_BLOCK_PIXELS] = {};
        TsncColorRgba8 actual[TSNC_BC1_BLOCK_PIXELS]   = {};

        decodeBc1BlockReference(&blocks[blockIndex], expected);
        ASSERT_EQ(tsncDecodeBc1Block(&blocks[blockIndex], actual), TSNC_OK);
        EXPECT_EQ(memcmp(actual, expected, sizeof(actual)), 0);
    }
}

TEST(TsncIspcOutputTest, Bc1ImageMatchesReference)
{
    static const uint32_t width                    = 40;
    static const uint32_t height                   = 8;
    static const uint32_t blockCount               = (width / TSNC_BC1_BLOCK_WIDTH) * (height / TSNC_BC1_BLOCK_HEIGHT);
    TsncBc1Block          blocks[blockCount]       = {};
    TsncColorRgba8        expected[width * height] = {};
    TsncColorRgba8        actual[width * height]   = {};

    for (uint32_t blockIndex = 0; blockIndex < blockCount; ++blockIndex)
    {
        blocks[blockIndex].color0  = (uint16_t)((blockIndex * 7919 + 0x1234) & 0xffff);
        blocks[blockIndex].color1  = (uint16_t)((blockIndex * 4567 + 0xabcd) & 0xffff);
        blocks[blockIndex].indices = 0xe4e4e4e4 ^ (blockIndex * 0x11111111);
    }

    decodeBc1ImageReference(blocks, width, height, expected);
    ASSERT_EQ(tsncDecodeBc1Image(blocks, actual, width, height), TSNC_OK);
    EXPECT_EQ(memcmp(actual, expected, sizeof(actual)), 0);
}

TEST(TsncIspcOutputTest, Bc1ImageInterpolationMatchesReference)
{
    static const uint32_t redBlueEndpointCount = 32;
    static const uint32_t greenEndpointCount   = 64;
    static const uint32_t blockCount           = redBlueEndpointCount * redBlueEndpointCount + greenEndpointCount * greenEndpointCount;
    static const uint32_t width                = blockCount * TSNC_BC1_BLOCK_WIDTH;
    static const uint32_t height               = TSNC_BC1_BLOCK_HEIGHT;
    static TsncBc1Block   blocks[blockCount]   = {};
    static TsncColorRgba8 expected[width * height];
    static TsncColorRgba8 actual[width * height];

    uint32_t blockIndex = 0;
    for (uint32_t endpoint0 = 0; endpoint0 < redBlueEndpointCount; ++endpoint0)
    {
        for (uint32_t endpoint1 = 0; endpoint1 < redBlueEndpointCount; ++endpoint1)
        {
            blocks[blockIndex].color0  = (uint16_t)((endpoint0 << 11) | endpoint0);
            blocks[blockIndex].color1  = (uint16_t)((endpoint1 << 11) | endpoint1);
            blocks[blockIndex].indices = 0xe4e4e4e4;
            ++blockIndex;
        }
    }

    for (uint32_t endpoint0 = 0; endpoint0 < greenEndpointCount; ++endpoint0)
    {
        for (uint32_t endpoint1 = 0; endpoint1 < greenEndpointCount; ++endpoint1)
        {
            blocks[blockIndex].color0  = (uint16_t)(endpoint0 << 5);
            blocks[blockIndex].color1  = (uint16_t)(endpoint1 << 5);
            blocks[blockIndex].indices = 0xe4e4e4e4;
            ++blockIndex;
        }
    }

    decodeBc1ImageReference(blocks, width, height, expected);
    ASSERT_EQ(tsncDecodeBc1Image(blocks, actual, width, height), TSNC_OK);
    EXPECT_EQ(memcmp(actual, expected, sizeof(actual)), 0);
}

TEST(TsncIspcOutputTest, PointPrefilterFullGangAndTailMatchesReference)
{
    static const uint32_t sourceWidth       = 19;
    static const uint32_t sourceHeight      = 3;
    static const uint32_t destinationWidth  = sourceWidth >> 1;
    static const uint32_t destinationHeight = sourceHeight >> 1;
    static const uint32_t channelCount      = 3;
    uint8_t               sourceUint8[sourceWidth * sourceHeight * channelCount];
    float                 sourceFloat[sourceWidth * sourceHeight * channelCount];

    for (uint32_t sampleIndex = 0; sampleIndex < sourceWidth * sourceHeight * channelCount; ++sampleIndex)
    {
        sourceUint8[sampleIndex] = (uint8_t)((sampleIndex * 67 + 29) & 255);
        sourceFloat[sampleIndex] = (float)sourceUint8[sampleIndex] / 256.0f;
    }

    for (uint32_t formatIndex = 0; formatIndex < 2; ++formatIndex)
    {
        const bool                    useFloat                                                              = formatIndex != 0;
        uint8_t                       destinationUint8[destinationWidth * destinationHeight * channelCount] = {};
        float                         destinationFloat[destinationWidth * destinationHeight * channelCount] = {};
        TsncMipPyramidGeneratorSource source                                                                = {};
        source.imageData                                                                                    = useFloat ? (const void*)sourceFloat : (const void*)sourceUint8;
        source.imageDataSize                                                                                = sourceWidth * sourceHeight * channelCount * (useFloat ? sizeof(float) : sizeof(uint8_t));
        source.width                                                                                        = sourceWidth;
        source.height                                                                                       = sourceHeight;
        source.pixelFormat                                                                                  = useFloat ? TSNC_PIXEL_FORMAT_RGB32_FLOAT : TSNC_PIXEL_FORMAT_RGB8_UNORM;
        TsncMipPyramidGeneratorDestination destination                                                      = {};
        destination.outBuffer                                                                               = useFloat ? (void*)destinationFloat : (void*)destinationUint8;
        destination.outBufferSize = destinationWidth * destinationHeight * channelCount * (useFloat ? sizeof(float) : sizeof(uint8_t));

        ASSERT_EQ(tsncMipPyramidGenerator(&source, &destination, TSNC_PREFILTER_POINT, TSNC_MIP_GENERATION_DIRECT_FROM_BASE, 1, 1, NULL), TSNC_OK);

        for (uint32_t destinationY = 0; destinationY < destinationHeight; ++destinationY)
        {
            const uint32_t sourceY = (uint32_t)(((float)destinationY + 0.5f) * ((float)sourceHeight / (float)destinationHeight));

            for (uint32_t destinationX = 0; destinationX < destinationWidth; ++destinationX)
            {
                const uint32_t sourceX = (uint32_t)(((float)destinationX + 0.5f) * ((float)sourceWidth / (float)destinationWidth));

                for (uint32_t channelIndex = 0; channelIndex < channelCount; ++channelIndex)
                {
                    const uint32_t sourceIndex      = (sourceY * sourceWidth + sourceX) * channelCount + channelIndex;
                    const uint32_t destinationIndex = (destinationY * destinationWidth + destinationX) * channelCount + channelIndex;

                    if (useFloat)
                        EXPECT_EQ(destinationFloat[destinationIndex], sourceFloat[sourceIndex]);
                    else
                        EXPECT_EQ(destinationUint8[destinationIndex], sourceUint8[sourceIndex]);
                }
            }
        }
    }
}

TEST(TsncIspcOutputTest, PrefiltersMatchBaseline)
{
    static const uint32_t sourceWidth                                = 9;
    static const uint32_t sourceHeight                               = 7;
    static const uint32_t channelCount                               = 3;
    static const uint32_t generatedPixels                            = 4 * 3 + 2 * 1 + 1 * 1;
    static const uint64_t expectedHashes[2][2][TSNC_PREFILTER_COUNT] = {
        {
            {14386770544606393569ULL, 9746725188814035187ULL, 9988304817285110092ULL, 2140544606219995065ULL, 14772486722355454551ULL, 3183338342162429859ULL, 11847694555320047396ULL, 272229451412116914ULL, 14424527966038764590ULL, 1360769540356221655ULL},
            {14353416784217199619ULL,
             15398307719581623422ULL,
             3475232805334771164ULL,
             6806148581813255610ULL,
             14822193849485081418ULL,
             9579149354749906352ULL,
             13543858196601679262ULL,
             1608056017592268635ULL,
             18379401452876857733ULL,
             4729194762243869722ULL},
        },
        {
            {3798921801041377092ULL,
             10874217801091767397ULL,
             8535856188070134597ULL,
             7517163904427609974ULL,
             8618377696647900467ULL,
             17269167353378816546ULL,
             11710707351831060666ULL,
             12893151391749388520ULL,
             8130621553628807409ULL,
             16573949790743962973ULL},
            {13503915728868238766ULL,
             7449329018058324154ULL,
             13994978738690124469ULL,
             3848980743595626584ULL,
             15511454295057600576ULL,
             6059832029986446848ULL,
             11526242246431287914ULL,
             1726986997290074980ULL,
             16398070612687310548ULL,
             17498623742784383510ULL},
        },
    };
    uint8_t sourceUint8[sourceWidth * sourceHeight * channelCount];
    float   sourceFloat[sourceWidth * sourceHeight * channelCount];

    for (uint32_t pixelIndex = 0; pixelIndex < sourceWidth * sourceHeight; ++pixelIndex)
    {
        const uint32_t pixelX = pixelIndex % sourceWidth;
        const uint32_t pixelY = pixelIndex / sourceWidth;

        for (uint32_t channelIndex = 0; channelIndex < channelCount; ++channelIndex)
        {
            const uint32_t value                                  = (pixelX * 37 + pixelY * 61 + channelIndex * 83 + pixelX * pixelY * 7) & 255;
            sourceUint8[pixelIndex * channelCount + channelIndex] = (uint8_t)value;
            sourceFloat[pixelIndex * channelCount + channelIndex] = (float)value / 256.0f;
        }
    }

    for (uint32_t formatIndex = 0; formatIndex < 2; ++formatIndex)
    {
        const bool                    useFloat = formatIndex != 0;
        TsncMipPyramidGeneratorSource source   = {};
        source.imageData                       = useFloat ? (const void*)sourceFloat : (const void*)sourceUint8;
        source.imageDataSize                   = sourceWidth * sourceHeight * channelCount * (useFloat ? sizeof(float) : sizeof(uint8_t));
        source.width                           = sourceWidth;
        source.height                          = sourceHeight;
        source.pixelFormat                     = useFloat ? TSNC_PIXEL_FORMAT_RGB32_FLOAT : TSNC_PIXEL_FORMAT_RGB8_UNORM;
        source.mipLevel                        = 0;

        for (uint32_t generationMode = TSNC_MIP_GENERATION_RECURSIVE; generationMode <= TSNC_MIP_GENERATION_DIRECT_FROM_BASE; ++generationMode)
        {
            for (uint32_t filterIndex = TSNC_PREFILTER_POINT; filterIndex < TSNC_PREFILTER_COUNT; ++filterIndex)
            {
                uint8_t                            destinationUint8[generatedPixels * channelCount] = {};
                float                              destinationFloat[generatedPixels * channelCount] = {};
                TsncMipPyramidGeneratorDestination destination                                      = {};
                destination.outBuffer                                                               = useFloat ? (void*)destinationFloat : (void*)destinationUint8;
                destination.outBufferSize                                                           = generatedPixels * channelCount * (useFloat ? sizeof(float) : sizeof(uint8_t));

                ASSERT_EQ(tsncMipPyramidGenerator(&source, &destination, (TsncPrefilterType)filterIndex, (TsncMipGenerationMode)generationMode, 1, 3, NULL), TSNC_OK);

                EXPECT_EQ(hashBytes(destination.outBuffer, destination.outBufferSize), expectedHashes[formatIndex][generationMode][filterIndex]);
            }
        }
    }
}