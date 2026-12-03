[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Utilities](index.md) &gt; TSNC_H16

# TSNC_H16

Documents `TSNC_H16` from `host/tsnc_shared/tsnc_util.h`.

## Syntax

```c
#define TSNC_H16(str, i, value)  TSNC_H4(str, i, TSNC_H4(str, i + 4, TSNC_H4(str, i + 8, TSNC_H4(str, i + 12, value))))
```


## Requirements

- Header: `host/tsnc_shared/tsnc_util.h`

## See also

- [`TSNC_H1`](TSNC_H1.md)
- [`TSNC_H4`](TSNC_H4.md)
- [`TSNC_H64`](TSNC_H64.md)
- [`TSNC_H256`](TSNC_H256.md)
