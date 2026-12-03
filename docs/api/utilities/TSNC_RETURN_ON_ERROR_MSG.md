[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Utilities](index.md) &gt; TSNC_RETURN_ON_ERROR_MSG

# TSNC_RETURN_ON_ERROR_MSG

Helper macro variant of the above, with additional error message.

## Syntax

```c
#define TSNC_RETURN_ON_ERROR_MSG(cond, returnCode, msg)                                                            \
    if (!(cond))                                                                                                   \
```


## Requirements

- Header: `host/tsnc_shared/tsnc_error.h`

## See also

- [`TSNC_RETURN_ON_ERROR`](TSNC_RETURN_ON_ERROR.md)
