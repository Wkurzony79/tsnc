[Intel(R) TSNC SDK Documentation](../index.md) > [Intel(R) TSNC SDK programming guide](index.md) > Integrating Intel(R) Texture Set Neural Compression into a DirectX(R)12 application

# Integrating Intel(R) Texture Set Neural Compression into a DirectX(R)12 application

## Prerequisites

> **Required SDK and compiler setup**
>
> - Use the **DirectX(R)12 Agility SDK preview** that exposes the Linear Algebra preview interfaces.
> - Use a DXC build that matches the Agility SDK preview and supports the shader model used by your selected path.
> - For the LinAlg path, use a DXC build that supports **Shader Model 6.10** and the **HLSL Linear Algebra** required by the **Intel(R) TSNC** shader implementation.
> - For the fallback path, use a verison of DXC that supports at least **Shader Model 6.2**.

Your application also needs:

- The **Intel(R) Texture Set Neural Compression** host SDK headers, such as the bundle and network access APIs.
- The **Intel(R) Texture Set Neural Compression** shader include directory available to DXC.
- Runtime feature detection so the application can choose the LinAlg path when supported, or the fallback path otherwise.

Enable experimental shader models before device creation if using the LinAlg path:

```cpp
UUID features[] = { D3D12ExperimentalShaderModels };
D3D12EnableExperimentalFeatures(_countof(features), features, nullptr, nullptr);
```

## Integration overview

A `.tsnc` asset contains the data needed to reconstruct a texture set in a shader. Your application uploads that data into normal DirectX(R)12 shader resources and compiles the shader with defines that match the selected implementation path.

The integration has two main data categories:

1. Latent surfaces
   - BC1-encoded texture data.
   - Uploaded as shader-readable textures.
   - These are encoded as BC1 texture resources.

2. Neural network data
   - Per-layer weights and biases, transformed for the correct decoding path.
   - Uploaded as shader-readable buffers.
   - Used by the shader to reconstruct the final texture values from the latent surfaces.

The recommended runtime flow is:

1. Create the DirectX(R)12 device & query feature support.
2. Select the LinAlg path if the hardware supports DirectX(R)12 Linear Algebra, otherwise select the fallback path.
3. Load your TSNC asset into CPU memory.
4. Create an **Intel(R) TSNC** texture bundle view over that memory.
5. Query the texture bundle metadata needed for resource setup.
6. Select (or compile) the shader with the correct **Intel(R) TSNC** defines matching your texture bundle configuration.
7. Upload latent surfaces.
8. Upload biases.
9. Convert & upload weights, depending on the selected path.
10. You may release the CPU-side memory backing the TSNC texture bundle after all required GPU uploads are complete.
11. Bind the resources and dispatch or draw using your shader integrating the **Intel(R) TSNC** HLSL API.


## Step 1: Query DirectX(R)12 feature support

At startup, query both native 16-bit shader operation support and DirectX(R)12 Linear Algebra support.

```cpp
D3D12_FEATURE_DATA_D3D12_OPTIONS4 options4 = {};
device->CheckFeatureSupport(
    D3D12_FEATURE_D3D12_OPTIONS4,
    &options4,
    sizeof(options4));

D3D12_FEATURE_DATA_LINEAR_ALGEBRA_SUPPORT linearAlgebraSupport = {};
HRESULT linearAlgebraResult = device->CheckFeatureSupport(
    D3D12_FEATURE_LINEAR_ALGEBRA_SUPPORT,
    &linearAlgebraSupport,
    sizeof(linearAlgebraSupport));

bool support16BitShaderOps = options4.Native16BitShaderOpsSupported;
bool supportLinearAlgebra = SUCCEEDED(linearAlgebraResult) && linearAlgebraSupport.LinearAlgebraTier != D3D12_LINEAR_ALGEBRA_TIER_NOT_SUPPORTED;
```

Use `supportLinearAlgebra` to choose between the LinAlg and fallback implementations.

## Step 2: Prefer the LinAlg path when available

The LinAlg path is the ideal path when the hardware supports it. It uses DirectX(R) 12 HLSL Linear Algebra to convert the network weights into a hardware-optimal matrix layout before shader use and to accelerate texture decompression.

When LinAlg is available, query the preview interfaces you need to perform matrix conversion during resource upload:

```cpp
ID3D12DevicePreview* previewDevice = nullptr;
device->QueryInterface(
    __uuidof(ID3D12DevicePreview),
    reinterpret_cast<void**>(&previewDevice));

ID3D12GraphicsCommandListPreview* previewCommandList = nullptr;
commandList->QueryInterface(
    __uuidof(ID3D12GraphicsCommandListPreview),
    reinterpret_cast<void**>(&previewCommandList));
```

Only use these interfaces if the feature query reports Linear Algebra support.

## Step 3: Load the Intel(R) TSNC assets

Load the **Intel(R) TSNC** asset into CPU memory. If using the **Intel(R) TSNC** texture bundle, this object is a view over the memory you load from the `.tsnc` file, so keep this memory alive while querying bundle data.

A typical loader should:

1. Open the asset file in binary mode.
2. Read the required contents file into a memory buffer.
3. Create the GPU assets required for the data contained in the asset.
4. Keep that buffer alive until all required data has been copied into GPU resources.

If using the **Intel(R) TSNC** texture bundle API, you would create the bundle as follows:

```cpp
TsncTextureBundle textureBundle = {};
TsncReturnCode result = tsncTextureBundleCreateFromBuffer(
    bufferData,
    bufferSizeInBytes,
    &textureBundle);
```

Do not release `bufferData` while you are still querying latent surfaces, network layers, weights, or biases from `textureBundle`.

> **Please note**: use of the **Intel(R) TSNC** container format is *entirely* optional. You are free to encode TSNC encoded data however you like during your asset preparation process.

## Step 4: Query bundle metadata

Query the metadata your application needs to create resources and compile shaders.

```cpp
uint32_t outputTextureCount = 0;
tsncTextureBundleGetOutputTextureCount(&textureBundle, &outputTextureCount);

uint32_t latentCount = 0;
tsncTextureBundleGetLatentCount(&textureBundle, &latentCount);

uint32_t layerCount = 0;
tsncTextureBundleGetNetworkLayerCount(&textureBundle, &layerCount);

TsncValueFormat networkFormat = {};
tsncTextureBundleGetNetworkFormat(&textureBundle, &networkFormat);
```

Use this metadata to:

- Size your output texture, latent surface, and network layer resource arrays.
- Validate output texture indices before decompression.
- Allocate descriptor ranges in your own descriptor layout.
- Generate compile-time shader defines if your shader requires static counts. Or select a pre-compiled shader permutation.
- Validate that the network format matches the shader you compiled.

## Step 5: Define shader resource bindings in your application

Your application owns the root signature and descriptor layout. The **Intel(R) Texture Set Neural Compression** SDK provides the data and shader functionality, but your renderer decides where resources are bound.

At a minimum, your shader needs access to:

- All latent textures.
- All layer bias buffers.
- All layer weight buffers.

## Step 6: Compile the shader for the selected path

**Intel(R) Texture Set Neural Compression** comes with a host and GPU API. The GPU API is required to decode neurally compressed texture assets in your shader. To use the HLSL API you must include the `tsnc_inference.hlsl` file in your shader as well as `tsnc_core.hlsl` if you are not providing your own implementations of core types and functionality contained therein. The `tsnc_core.hlsl` file will in turn include the HLSL `linalg.h` file when you opt to use the LinAlg path.

Before you include the file (or as part of your shader compilation process) you must configure your use of the inference API. This is done by setting a number of preprocess defines. They are explained in the table below:


### LinAlg shader path

Use this path when DirectX(R)12 Linear Algebra support is available.

Typical defines include:

```cpp
TSNC_LINALG_IMPLEMENTATION
TSNC_FP16
```

Compile with Shader Model 6.10 targets.

> **Important**: The LinAlg path requies that the weight buffers are transformed into a layout which is optimal for the underlaying hardware.

### Fallback shader path

Use this path when DirectX 12 Linear Algebra support is not available.

Typical defines include:

```cpp
TSNC_FMA_IMPLEMENTATION
TSNC_FP16
```

Compile with the fallback shader model required by your **Intel(R) Texture Set Neural Compression** shader headers.

> **Important**: The fallback path requies that the weight buffers are transformed into a layout which is optimal for the fallback decoder.

## Step 7: Upload latent surfaces

For each latent surface in the bundle:

1. Query the latent surface handle.
2. Query dimensions and mip count.
3. Create a matching DirectX(R)12 texture resource.
4. Query the data pointer for each mip.
5. Upload all mips through an upload resource.
6. Transition the texture to a shader-readable state.
7. Create an SRV using your application's descriptor layout.

Typical metadata queries:

```cpp
TsncLatentSurface* latentSurface = nullptr;
tsncTextureBundleGetLatentSurfaceAtIndex(
    &textureBundle,
    latentIndex,
    &latentSurface);

uint32_t width = 0;
uint32_t height = 0;
uint32_t mipCount = 0;

tsncLatentSurfaceGetWidth(latentSurface, &width);
tsncLatentSurfaceGetHeight(latentSurface, &height);
tsncLatentSurfaceGetMipCount(latentSurface, &mipCount);
```

Latent surfaces are uploaded as BC1 textures:

```cpp
D3D12_RESOURCE_DESC textureDesc = {};
textureDesc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
textureDesc.Format = DXGI_FORMAT_BC1_UNORM;
textureDesc.Width = width;
textureDesc.Height = height;
textureDesc.MipLevels = static_cast<UINT16>(mipCount);
textureDesc.DepthOrArraySize = 1;
```

For each mip level, query the mip dimensions and data pointer:

```cpp
uint32_t mipWidth = 0;
uint32_t mipHeight = 0;
void* mipData = nullptr;

tsncGetMipDimensionsForMipLevel(
    latentSurface,
    mipIndex,
    &mipWidth,
    &mipHeight);

tsncLatentSurfaceGetDataForMipLevel(
    latentSurface,
    mipIndex,
    &mipData);
```

Use DirectX(R)12 copyable footprints to calculate row pitch and upload layout. After upload, transition each latent texture to `D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE` or the shader-readable state used by your pipeline.

## Step 8: Query network layers

For each network layer, query shape, format, counts, and data pointers.

```cpp
TsncNetworkLayer* layer = nullptr;
tsncTextureBundleGetNetworkLayerAtIndex(
    &textureBundle,
    layerIndex,
    &layer);

uint32_t outputCount = 0;
uint32_t inputCount = 0;
TsncValueFormat format = {};
uint32_t weightCount = 0;
uint32_t biasCount = 0;
void* weightData = nullptr;
void* biasData = nullptr;

tsncNetworkLayerGetOutputCount(layer, &outputCount);
tsncNetworkLayerGetInputCount(layer, &inputCount);
tsncNetworkLayerGetFormat(layer, &format);
tsncNetworkLayerGetWeightCount(layer, &weightCount);
tsncNetworkLayerGetBiasCount(layer, &biasCount);
tsncNetworkLayerGetWeights(layer, &weightData);
tsncNetworkLayerGetBiases(layer, &biasData);
```

## Converting network weights for GPU consumption

### Why conversion is required

**Intel(R) TSNC** stores network weights in a single canonical layout on disk: **column-major and
tightly packed, with no padding**. This layout is compact and portable, but it is not a
layout that either GPU decode path can use most efficiently. Before the weights can be used
in a shader they must be permuted into a path-specific layout:

- The **FMA fallback path** needs the hidden-layer weights re-tiled into groups of eight outputs, and needs the final layer padded so its width is a multiple of four.
- The **LinAlg path** needs the weights converted into an opaque, hardware-optimal tiled layout produced by the D3D12 Linear Algebra APIs.

Both conversions can accept the same column-major source and produce a different destination buffer. The source is never modified.

### Source layout (on disk / from the bundle)

Each layer is a weight matrix of `height` inputs by `width` outputs. It is stored column-major with respect to the output dimension, which means the weights for a single input are contiguous:

```
index(input i, output o) = i * width + o
```

- `outputs`  = number of outputs for the layer (`tsncNetworkLayerGetOutputCount`)
- `inputs` = number of inputs for the layer (`tsncNetworkLayerGetInputCount`)
- The buffer holds exactly `weightCount = input * output` values. There is no padding.

Biases are stored as a flat array of `biasCount` values (`biasCount == output count`).

---

### FMA fallback path

The FMA path uses two API calls: one to size the destination buffer, and one to perform the
permutation.

| Function | Purpose |
|---|---|
| `tsncNetworkLayerGetConvertTargetSize` | Returns the byte size of the converted buffer. |
| `tsncNetworkLayerConvert` | Writes the permuted weights into a caller-supplied buffer. |

#### Usage

```c
uint32_t targetSize = 0;
tsncNetworkLayerGetConvertTargetSize(networkLayer, &targetSize);

// Allocate (or map an upload heap of) targetSize bytes.
void* destination = /* mapped upload buffer of targetSize bytes */;

tsncNetworkLayerConvert(destination, networkLayer);
```

`tsncNetworkLayerConvert` will apply the appropriate permutation that matches the **Intel(R) TSNC** HLSL API fallback path.

#### Hidden layers: eight-output tiling

For every layer except the last, the outputs are grouped into tiles of eight. This matches
the FMA decode kernel, which primes two `float4` accumulators (eight outputs) per tile and
walks the inputs.

```
tileSize    = 8
tileIndex   = output / 8
outputInTile = output % 8            // 0..7

srcIndex = input * width + output                                  // column-major source
dstIndex = tileIndex * height * 8 + input * 8 + outputInTile       // tiled destination
```

The destination is ordered `[tile][input][output-within-tile]`, so within one tile the
eight outputs for a given input are adjacent. The decode kernel then reads them as two
consecutive `float4` loads per input.

#### Final layer: pad width to a multiple of four

The last layer is not tiled. Instead its width is padded up to the next multiple of four so
the decode kernel can issue whole `float4` loads without a bounds check. For a 9-wide layer
the width is rounded to 12:

```
alignedWidth = ALIGN_UP(width, 4)                 // 9 -> 12

for each input row:
    copy `width` values          (input * width      -> input * alignedWidth)
    zero the `alignedWidth-width` pad lanes
```

The pad lanes are zero-filled so they contribute nothing to the matmul. The final-layer
decode reads `alignedWidth` outputs per input and discards any output channels beyond the
true `width`.

> **Important:** because the final layer is padded here, the converted buffer is larger than
> the on-disk `weightCount`. Size any shader resource view over the *converted* buffer, using
> the value returned by `tsncNetworkLayerGetConvertTargetSize`, not `weightCount`. Sizing an
> SRV to the unpadded `weightCount` leaves the padded region outside the view, and robust
> buffer access will read those weights back as zero.

---

### LinAlg path

The LinAlg path does not use the **tsncNetworkLayerConvert** function to order the weight data. Instead, it uses the DirectX(R) 12 Linear Algebra matrix conversion API to transform the column-major source directly into the hardware-optimal
layout (`MUL_OPTIMAL`) consumed by cooperative-vector matrix loads.

| Function | Purpose |
|---|---|
| `GetLinearAlgebraMatrixConversionDestinationInfo` | Returns the destination size for the optimal layout. |
| `ConvertLinearAlgebraMatrix` | Performs the conversion on the GPU. |

#### Usage

```c
D3D12_LINEAR_ALGEBRA_MATRIX_CONVERSION_INFO conversion;

// Source: the tightly packed, column-major weights uploaded to a staging buffer.
conversion.SrcInfo.SrcSize     = weightBufferSize;
conversion.SrcInfo.SrcDataType = D3D12_LINEAR_ALGEBRA_DATATYPE_FLOAT16;
conversion.SrcInfo.SrcLayout   = D3D12_LINEAR_ALGEBRA_MATRIX_LAYOUT_COLUMN_MAJOR;
conversion.SrcInfo.SrcStride   = layerWidth * elementSize;   // one column = one input

// Destination: hardware-optimal tiled layout.
conversion.DestInfo.DestLayout   = D3D12_LINEAR_ALGEBRA_MATRIX_LAYOUT_MUL_OPTIMAL;
conversion.DestInfo.DestStride   = 0;            // opaque / hardware-defined
conversion.DestInfo.NumRows      = layerWidth;   // outputs
conversion.DestInfo.NumColumns   = layerHeight;  // inputs
conversion.DestInfo.DestDataType = D3D12_LINEAR_ALGEBRA_DATATYPE_FLOAT16;
conversion.DestInfo.DestSize     = 0;            // filled in by the query below

// Query the required destination size, then create the destination buffer.
previewDevice->GetLinearAlgebraMatrixConversionDestinationInfo(&conversion.DestInfo);

// ...create dest resource of conversion.DestInfo.DestSize bytes...

conversion.DataDesc.SrcVA  = stagingBuffer->GetGPUVirtualAddress();
conversion.DataDesc.DestVA = weightBuffer->GetGPUVirtualAddress();

previewCommandList->ConvertLinearAlgebraMatrix(&conversion, 1);
```

#### What the conversion produces

- The source is described as a `NumRows` by `NumColumns` (outputs by inputs) matrix in column-major order with a stride of one input's worth of outputs.
- The destination is `MUL_OPTIMAL`: an **opaque, hardware-dependent tiling**. Its stride and internal ordering are not defined by the API and must not be assumed. Always take `DestSize` from `GetLinearAlgebraMatrixConversionDestinationInfo` and always size the SRV from that value.
- Because the layout is native to the matrix hardware, the LinAlg path consumes the true layer width directly. It does **not** require the multiple-of-four padding that the FMA final layer needs; the conversion accommodates a non-aligned width itself.

---

### Path comparison

| | FMA fallback | LinAlg |
|---|---|---|
| Conversion API | `tsncNetworkLayerConvert` | `ConvertLinearAlgebraMatrix` |
| Size query | `tsncNetworkLayerGetConvertTargetSize` | `GetLinearAlgebraMatrixConversionDestinationInfo` |
| Source layout | Column-major, unpadded | Column-major, unpadded |
| Hidden-layer destination | Eight-output tiles | Hardware `MUL_OPTIMAL` |
| Final-layer destination | Row width padded to multiple of four | Hardware `MUL_OPTIMAL`, native width |
| Layout defined by | TSNC (documented above) | Driver (opaque) |
| SRV element count | From convert target size (includes final-layer padding) | From destination size query |

### Common pitfall

The single most common integration error is sizing the weight SRV from the on-disk `weightCount` instead of the converted buffer size. This is only visible on layers whose converted size differs from `weightCount * elementSize`, which is exactly the padded final layer. Always size the view from the value returned by the conversion size query.


## Step 9: Upload bias buffers

Bias data can be uploaded with the same general process for both paths:

1. Create a default heap buffer for shader use.
2. Create an upload heap staging buffer.
3. Copy the bias data into the staging buffer.
4. Record a `CopyBufferRegion` into the default heap buffer.
5. Transition the default heap buffer to a shader-readable state.
6. Create a buffer SRV matching your shader path and descriptor layout.

Pad the buffer if your SRV format or raw buffer path requires 32-bit alignment.

## Step 10: Finish uploads before releasing CPU memory

Once all latent textures, bias buffers, and weight buffers have been created and the upload or conversion commands have been recorded:

1. Close the command list.
2. Execute it on the command queue.
3. Wait for the GPU to finish the upload work.
4. Release the CPU memory that backs the `.tsnc` bundle.

Only release the `.tsnc` CPU buffer after the GPU has completed all copies and conversions that read from data sourced from the bundle.

## Step 11: Bind resources and use the shader

During rendering, bind your application's root signature, descriptor heap, and descriptor tables as required by your shader.

The shader must be able to access:

- The latent texture SRVs.
- The bias buffer SRVs.
- The weight buffer SRVs.
- Any constants required by your **Intel(R) Texture Set Neural Compression** shader integration.

Ensure the shader implementation and resource setup match:

- LinAlg shader path with LinAlg-prepared weight buffers.
- Fallback shader path with fallback weight buffers.

Do not mix resource preparation from one path with shader defines from the other path.

## Integration checklist

1. Add the Agility SDK preview and configure `D3D12SDKVersion` and `D3D12SDKPath`.
2. Use a matching DXC build for the shader model and **Intel(R) Texture Set Neural Compression** shader headers.
3. Add the **Intel(R) Texture Set Neural Compression** host and shader include paths.
4. Enable experimental shader models if required by the LinAlg path.
5. Create your DirectX(R)12 device, command queue, and command list.
6. Query native 16-bit shader operation support.
7. Query DirectX 12 Linear Algebra support.
8. Prefer the LinAlg path when Linear Algebra is supported.
9. Query preview interfaces only when using the LinAlg path.
10. Load the `.tsnc` asset into CPU memory.
11. Create a texture bundle from the loaded data.
12. Query latent surface count, network layer count, and network format.
13. Create your root signature and descriptor layout.
14. Compile shaders with defines that match the selected path.
15. Upload latent surfaces as shader-readable textures.
16. Upload bias buffers.
17. Convert weight buffers for the LinAlg or fallback path.
18. Create SRVs matching the selected shader path.
19. Execute upload and conversion work.
20. Wait for GPU completion.
21. Release CPU-side `.tsnc` memory.
22. Bind the resources and run your application shaders that use the **Intel(R) TSNC** HLSL API.

## Common mistakes to avoid

### Mixing shader path and resource layout

If you compile with `TSNC_LINALG_IMPLEMENTATION`, prepare weights for the LinAlg path. If you compile with `TSNC_FMA_IMPLEMENTATION`, prepare weights for the fallback path.

### Releasing `.tsnc` memory too early

The bundle is a view over the loaded file data. Keep the backing memory alive until all data required by the GPU has been copied or converted.

### Hard-coding asset assumptions

Query latent counts, layer counts, dimensions, mip counts, formats, and data sizes from the bundle instead of assuming fixed values.

### Treating the fallback path as the primary path

The fallback path is important for compatibility, but the LinAlg path is preferred when the hardware and SDK stack support it.

## Related topics

- [The Intel(R) TSNC workflow](./what/workflow.md)
- [Integrating Intel(R) Texture Set Neural Compression into a HLSL shader](./shader_integration.md)
- [Offline encoding](./what/offline_encoding.md)
- [Intel(R) TSNC API reference](../api/index.md)
- [Intel(R) TSNC tools](../tools/index.md)

