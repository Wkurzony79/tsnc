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

#include <host/tsnc_shared/tsnc_format.h>
#include <host/tsnc_shared/tsnc_texture.h>
#include <host/tsnc_shared/tsnc_texture_bundle.h>

/// An enumeration of supported prefiltering methods.
///
/// @ingroup tsnc
typedef enum TsncPrefilterType
{
    TSNC_PREFILTER_POINT    = 0,  //< Point filter. E.g.: no filtering, applies nearest neighbour sampling.
    TSNC_PREFILTER_BILINEAR = 1,  //< Bilinear filter.
    TSNC_PREFILTER_TRIANGLE = 2,  //< Triangle filter.
    TSNC_PREFILTER_GAUSSIAN = 3,  //< Gaussian filter.
    TSNC_PREFILTER_LANCZOS2 = 4,  //< Lanczos filter.
    TSNC_PREFILTER_LANCZOS3 = 5,  //< Lanczos filter.
    TSNC_PREFILTER_KAISER   = 6,  //< Kaiser filter.
    TSNC_PREFILTER_TOKSVIG  = 7,  //< Toksvig filter.
    TSNC_PREFILTER_BICUBIC  = 8,  //< Bicubic filter.
    TSNC_PREFILTER_SHARPEN  = 9,  // Sharpening filter.

    TSNC_PREFILTER_COUNT  //< The number of distinct filter types.
} TsncPrefilterType;

/// An enumeration of the supported mip level generation modes.
///
/// @ingroup tsnc
typedef enum TsncMipGenerationMode
{
    TSNC_MIP_GENERATION_RECURSIVE,        //< Use recursive mip generation (i.e.: mip n samples mip n-1).
    TSNC_MIP_GENERATION_DIRECT_FROM_BASE  //< Always sample from the base mip.
} TsncMipGenerationMode;

/// A structure encapsulating a description of a single mip level within
/// a buffer of texture data.
///
/// @ingroup tsnc
typedef struct TsncMipLevelDescription
{
    uint32_t width;   //< The width of a mip level (in pixels).
    uint32_t height;  //< The height of a mip level (in pixels).
    uint64_t offset;  //< The offset to the data for this mip level.
    uint64_t size;    //< The size (in bytes) for the data of this mip level.
} TsncMipLevelDescription;

/// A structure encapsulating the source data for generating one or more mip levels.
///
/// The structure can describe 1 or more mip-levels, which may begin at any point
/// in the mip map pyramid of an image.
///
/// Ggenerating a full mip chain from a single high resolution image, would involve
/// programming the <c>imageData</c> field to the start of the data for the highest
/// resolution mip level. This buffer could be large enough to contain packed mip
/// level data for all mip levels being generated, or the destination described by
/// <c>TsncMipPyramidGeneratorDestination</c> could point at a different location
/// entirely. Aliasing is permitted by design. The <c>mipLevel</c> field would
/// be programmed to 0, to indicate that description being provided by the fields of
/// <c>TsncMipPyramidGeneratorSource</c> constitute the highest mip level in the
/// image. When using the <c>tsncMipPyramidGenerator</c> function, you would then
/// program <c>startIndex</c> to be 1 (i.e.: begin generating from the 2nd mip-level),
/// and <c>count</c> to be one less than the total number of mip levels (i.e.: because
/// you already have the mip level data for the highest resolution mip-level).
///
/// @ingroup tsnc
typedef struct TsncMipPyramidGeneratorSource
{
    const void*     imageData;      //< A pointer to the image data which comprises the image.
    size_t          imageDataSize;  //< The size of the buffer pointed to by <c>imageData</c>.
    uint32_t        width;          //< The width of the mip-level which will provide the generator source.
    uint32_t        height;         //< The height of the mip-level which will provide the generator source.
    TsncPixelFormat pixelFormat;    //< The pixel for for the mip-level which will provide the generator source.
    uint32_t        mipLevel;       //< The index for the mip-level which will provide the generator source.
} TsncMipPyramidGeneratorSource;

/// A structure encapsulating the destination data for the generation of one or more
/// mip levels.
///
/// The structure describes a buffer which will contain tightly packed mip levels
/// generated for an input image. For a description of the offsets which were written
/// into this buffer during generation, you can optionally pass a pointer to a
/// <c>TsncMipPyramidDescription</c> into the <c>tsncMipPyramidGenerator</c> function.
///
/// Please note the writes performed for the generation of mip levels via the
/// <c>tsncMipPyramidGenerator</c> function will always begin at the address programmed
/// to the <c>outBuffer</c> field of <c>TsncMipPyramidGeneratorDestination</c>.
///
/// @ingroup tsnc
typedef struct TsncMipPyramidGeneratorDestination
{
    void*  outBuffer;      //< A pointer to a buffer where image data will be written during mip level generation.
    size_t outBufferSize;  //< The size of the buffer pointed to by <c>outBuffer</c>.
} TsncMipPyramidGeneratorDestination;

/// A structure describing the layout of data contained within the buffer written as
/// part of <c>tsncMipPyramidGenerator</c>. This buffer is passed to the
/// <c>tsncMipPyramidGenerator</c> function via the <c>outBuffer</c> field of the
/// <c>TsncMipPyramidGeneratorDestination</c> structure.
///
/// @ingroup tsnc
typedef struct TsncMipPyramidDescription
{
    TsncMipLevelDescription descriptions[TSNC_TEXTURE_MAX_MIP_LEVELS];  //< A description of each generated mip level.
    uint32_t                descriptionCount;                           //< The number of elements written into <c>descriptions</c>.
} TsncMipPyramidDescription;

/// A callback invoked after a mip level has been generated.
///
/// @param [in] userContext                  The caller-provided context.
/// @param [in] completedMipLevelCount       The number of requested mip levels generated so far.
/// @param [in] totalMipLevelCount           The total number of mip levels requested.
///
/// @ingroup tsnc
typedef void (*TsncMipPyramidProgressCallback)(void* userContext, uint32_t completedMipLevelCount, uint32_t totalMipLevelCount);

#ifdef __cplusplus
extern "C"
{
#endif  // #ifdef __cplusplus

/// A function to compute the size (in bytes) required for a destination buffer in
/// order to generate the requested number of mip levels.
///
/// @param [in]  source                     A pointer to a <c>TsncMipPyramidGeneratorSource</c> structure describing the input data to generate the mip level(s) from.
/// @param [in]  count                      The number of mip levels to generate.
/// @param [out] outSize                    A pointer to a <c>size_t</c> value to write with the computed required size.
///
/// @retval
/// TSNC_OK                                 The operation completed successfully.
/// @retval
/// TSNC_ERROR_NULL_POINTER                 The parameter <c>source</c> or <c>outSize</c> was programmed to NULL.
///
/// @ingroup tsnc
TSNC_INTERFACE tsncMipPyramidGetTotalSize(const TsncMipPyramidGeneratorSource* source, uint32_t count, size_t* outSize);

/// Calculate a specified number of mip-levels for image data contained within the
/// <c>TsncMipPyramidGeneratorSource</c> structure.
///
/// This function writes data to a buffer in memory specified by the <c>outBuffer</c>
/// field of <c>TsncMipPyramidGeneratorDestination</c>. It will begin writing data
/// at the beginning of the buffer, and will tightly pack data for each mip level
/// requested via <c>count</c>. Mip generation will begin at the level specified by
/// <c>startIndex</c>.
///
/// Typical use cases for <c>tsncMipPyramidGenerator</c> include generating a full
/// mip chain for a single high resolution input. This would be done by programming
/// the <c>source</c> to include the high resolution mip level data, and beginning
/// mip level generation by setting the <c>startIndex</c> parameter to 1. The count
/// would then be the required number of mip levels desired minus 1. The memory
/// buffer described by <c>destination</c> can be an offset into a larger contiguous
/// buffer where the input data specified by <c>source</c> occupies the starting
/// bytes, and <c>destination</c> contains an address which is offset from the
/// start of the buffer by the size of the highest resolution mip level. You can use
/// the <c>tsncTextureGetMipDimension</c> and <c>tsncGetPixelSize</c> helper functions
/// to compute the size of such an offset.
///
/// Another typical use case for the <c>tsncMipPyramidGenerator</c> function, is to
/// generate each mip level using a different filter, and place the results either
/// into a single contiguous buffer (computing destination addresses similar to
/// the description in the previous paragraph), or having a separate buffer of memory
/// for level of the generated mip chain.
///
/// @param [in]  source                     A pointer to a <c>TsncMipPyramidGeneratorSource</c> structure describing the input data to generate the mip level(s) from.
/// @param [out] destination                A pointer to a <c>TsncMipPyramidGeneratorDestination</c> structure describing the output buffer to write.
/// @param [in]  generationMode             Determines which mip level data is considered to be the input to the filter for a mip level begin generated.
/// @param [in]  startIndex                 The index of the mip level to begin generation at. This is typically 1.
/// @param [in]  count                      The number of mip levels to generate.
/// @param [out] outDescriptions            An optional pointer to a <c>TsncMipPyramidDescription</c> structure to populate with descriptions of each genereated mip level.
///
/// @retval
/// TSNC_OK                                 The operation completed successfully.
/// @retval
/// TSNC_ERROR_NULL_POINTER                 The parameter <c>source</c> or <c>destination</c> was programmed to NULL.
/// @retval
/// TSNC_ERROR_OUT_OF_BOUNDS                The <c>count</c> paramter exceeded the valid number of mip levels that could be generated for the size of the source.
/// @retval
/// TSNC_ERROR_OUT_OF_MEMORY                The buffer described in <c>destination</c> was not large enough to contain the generated data.
/// @retval
/// TSNC_ERROR_INVALID_ARGUMENT             The <c>count</c> paramter was not larger than 0.
///
/// @ingroup tsnc
TSNC_INTERFACE tsncMipPyramidGenerator(const TsncMipPyramidGeneratorSource* source,
                                       TsncMipPyramidGeneratorDestination*  destination,
                                       TsncPrefilterType                    prefilterType,
                                       TsncMipGenerationMode                generationMode,
                                       uint32_t                             startIndex,
                                       uint32_t                             count,
                                       TsncMipPyramidDescription*           outDescriptions);

/// Calculate mip levels and report progress after each generated level.
///
/// This function has the same generation and output semantics as
/// <c>tsncMipPyramidGenerator</c>. The callback is invoked synchronously on the
/// calling thread after each mip level and its description have been written.
///
/// @param [in]  source                     The source image data.
/// @param [out] destination                The output buffer to write.
/// @param [in]  prefilterType              The prefilter to apply.
/// @param [in]  generationMode             The source selection mode for generated mips.
/// @param [in]  startIndex                 The first mip level to generate.
/// @param [in]  count                      The number of mip levels to generate.
/// @param [out] outDescriptions            An optional generated mip layout description.
/// @param [in]  progressCallback           The function to invoke after each generated mip level.
/// @param [in]  userContext                Caller-provided callback context.
///
/// @retval
/// TSNC_OK                                 The operation completed successfully.
/// @retval
/// TSNC_ERROR_NULL_POINTER                 A required pointer was <c>NULL</c>.
/// @retval
/// TSNC_ERROR_OUT_OF_BOUNDS                The requested mip range was invalid.
/// @retval
/// TSNC_ERROR_NOT_ENOUGH_MEMORY            The destination buffer was too small.
/// @retval
/// TSNC_ERROR_INVALID_ARGUMENT             The requested mip count was zero.
///
/// @ingroup tsnc
TSNC_INTERFACE tsncMipPyramidGeneratorWithProgress(const TsncMipPyramidGeneratorSource* source,
                                                   TsncMipPyramidGeneratorDestination*  destination,
                                                   TsncPrefilterType                    prefilterType,
                                                   TsncMipGenerationMode                generationMode,
                                                   uint32_t                             startIndex,
                                                   uint32_t                             count,
                                                   TsncMipPyramidDescription*           outDescriptions,
                                                   TsncMipPyramidProgressCallback       progressCallback,
                                                   void*                                userContext);

#ifdef __cplusplus
}
#endif  // #ifdef __cplusplus
