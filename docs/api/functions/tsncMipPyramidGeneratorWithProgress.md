[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Functions](index.md) &gt; tsncMipPyramidGeneratorWithProgress

# tsncMipPyramidGeneratorWithProgress

Generate mip levels and invoke a callback after each requested level has been written. Generation, packing, and description semantics are identical to [`tsncMipPyramidGenerator`](tsncMipPyramidGenerator.md).

## Syntax

```c
TSNC_INTERFACE tsncMipPyramidGeneratorWithProgress(const TsncMipPyramidGeneratorSource* source,
                                                   TsncMipPyramidGeneratorDestination*  destination,
                                                   TsncPrefilterType                    prefilterType,
                                                   TsncMipGenerationMode                generationMode,
                                                   uint32_t                             startIndex,
                                                   uint32_t                             count,
                                                   TsncMipPyramidDescription*           outDescriptions,
                                                   TsncMipPyramidProgressCallback       progressCallback,
                                                   void*                                userContext);
```

## Parameters

| Parameter | Direction | Description |
|---|---|---|
| `source` | in | Source image data and dimensions. |
| `destination` | out | Destination buffer for generated mip levels. |
| `prefilterType` | in | Prefilter applied during generation. |
| `generationMode` | in | Selects recursive or direct-from-base generation. |
| `startIndex` | in | First mip level to generate. |
| `count` | in | Number of mip levels to generate. |
| `outDescriptions` | out | Optional generated mip layout. |
| `progressCallback` | in | Callback invoked synchronously after each level is written. |
| `userContext` | in | Caller-provided value passed to `progressCallback`. |

The callback receives `completedMipLevelCount` in the range 1 through `totalMipLevelCount`. It is not invoked for a level that fails to generate.

## Return value

The function returns the same generation errors as [`tsncMipPyramidGenerator`](tsncMipPyramidGenerator.md), and returns [`TSNC_ERROR_NULL_POINTER`](../return-codes/TSNC_ERROR_NULL_POINTER.md) when `progressCallback` is `NULL`.

## Requirements

- Header: `host/tsnc_shared/tsnc_prefilter.h`

## See also

- [`tsncMipPyramidGenerator`](tsncMipPyramidGenerator.md)
- [`tsncMipPyramidGetTotalSize`](tsncMipPyramidGetTotalSize.md)
