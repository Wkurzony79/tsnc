[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Functions](index.md) &gt; tsncLatentSurfaceSetData

# tsncLatentSurfaceSetData

Documents `tsncLatentSurfaceSetData` from `host/tsnc_shared/tsnc_texture_bundle.h`.

## Syntax

```c
TSNC_INTERFACE tsncLatentSurfaceSetData(const TsncLatentSurface* latentSurface, void* buffer, size_t bufferSize);
```

## Requirements

- Header: `host/tsnc_shared/tsnc_texture_bundle.h`

## See also

- [`tsncLatentSurfaceGetData`](tsncLatentSurfaceGetData.md)
- [`tsncLatentSurfaceGetDataSize`](tsncLatentSurfaceGetDataSize.md)
- [`TsncLatentSurface`](../typedefs/TsncLatentSurface.md)
- [`tsncTextureBundleGetLatentSurfaceAtIndex`](tsncTextureBundleGetLatentSurfaceAtIndex.md)
