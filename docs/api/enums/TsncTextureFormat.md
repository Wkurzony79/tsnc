[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Enumerations](index.md) &gt; TsncTextureFormat

# TsncTextureFormat

An enumeration of supported texture formats.

## Syntax

```c
typedef enum TsncTextureFormat
{
    TSNC_TEXTURE_FORMAT_UNKNOWN      =-1,  ///< The format of the texture is unknown.
    TSNC_TEXTURE_FORMAT_BC1          = 0,  ///< The latent space data is encoded as a BC1 texture.
    TSNC_TEXTURE_FORMAT_UNCOMPRESSED = 1   ///< The latent space data is uncompressed.
} TsncTextureFormat;
```


## Constants

| Constant | Description |
|---|---|
| `TSNC_TEXTURE_FORMAT_UNKNOWN` | The format of the texture is unknown. |
| `TSNC_TEXTURE_FORMAT_BC1` | The latent space data is encoded as a BC1 texture. |
| `TSNC_TEXTURE_FORMAT_UNCOMPRESSED` | The latent space data is uncompressed. |

## Requirements

- Header: `host/tsnc_shared/tsnc_texture.h`

## See also

- [`TSNC_TEXTURE_MAX_WIDTH`](../constants/TSNC_TEXTURE_MAX_WIDTH.md)
- [`TSNC_TEXTURE_MAX_HEIGHT`](../constants/TSNC_TEXTURE_MAX_HEIGHT.md)
- [`TSNC_TEXTURE_MAX_MIP_LEVELS`](../constants/TSNC_TEXTURE_MAX_MIP_LEVELS.md)
- [`tsncTextureGetMipDimension`](../functions/tsncTextureGetMipDimension.md)
- [`tsncTextureGetPixelCount`](../functions/tsncTextureGetPixelCount.md)
