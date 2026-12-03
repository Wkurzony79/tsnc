[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Functions](index.md) &gt; tsncTextureBundleGetBufferSize

# tsncTextureBundleGetBufferSize

Calculate size of buffer required to serialize a texture bundle.

## Syntax

```c
TSNC_INTERFACE tsncTextureBundleGetBufferSize(const TsncTextureBundle* textureBundle, size_t* outBufferSize);
```

## Parameters

| Parameter | Direction | Description |
|---|---|---|
| `textureBundle` | in | A pointer to a [`TsncTextureBundle`](../structures/TsncTextureBundle.md) to measure the serialized size for. |
| `outBufferSize` | out | A pointer to a size_t that will be written with the measured serialized size of `textureBundle`. |

## Return value

| Return code | Description |
|---|---|
| [`TSNC_OK`](../return-codes/TSNC_OK.md) | The operation completed successfully. |
| [`TSNC_ERROR_NULL_POINTER`](../return-codes/TSNC_ERROR_NULL_POINTER.md) | The operation failed due to a `NULL` pointer being passed in `textureBundle` or `outBufferSize`. |

## Requirements

- Header: `host/tsnc_shared/tsnc_texture_bundle.h`

## See also

- [`TsncTextureBundle`](../structures/TsncTextureBundle.md)
