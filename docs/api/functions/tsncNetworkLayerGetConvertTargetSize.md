[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Functions](index.md) &gt; tsncNetworkLayerGetConvertTargetSize

# tsncNetworkLayerGetConvertTargetSize

Compute the size of buffer required to optimally organise MLP network layer weights for fallback path decoding.

The size of `destinationBuffer` passed to `tsncNetworkLayerConvert` should be at least this size.

## Syntax

```c
TSNC_INTERFACE tsncNetworkLayerGetConvertTargetSize(const TsncNetworkLayer* networkLayer, uint32_t* outTargetSize);
```

## Parameters

| Parameter | Direction | Description |
|---|---|---|
| `networkLayer` | in | A pointer to MLP network layer |
| `outTargetSize` | out | A pointer to a `uint32_t` to write with the computed size |

## Return value

| Return code | Description |
|---|---|
| [`TSNC_OK`](../return-codes/TSNC_OK.md) | The operation completed successfully. |
| [`TSNC_ERROR_NULL_POINTER`](../return-codes/TSNC_ERROR_NULL_POINTER.md) | The operation failed due to a `NULL` pointer being passed in `outTargetSize` or `networkLayer`. |

## Requirements

- Header: `host/tsnc_shared/tsnc_texture_bundle.h`

## See also

- [`tsncNetworkLayerConvert`](tsncNetworkLayerConvert.md)
- [`TsncNetworkLayer`](../typedefs/TsncNetworkLayer.md)
- [`tsncTextureBundleGetNetworkLayerAtIndex`](tsncTextureBundleGetNetworkLayerAtIndex.md)
