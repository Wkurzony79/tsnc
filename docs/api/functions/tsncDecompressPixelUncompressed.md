[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Functions](index.md) &gt; tsncDecompressPixelUncompressed

# tsncDecompressPixelUncompressed

Decompress a single pixel of TSNC data.

Please note: It is much more efficient to decompress an entire BC1 block of data
at once. Unless you require to decompress a single pixel, it is advisable to consider
using [`tsncDecompressBlockBC1`](tsncDecompressBlockBC1.md) instead.

This function is thread safe and is intended to be run in parallel across many CPU threads.

## Syntax

```c
TSNC_INTERFACE tsncDecompressPixelUncompressed(TsncDecompressionContext* context,
                                               TsncColorRgba8            in0,
                                               TsncColorRgba8            in1,
                                               TsncColorRgba8            in2,
                                               TsncColorRgba8            in3,
                                               TsncColorRgba8*           out0,
                                               TsncColorRgba8*           out1,
                                               TsncColorRgba8*           out2,
                                               TsncColorRgba8*           out3);
```

## Parameters

| Parameter | Direction | Description |
|---|---|---|
| `context` | in | A pointer to a [`TsncDecompressionContext`](../structures/TsncDecompressionContext.md) structure to use for decompression. |
| `in0` | in | A single RGBA value containing latent data. |
| `in1` | in | A single RGBA value containing latent data. |
| `in2` | in | A single RGBA value containing latent data. |
| `in3` | in | A single RGBA value containing latent data. |
| `out0` | out | The address of a single [`TsncColorRgba8`](../structures/TsncColorRgba8.md) structure that will be written with a decompressed color value. |
| `out1` | out | The address of a single [`TsncColorRgba8`](../structures/TsncColorRgba8.md) structure that will be written with a decompressed color value. |
| `out2` | out | The address of a single [`TsncColorRgba8`](../structures/TsncColorRgba8.md) structure that will be written with a decompressed color value. |
| `out3` | out | The address of a single [`TsncColorRgba8`](../structures/TsncColorRgba8.md) structure that will be written with a decompressed color value. |

## Return value

| Return code | Description |
|---|---|
| [`TSNC_OK`](../return-codes/TSNC_OK.md) | The operation completed successfully. |
| [`TSNC_ERROR_NULL_POINTER`](../return-codes/TSNC_ERROR_NULL_POINTER.md) | The parameter `context` was programmed to NULL. |

## Requirements

- Header: `host/tsnc_decompress/tsnc_decompress.h`

## See also

- [`TsncDecompressionContext`](../structures/TsncDecompressionContext.md)
- [`TSNC_DECOMPRESSION_CONTEXT_MAX_DWORDS`](../constants/TSNC_DECOMPRESSION_CONTEXT_MAX_DWORDS.md)
- [`tsncDecompressMipLevel`](tsncDecompressMipLevel.md)
- [`tsncDecompressBlockBC1`](tsncDecompressBlockBC1.md)
