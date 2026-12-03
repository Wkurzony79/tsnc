[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Structures](index.md) &gt; TsncCompressTextureDescription

# TsncCompressTextureDescription

A structure encapsulating the description of a single texture in either a compressed or uncompressed state.

## Syntax

```c
typedef struct TsncCompressTextureDescription
{
    TsncCompressTextureDimensions dimensions;  //< The number of dimensions in the texture data.
    uint32_t                      width;       //< The width of the texture (in pixels).
    uint32_t                      height;      //< The height of the texture (in pixels). Must be 1 when <c>dimensions</c> is <c>TSNC_COMPRESS_TEXTURE_DIMENSIONS_1D</c>.
    uint16_t                      mipLevels;   //< The number of mip-levels contained in the texture.
    uint16_t                      channelCount;//< The number of tightly interleaved channels in each input pixel.
    TsncTextureFormat             format;      //< The format of the texture data.
    TsncValueFormat               valueFormat; //< The format of each channel value.
} TsncCompressTextureDescription;
```

## Members

| Member | Description |
|---|---|
| `dimensions` | The number of dimensions in the texture data. |
| `width` | The width of the texture (in pixels). |
| `height` | The height of the texture (in pixels). Must be 1 when `dimensions` is `TSNC_COMPRESS_TEXTURE_DIMENSIONS_1D`. |
| `mipLevels` | The number of mip-levels contained in the texture. |
| `channelCount` | Number of tightly interleaved channels in each input pixel. Compression accepts 1 through 4. |
| `format` | The format of the texture data. |
| `valueFormat` | The scalar format of each channel. Compression accepts UINT8 and FLOAT32. |

Mip levels are tightly packed consecutively from largest to smallest. Textures
in one compression collection must have matching dimensions, dimensionality,
and mip counts.

## Requirements

- Header: `host/tsnc_compress/tsnc_compress.h`

## See also

- [`tsncCompressContextCreate`](../functions/tsncCompressContextCreate.md)
- [`tsncCompress`](../functions/tsncCompress.md)
- [`tsncCompressAsync`](../functions/tsncCompressAsync.md)
- [`TsncCompressParameters`](../structures/TsncCompressParameters.md)
- [`TsncCompressTextureCollection`](../structures/TsncCompressTextureCollection.md)
