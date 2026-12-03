[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Structures](index.md) &gt; TsncTextureBundle

# TsncTextureBundle

A structure encapsulating the description of a complete texture bundle.

A texture bundle is comprised of a collection of latent space textures, as
well as an array of network layers. The network layers present the weights
and biases that form a layer in the multi-layer perceptron.

## Syntax

```c
typedef struct TsncTextureBundle
{
    uint32_t dwords[TSNC_TEXTURE_BUNDLE_MAX_DWORDS];  ///< A set of opaque DWORDs containing the texture bundle.
} TsncTextureBundle;
```

## Members

| Member | Description |
|---|---|
| `TSNC_TEXTURE_BUNDLE_MAX_DWORDS` | A set of opaque DWORDs containing the texture bundle. |

## Requirements

- Header: `host/tsnc_shared/tsnc_texture_bundle.h`

## See also

- [`tsncTextureBundleCreateFromBuffer`](../functions/tsncTextureBundleCreateFromBuffer.md)
- [`tsncTextureBundleSerializeToBuffer`](../functions/tsncTextureBundleSerializeToBuffer.md)
- [`tsncTextureBundleGetOutputTextureCount`](../functions/tsncTextureBundleGetOutputTextureCount.md)
- [`tsncTextureBundleGetLatentSurfaceAtIndex`](../functions/tsncTextureBundleGetLatentSurfaceAtIndex.md)
- [`tsncTextureBundleGetNetworkLayerAtIndex`](../functions/tsncTextureBundleGetNetworkLayerAtIndex.md)
- [`TsncLatentSurface`](../typedefs/TsncLatentSurface.md)
- [`TsncNetworkLayer`](../typedefs/TsncNetworkLayer.md)
