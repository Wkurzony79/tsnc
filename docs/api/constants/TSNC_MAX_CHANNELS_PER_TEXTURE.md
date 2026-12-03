[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Constants](index.md) &gt; TSNC_MAX_CHANNELS_PER_TEXTURE

# TSNC_MAX_CHANNELS_PER_TEXTURE

A define describing the number of channels in each packed RGB output texture.

## Syntax

```c
#define TSNC_MAX_CHANNELS_PER_TEXTURE (3)
```

Use `TSNC_COMPRESSION_MAX_CHANNELS_PER_INPUT_IMAGE` for the source-image limit.


## Requirements

- Header: `host/tsnc_shared/tsnc_texture_bundle.h`

## See also

- [`tsncTextureBundleGetOutputTextureCount`](../functions/tsncTextureBundleGetOutputTextureCount.md)
- [`tsncCompressContextCreate`](../functions/tsncCompressContextCreate.md)
- [`tsncCompress`](../functions/tsncCompress.md)
- [`tsncCompressAsync`](../functions/tsncCompressAsync.md)
- [`TsncCompressParameters`](../structures/TsncCompressParameters.md)
- [`TsncCompressTextureCollection`](../structures/TsncCompressTextureCollection.md)
