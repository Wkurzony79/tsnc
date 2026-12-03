[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Utilities](index.md) &gt;  TSNC_ALIGN_UP

# TSNC_ALIGN_UP

A macro to align up to a specified value to power of 2 boundary.

## Syntax

```c
#define TSNC_ALIGN_UP(value, align) ((value) + ((align) - 1) & ~((align) - 1))
```


## Requirements

- Header: `host/tsnc_shared/tsnc_util.h`

## See also

- [`TSNC_ALIGN_DOWN`](TSNC_ALIGN_DOWN.md)
- [`TSNC_IS_POW2`](TSNC_IS_POW2.md)
