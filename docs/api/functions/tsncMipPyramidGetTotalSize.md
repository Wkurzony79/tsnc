[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Functions](index.md) &gt; tsncMipPyramidGetTotalSize

# tsncMipPyramidGetTotalSize

Get the destination-buffer size required to generate a requested number of mip levels.

## Syntax

```c
TSNC_INTERFACE tsncMipPyramidGetTotalSize(const TsncMipPyramidGeneratorSource* source, uint32_t count, size_t* outSize);
```

## Parameters

| Parameter | Direction | Description |
|---|---|---|
| `source` | in | The source image data and layout. |
| `count` | in | The number of mip levels to generate. |
| `outSize` | out | A pointer that receives the required destination-buffer size in bytes. |

## Return value

| Return code | Description |
|---|---|
| [`TSNC_OK`](../return-codes/TSNC_OK.md) | The operation completed successfully. |
| [`TSNC_ERROR_NULL_POINTER`](../return-codes/TSNC_ERROR_NULL_POINTER.md) | `source` or `outSize` was NULL. |

## Requirements

- Header: `host/tsnc_shared/tsnc_prefilter.h`

## See also

- [`tsncMipPyramidGenerator`](tsncMipPyramidGenerator.md)
- [`TsncMipPyramidGeneratorSource`](../structures/TsncMipPyramidGeneratorSource.md)
- [`TsncMipPyramidGeneratorDestination`](../structures/TsncMipPyramidGeneratorDestination.md)