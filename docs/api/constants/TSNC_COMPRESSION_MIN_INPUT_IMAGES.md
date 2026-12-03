[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Constants](index.md) &gt; TSNC_COMPRESSION_MIN_INPUT_IMAGES

# TSNC_COMPRESSION_MIN_INPUT_IMAGES

A define indicating the minimum number of input images required for compression.

## Syntax

```c
#define TSNC_COMPRESSION_MIN_INPUT_IMAGES (2)
```

The aggregate channel count must also be at least
`TSNC_COMPRESSION_MIN_INPUT_CHANNELS`.

## Requirements

- Header: `host/tsnc_compress/tsnc_compress.h`

## See also

- [`TSNC_COMPRESSION_MAX_INPUT_IMAGES`](TSNC_COMPRESSION_MAX_INPUT_IMAGES.md)
- [`tsncCompress`](../functions/tsncCompress.md)
- [`tsncCompressAsync`](../functions/tsncCompressAsync.md)
- [`TsncCompressTextureCollection`](../structures/TsncCompressTextureCollection.md)
