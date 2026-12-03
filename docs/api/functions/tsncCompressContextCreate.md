[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Functions](index.md) &gt; tsncCompressContextCreate

# tsncCompressContextCreate

Create a compression context for a D3D12 device.

## Syntax

```c
TSNC_INTERFACE tsncCompressContextCreate(const TsncContextParameters* contextParameters, TsncCompressContext* outContext);
```

## Parameters

| Parameter | Direction | Description |
|---|---|---|
| `contextParameters` | in | A pointer to a [`TsncContextParameters`](../structures/TsncContextParameters.md) structure describing the context. |
| `outContext` | out | The address of a [`TsncCompressContext`](../structures/TsncCompressContext.md) structure to populate. |

## Return value

| Return code | Description |
|---|---|
| [`TSNC_OK`](../return-codes/TSNC_OK.md) | The operation completed successfully. |
| [`TSNC_ERROR_NULL_POINTER`](../return-codes/TSNC_ERROR_NULL_POINTER.md) | The operation failed because `contextParameters` or `outContext` was NULL. |
| [`TSNC_ERROR_INVALID_ARGUMENT`](../return-codes/TSNC_ERROR_INVALID_ARGUMENT.md) | The operation failed because the `device` field of [`TsncContextParameters`](../structures/TsncContextParameters.md) was NULL. |

## Requirements

- Header: `host/tsnc_compress/tsnc_compress.h`

## See also

- [`tsncCompress`](../functions/tsncCompress.md)
- [`tsncCompressAsync`](../functions/tsncCompressAsync.md)
- [`TsncCompressParameters`](../structures/TsncCompressParameters.md)
- [`TsncCompressTextureCollection`](../structures/TsncCompressTextureCollection.md)
