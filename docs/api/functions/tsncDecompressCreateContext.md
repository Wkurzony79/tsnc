[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Functions](index.md) &gt; tsncDecompressCreateContext

# tsncDecompressCreateContext

Create a decompression context for a texture bundle.

## Syntax

```c
TSNC_INTERFACE tsncDecompressCreateContext(TsncTextureBundle* textureBundle, TsncDecompressionContext* outContext);
```

## Parameters

| Parameter | Direction | Description |
|---|---|---|
| `textureBundle` | in | The texture bundle to decompress. |
| `outContext` | out | A pointer to a [`TsncDecompressionContext`](../structures/TsncDecompressionContext.md) structure to populate. |

## Return value

| Return code | Description |
|---|---|
| [`TSNC_OK`](../return-codes/TSNC_OK.md) | The operation completed successfully. |
| [`TSNC_ERROR_NULL_POINTER`](../return-codes/TSNC_ERROR_NULL_POINTER.md) | `textureBundle` or `outContext` was NULL. |
| [`TSNC_ERROR_INVALID_FORMAT`](../return-codes/TSNC_ERROR_INVALID_FORMAT.md) | `textureBundle` was not valid. |

## Requirements

- Header: `host/tsnc_decompress/tsnc_decompress.h`

## See also

- [`tsncDecompressMipLevel`](tsncDecompressMipLevel.md)
- [`tsncDecompressBlockBC1`](tsncDecompressBlockBC1.md)
- [`TsncTextureBundle`](../structures/TsncTextureBundle.md)
- [`TsncDecompressionContext`](../structures/TsncDecompressionContext.md)