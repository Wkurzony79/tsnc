[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Structures](index.md) &gt; TsncDecompressionContext

# TsncDecompressionContext

An opaque decompression context which is created for decompression operations.

## Syntax

```c
typedef struct TsncDecompressionContext
{
    uint32_t dwords[TSNC_DECOMPRESSION_CONTEXT_MAX_DWORDS];  //< Opaque set of DWORDs containing the context state.
} TsncDecompressionContext;
```

## Members

| Member | Description |
|---|---|
| `TSNC_DECOMPRESSION_CONTEXT_MAX_DWORDS` | Opaque set of DWORDs containing the context state. |

## Requirements

- Header: `host/tsnc_decompress/tsnc_decompress.h`

## See also

- [`TSNC_DECOMPRESSION_CONTEXT_MAX_DWORDS`](../constants/TSNC_DECOMPRESSION_CONTEXT_MAX_DWORDS.md)
- [`tsncDecompressMipLevel`](../functions/tsncDecompressMipLevel.md)
- [`tsncDecompressBlockBC1`](../functions/tsncDecompressBlockBC1.md)
- [`tsncDecompressPixelUncompressed`](../functions/tsncDecompressPixelUncompressed.md)
