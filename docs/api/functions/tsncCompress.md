[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Functions](index.md) &gt; tsncCompress

# tsncCompress

Perform the compression process for a set of input textures using the
supplied compress context.

This function kicks work to the GPU described by the D3D12 device specified
during `context` creation. It is also synchronous, and will wait on
the CPU until the GPU work is completed and the `outTextureBundle` is
then assembled.

If you want to asynchronously compress textures, you can use the async
variants of this function.

## Syntax

```c
TSNC_INTERFACE tsncCompress(TsncCompressContext* context, const TsncCompressParameters* parameters, const TsncCompressTextureCollection* inputTextures, void* dataBuffer, size_t dataBufferSize, TsncTextureBundle* outTextureBundle);
```

## Parameters

| Parameter | Direction | Description |
|---|---|---|
| `context` | in | A pointer to a [`TsncCompressContext`](../structures/TsncCompressContext.md) structure that was created using [`tsncCompressContextCreate`](tsncCompressContextCreate.md). |
| `parameters` | in | A pointer to a [`TsncCompressParameters`](../structures/TsncCompressParameters.md) structure that contains the compression parameters. |
| `dataBuffer` | in | A pointer to a region of memory that will be used when created the [`TsncTextureBundle`](../structures/TsncTextureBundle.md) to store its backing data. |
| `dataBufferSize` | in | The size of the buffer pointed to by `dataBuffer`. |
| `inputTextures` | in | A pointer to a [`TsncCompressTextureCollection`](../structures/TsncCompressTextureCollection.md) structure that contains the input texture collection to compress. |
| `outTextureBundle` | out | A pointer to a [`TsncTextureBundle`](../structures/TsncTextureBundle.md) structure that will contain the compressed input textures. |

## Return value

| Return code | Description |
|---|---|
| [`TSNC_OK`](../return-codes/TSNC_OK.md) | The operation completed successfully. |
| [`TSNC_ERROR_NULL_POINTER`](../return-codes/TSNC_ERROR_NULL_POINTER.md) | The operation failed because `context`, `parameters`, `inputTextures`, or `outTextureBundle` was NULL. |
| [`TSNC_ERROR_INVALID_ARGUMENT`](../return-codes/TSNC_ERROR_INVALID_ARGUMENT.md) | The input image count, per-image channel count, or aggregate channel count was outside the supported range, or input image descriptions were incompatible. |
| [`TSNC_ERROR_INVALID_ARGUMENT`](../return-codes/TSNC_ERROR_INVALID_ARGUMENT.md) | The operation failed because an invalid `depth` value was specified in `parameters`. |
| [`TSNC_ERROR_DX12_ERROR`](../return-codes/TSNC_ERROR_DX12_ERROR.md) | The operation failed because of a DX12 error. |

## Requirements

- Header: `host/tsnc_compress/tsnc_compress.h`

## See also

- [`tsncCompressAsync`](tsncCompressAsync.md)
- [`tsncCompressWaitAsync`](tsncCompressWaitAsync.md)
- [`tsncCompressContextCreate`](tsncCompressContextCreate.md)
- [`TsncCompressParameters`](../structures/TsncCompressParameters.md)
- [`TsncCompressTextureCollection`](../structures/TsncCompressTextureCollection.md)
- [`TsncTextureBundle`](../structures/TsncTextureBundle.md)
