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

/// An enumeration of all pixel formats.
///
/// @ingroup tsnc
typedef enum TsncPixelFormat
{
    TSNC_PIXEL_FORMAT_UNKNOWN      = -1,  //< Unknown pixel format
    TSNC_PIXEL_FORMAT_R8_UNORM     = 0,   //< 8bit per element, R channel
    TSNC_PIXEL_FORMAT_R32_FLOAT    = 1,   //< 32bit per pixel element, R channel
    TSNC_PIXEL_FORMAT_RG8_UNORM    = 2,   //< 8bit per element, RG channels
    TSNC_PIXEL_FORMAT_RG32_FLOAT   = 3,   //< 32bit per pixel element, RG channels
    TSNC_PIXEL_FORMAT_RGB8_UNORM   = 4,   //< 8bit per element, RGB channels
    TSNC_PIXEL_FORMAT_RGB32_FLOAT  = 5,   //< 32bit per pixel element, RGB channels
    TSNC_PIXEL_FORMAT_RGBA8_UNORM  = 6,   //< 8bit per element, RGBA channels
    TSNC_PIXEL_FORMAT_RGBA32_FLOAT = 7,   //< 32bit per pixel element, RGBA channels

    TSNC_PIXEL_FORMAT_COUNT
} TsncPixelFormat;

#ifdef __cplusplus
extern "C"
{
#endif  // #ifdef __cplusplus

/// A helper function to get the size (in bytes) given a pixel format.
///
/// @param [in]  pixelFormat                The format of the pixel to compute the size for.
///
/// @returns
/// The size (in bytes) of a single pixel of the given format.
///
/// @ingroup tsnc
inline size_t tsncGetPixelSize(TsncPixelFormat pixelFormat)
{
    switch (pixelFormat)
    {
    case TSNC_PIXEL_FORMAT_R8_UNORM:
        return 1U;

    case TSNC_PIXEL_FORMAT_R32_FLOAT:
        return 4U;

    case TSNC_PIXEL_FORMAT_RG8_UNORM:
        return 2U;

    case TSNC_PIXEL_FORMAT_RG32_FLOAT:
        return 8U;

    case TSNC_PIXEL_FORMAT_RGB8_UNORM:
        return 3U;

    case TSNC_PIXEL_FORMAT_RGB32_FLOAT:
        return 12U;

    case TSNC_PIXEL_FORMAT_RGBA8_UNORM:
        return 4U;

    case TSNC_PIXEL_FORMAT_RGBA32_FLOAT:
        return 16U;

    default:
        return 0U;
    }
}

/// A helper function to get the channel count represented by a pixel format.
///
/// @param [in]  pixelFormat                The pixel format to inspect.
///
/// @returns
/// The number of channels in the format, or zero when the format is unknown.
///
/// @ingroup tsnc
inline uint32_t tsncGetPixelChannelCount(TsncPixelFormat pixelFormat)
{
    switch (pixelFormat)
    {
    case TSNC_PIXEL_FORMAT_R8_UNORM:
    case TSNC_PIXEL_FORMAT_R32_FLOAT:
        return 1U;

    case TSNC_PIXEL_FORMAT_RG8_UNORM:
    case TSNC_PIXEL_FORMAT_RG32_FLOAT:
        return 2U;

    case TSNC_PIXEL_FORMAT_RGB8_UNORM:
    case TSNC_PIXEL_FORMAT_RGB32_FLOAT:
        return 3U;

    case TSNC_PIXEL_FORMAT_RGBA8_UNORM:
    case TSNC_PIXEL_FORMAT_RGBA32_FLOAT:
        return 4U;

    default:
        return 0U;
    }
}

#ifdef __cplusplus
}
#endif  // #ifdef __cplusplus
