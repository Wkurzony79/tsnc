[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Functions](index.md) &gt; tsncMemoryBufferWriteFloat32

# tsncMemoryBufferWriteFloat32

Write a value at the current offset within the buffer managed by [`TsncMemoryBuffer`](../structures/TsncMemoryBuffer.md), and advance the pointer by the size of the type.

## Syntax

```c
TSNC_INTERFACE tsncMemoryBufferWriteFloat32(TsncMemoryBuffer* memoryBuffer, float value);
```

## Parameters

| Parameter | Direction | Description |
|---|---|---|
| `memoryBuffer` | out | A pointer to a [`TsncMemoryBuffer`](../structures/TsncMemoryBuffer.md) structure to initialize. |
| `value` | in | The value to write to the buffer managed by `memoryBuffer`. |

## Return value

| Return code | Description |
|---|---|
| [`TSNC_OK`](../return-codes/TSNC_OK.md) | The operation completed successfully. |
| [`TSNC_ERROR_NULL_POINTER`](../return-codes/TSNC_ERROR_NULL_POINTER.md) | The parameter `memoryBuffer` was NULL. |
| [`TSNC_ERROR_OUT_OF_BOUNDS`](../return-codes/TSNC_ERROR_OUT_OF_BOUNDS.md) | The size of the type to write would cause the `offset` field of `memoryBuffer` to exceed the size of the buffer managed by `memoryBuffer`. |

## Requirements

- Header: `host/tsnc_shared/tsnc_serializer.h`

## See also

- [`tsncMemoryBufferReadFloat32`](tsncMemoryBufferReadFloat32.md)
- [`tsncMemoryBufferGetOffset`](tsncMemoryBufferGetOffset.md)
- [`tsncMemoryBufferSetOffset`](tsncMemoryBufferSetOffset.md)
- [`TsncMemoryBuffer`](../structures/TsncMemoryBuffer.md)
