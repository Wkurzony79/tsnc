[Intel(R) TSNC SDK Documentation](../index.md) > [Intel(R) TSNC SDK programming guide](index.md) > [What is Intel(R) Texture Set Neural Compression?](../what_is_tsnc.md) > Texture sets

# Texture sets

A texture set (or texture bundle) is a group of images that describe one material or surface. Typical sets include one or more of these channels:

- Base color (or albedo)
- Normal
- Ambient occlusion
- Roughness
- Metalness
- Emissive
- Height or displacement-related data
- Mask or packed auxiliary channels

Traditional texture compression works on each texture independently, squeezing image data to preserve visual quality within a fixed bit budget. **Intel® TSNC** extends this idea by treating a related set of textures as a single data source during training. By analyzing multiple textures together, a compression system is able to discover correlations which extend beyond a single image. A crack, scratch, worn edge, stain, or cavity often appears across several maps at once, and by encoding the set as a group, **Intel(R) TSNC** captures that shared structure far more efficiently than compressing each map separately.

<img src="../../media/dark/tsnc_encoder.png" />

The consequence of employing a neural representation of textures, is that rather than shipping conventional texture assets (probably in BCn format), the trained representation splits the data into two distrinct parts: a latent space representation and a set of decoder weights. The latent representation is a compact encoding of the original texture data; the decoder weights describe a trained neural network that reconstructs the final texture values. Together they replace conventional assets and unlock much higher compression ratios.

<img src="../../media/dark/tsnc_texture_bundle.png" />

## Latent representation
The latent representation is built to fit modern graphics hardware. Instead of a custom format, it uses a standard GPU texture compression format, BC1. This means that the latent surfaces inherit existing hardware support for storage, caching, sampling, and filtering. When using the GPU to perform texture compression, latent values are fetched with ordinary texture sampling hardware, decompressed from BC1 using ordinary texture decompression hardware, and filtered using ordinary texture filtering hardware.

## Decoder weights
Once the latent surface is sampled, a trained multi-layer perceptron (MLP) handles the final reconstruction. Acting as the neural decoder, it transforms the compact latent values back into the texture channels the renderer needs. Because most of the information is already distilled into the latent representation, the decoder network stays small, while still reconstructing high-quality texture data. There are options in the encoding process which control the complexity of the decoder network, and these are directly correlated to the quality that the compressor is able to acheive.

## Related topics

- [The Intel(R) TSNC workflow](./workflow.md)
- [Offline encoding](./offline_encoding.md)
- [Runtime decoding](./runtime_decoding.md)
- [Integrating Intel(R) TSNC into a HLSL shader](../shader_integration.md)
- [Intel(R) TSNC API reference](../../api/index.md)
- [Intel(R) TSNC tools](../../tools/index.md)
