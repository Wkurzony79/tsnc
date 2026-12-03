[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Utilities](index.md) &gt; TSNC_H1

# TSNC_H1

Documents `TSNC_H1` from `host/tsnc_shared/tsnc_util.h`.

## Syntax

```c
#define TSNC_H1(str, i, value)   (value * 65599u + (uint8_t)str[(i) < sizeof(str) ? sizeof(str) - 1 - (i) : sizeof(str)])
```


## Requirements

- Header: `host/tsnc_shared/tsnc_util.h`

## See also

- [`TSNC_H4`](TSNC_H4.md)
- [`TSNC_H16`](TSNC_H16.md)
- [`TSNC_H64`](TSNC_H64.md)
- [`TSNC_H256`](TSNC_H256.md)
