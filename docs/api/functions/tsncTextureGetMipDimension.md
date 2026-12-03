[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Functions](index.md) &gt; tsncTextureGetMipDimension

# tsncTextureGetMipDimension

A helper function to get compute the size of the largest dimension of a specified
mip level given a largest dimension (in pixels) and the desired level index.

## Syntax

```c
inline uint32_t tsncTextureGetMipDimension(uint32_t dimension, uint32_t mipIndex)
```

## Parameters

| Parameter | Direction | Description |
|---|---|---|
| `dimension` | in | The size of the dimension, in pixels. |
| `mipIndex` | in | The mip level to begin calculation at. |

## Return value

| Return value | Description |
|---|---|
| Return value | The number of mip levels required for a mip chain given the input parameters. |

## Requirements

- Header: `host/tsnc_shared/tsnc_texture.h`

## See also

- [`TsncTextureFormat`](../enums/TsncTextureFormat.md)
- [`TSNC_TEXTURE_MAX_WIDTH`](../constants/TSNC_TEXTURE_MAX_WIDTH.md)
- [`TSNC_TEXTURE_MAX_HEIGHT`](../constants/TSNC_TEXTURE_MAX_HEIGHT.md)
- [`TSNC_TEXTURE_MAX_MIP_LEVELS`](../constants/TSNC_TEXTURE_MAX_MIP_LEVELS.md)
- [`tsncTextureGetPixelCount`](tsncTextureGetPixelCount.md)
