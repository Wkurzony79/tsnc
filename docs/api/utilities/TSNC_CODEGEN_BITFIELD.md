[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Utilities](index.md) &gt;  TSNC_CODEGEN_BITFIELD

# TSNC_CODEGEN_BITFIELD

Helper macro to define bitfields within a structure.

## Syntax

```c
#define TSNC_CODEGEN_BITFIELD(start, end) end - start + 1
```


## Requirements

- Header: `host/tsnc_shared/tsnc_types.h`

## See also

- [`TSNC_BIT`](TSNC_BIT.md)
