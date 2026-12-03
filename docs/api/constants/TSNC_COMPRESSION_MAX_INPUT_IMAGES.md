[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Constants](index.md) &gt; TSNC_COMPRESSION_MAX_INPUT_IMAGES

# TSNC_COMPRESSION_MAX_INPUT_IMAGES

A define indicating the maximum number of input images which can be compressed into a texture bundle.

## Syntax

```c
#define TSNC_COMPRESSION_MAX_INPUT_IMAGES (12)
```

The aggregate channel count across these images may not exceed
`TSNC_COMPRESSION_MAX_INPUT_CHANNELS`.


## Requirements

- Header: `host/tsnc_compress/tsnc_compress.h`

## See also

- [`tsncCompressContextCreate`](../functions/tsncCompressContextCreate.md)
- [`tsncCompress`](../functions/tsncCompress.md)
- [`tsncCompressAsync`](../functions/tsncCompressAsync.md)
- [`TsncCompressParameters`](../structures/TsncCompressParameters.md)
- [`TsncCompressTextureCollection`](../structures/TsncCompressTextureCollection.md)
