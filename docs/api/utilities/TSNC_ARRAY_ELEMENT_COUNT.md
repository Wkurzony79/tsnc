[Intel(R) TSNC SDK Documentation](../../../index.md) &gt; [Intel(R) TSNC SDK API reference](../../index.md) &gt; [Utilities](index.md) &gt; TSNC_ARRAY_ELEMENT_COUNT

# TSNC_ARRAY_ELEMENT_COUNT

A macro to count the number of elements in an array.

## Syntax

```c
#define TSNC_ARRAY_ELEMENT_COUNT(a) ((sizeof(a) / sizeof(a[0])))
```


## Requirements

- Header: `host/tsnc_shared/tsnc_util.h`

## See also

- [`TSNC_ALIGN_DOWN`](TSNC_ALIGN_DOWN.md)
- [`TSNC_ALIGN_UP`](TSNC_ALIGN_UP.md)
