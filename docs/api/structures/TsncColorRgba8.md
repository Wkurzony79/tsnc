[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Structures](index.md) &gt; TsncColorRgba8

# TsncColorRgba8

A structure encapsulating a single 32bit RGBA color.

## Syntax

```c
typedef TSNC_UNIFORM struct TsncColorRgba8
{
#ifdef __ISPC__
    uint8_t r;  ///< The red component of the color.
    uint8_t g;  ///< The green component of the color.
    uint8_t b;  ///< The blue component of the color.
    uint8_t a;  ///< The alpha component of the color.
#else
    union
    {
        struct
        {
            uint8_t r;  ///< The red component of the color.
            uint8_t g;  ///< The green component of the color.
            uint8_t b;  ///< The blue component of the color.
            uint8_t a;  ///< The alpha component of the color.
        };

        uint32_t value;
    };
#endif  // #ifdef __ISPC__
} TsncColorRgba8;
```

## Members

| Member | Description |
|---|---|
| `r` | The red component of the color. |
| `g` | The green component of the color. |
| `b` | The blue component of the color. |
| `a` | The alpha component of the color. |
| `r` | The red component of the color. |
| `g` | The green component of the color. |
| `b` | The blue component of the color. |
| `a` | The alpha component of the color. |
| `value` |  |

## Requirements

- Header: `host/tsnc_shared/tsnc_types.h`

