[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Functions](index.md) &gt; tsncNetworkLayerGetWeightCount

# tsncNetworkLayerGetWeightCount

Gets the count of weights for the specified MLP network layer

## Syntax

```c
TSNC_INTERFACE tsncNetworkLayerGetWeightCount(const TsncNetworkLayer* networkLayer, uint32_t* outWeightCount);
```

## Parameters

| Parameter | Direction | Description |
|---|---|---|
| `networkLayer` | in | A pointer to MLP network layer |
| `outWeightCount` | out | The count of weights for the MLP network layer |

## Return value

| Return code | Description |
|---|---|
| [`TSNC_OK`](../return-codes/TSNC_OK.md) | The operation completed successfully. |
| [`TSNC_ERROR_NULL_POINTER`](../return-codes/TSNC_ERROR_NULL_POINTER.md) | The operation failed due to a `NULL` pointer being passed in `networkLayer` or `outWeightCount`. |

## Requirements

- Header: `host/tsnc_shared/tsnc_texture_bundle.h`

## See also

- [`tsncNetworkLayerGetWeights`](tsncNetworkLayerGetWeights.md)
- [`tsncNetworkLayerGetBiasCount`](tsncNetworkLayerGetBiasCount.md)
- [`TsncNetworkLayer`](../typedefs/TsncNetworkLayer.md)
- [`tsncTextureBundleGetNetworkLayerAtIndex`](tsncTextureBundleGetNetworkLayerAtIndex.md)
