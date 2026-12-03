[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Functions](index.md) &gt; tsncMemoryBufferGetOffset

# tsncMemoryBufferGetOffset

Get the current offset within the buffer managed by [`TsncMemoryBuffer`](../structures/TsncMemoryBuffer.md).

## Syntax

```c
TSNC_INTERFACE tsncMemoryBufferGetOffset(TsncMemoryBuffer* memoryBuffer, size_t* outOffset);
```

## Parameters

| Parameter | Direction | Description |
|---|---|---|
| `memoryBuffer` | in | A pointer to a [`TsncMemoryBuffer`](../structures/TsncMemoryBuffer.md) structure to initialize. |
| `outOffset` | out | The address of a `size_t` where the current offset into the buffer managed by `memoryBuffer` can be written. |

## Return value

| Return code | Description |
|---|---|
| [`TSNC_OK`](../return-codes/TSNC_OK.md) | The operation completed successfully. |
| [`TSNC_ERROR_NULL_POINTER`](../return-codes/TSNC_ERROR_NULL_POINTER.md) | The parameter `memoryBuffer` or `outOffset` was NULL. |

## Requirements

- Header: `host/tsnc_shared/tsnc_serializer.h`

## See also

- [`tsncMemoryBufferGetOffset`](tsncMemoryBufferGetOffset.md)
- [`tsncMemoryBufferSetOffset`](tsncMemoryBufferSetOffset.md)
- [`TsncMemoryBuffer`](../structures/TsncMemoryBuffer.md)
