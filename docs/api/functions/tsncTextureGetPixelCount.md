[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Functions](index.md) &gt; tsncTextureGetPixelCount

# tsncTextureGetPixelCount

A helper to work out the number of pixels in a mip chain where the highest
resolution mip level is as specified, and the number of mip levels to calculate
is given by `mipCount`.

## Syntax

```c
inline uint32_t tsncTextureGetPixelCount(uint32_t width, uint32_t height, uint32_t mipCount)
```

## Parameters

| Parameter | Direction | Description |
|---|---|---|
| `width` | in | The width of the top-level mip. |
| `height` | in | The height of the top-level mip. |
| `mipCount` | in | The number of mips to compute the pixel count for. |

## Return value

| Return value | Description |
|---|---|
| Return value | The maximum number of mip levels required for a mip chain of depth `mipCount` of a texture at the specified resolution. |

## Requirements

- Header: `host/tsnc_shared/tsnc_texture.h`

## See also

- [`TsncTextureFormat`](../enums/TsncTextureFormat.md)
- [`TSNC_TEXTURE_MAX_WIDTH`](../constants/TSNC_TEXTURE_MAX_WIDTH.md)
- [`TSNC_TEXTURE_MAX_HEIGHT`](../constants/TSNC_TEXTURE_MAX_HEIGHT.md)
- [`TSNC_TEXTURE_MAX_MIP_LEVELS`](../constants/TSNC_TEXTURE_MAX_MIP_LEVELS.md)
- [`tsncTextureGetMipDimension`](tsncTextureGetMipDimension.md)
