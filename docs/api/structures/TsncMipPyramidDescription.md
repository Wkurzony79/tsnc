[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Structures](index.md) &gt; TsncMipPyramidDescription

# TsncMipPyramidDescription

A structure describing the layout of data contained within the buffer written as
part of [`tsncMipPyramidGenerator`](../functions/tsncMipPyramidGenerator.md). This buffer is passed to the
[`tsncMipPyramidGenerator`](../functions/tsncMipPyramidGenerator.md) function via the `outBuffer` field of the
[`TsncMipPyramidGeneratorDestination`](TsncMipPyramidGeneratorDestination.md) structure.

## Syntax

```c
typedef struct TsncMipPyramidDescription
{
    TsncMipLevelDescription descriptions[TSNC_TEXTURE_MAX_MIP_LEVELS];  //< A description of each generated mip level.
    uint32_t                descriptionCount;                           //< The number of elements written into <c>descriptions</c>.
} TsncMipPyramidDescription;
```

## Members

| Member | Description |
|---|---|
| `TSNC_TEXTURE_MAX_MIP_LEVELS` | A description of each generated mip level. |
| `descriptionCount` | The number of elements written into `descriptions`. |

## Requirements

- Header: `host/tsnc_shared/tsnc_prefilter.h`

## See also

- [`TsncPrefilterType`](../enums/TsncPrefilterType.md)
- [`TsncMipGenerationMode`](../enums/TsncMipGenerationMode.md)
- [`TsncMipLevelDescription`](TsncMipLevelDescription.md)
- [`TsncMipPyramidGeneratorSource`](TsncMipPyramidGeneratorSource.md)
- [`TsncMipPyramidGeneratorDestination`](TsncMipPyramidGeneratorDestination.md)
- [`tsncMipPyramidGenerator`](../functions/tsncMipPyramidGenerator.md)
