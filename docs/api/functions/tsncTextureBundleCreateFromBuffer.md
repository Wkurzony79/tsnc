[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Functions](index.md) &gt; tsncTextureBundleCreateFromBuffer

# tsncTextureBundleCreateFromBuffer

Create a [`TsncTextureBundle`](../structures/TsncTextureBundle.md) from a buffer of memory.

The memory buffer should remain live for the duration of the [`TsncTextureBundle`](../structures/TsncTextureBundle.md) that is
created. This is because the texture bundle indirects into the contents of the buffer, in
order to avoid performing extranous memory copies.

If the calling code wants the API to behave as-if it took a deep copy of `buffer`, this
can be achieved by the calling code performing a memcpy before making a call to this function.

## Syntax

```c
TSNC_INTERFACE tsncTextureBundleCreateFromBuffer(const void* buffer, size_t bufferSize, TsncTextureBundle* outTextureBundle);
```

## Parameters

| Parameter | Direction | Description |
|---|---|---|
| `buffer` | in | A pointer to a buffer of memory containing serialized a TSNC texture bundle. |
| `bufferSize` | in | The size (in bytes) of the buffer pointed to by `buffer`. |
| `outTextureBundle` | out | A pointer to a [`TsncTextureBundle`](../structures/TsncTextureBundle.md) structure that will be populated. |

## Return value

| Return code | Description |
|---|---|
| [`TSNC_OK`](../return-codes/TSNC_OK.md) | The operation completed successfully. |
| [`TSNC_ERROR_NULL_POINTER`](../return-codes/TSNC_ERROR_NULL_POINTER.md) | The operation failed due to a `NULL` pointer being passed in `buffer` or `outTextureBundle`. |
| [`TSNC_ERROR_INVALID_FORMAT`](../return-codes/TSNC_ERROR_INVALID_FORMAT.md) | The operation failed because the contents of `buffer` was not a valid TSNC texture bundle. |

## Requirements

- Header: `host/tsnc_shared/tsnc_texture_bundle.h`

## See also

- [`tsncTextureBundleSerializeToBuffer`](tsncTextureBundleSerializeToBuffer.md)
- [`tsncTextureBundleGetBufferSize`](tsncTextureBundleGetBufferSize.md)
- [`TsncTextureBundle`](../structures/TsncTextureBundle.md)
