[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [HLSL constants](index.md) &gt; TSNC_MAX_LAYER_SIZE

# TSNC_MAX_LAYER_SIZE

A definition representing the maximum size of a layer.

## Syntax

```hlsl
#define TSNC_MAX_LAYER_SIZE ((TSNC_MODEL_LAYER0_OUT) > (TSNC_MODEL_LAYER1_OUT) ? (TSNC_MODEL_LAYER0_OUT) : (TSNC_MODEL_LAYER1_OUT))
```

## Requirements

- Header: `gpu/tsnc_inference.hlsl`

## See also

- [`TSNC_MODEL_LAYER0_IN`](TSNC_MODEL_LAYER0_IN.md)
- [`TSNC_MODEL_LAYER1_IN`](TSNC_MODEL_LAYER1_IN.md)
- [`TSNC_MODEL_LAYER2_IN`](TSNC_MODEL_LAYER2_IN.md)
- [`TSNC_MODEL_LAYER0_OUT`](TSNC_MODEL_LAYER0_OUT.md)
- [`TSNC_MODEL_LAYER1_OUT`](TSNC_MODEL_LAYER1_OUT.md)
- [`TSNC_MODEL_LAYER2_OUT`](TSNC_MODEL_LAYER2_OUT.md)
