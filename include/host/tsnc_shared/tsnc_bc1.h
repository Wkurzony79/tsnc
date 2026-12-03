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

/// A definition representing the width of a BC1 compressed block (in pixels).
///
/// @ingroup tsnc
#define TSNC_BC1_BLOCK_WIDTH (4)

/// A definition representing the height of a BC1 compressed block (in pixels).
///
/// @ingroup tsnc
#define TSNC_BC1_BLOCK_HEIGHT (4)

/// A definition representing the number of pixels in a BC1 compressed block.
///
/// @ingroup tsnc
#define TSNC_BC1_BLOCK_PIXELS (TSNC_BC1_BLOCK_WIDTH * TSNC_BC1_BLOCK_HEIGHT)

/// A definition representing the number of bytes in a single BC1 compressed block.
///
/// @ingroup tsnc
#define TSNC_BC1_BLOCK_BYTES (8)

/// A definition representing the number of channel in a BC1 compressed image.
///
/// @ingroup tsnc
#define TSNC_BC1_CHANNELS (4)

/// A structure encapsulating a single BC1-encoded block.
///
/// @ingroup tsnc

#ifdef ISPC
struct TsncBc1Block
{
    uint16_t color0;   ///< The first color in the 4x4 block.
    uint16_t color1;   ///< The second color in the 4x4 block.
    uint32_t indices;  ///< A set of indices indicating how the colors are distributed over the pixels in the block.
};
#else
typedef struct TsncBc1Block
{
    union
    {
        struct
        {
            uint16_t color0;  ///< The first color in the 4x4 block.
            uint16_t color1;  ///< The second color in the 4x4 block.

            union
            {
                struct
                {
                    uint32_t a : TSNC_CODEGEN_BITFIELD(0, 1);    //< Index for pixel 0,0 with a BC1 4x4 block.
                    uint32_t b : TSNC_CODEGEN_BITFIELD(2, 3);    //< Index for pixel 0,1 with a BC1 4x4 block.
                    uint32_t c : TSNC_CODEGEN_BITFIELD(4, 5);    //< Index for pixel 0,2 with a BC1 4x4 block.
                    uint32_t d : TSNC_CODEGEN_BITFIELD(6, 7);    //< Index for pixel 0,3 with a BC1 4x4 block.
                    uint32_t e : TSNC_CODEGEN_BITFIELD(8, 9);    //< Index for pixel 1,0 with a BC1 4x4 block.
                    uint32_t f : TSNC_CODEGEN_BITFIELD(10, 11);  //< Index for pixel 1,1 with a BC1 4x4 block.
                    uint32_t g : TSNC_CODEGEN_BITFIELD(12, 13);  //< Index for pixel 1,2 with a BC1 4x4 block.
                    uint32_t h : TSNC_CODEGEN_BITFIELD(14, 15);  //< Index for pixel 1,3 with a BC1 4x4 block.
                    uint32_t i : TSNC_CODEGEN_BITFIELD(16, 17);  //< Index for pixel 2,0 with a BC1 4x4 block.
                    uint32_t j : TSNC_CODEGEN_BITFIELD(18, 19);  //< Index for pixel 2,1 with a BC1 4x4 block.
                    uint32_t k : TSNC_CODEGEN_BITFIELD(20, 21);  //< Index for pixel 2,2 with a BC1 4x4 block.
                    uint32_t l : TSNC_CODEGEN_BITFIELD(22, 23);  //< Index for pixel 2,3 with a BC1 4x4 block.
                    uint32_t m : TSNC_CODEGEN_BITFIELD(24, 25);  //< Index for pixel 3,0 with a BC1 4x4 block.
                    uint32_t n : TSNC_CODEGEN_BITFIELD(26, 27);  //< Index for pixel 3,1 with a BC1 4x4 block.
                    uint32_t o : TSNC_CODEGEN_BITFIELD(28, 29);  //< Index for pixel 3,2 with a BC1 4x4 block.
                    uint32_t p : TSNC_CODEGEN_BITFIELD(30, 31);  //< Index for pixel 3,3 with a BC1 4x4 block.
                };

                uint32_t indices;  //< A set of indicies indicating how the colors are distributed over the pixels in the block.
            };
        };

        uint64_t value;  //< A 64bit quantity representing the entire encoded 4x4 block.
    };
} TsncBc1Block;
#endif  // #ifdef ISPC

#ifdef __cplusplus
extern "C"
{
#endif  // #ifdef __cplusplus

/// Decode a single 4x4 BC1 block into an array of 16 pixels.
///
/// The values written into <c>outPixels</c> will be written in row-major order.
///
/// @param [in]  block                  A pointer to a <c>TsncBc1Block</c> containing the encoded BC1 block.
/// @param [out] outPixels              A pointer to an array of <c>TsncColorRgba8</c> values where the decoded pixels will be written.
///
/// @retval
/// TSNC_OK                             The operation completed successfully.
/// @retval
/// TSNC_ERROR_NULL_POINTER             The operation failed because <c>block</c> or <c>outPixels</c> was NULL.
///
/// @ingroup tsnc
TSNC_INTERFACE tsncDecodeBc1Block(const TsncBc1Block* block, TsncColorRgba8* outPixels);

/// Decode a BC1 image into an array of pixels.
///
/// The input image is composed of 4x4 BC1 blocks. The decoded pixel values are
/// written to <c>outPixels</c> in row-major order.
///
/// @param [in]  block                  A pointer to the first <c>TsncBc1Block</c> in the encoded image.
/// @param [out] outPixels              A pointer to an array of <c>TsncColorRgba8</c> values where the decoded pixels will be written.
/// @param [in]  width                  The width, in pixels, of the image to decode.
/// @param [in]  height                 The height, in pixels, of the image to decode.
///
/// @retval
/// TSNC_OK                             The operation completed successfully.
/// @retval
/// TSNC_ERROR_NULL_POINTER             The operation failed because <c>block</c> or <c>outPixels</c> was NULL.
///
/// @ingroup tsnc
TSNC_INTERFACE tsncDecodeBc1Image(const TsncBc1Block* block, TsncColorRgba8* outPixels, uint32_t width, uint32_t height);

/// Get the number of BC blocks for a full mip chain of a given resolution.
///
/// @param [in]  width                  The width of the top-level mip.
/// @param [in]  height                 The height of the top-level mip.#
///
/// @returns
/// The maximum number of BC blocks required for a full mip chain of a texture at the specified resolution.
///
/// @ingroup tsncs
uint32_t tsncGetBlockCount(uint32_t width, uint32_t height, uint32_t mipLevels);

#ifdef __cplusplus
}
#endif  // #ifdef __cplusplus
