[Intel(R) TSNC SDK Documentation](../index.md) > [Intel(R) TSNC SDK programming guide](index.md) > Integrating Intel(R) TSNC into your asset pipeline

# Integrating Intel(R) TSNC into your asset pipeline


This guide explains how to use the **Intel(R) TSNC** compression API to compress images and
store them from an offline asset pipeline. It covers the end to end flow:
creating a context, preparing input textures, running compression, and writing
the result to disk.

The final section explains that the **Intel(R) TSNC** file format is optional. If you do not
want to ship the container format, you can use the texture bundle API to pull out
every piece of data yourself and store it in whatever format your engine already
uses.

---

## What the API produces

**Intel(R) TSNC** compresses 6 to 12 channels supplied by up to
`TSNC_COMPRESSION_MAX_INPUT_IMAGES` (12) source images into a single
`TsncTextureBundle`. Each source image can contain 1 to 4 interleaved channels.
A bundle contains two things:

- A set of latent space surfaces (up to `TSNC_TEXTURE_BUNDLE_MAX_LATENTS`, 4).
  These are small textures, typically stored as BC1 blocks.
- A small multi layer perceptron (up to `TSNC_TEXTURE_BUNDLE_MAX_LAYERS`, 3),
  stored as per layer weights and biases.

At runtime your decoder samples the latent surfaces and evaluates the MLP to
reconstruct the original material channels. From the pipeline point of view, a
bundle is the compressed artefact you need to serialize and store.

---

## Prerequisites

- A D3D12 device (`ID3D12Device*`). Compression runs on the GPU described by this
  device.
- The input image data in system memory, in a format the API accepts
  (see `TsncCompressTextureDescription`).
- Allocation and free callbacks if you want **Intel(R) TSNC** to use your pipeline allocator.

---

## Headers involved

| Header | Purpose |
| --- | --- |
| `tsnc_compress.h` | Context creation, parameters, presets, and the compress calls. |
| `tsnc_texture_bundle.h` | Inspect, serialize, and extract data from a bundle. |
| `tsnc_prefilter.h` | Optional mip pyramid generation before compression. |

---

## End to end flow

The steps below are the recommended order for an offline tool.

1. Create a compression context once, reuse it for many assets.
2. For each asset, prepare the input textures (optionally generate mips).
3. Pick compression parameters (use a preset to start).
4. Query the required buffer size.
5. Compress into that buffer.
6. Serialize the bundle and write it to disk.
7. Destroy the context on shutdown.

### Create a compression context

Create the context once and reuse it across all the assets you process. Wire up
your own allocator if you have one.

```c
static void* MyAlloc(size_t sizeInBytes)
{
    return malloc(sizeInBytes);
}

static void MyFree(void* address)
{
    free(address);
}

TsncContextParameters contextParameters = {0};
contextParameters.device             = myDevice;
contextParameters.allocationFunction = MyAlloc;
contextParameters.freeFunction       = MyFree;

TsncCompressContext context;
if (tsncCompressContextCreate(&contextParameters, &context) != TSNC_OK)
{
    // Handle the error and stop.
}
```

### Describe the input textures

Fill in a `TsncCompressTextureCollection`. Each entry pairs a description with a
pointer to its pixel data. Set `textureCount` to the number of source images and
set each description's `channelCount`. All images must have matching dimensions,
dimensionality, and mip counts.

```c
TsncCompressTextureCollection inputTextures = {0};
inputTextures.textureCount = 3; // For example: albedo, normal, and ARM.

// Albedo.
inputTextures.textures[0].description.dimensions  = TSNC_COMPRESS_TEXTURE_DIMENSIONS_2D;
inputTextures.textures[0].description.width       = 2048;
inputTextures.textures[0].description.height      = 2048;
inputTextures.textures[0].description.mipLevels   = 1;
inputTextures.textures[0].description.channelCount = 4;
inputTextures.textures[0].description.format      = albedoFormat;
inputTextures.textures[0].description.valueFormat = albedoValueFormat;
inputTextures.textures[0].data                    = albedoPixels;
inputTextures.textures[0].dataSize                = albedoPixelsSize;

// Normal.
inputTextures.textures[1].description.dimensions  = TSNC_COMPRESS_TEXTURE_DIMENSIONS_2D;
inputTextures.textures[1].description.width       = 2048;
inputTextures.textures[1].description.height      = 2048;
inputTextures.textures[1].description.mipLevels   = 1;
inputTextures.textures[1].description.channelCount = 2;
inputTextures.textures[1].description.format      = normalFormat;
inputTextures.textures[1].description.valueFormat = normalValueFormat;
inputTextures.textures[1].data                    = normalPixels;
inputTextures.textures[1].dataSize                = normalPixelsSize;

// Ambient occlusion, roughness, and metallic channels.
inputTextures.textures[2].description.dimensions  = TSNC_COMPRESS_TEXTURE_DIMENSIONS_2D;
inputTextures.textures[2].description.width       = 2048;
inputTextures.textures[2].description.height      = 2048;
inputTextures.textures[2].description.mipLevels   = 1;
inputTextures.textures[2].description.channelCount = 3;
inputTextures.textures[2].description.format      = armFormat;
inputTextures.textures[2].description.valueFormat = armValueFormat;
inputTextures.textures[2].data                    = armPixels;
inputTextures.textures[2].dataSize                = armPixelsSize;
```

Each source texture supports up to
`TSNC_COMPRESSION_MAX_CHANNELS_PER_INPUT_IMAGE` (4) data channels. The aggregate
must be between `TSNC_COMPRESSION_MIN_INPUT_CHANNELS` (6) and
`TSNC_COMPRESSION_MAX_INPUT_CHANNELS` (12).

The compressor flattens channels in texture order and then channel order. It
packs that stream into RGB outputs, padding only the final output with zeroes.
For example, source layouts `R + RG + RGBA` become:

```text
packed RGB 0: image 0 R, image 1 R, image 1 G
packed RGB 1: image 2 R, image 2 G, image 2 B
packed RGB 2: image 2 A, 0,         0
```

The bundle exposes the packed RGB outputs and does not retain the original image
grouping, so an asset pipeline that needs to reconstruct source layouts must
store that mapping separately.

### Optional: generate a mip pyramid first

If you want mips in the compressed output, generate them before compression with
`tsnc_prefilter.h`. Size the destination buffer, then generate.

```c
TsncMipPyramidGeneratorSource source = {0};
source.imageData     = albedoPixels;
source.imageDataSize = albedoPixelsSize;
source.width         = 2048;
source.height        = 2048;
source.pixelFormat   = albedoPixelFormat;
source.mipLevel      = 0;

uint32_t mipCount = 11; // Full chain for 2048x2048.

size_t pyramidSize = 0;
tsncMipPyramidGetTotalSize(&source, mipCount, &pyramidSize);

void* pyramidBuffer = MyAlloc(pyramidSize);

TsncMipPyramidGeneratorDestination destination = {0};
destination.outBuffer     = pyramidBuffer;
destination.outBufferSize = pyramidSize;

TsncMipPyramidDescription pyramidDescription = {0};

tsncMipPyramidGenerator(&source,
                        &destination,
                        TSNC_PREFILTER_KAISER,
                        TSNC_MIP_GENERATION_RECURSIVE,
                        1,              // Start at mip 1, mip 0 is the source.
                        mipCount - 1,   // Generate the rest.
                        &pyramidDescription);
```

Point the matching `TsncCompressTexture` at the packed buffer and set
`mipLevels` to `mipCount`. Note this is separate from the latent surface
downscaling controlled by `downscaleFactors`.

### Choose compression parameters

Start from a preset and adjust if needed. `depth` trades size and compute against
fidelity. `downscaleFactors` controls the resolution of each latent surface.

```c
TsncCompressParameters parameters;
tsncCompressGetOptionsForPreset(TSNC_COMPRESS_QUALITY_PRESET_HIGH, &parameters);

// Optional tuning. For high quality keep the first two latents full size
// and halve the last two.
parameters.downscaleFactors[0] = 1;
parameters.downscaleFactors[1] = 1;
parameters.downscaleFactors[2] = 2;
parameters.downscaleFactors[3] = 2;
```

Preset reference:

| Preset | Typical use |
| --- | --- |
| `TSNC_COMPRESS_QUALITY_PRESET_PREVIEW` | Fast iteration, lowest fidelity. |
| `TSNC_COMPRESS_QUALITY_PRESET_LOW` | High compression, uses `[1, 2, 4, 8]` downscale. |
| `TSNC_COMPRESS_QUALITY_PRESET_MEDIUM` | Balanced. |
| `TSNC_COMPRESS_QUALITY_PRESET_HIGH` | Best fidelity, largest bundle. |

### Query the buffer size and compress

The bundle indirects into a data buffer that you own. Ask for its size, allocate
it, then compress. The synchronous `tsncCompress` call kicks the GPU and waits for
it to finish.

```c
size_t dataBufferSize = 0;
tsncCompressGetCompressedBundleDataSize(&parameters, &inputTextures, &dataBufferSize);

void* dataBuffer = MyAlloc(dataBufferSize);

TsncTextureBundle textureBundle;
TsncResult result = tsncCompress(&context,
                                 &parameters,
                                 &inputTextures,
                                 dataBuffer,
                                 dataBufferSize,
                                 &textureBundle);
if (result != TSNC_OK)
{
    // Handle the error.
}
```

Keep `dataBuffer` alive for as long as you use `textureBundle`. The bundle points
into it and does not take a copy.

### Compress asynchronously (optional)

If your tool processes many assets in parallel, use the async pair. Kick the work,
do other CPU work, then wait.

```c
tsncCompressAsync(&context, &parameters, &inputTextures);

// ... do other work on this thread ...

tsncCompressWaitAsync(&context, dataBuffer, dataBufferSize, &textureBundle);
```

### Destroy the context

Do this once, at tool shutdown, after all assets are processed.

```c
tsncCompressContextDestroy(&context);
```

---

## Storing the compressed result

You have two ways to persist a bundle. Use whichever fits your pipeline.

### Serialize the whole bundle (simplest)

`tsnc_texture_bundle.h` can flatten a bundle into a single buffer. Measure it,
allocate, serialize, then write the bytes to disk. This is the least code and the
easiest to load back later with `tsncTextureBundleCreateFromBuffer`.

```c
// Optional: tag the bundle with a content hash for cache validation.
uint64_t hash = ComputeMyAssetHash();
tsncTextureBundleSetHash(&textureBundle, hash);

size_t serializedSize = 0;
tsncTextureBundleGetBufferSize(&textureBundle, &serializedSize);

void* serialized = MyAlloc(serializedSize);
tsncTextureBundleSerializeToBuffer(&textureBundle, serialized, serializedSize);

WriteFileToDisk("albedo_normal.bundle", serialized, serializedSize);

MyFree(serialized);
```

To load it back later:

```c
TsncTextureBundle loaded;
tsncTextureBundleCreateFromBuffer(fileBytes, fileBytesSize, &loaded);
// fileBytes must stay alive for the lifetime of loaded.
```

### Extract the data and store it yourself

See the next section. This is the route to take if you do not want the TSNC
container format in your shipped data.

---

## The TSNC file format is optional

You are not required to ship the serialized TSNC bundle. The container produced by
`tsncTextureBundleSerializeToBuffer` is a convenience, not a requirement. The
texture bundle API exposes every field of a bundle, so you can pull out exactly
what you want and store it in your engine's own format, database, or pak file.

This is useful when you want to:

- Keep a single, uniform asset format across your whole project.
- Pack latent surfaces into your existing texture streaming system.
- Store the MLP weights next to other per material constants.
- Apply your own compression, encryption, or alignment rules.

### What you need to extract

To reconstruct a bundle at runtime you must persist all of the following, and be
able to set it back with the matching setter functions.

**Bundle level metadata**

| Data | Getter |
| --- | --- |
| Content hash | `tsncTextureBundleGetHash` |
| Activation function | `tsncTextureBundleGetActivationFunction` |
| Network value format | `tsncTextureBundleGetNetworkFormat` |
| Latent surface count | `tsncTextureBundleGetLatentCount` |
| Network layer count | `tsncTextureBundleGetNetworkLayerCount` |

The output texture count is derived from the network rather than stored as a
separate field. Query it with `tsncTextureBundleGetOutputTextureCount` when
sizing output resources or validating texture indices; do not infer it from the
final network layer's output count.

**Per latent surface** (index 0 to latent count - 1)

| Data | Getter |
| --- | --- |
| Width | `tsncLatentSurfaceGetWidth` |
| Height | `tsncLatentSurfaceGetHeight` |
| Format | `tsncLatentSurfaceGetFormat` |
| Mip count | `tsncLatentSurfaceGetMipCount` |
| Data size (all mips) | `tsncLatentSurfaceGetDataSize` |
| Raw data pointer | `tsncLatentSurfaceGetData` |

**Per network layer** (index 0 to layer count - 1)

| Data | Getter |
| --- | --- |
| Output count | `tsncNetworkLayerGetOutputCount` |
| Input count | `tsncNetworkLayerGetInputCount` |
| Format | `tsncNetworkLayerGetFormat` |
| Weight count | `tsncNetworkLayerGetWeightCount` |
| Bias count | `tsncNetworkLayerGetBiasCount` |
| Weight data | `tsncNetworkLayerGetWeights` |
| Bias data | `tsncNetworkLayerGetBiases` |

### Example: walk a bundle and write your own format

```c
void ExportBundleToMyFormat(const TsncTextureBundle* bundle, MyWriter* writer)
{
    // Bundle level metadata.
    uint64_t hash = 0;
    tsncTextureBundleGetHash(bundle, &hash);

    TsncActiviationFunction activation;
    tsncTextureBundleGetActivationFunction(bundle, &activation);

    TsncValueFormat networkFormat;
    tsncTextureBundleGetNetworkFormat(bundle, &networkFormat);

    uint32_t latentCount = 0;
    tsncTextureBundleGetLatentCount(bundle, &latentCount);

    uint32_t layerCount = 0;
    tsncTextureBundleGetNetworkLayerCount(bundle, &layerCount);

    MyWriteHeader(writer, hash, activation, networkFormat, latentCount, layerCount);

    // Latent surfaces.
    for (uint32_t i = 0; i < latentCount; ++i)
    {
        TsncLatentSurface* latent = NULL;
        tsncTextureBundleGetLatentSurfaceAtIndex(bundle, i, &latent);

        uint32_t width = 0, height = 0, mipCount = 0;
        TsncTextureFormat format;
        tsncLatentSurfaceGetWidth(latent, &width);
        tsncLatentSurfaceGetHeight(latent, &height);
        tsncLatentSurfaceGetFormat(latent, &format);
        tsncLatentSurfaceGetMipCount(latent, &mipCount);

        size_t dataSize = 0;
        void*  data     = NULL;
        tsncLatentSurfaceGetDataSize(latent, &dataSize);
        tsncLatentSurfaceGetData(latent, &data);

        MyWriteLatent(writer, width, height, format, mipCount, data, dataSize);
    }

    // Network layers.
    for (uint32_t i = 0; i < layerCount; ++i)
    {
        TsncNetworkLayer* layer = NULL;
        tsncTextureBundleGetNetworkLayerAtIndex(bundle, i, &layer);

        uint32_t layerInput = 0, layerOutput = 0;
        uint32_t weightCount = 0, biasCount = 0;
        TsncValueFormat layerFormat;
        tsncNetworkLayerGetOutputCount(layer, &layerOutput);
        tsncNetworkLayerGetInputCount(layer, &layerInput);
        tsncNetworkLayerGetFormat(layer, &layerFormat);
        tsncNetworkLayerGetWeightCount(layer, &weightCount);
        tsncNetworkLayerGetBiasCount(layer, &biasCount);

        void* weights = NULL;
        void* biases  = NULL;
        tsncNetworkLayerGetWeights(layer, &weights);
        tsncNetworkLayerGetBiases(layer, &biases);

        uint32_t weightBytes = tsncGetLayerBufferSize(weightCount, layerFormat);
        uint32_t biasBytes    = tsncGetLayerBufferSize(biasCount, layerFormat);

        MyWriteLayer(writer, layerWidth, layerHeight, layerFormat,
                     weights, weightBytes, biases, biasBytes);
    }
}
```

`tsncGetLayerBufferSize` and `tsncGetValueSizeInBytes` help you compute byte sizes
for the weight and bias buffers from their element counts and value format.

### Rebuilding a bundle from your own format

At load time, allocate a fresh `TsncTextureBundle` and push your stored data back
in with the setter functions that mirror the getters above:

- `tsncTextureBundleSetHash`, `tsncTextureBundleSetActivationFunction`,
  `tsncTextureBundleSetNetworkFormat`, `tsncTextureBundleSetLatentCount`,
  `tsncTextureBundleSetNetworkLayerCount`.
- Per latent: `tsncLatentSurfaceSetWidth`, `tsncLatentSurfaceSetHeight`,
  `tsncLatentSurfaceSetFormat`, `tsncLatentSurfaceSetMipCount`,
  `tsncLatentSurfaceSetMipOffsets`, `tsncLatentSurfaceSetData`.
- Per layer: `tsncNetworkLayerSetOutputCount`, `tsncNetworkLayerSetInputCount`,
  `tsncNetworkLayerSetFormat`, `tsncNetworkLayerSetWeights`,
  `tsncNetworkLayerSetBiases`.

Once populated, the bundle is ready to feed to your runtime decoder just as if you
had loaded it from a serialized TSNC file.

---

## Pipeline checklist

- [ ] Create one `TsncCompressContext` per device, reused across assets.
- [ ] Group 6 to 12 correlated channels into the same bundle (up to 12 source images).
- [ ] Generate mips up front with `tsnc_prefilter.h` if the runtime needs them.
- [ ] Start from a quality preset, tune `depth` and `downscaleFactors` if needed.
- [ ] Size the data buffer with `tsncCompressGetCompressedBundleDataSize`.
- [ ] Keep the data buffer alive as long as the bundle is used.
- [ ] Store either the serialized bundle (Option A) or your own extracted format
      (Option B).
- [ ] Tag bundles with a hash so your cache can detect stale assets.
- [ ] Destroy the context at shutdown.

## Related topics

- [The Intel(R) TSNC workflow](./what/workflow.md)
- [Offline encoding](./what/offline_encoding.md)
- [Intel(R) TSNC API reference](../api/index.md)
- [Intel(R) TSNC tools](../tools/index.md)
