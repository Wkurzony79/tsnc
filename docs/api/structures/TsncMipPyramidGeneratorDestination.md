[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Structures](index.md) &gt; TsncMipPyramidGeneratorDestination

# TsncMipPyramidGeneratorDestination

A structure encapsulating the destination data for the generation of one or more
mip levels.

The structure describes a buffer which will contain tightly packed mip levels
generated for an input image. For a description of the offsets which were written
into this buffer during generation, you can optionally pass a pointer to a
[`TsncMipPyramidDescription`](TsncMipPyramidDescription.md) into the [`tsncMipPyramidGenerator`](../functions/tsncMipPyramidGenerator.md) function.

Please note the writes performed for the generation of mip levels via the
[`tsncMipPyramidGenerator`](../functions/tsncMipPyramidGenerator.md) function will always begin at the address programmed
to the `outBuffer` field of [`TsncMipPyramidGeneratorDestination`](TsncMipPyramidGeneratorDestination.md).

## Syntax

```c
typedef struct TsncMipPyramidGeneratorDestination
{
    void*  outBuffer;      //< A pointer to a buffer where image data will be written during mip level generation.
    size_t outBufferSize;  //< The size of the buffer pointed to by <c>outBuffer</c>.
} TsncMipPyramidGeneratorDestination;
```

## Members

| Member | Description |
|---|---|
| `outBuffer` | A pointer to a buffer where image data will be written during mip level generation. |
| `outBufferSize` | The size of the buffer pointed to by `outBuffer`. |

## Requirements

- Header: `host/tsnc_shared/tsnc_prefilter.h`

## See also

- [`TsncPrefilterType`](../enums/TsncPrefilterType.md)
- [`TsncMipGenerationMode`](../enums/TsncMipGenerationMode.md)
- [`TsncMipLevelDescription`](TsncMipLevelDescription.md)
- [`TsncMipPyramidGeneratorSource`](TsncMipPyramidGeneratorSource.md)
- [`TsncMipPyramidDescription`](TsncMipPyramidDescription.md)
- [`tsncMipPyramidGenerator`](../functions/tsncMipPyramidGenerator.md)
