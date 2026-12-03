[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Utilities](index.md) &gt; TSNC_MAX

# TSNC_MAX

A macro to compute the max of two values.

## Syntax

```c
#define TSNC_MAX(X, Y) (((X) > (Y)) ? (X) : (Y))
```


## Requirements

- Header: `host/tsnc_shared/tsnc_util.h`

## See also

- [`TSNC_MIN`](TSNC_MIN.md)
- [`TSNC_CLAMP`](TSNC_CLAMP.md)
