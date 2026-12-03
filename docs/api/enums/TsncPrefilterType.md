[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Enumerations](index.md) &gt; TsncPrefilterType

# TsncPrefilterType

An enumeration of supported prefiltering methods.

## Syntax

```c
typedef enum TsncPrefilterType
{
    TSNC_PREFILTER_POINT    = 0,  //< Point filter. E.g.: no filtering, applies nearest neighbour sampling.
    TSNC_PREFILTER_BILINEAR = 1,  //< Bilinear filter.
    TSNC_PREFILTER_TRIANGLE = 2,  //< Triangle filter.
    TSNC_PREFILTER_GAUSSIAN = 3,  //< Gaussian filter.
    TSNC_PREFILTER_LANCZOS2 = 4,  //< Lanczos filter.
    TSNC_PREFILTER_LANCZOS3 = 5,  //< Lanczos filter.
    TSNC_PREFILTER_KAISER   = 6,  //< Kaiser filter.
    TSNC_PREFILTER_TOKSVIG  = 7,  //< Toksvig filter.
    TSNC_PREFILTER_BICUBIC  = 8,  //< Bicubic filter.
    TSNC_PREFILTER_SHARPEN  = 9,  // Sharpening filter.

    TSNC_PREFILTER_COUNT  //< The number of distinct filter types.
} TsncPrefilterType;
```


## Constants

| Constant | Description |
|---|---|
| `TSNC_PREFILTER_POINT` | Point filter. E.g.: no filtering, applies nearest neighbour sampling. |
| `TSNC_PREFILTER_BILINEAR` | Bilinear filter. |
| `TSNC_PREFILTER_TRIANGLE` | Triangle filter. |
| `TSNC_PREFILTER_GAUSSIAN` | Gaussian filter. |
| `TSNC_PREFILTER_LANCZOS2` | Lanczos filter. |
| `TSNC_PREFILTER_LANCZOS3` | Lanczos filter. |
| `TSNC_PREFILTER_KAISER` | Kaiser filter. |
| `TSNC_PREFILTER_TOKSVIG` | Toksvig filter. |
| `TSNC_PREFILTER_BICUBIC` | Bicubic filter. |
| `TSNC_PREFILTER_SHARPEN` |  |
| `TSNC_PREFILTER_COUNT` | The number of distinct filter types. |

## Requirements

- Header: `host/tsnc_shared/tsnc_prefilter.h`

## See also

- [`TsncMipGenerationMode`](TsncMipGenerationMode.md)
- [`TsncMipLevelDescription`](../structures/TsncMipLevelDescription.md)
- [`TsncMipPyramidGeneratorSource`](../structures/TsncMipPyramidGeneratorSource.md)
- [`TsncMipPyramidGeneratorDestination`](../structures/TsncMipPyramidGeneratorDestination.md)
- [`TsncMipPyramidDescription`](../structures/TsncMipPyramidDescription.md)
- [`tsncMipPyramidGenerator`](../functions/tsncMipPyramidGenerator.md)
