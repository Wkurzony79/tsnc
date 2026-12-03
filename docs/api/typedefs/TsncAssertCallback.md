[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Typedefs](index.md) &gt; TsncAssertCallback

# TsncAssertCallback

Callback for override printing of assert handler.

## Syntax

```c
typedef void (*TsncAssertCallback)(const char* msg);
```


## Type information

| Field | Value |
|---|---|
| Target | `callback` |

## Requirements

- Header: `host/tsnc_shared/tsnc_assert.h`

## See also

- [`TSNC_STATIC_ASSERT`](../utilities/TSNC_STATIC_ASSERT.md)
- [`TSNC_NOT_IMPLEMENTED`](../utilities/TSNC_NOT_IMPLEMENTED.md)
- [`TSNC_ASSERT`](../utilities/TSNC_ASSERT.md)
- [`TSNC_ASSERT_MSG`](../utilities/TSNC_ASSERT_MSG.md)
- [`tsncAssertMessage`](../functions/tsncAssertMessage.md)
- [`tsncAssertOverrideAssert`](../functions/tsncAssertOverrideAssert.md)
