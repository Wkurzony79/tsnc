[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Functions](index.md) &gt; tsncLatentSurfaceGetDataSizeForMipLevel

# tsncLatentSurfaceGetDataSizeForMipLevel

Gets the size in bytes of a specific mip level within a latent surface

## Syntax

```c
TSNC_INTERFACE tsncLatentSurfaceGetDataSizeForMipLevel(const TsncLatentSurface* latentSurface, uint32_t mipLevel, size_t* outDataSize);
```

## Parameters

| Parameter | Direction | Description |
|---|---|---|
| `latentSurface` | in | A pointer to a latent surface |
| `outDataSize` | out | The size in bytes of the latent surface |

## Return value

| Return code | Description |
|---|---|
| [`TSNC_OK`](../return-codes/TSNC_OK.md) | The operation completed successfully. |
| [`TSNC_ERROR_NULL_POINTER`](../return-codes/TSNC_ERROR_NULL_POINTER.md) | The operation failed due to a `NULL` pointer being passed in `latentSurface` or `outDataSize`. |
| [`TSNC_ERROR_OUT_OF_BOUNDS`](../return-codes/TSNC_ERROR_OUT_OF_BOUNDS.md) | The operation failed due to `mipLevel` exceeding the mip count of the latent surface. |

## Requirements

- Header: `host/tsnc_shared/tsnc_texture_bundle.h`

## See also

- [`tsncLatentSurfaceGetMipCount`](tsncLatentSurfaceGetMipCount.md)
- [`tsncLatentSurfaceGetDataSize`](tsncLatentSurfaceGetDataSize.md)
- [`TsncLatentSurface`](../typedefs/TsncLatentSurface.md)
- [`tsncTextureBundleGetLatentSurfaceAtIndex`](tsncTextureBundleGetLatentSurfaceAtIndex.md)
