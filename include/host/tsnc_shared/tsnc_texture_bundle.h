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

#include <host/tsnc_shared/tsnc_texture.h>
#include <host/tsnc_shared/tsnc_types.h>

/// The maximum number of latent space surfaces comprising a texture bundle.
///
/// @ingroup tsnc
#define TSNC_TEXTURE_BUNDLE_MAX_LATENTS (4)

/// The maximum number of layers in the decoder preceptron.
///
/// @ingroup tsnc
#define TSNC_TEXTURE_BUNDLE_MAX_LAYERS (3)

/// The number of channels in each packed RGB output texture.
///
/// @ingroup tsnc
#define TSNC_MAX_CHANNELS_PER_TEXTURE (3)

/// A definition representing the maximum size of a texture bundle structure in DWORDS.
///
/// @ingroup tsnc
#define TSNC_TEXTURE_BUNDLE_MAX_DWORDS (256)

/// The format of quantities in various TSNC data.
///
/// @ingroup tsnc
typedef enum TsncValueFormat
{
    TSNC_VALUE_FORMAT_UNKNOWN = -1,  //< The value format is unknown.
    TSNC_VALUE_FORMAT_FLOAT32 = 0,   //< The value format used is an IEEE-754 32bit floating point value.
    TSNC_VALUE_FORMAT_FLOAT16 = 1,   //< The value format used is a 16bit floating point value.
    TSNC_VALUE_FORMAT_UINT8   = 2    //< The value format used is an 8bit unsigned integer.
} TsncValueFormat;

/// The type of activation function used in the TSNC model layers.
///
/// @ingroup tsnc
typedef enum TsncActiviationFunction
{
    TSNC_ACTIVATION_FUNCTION_RELU = 0,  ///< The activation function used is a rectified linear unit (ReLU).
    TSNC_ACTIVATION_FUNCTION_SILU = 1,  ///< The activation function used is a sigmoid linear unit (SiLU).
    TSNC_ACTIVATION_FUNCTION_GELU = 2   ///< The activation function used is a gaussian error linear unit (GeLU).
} TsncActiviationFunction;

/// A typedef representing a handle to a network layer.
///
/// @ingroup tsnc
TSNC_FORWARD_DECLARE_STRUCT(TsncNetworkLayer);

/// A typedef representing a handle to a latent space surface.
///
/// @ingroup tsnc
TSNC_FORWARD_DECLARE_STRUCT(TsncLatentSurface);

/// A structure encapsulating the description of a complete texture bundle.
///
/// A texture bundle is comprised of a collection of latent space textures, as
/// well as an array of network layers. The network layers present the weights
/// and biases that form a layer in the multi-layer perceptron.
///
/// @ingroup tsnc
typedef struct TsncTextureBundle
{
    uint32_t dwords[TSNC_TEXTURE_BUNDLE_MAX_DWORDS];  ///< A set of opaque DWORDs containing the texture bundle.
} TsncTextureBundle;

#ifdef __cplusplus
extern "C"
{
#endif  // #ifdef __cplusplus

/// Create a TSNC texture bundle from a buffer of memory.
///
/// The memory buffer should remain live for the duration of the <c>TsncTextureBundle</c> that is
/// created. This is because the texture bundle indirects into the contents of the buffer, in
/// order to avoid performing extranous memory copies.
///
/// If the calling code wants the API to behave as-if it took a deep copy of <c>buffer</c>, this
/// can be acheived by the calling code performing a memcpy before making a call to this function.
///
/// @param [in]  buffer                 A pointer to a buffer of memory containing serialized a TSNC texture bundle.
/// @param [in]  bufferSize             The size (in bytes) of the buffer pointed to by <c>buffer</c>.
/// @param [out] outTextureBundle       A pointer to a <c>TsncTextureBundle</c> structure that will be populated.
///
/// @retval
/// TSNC_OK                             The operation completed successfully.
/// @retval
/// TSNC_ERROR_NULL_POINTER             The operation failed due to a <c>NULL</c> pointer being passed in <c>buffer</c> or <c>outTextureBundle</c>.
/// @retval
/// TSNC_ERROR_INVALID_FORMAT           The operation failed bacause the contents of <c>buffer</c> was not a valid TSNC texture bundle.
///
/// @ingroup tsnc
TSNC_INTERFACE tsncTextureBundleCreateFromBuffer(const void* buffer, size_t bufferSize, TsncTextureBundle* outTextureBundle);

/// Get the 64bit hash value for the texture bundle.
///
/// @param [in]  textureBundle          A pointer to the texture bundle
/// @param [out] outHash                A pointer to a uint64_t which will be written with the hash value for the texture bundle.
///
/// @retval
/// TSNC_OK                             The operation completed successfully.
/// @retval
/// TSNC_ERROR_NULL_POINTER             The operation failed due to a <c>NULL</c> pointer being passed in <c>textureBundle</c> or <c>outHash</c>.
///
/// @ingroup tsnc
TSNC_INTERFACE tsncTextureBundleGetHash(const TsncTextureBundle* textureBundle, uint64_t* outHash);

/// Set the 64-bit hash value for the texture bundle.
///
/// @param [in]  textureBundle          A pointer to the texture bundle
/// @param [in]  hash                   The hash value for the texture bundle
///
/// @retval
/// TSNC_OK                             The operation completed successfully.
/// @retval
/// TSNC_ERROR_NULL_POINTER             The operation failed due to a <c>NULL</c> pointer being passed in <c>textureBundle</c>.
///
/// @ingroup tsnc
TSNC_INTERFACE tsncTextureBundleSetHash(TsncTextureBundle* textureBundle, uint64_t hash);

/// Get the activation function specified in training.
///
/// @param [in]  textureBundle          A pointer to the texture bundle
/// @param [out] outActivationFunction  The activation function used by the bundle
///
/// @retval
/// TSNC_OK                             The operation completed successfully.
/// @retval
/// TSNC_ERROR_NULL_POINTER             The operation failed due to a <c>NULL</c> pointer being passed in <c>textureBundle</c> or <c>outActivationFunction</c>.
///
/// @ingroup tsnc
TSNC_INTERFACE tsncTextureBundleGetActivationFunction(const TsncTextureBundle* textureBundle, TsncActiviationFunction* outActivationFunction);

/// Set the activation function used during training.
///
/// @param [in]  textureBundle          A pointer to the texture bundle
/// @param [in]  activationFunction     The activation function to texture bundle
///
/// @retval
/// TSNC_OK                             The operation completed successfully.
/// @retval
/// TSNC_ERROR_NULL_POINTER             The operation failed due to a <c>NULL</c> pointer being passed in <c>textureBundle</c>.
/// @retval
/// TSNC_ERROR_MISSING_ARGUMENT         The operation failed because <c>activationFunction</c> was not valid.
///
/// @ingroup tsnc
TSNC_INTERFACE tsncTextureBundleSetActivationFunction(TsncTextureBundle* textureBundle, TsncActiviationFunction activationFunction);

/// Get the number of output textures encoded in the texture bundle.
///
/// @param [in]  textureBundle          A pointer to the texture bundle.
/// @param [out] outTextureCount        The number of output textures encoded in the texture bundle.
///
/// @retval
/// TSNC_OK                             The operation completed successfully.
/// @retval
/// TSNC_ERROR_NULL_POINTER             The operation failed due to a <c>NULL</c> pointer being passed in <c>textureBundle</c> or <c>outTextureCount</c>.
/// @retval
/// TSNC_ERROR_INVALID_FORMAT           The operation failed because the texture bundle does not contain a valid output layer.
///
/// @ingroup tsnc
TSNC_INTERFACE tsncTextureBundleGetOutputTextureCount(const TsncTextureBundle* textureBundle, uint32_t* outTextureCount);

/// Get the count of latent surfaces in the texture bundle.
///
/// @param [in]  textureBundle          A pointer to the texture bundle
/// @param [out] outLatentCount         The count of latent surfaces stored in the texture bundle
///
/// @retval
/// TSNC_OK                             The operation completed successfully.
/// @retval
/// TSNC_ERROR_NULL_POINTER             The operation failed due to a <c>NULL</c> pointer being passed in <c>textureBundle</c> or <c>outLatentCount</c>.
///
/// @ingroup tsnc
TSNC_INTERFACE tsncTextureBundleGetLatentCount(const TsncTextureBundle* textureBundle, uint32_t* outLatentCount);

/// Set the count of latent surfaces in the texture bundle.
///
/// @param [in]  textureBundle          A pointer to the texture bundle
/// @param [in]  latentCount            The count of latent surfaces stored in the texture bundle
///
/// @retval
/// TSNC_OK                             The operation completed successfully.
/// @retval
/// TSNC_ERROR_NULL_POINTER             The operation failed due to a <c>NULL</c> pointer being passed in <c>textureBundle</c>.
/// @retval
/// TSNC_ERROR_OUT_OF_BOUNDS            The operation failed because <c>latentCount</c> was too large.
///
/// @ingroup tsnc
TSNC_INTERFACE tsncTextureBundleSetLatentCount(TsncTextureBundle* textureBundle, uint32_t latentCount);

/// Get a latent surface at a specified index in the texture bundle.
///
/// @param [in]  textureBundle          A pointer to the texture bundle
/// @param [in]  latentIndex            The zero-based index of the latent surface to retrieve.
/// @param [out] outLatent              A pointer that receives the requested latent surface.
///
/// @retval
/// TSNC_OK                             The operation completed successfully.
/// @retval
/// TSNC_ERROR_NULL_POINTER             The operation failed due to a <c>NULL</c> pointer being passed in <c>textureBundle</c> or <c>outLatentCount</c>.
///
/// @ingroup tsnc
TSNC_INTERFACE tsncTextureBundleGetLatentSurfaceAtIndex(const TsncTextureBundle* textureBundle, uint32_t latentIndex, TsncLatentSurface** outLatent);

/// Gets the format of weights/biases for the MLP network.
///
/// @param [in]   textureBundle         A pointer to the texture bundle
/// @param [out]  outValueFormat        The format of weights/biases in the network. See <c>TsncValueFormat</c>.
///
/// @retval
/// TSNC_OK                             The operation completed successfully.
/// @retval
/// TSNC_ERROR_NULL_POINTER             The operation failed due to a <c>NULL</c> pointer being passed in <c>textureBundle</c> or <c>outValueFormat</c>.
///
/// @ingroup tsnc
TSNC_INTERFACE tsncTextureBundleGetNetworkFormat(const TsncTextureBundle* textureBundle, TsncValueFormat* outValueFormat);

/// Set the format of weights/biases for the MLP network.
///
/// @param [in]  textureBundle          A pointer to the texture bundle
/// @param [in]  valueFormat            The format of weights/biases in the network. See <c>TsncValueFormat</c>.
///
/// @retval
/// TSNC_OK                             The operation completed successfully.
/// @retval
/// TSNC_ERROR_NULL_POINTER             The operation failed due to a <c>NULL</c> pointer being passed in <c>textureBundle</c>.
/// @retval
/// TSNC_ERROR_INVALID_ARGUMENT         The operation failed because <c>valueFormat</c> was invalid.
///
/// @ingroup tsnc
TSNC_INTERFACE tsncTextureBundleSetNetworkFormat(TsncTextureBundle* textureBundle, TsncValueFormat valueFormat);

/// Gets the number of layers of the MLP network.
///
/// @param [in]  textureBundle          A pointer to the texture bundle
/// @param [out] outLayerCount          The count of layers in the MLP network
///
/// @retval
/// TSNC_OK                             The operation completed successfully.
/// @retval
/// TSNC_ERROR_NULL_POINTER             The operation failed due to a <c>NULL</c> pointer being passed in <c>textureBundle</c> or <c>outLayerCount</c>.
///
/// @ingroup tsnc
TSNC_INTERFACE tsncTextureBundleGetNetworkLayerCount(const TsncTextureBundle* textureBundle, uint32_t* outLayerCount);

/// Sets the number of layers of the MLP network.
///
/// @param [in]  textureBundle          A pointer to the texture bundle
/// @param [in]  layerCount             The count of layers in the MLP network
///
/// @retval
/// TSNC_OK                             The operation completed successfully.
/// @retval
/// TSNC_ERROR_NULL_POINTER             The operation failed due to a <c>NULL</c> pointer being passed in <c>textureBundle</c>.
///
/// @ingroup tsnc
TSNC_INTERFACE tsncTextureBundleSetNetworkLayerCount(TsncTextureBundle* textureBundle, uint32_t layerCount);

/// Gets an MLP network layer at a given index.
///
/// @param [in]  textureBundle          A pointer to the texture bundle
/// @param [in]  layerIndex             The zero-based index of the layer being requested
/// @param [out] outLayer               A pointer to the layer requested
///
/// @retval
/// TSNC_OK                             The operation completed successfully.
/// @retval
/// TSNC_ERROR_NULL_POINTER             The operation failed due to a <c>NULL</c> pointer being passed in <c>textureBundle</c> or <c>outLayer</c>.
/// @retval
/// TSNC_ERROR_OUT_OF_BOUNDS            The operation failed due to <c>layerIndex</c> exceeding the layer count.
///
/// @ingroup tsnc
TSNC_INTERFACE tsncTextureBundleGetNetworkLayerAtIndex(const TsncTextureBundle* textureBundle, uint32_t layerIndex, TsncNetworkLayer** outLayer);

/// Gets an array of MLP network layers.
///
/// @param [in]  textureBundle          A pointer to the texture bundle
/// @param [in]  layerCount             The number of layers being requested starting at layer zero.
/// @param [out] outLayers              A pointer to the array of MLP network layers requested
///
/// @retval
/// TSNC_OK                             The operation completed successfully.
/// @retval
/// TSNC_ERROR_NULL_POINTER             The operation failed due to a <c>NULL</c> pointer being passed in <c>textureBundle</c> or <c>outLayers</c>.
///
/// @ingroup tsnc
TSNC_INTERFACE tsncTextureBundleGetNetworkLayers(const TsncTextureBundle* textureBundle, uint32_t layerCount, TsncNetworkLayer** outLayers);

/// Gets the output count of a specific MLP network layer.
///
/// @param [in]  networkLayer           A pointer to MLP network layer
/// @param [out] outCount               The output count of the layer
///
/// @retval
/// TSNC_OK                             The operation completed successfully.
/// @retval
/// TSNC_ERROR_NULL_POINTER             The operation failed due to a <c>NULL</c> pointer being passed in <c>networkLayer</c> or <c>outCount</c>.
///
/// @ingroup tsnc
TSNC_INTERFACE tsncNetworkLayerGetOutputCount(const TsncNetworkLayer* networkLayer, uint32_t* outCount);

/// Sets the output count of a specific MLP network layer.
///
/// @param [in]  networkLayer           A pointer to MLP network layer
/// @param [in]  width                  The output count of the layer.
///
/// @retval
/// TSNC_OK                             The operation completed successfully.
/// @retval
/// TSNC_ERROR_NULL_POINTER             The operation failed due to a <c>NULL</c> pointer being passed in <c>networkLayer</c>.
///
/// @ingroup tsnc
TSNC_INTERFACE tsncNetworkLayerSetOutputCount(TsncNetworkLayer* networkLayer, uint32_t width);

/// Gets the input count of a specific MLP network layer.
///
/// @param [in]  networkLayer           A pointer to MLP network layer
/// @param [out] outCount              The input count of the layer
///
/// @retval
/// TSNC_OK                             The operation completed successfully.
/// @retval
/// TSNC_ERROR_NULL_POINTER             The operation failed due to a <c>NULL</c> pointer being passed in <c>networkLayer</c> or <c>outCount</c>.
///
/// @ingroup tsnc
TSNC_INTERFACE tsncNetworkLayerGetInputCount(const TsncNetworkLayer* networkLayer, uint32_t* outCount);

/// Sets the input count of a specific MLP network layer.
///
/// @param [in]  networkLayer           A pointer to MLP network layer
/// @param [in]  height                 The input count of the layer
///
/// @retval
/// TSNC_OK                             The operation completed successfully.
/// @retval
/// TSNC_ERROR_NULL_POINTER             The operation failed due to a <c>NULL</c> pointer being passed in <c>networkLayer</c>.
///
/// @ingroup tsnc
TSNC_INTERFACE tsncNetworkLayerSetInputCount(TsncNetworkLayer* networkLayer, uint32_t height);

/// Gets the format of a network layer's weights and biases.
///
/// @param [in]  networkLayer           A pointer to MLP network layer
/// @param [out] outFormat              The format of weights/biases in the MLP network layer, either TSNC_VALUE_FORMAT_FLOAT16 or TSNC_VALUE_FORMAT_FLOAT32
///
/// @retval
/// TSNC_OK                             The operation completed successfully.
/// @retval
/// TSNC_ERROR_NULL_POINTER             The operation failed due to a <c>NULL</c> pointer being passed in <c>networkLayer</c> or <c>outFormat</c>.
///
/// @ingroup tsnc
TSNC_INTERFACE tsncNetworkLayerGetFormat(const TsncNetworkLayer* networkLayer, TsncValueFormat* outFormat);

/// Sets the format of a network layer's weights and biases.
///
/// @param [in]  networkLayer           A pointer to MLP network layer
/// @param [in]  format                 The format of weights/biases in the MLP network layer, either TSNC_VALUE_FORMAT_FLOAT16 or TSNC_VALUE_FORMAT_FLOAT32.
///
/// @retval
/// TSNC_OK                             The operation completed successfully.
/// @retval
/// TSNC_ERROR_NULL_POINTER             The operation failed due to a <c>NULL</c> pointer being passed in <c>networkLayer</c>.
///
/// @ingroup tsnc
TSNC_INTERFACE tsncNetworkLayerSetFormat(TsncNetworkLayer* networkLayer, TsncValueFormat format);

/// Gets the count of weights for the specified MLP network layer
///
/// @param [in]  networkLayer           A pointer to MLP network layer
/// @param [out] outWeightCount         The count of weights for the MLP network layer
///
/// @retval
/// TSNC_OK                             The operation completed successfully.
/// @retval
/// TSNC_ERROR_NULL_POINTER             The operation failed due to a <c>NULL</c> pointer being passed in <c>networkLayer</c> or <c>outWeightCount</c>.
///
/// @ingroup tsnc
TSNC_INTERFACE tsncNetworkLayerGetWeightCount(const TsncNetworkLayer* networkLayer, uint32_t* outWeightCount);

/// Gets the count of biases for the specified MLP network layer
///
/// @param [in]  networkLayer           A pointer to MLP network layer
/// @param [out] outBiasCount           The count of biases for the MLP network layer
///
/// @retval
/// TSNC_OK                             The operation completed successfully.
/// @retval
/// TSNC_ERROR_NULL_POINTER             The operation failed due to a <c>NULL</c> pointer being passed in <c>networkLayer</c> or <c>outBiasCount</c>.
///
/// @ingroup tsnc
TSNC_INTERFACE tsncNetworkLayerGetBiasCount(const TsncNetworkLayer* networkLayer, uint32_t* outBiasCount);

/// Gets a pointer to the weights for a specific MLP network layer
///
/// @param [in]  networkLayer           A pointer to MLP network layer
/// @param [out] outBuffer              A pointer to the buffer of weights
///
/// @retval
/// TSNC_OK                             The operation completed successfully.
/// @retval
/// TSNC_ERROR_NULL_POINTER             The operation failed due to a <c>NULL</c> pointer being passed in <c>networkLayer</c> or <c>outBuffer</c>.
///
/// @ingroup tsnc
TSNC_INTERFACE tsncNetworkLayerGetWeights(const TsncNetworkLayer* networkLayer, void** outBuffer);

/// Sets a buffer of weights for a specific MLP network layer
///
/// @param [in]  networkLayer           A pointer to MLP network layer
/// @param [in]  buffer                 A pointer to the buffer of weights
/// @param [in]  weightCount            The number of weights in the memory buffer pointed to by <c>buffer</c>
///
/// @retval
/// TSNC_OK                             The operation completed successfully.
/// @retval
/// TSNC_ERROR_NULL_POINTER             The operation failed due to a <c>NULL</c> pointer being passed in <c>networkLayer</c> or <c>buffer</c>.
/// @retval
/// TSNC_ERROR_INVALID_ARGUMENT         The operation failed because <c>weightCount</c> was 0.
///
/// @ingroup tsnc
TSNC_INTERFACE tsncNetworkLayerSetWeights(TsncNetworkLayer* networkLayer, void* buffer, uint32_t weightCount);

/// Gets a pointer to the biases for a specific MLP network layer
///
/// @param [in]  networkLayer           A pointer to MLP network layer
/// @param [out] outBuffer              A pointer to the buffer of biases returned from the function
///
/// @retval
/// TSNC_OK                             The operation completed successfully.
/// @retval
/// TSNC_ERROR_NULL_POINTER             The operation failed due to a <c>NULL</c> pointer being passed in <c>networkLayer</c> or <c>outBuffer</c>.
///
/// @ingroup tsnc
TSNC_INTERFACE tsncNetworkLayerGetBiases(const TsncNetworkLayer* networkLayer, void** outBuffer);

/// Sets a buffer of biases for a specific MLP network layer
///
/// @param [in]  networkLayer           A pointer to MLP network layer
/// @param [in]  buffer                 A pointer to the buffer of weights
/// @param [in]  biasCount              The number of biases in the memory buffer pointed to by <c>buffer</c>
///
/// @retval
/// TSNC_OK                             The operation completed successfully.
/// @retval
/// TSNC_ERROR_NULL_POINTER             The operation failed due to a <c>NULL</c> pointer being passed in <c>networkLayer</c> or <c>buffer</c>.
/// @retval
/// TSNC_ERROR_INVALID_ARGUMENT         The operation failed because <c>biasCount</c> was 0.
///
/// @ingroup tsnc
TSNC_INTERFACE tsncNetworkLayerSetBiases(TsncNetworkLayer* networkLayer, void* buffer, uint32_t biasCount);

/// Gets the width in pixels of a latent surface
///
/// @param [in]  latentSurface          A pointer to a latent surface
/// @param [out] outWidth               The width of the latent surface
///
/// @retval
/// TSNC_OK                             The operation completed successfully.
/// @retval
/// TSNC_ERROR_NULL_POINTER             The operation failed due to a <c>NULL</c> pointer being passed in <c>latentSurface</c> or <c>outWidth</c>.
///
/// @ingroup tsnc
TSNC_INTERFACE tsncLatentSurfaceGetWidth(const TsncLatentSurface* latentSurface, uint32_t* outWidth);

/// Set the width in pixels of a latent surface
///
/// @param [out] latentSurface          A pointer to a latent surface to set the width for.
/// @param [in]  width                  The width of the latent surface.
///
/// @retval
/// TSNC_OK                             The operation completed successfully.
/// @retval
/// TSNC_ERROR_NULL_POINTER             The operation failed due to a <c>NULL</c> pointer being passed in <c>latentSurface</c>.
/// @retval
/// TSNC_ERROR_OUT_OF_BOUNDS            The operation failed because <c>width</c> exceeded <c>TSNC_TEXTURE_MAX_WIDTH</c>.
///
/// @ingroup tsnc
TSNC_INTERFACE tsncLatentSurfaceSetWidth(TsncLatentSurface* latentSurface, uint32_t width);

/// Gets the height in pixels of a latent surface
///
/// @param [in]  latentSurface          A pointer to a latent surface
/// @param [out] outHeight              The height of the latent surface
///
/// @retval
/// TSNC_OK                             The operation completed successfully.
/// @retval
/// TSNC_ERROR_NULL_POINTER             The operation failed due to a <c>NULL</c> pointer being passed in <c>latentSurface</c> or <c>outHeight</c>.
///
/// @ingroup tsnc
TSNC_INTERFACE tsncLatentSurfaceGetHeight(const TsncLatentSurface* latentSurface, uint32_t* outHeight);

/// Set the height in pixels of a latent surface
///
/// @param [out] latentSurface          A pointer to a latent surface to set the height for.
/// @param [in]  height                 The height of the latent surface.
///
/// @retval
/// TSNC_OK                             The operation completed successfully.
/// @retval
/// TSNC_ERROR_NULL_POINTER             The operation failed due to a <c>NULL</c> pointer being passed in <c>latentSurface</c>.
/// @retval
/// TSNC_ERROR_OUT_OF_BOUNDS            The operation failed because <c>height</c> exceeded <c>TSNC_TEXTURE_MAX_HEIGHT</c>.
///
/// @ingroup tsnc
TSNC_INTERFACE tsncLatentSurfaceSetHeight(TsncLatentSurface* latentSurface, uint32_t height);

/// Gets the format of a latent surface
///
/// @param [in]  latentSurface          A pointer to a latent surface
/// @param [out] outTextureFormat       The format of the latent surface, typically TSNC_TEXTURE_FORMAT_BC1
///
/// @retval
/// TSNC_OK                             The operation completed successfully.
/// @retval
/// TSNC_ERROR_NULL_POINTER             The operation failed due to a <c>NULL</c> pointer being passed in <c>latentSurface</c> or <c>outTextureFormat</c>.
///
/// @ingroup tsnc
TSNC_INTERFACE tsncLatentSurfaceGetFormat(const TsncLatentSurface* latentSurface, TsncTextureFormat* outTextureFormat);

/// Set the format of a latent surface.
///
/// @param [in, out] latentSurface      A pointer to the latent surface to update.
/// @param [in]      format             The texture format to assign to the latent surface.
///
/// @retval
/// TSNC_OK                             The operation completed successfully.
/// @retval
/// TSNC_ERROR_NULL_POINTER             The operation failed because <c>latentSurface</c> was NULL.
/// @retval
/// TSNC_ERROR_INVALID_ARGUMENT         The parameter <c>format</c> was not valid.
///
/// @ingroup tsnc
TSNC_INTERFACE tsncLatentSurfaceSetFormat(TsncLatentSurface* latentSurface, TsncTextureFormat format);

/// Gets the mip count of the a latent surface
///
/// @param [in]  latentSurface          A pointer to a latent surface
/// @param [out] outMipCount            The number of mips in the surfaces mip chain
///
/// @retval
/// TSNC_OK                             The operation completed successfully.
/// @retval
/// TSNC_ERROR_NULL_POINTER             The operation failed due to a <c>NULL</c> pointer being passed in <c>latentSurface</c> or <c>outMipCount</c>.
///
/// @ingroup tsnc
TSNC_INTERFACE tsncLatentSurfaceGetMipCount(const TsncLatentSurface* latentSurface, uint32_t* outMipCount);

/// Set the number of mip levels in a latent surface.
///
/// @param [in, out] latentSurface      A pointer to the latent surface to update.
/// @param [in]      mipCount           The number of mip levels in the latent surface.
///
/// @retval
/// TSNC_OK                             The operation completed successfully.
/// @retval
/// TSNC_ERROR_NULL_POINTER             The operation failed because <c>latentSurface</c> was NULL.
/// @retval
/// TSNC_ERROR_OUT_OF_BOUNDS            The parameter <c>mipCount</c> exceeded the maximum number of supported mip levels.
///
/// @ingroup tsnc
TSNC_INTERFACE tsncLatentSurfaceSetMipCount(TsncLatentSurface* latentSurface, uint32_t mipCount);

/// Set the offsets of the mip levels in a latent surface data buffer.
///
/// @param [in, out] latentSurface      A pointer to the latent surface to update.
/// @param [in]      mipCount           The number of elements in <c>mipOffsets</c>.
/// @param [in]      mipOffsets         A pointer to the byte offsets for each mip level.
///
/// @retval
/// TSNC_OK                             The operation completed successfully.
/// @retval
/// TSNC_ERROR_NULL_POINTER             The operation failed because <c>latentSurface</c> or <c>mipOffsets</c> was NULL.
/// @retval
/// TSNC_ERROR_OUT_OF_BOUNDS            The parameter <c>mipCount</c> exceeded the maximum number of supported mip levels.
///
/// @ingroup tsnc
TSNC_INTERFACE tsncLatentSurfaceSetMipOffsets(TsncLatentSurface* latentSurface, uint32_t mipCount, uint32_t* mipOffsets);

/// Gets the size in bytes including all mips of a latent surface
///
/// @param [in]  latentSurface          A pointer to a latent surface
/// @param [out] outDataSize            The size in bytes of the latent surface
///
/// @retval
/// TSNC_OK                             The operation completed successfully.
/// @retval
/// TSNC_ERROR_NULL_POINTER             The operation failed due to a <c>NULL</c> pointer being passed in <c>latentSurface</c> or <c>outDataSize</c>.
///
/// @ingroup tsnc
TSNC_INTERFACE tsncLatentSurfaceGetDataSize(const TsncLatentSurface* latentSurface, size_t* outDataSize);

/// Gets the pointer to the raw data of the latent surface including all mips
///
/// @param [in]  latentSurface          A pointer to a latent surface
/// @param [out] outBuffer              A pointer to the raw values stored in the latent surface
///
/// @retval
/// TSNC_OK                             The operation completed successfully.
/// @retval
/// TSNC_ERROR_NULL_POINTER             The operation failed due to a <c>NULL</c> pointer being passed in <c>latentSurface</c> or <c>outBuffer</c>.
///
/// @ingroup tsnc
TSNC_INTERFACE tsncLatentSurfaceGetData(const TsncLatentSurface* latentSurface, void** outBuffer);

/// Set the raw data buffer for a latent surface.
///
/// @param [in, out] latentSurface      A pointer to the latent surface to update.
/// @param [in]      buffer             A pointer to the buffer containing the latent surface data.
/// @param [in]      bufferSize         The size, in bytes, of the buffer pointed to by <c>buffer</c>.
///
/// @retval
/// TSNC_OK                             The operation completed successfully.
/// @retval
/// TSNC_ERROR_NULL_POINTER             The operation failed because <c>latentSurface</c> or <c>buffer</c> was NULL.
/// @retval
/// TSNC_ERROR_INVALID_ARGUMENT         The parameter <c>bufferSize</c> was not valid for the latent surface.
///
/// @ingroup tsnc
TSNC_INTERFACE tsncLatentSurfaceSetData(const TsncLatentSurface* latentSurface, void* buffer, size_t bufferSize);

/// Gets the size in bytes of a specific mip level within a latent surface
///
/// @param [in]  latentSurface          A pointer to a latent surface
/// @param [in]  mipLevel               The zero-based index of the mip level to query.
/// @param [out] outDataSize            The size in bytes of the latent surface
///
/// @retval
/// TSNC_OK                             The operation completed successfully.
/// @retval
/// TSNC_ERROR_NULL_POINTER             The operation failed due to a <c>NULL</c> pointer being passed in <c>latentSurface</c> or <c>outDataSize</c>.
/// @retval
/// TSNC_ERROR_OUT_OF_BOUNDS            The operation failed due to <c>mipLevel</c> exceeding the mip count of the latent surface.
///
/// @ingroup tsnc
TSNC_INTERFACE tsncLatentSurfaceGetDataSizeForMipLevel(const TsncLatentSurface* latentSurface, uint32_t mipLevel, size_t* outDataSize);

/// Gets a pointer to the data for a specific mip level in the latent surface
///
/// @param [in]  latentSurface          A pointer to a latent surface
/// @param [in]  mipLevel               The zero-based index of the mip level to query.
/// @param [out] outBuffer              A pointer to the raw mip values stored at a specific mip level
///
/// @retval
/// TSNC_OK                             The operation completed successfully.
/// @retval
/// TSNC_ERROR_NULL_POINTER             The operation failed due to a <c>NULL</c> pointer being passed in <c>latentSurface</c> or <c>outBuffer</c>.
/// @retval
/// TSNC_ERROR_OUT_OF_BOUNDS            The operation failed due to <c>mipLevel</c> exceeding the mip count of the latent surface.
///
/// @ingroup tsnc
TSNC_INTERFACE tsncLatentSurfaceGetDataForMipLevel(const TsncLatentSurface* latentSurface, uint32_t mipLevel, void** outBuffer);

/// Get the BC1 block data for a specified block position and mip level.
///
/// @param [in]  latentSurface          A pointer to the latent surface to query.
/// @param [in]  mipLevel               The zero-based index of the mip level to query.
/// @param [in]  x                      The zero-based BC1 block x coordinate.
/// @param [in]  y                      The zero-based BC1 block y coordinate.
/// @param [out] dataBlock              An 8-byte buffer that receives the BC1 block data.
///
/// @retval
/// TSNC_OK                             The operation completed successfully.
/// @retval
/// TSNC_ERROR_NULL_POINTER             The operation failed because <c>latentSurface</c> or <c>dataBlock</c> was NULL.
/// @retval
/// TSNC_ERROR_OUT_OF_BOUNDS            The parameter <c>mipLevel</c>, <c>x</c>, or <c>y</c> was out of bounds.
///
/// @ingroup tsnc
TSNC_INTERFACE tsncLatentSurfaceGetDataForBC1Block(const TsncLatentSurface* latentSurface, uint32_t mipLevel, uint32_t x, uint32_t y, uint8_t dataBlock[8]);

/// Get BC1 block aligned rect from unaligned rect
///
/// @param [in]  latentSurface          A pointer to a latent surface to query.
/// @param [in]  mipLevel               The index of the mip level to query.
/// @param [in]  inRect                 The unaligned input rect to align bc1 blocks.
/// @param [out] outRect                The BC1 block aligned rect - clipped to mip size.
///
/// @retval
/// TSNC_OK                             The operation completed successfully.
/// @retval
/// TSNC_ERROR_NULL_POINTER             The operation failed due to a <c>NULL</c> pointer being passed in <c>latentSurface</c> or <c>inRect</c> or <c>outRect</c>.
/// @retval
/// TSNC_ERROR_OUT_OF_BOUNDS            The operation failed bacause <c>mipLevel</c> is too big or <c>inRect.x</c> and/or <c>inRect.y</c> are greater than mip size.
/// @retval
/// TSNC_ERROR_INVALID_ARGUMENT         The operation failed because <c>inRect.w</c> and/or <c>inRect.h</c> are <c>zero</c>.
///
/// @ingroup tsnc
TSNC_INTERFACE tsncLatentSurfaceGetRectilinearTileRectForMipLevel(const TsncLatentSurface* latentSurface, uint32_t mipLevel, const TsncRectangle* inRect, TsncRectangle* outRect);

/// Get BC1 block data size in bytes from block aligned input rect
///
/// @param [in]  latentSurface          A pointer to a latent surface to query.
/// @param [in]  mipLevel               The index of the mip level to query.
/// @param [in]  inRect                 The input rect, can be aligned or unaligned, function will force alignment
/// @param [out] bufferSize             This data size for the tile returned by the function
///
/// @retval
/// TSNC_OK                             The operation completed successfully.
/// @retval
/// TSNC_ERROR_NULL_POINTER             The operation failed due to a <c>NULL</c> pointer being passed in <c>latentSurface</c> or <c>inRect</c> or <c>outDataSize</c>.
/// @retval
/// TSNC_ERROR_OUT_OF_BOUNDS            The operation failed bacause <c>mipLevel</c> is too big or <c>inRect.x</c> and/or <c>inRect.y</c> are greater than mip size.
/// @retval
/// TSNC_ERROR_INVALID_ARGUMENT         The operation failed because <c>inRect.w</c> and/or <c>inRect.h</c> are <c>zero</c>.
///
/// @ingroup tsnc
TSNC_INTERFACE tsncLatentSurfaceGetDataSizeForRectilinearTileForMipLevel(const TsncLatentSurface* latentSurface, uint32_t mipLevel, const TsncRectangle* inRect, size_t* outDataSize);

/// Copies BC1 blocked aligned rectimlinear tile data from mipData to a tile buffer
///
/// @param [in]  latentSurface          A pointer to a latent surface to query.
/// @param [in]  mipLevel               The index of the mip level to query.
/// @param [in]  inRect                 The input rect, can be aligned or unaligned, function will force alignment
/// @param [out] outBuffer              The output tile buffer - must be allocated by the application
///
/// @retval
/// TSNC_OK                             The operation completed successfully.
/// @retval
/// TSNC_ERROR_NULL_POINTER             The operation failed due to a <c>NULL</c> pointer being passed in <c>latentSurface</c> or <c>inRect</c> or <c>outDataSize</c>.
/// @retval
/// TSNC_ERROR_OUT_OF_BOUNDS            The operation failed bacause <c>mipLevel</c> is too big or <c>inRect.x</c> and/or <c>inRect.y</c> are greater than mip size.
/// @retval
/// TSNC_ERROR_INVALID_ARGUMENT         The operation failed because <c>inRect.w</c> and/or <c>inRect.h</c> are <c>zero</c>.
///
/// @ingroup tsnc
TSNC_INTERFACE tsncLatentSurfaceGetRectilinearTileForMipLevel(const TsncLatentSurface* latentSurface, uint32_t mipLevel, const TsncRectangle* inRect, void** outBuffer);

/// A helper function to compute the mip dimensions for a specific mip within a latent surface.
///
/// @param [in]  latentSurface          A pointer to a <c>TsncLatentSurface</c>.
/// @param [in]  mipLevel               The index of the mip level to compute the dimensions for.
/// @param [out] outWidth               The address of a uint32_t value which will contain the width.
/// @param [out] outHeight              The address of a uint32_t value which will contain the height.
///
/// @retval
/// TSNC_OK                             The operation completed successfully.
/// @retval
/// TSNC_ERROR_NULL_POINTER             The operation failed because <c>latentSurface</c>, <c>outWidth</c>, or <c>outHeight</c> was NULL.
/// @retval
/// TSNC_ERROR_OUT_OF_BOUNDS            The parameter <c>mipLevel</c> exceeded the mip count of <c>latentSurface</c>.
///
/// @ingroup tsnc
TSNC_INTERFACE tsncGetMipDimensionsForMipLevel(TsncLatentSurface* latentSurface, uint32_t mipLevel, uint32_t* outWidth, uint32_t* outHeight);

/// Calculate size of buffer required to serialize a texture bundle.
///
/// @param [in]  textureBundle          A pointer to a <c>TsncTextureBundle</c> to measure the serialized size for.
/// @param [out] outBufferSize          A pointer to a size_t that will be written with the measured serialized size of <c>textureBundle</c>.
///
/// @retval
/// TSNC_OK                             The operation completed successfully.
/// @retval
/// TSNC_ERROR_NULL_POINTER             The operation failed due to a <c>NULL</c> pointer being passed in <c>textureBundle</c> or <c>outBufferSize</c>.
///
/// @ingroup tsnc
TSNC_INTERFACE tsncTextureBundleGetBufferSize(const TsncTextureBundle* textureBundle, size_t* outBufferSize);

/// Serialize a texture bundle to a buffer.
///
/// @param [in]  textureBundle          A pointer to a <c>TsncTextureBundle</c> to measure the serialized size for.
/// @param [out] outBuffer              A pointer to a buffer that will contain the serialized texture bundle.
/// @param [out] outBufferSize          The size of the buffer pointed to by <c>outBUffer</c>.
///
/// @retval
/// TSNC_OK                             The operation completed successfully.
/// @retval
/// TSNC_ERROR_NULL_POINTER             The operation failed due to a <c>NULL</c> pointer being passed in <c>textureBundle</c> or <c>outBuffer</c>.
///
/// @ingroup tsnc
TSNC_INTERFACE tsncTextureBundleSerializeToBuffer(const TsncTextureBundle* textureBundle, void* outBuffer, size_t outBufferSize);

/// A helper function to get the size (in bytes) of a specific value format.
///
/// @param [in]  format
///
/// @returns
/// The size (in bytes) of the supplied value type.
///
/// @ingroup tsnc
inline uint32_t tsncGetValueSizeInBytes(TsncValueFormat format)
{
    switch (format)
    {
    case TSNC_VALUE_FORMAT_FLOAT16:
        return sizeof(uint16_t);
    case TSNC_VALUE_FORMAT_FLOAT32:
        return sizeof(float);
    case TSNC_VALUE_FORMAT_UINT8:
        return sizeof(uint8_t);

    default:
        return 0;
    }
}

/// A helper function to compute the buffer size given the number of items, and its format.
///
/// @param [in]  itemCount              The number of items in the buffer.
/// @param [in]  format                 The format of a single element of the buffer.
///
/// @returns
/// The total size (in bytes) of the buffer for the specified configuration. 0 if the format is invalid.
///
/// @ingroup tsnc
inline uint32_t tsncGetLayerBufferSize(uint32_t itemCount, TsncValueFormat format)
{
    return itemCount * tsncGetValueSizeInBytes(format);
}

/// Calculate the destination-buffer size for a converted network layer.
///
/// @param [in]  networkLayer           A pointer to the network layer to convert.
/// @param [out] outTargetSize          A pointer that receives the required destination-buffer size in bytes.
///
/// @retval
/// TSNC_OK                             The operation completed successfully.
/// @retval
/// TSNC_ERROR_NULL_POINTER             The operation failed because <c>networkLayer</c> or <c>outTargetSize</c> was NULL.
///
/// @ingroup tsnc
TSNC_INTERFACE tsncNetworkLayerGetConvertTargetSize(const TsncNetworkLayer* networkLayer, uint32_t* outTargetSize);

/// Convert network-layer weights to the layout used by the fallback FMA path.
///
/// The caller must provide a destination buffer large enough for the converted
/// weights, as returned by <c>tsncNetworkLayerGetConvertTargetSize</c>.
///
/// @param [out] destinationBuffer      A pointer to the buffer that receives the converted weights.
/// @param [in]  networkLayer           A pointer to the network layer to convert.
///
/// @retval
/// TSNC_OK                             The operation completed successfully.
/// @retval
/// TSNC_ERROR_NULL_POINTER             The operation failed because <c>destinationBuffer</c> or <c>networkLayer</c> was NULL.
///
/// @ingroup tsnc
TSNC_INTERFACE tsncNetworkLayerConvert(void* destinationBuffer, const TsncNetworkLayer* networkLayer);

#ifdef __cplusplus
}
#endif  // #ifdef __cplusplus
