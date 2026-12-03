[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Structures](index.md) &gt; TsncCompressContext

# TsncCompressContext

An opaque structure encapsulating the compression context for TSNC.

## Syntax

```c
typedef struct TsncCompressContext
{
    uint32_t dwords[TSNC_COMPRESS_CONTEXT_MAX_DWORDS];  //< Opaque data comprising a compress context.
} TsncCompressContext;
```

## Members

| Member | Description |
|---|---|
| `TSNC_COMPRESS_CONTEXT_MAX_DWORDS` | Opaque data comprising a compress context. |

## Requirements

- Header: `host/tsnc_compress/tsnc_compress.h`

## See also

- [`tsncCompressContextCreate`](../functions/tsncCompressContextCreate.md)
- [`tsncCompress`](../functions/tsncCompress.md)
- [`tsncCompressAsync`](../functions/tsncCompressAsync.md)
- [`TsncCompressParameters`](../structures/TsncCompressParameters.md)
- [`TsncCompressTextureCollection`](../structures/TsncCompressTextureCollection.md)
