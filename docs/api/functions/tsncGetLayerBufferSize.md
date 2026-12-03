[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Functions](index.md) &gt; tsncGetLayerBufferSize

# tsncGetLayerBufferSize

A helper function to compute the buffer size given the number of items, and its format.

## Syntax

```c
inline uint32_t tsncGetLayerBufferSize(uint32_t itemCount, TsncValueFormat format)
```

## Parameters

| Parameter | Direction | Description |
|---|---|---|
| `itemCount` | in | The number of items in the buffer. |
| `format` | in | The format of a single element of the buffer. |

## Return value

| Return value | Description |
|---|---|
| Return value | The total size (in bytes) of the buffer for the specified configuration. 0 if the format is invalid. |

## Requirements

- Header: `host/tsnc_shared/tsnc_texture_bundle.h`

## See also

- [`tsncNetworkLayerGetWeightCount`](tsncNetworkLayerGetWeightCount.md)
- [`tsncNetworkLayerGetBiasCount`](tsncNetworkLayerGetBiasCount.md)
- [`TsncNetworkLayer`](../typedefs/TsncNetworkLayer.md)
