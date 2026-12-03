[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Structures](index.md) &gt; TsncContextParameters

# TsncContextParameters

A structure encapsulating parameters for context creation.

## Syntax

```c
typedef struct TsncContextParameters
{
    ID3D12Device* device;  //< The D3D12 device to use for GPU compression.
} TsncContextParameters;
```

## Members

| Member | Description |
|---|---|
| `device` | The D3D12 device to use for GPU compression. |

## Requirements

- Header: `host/tsnc_compress/tsnc_compress.h`

