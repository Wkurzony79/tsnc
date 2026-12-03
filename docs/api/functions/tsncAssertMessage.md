[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Functions](index.md) &gt; tsncAssertMessage

# tsncAssertMessage

Built-in assert message handler.

## Syntax

```c
bool tsncAssertMessage(const char* filename, int32_t lineNumber, const char* cond, const char* msg);
```

## Parameters

| Parameter | Direction | Description |
|---|---|---|
| `filename` | in | The filename where the assertion was placed. |
| `lineNumber` | in | The line number where the assertion was placed. |
| `cond` | in | A pointer to a string containing the condition that was evaluated. |
| `msg` | in | A pointer to a string containing the message. |

## Return value

| Return value | Description |
|---|---|
| Return value | The boolean value indicating if the assertion was triggered. |

## Requirements

- Header: `host/tsnc_shared/tsnc_assert.h`

## See also

- [`TsncAssertCallback`](../typedefs/TsncAssertCallback.md)
- [`TSNC_STATIC_ASSERT`](../utilities/TSNC_STATIC_ASSERT.md)
- [`TSNC_NOT_IMPLEMENTED`](../utilities/TSNC_NOT_IMPLEMENTED.md)
- [`TSNC_ASSERT`](../utilities/TSNC_ASSERT.md)
- [`TSNC_ASSERT_MSG`](../utilities/TSNC_ASSERT_MSG.md)
- [`tsncAssertOverrideAssert`](tsncAssertOverrideAssert.md)
