[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Functions](index.md) &gt; tsncDecompressBlockBC1

# tsncDecompressBlockBC1

Decompress a BC1 block of texture data corresponding to all layers encoded in the bundle.

Depending on the contents of the texture bundle used to initialize the
[`TsncDecompressionContext`](../structures/TsncDecompressionContext.md) structure, the number of out* parameters written will
vary. This is dependent on the amount of data that was used as input to construct
the original texture bundle.

This function is thread safe and is intended to be run in parallel across many CPU threads.

## Syntax

```c
TSNC_INTERFACE tsncDecompressBlockBC1(TsncDecompressionContext* context,
                                      TsncBc1Block              block0,
                                      TsncBc1Block              block1,
                                      TsncBc1Block              block2,
                                      TsncBc1Block              block3,
                                      TsncColorRgba8            outPixels[TSNC_TEXTURE_BUNDLE_MAX_LATENTS * TSNC_BC1_BLOCK_PIXELS]);
```

## Parameters

| Parameter | Direction | Description |
|---|---|---|
| `context` | in | A pointer to a [`TsncDecompressionContext`](../structures/TsncDecompressionContext.md) structure to use for decompression. |
| `block0` | in | A single BC1 data block containing latent data. |
| `block1` | in | A single BC1 data block containing latent data. |
| `block2` | in | A single BC1 data block containing latent data. |
| `block3` | in | A single BC1 data block containing latent data. |
| `out0` | out | An array of 16 pixels which will contain decompressed color values. |
| `out1` | out | An array of 16 pixels which will contain decompressed color values. |
| `out2` | out | An array of 16 pixels which will contain decompressed color values. |
| `out3` | out | An array of 16 pixels which will contain decompressed color values. |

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
- [`tsncDecompressPixelUncompressed`](tsncDecompressPixelUncompressed.md)
