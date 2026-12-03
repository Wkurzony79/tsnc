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

#include <host/tsnc_shared/tsnc_texture_bundle.h>
#include <host/tsnc_shared/tsnc_types.h>
#include <host/tsnc_shared/tsnc_util.h>

/// A define indicating the maximum number of input images which can be compressed into a texture bundle.
///
/// @ingroup tsnc
#define TSNC_COMPRESSION_MAX_INPUT_IMAGES (12)

/// A define indicating the minimum number of input images required for compression.
///
/// @ingroup tsnc
#define TSNC_COMPRESSION_MIN_INPUT_IMAGES (2)

/// A define indicating the maximum number of channels accepted in one input image.
///
/// @ingroup tsnc
#define TSNC_COMPRESSION_MAX_CHANNELS_PER_INPUT_IMAGE (4)

/// A define indicating the minimum aggregate channel count required across all input images.
///
/// @ingroup tsnc
#define TSNC_COMPRESSION_MIN_INPUT_CHANNELS (6)

/// A define indicating the maximum aggregate channel count accepted across all input images.
///
/// @ingroup tsnc
#define TSNC_COMPRESSION_MAX_INPUT_CHANNELS (12)

/// A define indiciating the maximum number of latent images which can can comprise a texture bundle.
///
/// @ingroup tsnc
#define TSNC_COMPRESSION_MAX_OUTPUT_IMAGES (4)

/// A define describing the number of DWORDs required to store a compression context.
///
/// @ingroup tsnc
#define TSNC_COMPRESS_CONTEXT_MAX_DWORDS (2048)

/// A define indiciating the maximum number images which can be either the input or output to the compression process.
///
/// @ingroup tsnc
#define TSNC_COMPRESS_MAX_TEXTURES (TSNC_MAX(TSNC_COMPRESSION_MAX_INPUT_IMAGES, TSNC_COMPRESSION_MAX_OUTPUT_IMAGES))

// Forward declarations of D3D12 objects required to construct a <c>TsncCompressContext</c>.
struct ID3D12Device;
#ifndef __cplusplus
typedef struct ID3D12Device ID3D12Device;
#endif

/// An enumeration of suggested quality presets to use for TSNC compression.
///
/// @ingroup tsnc
typedef enum TsncCompressQualityPreset
{
    TSNC_COMPRESS_QUALITY_PRESET_PREVIEW = 0,  //< Use a preview quality preset.
    TSNC_COMPRESS_QUALITY_PRESET_LOW     = 1,  //< Use a low quality preset.
    TSNC_COMPRESS_QUALITY_PRESET_MEDIUM  = 2,  //< Use a medium quality preset.
    TSNC_COMPRESS_QUALITY_PRESET_HIGH    = 3   //< Use a high quality preset.
} TsncCompressQualityPreset;

/// An enumeration of texture dimensions.
///
/// @ingroup tsnc
typedef enum TsncCompressTextureDimensions
{
    TSNC_COMPRESS_TEXTURE_DIMENSIONS_UNKNOWN  = 0,  //< The texture dimensions are not known.
    TSNC_COMPRESS_TEXTURE_DIMENSIONS_1D       = 1,  //< The texture is 1 dimensional.
    TSNC_COMPRESS_TEXTURE_DIMENSIONS_2D       = 2,  //< The texture is 2 dimensional.
    TSNC_COMPRESS_TEXTURE_DIMENSIONS_RESERVED = 3   //< Reserved for future use.
} TsncCompressTextureDimensions;

/// A structure encapsulating the description of a single texture in either a compressed or uncompressed state.
///
/// Input pixels are tightly packed and channel-interleaved. Mip levels are stored consecutively
/// from largest to smallest. Every texture in one compression collection must have matching
/// dimensions and mip counts.
///
/// @ingroup tsnc
typedef struct TsncCompressTextureDescription
{
    TsncCompressTextureDimensions dimensions;    //< The number of dimensions in the texture data.
    uint32_t                      width;         //< The width of the texture (in pixels).
    uint32_t                      height;        //< The height of the texture (in pixels). Must be 1 when <c>dimensions</c> is <c>TSNC_COMPRESS_TEXTURE_DIMENSIONS_1D</c>.
    uint16_t                      mipLevels;     //< The number of mip-levels contained in the texture.
    uint16_t                      channelCount;  //< The number of tightly interleaved channels in each input pixel. Must be between 1 and 4 for compression.
    TsncTextureFormat             format;        //< The format of the texture data.
    TsncValueFormat               valueFormat;   //< The format of the values contained within the texture data.
} TsncCompressTextureDescription;

/// A structure encapsulating a single texture in either a compressed or uncompressed state.
///
/// @ingroup tsnc
typedef struct TsncCompressTexture
{
    TsncCompressTextureDescription description;  //< The description of a texture.
    const void*                    data;         //< A pointer to a memory buffer containing data matching the description of the texture.
    size_t                         dataSize;     //< The size (in bytes) of the buffer pointed to by <c>data</c>.
} TsncCompressTexture;

/// A structure encapsulating options to apply to the TSNC compression process.
///
/// The options contained in here control how encoding is computed, as well as
/// the results that encoding will acheive. All settings can be adjusted
/// independently, but to allow for a simpler integration experience you can also
/// use the <c>tsncCompressGetOptionsForPreset</c> function to get a recommended
/// set of options when targetting a specific quality level.
///
/// Key fields in the structure that influence quality of the compression
/// acheived are <c>depth</c> and the <c>downscaleFactors</c>. The <c>depth</c>
/// field controls the size of the multi-layer perceptron that is trained as part
/// of the encoding (and used during inference to decode). The larger the
/// <c>depth</c> field, the larger the size of the perceptron. This means that
/// evaluations of it will require more data (weight & bias quantities) as well
/// as more computation. However, it does mean the network will be able to
/// represent details in the texture bundle with higher fidelity to the original.
/// The <c>downscaleFactors</c> field controls the amount of scaling that is
/// applied to each of the latent space textures that the compressor produces.
/// This again has a large impact on the quality that is acheived by the
/// compressor. For higher quality, it is recommended to program
/// <c>downscaleFactor</c> such that the first 2 latent space textures are not
/// downscaled, but the latter 2 are downscaled by 50% in each dimension, i.e:
/// programming the field to [1, 1, 2, 2]. Conversely, for much higher compression
/// ratios, you can program the downscale curve more aggressively. For example,
/// the <c>TSNC_COMPRESS_QUALITY_PRESET_LOW</c> preset sets the values to
/// [1, 2, 4, 8] meaning that it produces a pyramid of resolutions for the latent
/// space textures. Please note: the <c>downscaleFactors</c> field should not be
/// confused with the generation of a mipmap pyramid for the latent space textures.
/// Which can be controlled by providing mip-maps to the input images, or not.
///
/// @ingroup tsnc
typedef struct TsncCompressParameters
{
    uint32_t                depth;                                                 //< The quality of the compression. Trades off size and compute.
    uint32_t                window;                                                //< The size of the window to consider during compression.
    uint32_t                iterationCount;                                        //< The number of iterations of the trianing step to perform.
    TsncActiviationFunction activationFunction;                                    //< The activation function to use.
    float                   learningRateForLatent;                                 //< The learning rate for latent surfaces.
    float                   learningRateForMlp;                                    //< The learning rate for multi-layer perceptron.
    uint32_t                downscaleFactors[TSNC_COMPRESSION_MAX_OUTPUT_IMAGES];  //< The downscale factors to apply to the latent surfaces.
} TsncCompressParameters;

/// A structure encapsulating a collection of textures.
///
/// Compression accepts between <c>TSNC_COMPRESSION_MIN_INPUT_CHANNELS</c> and
/// <c>TSNC_COMPRESSION_MAX_INPUT_CHANNELS</c> channels in total. Source channels are flattened in
/// texture order and then channel order before being packed into RGB training textures. The final
/// packed texture is padded with zeroes when the aggregate channel count is not divisible by three.
/// The texture bundle exposes these packed RGB outputs and does not retain the original grouping.
///
/// @ingroup tsnc
typedef struct TsncCompressTextureCollection
{
    TsncCompressTexture textures[TSNC_COMPRESS_MAX_TEXTURES];  //< A set of textures.
    uint32_t            textureCount;                          //< The number of textures used within <c>textures</c>. Must be between 1 and 12 for compression.
} TsncCompressTextureCollection;

/// A prototype for a function to allocate memory.
///
/// @param [in]  sizeInBytes                    The size (in bytes) of the allocation to perform.
///
/// @return A pointer to the allocated memory.
///
/// @ingroup tsnc
typedef void* (*TsncAllocationFunction)(size_t sizeInBytes);

/// A prototype for a function to free memory.
///
/// @param [in]  address                        The address of the allocation to free.
///
/// @ingroup tsnc
typedef void (*TsncFreeFunction)(void* address);

/// A structure encapsulating parameters for context creation.
///
/// @ingroup tsnc
typedef struct TsncContextParameters
{
    ID3D12Device*          device;              //< The D3D12 device to use for GPU compression.
    TsncAllocationFunction allocationFunction;  //< The function to use when <c>tsncCompress</c> or <c>tsncCompressAsync</c> allocates memory.
    TsncFreeFunction       freeFunction;        //< The function to use when <c>tsncCompress</c> or <c>tsncCompressAsync</c> frees memory.
} TsncContextParameters;

/// An opaque structure encapsulating the compression context for TSNC.
///
/// @ingroup tsnc
typedef struct TsncCompressContext
{
    uint32_t dwords[TSNC_COMPRESS_CONTEXT_MAX_DWORDS];  //< Opaque data comprising a compress context.
} TsncCompressContext;

#ifdef __cplusplus
extern "C"
{
#endif  // #ifdef __cplusplus

/// Get a pointer to a <c>TsncCompressParameters</c> structure that holds values
/// matching the selected preset.
///
/// @param [in]  preset                 The selected quality preset for compression.
/// @param [out] outOptions             A pointer to a <c>TsncCompressParameters</c> which will be written with the contents of the preset options structure.
///
/// @retval
/// TSNC_OK                             The operation completed successfully.
/// @retval
/// TSNC_ERROR_NULL_POINTER             The operation failed because <c>outOptions</c> was <c>NULL</c>.
/// @retval
/// TSNC_ERROR_OUT_OF_BOUNDS            The operation failed because <c>preset</c> was not set to a valid value.
///
/// @ingroup tsnc
TSNC_INTERFACE tsncCompressGetOptionsForPreset(TsncCompressQualityPreset preset, TsncCompressParameters* outOptions);

/// Get the size (in bytes) required for the data for a specified texture description.
///
/// @param [in]  description            A pointer to a <c>TsncCompressTextureDescription</c> structure.
/// @param [out] outSize                The address of a 64bit quantity which will be written with the size of the data for the given description.
///
/// @retval
/// TSNC_OK                             The operation completed successfully.
/// @retval
/// TSNC_ERROR_NULL_POINTER             The operation failed because <c>description</c> or <c>outSize</c> was <c>NULL</c>.
/// @retval
/// TSNC_ERROR_OUT_OF_BOUNDS            The operation failed because a field of <c>description</c> value was out of bounds.
/// @retval
/// TSNC_ERROR_INVALID_ARGUMENT         The operation failed because a field of <c>description</c> value was invalid.
///
/// @ingroup tsnc
TSNC_INTERFACE tsncCompressGetCompressedBufferSize(const TsncCompressTextureDescription* description, size_t* outSize);

/// Create a compression context for a D3D12 device.
///
/// This function will create resources for training. To free them call <c>tsncCompressContextCreate</c> when the
/// <c>TsncCompressContext</c> is no longer required.
///
/// @param [in]  contextParameters      A pointer to a <c>TsncContextParameters</c> structure describing the context.
/// @param [out] outContext             The address of a <c>TsncCompressContext</c> structure to populate.
///
/// @retval
/// TSNC_OK                             The operation completed successfully.
/// @retval
/// TSNC_ERROR_NULL_POINTER             The operation failed because <c>contextParameters</c> or <c>outContext</c> was NULL.
/// @retval
/// TSNC_ERROR_INVALID_ARGUMENT         The operation failed because the <c>device</c> field of <c>TsncContextParameters</c> was NULL.
///
/// @ingroup tsnc
TSNC_INTERFACE tsncCompressContextCreate(const TsncContextParameters* contextParameters, TsncCompressContext* outContext);

/// Get the required size (in bytes) for a texture bundle compressed with the
/// parameters parameter provided.
///
/// @param [in]  parameters             A pointer to a <c>TsncCompressParameters</c> structure that contains the compression parameters.
/// @param [in]  inputTextures          A pointer to a <c>TsncCompressTextureCollection</c> structure that contains the input texture collection to compress.
/// @param [out] outSize                The address of a 64bit quantity which will be written with the size of the data for the resulting texture bundle.
///
/// @retval
/// TSNC_OK                             The operation completed successfully.
/// @retval
/// TSNC_ERROR_NULL_POINTER             The operation failed because <c>context</c>, <c>options</c>, <c>inputTextures</c> or <c>outTextureBundle</c> was NULL.
/// @retval
/// TSNC_ERROR_INVALID_ARGUMENT         The operation failed because the input image or aggregate channel count was outside the supported range.
/// @retval
/// TSNC_ERROR_INVALID_ARGUMENT         The operation failed because an invalid <c>depth</c> value was specified in <c>options</c>.

/// @ingroup tsnc
TSNC_INTERFACE tsncCompressGetCompressedBundleDataSize(const TsncCompressParameters* parameters, const TsncCompressTextureCollection* inputTextures, size_t* outSize);

/// Perform the compression process for a set of input textures using the
/// supplied compress context.
///
/// This function kicks work to the GPU described by the D3D12 device specified
/// during <c>context</c> creation. It is also syncrhonous, and will wait on
/// the CPU until the GPU work is completed and the <c>outTextureBundle</c> is
/// then assembled.
///
/// This is equivalent to calling the following in order:
///     <c>tsncCompressAsync</c>
///     <c>tsncCompressWaitAsync</c>
///
/// If you want to asynchrously compress textures, you can use the async
/// variants of this function.
///
/// @param [in]  context                A pointer to a <c>TsncCompressContext</c> structure that was created using <c>tsncCompressContextCreate</c>.
/// @param [in]  parameters             A pointer to a <c>TsncCompressParameters</c> structure that contains the compression parameters.
/// @param [in]  inputTextures          A pointer to a <c>TsncCompressTextureCollection</c> structure that contains the input texture collection to compress.
/// @param [out] outTextureBundle       A pointer to a <c>TsncTextureBundle</c> structure that will contain the compressed input textures.
///
/// @retval
/// TSNC_OK                             The operation completed successfully.
/// @retval
/// TSNC_ERROR_NULL_POINTER             The operation failed because <c>context</c>, <c>options</c>, <c>inputTextures</c> or <c>outTextureBundle</c> was NULL.
/// @retval
/// TSNC_ERROR_INVALID_ARGUMENT         The operation failed because the input image or aggregate channel count was outside the supported range.
/// @retval
/// TSNC_ERROR_INVALID_ARGUMENT         The operation failed because an invalid <c>depth</c> value was specified in <c>options</c>.
/// @retval
/// TSNC_ERROR_DX12                     The operation failed because of a DX12 error.
///
/// @ingroup tsnc
TSNC_INTERFACE tsncCompress(TsncCompressContext*                 context,
                            const TsncCompressParameters*        parameters,
                            const TsncCompressTextureCollection* inputTextures,
                            void*                                dataBuffer,
                            size_t                               dataBufferSize,
                            TsncTextureBundle*                   outTextureBundle);

/// Perform the compression process for a set of input textures using the
/// supplied compress context. Kick the GPU and return immediately, do not block
/// the calling thread for the GPU to return. A call to this function should be
/// paired with a call to <c>tsncCompressWaitAsync</c>.
///
/// @param [in]  context                A pointer to a <c>TsncCompressContext</c> structure that was created using <c>tsncCompressContextCreate</c>.
/// @param [in]  parameters             A pointer to a <c>TsncCompressParameters</c> structure that contains the compression parameters.
/// @param [in]  inputTextures          A pointer to a <c>TsncCompressTextureCollection</c> structure that contains the input texture collection to compress.
///
/// @retval
/// TSNC_OK                             The operation completed successfully.
/// @retval
/// TSNC_ERROR_NULL_POINTER             The operation failed because <c>context</c>, <c>options</c> or <c>inputTextures</c> was NULL.
/// @retval
/// TSNC_ERROR_INVALID_ARGUMENT         The operation failed because the input image or aggregate channel count was outside the supported range.
/// @retval
/// TSNC_ERROR_INVALID_ARGUMENT         The operation failed because an invalid <c>depth</c> value was specified in <c>options</c>.
/// @retval
/// TSNC_ERROR_DX12                     The operation failed because of a DX12 error.
///
/// @ingroup tsnc
TSNC_INTERFACE tsncCompressAsync(TsncCompressContext* context, const TsncCompressParameters* parameters, const TsncCompressTextureCollection* inputTextures);

/// Wait for the the GPU work kicked from a call to <c>tsncCompressAsync</c>.
///
/// @param [in]  context                A pointer to a <c>TsncCompressContext</c> structure that was created using <c>tsncCompressContextCreate</c>.
/// @param [out] outTextureBundle       A pointer to a <c>TsncTextureBundle</c> structure that will contain the compressed input textures.
///
/// @retval
/// TSNC_OK                             The operation completed successfully.
/// @retval
/// TSNC_ERROR_NULL_POINTER             The operation failed because <c>context</c> or <c>outTextureBundle</c> was NULL.
/// @retval
/// TSNC_ERROR_DX12                     The operation failed because of a DX12 error.
///
/// @ingroup tsnc
TSNC_INTERFACE tsncCompressWaitAsync(TsncCompressContext* context, void* dataBuffer, size_t dataBufferSize, TsncTextureBundle* outTextureBundle);

/// Destroy a compression context.
///
/// This function will release all resources created by the matching <c>tsncCompressContextCreate</c> call.
///
/// @param [in]  context                The address of a <c>TsncCompressContext</c> structure to destroy.
///
/// @retval
/// TSNC_OK                             The operation completed successfully.
/// @retval
/// TSNC_ERROR_NULL_POINTER             The operation failed because <c>contextParameters</c> or <c>outContext</c> was NULL.
/// @retval
/// TSNC_ERROR_INVALID_ARGUMENT         The operation failed because the <c>device</c> field of <c>TsncContextParameters</c> was NULL.
///
/// @ingroup tsnc
TSNC_INTERFACE tsncCompressContextDestroy(TsncCompressContext* context);

#ifdef __cplusplus
}
#endif  // #ifdef __cplusplus
