[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Utilities](index.md) &gt; TSNC_ALIGN_DOWN

# TSNC_ALIGN_DOWN

A macro to align down to a specified value to power of 2 boundary.

## Syntax

```c
#define TSNC_ALIGN_DOWN(value, align) ((value) & ~((align) - 1))
```


## Requirements

- Header: `host/tsnc_shared/tsnc_util.h`

## See also

- [`TSNC_ALIGN_UP`](TSNC_ALIGN_UP.md)
- [`TSNC_IS_POW2`](TSNC_IS_POW2.md)
