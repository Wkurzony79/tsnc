[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Functions](index.md) &gt; tsncCompressGetCompressedBufferSize

# tsncCompressGetCompressedBufferSize

Get the size (in bytes) required for the data for a specified texture
description.

## Syntax

```c
TSNC_INTERFACE tsncCompressGetCompressedBufferSize(const TsncCompressTextureDescription* description, size_t* outSize);
```

## Parameters

| Parameter | Direction | Description |
|---|---|---|
| `description` | in | A pointer to a [`TsncCompressTextureDescription`](../structures/TsncCompressTextureDescription.md) structure. |
| `outSize` | out | The address of a 64bit quantity which will be written with the size of the data for the given description. |

## Return value

| Return code | Description |
|---|---|
| [`TSNC_OK`](../return-codes/TSNC_OK.md) | The operation completed successfully. |
| [`TSNC_ERROR_NULL_POINTER`](../return-codes/TSNC_ERROR_NULL_POINTER.md) | The operation failed because `description` or `outSize` was `NULL`. |
| [`TSNC_ERROR_OUT_OF_BOUNDS`](../return-codes/TSNC_ERROR_OUT_OF_BOUNDS.md) | The operation failed because a field of `description` value was out of bounds. |
| [`TSNC_ERROR_INVALID_ARGUMENT`](../return-codes/TSNC_ERROR_INVALID_ARGUMENT.md) | The operation failed because a field of `description` value was invalid. |

## Requirements

- Header: `host/tsnc_compress/tsnc_compress.h`

## See also

- [`tsncCompressContextCreate`](../functions/tsncCompressContextCreate.md)
- [`tsncCompress`](../functions/tsncCompress.md)
- [`tsncCompressAsync`](../functions/tsncCompressAsync.md)
- [`TsncCompressParameters`](../structures/TsncCompressParameters.md)
- [`TsncCompressTextureCollection`](../structures/TsncCompressTextureCollection.md)
