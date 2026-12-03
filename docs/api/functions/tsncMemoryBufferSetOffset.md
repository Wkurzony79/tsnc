[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Functions](index.md) &gt; tsncMemoryBufferSetOffset

# tsncMemoryBufferSetOffset

Set the current offset within the buffer managed by [`TsncMemoryBuffer`](../structures/TsncMemoryBuffer.md).

## Syntax

```c
TSNC_INTERFACE tsncMemoryBufferSetOffset(TsncMemoryBuffer* memoryBuffer, size_t offset);
```

## Parameters

| Parameter | Direction | Description |
|---|---|---|
| `memoryBuffer` | out | A pointer to a [`TsncMemoryBuffer`](../structures/TsncMemoryBuffer.md) structure to initialize. |
| `offset` | in | The offset into the buffer managed by `memoryBuffer`. |

## Return value

| Return code | Description |
|---|---|
| [`TSNC_OK`](../return-codes/TSNC_OK.md) | The operation completed successfully. |
| [`TSNC_ERROR_NULL_POINTER`](../return-codes/TSNC_ERROR_NULL_POINTER.md) | The parameter `memoryBuffer` was NULL. |
| [`TSNC_ERROR_OUT_OF_BOUNDS`](../return-codes/TSNC_ERROR_OUT_OF_BOUNDS.md) | The parameter `offset` was larger than the size of the buffer managed by `memoryBuffer`. |

## Requirements

- Header: `host/tsnc_shared/tsnc_serializer.h`

## See also

- [`tsncMemoryBufferGetOffset`](tsncMemoryBufferGetOffset.md)
- [`tsncMemoryBufferSetOffset`](tsncMemoryBufferSetOffset.md)
- [`TsncMemoryBuffer`](../structures/TsncMemoryBuffer.md)
