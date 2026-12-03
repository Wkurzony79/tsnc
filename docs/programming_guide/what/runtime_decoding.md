[Intel(R) TSNC SDK Documentation](../index.md) > [Intel(R) TSNC SDK programming guide](index.md) > [What is Intel(R) Texture Set Neural Compression?](../what_is_tsnc.md) > Runtime decoding

# Runtime decoding

At runtime, **Intel(R) TSNC** swaps part of the normal texture sampling path for a decode step. Instead of reading finished material channels straight from memory, the renderer samples a compact latent payload and runs a small neural decoder to reconstruct those channels on the fly.

## Input data

A **Intel(R) TSNC** encoded asset can be considered as two logical parts.

<img src="../../media/tsnc_texture_decode.png" />


### Latent surfaces

The latent surfaces store the compact representation of the material. The latent surfaces are implementation data for the decoder. They are not intended to be viewed or used as authored material maps. The shape of the latent surface pyramid can be adjusted depending on the desired quality, and is where substantial gains in compression size can be acheived.

### Decoder data

The decoder data describes how to reconstruct the material channels from the latent payload. In practice, this includes network parameters for a small multi-layer perceptron (ML).

Together, the latent payload and decoder data replace some or all of the conventional texture maps for the material.

## Decoding in a shader

A conventional material reads each channel from its own texture:

```C
baseColor = sample(baseColorTexture, uv);
normal = sample(normalTexture, uv);
roughness = sample(roughnessTexture, uv);
metalness = sample(metalnessTexture, uv);
ao = sample(aoTexture, uv);
```
A TSNC material samples a latent payload and decodes every channel from it in a single step:

```C
latent0 = sample(latentTexture0, uv);
latent1 = sample(latentTexture1, uv);
latent2 = sample(latentTexture2, uv);
latent3 = sample(latentTexture3, uv);
TsncChannels channels = {latent0, latent1, latent2, latent3};
material = tsncDecode(channels, model); // MLP reconstructs channels

baseColor = material.baseColor;
normal = material.normal;
roughness = material.roughness;
metalness = material.metalness;
ao = material.ao;
```

### Two stages

Decoding happens in two complementary stages:

* Sample (hardware). The latent data is stored in BC1 textures, so standard GPU texture units fetch and filter it. You get hardware-accelerated sampling and interpolation for free, at low bandwidth.
* Decode (neural). A small multi-layer perceptron turns the filtered latent values into the final material channels the shader needs.

The decoder is written in HLSL and uses the Shader Model 6.10 Linear Algebra API, so it runs accelerated wherever the hardware and driver stack support it. The API maps the work to available matrix acceleration while the memory savings persist all the way into VRAM. Optimized fallback paths are also available for legacy hardware.

## Related topics

- [Texture sets](texture_sets.md)
- [Offline encoding](offline_encoding.md)
- [The Intel(R) TSNC workflow](./workflow.md)
- [Integrating Intel(R) TSNC into a HLSL shader](../shader_integration.md)
- [Intel(R) TSNC API reference](../../api/index.md)
- [Intel(R) TSNC tools](../../tools/index.md)
