[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Functions](index.md) &gt; tsncGetBlockCount

# tsncGetBlockCount

Get the number of BC blocks for a full mip chain of a given resolution.

## Syntax

```c
uint32_t tsncGetBlockCount(uint32_t width, uint32_t height);
```

## Parameters

| Parameter | Direction | Description |
|---|---|---|
| `width` | in | The width of the top-level mip. |
| `height` | in | The height of the top-level mip.# |

## Return value

| Return value | Description |
|---|---|
| Return value | The maximum number of BC blocks required for a full mip chain of a texture at the specified resolution. |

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
- [`tsncDecodeBc1Image`](tsncDecodeBc1Image.md)
