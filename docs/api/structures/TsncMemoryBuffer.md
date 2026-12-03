[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Structures](index.md) &gt; TsncMemoryBuffer

# TsncMemoryBuffer

A structure encapsulating a memory buffer.

## Syntax

```c
typedef struct TsncMemoryBuffer
{
    void*  memoryBuffer;      //< A pointer to a buffer of memory to manage.
    size_t memoryBufferSize;  //< The size (in bytes) of the buffer pointed to by <c>memoryBuffer</c>.
    size_t offset;            //< The current offset within <c>memoryBuffer</c>.
} TsncMemoryBuffer;
```

## Members

| Member | Description |
|---|---|
| `memoryBuffer` | A pointer to a buffer of memory to manage. |
| `memoryBufferSize` | The size (in bytes) of the buffer pointed to by `memoryBuffer`. |
| `offset` | The current offset within `memoryBuffer`. |

## Requirements

- Header: `host/tsnc_shared/tsnc_serializer.h`

