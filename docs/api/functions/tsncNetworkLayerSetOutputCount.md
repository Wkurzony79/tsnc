[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Functions](index.md) &gt; tsncNetworkLayerSetOutputCount

# tsncNetworkLayerSetOutputCount

Sets the output count of a specific MLP network layer.

## Syntax

```c
TSNC_INTERFACE tsncNetworkLayerSetOutputCount(TsncNetworkLayer* networkLayer, uint32_t width);
```

## Parameters

| Parameter | Direction | Description |
|---|---|---|
| `networkLayer` | in | A pointer to MLP network layer |
| `width` | in | The output count of the layer |

## Return value

| Return code | Description |
|---|---|
| [`TSNC_OK`](../return-codes/TSNC_OK.md) | The operation completed successfully. |
| [`TSNC_ERROR_NULL_POINTER`](../return-codes/TSNC_ERROR_NULL_POINTER.md) | The operation failed due to a `NULL` pointer being passed in `networkLayer`. |

## Requirements

- Header: `host/tsnc_shared/tsnc_texture_bundle.h`

## See also

- [`tsncNetworkLayerGetInputCount`](tsncNetworkLayerGetInputCount.md)
- [`tsncNetworkLayerGetOutputCount`](tsncNetworkLayerGetOutputCount.md)
- [`TsncNetworkLayer`](../typedefs/TsncNetworkLayer.md)
- [`tsncTextureBundleGetNetworkLayerAtIndex`](tsncTextureBundleGetNetworkLayerAtIndex.md)
