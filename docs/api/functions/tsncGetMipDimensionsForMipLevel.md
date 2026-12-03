[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Functions](index.md) &gt; tsncGetMipDimensionsForMipLevel

# tsncGetMipDimensionsForMipLevel

A helper function to compute the mip dimensions for a specific mip within a latent surface.

## Syntax

```c
TSNC_INTERFACE tsncGetMipDimensionsForMipLevel(TsncLatentSurface* latentSurface, uint32_t mipLevel, uint32_t* outWidth, uint32_t* outHeight);
```

## Parameters

| Parameter | Direction | Description |
|---|---|---|
| `latentSurface` | in | A pointer to a [`TsncLatentSurface`](../typedefs/TsncLatentSurface.md). |
| `mipLevel` | in | The index of the mip level to compute the dimensions for. |
| `outWidth` | out | The address of a uint32_t value which will contain the width. |
| `outHeight` | out | The address of a uint32_t value which will contain the height. |

## Requirements

- Header: `host/tsnc_shared/tsnc_texture_bundle.h`

## See also

- [`tsncLatentSurfaceGetMipCount`](tsncLatentSurfaceGetMipCount.md)
- [`tsncLatentSurfaceGetDataForMipLevel`](tsncLatentSurfaceGetDataForMipLevel.md)
