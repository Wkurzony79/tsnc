[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Functions](index.md) &gt; tsncLatentSurfaceGetDataSizeForRectilinearTileForMipLevel

# tsncLatentSurfaceGetDataSizeForRectilinearTileForMipLevel

Get BC1 block data size in bytes from block aligned input rect

## Syntax

```c
TSNC_INTERFACE tsncLatentSurfaceGetDataSizeForRectilinearTileForMipLevel(const TsncLatentSurface* latentSurface, uint32_t mipLevel, const TsncRectangle* inRect, size_t* outDataSize);
```

## Parameters

| Parameter | Direction | Description |
|---|---|---|
| `latentSurface` | in | A pointer to a latent surface to query. |
| `mipLevel` | in | The index of the mip level to query. |
| `inRect` | in | The input rect, can be aligned or unaligned, function will force alignment |
| `bufferSize` | out | This data size for the tile returned by the function |

## Return value

| Return code | Description |
|---|---|
| [`TSNC_OK`](../return-codes/TSNC_OK.md) | The operation completed successfully. |
| [`TSNC_ERROR_NULL_POINTER`](../return-codes/TSNC_ERROR_NULL_POINTER.md) | The operation failed due to a `NULL` pointer being passed in `latentSurface` or `inRect` or `outDataSize`. |
| [`TSNC_ERROR_OUT_OF_BOUNDS`](../return-codes/TSNC_ERROR_OUT_OF_BOUNDS.md) | The operation failed because `mipLevel` is too big or `inRect.x` and/or `inRect.y` are greater than mip size. /// @retval |
| [`TSNC_ERROR_INVALID_ARGUMENT`](../return-codes/TSNC_ERROR_INVALID_ARGUMENT.md) | The operation failed because `inRect.w` and/or `inRect.h` are `zero`. |

## Requirements

- Header: `host/tsnc_shared/tsnc_texture_bundle.h`

## See also

- [`tsncLatentSurfaceGetMipCount`](tsncLatentSurfaceGetMipCount.md)
- [`tsncLatentSurfaceGetDataSize`](tsncLatentSurfaceGetDataSize.md)
- [`TsncLatentSurface`](../typedefs/TsncLatentSurface.md)
- [`tsncTextureBundleGetLatentSurfaceAtIndex`](tsncTextureBundleGetLatentSurfaceAtIndex.md)
