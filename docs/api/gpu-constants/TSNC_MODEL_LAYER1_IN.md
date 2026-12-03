[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [HLSL constants](index.md) &gt; TSNC_MODEL_LAYER1_IN

# TSNC_MODEL_LAYER1_IN

A definition representing the number of input values to the second layer of the MLP.

This value should be overriden to match your configuration as you integrate the HLSL. The default is `32`.

## Syntax

```hlsl
#define TSNC_MODEL_LAYER1_IN (32)
```


## Requirements

- Header: `gpu/tsnc_core.hlsl`

## See also

- [`tsncDecode`](../gpu-functions/tsncDecode.md)
- [`TsncChannels`](../gpu-structures/TsncChannels.md)
- [`TsncModel`](../gpu-structures/TsncModel.md)
- [`TsncRealBuffer`](../gpu-typedefs/TsncRealBuffer.md)
- [`TSNC_MODEL_LAYER0_IN`](TSNC_MODEL_LAYER0_IN.md)
- [`TSNC_MODEL_LAYER2_IN`](TSNC_MODEL_LAYER2_IN.md)
- [`TSNC_MODEL_LAYER0_OUT`](TSNC_MODEL_LAYER0_OUT.md)
- [`TSNC_MODEL_LAYER1_OUT`](TSNC_MODEL_LAYER1_OUT.md)
- [`TSNC_MODEL_LAYER2_OUT`](TSNC_MODEL_LAYER2_OUT.md)
