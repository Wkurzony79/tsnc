[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Utilities](index.md) &gt; TSNC_H256

# TSNC_H256

Documents `TSNC_H256` from `host/tsnc_shared/tsnc_util.h`.

## Syntax

```c
#define TSNC_H256(str, i, value) TSNC_H64(str, i, TSNC_H64(str, i + 64, TSNC_H64(str, i + 128, TSNC_H64(str, i + 192, value))))
```


## Requirements

- Header: `host/tsnc_shared/tsnc_util.h`

## See also

- [`TSNC_H1`](TSNC_H1.md)
- [`TSNC_H4`](TSNC_H4.md)
- [`TSNC_H16`](TSNC_H16.md)
- [`TSNC_H64`](TSNC_H64.md)
