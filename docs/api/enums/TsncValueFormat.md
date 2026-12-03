[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Enumerations](index.md) &gt; TsncValueFormat

# TsncValueFormat

The format of quantities representing the weights and biases of a TSNC network.

## Syntax

```c
typedef enum TsncValueFormat
{
    TSNC_VALUE_FORMAT_UNKNOWN = -1, ///< The value format is unknown.
    TSNC_VALUE_FORMAT_FLOAT32 = 0,  ///< The value format used is an IEEE-754 32bit floating point value.
    TSNC_VALUE_FORMAT_FLOAT16 = 1,  ///< The value format used is a 16bit floating point value.
} TsncValueFormat;
```


## Constants

| Constant | Description |
|---|---|
| `TSNC_VALUE_FORMAT_UNKNOWN` | The value format used is unknown. |
| `TSNC_VALUE_FORMAT_FLOAT32` | The value format used is an IEEE-754 32bit floating point value. |
| `TSNC_VALUE_FORMAT_FLOAT16` | The value format used is a 16bit floating point value. |

## Requirements

- Header: `host/tsnc_shared/tsnc_texture_bundle.h`

## See also

- [`tsncTextureBundleGetNetworkFormat`](../functions/tsncTextureBundleGetNetworkFormat.md)
- [`tsncTextureBundleSetNetworkFormat`](../functions/tsncTextureBundleSetNetworkFormat.md)
- [`tsncNetworkLayerGetFormat`](../functions/tsncNetworkLayerGetFormat.md)
- [`TsncTextureBundle`](../structures/TsncTextureBundle.md)
- [`TsncNetworkLayer`](../typedefs/TsncNetworkLayer.md)
