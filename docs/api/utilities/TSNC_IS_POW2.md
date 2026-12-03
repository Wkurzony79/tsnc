[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Utilities](index.md) &gt; TSNC_IS_POW2

# TSNC_IS_POW2

A macro to check if a value is a power of 2.

## Syntax

```c
#define TSNC_IS_POW2(value) ((value & ((value) - 1)) == 0)
```


## Requirements

- Header: `host/tsnc_shared/tsnc_util.h`

## See also

- [`TSNC_ALIGN_DOWN`](TSNC_ALIGN_DOWN.md)
- [`TSNC_ALIGN_UP`](TSNC_ALIGN_UP.md)
