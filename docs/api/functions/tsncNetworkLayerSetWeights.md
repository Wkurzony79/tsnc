[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Functions](index.md) &gt; tsncNetworkLayerSetWeights

# tsncNetworkLayerSetWeights

Sets a buffer of weights for a specific MLP network layer.

Conceptually, the network layer can be thought of as having a number of neurons which is equivalent to the number of outputs from the layer - that is each neuron produces a single output value. Therefore the number of input values determines the number of neurons in the *previous* layer in the network. This means the total number of weight values must be given by the product of these two quantities, because the layer is fully connected. Put another way, each input to a neuron must have a weight against which its contribution is multiplied before being summed to determine the neuron's total contribution to the network. 

The weights should be laid out in output-major format. That is data is stored in a 2-dimensional array structure, where each row of data contains an array of weight values which represent a series of output values, the length of which should be programmed to the network layer via [`tsncNetworkLayerSetOutputCount`](./tsncNetworkLayerSetOutputCount.md). The output values should themselves be packed into an array, the length of which should be programmed to the network layer via [`tsncNetworkLayerSetInputCount`](./tsncNetworkLayerSetInputCount.md).

For a network layer which is comprised of 16bit floating point values with a topology of 12 inputs and 16 outputs, the data layout should appear contiguously in memory in the following manner:

| Offset | `0x00` | `0x02` | `0x04` | `0x06` | `0x08` | `0x0a` | `0x0c` | `0x0e` |
|------- | ----:| ----:| ----:| ----:| ----:| ----:| ----:| ----:|
| `0x00` | `[i0,o0]` | `[i0,o1]` | `[i0,o2]` | `[i0,o3]` | `[i0,o4]` | `[i0,o5]` | `[i0,o6]` | `[i0,o7]` | 
| `0x10`   | `[i0,o8]` | `[i1,o0]` | `[i1,o1]` | `[i1,o2]` | `[i1,o3]` | `[i1,o4]` | `[i1,o5]` | `[i1,o6]` | 
| `0x20`   | `[i1,o7]` | `[i1,o8]` | `[i2,o0]` | `[i2,o1]` | `[i2,o2]` | `[i2,o3]` | `[i2,o4]` | `[i2,o5]` |
| `0x30`   | `[i2,o6]` | `[i2,o7]` | `[i2,o8]` | `[i3,o0]` | `[i3,o1]` | `[i3,o2]` | `[i3,o3]` | `[i3,o4]` |

The format of each quantity of weight data should be programmed for the entire texture bundle via [`tsncTextureBundleSetNetworkFormat`](./tsncTextureBundleSetNetworkFormat.md).

The value of the `weightCount`should therefore always be equal to the value programmed via [`tsncNetworkLayerSetOutputCount`](./tsncNetworkLayerSetOutputCount.md) multiplied by the value programmed via [`tsncNetworkLayerSetInputCount`](./tsncNetworkLayerSetInputCount.md). No such validation is made by the API at set time for any of these quantities. However, when attempting to serialize a texture bundle via [`tsncTextureBundleSerializeToBuffer`](./tsncTextureBundleSerializeToBuffer.md) the function will return an error if this condition is not met.

## Syntax

```c
TSNC_INTERFACE tsncNetworkLayerSetWeights(TsncNetworkLayer* networkLayer, void* buffer, uint32_t weightCount);
```

## Parameters

| Parameter | Direction | Description |
|---|---|---|
| `networkLayer` | in | A pointer to MLP network layer |
| `buffer` | in | A pointer to the buffer of weights |
| `weightCount` | in | The number of weights in the memory buffer pointed to by `buffer` |

## Return value

| Return code | Description |
|---|---|
| [`TSNC_OK`](../return-codes/TSNC_OK.md) | The operation completed successfully. |
| [`TSNC_ERROR_NULL_POINTER`](../return-codes/TSNC_ERROR_NULL_POINTER.md) | The operation failed due to a `NULL` pointer being passed in `networkLayer` or `buffer`. |
| [`TSNC_ERROR_INVALID_ARGUMENT`](../return-codes/TSNC_ERROR_INVALID_ARGUMENT.md) | The operation failed because `weightCount` was 0. |

## Requirements

- Header: `host/tsnc_shared/tsnc_texture_bundle.h`

## See also

- [`tsncNetworkLayerGetWeightCount`](tsncNetworkLayerGetWeightCount.md)
- [`tsncNetworkLayerGetBiasCount`](tsncNetworkLayerGetBiasCount.md)
- [`TsncNetworkLayer`](../typedefs/TsncNetworkLayer.md)
- [`tsncTextureBundleGetNetworkLayerAtIndex`](tsncTextureBundleGetNetworkLayerAtIndex.md)
