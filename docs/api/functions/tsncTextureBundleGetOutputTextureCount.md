[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Functions](index.md) &gt; tsncTextureBundleGetOutputTextureCount

# tsncTextureBundleGetOutputTextureCount

Get the number of output textures encoded in a texture bundle.

The count is derived from the packed RGB output channels in the bundle's final
network layer. Use it to size output resource arrays and validate texture indices.

## Syntax

```c
TSNC_INTERFACE tsncTextureBundleGetOutputTextureCount(const TsncTextureBundle* textureBundle, uint32_t* outTextureCount);
```

## Parameters

| Parameter | Direction | Description |
|---|---|---|
| `textureBundle` | in | A pointer to the texture bundle. |
| `outTextureCount` | out | The number of output textures encoded in the texture bundle. |

## Return value

| Return code | Description |
|---|---|
| [`TSNC_OK`](../return-codes/TSNC_OK.md) | The operation completed successfully. |
| [`TSNC_ERROR_NULL_POINTER`](../return-codes/TSNC_ERROR_NULL_POINTER.md) | The operation failed due to a `NULL` pointer being passed in `textureBundle` or `outTextureCount`. |
| [`TSNC_ERROR_INVALID_FORMAT`](../return-codes/TSNC_ERROR_INVALID_FORMAT.md) | The texture bundle has no output layer, or its final layer does not contain a positive multiple of [`TSNC_MAX_CHANNELS_PER_TEXTURE`](../constants/TSNC_MAX_CHANNELS_PER_TEXTURE.md) output channels. |

## Requirements

- Header: `host/tsnc_shared/tsnc_texture_bundle.h`

## See also

- [`TsncTextureBundle`](../structures/TsncTextureBundle.md)
- [`TSNC_MAX_CHANNELS_PER_TEXTURE`](../constants/TSNC_MAX_CHANNELS_PER_TEXTURE.md)
- [`tsncDecompressMipLevel`](tsncDecompressMipLevel.md)
