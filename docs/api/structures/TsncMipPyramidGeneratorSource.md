[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Structures](index.md) &gt; TsncMipPyramidGeneratorSource

# TsncMipPyramidGeneratorSource

A structure encapsulating the source data for generating one or more mip levels.

The structure can describe 1 or more mip-levels, which may begin at any point
in the mip map pyramid of an image.

Ggenerating a full mip chain from a single high resolution image, would involve
programming the `imageData` field to the start of the data for the highest
resolution mip level. This buffer could be large enough to contain packed mip
level data for all mip levels being generated, or the destination described by
[`TsncMipPyramidGeneratorDestination`](TsncMipPyramidGeneratorDestination.md) could point at a different location
entirely. Aliasing is permitted by design. The `mipLevel` field would
be programmed to 0, to indicate that description being provided by the fields of
[`TsncMipPyramidGeneratorSource`](TsncMipPyramidGeneratorSource.md) constitute the highest mip level in the
image. When using the [`tsncMipPyramidGenerator`](../functions/tsncMipPyramidGenerator.md) function, you would then
program `startIndex` to be 1 (i.e.: begin generating from the 2nd mip-level),
and `count` to be one less than the total number of mip levels (i.e.: because
you already have the mip level data for the highest resolution mip-level).

## Syntax

```c
typedef struct TsncMipPyramidGeneratorSource
{
    const void*     imageData;      //< A pointer to the image data which comprises the image.
    size_t          imageDataSize;  //< The size of the buffer pointed to by <c>imageData</c>.
    uint32_t        width;          //< The width of the mip-level which will provide the generator source.
    uint32_t        height;         //< The height of the mip-level which will provide the generator source.
    TsncPixelFormat pixelFormat;    //< The pixel for for the mip-level which will provide the generator source.
    uint32_t        mipLevel;       //< The index for the mip-level which will provide the generator source.
} TsncMipPyramidGeneratorSource;
```

## Members

| Member | Description |
|---|---|
| `imageData` | A pointer to the image data which comprises the image. |
| `imageDataSize` | The size of the buffer pointed to by `imageData`. |
| `width` | The width of the mip-level which will provide the generator source. |
| `height` | The height of the mip-level which will provide the generator source. |
| `pixelFormat` | The pixel for for the mip-level which will provide the generator source. |
| `mipLevel` | The index for the mip-level which will provide the generator source. |

## Requirements

- Header: `host/tsnc_shared/tsnc_prefilter.h`

## See also

- [`TsncPrefilterType`](../enums/TsncPrefilterType.md)
- [`TsncMipGenerationMode`](../enums/TsncMipGenerationMode.md)
- [`TsncMipLevelDescription`](TsncMipLevelDescription.md)
- [`TsncMipPyramidGeneratorDestination`](TsncMipPyramidGeneratorDestination.md)
- [`TsncMipPyramidDescription`](TsncMipPyramidDescription.md)
- [`tsncMipPyramidGenerator`](../functions/tsncMipPyramidGenerator.md)
