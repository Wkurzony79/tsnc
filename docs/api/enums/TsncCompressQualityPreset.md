[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Enumerations](index.md) &gt; TsncCompressQualityPreset

# TsncCompressQualityPreset

An enumeration of suggested quality presets to use for TSNC compression.

## Syntax

```c
typedef enum TsncCompressQualityPreset
{
    TSNC_COMPRESS_QUALITY_PRESET_PREVIEW = 0,  //< Use a preview quality preset.
    TSNC_COMPRESS_QUALITY_PRESET_LOW     = 1,  //< Use a low quality preset.
    TSNC_COMPRESS_QUALITY_PRESET_MEDIUM  = 2,  //< Use a medium quality preset.
    TSNC_COMPRESS_QUALITY_PRESET_HIGH    = 3   //< Use a high quality preset.
} TsncCompressQualityPreset;
```


## Constants

| Constant | Description |
|---|---|
| `TSNC_COMPRESS_QUALITY_PRESET_PREVIEW` | Use a preview quality preset. |
| `TSNC_COMPRESS_QUALITY_PRESET_LOW` | Use a low quality preset. |
| `TSNC_COMPRESS_QUALITY_PRESET_MEDIUM` | Use a medium quality preset. |
| `TSNC_COMPRESS_QUALITY_PRESET_HIGH` | Use a high quality preset. |

## Requirements

- Header: `host/tsnc_compress/tsnc_compress.h`

## See also

- [`tsncCompressContextCreate`](../functions/tsncCompressContextCreate.md)
- [`tsncCompress`](../functions/tsncCompress.md)
- [`tsncCompressAsync`](../functions/tsncCompressAsync.md)
- [`TsncCompressParameters`](../structures/TsncCompressParameters.md)
- [`TsncCompressTextureCollection`](../structures/TsncCompressTextureCollection.md)
