[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Structures](index.md) &gt; TsncCompressTexture

# TsncCompressTexture

A structure encapsulating a single texture in either a compressed or uncompressed state.

## Syntax

```c
typedef struct TsncCompressTexture
{
    TsncCompressTextureDescription description;  //< The description of a texture.
    const void*                    data;         //< A pointer to a memory buffer containing data matching the description of the texture.
    size_t                         dataSize;     //< The size (in bytes) of the buffer pointed to by <c>data</c>.
} TsncCompressTexture;
```

## Members

| Member | Description |
|---|---|
| `description` | The description of a texture. |
| `data` | A pointer to a memory buffer containing data matching the description of the texture. |
| `dataSize` | The size (in bytes) of the buffer pointed to by `data`. |

## Requirements

- Header: `host/tsnc_compress/tsnc_compress.h`

## See also

- [`tsncCompressContextCreate`](../functions/tsncCompressContextCreate.md)
- [`tsncCompress`](../functions/tsncCompress.md)
- [`tsncCompressAsync`](../functions/tsncCompressAsync.md)
- [`TsncCompressParameters`](../structures/TsncCompressParameters.md)
- [`TsncCompressTextureCollection`](../structures/TsncCompressTextureCollection.md)
