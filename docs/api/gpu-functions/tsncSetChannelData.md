[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [HLSL functions](index.md) &gt; tsncSetChannelData

# tsncSetChannelData

Set channel data for a specific latent value channel in a [`TsncChannels`](../gpu-structures/TsncChannels.md) structure.

## Syntax

```hlsl
void tsncSetChannelData(TSNC_PARAMETER_INOUT TsncChannels channels, TSNC_PARAMETER_IN TsncUInt32 channel, TSNC_PARAMETER_IN TsncReal value);
```

## Parameters

| Parameter | Direction | Description |
|---|---|---|
| `channels` | inout | A [`TsncChannels`](../gpu-structures/TsncChannels.md) structure that contains . |
| `channel`  | in | The index of the channel data to set. |
| `value`    | in | The value of the channel data to set. |

## Requirements

- Header: `gpu/tsnc_inference.h`

## See also

- [`tsncDecode`](./tsncDecode.md)
- [`TsncChannels`](../gpu-structures/TsncChannels.md)
- [`TsncModel`](../gpu-structures/TsncModel.md)
- [`TsncModelLayer`](../gpu-structures/TsncModelLayer.md)
