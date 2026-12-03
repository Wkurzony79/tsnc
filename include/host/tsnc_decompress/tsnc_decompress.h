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

#include <host/tsnc_shared/tsnc_bc1.h>
#include <host/tsnc_shared/tsnc_texture_bundle.h>

/// A define describing the maximum number of DWORD values to
/// comprise an opaque <c>TsncDecompressionContext</c> structure.
///
/// @ingroup tsnc
#define TSNC_DECOMPRESSION_CONTEXT_MAX_DWORDS (32)

/// An opaque decompression context which is created for decompression operations.
///
/// @ingroup tsnc
typedef struct TsncDecompressionContext
{
    uint32_t dwords[TSNC_DECOMPRESSION_CONTEXT_MAX_DWORDS];  //< Opaque set of DWORDs containing the context state.
} TsncDecompressionContext;

#ifdef __cplusplus
extern "C"
{
#endif  // #ifdef __cplusplus

/// Create the decompression context for a texture bundle.
///
/// To make compression of invidivual BC1 blocks of a texture bundle more efficient,
/// it is first required to create a compression context corresponding to a texture
/// bundle. The texture bundle described by <c>textureBundle</c> will cache its model
/// within the <c>TsncDecompressionContext</c>, and this can be used repeatedly by
/// <c>tsncDecompressBlockBC1</c> and <c>tsncDecompressPixelUncompressed</c> to perform
/// decompression at the BC1 block or individual pixel level.
///
/// @param [in]  textureBundle                      A pointer to a <c>TsncTextureBundle</c> to decompress.
/// @param [out] outContext                         A pointer to a <c>TsncDecompressionContext</c> structure that is populated for decompression.
///
/// @retval
/// TSNC_OK                                 The operation completed successfully.
/// @retval
/// TSNC_ERROR_NULL_POINTER                 The parameter <c>textureBundle</c> or <c>outContext</c> was programmed to NULL.
/// @retval
/// TSNC_ERROR_OUT_OF_BOUNDS                The <c>count</c> paramter exceeded the valid number of mip levels that could be generated for the size of the source.
/// @retval
/// TSNC_ERROR_INVALID_FORMAT               The texture bundle described in <c>textureBundle</c> was not valid.
///
/// @ingroup tsnc
TSNC_INTERFACE tsncDecompressCreateContext(TsncTextureBundle* textureBundle, TsncDecompressionContext* outContext);

/// Decompress a complete mip level for an image encoded in the texture bundle.
///
/// @param [in]  context                            A pointer to a <c>TsncDecompressionContext</c> structure to use for decompression.
/// @param [in]  imageIndex                         The zero-based index of the image to decompress.
/// @param [in]  mipLevel                           The zero-based index of the mip level to decompress.
/// @param [out] buffer                             A pointer to the buffer that receives the decompressed pixels.
/// @param [in]  bufferSize                         The size, in bytes, of the buffer pointed to by <c>buffer</c>.
///
/// @retval
/// TSNC_OK                                         The operation completed successfully.
/// @retval
/// TSNC_ERROR_NULL_POINTER                         The parameter <c>context</c> or <c>buffer</c> was NULL.
/// @retval
/// TSNC_ERROR_INVALID_ARGUMENT                     The parameter <c>bufferSize</c> was 0.
/// @retval
/// TSNC_ERROR_OUT_OF_BOUNDS                        The parameter <c>imageIndex</c> or <c>mipLevel</c> was not valid for the texture bundle.
///
/// @ingroup tsnc
TSNC_INTERFACE tsncDecompressMipLevel(TsncDecompressionContext* context, uint32_t imageIndex, uint32_t mipLevel, void* buffer, size_t bufferSize);

/// Decompress a BC1 block of texture data corresponding to all layers encoded in the bundle.
///
/// Depending on the contents of the texture bundle used to initialize the
/// <c>TsncDecompressionContext</c> structure, the number of out* parameters written will
/// vary. This is dependent on the amount of data that was used as input to construct
/// the original texture bundle.
///
/// This function is thread safe and is intended to be run in parallel across many CPU threads.
///
/// @param [in]  context                            A pointer to a <c>TsncDecompressionContext</c> structure to use for decompression.
/// @param [in]  block0                             A single BC1 data block containing latent data.
/// @param [in]  block1                             A single BC1 data block containing latent data.
/// @param [in]  block2                             A single BC1 data block containing latent data.
/// @param [in]  block3                             A single BC1 data block containing latent data.
/// @param [out] out0                               An array of 16 pixels which will contain decompressed color values.
/// @param [out] out1                               An array of 16 pixels which will contain decompressed color values.
/// @param [out] out2                               An array of 16 pixels which will contain decompressed color values.
/// @param [out] out3                               An array of 16 pixels which will contain decompressed color values.
///
/// @retval
/// TSNC_OK                                 The operation completed successfully.
/// @retval
/// TSNC_ERROR_NULL_POINTER                 The parameter <c>context</c> was programmed to NULL.
///
/// @ingroup tsnc
TSNC_INTERFACE tsncDecompressBlockBC1(TsncDecompressionContext* context,
                                      TsncBc1Block              block0,
                                      TsncBc1Block              block1,
                                      TsncBc1Block              block2,
                                      TsncBc1Block              block3,
                                      TsncColorRgba8            outPixels[TSNC_TEXTURE_BUNDLE_MAX_LATENTS * TSNC_BC1_BLOCK_PIXELS]);

/// Decompress a single pixel of TSNC data.
///
/// Please note: It is much more efficient to decompress an entire BC1 block of data
/// at once. Unless you require to decompress a single pixel, it is adviseable to consider
/// using <c>tsncDecompressBlockBC1</c> instead.
///
/// This function is thread safe and is intended to be run in parallel across many CPU threads.
///
/// @param [in]  context                            A pointer to a <c>TsncDecompressionContext</c> structure to use for decompression.
/// @param [in]  in0                                A single RGBA value containing latent data.
/// @param [in]  in1                                A single RGBA value containing latent data.
/// @param [in]  in2                                A single RGBA value containing latent data.
/// @param [in]  in3                                A single RGBA value containing latent data.
/// @param [out] out0                               The address of a single <c>TsncColorRgba8</c> structure that will be written with a decompressed color value.
/// @param [out] out1                               The address of a single <c>TsncColorRgba8</c> structure that will be written with a decompressed color value.
/// @param [out] out2                               The address of a single <c>TsncColorRgba8</c> structure that will be written with a decompressed color value.
/// @param [out] out3                               The address of a single <c>TsncColorRgba8</c> structure that will be written with a decompressed color value.
///
/// @retval
/// TSNC_OK                                 The operation completed successfully.
/// @retval
/// TSNC_ERROR_NULL_POINTER                 The parameter <c>context</c> was programmed to NULL.
///
/// @ingroup tsnc
TSNC_INTERFACE tsncDecompressPixelUncompressed(TsncDecompressionContext* context,
                                               TsncColorRgba8            in0,
                                               TsncColorRgba8            in1,
                                               TsncColorRgba8            in2,
                                               TsncColorRgba8            in3,
                                               TsncColorRgba8*           out0,
                                               TsncColorRgba8*           out1,
                                               TsncColorRgba8*           out2,
                                               TsncColorRgba8*           out3);

#ifdef __cplusplus
}
#endif  // #ifdef __cplusplus