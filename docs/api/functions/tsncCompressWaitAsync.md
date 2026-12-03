[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Functions](index.md) &gt; tsncCompressWaitAsync

# tsncCompressWaitAsync

Wait for the GPU to complete compression work that was previously kicked to a context using [`tsncCompressAsync`](tsncCompressAsync.md).

Create a [`TsncTextureBundle`](../structures/TsncTextureBundle.md) containing the results.

This function blocks the calling thread until the GPU has completed.

## Syntax

```c
TSNC_INTERFACE tsncCompressWaitAsync(TsncCompressContext* context, void* dataBuffer, size_t dataBufferSize, TsncTextureBundle* outTextureBundle);
```

## Parameters

| Parameter | Direction | Description |
|---|---|---|
| `context` | in | A pointer to a [`TsncCompressContext`](../structures/TsncCompressContext.md) structure that was created using [`tsncCompressContextCreate`](tsncCompressContextCreate.md). |
| `dataBuffer` | in | A pointer to a region of memory that will be used when creating the [`TsncTextureBundle`](../structures/TsncTextureBundle.md) to store its backing data. |
| `dataBufferSize` | in | The size of the buffer pointed to by `dataBuffer`. |
| `outTextureBundle` | out | A pointer to a [`TsncTextureBundle`](../structures/TsncTextureBundle.md) structure that will contain the compressed input textures. |

## Return value

| Return code | Description |
|---|---|
| [`TSNC_OK`](../return-codes/TSNC_OK.md) | The operation completed successfully. |
| [`TSNC_ERROR_NULL_POINTER`](../return-codes/TSNC_ERROR_NULL_POINTER.md) | The operation failed because `context` or `outTextureBundle` was NULL. |
| `TSNC_ERROR_DX12` | The operation failed because of a DX12 error. |

## Requirements

- Header: `host/tsnc_compress/tsnc_compress.h`

## See also

- [`tsncCompressAsync`](tsncCompressAsync.md)
- [`tsncCompress`](tsncCompress.md)
- [`TsncTextureBundle`](../structures/TsncTextureBundle.md)
- [`TsncCompressContext`](../structures/TsncCompressContext.md)