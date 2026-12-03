[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Functions](index.md) &gt; tsncMemoryBufferReadFloat16

# tsncMemoryBufferReadFloat16

Read a 16-bit floating-point value at the current memory-buffer offset and advance the offset.

## Syntax

```c
TSNC_INTERFACE tsncMemoryBufferReadFloat16(TsncMemoryBuffer* memoryBuffer, TsncFloat16* outValue);
```

## Parameters

| Parameter | Direction | Description |
|---|---|---|
| `memoryBuffer` | in, out | The memory buffer to read from. |
| `outValue` | out | A pointer that receives the value. |

## Return value

| Return code | Description |
|---|---|
| [`TSNC_OK`](../return-codes/TSNC_OK.md) | The operation completed successfully. |
| [`TSNC_ERROR_NULL_POINTER`](../return-codes/TSNC_ERROR_NULL_POINTER.md) | `memoryBuffer` was NULL. |
| [`TSNC_ERROR_OUT_OF_BOUNDS`](../return-codes/TSNC_ERROR_OUT_OF_BOUNDS.md) | Reading the value would exceed the backing buffer. |

## Requirements

- Header: `host/tsnc_shared/tsnc_serializer.h`

## See also

- [`tsncMemoryBufferWriteFloat16`](tsncMemoryBufferWriteFloat16.md)
- [`tsncMemoryBufferGetOffset`](tsncMemoryBufferGetOffset.md)
- [`TsncMemoryBuffer`](../structures/TsncMemoryBuffer.md)