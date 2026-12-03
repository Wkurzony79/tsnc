[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Utilities](index.md) &gt; TSNC_HASH

# TSNC_HASH

Documents `TSNC_HASH` from `host/tsnc_shared/tsnc_util.h`.

## Syntax

```c
#define TSNC_HASH(str)           ((uint32_t)(TSNC_H256(str, 0, 0) ^ (TSNC_H256(str, 0, 0) >> 16)))
```


## Requirements

- Header: `host/tsnc_shared/tsnc_util.h`

