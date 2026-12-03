[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Functions](index.md) &gt; tsncLatentSurfaceGetDataForMipLevel

# tsncLatentSurfaceGetDataForMipLevel

Gets a pointer to the data for a specific mip level in the latent surface

## Syntax

```c
TSNC_INTERFACE tsncLatentSurfaceGetDataForMipLevel(const TsncLatentSurface* latentSurface, uint32_t mipLevel, void** outBuffer);
```

## Parameters

| Parameter | Direction | Description |
|---|---|---|
| `latentSurface` | in | A pointer to a latent surface |
| `outBuffer` | out | A pointer to the raw mip values stored at a specific mip level |

## Return value

| Return code | Description |
|---|---|
| [`TSNC_OK`](../return-codes/TSNC_OK.md) | The operation completed successfully. |
| [`TSNC_ERROR_NULL_POINTER`](../return-codes/TSNC_ERROR_NULL_POINTER.md) | The operation failed due to a `NULL` pointer being passed in `latentSurface` or `outBuffer`. |
| [`TSNC_ERROR_OUT_OF_BOUNDS`](../return-codes/TSNC_ERROR_OUT_OF_BOUNDS.md) | The operation failed due to `mipLevel` exceeding the mip count of the latent surface. |

## Requirements

- Header: `host/tsnc_shared/tsnc_texture_bundle.h`

## See also

- [`tsncLatentSurfaceGetMipCount`](tsncLatentSurfaceGetMipCount.md)
- [`tsncLatentSurfaceGetDataSize`](tsncLatentSurfaceGetDataSize.md)
- [`TsncLatentSurface`](../typedefs/TsncLatentSurface.md)
- [`tsncTextureBundleGetLatentSurfaceAtIndex`](tsncTextureBundleGetLatentSurfaceAtIndex.md)
