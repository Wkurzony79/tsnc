[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Functions](index.md) &gt; tsncAssertOverrideAssert

# tsncAssertOverrideAssert

Override the printing features of the built-in assert handler.

## Syntax

```c
void tsncAssertOverrideAssert(TsncAssertCallback callback);
```

## Requirements

- Header: `host/tsnc_shared/tsnc_assert.h`

## See also

- [`TsncAssertCallback`](../typedefs/TsncAssertCallback.md)
- [`TSNC_STATIC_ASSERT`](../utilities/TSNC_STATIC_ASSERT.md)
- [`TSNC_NOT_IMPLEMENTED`](../utilities/TSNC_NOT_IMPLEMENTED.md)
- [`TSNC_ASSERT`](../utilities/TSNC_ASSERT.md)
- [`TSNC_ASSERT_MSG`](../utilities/TSNC_ASSERT_MSG.md)
- [`tsncAssertMessage`](tsncAssertMessage.md)
