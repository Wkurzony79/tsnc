[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [HLSL functions](index.md) &gt; tsncCompress

# tsncDecode

Perform the decompression process for a set of input latent channels using the
supplied [`TsncModel`](../gpu-structures/TsncModel.md).

## Syntax

```c
void tsncDecode(TSNC_PARAMETER_INOUT TsncChannels channels, TSNC_PARAMETER_IN TsncModel model);
```

## Parameters

| Parameter | Direction | Description |
|---|---|---|
| `channels` | inout | A [`TsncChannels`](../gpu-structures/TsncChannels.md) structure that contains . |
| `model`    | in    | A [`TsncModel`](../gpu-structures/TsncModel.md) structure that contains the data for the model. |

## Requirements

- Header: `gpu/tsnc_inference.h`

## See also

- [`TsncChannels`](../gpu-structures/TsncChannels.md)
- [`TsncModel`](../gpu-structures/TsncModel.md)
- [`TsncModelLayer`](../gpu-structures/TsncModelLayer.md)

