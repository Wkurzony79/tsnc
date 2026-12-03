[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Constants](index.md) &gt; TSNC_TEXTURE_MAX_MIP_LEVELS

# TSNC_TEXTURE_MAX_MIP_LEVELS

A definition representing the maximum number of mip levels we can support (enough for 16K image).

## Syntax

```c
#define TSNC_TEXTURE_MAX_MIP_LEVELS (15)
```


## Requirements

- Header: `host/tsnc_shared/tsnc_texture.h`

## See also

- [`TsncTextureFormat`](../enums/TsncTextureFormat.md)
- [`TSNC_TEXTURE_MAX_WIDTH`](TSNC_TEXTURE_MAX_WIDTH.md)
- [`TSNC_TEXTURE_MAX_HEIGHT`](TSNC_TEXTURE_MAX_HEIGHT.md)
- [`tsncTextureGetMipDimension`](../functions/tsncTextureGetMipDimension.md)
- [`tsncTextureGetPixelCount`](../functions/tsncTextureGetPixelCount.md)
