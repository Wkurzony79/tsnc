[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Functions](index.md) &gt; tsncMemoryBufferInitialize

# tsncMemoryBufferInitialize

Initialize a memory buffer for serialization and deserialization.

## Syntax

```c
TSNC_INTERFACE tsncMemoryBufferInitialize(TsncMemoryBuffer* memoryBuffer, void* buffer, size_t bufferSize);
```

## Parameters

| Parameter | Direction | Description |
|---|---|---|
| `memoryBuffer` | out | A pointer to a [`TsncMemoryBuffer`](../structures/TsncMemoryBuffer.md) structure to initialize. |
| `buffer` | in | A pointer to the backing memory buffer. |
| `bufferSize` | in | The size of `buffer` in bytes. |

## Return value

| Return code | Description |
|---|---|
| [`TSNC_OK`](../return-codes/TSNC_OK.md) | The operation completed successfully. |
| [`TSNC_ERROR_NULL_POINTER`](../return-codes/TSNC_ERROR_NULL_POINTER.md) | `memoryBuffer` or `buffer` was NULL. |
| [`TSNC_ERROR_INVALID_ARGUMENT`](../return-codes/TSNC_ERROR_INVALID_ARGUMENT.md) | `bufferSize` was 0. |

## Requirements

- Header: `host/tsnc_shared/tsnc_serializer.h`

## See also

- [`tsncMemoryBufferReset`](tsncMemoryBufferReset.md)
- [`tsncMemoryBufferGetOffset`](tsncMemoryBufferGetOffset.md)
- [`TsncMemoryBuffer`](../structures/TsncMemoryBuffer.md)