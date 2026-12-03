[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Functions](index.md) &gt; tsncLatentSurfaceGetMipCount

# tsncLatentSurfaceGetMipCount

Gets the mip count of the a latent surface

## Syntax

```c
TSNC_INTERFACE tsncLatentSurfaceGetMipCount(const TsncLatentSurface* latentSurface, uint32_t* outMipCount);
```

## Parameters

| Parameter | Direction | Description |
|---|---|---|
| `latentSurface` | in | A pointer to a latent surface |
| `outMipCount` | out | The number of mips in the surfaces mip chain |

## Return value

| Return code | Description |
|---|---|
| [`TSNC_OK`](../return-codes/TSNC_OK.md) | The operation completed successfully. |
| [`TSNC_ERROR_NULL_POINTER`](../return-codes/TSNC_ERROR_NULL_POINTER.md) | The operation failed due to a `NULL` pointer being passed in `latentSurface` or `outMipCount`. |

## Requirements

- Header: `host/tsnc_shared/tsnc_texture_bundle.h`

## See also

- [`tsncLatentSurfaceSetMipCount`](tsncLatentSurfaceSetMipCount.md)
- [`TsncLatentSurface`](../typedefs/TsncLatentSurface.md)
- [`tsncTextureBundleGetLatentSurfaceAtIndex`](tsncTextureBundleGetLatentSurfaceAtIndex.md)
