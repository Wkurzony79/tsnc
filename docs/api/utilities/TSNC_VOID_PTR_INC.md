[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Utilities](index.md) &gt; TSNC_VOID_PTR_INC

# TSNC_VOID_PTR_INC

A macro to increment a pointer.

## Syntax

```c
#define TSNC_VOID_PTR_INC(p, n) ((void*)((char*)(p) + (n)))
```


## Requirements

- Header: `host/tsnc_shared/tsnc_util.h`

## See also

- [`TSNC_OFFSETOF`](TSNC_OFFSETOF.md)
