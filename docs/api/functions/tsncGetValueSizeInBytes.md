[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Functions](index.md) &gt; tsncGetValueSizeInBytes

# tsncGetValueSizeInBytes

A helper function to get the size (in bytes) of a specific value format.

## Syntax

```c
inline uint32_t tsncGetValueSizeInBytes(TsncValueFormat format)
```

## Parameters

| Parameter | Direction | Description |
|---|---|---|
| `format` | in |  |

## Return value

| Return value | Description |
|---|---|
| Return value | The size (in bytes) of the supplied value type. |

## Requirements

- Header: `host/tsnc_shared/tsnc_texture_bundle.h`

## See also

- [`TsncValueFormat`](../enums/TsncValueFormat.md)
- [`tsncNetworkLayerGetFormat`](tsncNetworkLayerGetFormat.md)
- [`tsncLatentSurfaceGetFormat`](tsncLatentSurfaceGetFormat.md)
