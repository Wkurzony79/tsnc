[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Structures](index.md) &gt; TsncCompressParameters

# TsncCompressParameters

A structure encapsulating options to apply to the TSNC compression process.

The options contained in here control how encoding is computed, as well as
the results that encoding will acheive. All settings can be adjusted
independently, but to allow for a simpler integration experience you can also
use the `tsncCompressGetOptionsForPreset` function to get a recommended
set of options when targeting a specific quality level.

Key fields in the structure that influence quality of the compression
achieved are `depth` and the `downscaleFactors`. The `depth`
field controls the size of the multi-layer perceptron that is trained as part
of the encoding (and used during inference to decode). The larger the
`depth` field, the larger the size of the perceptron. This means that
evaluations of it will require more data (weight & bias quantities) as well
as more computation. However, it does mean the network will be able to
represent details in the texture bundle with higher fidelity to the original.
The `downscaleFactors` field controls the amount of scaling that is
applied to each of the latent space textures that the compressor produces.
This again has a large impact on the quality that is achieved by the
compressor. For higher quality, it is recommended to program
`downscaleFactor` such that the first 2 latent space textures are not
downscaled, but the latter 2 are downscaled by 50% in each dimension, i.e:
programming the field to [1, 1, 2, 2]. Conversely, for much higher compression
ratios, you can program the downscale curve more aggressively. For example,
the `TSNC_COMPRESS_QUALITY_PRESET_LOW` preset sets the values to
[1, 2, 4, 8] meaning that it produces a pyramid of resolutions for the latent
space textures. Please note: the `downscaleFactors` field should not be
confused with the generation of a mipmap pyramid for the latent space textures.
Which can be controlled by providing mip-maps to the input images, or not.

## Syntax

```c
typedef struct TsncCompressParameters
{
    uint32_t                 depth;                                                 //< The quality of the compression. Trades off size and compute.
    uint32_t                 window;                                                //< The size of the window to consider during compression.
    uint32_t                 iterationCount;                                        //< The number of iterations of the trianing step to perform.
    TsncActiviationFunction  activationFunction;                                    //< The activation function to use.
    float                    learningRateForLatent;                                 //< The learning rate for latent surfaces.
    float                    learningRateForMlp;                                    //< The learning rate for multi-layer perceptron.
    uint32_t                 downscaleFactors[TSNC_COMPRESSION_MAX_OUTPUT_IMAGES];  //< The downscale factors to apply to the latent surfaces.
} TsncCompressParameters;
```

## Members

| Member | Description |
|---|---|
| `depth` | The quality of the compression. Trades off size and compute. |
| `window` | The size of the window to consider during compression. |
| `iterationCount` | The number of iterations of the training step to perform. |
| `activationFunction` | The activation function to use. |
| `learningRateForLatent` | The learning rate for latent surfaces. |
| `learningRateForMlp` | The learning rate for multi-layer perceptron. |
| `TSNC_COMPRESSION_MAX_OUTPUT_IMAGES` | The downscale factors to apply to the latent surfaces. |

## Requirements

- Header: `host/tsnc_compress/tsnc_compress.h`

## See also

- [`tsncCompressContextCreate`](../functions/tsncCompressContextCreate.md)
- [`tsncCompress`](../functions/tsncCompress.md)
- [`tsncCompressAsync`](../functions/tsncCompressAsync.md)
- [`TsncCompressParameters`](../structures/TsncCompressParameters.md)
- [`TsncCompressTextureCollection`](../structures/TsncCompressTextureCollection.md)
