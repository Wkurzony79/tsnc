[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Functions](index.md) &gt; tsncNetworkLayerSetBiases

# tsncNetworkLayerSetBiases

Sets a buffer of biases for a specific MLP network layer.

Data should be laid out as a contiguous array of values which is equal to the length programmed by the `biasCount` parameters. The value of `biasCount` should also be equivalent to the value programmed to the network layer via [`tsncNetworkLayerSetOutputCount`](./tsncNetworkLayerSetOutputCount.md). This is because there should be a single bias for each neuron in the fully connected layer, and the number of neurons can be thought of as the output count of the layer.

## Syntax

```c
TSNC_INTERFACE tsncNetworkLayerSetBiases(TsncNetworkLayer* networkLayer, void* buffer, uint32_t biasCount);
```

## Parameters

| Parameter | Direction | Description |
|---|---|---|
| `networkLayer` | in | A pointer to MLP network layer |
| `buffer` | in | A pointer to the buffer of weights |
| `biasCount` | in | The number of biases in the memory buffer pointed to by `buffer` |

## Return value

| Return code | Description |
|---|---|
| [`TSNC_OK`](../return-codes/TSNC_OK.md) | The operation completed successfully. |
| [`TSNC_ERROR_NULL_POINTER`](../return-codes/TSNC_ERROR_NULL_POINTER.md) | The operation failed due to a `NULL` pointer being passed in `networkLayer` or `buffer`. |
| [`TSNC_ERROR_INVALID_ARGUMENT`](../return-codes/TSNC_ERROR_INVALID_ARGUMENT.md) | The operation failed because `biasCount` was 0. |

## Requirements

- Header: `host/tsnc_shared/tsnc_texture_bundle.h`

## See also

- [`tsncNetworkLayerGetWeightCount`](tsncNetworkLayerGetWeightCount.md)
- [`tsncNetworkLayerGetBiasCount`](tsncNetworkLayerGetBiasCount.md)
- [`TsncNetworkLayer`](../typedefs/TsncNetworkLayer.md)
- [`tsncTextureBundleGetNetworkLayerAtIndex`](tsncTextureBundleGetNetworkLayerAtIndex.md)
