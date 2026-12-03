[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Structures](index.md) &gt; TsncBc1Block

# TsncBc1Block

A structure encapsulating a single BC1-encoded block.

## Syntax

```c
typedef struct TsncBc1Block
{
#ifdef __ISPC__
    uint16_t color0;   ///< The first color in the 4x4 block.
    uint16_t color1;   ///< The second color in the 4x4 block.
    uint32_t indices;  //< A set of indicies indicating how the colors are distributed over the pixels in the block.
#else
    union
    {
        struct
        {
            uint16_t color0;  ///< The first color in the 4x4 block.
            uint16_t color1;  ///< The second color in the 4x4 block.

            union
            {
                struct
                {
                    uint32_t a : TSNC_CODEGEN_BITFIELD(0, 1);    //< Index for pixel 0,0 with a BC1 4x4 block.
                    uint32_t b : TSNC_CODEGEN_BITFIELD(2, 3);    //< Index for pixel 0,1 with a BC1 4x4 block.
                    uint32_t c : TSNC_CODEGEN_BITFIELD(4, 5);    //< Index for pixel 0,2 with a BC1 4x4 block.
                    uint32_t d : TSNC_CODEGEN_BITFIELD(6, 7);    //< Index for pixel 0,3 with a BC1 4x4 block.
                    uint32_t e : TSNC_CODEGEN_BITFIELD(8, 9);    //< Index for pixel 1,0 with a BC1 4x4 block.
                    uint32_t f : TSNC_CODEGEN_BITFIELD(10, 11);  //< Index for pixel 1,1 with a BC1 4x4 block.
                    uint32_t g : TSNC_CODEGEN_BITFIELD(12, 13);  //< Index for pixel 1,2 with a BC1 4x4 block.
                    uint32_t h : TSNC_CODEGEN_BITFIELD(14, 15);  //< Index for pixel 1,3 with a BC1 4x4 block.
                    uint32_t i : TSNC_CODEGEN_BITFIELD(16, 17);  //< Index for pixel 2,0 with a BC1 4x4 block.
                    uint32_t j : TSNC_CODEGEN_BITFIELD(18, 19);  //< Index for pixel 2,1 with a BC1 4x4 block.
                    uint32_t k : TSNC_CODEGEN_BITFIELD(20, 21);  //< Index for pixel 2,2 with a BC1 4x4 block.
                    uint32_t l : TSNC_CODEGEN_BITFIELD(22, 23);  //< Index for pixel 2,3 with a BC1 4x4 block.
                    uint32_t m : TSNC_CODEGEN_BITFIELD(24, 25);  //< Index for pixel 3,0 with a BC1 4x4 block.
                    uint32_t n : TSNC_CODEGEN_BITFIELD(26, 27);  //< Index for pixel 3,1 with a BC1 4x4 block.
                    uint32_t o : TSNC_CODEGEN_BITFIELD(28, 29);  //< Index for pixel 3,2 with a BC1 4x4 block.
                    uint32_t p : TSNC_CODEGEN_BITFIELD(30, 31);  //< Index for pixel 3,3 with a BC1 4x4 block.
                };

                uint32_t indices;  //< A set of indicies indicating how the colors are distributed over the pixels in the block.
            };
        };

        uint64_t value;  //< A 64bit quantity representing the entire encoded 4x4 block.
    };
#endif  // #ifdef __ISPC__
} TsncBc1Block;
```

## Members

| Member | Description |
|---|---|
| `color0` | The first color in the 4x4 block. |
| `color1` | The second color in the 4x4 block. |
| `indices` | A set of indices indicating how the colors are distributed over the pixels in the block. |
| `color0` | The first color in the 4x4 block. |
| `color1` | The second color in the 4x4 block. |
| `a` | Index for pixel 0,0 with a BC1 4x4 block. |
| `b` | Index for pixel 0,1 with a BC1 4x4 block. |
| `c` | Index for pixel 0,2 with a BC1 4x4 block. |
| `d` | Index for pixel 0,3 with a BC1 4x4 block. |
| `e` | Index for pixel 1,0 with a BC1 4x4 block. |
| `f` | Index for pixel 1,1 with a BC1 4x4 block. |
| `g` | Index for pixel 1,2 with a BC1 4x4 block. |
| `h` | Index for pixel 1,3 with a BC1 4x4 block. |
| `i` | Index for pixel 2,0 with a BC1 4x4 block. |
| `j` | Index for pixel 2,1 with a BC1 4x4 block. |
| `k` | Index for pixel 2,2 with a BC1 4x4 block. |
| `l` | Index for pixel 2,3 with a BC1 4x4 block. |
| `m` | Index for pixel 3,0 with a BC1 4x4 block. |
| `n` | Index for pixel 3,1 with a BC1 4x4 block. |
| `o` | Index for pixel 3,2 with a BC1 4x4 block. |
| `p` | Index for pixel 3,3 with a BC1 4x4 block. |
| `indices` | A set of indices indicating how the colors are distributed over the pixels in the block. |
| `value` | A 64bit quantity representing the entire encoded 4x4 block. |

## Requirements

- Header: `host/tsnc_shared/tsnc_bc1.h`

## See also

- [`TSNC_BC1_BLOCK_WIDTH`](../constants/TSNC_BC1_BLOCK_WIDTH.md)
- [`TSNC_BC1_BLOCK_HEIGHT`](../constants/TSNC_BC1_BLOCK_HEIGHT.md)
- [`TSNC_BC1_BLOCK_PIXELS`](../constants/TSNC_BC1_BLOCK_PIXELS.md)
- [`TSNC_BC1_BLOCK_BYTES`](../constants/TSNC_BC1_BLOCK_BYTES.md)
- [`TSNC_BC1_CHANNELS`](../constants/TSNC_BC1_CHANNELS.md)
- [`tsncDecodeBc1Block`](../functions/tsncDecodeBc1Block.md)
- [`tsncDecodeBc1Image`](../functions/tsncDecodeBc1Image.md)
- [`tsncGetBlockCount`](../functions/tsncGetBlockCount.md)
