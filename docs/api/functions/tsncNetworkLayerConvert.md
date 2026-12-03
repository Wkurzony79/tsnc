[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Functions](index.md) &gt; tsncNetworkLayerConvert

# tsncNetworkLayerConvert

Convert a network layer's weight data into an optimal layout for the FMA path in the HLSL `tsncDecode` function.

The size of `destinationBuffer` should be at least the size calculated by `tsncNetworkLayerGetConvertTargetSize`.

## Syntax

```c
TSNC_INTERFACE tsncNetworkLayerConvert(void* destinationBuffer, const TsncNetworkLayer* networkLayer);
```

## Parameters

| Parameter | Direction | Description |
|---|---|---|
| `destinationBuffer` | out | A pointer to a memory buffer to fill with optimally organised MLP layer weight data |
| `networkLayer` | in | A pointer to MLP network layer |

## Return value

| Return code | Description |
|---|---|
| [`TSNC_OK`](../return-codes/TSNC_OK.md) | The operation completed successfully. |
| [`TSNC_ERROR_NULL_POINTER`](../return-codes/TSNC_ERROR_NULL_POINTER.md) | The operation failed due to a `NULL` pointer being passed in `destinationBuffer` or `networkLayer`. |

## Requirements

- Header: `host/tsnc_shared/tsnc_texture_bundle.h`

## See also

- [`tsncNetworkLayerGetConvertTargetSize`](tsncNetworkLayerGetConvertTargetSize.md)
- [`tsncNetworkLayerConvert`](tsncNetworkLayerConvert.md)
- [`TsncNetworkLayer`](../typedefs/TsncNetworkLayer.md)
- [`tsncTextureBundleGetNetworkLayerAtIndex`](tsncTextureBundleGetNetworkLayerAtIndex.md)
