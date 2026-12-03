[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Functions](index.md) &gt; tsncTextureBundleGetNetworkLayers

# tsncTextureBundleGetNetworkLayers

Gets an array of MLP network layers.

## Syntax

```c
TSNC_INTERFACE tsncTextureBundleGetNetworkLayers(const TsncTextureBundle* textureBundle, uint32_t layerCount, TsncNetworkLayer** outLayers);
```

## Parameters

| Parameter | Direction | Description |
|---|---|---|
| `textureBundle` | in | A pointer to the texture bundle |
| `layerCount` | in | The number of layers being requested starting at layer zero. |
| `outLayers` | out | A pointer to the array of MLP network layers requested |

## Return value

| Return code | Description |
|---|---|
| [`TSNC_OK`](../return-codes/TSNC_OK.md) | The operation completed successfully. |
| [`TSNC_ERROR_NULL_POINTER`](../return-codes/TSNC_ERROR_NULL_POINTER.md) | The operation failed due to a `NULL` pointer being passed in `textureBundle` or `outLayers`. |

## Requirements

- Header: `host/tsnc_shared/tsnc_texture_bundle.h`

## See also

- [`tsncTextureBundleGetNetworkLayerAtIndex`](tsncTextureBundleGetNetworkLayerAtIndex.md)
- [`TsncTextureBundle`](../structures/TsncTextureBundle.md)
