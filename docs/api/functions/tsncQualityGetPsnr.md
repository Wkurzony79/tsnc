[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Functions](index.md) &gt; tsncQualityGetPsnr

# tsncQualityGetPsnr

Calculate the PSNR value for a texture relative to a reference input.

## Syntax

```c
TSNC_INTERFACE tsncQualityGetPsnr(const TsncCompressTexture* texture, const TsncCompressTexture* referenceTexture, float* outPsnrValue);
```

## Parameters

| Parameter | Direction | Description |
|---|---|---|
| `texture` | in | A pointer to a [`TsncCompressTexture`](../structures/TsncCompressTexture.md) structure. |
| `referenceTexture` | in | A pointer to a [`TsncCompressTexture`](../structures/TsncCompressTexture.md) structure which will be used as the reference for PSNR computation. |
| `outPsnrValue` | out | A pointer to a `float` which will be written with the computed PSNR value. |

## Return value

| Return code | Description |
|---|---|
| [`TSNC_OK`](../return-codes/TSNC_OK.md) | The operation completed successfully. |
| [`TSNC_ERROR_NULL_POINTER`](../return-codes/TSNC_ERROR_NULL_POINTER.md) | The operation failed because `texture`, `referenceTexture` or `outPsnrValue`was `NULL`. |
| [`TSNC_ERROR_INVALID_ARGUMENT`](../return-codes/TSNC_ERROR_INVALID_ARGUMENT.md) | The operation failed because `texture` and `referenceTexture` do not have similar descriptions. |

## Requirements

- Header: `host/tsnc_compress/tsnc_quality.h`

## See also

- [`TsncCompressTexture`](../typedefs/TsncCompressTexture.md)
