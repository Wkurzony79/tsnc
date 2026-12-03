[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Functions](index.md) &gt; tsncCompressContextDestroy

# tsncCompressContextDestroy

Destroy a compression context and release its resources.

## Syntax

```c
TSNC_INTERFACE tsncCompressContextDestroy(TsncCompressContext* context);
```

## Parameters

| Parameter | Direction | Description |
|---|---|---|
| `context` | in, out | The compression context to destroy. |

## Return value

| Return code | Description |
|---|---|
| [`TSNC_OK`](../return-codes/TSNC_OK.md) | The operation completed successfully. |
| [`TSNC_ERROR_NULL_POINTER`](../return-codes/TSNC_ERROR_NULL_POINTER.md) | `context` was NULL. |

## Requirements

- Header: `host/tsnc_compress/tsnc_compress.h`

## See also

- [`tsncCompressContextCreate`](tsncCompressContextCreate.md)
- [`TsncCompressContext`](../structures/TsncCompressContext.md)