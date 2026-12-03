[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Functions](index.md) &gt; tsncTextureBundleGetNetworkLayerAtIndex

# tsncTextureBundleGetNetworkLayerAtIndex

Gets an MLP network layer at a given index.

## Syntax

```c
TSNC_INTERFACE tsncTextureBundleGetNetworkLayerAtIndex(const TsncTextureBundle* textureBundle, uint32_t layerIndex, TsncNetworkLayer** outLayer);
```

## Parameters

| Parameter | Direction | Description |
|---|---|---|
| `textureBundle` | in | A pointer to the texture bundle |
| `layerIndex` | in | The zero-based index of the layer being requested |
| `outLayer` | out | A pointer to the layer requested |

## Return value

| Return code | Description |
|---|---|
| [`TSNC_OK`](../return-codes/TSNC_OK.md) | The operation completed successfully. |
| [`TSNC_ERROR_NULL_POINTER`](../return-codes/TSNC_ERROR_NULL_POINTER.md) | The operation failed due to a `NULL` pointer being passed in `textureBundle` or `outLayer`. |
| [`TSNC_ERROR_OUT_OF_BOUNDS`](../return-codes/TSNC_ERROR_OUT_OF_BOUNDS.md) | The operation failed due to `layerIndex` exceeding the layer count. |

## Requirements

- Header: `host/tsnc_shared/tsnc_texture_bundle.h`

## See also

- [`tsncTextureBundleGetNetworkLayerAtIndex`](tsncTextureBundleGetNetworkLayerAtIndex.md)
- [`TsncTextureBundle`](../structures/TsncTextureBundle.md)
