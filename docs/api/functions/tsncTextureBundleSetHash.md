[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Functions](index.md) &gt; tsncTextureBundleSetHash

# tsncTextureBundleSetHash

Set the 64-bit hash value for a texture bundle.

## Syntax

```c
TSNC_INTERFACE tsncTextureBundleSetHash(TsncTextureBundle* textureBundle, uint64_t hash);
```

## Parameters

| Parameter | Direction | Description |
|---|---|---|
| `textureBundle` | in, out | The texture bundle to update. |
| `hash` | in | The hash value to assign. |

## Return value

| Return code | Description |
|---|---|
| [`TSNC_OK`](../return-codes/TSNC_OK.md) | The operation completed successfully. |
| [`TSNC_ERROR_NULL_POINTER`](../return-codes/TSNC_ERROR_NULL_POINTER.md) | `textureBundle` was NULL. |

## Requirements

- Header: `host/tsnc_shared/tsnc_texture_bundle.h`

## See also

- [`tsncTextureBundleGetHash`](tsncTextureBundleGetHash.md)
- [`TsncTextureBundle`](../structures/TsncTextureBundle.md)