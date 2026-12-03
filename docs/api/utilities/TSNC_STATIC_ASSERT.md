[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Utilities](index.md) &gt; TSNC_STATIC_ASSERT

# TSNC_STATIC_ASSERT

A static assertion.

## Syntax

```c
#define TSNC_STATIC_ASSERT(x) static_assert(x);
```


## Requirements

- Header: `host/tsnc_shared/tsnc_assert.h`

## See also

- [`TsncAssertCallback`](../typedefs/TsncAssertCallback.md)
- [`TSNC_NOT_IMPLEMENTED`](TSNC_NOT_IMPLEMENTED.md)
- [`TSNC_ASSERT`](TSNC_ASSERT.md)
- [`TSNC_ASSERT_MSG`](TSNC_ASSERT_MSG.md)
- [`tsncAssertMessage`](../functions/tsncAssertMessage.md)
- [`tsncAssertOverrideAssert`](../functions/tsncAssertOverrideAssert.md)
