[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Functions](index.md) &gt; tsncTextureBundleGetHash

# tsncTextureBundleGetHash

Get the 64-bit hash value for a texture bundle.

## Syntax

```c
TSNC_INTERFACE tsncTextureBundleGetHash(const TsncTextureBundle* textureBundle, uint64_t* outHash);
```

## Parameters

| Parameter | Direction | Description |
|---|---|---|
| `textureBundle` | in | The texture bundle to query. |
| `outHash` | out | A pointer that receives the texture-bundle hash. |

## Return value

| Return code | Description |
|---|---|
| [`TSNC_OK`](../return-codes/TSNC_OK.md) | The operation completed successfully. |
| [`TSNC_ERROR_NULL_POINTER`](../return-codes/TSNC_ERROR_NULL_POINTER.md) | `textureBundle` or `outHash` was NULL. |

## Requirements

- Header: `host/tsnc_shared/tsnc_texture_bundle.h`

## See also

- [`tsncTextureBundleSetHash`](tsncTextureBundleSetHash.md)
- [`TsncTextureBundle`](../structures/TsncTextureBundle.md)