[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Structures](index.md) &gt; TsncMipLevelDescription

# TsncMipLevelDescription

A structure encapsulating a description of a single mip level within
a buffer of texture data.

## Syntax

```c
typedef struct TsncMipLevelDescription
{
    uint32_t width;   //< The width of a mip level (in pixels).
    uint32_t height;  //< The height of a mip level (in pixels).
    uint64_t offset;  //< The offset to the data for this mip level.
    uint64_t size;    //< The size (in bytes) for the data of this mip level.
} TsncMipLevelDescription;
```

## Members

| Member | Description |
|---|---|
| `width` | The width of a mip level (in pixels). |
| `height` | The height of a mip level (in pixels). |
| `offset` | The offset to the data for this mip level. |
| `size` | The size (in bytes) for the data of this mip level. |

## Requirements

- Header: `host/tsnc_shared/tsnc_prefilter.h`

## See also

- [`TsncPrefilterType`](../enums/TsncPrefilterType.md)
- [`TsncMipGenerationMode`](../enums/TsncMipGenerationMode.md)
- [`TsncMipPyramidGeneratorSource`](TsncMipPyramidGeneratorSource.md)
- [`TsncMipPyramidGeneratorDestination`](TsncMipPyramidGeneratorDestination.md)
- [`TsncMipPyramidDescription`](TsncMipPyramidDescription.md)
- [`tsncMipPyramidGenerator`](../functions/tsncMipPyramidGenerator.md)
