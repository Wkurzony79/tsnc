[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Constants](index.md) &gt; TSNC_BC1_BLOCK_BYTES

# TSNC_BC1_BLOCK_BYTES

A definition representing the number of bytes in a single BC1 compressed block.

For BC1 format textures, this number is 8 bytes. Arranged as two RGB 565 endpoints, and then a set of 16, 2bit indices which determine the position along the line between the end points the pixel lays.

## Syntax

```c
#define TSNC_BC1_BLOCK_BYTES (8)
```


## Requirements

- Header: `host/tsnc_shared/tsnc_bc1.h`

## See also

- [`TsncBc1Block`](../structures/TsncBc1Block.md)
- [`TSNC_BC1_BLOCK_WIDTH`](TSNC_BC1_BLOCK_WIDTH.md)
- [`TSNC_BC1_BLOCK_HEIGHT`](TSNC_BC1_BLOCK_HEIGHT.md)
- [`TSNC_BC1_BLOCK_PIXELS`](TSNC_BC1_BLOCK_PIXELS.md)
- [`TSNC_BC1_CHANNELS`](TSNC_BC1_CHANNELS.md)
- [`tsncDecodeBc1Block`](../functions/tsncDecodeBc1Block.md)
- [`tsncDecodeBc1Image`](../functions/tsncDecodeBc1Image.md)
- [`tsncGetBlockCount`](../functions/tsncGetBlockCount.md)
