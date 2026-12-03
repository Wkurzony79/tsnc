[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Structures](index.md) &gt; TsncCompressTextureCollection

# TsncCompressTextureCollection

A structure encapsulating a collection of textures.

## Syntax

```c
typedef struct TsncCompressTextureCollection
{
    TsncCompressTexture textures[TSNC_COMPRESS_MAX_TEXTURES];  //< A set of textures.
    uint32_t            textureCount;                          //< The number of textures used within <c>textures</c>. Must be between 2 and 12 for compression.
} TsncCompressTextureCollection;
```

## Members

| Member | Description |
|---|---|
| `TSNC_COMPRESS_MAX_TEXTURES` | A set of textures. |
| `textureCount` | Number of source textures. Compression accepts 2 through 12 images containing 6 through 12 channels in total. |

Channels are flattened in texture order and channel order, then packed into RGB
outputs. The final output is zero-padded when necessary. Original source-image
boundaries are not stored in the texture bundle.

## Requirements

- Header: `host/tsnc_compress/tsnc_compress.h`

## See also

- [`tsncCompressContextCreate`](../functions/tsncCompressContextCreate.md)
- [`tsncCompress`](../functions/tsncCompress.md)
- [`tsncCompressAsync`](../functions/tsncCompressAsync.md)
- [`TsncCompressParameters`](../structures/TsncCompressParameters.md)
- [`TsncCompressTextureCollection`](../structures/TsncCompressTextureCollection.md)
