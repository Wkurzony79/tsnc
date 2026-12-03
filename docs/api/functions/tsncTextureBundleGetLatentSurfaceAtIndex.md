[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Functions](index.md) &gt; tsncTextureBundleGetLatentSurfaceAtIndex

# tsncTextureBundleGetLatentSurfaceAtIndex

Get the count of latent surfaces stored in the texture bundle.

## Syntax

```c
TSNC_INTERFACE tsncTextureBundleGetLatentSurfaceAtIndex(const TsncTextureBundle* textureBundle, uint32_t latentIndex, TsncLatentSurface** outLatent);
```

## Parameters

| Parameter | Direction | Description |
|---|---|---|
| `textureBundle` | in | A pointer to the texture bundle |
| `outLatentCount` | out | The count of latent surfaces stored in the texture bundle |

## Return value

| Return code | Description |
|---|---|
| [`TSNC_OK`](../return-codes/TSNC_OK.md) | The operation completed successfully. |
| [`TSNC_ERROR_NULL_POINTER`](../return-codes/TSNC_ERROR_NULL_POINTER.md) | The operation failed due to a `NULL` pointer being passed in `textureBundle` or `outLatentCount`. |

## Requirements

- Header: `host/tsnc_shared/tsnc_texture_bundle.h`

## See also

- [`tsncTextureBundleGetLatentCount`](tsncTextureBundleGetLatentCount.md)
- [`TsncTextureBundle`](../structures/TsncTextureBundle.md)
