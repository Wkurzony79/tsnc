[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [HLSL typedefs](index.md) &gt; TsncBufferReal

# TsncRealBuffer

A typedef for a buffer of real-valued data.

## Syntax

```c
#if defined(TSNC_FMA_IMPLEMENTATION)
typedef StructuredBuffer<TsncReal>          TsncBufferReal;
#elif defined(TSNC_LINALG_IMPLEMENTATION)
#define TsncBufferReal                      ByteAddressBuffer
#endif
```

## Requirements

- Header: `gpu/tsnc_core.hlsl`

## See also

- [`tsncDecode`](../gpu-functions/tsncDecode.md)
- [`TsncModel`](../gpu-structures/TsncModel.md)
- [`TsncModelLayer`](../gpu-structures/TsncModelLayer.md)