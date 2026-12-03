[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Enumerations](index.md) &gt; TsncCompressTextureDimensions

# TsncCompressTextureDimensions

An enumeration of texture dimensions.

## Syntax

```c
typedef enum TsncCompressTextureDimensions
{
    TSNC_COMPRESS_TEXTURE_DIMENSIONS_UNKNOWN  = 0,  //< The texture dimensions are not known.
    TSNC_COMPRESS_TEXTURE_DIMENSIONS_1D       = 1,  //< The texture is 1 dimensional.
    TSNC_COMPRESS_TEXTURE_DIMENSIONS_2D       = 2,  //< The texture is 2 dimensional.
    TSNC_COMPRESS_TEXTURE_DIMENSIONS_RESERVED = 3   //< Reserved for future use.
} TsncCompressTextureDimensions;
```


## Constants

| Constant | Description |
|---|---|
| `TSNC_COMPRESS_TEXTURE_DIMENSIONS_UNKNOWN` | The texture dimensions are not known. |
| `TSNC_COMPRESS_TEXTURE_DIMENSIONS_1D` | The texture is 1 dimensional. |
| `TSNC_COMPRESS_TEXTURE_DIMENSIONS_2D` | The texture is 2 dimensional. |
| `TSNC_COMPRESS_TEXTURE_DIMENSIONS_RESERVED` | Reserved for future use. |

## Requirements

- Header: `host/tsnc_compress/tsnc_compress.h`

## See also

- [`tsncCompressContextCreate`](../functions/tsncCompressContextCreate.md)
- [`tsncCompress`](../functions/tsncCompress.md)
- [`tsncCompressAsync`](../functions/tsncCompressAsync.md)
- [`TsncCompressParameters`](../structures/TsncCompressParameters.md)
- [`TsncCompressTextureCollection`](../structures/TsncCompressTextureCollection.md)
