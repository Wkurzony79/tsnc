[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Functions](index.md) &gt; tsncDecodeBc1Block

# tsncDecodeBc1Block

Decode a single 4x4 BC1 block into an array of 16 pixels.

The values written into `outPixels` will be written in row-major order.

## Syntax

```c
TSNC_INTERFACE tsncDecodeBc1Block(const TsncBc1Block* block, TsncColorRgba8* outPixels);
```

## Parameters

| Parameter | Direction | Description |
|---|---|---|
| `block` | in | A pointer to a [`TsncBc1Block`](../structures/TsncBc1Block.md) containing the encoded BC1 block. |
| `outPixels` | out | A pointer to an array of [`TsncColorRgba8`](../structures/TsncColorRgba8.md) values where the decoded pixels will be written. |

## Return value

| Return code | Description |
|---|---|
| [`TSNC_OK`](../return-codes/TSNC_OK.md) | The operation completed successfully. |
| [`TSNC_ERROR_NULL_POINTER`](../return-codes/TSNC_ERROR_NULL_POINTER.md) | The operation failed because `block` or `outPixels` was NULL. |

## Requirements

- Header: `host/tsnc_shared/tsnc_bc1.h`

## See also

- [`TsncBc1Block`](../structures/TsncBc1Block.md)
- [`TSNC_BC1_BLOCK_WIDTH`](../constants/TSNC_BC1_BLOCK_WIDTH.md)
- [`TSNC_BC1_BLOCK_HEIGHT`](../constants/TSNC_BC1_BLOCK_HEIGHT.md)
- [`TSNC_BC1_BLOCK_PIXELS`](../constants/TSNC_BC1_BLOCK_PIXELS.md)
- [`TSNC_BC1_BLOCK_BYTES`](../constants/TSNC_BC1_BLOCK_BYTES.md)
- [`TSNC_BC1_CHANNELS`](../constants/TSNC_BC1_CHANNELS.md)
- [`tsncDecodeBc1Image`](tsncDecodeBc1Image.md)
- [`tsncGetBlockCount`](tsncGetBlockCount.md)
