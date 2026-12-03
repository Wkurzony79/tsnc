[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Functions](index.md) &gt; tsncLatentSurfaceGetDataForBC1Block

# tsncLatentSurfaceGetDataForBC1Block

Documents `tsncLatentSurfaceGetDataForBC1Block` from `host/tsnc_shared/tsnc_texture_bundle.h`.

## Syntax

```c
TSNC_INTERFACE tsncLatentSurfaceGetDataForBC1Block(const TsncLatentSurface* latentSurface, uint32_t mipLevel, uint32_t x, uint32_t y, uint8_t dataBlock[8]);
```

## Requirements

- Header: `host/tsnc_shared/tsnc_texture_bundle.h`

## See also

- [`tsncLatentSurfaceGetDataSize`](tsncLatentSurfaceGetDataSize.md)
- [`TsncLatentSurface`](../typedefs/TsncLatentSurface.md)
- [`tsncTextureBundleGetLatentSurfaceAtIndex`](tsncTextureBundleGetLatentSurfaceAtIndex.md)
