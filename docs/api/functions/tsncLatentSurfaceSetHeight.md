[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Functions](index.md) &gt; tsncLatentSurfaceSetHeight

# tsncLatentSurfaceSetHeight

Set the height in pixels of a latent surface

## Syntax

```c
TSNC_INTERFACE tsncLatentSurfaceSetHeight(TsncLatentSurface* latentSurface, uint32_t height);
```

## Parameters

| Parameter | Direction | Description |
|---|---|---|
| `latentSurface` | out | A pointer to a latent surface to set the height for. |
| `height` | in | The height of the latent surface. |

## Return value

| Return code | Description |
|---|---|
| [`TSNC_OK`](../return-codes/TSNC_OK.md) | The operation completed successfully. |
| [`TSNC_ERROR_NULL_POINTER`](../return-codes/TSNC_ERROR_NULL_POINTER.md) | The operation failed due to a `NULL` pointer being passed in `latentSurface`. |
| [`TSNC_ERROR_OUT_OF_BOUNDS`](../return-codes/TSNC_ERROR_OUT_OF_BOUNDS.md) | The operation failed because `height` exceeded [`TSNC_TEXTURE_MAX_HEIGHT`](../constants/TSNC_TEXTURE_MAX_HEIGHT.md). |

## Requirements

- Header: `host/tsnc_shared/tsnc_texture_bundle.h`

## See also

- [`tsncLatentSurfaceGetHeight`](tsncLatentSurfaceGetHeight.md)
- [`TsncLatentSurface`](../typedefs/TsncLatentSurface.md)
- [`tsncTextureBundleGetLatentSurfaceAtIndex`](tsncTextureBundleGetLatentSurfaceAtIndex.md)
