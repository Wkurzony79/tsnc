[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Functions](index.md) &gt; tsncCompressGetCompressedBundleDataSize

# tsncCompressGetCompressedBundleDataSize

Get the buffer size required for the texture bundle produced by compression.

## Syntax

```c
TSNC_INTERFACE tsncCompressGetCompressedBundleDataSize(const TsncCompressParameters* parameters, const TsncCompressTextureCollection* inputTextures, size_t* outSize);
```

## Parameters

| Parameter | Direction | Description |
|---|---|---|
| `parameters` | in | Compression parameters. |
| `inputTextures` | in | The input texture collection to compress. |
| `outSize` | out | A pointer that receives the required buffer size in bytes. |

## Return value

| Return code | Description |
|---|---|
| [`TSNC_OK`](../return-codes/TSNC_OK.md) | The operation completed successfully. |
| [`TSNC_ERROR_NULL_POINTER`](../return-codes/TSNC_ERROR_NULL_POINTER.md) | An input or output pointer was NULL. |
| [`TSNC_ERROR_INVALID_ARGUMENT`](../return-codes/TSNC_ERROR_INVALID_ARGUMENT.md) | The compression parameters or input textures were not valid. |

## Requirements

- Header: `host/tsnc_compress/tsnc_compress.h`

## See also

- [`tsncCompress`](tsncCompress.md)
- [`TsncCompressParameters`](../structures/TsncCompressParameters.md)
- [`TsncCompressTextureCollection`](../structures/TsncCompressTextureCollection.md)