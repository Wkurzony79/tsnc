[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Functions](index.md) &gt; tsncTextureBundleGetNetworkLayerCount

# tsncTextureBundleGetNetworkLayerCount

Gets the number of layers of the MLP network.

## Syntax

```c
TSNC_INTERFACE tsncTextureBundleGetNetworkLayerCount(const TsncTextureBundle* textureBundle, uint32_t* outLayerCount);
```

## Parameters

| Parameter | Direction | Description |
|---|---|---|
| `textureBundle` | in | A pointer to the texture bundle |
| `outLayerCount` | out | The count of layers in the MLP network |

## Return value

| Return code | Description |
|---|---|
| [`TSNC_OK`](../return-codes/TSNC_OK.md) | The operation completed successfully. |
| [`TSNC_ERROR_NULL_POINTER`](../return-codes/TSNC_ERROR_NULL_POINTER.md) | The operation failed due to a `NULL` pointer being passed in `textureBundle` or `outLayerCount`. |

## Requirements

- Header: `host/tsnc_shared/tsnc_texture_bundle.h`

## See also

- [`tsncTextureBundleGetNetworkLayerAtIndex`](tsncTextureBundleGetNetworkLayerAtIndex.md)
- [`TsncTextureBundle`](../structures/TsncTextureBundle.md)
