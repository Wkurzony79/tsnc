[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [HLSL structures](index.md) &gt; TsncChannels

# TsncChannels

A structure encapsulating a set of TSNC latent data.

## Syntax

```c
typedef struct TsncChannels
{
#if defined(TSNC_LINALG_IMPLEMENTATION)
    // Define a cooperative vector from linalg
    vector<TsncReal, TSNC_MAX_CHANNELS> data;
#elif defined(TSNC_FMA_IMPLEMENTATION)
    // Define an array for FMA
    TsncReal data[TSNC_MAX_CHANNELS];
#elif defined(TSNC_CPU_IMPLEMENTATION)
    TsncReal data[TSNC_MAX_CHANNELS];
#endif
} TsncChannels;
```

## Members

| Member | Description |
|---|---|
| `data` | A set of data sampled from latent space textures. |

## Requirements

- Header: `gpu/tsnc_core.hlsl`

## See also


- [`tsncSetChannelData`](../gpu-functions/tsncSetChannelData.md)
- [`tsncDecode`](../gpu-functions/tsncDecode.md)
- [`TsncModel`](../gpu-structures/TsncModel.md)
- [`TsncModelLayer`](../gpu-structures/TsncModelLayer.md)