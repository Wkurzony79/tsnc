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

#include <host/tsnc_shared/tsnc_assert.h>
#include <host/tsnc_shared/tsnc_bc1.h>
#include <host/tsnc_shared/tsnc_error.h>

TSNC_STATIC_ASSERT(sizeof(TsncBc1Block) == TSNC_BC1_BLOCK_BYTES);
TSNC_STATIC_ASSERT(alignof(TsncBc1Block) >= alignof(uint64_t));

// Forward declarations of ISPC implemented functions.
extern "C"
{
void ispcDecodeBc1Block(const TsncBc1Block* block, uint32_t* outPixels);
void ispcDecodeBc1Image(const TsncBc1Block* block, uint32_t* outPixels, uint32_t width, uint32_t height, uint32_t blocksWide, uint32_t blocksHigh, uint32_t stride);
}

// Entry point that wraps ISPC implementation.
TSNC_INTERFACE tsncDecodeBc1Block(const TsncBc1Block* block, TsncColorRgba8* outPixels)
{
    TSNC_RETURN_ON_ERROR(block, TSNC_ERROR_NULL_POINTER);
    TSNC_RETURN_ON_ERROR(outPixels, TSNC_ERROR_NULL_POINTER);

    ispcDecodeBc1Block(block, (uint32_t*)outPixels);

    return TSNC_OK;
}

TSNC_INTERFACE tsncDecodeBc1Image(const TsncBc1Block* block, TsncColorRgba8* outPixels, uint32_t width, uint32_t height)
{
    TSNC_RETURN_ON_ERROR(block, TSNC_ERROR_NULL_POINTER);
    TSNC_RETURN_ON_ERROR(outPixels, TSNC_ERROR_NULL_POINTER);

    const uint32_t blocksWidth  = TSNC_ALIGN_UP(width, TSNC_BC1_BLOCK_WIDTH) / TSNC_BC1_BLOCK_WIDTH;
    const uint32_t blocksHeight = TSNC_ALIGN_UP(height, TSNC_BC1_BLOCK_HEIGHT) / TSNC_BC1_BLOCK_HEIGHT;

    ispcDecodeBc1Image(block, (uint32_t*)outPixels, width, height, blocksWidth, blocksHeight, width);

    return TSNC_OK;
}

uint32_t tsncGetBlockCount(uint32_t width, uint32_t height, uint32_t mipLevels)
{
    uint32_t totalBlocks   = 0;
    uint32_t currentWidth  = width;
    uint32_t currentHeight = height;

    for (uint32_t currentMipLevel = 0; currentMipLevel < mipLevels; ++currentMipLevel)
    {
        const uint32_t blockWidth  = TSNC_MAX(1, TSNC_ALIGN_UP(currentWidth, TSNC_BC1_BLOCK_WIDTH) / TSNC_BC1_BLOCK_WIDTH);
        const uint32_t blockHeight = TSNC_MAX(1, TSNC_ALIGN_UP(currentHeight, TSNC_BC1_BLOCK_HEIGHT) / TSNC_BC1_BLOCK_HEIGHT);
        totalBlocks += blockWidth * blockHeight;

        if (currentWidth == 1 && currentHeight == 1)
            break;

        currentWidth  = TSNC_MAX(1, currentWidth >> 1);
        currentHeight = TSNC_MAX(1, currentHeight >> 1);
    }

    return totalBlocks;
}
