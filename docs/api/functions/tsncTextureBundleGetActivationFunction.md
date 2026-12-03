[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Functions](index.md) &gt; tsncTextureBundleGetActivationFunction

# tsncTextureBundleGetActivationFunction

Get the activation function specified in training.

## Syntax

```c
TSNC_INTERFACE tsncTextureBundleGetActivationFunction(const TsncTextureBundle* textureBundle, TsncActiviationFunction* outActivationFunction);
```

## Parameters

| Parameter | Direction | Description |
|---|---|---|
| `textureBundle` | in | A pointer to the texture bundle |
| `outActivationFunction` | out | The activation function used by the bundle |

## Return value

| Return code | Description |
|---|---|
| [`TSNC_OK`](../return-codes/TSNC_OK.md) | The operation completed successfully. |
| [`TSNC_ERROR_NULL_POINTER`](../return-codes/TSNC_ERROR_NULL_POINTER.md) | The operation failed due to a `NULL` pointer being passed in `textureBundle` or `outActivationFunction`. |

## Requirements

- Header: `host/tsnc_shared/tsnc_texture_bundle.h`

## See also

- [`TsncTextureBundle`](../structures/TsncTextureBundle.md)
- [`TsncActiviationFunction`](../enums/TsncActiviationFunction.md)
