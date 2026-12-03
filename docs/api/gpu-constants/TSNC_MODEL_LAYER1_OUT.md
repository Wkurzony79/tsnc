[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [HLSL constants](index.md) &gt; TSNC_MODEL_LAYER1_OUT

# TSNC_MODEL_LAYER1_OUT

A definition representing the number of output values from the second layer of the MLP.

This is always defined to be the same as the number of input values to the third layer (`TSNC_MODEL_LAYER2_IN`), and is included for code readability.

## Syntax

```hlsl
#define TSNC_MODEL_LAYER1_OUT (TSNC_MODEL_LAYER2_IN)
```

## Requirements

- Header: `gpu/tsnc_core.hlsl`

## See also

- [`tsncDecode`](../gpu-functions/tsncDecode.md)
- [`TsncChannels`](../gpu-structures/TsncChannels.md)
- [`TsncModel`](../gpu-structures/TsncModel.md)
- [`TsncRealBuffer`](../gpu-typedefs/TsncRealBuffer.md)
- [`TSNC_MODEL_LAYER0_IN`](TSNC_MODEL_LAYER0_IN.md)
- [`TSNC_MODEL_LAYER1_IN`](TSNC_MODEL_LAYER1_IN.md)
- [`TSNC_MODEL_LAYER2_IN`](TSNC_MODEL_LAYER2_IN.md)
- [`TSNC_MODEL_LAYER0_OUT`](TSNC_MODEL_LAYER0_OUT.md)
- [`TSNC_MODEL_LAYER2_OUT`](TSNC_MODEL_LAYER2_OUT.md)
