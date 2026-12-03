[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Functions](index.md) &gt; tsncTextureBundleSetNetworkFormat

# tsncTextureBundleSetNetworkFormat

Set the format of weights/biases for the MLP network.

## Syntax

```c
TSNC_INTERFACE tsncTextureBundleSetNetworkFormat(TsncTextureBundle* textureBundle, TsncValueFormat valueFormat);
```

## Parameters

| Parameter | Direction | Description |
|---|---|---|
| `textureBundle` | in | A pointer to the texture bundle |
| `valueFormat` | in | The format of weights/biases in the network. See [`TsncValueFormat`](../enums/TsncValueFormat.md). |

## Return value

| Return code | Description |
|---|---|
| [`TSNC_OK`](../return-codes/TSNC_OK.md) | The operation completed successfully. |
| [`TSNC_ERROR_NULL_POINTER`](../return-codes/TSNC_ERROR_NULL_POINTER.md) | The operation failed due to a `NULL` pointer being passed in `textureBundle` or `outValueFormat`. |
| [`TSNC_ERROR_INVALID_ARGUMENT`](../return-codes/TSNC_ERROR_INVALID_ARGUMENT.md) | The operation failed because `valueFormat` was invalid. |

## Requirements

- Header: `host/tsnc_shared/tsnc_texture_bundle.h`

## See also

- [`TsncTextureBundle`](../structures/TsncTextureBundle.md)
- [`TsncValueFormat`](../enums/TsncValueFormat.md)
