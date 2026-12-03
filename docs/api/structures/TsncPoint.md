[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Structures](index.md) &gt; TsncPoint

# TsncPoint

A structure encapsulating a point

## Syntax

```c
typedef TSNC_UNIFORM struct TsncPoint
{
#ifdef __ISPC__
    uint32 x;  //< The x coordinate of the point.
    uint32 y;  //< The y coordinate of the point.
#else
    union
    {
        struct
        {
            uint32_t x;  //< The x coordinate of the point.
            uint32_t y;  //< The y coordinate of the point.
        };

        uint32_t coords[2];  //< An array of coordinate values comprising the point.
    };
#endif  // #ifdef __ISPC__
} TsncPoint;
```

## Members

| Member | Description |
|---|---|
| `x` | The x coordinate of the point. |
| `y` | The y coordinate of the point. |
| `x` | The x coordinate of the point. |
| `y` | The y coordinate of the point. |
| `coords` | An array of coordinate values comprising the point. |

## Requirements

- Header: `host/tsnc_shared/tsnc_types.h`

