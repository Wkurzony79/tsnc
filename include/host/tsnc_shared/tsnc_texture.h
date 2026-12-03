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

#include <host/tsnc_shared/tsnc_types.h>
#include <host/tsnc_shared/tsnc_util.h>

/// A definition representing the maximum width of a texture.
///
/// @ingroup tsnc
#define TSNC_TEXTURE_MAX_WIDTH (16384)

/// A definition representing the maximum height of a texture.
///
/// @ingroup tsnc
#define TSNC_TEXTURE_MAX_HEIGHT (16384)

/// A definition representing the maximum number of mip levels we can support (enough for 16K image).
///
/// @ingroup tsnc
#define TSNC_TEXTURE_MAX_MIP_LEVELS (15)

/// An enumeration of supported texture formats.
///
/// @ingroup tsnc
typedef enum TsncTextureFormat
{
    TSNC_TEXTURE_FORMAT_UNKNOWN      = -1,  ///< The texture format is unknown.
    TSNC_TEXTURE_FORMAT_BC1          = 0,   ///< The latent space data is encoded as a BC1 texture.
    TSNC_TEXTURE_FORMAT_UNCOMPRESSED = 1,   ///< The latent space data is uncompressed.
} TsncTextureFormat;

#ifdef __cplusplus
extern "C"
{
#endif  // #ifdef __cplusplus

/// Get the maximum number of mip levels for a given resolution.
///
/// @param [in]  width                  The width of the top-level mip.
/// @param [in]  height                 The height of the top-level mip.#
///
/// @returns
/// The maximum number of mip levels required for a full mip chain of a texture at the specified resolution.
///
/// @ingroup tsnc
inline uint32_t tsncTextureGetMaximumMipLevelsForResolution(uint32_t width, uint32_t height)
{
    uint32_t maxDimension = TSNC_MAX(width, height);
    uint32_t mipLevels    = 0;

    while (maxDimension > 0)
    {
        mipLevels++;
        maxDimension >>= 1;
    }

    return mipLevels;
}

/// A helper function to get compute the size of the largest dimension of a specified
/// mip level given a largest dimension (in pixels) and the desired level index.
///
/// @param [in]  dimension                  The size of the dimension, in pixels.
/// @param [in]  mipIndex                   The mip level to begin calculation at.
///
/// @returns
/// The number of mip levels required for a mip chain given the input parameters.
///
/// @ingroup tsnc
inline uint32_t tsncTextureGetMipDimension(uint32_t dimension, uint32_t mipIndex)
{
    while (mipIndex > 0U)
    {
        dimension = TSNC_MAX(1U, dimension >> 1U);
        --mipIndex;
    }

    return dimension;
}

/// A helper to work out the number of pixels in a mip chain where the highest
/// resolution mip level is as specified, and the number of mip levels to calculate
/// is given by <c>mipCount</c>.
///
/// @param [in]  width                  The width of the top-level mip.
/// @param [in]  height                 The height of the top-level mip.
/// @param [in]  mipCount               The number of mips to compute the pixel count for.
///
/// @returns
/// The maximum number of mip levels required for a mip chain of depth <c>mipCount</c> of a texture at the specified resolution.
///
/// @ingroup tsnc
inline uint32_t tsncTextureGetPixelCount(uint32_t width, uint32_t height, uint32_t mipCount)
{
    uint32_t maxDimension = TSNC_MAX(width, height);
    uint32_t pixelCount   = 0;

    for (uint32_t currentIndex = 0; currentIndex < mipCount; ++currentIndex)
    {
        if (maxDimension == 0)
            break;

        pixelCount += width * height;
        width  = TSNC_MAX(1U, width >> 1);
        height = TSNC_MAX(1U, height >> 1);
        maxDimension >>= 1;
    }

    return pixelCount;
}

#ifdef __cplusplus
}
#endif  // #ifdef __cplusplus
