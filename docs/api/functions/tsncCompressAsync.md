[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Functions](index.md) &gt; tsncCompressAsync

# tsncCompressAsync

Perform the compression process for a set of input textures using the
supplied compress context.

This function kicks work to the GPU described by the D3D12 device specified
during `context` creation, but does not block the calling thread. A call to
this function should be paired with a call to [`tsncCompressWaitAsync`](tsncCompressWaitAsync.md)

If you want to synchronously compress textures, you can use the sync
variant of this function, [`tsncCompress`](tsncCompress.md)

## Syntax

```c
TSNC_INTERFACE tsncCompressAsync(TsncCompressContext* context, const TsncCompressParameters* parameters, const TsncCompressTextureCollection* inputTextures);
```

## Parameters

| Parameter | Direction | Description |
|---|---|---|
| `context` | in | A pointer to a [`TsncCompressContext`](../structures/TsncCompressContext.md) structure that was created using [`tsncCompressContextCreate`](tsncCompressContextCreate.md). |
| `parameters` | in | A pointer to a [`TsncCompressParameters`](../structures/TsncCompressParameters.md) structure that contains the compression parameters. |
| `inputTextures` | in | A pointer to a [`TsncCompressTextureCollection`](../structures/TsncCompressTextureCollection.md) structure that contains the input texture collection to compress. |

## Return value

| Return code | Description |
|---|---|
| [`TSNC_OK`](../return-codes/TSNC_OK.md) | The operation completed successfully. |
| [`TSNC_ERROR_NULL_POINTER`](../return-codes/TSNC_ERROR_NULL_POINTER.md) | The operation failed because `context`, `parameters`, or `inputTextures` was NULL. |
| [`TSNC_ERROR_INVALID_ARGUMENT`](../return-codes/TSNC_ERROR_INVALID_ARGUMENT.md) | The input image count, per-image channel count, or aggregate channel count was outside the supported range, or input image descriptions were incompatible. |
| [`TSNC_ERROR_INVALID_ARGUMENT`](../return-codes/TSNC_ERROR_INVALID_ARGUMENT.md) | The operation failed because an invalid `depth` value was specified in `parameters`. |
| `TSNC_ERROR_DX12` | The operation failed because of a DX12 error. |

## Requirements

- Header: `host/tsnc_compress/tsnc_compress.h`

## See also

- [`tsncCompressWaitAsync`](tsncCompressWaitAsync.md)
- [`tsncCompress`](tsncCompress.md)
- [`tsncCompressContextCreate`](tsncCompressContextCreate.md)
- [`TsncCompressParameters`](../structures/TsncCompressParameters.md)
- [`TsncCompressTextureCollection`](../structures/TsncCompressTextureCollection.md)
- [`TsncTextureBundle`](../structures/TsncTextureBundle.md)
