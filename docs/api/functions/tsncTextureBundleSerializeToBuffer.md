[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Functions](index.md) &gt; tsncTextureBundleSerializeToBuffer

# tsncTextureBundleSerializeToBuffer

Serialize a texture bundle to a buffer.

## Syntax

```c
TSNC_INTERFACE tsncTextureBundleSerializeToBuffer(const TsncTextureBundle* textureBundle, void* outBuffer, size_t outBufferSize);
```

## Parameters

| Parameter | Direction | Description |
|---|---|---|
| `textureBundle` | in | A pointer to a [`TsncTextureBundle`](../structures/TsncTextureBundle.md) to measure the serialized size for. |
| `outBuffer` | out | A pointer to a buffer that will contain the serialized texture bundle. |
| `outBufferSize` | out | The size of the buffer pointed to by `outBUffer`. |

## Return value

| Return code | Description |
|---|---|
| [`TSNC_OK`](../return-codes/TSNC_OK.md) | The operation completed successfully. |
| [`TSNC_ERROR_NULL_POINTER`](../return-codes/TSNC_ERROR_NULL_POINTER.md) | The operation failed due to a `NULL` pointer being passed in `textureBundle` or `outBuffer`. |

## Requirements

- Header: `host/tsnc_shared/tsnc_texture_bundle.h`

## See also

- [`tsncTextureBundleGetBufferSize`](tsncTextureBundleGetBufferSize.md)
- [`tsncTextureBundleCreateFromBuffer`](tsncTextureBundleCreateFromBuffer.md)
- [`TsncTextureBundle`](../structures/TsncTextureBundle.md)
