[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Constants](index.md) &gt; TSNC_BC1_BLOCK_HEIGHT

# TSNC_BC1_BLOCK_HEIGHT

A definition representing the height of a BC1 compressed block (in pixels).

For BC1 textures, this is 4, as the entire block is 4x4.

## Syntax

```c
#define TSNC_BC1_BLOCK_HEIGHT (4)
```


## Requirements

- Header: `host/tsnc_shared/tsnc_bc1.h`

## See also

- [`TsncBc1Block`](../structures/TsncBc1Block.md)
- [`TSNC_BC1_BLOCK_WIDTH`](TSNC_BC1_BLOCK_WIDTH.md)
- [`TSNC_BC1_BLOCK_PIXELS`](TSNC_BC1_BLOCK_PIXELS.md)
- [`TSNC_BC1_BLOCK_BYTES`](TSNC_BC1_BLOCK_BYTES.md)
- [`TSNC_BC1_CHANNELS`](TSNC_BC1_CHANNELS.md)
- [`tsncDecodeBc1Block`](../functions/tsncDecodeBc1Block.md)
- [`tsncDecodeBc1Image`](../functions/tsncDecodeBc1Image.md)
- [`tsncGetBlockCount`](../functions/tsncGetBlockCount.md)
