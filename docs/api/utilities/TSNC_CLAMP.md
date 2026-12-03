[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Utilities](index.md) &gt;  TSNC_CLAMP

# TSNC_CLAMP

A macro to clamp a value between a lo and hi threshold.

## Syntax

```c
#define TSNC_CLAMP(v, lo, hi) (((v) < (lo)) ? (lo) : (((v) > (hi)) ? (hi) : (v)))
```


## Requirements

- Header: `host/tsnc_shared/tsnc_util.h`

## See also

- [`TSNC_MIN`](TSNC_MIN.md)
- [`TSNC_MAX`](TSNC_MAX.md)
