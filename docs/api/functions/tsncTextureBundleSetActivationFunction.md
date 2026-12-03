[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Functions](index.md) &gt; tsncTextureBundleSetActivationFunction

# tsncTextureBundleSetActivationFunction

Set the activation function used during training.

## Syntax

```c
TSNC_INTERFACE tsncTextureBundleSetActivationFunction(TsncTextureBundle* textureBundle, TsncActiviationFunction activationFunction);
```

## Parameters

| Parameter | Direction | Description |
|---|---|---|
| `textureBundle` | in | A pointer to the texture bundle |
| `activationFunction` | in | The activation function to texture bundle |

## Return value

| Return code | Description |
|---|---|
| [`TSNC_OK`](../return-codes/TSNC_OK.md) | The operation completed successfully. |
| [`TSNC_ERROR_NULL_POINTER`](../return-codes/TSNC_ERROR_NULL_POINTER.md) | The operation failed due to a `NULL` pointer being passed in `textureBundle`. |
| [`TSNC_ERROR_MISSING_ARGUMENT`](../return-codes/TSNC_ERROR_MISSING_ARGUMENT.md) | The operation failed because `activationFunction` was not valid. |

## Requirements

- Header: `host/tsnc_shared/tsnc_texture_bundle.h`

## See also

- [`TsncTextureBundle`](../structures/TsncTextureBundle.md)
- [`TsncActiviationFunction`](../enums/TsncActiviationFunction.md)
