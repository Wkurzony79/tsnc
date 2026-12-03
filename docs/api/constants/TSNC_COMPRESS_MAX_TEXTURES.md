[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Constants](index.md) &gt; TSNC_COMPRESS_MAX_TEXTURES

# TSNC_COMPRESS_MAX_TEXTURES

A define indicating the maximum number images which can be either the input or output to the compression process.

## Syntax

```c
#define TSNC_COMPRESS_MAX_TEXTURES (TSNC_MAX(TSNC_COMPRESSION_MAX_INPUT_IMAGES, TSNC_COMPRESSION_MAX_OUTPUT_IMAGES))
```


## Requirements

- Header: `host/tsnc_compress/tsnc_compress.h`

## See also

- [`tsncCompressContextCreate`](../functions/tsncCompressContextCreate.md)
- [`tsncCompress`](../functions/tsncCompress.md)
- [`tsncCompressAsync`](../functions/tsncCompressAsync.md)
- [`TsncCompressParameters`](../structures/TsncCompressParameters.md)
- [`TsncCompressTextureCollection`](../structures/TsncCompressTextureCollection.md)
