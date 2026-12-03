[Intel(R) TSNC SDK Documentation](../index.md) > [Intel(R) TSNC SDK programming guide](index.md) > [What is Intel(R) Texture Set Neural Compression?](../what_is_tsnc.md) > Performance & memory

# Performance & memory

## Performance

**Intel(R) TSNC** trades memory and bandwidth for compute. The product is most beneficial when texture data movement and/or video memory pressure is a limiting factor and the runtime decode cost is acceptable on the target hardware.

Potential benefits include:

- Smaller asset packages.
- Lower texture streaming bandwidth.
- Reduced texture memory residency.
- Lower pressure on GPU texture bandwidth.
- Ability to fit more or higher-resolution material data into a fixed budget.

Potential costs include:

- Additional shader work for decoding (including vector or matrix operations).
- Increased register pressure.
- A possible occupancy impact.
- Additional shader permutations or material variants.
- More complex profiling and quality validation.

Developers should profile **Intel(R) TSNC** in representative scenes. The feature is most likely to help when the application is constrained by texture bandwidth, streaming, or residency rather than by ALU throughput or shader occupancy.

The following sections illustrate the fallback (non-Linear Algebra) decode path and its memory access patterns, followed by a minimum specification overview.
## The fallback path

### Memory access pattern

<img src="../../media/tsnc_fb_layer0.png" />
<img src="../../media/tsnc_fb_layer1.png" />
<img src="../../media/tsnc_fb_layer2.png" />

### Minimum specification

**Intel(R) TSNC** is intended for real-time applications, and benefits from hardware that can execute the decoder efficiently. The **Intel(R) TSNC** SDK samples demonstrate **Intel(R) TSNC** with both HLSL Linear Algebra, which provide access to hardware-accelerated vector and matrix operations suitable for neural workloads, as well as an even more widely supported fallback path. The need for such a fallback will depend on your product's target platforms and their minimum specifications.

## Memory

### Memory savings

Compression ratios and package savings depend on source content, channel layout,
quality targets, and the package compressor. Measure representative production
assets rather than treating a single ratio as a format guarantee.

### Package-size example

The following single test case used three 4096x4096, 32-bit BMP textures: a
diffuse texture, a normal texture, and an ambient occlusion/roughness/metallic
(ARM) texture. The uncompressed inputs totaled 192 MB. The conventional baseline
was produced with [AMD Compressonator](https://github.com/GPUOpen-Tools/compressonator):
BC7 for diffuse, BC5 for normal, and BC1 for ARM. TSNC files were produced with
`tsnc_encoder`. Sizes are reported in MB as recorded during the test.

| Encoding | Settings | Encoded size | Ratio from source | Size relative to BCn |
|---|---|---:|---:|---:|
| Uncompressed BMP | Three 32-bit images | 192 MB | 1.00x | 4.80x larger |
| BCn baseline | BC7 + BC5 + BC1 | 40 MB | 4.80x | Baseline |
| TSNC High | Downscale factors `1 1 2 2` | 20 MB | 9.60x | 2.00x smaller |
| TSNC Low | Downscale factors `1 2 4 8` | 10.63 MB | 18.06x | 3.76x smaller |

This is a file-size comparison for one texture set. It does not establish equal
visual quality between the encodings.

#### In-package compression

To approximate compression applied by a shipping package, the encoded files were
then compressed with 7-Zip LZMA2 using the Normal preset. The lossless compression
ratio is the encoded size divided by the resulting package size.

| Encoding | Encoded size | LZMA2 size | Lossless ratio | Package size relative to BCn |
|---|---:|---:|---:|---:|
| Uncompressed BMP | 192 MB | 40.12 MB | 4.78x | 1.42x larger |
| BCn baseline | 40 MB | 28.25 MB | 1.41x | Baseline |
| TSNC High | 20 MB | 18.79 MB | 1.06x | 1.50x smaller |
| TSNC Low | 10.63 MB | 10.26 MB | 1.03x | 2.75x smaller |

The same files were also compressed with Zstd level 10.

| Encoding | Encoded size | Zstd size | Lossless ratio | Package size relative to BCn |
|---|---:|---:|---:|---:|
| Uncompressed BMP | 192 MB | 54.31 MB | 3.53x | 1.74x larger |
| BCn baseline | 40 MB | 31.29 MB | 1.27x | Baseline |
| TSNC High | 20 MB | 19.11 MB | 1.04x | 1.64x smaller |
| TSNC Low | 10.63 MB | 10.35 MB | 1.02x | 3.02x smaller |

BCn and uncompressed images gained more from the outer lossless compression than
the TSNC files. In this test, that narrowed but did not eliminate TSNC's size
advantage over the BCn package. Results may differ with other texture content,
quality settings, lossless codecs, and package configurations.


## Related topics

- [Texture sets](texture_sets.md)
- [Offline encoding](offline_encoding.md)
- [The Intel(R) TSNC workflow](./workflow.md)
- [Runtime decoding](offline_encoding.md)
- [Integrating Intel(R) TSNC into a HLSL shader](../shader_integration.md))
- [Intel(R) TSNC API reference](../../api/index.md)
- [Intel(R) TSNC tools](../../tools/index.md)
