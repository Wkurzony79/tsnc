[Intel(R) TSNC SDK Documentation](../index.md) > [Intel(R) TSNC SDK programming guide](index.md) > [What is Intel(R) Texture Set Neural Compression?](../what_is_tsnc.md) > Integration options

# Integration options


**Intel(R) TSNC** can be integrated at several levels of an engine or application.

|  | Package (Pre-purchase) | HDD (Post-purchase) | Local Memory (Running) | Per-frame overhead (Additional cost a frame) |
|---|---|---|---|---|
| Install-time (Post-purchase installation) | Neural compression | App defined | <img src="../media/tsnc_bc_compress.png" \> | None - MLP evaluated per-texel at install-time |
| Load-time (Loading before gameplay) | Neural compression | Neural compression* | BC compression | None - MLP evaluated per-texel at load-time |
| Stream-time (Streaming textures during gameplay) | Neural compression | Neural compression* | BC compression | Medium - MLP evaluated per-texel as it is streamed from disk to local memory |
| Sample-time (Accessing texture data from a shader) | Neural compression | Neural compression |Neural compression | Highest - MLP evaluated per-pixel where texture is sampled |

* Hard disk caching optional

NOTE: Neurally compressed textures are stored in BCn format

## Related topics

- [Texture sets](texture_sets.md)
- [tsnc-encoder CLI tool](./../../tools/tsnc_encoder.md)
- [Integrating Intel(R) TSNC into your asset pipeline](../asset_integration.md)
- [The Intel(R) TSNC workflow](./workflow.md)
- [Runtime decoding](offline_encoding.md)
- [Integrating Intel(R) TSNC into a HLSL shader](../shader_integration.md))
- [Intel(R) TSNC API reference](../../api/index.md)
- [Intel(R) TSNC tools](../../tools/index.md)
