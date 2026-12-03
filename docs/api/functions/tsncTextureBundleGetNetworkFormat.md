[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Functions](index.md) &gt; tsncTextureBundleGetNetworkFormat

# tsncTextureBundleGetNetworkFormat

Gets the format of weights/biases for the MLP network.

## Syntax

```c
TSNC_INTERFACE tsncTextureBundleGetNetworkFormat(const TsncTextureBundle* textureBundle, TsncValueFormat* outValueFormat);
```

## Parameters

| Parameter | Direction | Description |
|---|---|---|
| `textureBundle` | in | A pointer to the texture bundle |
| `outValueFormat` | out | The format of weights/biases in the network. See [`TsncValueFormat`](../enums/TsncValueFormat.md). |

## Return value

| Return code | Description |
|---|---|
| [`TSNC_OK`](../return-codes/TSNC_OK.md) | The operation completed successfully. |
| [`TSNC_ERROR_NULL_POINTER`](../return-codes/TSNC_ERROR_NULL_POINTER.md) | The operation failed due to a `NULL` pointer being passed in `textureBundle` or `outValueFormat`. |

## Requirements

- Header: `host/tsnc_shared/tsnc_texture_bundle.h`

## See also

- [`TsncTextureBundle`](../structures/TsncTextureBundle.md)
- [`TsncValueFormat`](../enums/TsncValueFormat.md)
