[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Functions](index.md) &gt; tsncMipPyramidGenerator

# tsncMipPyramidGenerator

Calculate a specified number of mip-levels for image data contained within the
[`TsncMipPyramidGeneratorSource`](../structures/TsncMipPyramidGeneratorSource.md) structure.

This function writes data to a buffer in memory specified by the `outBuffer`
field of [`TsncMipPyramidGeneratorDestination`](../structures/TsncMipPyramidGeneratorDestination.md). It will begin writing data
at the beginning of the buffer, and will tightly pack data for each mip level
requested via `count`. Mip generation will begin at the level specified by
`startIndex`.

Typical use cases for [`tsncMipPyramidGenerator`](tsncMipPyramidGenerator.md) include generating a full
mip chain for a single high resolution input. This would be done by programming
the `source` to include the high resolution mip level data, and beginning
mip level generation by setting the `startIndex` parameter to 1. The count
would then be the required number of mip levels desired minus 1. The memory
buffer described by `destination` can be an offset into a larger contiguous
buffer where the input data specified by `source` occupies the starting
bytes, and `destination` contains an address which is offset from the
start of the buffer by the size of the highest resolution mip level. You can use
the [`tsncTextureGetMipDimension`](tsncTextureGetMipDimension.md) and `tsncGetPixelSize` helper functions
to compute the size of such an offset.

Another typical use case for the [`tsncMipPyramidGenerator`](tsncMipPyramidGenerator.md) function, is to
generate each mip level using a different filter, and place the results either
into a single contiguous buffer (computing destination addresses similar to
the description in the previous paragraph), or having a separate buffer of memory
for level of the generated mip chain.

## Syntax

```c
TSNC_INTERFACE tsncMipPyramidGenerator(const TsncMipPyramidGeneratorSource* source,
                                       TsncMipPyramidGeneratorDestination*  destination,
                                       TsncPrefilterType                    prefilterType,
                                       TsncMipGenerationMode                generationMode,
                                       uint32_t                             startIndex,
                                       uint32_t                             count,
                                       TsncMipPyramidDescription*           outDescriptions);
```

## Parameters

| Parameter | Direction | Description |
|---|---|---|
| `source` | in | A pointer to a [`TsncMipPyramidGeneratorSource`](../structures/TsncMipPyramidGeneratorSource.md) structure describing the input data to generate the mip level(s) from. |
| `destination` | out | A pointer to a [`TsncMipPyramidGeneratorDestination`](../structures/TsncMipPyramidGeneratorDestination.md) structure describing the output buffer to write. |
| `generationMode` | in | Determines which mip level data is considered to be the input to the filter for a mip level begin generated. |
| `startIndex` | in | The index of the mip level to begin generation at. This is typically 1. |
| `count` | in | The number of mip levels to generate. |
| `outDescriptions` | out | An optional pointer to a [`TsncMipPyramidDescription`](../structures/TsncMipPyramidDescription.md) structure to populate with descriptions of each generated mip level. |

## Return value

| Return code | Description |
|---|---|
| [`TSNC_OK`](../return-codes/TSNC_OK.md) | The operation completed successfully. |
| [`TSNC_ERROR_NULL_POINTER`](../return-codes/TSNC_ERROR_NULL_POINTER.md) | The parameter `source` or `destination` was programmed to NULL. |
| [`TSNC_ERROR_OUT_OF_BOUNDS`](../return-codes/TSNC_ERROR_OUT_OF_BOUNDS.md) | The `count` parameter exceeded the valid number of mip levels that could be generated for the size of the source. |
| [`TSNC_ERROR_OUT_OF_MEMORY`](../return-codes/TSNC_ERROR_OUT_OF_MEMORY.md) | The buffer described in `destination` was not large enough to contain the generated data. |
| [`TSNC_ERROR_INVALID_ARGUMENT`](../return-codes/TSNC_ERROR_INVALID_ARGUMENT.md) | The `count` parameter was not larger than 0. |

## Requirements

- Header: `host/tsnc_shared/tsnc_prefilter.h`

## See also

- [`TsncPrefilterType`](../enums/TsncPrefilterType.md)
- [`TsncMipGenerationMode`](../enums/TsncMipGenerationMode.md)
- [`TsncMipLevelDescription`](../structures/TsncMipLevelDescription.md)
- [`TsncMipPyramidGeneratorSource`](../structures/TsncMipPyramidGeneratorSource.md)
- [`TsncMipPyramidGeneratorDestination`](../structures/TsncMipPyramidGeneratorDestination.md)
- [`TsncMipPyramidDescription`](../structures/TsncMipPyramidDescription.md)
- [`tsncMipPyramidGeneratorWithProgress`](tsncMipPyramidGeneratorWithProgress.md)
