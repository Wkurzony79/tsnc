[Intel(R) TSNC SDK Documentation](../index.md) > [Intel(R) TSNC SDK programming guide](index.md) > What is Intel(R) Texture Set Neural Compression?

# What is Intel(R) Texture Set Neural Compression?

**Intel(R) Texture Set Neural Compression (TSNC)** tackles a familiar production problem: high-quality materials demand large amounts of texture data, and that data strains install size, patch size, IO bandwidth, streaming, video memory, and GPU memory bandwidth. Traditional block compression cuts theses costs, but it relies on fixed encodings and treats each texture as a single, isolated resource. **Intel(R) TSNC** takes a different path, instead attempting to exploit the relationships between maps in a single material, such as base color, surface normal, roughness, metalness, ambient occlusion, and emissive.

The **Intel(R) TSNC** SDK targets game engines, rendering systems, and content pipelines that describe surfaces with multiple related textures. Rather than compressing each map on its own, it encodes an entire material set into a compact learned representation, which the application decodes at runtime to recover the original data channels the renderer needs.

The SDK gives developers the components they need to compress textures into this learned form while at the same time preserving their perceptual quality. Compressed textures are sampled, decompressed, and filtered using GPU hardware acceleration, with the final decode handled in software by evaluating a small multi-layer perceptron (MLP). The result is a very high compression ratio, savings that persist in video memory, and full compatibility with the properties developers expect from hardware texture formats, including random access and hardware-accelerated filtering.

In summary, the **Intel(R) TSNC** is intended to:

- Be portable across almost all GPU hardware.
- Reduce the size of cooked/baked texture assets in application packages.
- Reduce texture streaming and IO bandwidth.
- Reduce resident material texture memory.
- Reduce pressure on GPU texture bandwidth.
- Preserve visual quality for real-time rendering.
- Select quality and compression trade-offs per asset, platform, or content class.

## When to use Intel(R) TSNC

**Intel(R) TSNC** is a good fit when:

- Materials contain several correlated high-resolution maps.
- Texture memory or streaming bandwidth is a major bottleneck.
- You have a GPU available to perform offline encoding in the asset pipeline.
- The renderer can support a **Intel(R) TSNC** material decode path. Either HLSL LinAlg (Shader model 6.10+) or the fallback path (Shader model 6.2+)

**Intel(R) TSNC** may be a poor fit when:

- Textures are not grouped into sets/bundles.
- Textures are already small or inexpensive.
- The target pass is heavily ALU-bound.
- Material channels are not strongly correlated.

## Why Intel(R) TSNC works

The design of **Intel(R) TSNC** trades a little compute for large savings in storage and bandwidth. Conventional block compression leans entirely on fixed-function decode hardware; TSNC pairs this same hardware texture sampling and filtering with lightweight neural inference. That balance suits modern graphics workloads, where memory footprint and bandwidth are often tighter than available compute.

## Relationship to conventional texture compression

**Intel(R) TSNC** does not need to replace *all* conventional texture compression. In many engines, **Intel(R) TSNC** is best treated as an additional compression option alongside BCn or other platform formats, using a hybrid content strategy:

- Use **Intel(R) TSNC** for large, correlated, high-value texture sets.
- Use conventional compressed textures for small maps, simple masks, lookup textures, or unsupported platforms.
- Select presets according to material importance and platform budgets.
- Keep fallback assets where you require them.

## In summary

**Intel(R) TSNC** is a cross-platform, learned texture-set compression product for real-time rendering. It encodes related material textures into compact latent data and reconstructs the required PBR channels at runtime. The product is designed to reduce storage, streaming, VRAM, and GPU memory bandwidth cost while preserving practical visual quality.

The main engineering trade-off provided by **Intel(R) TSNC** is the ability to save texture data movement and video memory at the cost of decoder compute and the burden of additional integration complexity.

## In this section

| Topic                                                | Description                                                                                 |
| ---------------------------------------------------- | ------------------------------------------------------------------------------------------- |
| [The Intel(R) TSNC workflow](./what/workflow.md)     | Describes the top-level **Intel(R) Texture Set Neural Compression** workflow.               |
| [Texture sets](./what/texture_sets.md)               | Describes what a texture set is in sthe context of **Intel(R) TSNC**.                       |
| [Offline encoding](./what/offline_encoding.md)       | Describes how to encoding a texture set using **Intel(R) TSNC**.                            |
| [Runtime decoding](./what/runtime_decoding.md)       | Describes the options available for decoding **Intel(R) TSNC** texture sets at runtime.     |
| [Integration options](./what/integration_options.md) | Describes the options available for integrating **Intel(R) TSNC** into your application.    |
| [Performance & memory](./what/performance.md)        | Describes the runtime performance cost and memory savings offered by **Intel(R) TSNC**.     |

## Related topics

- [Intel(R) TSNC API reference](../api/index.md) 
- [Intel(R) TSNC tools](../tools/index.md)
