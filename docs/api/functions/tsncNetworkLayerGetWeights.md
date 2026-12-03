[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Functions](index.md) &gt; tsncNetworkLayerGetWeights

# tsncNetworkLayerGetWeights

Gets a pointer to an array of weight values for a specific MLP network layer.

Conceptually, the network layer can be thought of as having a number of neurons which is equivalent to the number of outputs from the layer - that is each neuron produces a single output value. Therefore the number of input values determines the number of neurons in the *previous* layer in the network. This means the total number of weight values must be given by the product of these two quantities, because the layer is fully connected. Put another way, each input to a neuron must have a weight against which its contribution is multiplied before being summed to determine the neuron's total contribution to the network. 

The weights are laid out in output-major format. That is data is stored in a 2-dimensional array structure, where each row of data contains an array of weight values which represent a series of output values, the length of which is determined by the value acquired via [`tsncNetworkLayerGetOutputCount`](./tsncNetworkLayerGetOutputCount.md). The output values are themselves packed into an array the length of which is determined by the value acquired via [`tsncNetworkLayerGetInputCount`](./tsncNetworkLayerGetInputCount.md).

For a network layer which is comprised of 16bit floating point values with a topology of 12 inputs and 16 outputs, the data layout will appear contiguously in memory in the following manner:

| Offset | `0x00` | `0x02` | `0x04` | `0x06` | `0x08` | `0x0a` | `0x0c` | `0x0e` |
|------- | ----:| ----:| ----:| ----:| ----:| ----:| ----:| ----:|
| `0x00` | `[i0,o0]` | `[i0,o1]` | `[i0,o2]` | `[i0,o3]` | `[i0,o4]` | `[i0,o5]` | `[i0,o6]` | `[i0,o7]` | 
| `0x10`   | `[i0,o8]` | `[i1,o0]` | `[i1,o1]` | `[i1,o2]` | `[i1,o3]` | `[i1,o4]` | `[i1,o5]` | `[i1,o6]` | 
| `0x20`   | `[i1,o7]` | `[i1,o8]` | `[i2,o0]` | `[i2,o1]` | `[i2,o2]` | `[i2,o3]` | `[i2,o4]` | `[i2,o5]` |
| `0x30`   | `[i2,o6]` | `[i2,o7]` | `[i2,o8]` | `[i3,o0]` | `[i3,o1]` | `[i3,o2]` | `[i3,o3]` | `[i3,o4]` |

Given the structure of the calculations performed on the data, this layout is unlikely to be optimal to perform the evaluation of a fully connected network layer. Therefore, the data must be converted into a more optimal data layout configuration before use by the GPU-based decoders, both the HLSL Linear Algebra path, and the fallback path. To do this, you must use either the in-built DirectX(R)12 Linear Algebra functions, or in the case of the fallback path, the [`tsncNetworkLayerConvert`](./tsncNetworkLayerConvert.md) function.

The format of each quantity of weight data is determined by the value acquired via [`tsncTextureBundleGetNetworkFormat`](./tsncTextureBundleGetNetworkFormat.md). You can retreive the size (in bytes) of a single element of a [`TSNC_VALUE_FORMAT`](../enums/TsncValueFormat.md) via the helper function [`tsncGetValueSizeInBytes`](./tsncGetValueSizeInBytes.md).

## Syntax

```c
TSNC_INTERFACE tsncNetworkLayerGetWeights(const TsncNetworkLayer* networkLayer, void** outBuffer);
```

## Parameters

| Parameter | Direction | Description |
|---|---|---|
| `networkLayer` | in | A pointer to MLP network layer |
| `outBuffer` | out | A pointer to the buffer of weights |

## Return value

| Return code | Description |
|---|---|
| [`TSNC_OK`](../return-codes/TSNC_OK.md) | The operation completed successfully. |
| [`TSNC_ERROR_NULL_POINTER`](../return-codes/TSNC_ERROR_NULL_POINTER.md) | The operation failed due to a `NULL` pointer being passed in `networkLayer` or `outBuffer`. |

## Requirements

- Header: `host/tsnc_shared/tsnc_texture_bundle.h`

## See also

- [`tsncNetworkLayerGetWeightCount`](tsncNetworkLayerGetWeightCount.md)
- [`tsncNetworkLayerGetBiasCount`](tsncNetworkLayerGetBiasCount.md)
- [`TsncNetworkLayer`](../typedefs/TsncNetworkLayer.md)
- [`tsncTextureBundleGetNetworkLayerAtIndex`](tsncTextureBundleGetNetworkLayerAtIndex.md)
