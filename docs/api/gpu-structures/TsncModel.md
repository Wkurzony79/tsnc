[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [HLSL structures](index.md) &gt; TsncModel

# TsncModel

A structure encapsulating a multi-layer perceptron (MLP) model to decode the latent space values stored in a [`TsncChannels`](../gpu-structures/TsncChannels.md) structure.

## Syntax

```c
typedef struct TsncModel
{
    TsncModelLayer                  layer0;
    TsncModelLayer                  layer1;
    TsncModelLayer                  layer2;
} TsncModel;
```

## Members

| Member | Description |
|---|---|
| `layer0`     | The data for the first layer of the multi-layer perceptron (MLP). |
| `layer1`     | The data for the second layer of the multi-layer perceptron (MLP). |
| `layer2`     | The data for the third layer of the multi-layer perceptron (MLP). |

## Requirements

- Header: `gpu/tsnc_core.hlsl`

## See also


- [`tsncDecode`](../gpu-functions/tsncDecode.md)
- [`TsncChannels`](../gpu-structures/TsncChannels.md)
- [`TsncModelLayer`](../gpu-structures/TsncModelLayer.md)