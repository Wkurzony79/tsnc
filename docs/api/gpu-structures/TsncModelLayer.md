[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [HLSL structures](index.md) &gt; TsncModel

# TsncModel

A structure encapsulating a single layer of multi-layer perceptron (MLP) model to decode the latent space values stored in a [`TsncChannels`](../gpu-structures/TsncChannels.md) structure.

## Syntax

```c
typedef struct TsncModelLayer
{
    TsncBufferReal                  weightBuffer;
    TsncBufferReal                  biasesBuffer;
} TsncModelLayer;
```

## Members

| Member | Description |
|---|---|
| `weightBuffer` | A buffer of weights (MLP). |
| `biasesBuffer` | A buffer of biases (MLP). |

## Requirements

- Header: `gpu/tsnc_core.hlsl`

## See also


- [`tsncDecode`](../gpu-functions/tsncDecode.md)
- [`TsncChannels`](../gpu-structures/TsncChannels.md)
- [`TsncModel`](../gpu-structures/TsncModel.md)
- [`TsncRealBuffer`](../gpu-typedefs/TsncRealBuffer.md)