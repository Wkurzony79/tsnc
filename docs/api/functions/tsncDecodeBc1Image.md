[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Functions](index.md) &gt; tsncDecodeBc1Image

# tsncDecodeBc1Image

Documents `tsncDecodeBc1Image` from `host/tsnc_shared/tsnc_bc1.h`.

## Syntax

```c
TSNC_INTERFACE tsncDecodeBc1Image(const TsncBc1Block* block, TsncColorRgba8* outPixels, uint32_t width, uint32_t height);
```

## Requirements

- Header: `host/tsnc_shared/tsnc_bc1.h`

## See also

- [`TsncBc1Block`](../structures/TsncBc1Block.md)
- [`TSNC_BC1_BLOCK_WIDTH`](../constants/TSNC_BC1_BLOCK_WIDTH.md)
- [`TSNC_BC1_BLOCK_HEIGHT`](../constants/TSNC_BC1_BLOCK_HEIGHT.md)
- [`TSNC_BC1_BLOCK_PIXELS`](../constants/TSNC_BC1_BLOCK_PIXELS.md)
- [`TSNC_BC1_BLOCK_BYTES`](../constants/TSNC_BC1_BLOCK_BYTES.md)
- [`TSNC_BC1_CHANNELS`](../constants/TSNC_BC1_CHANNELS.md)
- [`tsncDecodeBc1Block`](tsncDecodeBc1Block.md)
- [`tsncGetBlockCount`](tsncGetBlockCount.md)
