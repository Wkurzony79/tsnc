[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Utilities](index.md) &gt; TSNC_NOT_IMPLEMENTED

# TSNC_NOT_IMPLEMENTED

Documents `TSNC_NOT_IMPLEMENTED` from `host/tsnc_shared/tsnc_assert.h`.

## Syntax

```c
#    define TSNC_NOT_IMPLEMENTED() TSNC_ASSERT_MSG(false, "Not implemented.")
```


## Requirements

- Header: `host/tsnc_shared/tsnc_assert.h`

## See also

- [`TsncAssertCallback`](../typedefs/TsncAssertCallback.md)
- [`TSNC_STATIC_ASSERT`](TSNC_STATIC_ASSERT.md)
- [`TSNC_ASSERT`](TSNC_ASSERT.md)
- [`TSNC_ASSERT_MSG`](TSNC_ASSERT_MSG.md)
- [`tsncAssertMessage`](../functions/tsncAssertMessage.md)
- [`tsncAssertOverrideAssert`](../functions/tsncAssertOverrideAssert.md)
