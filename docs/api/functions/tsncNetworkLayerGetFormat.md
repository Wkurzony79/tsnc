[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Functions](index.md) &gt; tsncNetworkLayerGetFormat

# tsncNetworkLayerGetFormat

Gets the format of a network layer's weights and biases.

## Syntax

```c
TSNC_INTERFACE tsncNetworkLayerGetFormat(const TsncNetworkLayer* networkLayer, TsncValueFormat* outFormat);
```

## Parameters

| Parameter | Direction | Description |
|---|---|---|
| `networkLayer` | in | A pointer to MLP network layer |
| `outFormat` | out | The format of weights/biases in the MLP network layer, either `TSNC_VALUE_FORMAT_FLOAT16` or `TSNC_VALUE_FORMAT_FLOAT32` |

## Return value

| Return code | Description |
|---|---|
| [`TSNC_OK`](../return-codes/TSNC_OK.md) | The operation completed successfully. |
| [`TSNC_ERROR_NULL_POINTER`](../return-codes/TSNC_ERROR_NULL_POINTER.md) | The operation failed due to a `NULL` pointer being passed in `networkLayer` or `outFormat`. |

## Requirements

- Header: `host/tsnc_shared/tsnc_texture_bundle.h`

## See also

- [`tsncNetworkLayerSetFormat`](tsncNetworkLayerSetFormat.md)
- [`TsncNetworkLayer`](../typedefs/TsncNetworkLayer.md)
- [`tsncTextureBundleGetNetworkLayerAtIndex`](tsncTextureBundleGetNetworkLayerAtIndex.md)
