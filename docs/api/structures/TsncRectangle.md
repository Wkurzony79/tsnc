[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Structures](index.md) &gt; TsncRectangle

# TsncRectangle

A structure encapsulating a rectangle

## Syntax

```c
typedef TSNC_UNIFORM struct TsncRectangle
{
#ifdef __ISPC__
    uint32 x;  //< The x coordinate of the rectangle.
    uint32 y;  //< The y coordinate of the rectangle.
    uint32 w;  //< The width of the rectangle.
    uint32 h;  //< The height of the rectangle.
#else
    union
    {
        struct
        {
            uint32_t x;  //< The x coordinate of the rectangle.
            uint32_t y;  //< The y coordinate of the rectangle.
            uint32_t w;  //< The width of the rectangle.
            uint32_t h;  //< The height of the rectangle.
        };

        uint32_t coords[4];  //< An array of coordinate values comprising the rectangle.
    };
#endif  // #ifdef __ISPC__
} TsncRectangle;
```

## Members

| Member | Description |
|---|---|
| `x` | The x coordinate of the rectangle. |
| `y` | The y coordinate of the rectangle. |
| `w` | The width of the rectangle. |
| `h` | The height of the rectangle. |
| `x` | The x coordinate of the rectangle. |
| `y` | The y coordinate of the rectangle. |
| `w` | The width of the rectangle. |
| `h` | The height of the rectangle. |
| `coords` | An array of coordinate values comprising the rectangle. |

## Requirements

- Header: `host/tsnc_shared/tsnc_types.h`

