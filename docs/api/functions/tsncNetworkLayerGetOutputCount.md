[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Functions](index.md) &gt; tsncNetworkLayerGetOutputCount

# tsncNetworkLayerGetOutputCount

Gets the output count of a specific MLP network layer.

## Syntax

```c
TSNC_INTERFACE tsncNetworkLayerGetOutputCount(const TsncNetworkLayer* networkLayer, uint32_t* outCount);
```

## Parameters

| Parameter | Direction | Description |
|---|---|---|
| `networkLayer` | in | A pointer to MLP network layer |
| `outCount` | out | The output count of the layer |

## Return value

| Return code | Description |
|---|---|
| [`TSNC_OK`](../return-codes/TSNC_OK.md) | The operation completed successfully. |
| [`TSNC_ERROR_NULL_POINTER`](../return-codes/TSNC_ERROR_NULL_POINTER.md) | The operation failed due to a `NULL` pointer being passed in `networkLayer` or `outCount`. |

## Requirements

- Header: `host/tsnc_shared/tsnc_texture_bundle.h`

## See also

- [`tsncNetworkLayerGetInputCount`](tsncNetworkLayerGetInputCount.md)
- [`tsncNetworkLayerSetOutputCount`](tsncNetworkLayerSetOutputCount.md)
- [`TsncNetworkLayer`](../typedefs/TsncNetworkLayer.md)
- [`tsncTextureBundleGetNetworkLayerAtIndex`](tsncTextureBundleGetNetworkLayerAtIndex.md)
