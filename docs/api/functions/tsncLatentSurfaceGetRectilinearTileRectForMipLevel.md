[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Functions](index.md) &gt; tsncLatentSurfaceGetRectilinearTileRectForMipLevel

# tsncLatentSurfaceGetRectilinearTileRectForMipLevel

Get BC1 block aligned rect from unaligned rect

## Syntax

```c
TSNC_INTERFACE tsncLatentSurfaceGetRectilinearTileRectForMipLevel(const TsncLatentSurface* latentSurface, uint32_t mipLevel, const TsncRectangle* inRect, TsncRectangle* outRect);
```

## Parameters

| Parameter | Direction | Description |
|---|---|---|
| `latentSurface` | in | A pointer to a latent surface to query. |
| `mipLevel` | in | The index of the mip level to query. |
| `inRect` | in | The unaligned input rect to align bc1 blocks. |
| `outRect` | out | The BC1 block aligned rect - clipped to mip size. |

## Return value

| Return code | Description |
|---|---|
| [`TSNC_OK`](../return-codes/TSNC_OK.md) | The operation completed successfully. |
| [`TSNC_ERROR_NULL_POINTER`](../return-codes/TSNC_ERROR_NULL_POINTER.md) | The operation failed due to a `NULL` pointer being passed in `latentSurface` or `inRect` or `outRect`. |
| [`TSNC_ERROR_OUT_OF_BOUNDS`](../return-codes/TSNC_ERROR_OUT_OF_BOUNDS.md) | The operation failed because `mipLevel` is too big or `inRect.x` and/or `inRect.y` are greater than mip size. /// @retval |
| [`TSNC_ERROR_INVALID_ARGUMENT`](../return-codes/TSNC_ERROR_INVALID_ARGUMENT.md) | The operation failed because `inRect.w` and/or `inRect.h` are `zero`. |

## Requirements

- Header: `host/tsnc_shared/tsnc_texture_bundle.h`

## See also

- [`tsncLatentSurfaceGetMipCount`](tsncLatentSurfaceGetMipCount.md)
- [`TsncLatentSurface`](../typedefs/TsncLatentSurface.md)
- [`tsncTextureBundleGetLatentSurfaceAtIndex`](tsncTextureBundleGetLatentSurfaceAtIndex.md)
