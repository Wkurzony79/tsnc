[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Enumerations](index.md) &gt; TsncPixelFormat

# TsncPixelFormat

An enumeration of all pixel formats.

## Syntax

```c
typedef enum TsncPixelFormat
{
    TSNC_PIXEL_FORMAT_UNKNOWN = -1,     //< Unknown pixel format.
    TSNC_PIXEL_FORMAT_R8_UNORM = 0,     //< 8bit per element, R channel
    TSNC_PIXEL_FORMAT_R32_FLOAT = 1,    //< 32bit per pixel element, R channel
    TSNC_PIXEL_FORMAT_RG8_UNORM = 2,    //< 8bit per element, RG channels
    TSNC_PIXEL_FORMAT_RG32_FLOAT = 3,   //< 32bit per pixel element, RG channels
    TSNC_PIXEL_FORMAT_RGB8_UNORM = 4,   //< 8bit per element, RGB channels
    TSNC_PIXEL_FORMAT_RGB32_FLOAT = 5,  //< 32bit per pixel element, RGB channels
    TSNC_PIXEL_FORMAT_RGBA8_UNORM = 6,  //< 8bit per element, RGBA channels
    TSNC_PIXEL_FORMAT_RGBA32_FLOAT = 7, //< 32bit per pixel element, RGBA channels

    TSNC_PIXEL_FORMAT_COUNT
} TsncPixelFormat;
```


## Constants

| Constant | Description |
|---|---|
| `TSNC_PIXEL_FORMAT_UNKNOWN` | An unknown pixel format |
| `TSNC_PIXEL_FORMAT_R8_UNORM` | 8bit per element, R channel |
| `TSNC_PIXEL_FORMAT_R32_FLOAT` | 32bit per pixel element, R channel |
| `TSNC_PIXEL_FORMAT_RG8_UNORM` | 8bit per element, RG channels |
| `TSNC_PIXEL_FORMAT_RG32_FLOAT` | 32bit per pixel element, RG channels |
| `TSNC_PIXEL_FORMAT_RGB8_UNORM` | 8bit per element, RGB channels |
| `TSNC_PIXEL_FORMAT_RGB32_FLOAT` | 32bit per pixel element, RGB channels |
| `TSNC_PIXEL_FORMAT_RGBA8_UNORM` | 8bit per element, RGBA channels |
| `TSNC_PIXEL_FORMAT_RGBA32_FLOAT` | 32bit per pixel element, RGBA channels |
| `TSNC_PIXEL_FORMAT_COUNT` | The number of valid pixel formats |

## Requirements

- Header: `host/tsnc_shared/tsnc_format.h`

All formats are supported by mip generation except that the Toksvig filter
requires an RGB format.
