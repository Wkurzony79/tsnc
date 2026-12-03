[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; Functions

# Intel® Texture Set Neural Compression (TSNC) SDK Functions

## Texture bundle

| Function | Description |
|---|---|
| [`tsncTextureBundleCreateFromBuffer`](tsncTextureBundleCreateFromBuffer.md) | Create a TSNC texture bundle from a buffer of memory. |
| [`tsncTextureBundleGetHash`](tsncTextureBundleGetHash.md) | Get the 64-bit hash value for a texture bundle. |
| [`tsncTextureBundleGetActivationFunction`](tsncTextureBundleGetActivationFunction.md) | Get the activation function specified in training. |
| [`tsncTextureBundleGetBufferSize`](tsncTextureBundleGetBufferSize.md) | Calculate size of buffer required to serialize a texture bundle. |
| [`tsncTextureBundleGetLatentCount`](tsncTextureBundleGetLatentCount.md) | Get the count of latent surfaces in the texture bundle. |
| [`tsncTextureBundleGetLatentSurfaceAtIndex`](tsncTextureBundleGetLatentSurfaceAtIndex.md) | Get the count of latent surfaces stored in the texture bundle. |
| [`tsncTextureBundleGetNetworkFormat`](tsncTextureBundleGetNetworkFormat.md) | Gets the format of weights/biases for the MLP network. |
| [`tsncTextureBundleGetNetworkLayerAtIndex`](tsncTextureBundleGetNetworkLayerAtIndex.md) | Gets an MLP network layer at a given index. |
| [`tsncTextureBundleGetNetworkLayerCount`](tsncTextureBundleGetNetworkLayerCount.md) | Gets the number of layers of the MLP network. |
| [`tsncTextureBundleGetNetworkLayers`](tsncTextureBundleGetNetworkLayers.md) | Gets an array of MLP network layers. |
| [`tsncTextureBundleGetOutputTextureCount`](tsncTextureBundleGetOutputTextureCount.md) | Gets the number of output textures encoded in a texture bundle. |
| [`tsncTextureBundleSerializeToBuffer`](tsncTextureBundleSerializeToBuffer.md) | Serialize a texture bundle to a buffer. |
| [`tsncTextureBundleSetActivationFunction`](tsncTextureBundleSetActivationFunction.md) | Set the activation function used during training. |
| [`tsncTextureBundleSetHash`](tsncTextureBundleSetHash.md) | Set the 64-bit hash value for a texture bundle. |
| [`tsncTextureBundleSetLatentCount`](tsncTextureBundleSetLatentCount.md) | Set the count of latent surfaces in the texture bundle. |
| [`tsncTextureBundleSetNetworkFormat`](tsncTextureBundleSetNetworkFormat.md) | Set the format of weights/biases for the MLP network. |
| [`tsncTextureBundleSetNetworkLayerCount`](tsncTextureBundleSetNetworkLayerCount.md) | Sets the number of layers of the MLP network. |

## Latent surface

| Function | Description |
|---|---|
| [`tsncLatentSurfaceGetData`](tsncLatentSurfaceGetData.md) | Gets the pointer to the raw data of the latent surface including all mips |
| [`tsncLatentSurfaceGetDataForBC1Block`](tsncLatentSurfaceGetDataForBC1Block.md) | Get BC1 block data for a specified block position and mip level in a latent surface. |
| [`tsncLatentSurfaceGetDataForMipLevel`](tsncLatentSurfaceGetDataForMipLevel.md) | Gets a pointer to the data for a specific mip level in the latent surface |
| [`tsncLatentSurfaceGetDataSize`](tsncLatentSurfaceGetDataSize.md) | Gets the size in bytes including all mips of a latent surface |
| [`tsncLatentSurfaceGetDataSizeForMipLevel`](tsncLatentSurfaceGetDataSizeForMipLevel.md) | Gets the size in bytes of a specific mip level within a latent surface |
| [`tsncLatentSurfaceGetDataSizeForRectilinearTileForMipLevel`](tsncLatentSurfaceGetDataSizeForRectilinearTileForMipLevel.md) | Get BC1 block data size in bytes from block aligned input rect |
| [`tsncLatentSurfaceGetFormat`](tsncLatentSurfaceGetFormat.md) | Gets the format of a latent surface |
| [`tsncLatentSurfaceGetHeight`](tsncLatentSurfaceGetHeight.md) | Gets the height in pixels of a latent surface |
| [`tsncLatentSurfaceGetMipCount`](tsncLatentSurfaceGetMipCount.md) | Gets the mip count of the a latent surface |
| [`tsncLatentSurfaceGetRectilinearTileForMipLevel`](tsncLatentSurfaceGetRectilinearTileForMipLevel.md) | Copies BC1 blocked aligned rectimlinear tile data from mipData to a tile buffer |
| [`tsncLatentSurfaceGetRectilinearTileRectForMipLevel`](tsncLatentSurfaceGetRectilinearTileRectForMipLevel.md) | Get BC1 block aligned rect from unaligned rect |
| [`tsncLatentSurfaceGetWidth`](tsncLatentSurfaceGetWidth.md) | Gets the width in pixels of a latent surface |
| [`tsncLatentSurfaceSetData`](tsncLatentSurfaceSetData.md) | Set the raw data buffer for a latent surface. |
| [`tsncLatentSurfaceSetFormat`](tsncLatentSurfaceSetFormat.md) | Set the texture format of a latent surface. |
| [`tsncLatentSurfaceSetHeight`](tsncLatentSurfaceSetHeight.md) | Set the height in pixels of a latent surface |
| [`tsncLatentSurfaceSetMipCount`](tsncLatentSurfaceSetMipCount.md) | Set the number of mip levels in a latent surface. |
| [`tsncLatentSurfaceSetMipOffsets`](tsncLatentSurfaceSetMipOffsets.md) | Set the byte offsets for each mip level in a latent surface. |
| [`tsncLatentSurfaceSetWidth`](tsncLatentSurfaceSetWidth.md) | Set the width in pixels of a latent surface |
| [`tsncNetworkLayerGetConvertTargetSize`](tsncNetworkLayerGetConvertTargetSize.md) | Calculate the size of a buffer required to optimally layout the weights of a network layer |
| [`tsncNetworkLayerConvert`](tsncNetworkLayerConvert.md) | Write a memory buffer with optimally organised MLP layer weights. This is required for the fallback FMA path. |

## Network layer

| Function | Description |
|---|---|
| [`tsncNetworkLayerGetBiasCount`](tsncNetworkLayerGetBiasCount.md) | Gets the count of biases for the specified MLP network layer |
| [`tsncNetworkLayerGetBiases`](tsncNetworkLayerGetBiases.md) | Gets a pointer to the biases for a specific MLP network layer |
| [`tsncNetworkLayerGetFormat`](tsncNetworkLayerGetFormat.md) | Gets the format of a network layer's weights and biases. |
| [`tsncNetworkLayerGetInputCount`](tsncNetworkLayerGetInputCount.md) | Gets the input count of a specific MLP network layer. |
| [`tsncNetworkLayerGetWeightCount`](tsncNetworkLayerGetWeightCount.md) | Gets the count of weights for the specified MLP network layer |
| [`tsncNetworkLayerGetWeights`](tsncNetworkLayerGetWeights.md) | Gets a pointer to the weights for a specific MLP network layer |
| [`tsncNetworkLayerGetOutputCount`](tsncNetworkLayerGetOutputCount.md) | Gets the output count of a specific MLP network layer. |
| [`tsncNetworkLayerSetBiases`](tsncNetworkLayerSetBiases.md) | Sets a buffer of biases for a specific MLP network layer |
| [`tsncNetworkLayerSetFormat`](tsncNetworkLayerSetFormat.md) | Sets the format of a network layer's weights and biases. |
| [`tsncNetworkLayerSetInputCount`](tsncNetworkLayerSetInputCount.md) | Sets the input count of a specific MLP network layer. |
| [`tsncNetworkLayerSetWeights`](tsncNetworkLayerSetWeights.md) | Sets a buffer of weights for a specific MLP network layer |
| [`tsncNetworkLayerSetOutputCount`](tsncNetworkLayerSetOutputCount.md) | Sets the output count of a specific MLP network layer. |

## Textures

| Function | Description |
|---|---|
| [`tsncTextureGetMipDimension`](tsncTextureGetMipDimension.md) | Get the largest dimension of a texture at a specified mip level. |
| [`tsncTextureGetPixelCount`](tsncTextureGetPixelCount.md) | Get the total pixel count in a mip chain. |


## Compression

| Function | Description |
|---|---|
| [`tsncCompressContextCreate`](tsncCompressContextCreate.md) | Create a compression context for a D3D12 device. |
| [`tsncCompressContextDestroy`](tsncCompressContextDestroy.md) | Destroy a compression context and release its resources. |
| [`tsncCompressGetOptionsForPreset`](tsncCompressGetOptionsForPreset.md) | Get compression parameters for a selected quality preset. |
| [`tsncCompressGetCompressedBundleDataSize`](tsncCompressGetCompressedBundleDataSize.md) | Get the buffer size required for the texture bundle produced by compression. |
| [`tsncCompress`](tsncCompress.md) | Perform the compression process for a set of input textures using the GPU. Wait for the results and create a texture bundle. |
| [`tsncCompressAsync`](tsncCompressAsync.md) | Perform the compression process for a set of input textures using the GPU, do not block the calling thread. Creation of texture bundle is deferred. |
| [`tsncCompressWaitAsync`](tsncCompressWaitAsync.md) | Wait for the GPU to complete its work compressing input textures and create a texture bundle. |
| [`tsncCompressGetCompressedBufferSize`](tsncCompressGetCompressedBufferSize.md) | Get the size (in bytes) required for the data for a specified texture bundle. |

## Decompression

| Function | Description |
|---|---|
| [`tsncDecompressBlockBC1`](tsncDecompressBlockBC1.md) | Decompress a BC1 block of texture data corresponding to all layers encoded in the bundle. |
| [`tsncDecompressCreateContext`](tsncDecompressCreateContext.md) | Create a decompression context for a texture bundle. |
| [`tsncDecompressMipLevel`](tsncDecompressMipLevel.md) | Decompress a complete mip level for an image encoded in a texture bundle. |
| [`tsncDecompressPixelUncompressed`](tsncDecompressPixelUncompressed.md) | Decompress a single pixel of TSNC data. |
| [`tsncDecodeBc1Block`](tsncDecodeBc1Block.md) | Decode a single 4x4 BC1 block into an array of 16 pixels. |
| [`tsncDecodeBc1Image`](tsncDecodeBc1Image.md) | Decode a BC1 image into an array of pixels. |
| [`tsncGetBlockCount`](tsncGetBlockCount.md) | Get the number of BC blocks for a full mip chain of a given resolution. |
| [`tsncGetLayerBufferSize`](tsncGetLayerBufferSize.md) | A helper function to compute the buffer size given the number of items, and its format. |
| [`tsncGetMipDimensionsForMipLevel`](tsncGetMipDimensionsForMipLevel.md) | A helper function to compute the mip dimensions for a specific mip within a latent surface. |
| [`tsncGetValueSizeInBytes`](tsncGetValueSizeInBytes.md) | A helper function to get the size (in bytes) of a specific value format. |

## Mip pyramid generation

| Function | Description |
|---|---|
| [`tsncMipPyramidGetTotalSize`](tsncMipPyramidGetTotalSize.md) | Get the destination-buffer size required to generate a requested number of mip levels. |
| [`tsncMipPyramidGenerator`](tsncMipPyramidGenerator.md) | Generate a specified number of mip levels for image data in a source structure. |
| [`tsncMipPyramidGeneratorWithProgress`](tsncMipPyramidGeneratorWithProgress.md) | Generate mip levels and report each completed level through a callback. |

## Quality metrics

| Function | Description |
|---|---|
| [`tsncQualityGetPsnr`](tsncQualityGetPsnr.md) | Calculate the PSNR value for a texture relative to a reference input. |

## Memory buffer

| Function | Description |
|---|---|
| [`tsncMemoryBufferGetBaseAddress`](tsncMemoryBufferGetBaseAddress.md) | Get the base address of the buffer managed by [`TsncMemoryBuffer`](../structures/TsncMemoryBuffer.md). |
| [`tsncMemoryBufferGetOffset`](tsncMemoryBufferGetOffset.md) | Get the current offset within the buffer managed by [`TsncMemoryBuffer`](../structures/TsncMemoryBuffer.md). |
| [`tsncMemoryBufferInitialize`](tsncMemoryBufferInitialize.md) | Initialize a memory buffer for serialization and deserialization. |
| [`tsncMemoryBufferReadFloat16`](tsncMemoryBufferReadFloat16.md) | Read a 16-bit floating-point value and advance the memory-buffer offset. |
| [`tsncMemoryBufferReadFloat32`](tsncMemoryBufferReadFloat32.md) | Read a value at the current offset within the buffer managed by [`TsncMemoryBuffer`](../structures/TsncMemoryBuffer.md), and advance the pointer by the size of the type. |
| [`tsncMemoryBufferReadUInt32`](tsncMemoryBufferReadUInt32.md) | Read a value at the current offset within the buffer managed by [`TsncMemoryBuffer`](../structures/TsncMemoryBuffer.md), and advance the pointer by the size of the type. |
| [`tsncMemoryBufferReadUInt64`](tsncMemoryBufferReadUInt64.md) | Read a value at the current offset within the buffer managed by [`TsncMemoryBuffer`](../structures/TsncMemoryBuffer.md), and advance the pointer by the size of the type. |
| [`tsncMemoryBufferReadUInt8`](tsncMemoryBufferReadUInt8.md) | Read a value at the current offset within the buffer managed by [`TsncMemoryBuffer`](../structures/TsncMemoryBuffer.md), and advance the pointer by the size of the type. |
| [`tsncMemoryBufferReset`](tsncMemoryBufferReset.md) | Reset the offset within a [`TsncMemoryBuffer`](../structures/TsncMemoryBuffer.md) object to the beginning of its buffer. |
| [`tsncMemoryBufferSetOffset`](tsncMemoryBufferSetOffset.md) | Set the current offset within the buffer managed by [`TsncMemoryBuffer`](../structures/TsncMemoryBuffer.md). |
| [`tsncMemoryBufferWriteBytes`](tsncMemoryBufferWriteBytes.md) | Write a value at the current offset within the buffer managed by [`TsncMemoryBuffer`](../structures/TsncMemoryBuffer.md), and advance the pointer by the size of the type. |
| [`tsncMemoryBufferWriteFloat16`](tsncMemoryBufferWriteFloat16.md) | Write a 16-bit floating-point value and advance the memory-buffer offset. |
| [`tsncMemoryBufferWriteFloat32`](tsncMemoryBufferWriteFloat32.md) | Write a value at the current offset within the buffer managed by [`TsncMemoryBuffer`](../structures/TsncMemoryBuffer.md), and advance the pointer by the size of the type. |
| [`tsncMemoryBufferWriteUInt32`](tsncMemoryBufferWriteUInt32.md) | Write a value at the current offset within the buffer managed by [`TsncMemoryBuffer`](../structures/TsncMemoryBuffer.md), and advance the pointer by the size of the type. |
| [`tsncMemoryBufferWriteUInt64`](tsncMemoryBufferWriteUInt64.md) | Write a value at the current offset within the buffer managed by [`TsncMemoryBuffer`](../structures/TsncMemoryBuffer.md), and advance the pointer by the size of the type. |
| [`tsncMemoryBufferWriteUInt8`](tsncMemoryBufferWriteUInt8.md) | Write a value at the current offset within the buffer managed by [`TsncMemoryBuffer`](../structures/TsncMemoryBuffer.md), and advance the pointer by the size of the type. |

## Debugging

| Function | Description |
|---|---|
| [`tsncAssertMessage`](tsncAssertMessage.md) | Built-in assert message handler. |
| [`tsncAssertOverrideAssert`](tsncAssertOverrideAssert.md) | Override the printing features of the built-in assert handler. |

## Utility

| Function | Description |
|---|---|
| [`tsncBitcastF32`](tsncBitcastF32.md) | Reinterpret a 32-bit unsigned integer as a 32-bit floating-point value. |
| [`tsncBitcastU32`](tsncBitcastU32.md) | Reinterpret a 32-bit floating-point value as a 32-bit unsigned integer. |
| [`tsncBitfieldExtract`](tsncBitfieldExtract.md) | Extract a range of bits from a 32-bit value. |
| [`tsncCountSetBits`](tsncCountSetBits.md) | Count the set bits in a 32-bit value. |
| [`tsncCountSetBitsInRange`](tsncCountSetBitsInRange.md) | Count the set bits in a range of a 32-bit value. |
| [`tsncCountZeroBits`](tsncCountZeroBits.md) | Count the zero bits in a 32-bit value. |
| [`tsncCountZeroBitsInRange`](tsncCountZeroBitsInRange.md) | Count the zero bits in a range of a 32-bit value. |
| [`tsncFloat32ToFloat16`](tsncFloat32ToFloat16.md) | Convert from a 32-bit float into a 16-bit float. |

