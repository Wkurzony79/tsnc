[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Utilities](index.md) &gt;  TSNC_FORWARD_DECLARE_STRUCT

# TSNC_FORWARD_DECLARE_STRUCT

Helper macro for forward declarations of structures to avoid header dependencies.

## Syntax

```c
#define TSNC_FORWARD_DECLARE_STRUCT(x) typedef struct x x;
```


## Requirements

- Header: `host/tsnc_shared/tsnc_types.h`

## See also

- [`TSNC_DECLARE_HANDLE`](TSNC_DECLARE_HANDLE.md)
- [`TSNC_INTERFACE`](TSNC_INTERFACE.md)
