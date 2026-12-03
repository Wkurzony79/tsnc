[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Functions](index.md) &gt; tsncLatentSurfaceGetData

# tsncLatentSurfaceGetData

Gets the pointer to the raw data of the latent surface including all mip levels.

The data accessible via `outBuffer` has each mip level contained in the surface stored in a tightly packed array, starting with the largest mip level, which should always match the dimensions acquired via [`tsncLatentSurfaceGetWidth`](./tsncLatentSurfaceGetWidth.md) and [`tsncLatentSurfaceGetHeight`](./tsncLatentSurfaceGetHeight.md). As latent surfaces are always stored in BC1 format, the size of each mip-level is determined by the product of the width and height (each aligned up to their respective BC1 block dimensions), multiplied by the size of a single BC1 block (which is 8 bytes).

The table below gives the sizes of every mip-level for a 4K texture. Mip levels use the convention of the 0th mip level being the largest.

| Mip level | Width | Height | BC blocks | Size in bytes |
| --------- | ----- | ------ | ----------| -------------:|
| 0         | 4096  | 4096   | 1048576   | 8388608       |
| 1         | 2048  | 2048   | 262144    | 2097152       |
| 2         | 1024  | 1024   | 65536     | 524288        |
| 3         | 512   | 512    | 16384     | 131072        |
| 4         | 256   | 256    | 4096      | 32768         |
| 5         | 128   | 128    | 1024      | 8192          |
| 6         | 64    | 64     | 256       | 2048          |
| 7         | 32    | 32     | 64        | 512           |
| 8         | 16    | 16     | 16        | 128           |
| 9         | 8     | 8      | 4         | 32            |
| 10        | 4     | 4      | 1         | 8             |
| 11        | 2     | 2      | 1         | 8             |
| 12        | 1     | 1      | 1         | 8             |

This means that for a latent surface of 128 width and height, the mip levels would be placed at the following offsets from the pointer returned by `tsncLatentSurfaceGetData`.

| Mip level | Width/height | Offset |
|-----------|------------- | ------ |
| 0         | 128          | 0x0000 |
| 1         | 64           | 0x2000 |
| 2         | 32           | 0x2800 |
| 3         | 16           | 0x2a00 |
| 4         | 8            | 0x2a80 |
| 5         | 4            | 0x2aa0 |
| 6         | 2            | 0x2aa8 |
| 7         | 1            | 0x2ab0 |

You can use the [`tsncLatentSurfaceGetDataSizeForMipLevel`](./tsncLatentSurfaceGetDataSizeForMipLevel.md) function to help generate the offsets.

## Syntax

```c
TSNC_INTERFACE tsncLatentSurfaceGetData(const TsncLatentSurface* latentSurface, void** outBuffer);
```

## Parameters

| Parameter | Direction | Description |
|---|---|---|
| `latentSurface` | in | A pointer to a latent surface |
| `outBuffer` | out | A pointer to the raw values stored in the latent surface |

## Return value

| Return code | Description |
|---|---|
| [`TSNC_OK`](../return-codes/TSNC_OK.md) | The operation completed successfully. |
| [`TSNC_ERROR_NULL_POINTER`](../return-codes/TSNC_ERROR_NULL_POINTER.md) | The operation failed due to a `NULL` pointer being passed in `latentSurface` or `outBuffer`. |

## Requirements

- Header: `host/tsnc_shared/tsnc_texture_bundle.h`

## See also

- [`tsncLatentSurfaceGetDataSize`](tsncLatentSurfaceGetDataSize.md)
- [`TsncLatentSurface`](../typedefs/TsncLatentSurface.md)
- [`tsncTextureBundleGetLatentSurfaceAtIndex`](tsncTextureBundleGetLatentSurfaceAtIndex.md)
