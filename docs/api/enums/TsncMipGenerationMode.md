[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Enumerations](index.md) &gt; TsncMipGenerationMode

# TsncMipGenerationMode

An enumeration of the supported mip level generation modes.

## Syntax

```c
typedef enum TsncMipGenerationMode
{
    TSNC_MIP_GENERATION_RECURSIVE,        //< Use recursive mip generation (i.e.: mip n samples mip n-1).
    TSNC_MIP_GENERATION_DIRECT_FROM_BASE  //< Always sample from the base mip.
} TsncMipGenerationMode;
```


## Constants

| Constant | Description |
|---|---|
| `TSNC_MIP_GENERATION_RECURSIVE` | Use recursive mip generation (i.e.: mip n samples mip n-1). |
| `TSNC_MIP_GENERATION_DIRECT_FROM_BASE` | Always sample from the base mip. |

## Requirements

- Header: `host/tsnc_shared/tsnc_prefilter.h`

## See also

- [`TsncPrefilterType`](TsncPrefilterType.md)
- [`TsncMipLevelDescription`](../structures/TsncMipLevelDescription.md)
- [`TsncMipPyramidGeneratorSource`](../structures/TsncMipPyramidGeneratorSource.md)
- [`TsncMipPyramidGeneratorDestination`](../structures/TsncMipPyramidGeneratorDestination.md)
- [`TsncMipPyramidDescription`](../structures/TsncMipPyramidDescription.md)
- [`tsncMipPyramidGenerator`](../functions/tsncMipPyramidGenerator.md)
