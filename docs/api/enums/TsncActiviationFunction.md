[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Enumerations](index.md) &gt; TsncActiviationFunction

# TsncActiviationFunction

The type of activation function used in the model layers.

## Syntax

```c
typedef enum TsncActiviationFunction
{
    TSNC_ACTIVATION_FUNCTION_RELU = 0,  ///< The activation function used is a rectified linear unit (ReLU).
    TSNC_ACTIVATION_FUNCTION_SILU = 1,  ///< The activation function used is a sigmoid linear unit (SiLU).
    TSNC_ACTIVATION_FUNCTION_GELU = 2   ///< The activation function used is a gaussian error linear unit (GeLU).
} TsncActiviationFunction;
```


## Constants

| Constant | Description |
|---|---|
| `TSNC_ACTIVATION_FUNCTION_RELU` | The activation function used is a rectified linear unit (ReLU). |
| `TSNC_ACTIVATION_FUNCTION_SILU` | The activation function used is a sigmoid linear unit (SiLU). |
| `TSNC_ACTIVATION_FUNCTION_GELU` | The activation function used is a gaussian error linear unit (GeLU). |

## Requirements

- Header: `host/tsnc_shared/tsnc_texture_bundle.h`

## See also

- [`tsncTextureBundleGetActivationFunction`](../functions/tsncTextureBundleGetActivationFunction.md)
- [`tsncTextureBundleSetActivationFunction`](../functions/tsncTextureBundleSetActivationFunction.md)
- [`TsncTextureBundle`](../structures/TsncTextureBundle.md)
