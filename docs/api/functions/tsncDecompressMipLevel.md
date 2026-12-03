[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Functions](index.md) &gt; tsncDecompressMipLevel

# tsncDecompressMipLevel

Documents `tsncDecompressMipLevel` from `host/tsnc_decompress/tsnc_decompress.h`.

## Syntax

```c
TSNC_INTERFACE tsncDecompressMipLevel(TsncDecompressionContext* context, uint32_t imageIndex, uint32_t mipLevel, void* buffer, size_t bufferSize);
```

## Requirements

- Header: `host/tsnc_decompress/tsnc_decompress.h`

## See also

- [`TsncDecompressionContext`](../structures/TsncDecompressionContext.md)
- [`TSNC_DECOMPRESSION_CONTEXT_MAX_DWORDS`](../constants/TSNC_DECOMPRESSION_CONTEXT_MAX_DWORDS.md)
- [`tsncTextureBundleGetOutputTextureCount`](tsncTextureBundleGetOutputTextureCount.md)
- [`tsncDecompressBlockBC1`](tsncDecompressBlockBC1.md)
- [`tsncDecompressPixelUncompressed`](tsncDecompressPixelUncompressed.md)
