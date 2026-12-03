[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Functions](index.md) &gt; tsncCompressGetOptionsForPreset

# tsncCompressGetOptionsForPreset

Get compression parameters for a selected quality preset.

## Syntax

```c
TSNC_INTERFACE tsncCompressGetOptionsForPreset(TsncCompressQualityPreset preset, TsncCompressParameters* outOptions);
```

## Parameters

| Parameter | Direction | Description |
|---|---|---|
| `preset` | in | The quality preset for compression. |
| `outOptions` | out | A pointer to a [`TsncCompressParameters`](../structures/TsncCompressParameters.md) structure that receives the preset parameters. |

## Preset parameters

The function writes the following fields to `outOptions` for each `preset` value.

| Preset | `depth` | `window` | `iterationCount` | `activationFunction` | `learningRateForLatent` | `learningRateForMlp` | `downscaleFactors` |
|---|---:|---:|---:|---|---:|---:|---|
| [`TSNC_COMPRESS_QUALITY_PRESET_PREVIEW`](../enums/TsncCompressQualityPreset.md) | 16 | 512 | 100 | [`TSNC_ACTIVATION_FUNCTION_RELU`](../enums/TsncActiviationFunction.md) | 0.1 | 0.01 | `{1, 2, 4, 8}` |
| [`TSNC_COMPRESS_QUALITY_PRESET_LOW`](../enums/TsncCompressQualityPreset.md) | 16 | 512 | 10000 | [`TSNC_ACTIVATION_FUNCTION_RELU`](../enums/TsncActiviationFunction.md) | 0.1 | 0.01 | `{1, 2, 4, 8}` |
| [`TSNC_COMPRESS_QUALITY_PRESET_MEDIUM`](../enums/TsncCompressQualityPreset.md) | 32 | 512 | 10000 | [`TSNC_ACTIVATION_FUNCTION_SILU`](../enums/TsncActiviationFunction.md) | 0.1 | 0.01 | `{1, 1, 2, 4}` |
| [`TSNC_COMPRESS_QUALITY_PRESET_HIGH`](../enums/TsncCompressQualityPreset.md) | 32 | 512 | 10000 | [`TSNC_ACTIVATION_FUNCTION_SILU`](../enums/TsncActiviationFunction.md) | 0.1 | 0.01 | `{1, 1, 2, 2}` |

## Return value

| Return code | Description |
|---|---|
| [`TSNC_OK`](../return-codes/TSNC_OK.md) | The operation completed successfully. |
| [`TSNC_ERROR_NULL_POINTER`](../return-codes/TSNC_ERROR_NULL_POINTER.md) | `outOptions` was NULL. |
| [`TSNC_ERROR_OUT_OF_BOUNDS`](../return-codes/TSNC_ERROR_OUT_OF_BOUNDS.md) | `preset` was not valid. |

## Requirements

- Header: `host/tsnc_compress/tsnc_compress.h`

## See also

- [`TsncCompressQualityPreset`](../enums/TsncCompressQualityPreset.md)
- [`TsncCompressParameters`](../structures/TsncCompressParameters.md)
- [`tsncCompress`](tsncCompress.md)