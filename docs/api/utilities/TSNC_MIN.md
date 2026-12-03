[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Utilities](index.md) &gt; TSNC_MIN

# TSNC_MIN

A macro to compute the min of two values.

## Syntax

```c
#define TSNC_MIN(X, Y) (((X) < (Y)) ? (X) : (Y))
```


## Requirements

- Header: `host/tsnc_shared/tsnc_util.h`

## See also

- [`TSNC_MAX`](TSNC_MAX.md)
- [`TSNC_CLAMP`](TSNC_CLAMP.md)
