[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [HLSL constants](index.md) &gt; TSNC_ACTIVATION_GELU

# TSNC_ACTIVATION_GELU

A definition which should be set to use the Gaussian error linear unit (GeLU) activation function. It should match the activation function used during your texture set compression.

This define works on both `TSNC_FMA_IMPLEMENTATION` and `TSNC_LINALG_IMPLEMENTATION` paths.

This is not defined by default.

## Requirements

- Header: `gpu/tsnc_core.hlsl`

## See also

- [`TSNC_ACTIVATION_RELU`](./TSNC_ACTIVATION_RELU.md)
- [`TSNC_ACTIVATION_SILU`](./TSNC_ACTIVATION_SILU.md)
