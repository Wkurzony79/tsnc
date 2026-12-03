[Intel(R) TSNC SDK Documentation](../index.md) > [Intel(R) TSNC SDK programming guide](index.md) > [What is Intel(R) Texture Set Neural Compression?](../what_is_tsnc.md) > Offline encoding

# Offline encoding

The **Intel® TSNC** SDK is a complete toolkit for compressing assets during development and decompressing them efficiently at runtime. It splits into two areas: development-time tools that prepare compressed content, and in-application APIs that let applications consume it efficiently.

On the development side, the **Intel® TSNC** Compression API is a C/C++ library that compresses image assets into the `TSNC` format from within applications or build pipelines. Compression runs on DirectX®12 compute shaders, so the GPU accelerates the workload during asset preparation. For command-line workflows, the **Intel® TSNC** Compressor CLI exposes the same functionality as a standalone executable. Together, these components drop into content creation pipelines, automated build systems, and asset processing tools.

<img src="../../media/dark/tsnc_encoder.png" />

To simplify asset validation and testing, the SDK also provides an **Intel® TSNC Decompressor CLI**. This command-line utility can be used to inspect, verify, and decompress TSNC-compressed assets outside of a host application. The SDK further includes comprehensive **documentation** that describes the APIs, workflows, supported formats, and integration requirements, as well as **sample applications** that demonstrate practical usage patterns and serve as reference implementations.

## Compressing your first texture set

### Before you begin

To begin encoding a texture set, you will require the uncompressed artist-authored image assets for at least the highest mip-level you wish to include. Armed with this, you can then use the **Intel(R) TSNC** SDK to create a texture set.

To get started, we're going to use the Intel(R) TSNC command line tool `tsnc-encoder` to create our first texture set.

Make sure the following are in place:

- `tsnc-encoder` is built and available on your `PATH`.
- A D3D12-capable GPU and driver are present. The encoder creates a D3D12 device and runs GPU-backed compression.
- Your source images are ready.

### Step 1: Gather your texture set

A texture set is a collection of images that describe the same material, for example albedo, normal, and roughness. Collect between 6 and 12 channels after import across R, RG, and RGB images. The encoder also accepts RGBA files, but imports them as RGB by discarding alpha without compositing or premultiplication. Every image is supplied with its own `--input` option.

### Step 2: Run a basic compression

Pass each source image with `--input` (repeatable) and choose an output file with `--output`. This is the minimum required to produce a `.tsnc` file:

```
tsnc-encoder --input albedo.png --input normal.png --input arm.png --output material.tsnc
```

This runs with the default `high` quality preset. When it finishes, `material.tsnc` contains the serialized TSNC texture bundle for the whole set.

Short options work too:

```
tsnc-encoder -I albedo.png -I normal.png -I arm.png -O material.tsnc
```

### Step 3: Choose a quality preset

The encoder starts from a quality preset and then applies any overrides you pass. Pick a preset with `--quality` / `-Q`:

| Preset | Use it when |
| --- | --- |
| `preview` | You want the fastest result to check the pipeline works. |
| `low` | Speed matters more than fidelity. |
| `medium` | Balanced fidelity and encode time. |
| `high` | Best fidelity. This is the default. |

Example:

```
tsnc-encoder --input albedo.png --input normal.png --output material.tsnc --quality medium
```

### Step 4: Generate mip-maps (optional)

If your renderer needs a mip chain, generate one before compression with `--generate-mip-chain` / `-GMC`. Select a prefilter with `--mip-chain-prefilter` / `-MCP`. Valid prefilters are `point`, `bilinear`, `triangle`, and `gaussian`. The default is `gaussian`:

```
tsnc-encoder --input albedo.png --input normal.png --output material.tsnc --generate-mip-chain --mip-chain-prefilter gaussian
```

### Step 5: Tune training controls (optional)

Any of these override the selected preset. Start with the defaults and change one at a time.

| Control | Option | Default | Notes |
| --- | --- | --- | --- |
| Depth | `--depth` / `-D` | 32 | MLP depth. Valid values are 8, 16, 32, 64. |
| Window | `--window` / `-W` | 512 | Compression window in pixels, range [1..n]. |
| Iterations | `--iterations` | 10000 | Training steps, range [1..n]. |
| Activation | `--activation` / `-A` | RELU | RELU, SILU, or GELU (case-insensitive). |
| MLP learning rate | `--mlp-learn` / `-ML` | 0.001 | Range (0..n]. |
| Latent learning rate | `--latent-learn` / `-LL` | 0.001 | Range (0..n]. |
| Downscale factors | `--factor` / `-F` | 1 1 2 2 | Four integer factors for the latent surfaces. |

Full example with explicit training controls:

```
tsnc-encoder --input albedo.png --input normal.png --output material.tsnc --quality medium --depth 32 --iterations 10000 --activation RELU
```

### Step 6: Confirm your output

When the run completes you have a single `.tsnc` file containing the serialized texture bundle for your set. If the fidelity is not good enough, raise the quality preset or increase iterations and encode again.

### Visual quality considerations

**Intel(R) TSNC** is a lossy compression product. The decoded output is an approximation of the source material textures. Applications should evaluate visual quality in the final rendered context, not only by inspecting decoded texture maps.

Recommended validation areas include:

- Lit material appearance under representative lighting.
- Normal-map stability and specular response.
- Roughness and metalness accuracy.
- Packed mask channel correctness.
- Mip transitions.
- Minification and anisotropic sampling behavior.
- Temporal stability with camera motion.
- Interaction with TAA, upscaling, denoising, or other temporal filters.
- Close-up views of hero assets.
- Distant views where aggressive compression may be acceptable.

A material can appear acceptable in a flat texture comparison but produce visible artifacts after BRDF evaluation. For this reason, in-engine review is an important part of **Intel(R) TSNC** adoption.



## Taking it further
The **Intel(R) TSNC SDK** comes with an API to perform compression, please refer to the [documentation](../asset_integration.md) for more details on how to integrate **Intel(R) TSNC** into your asset pipeline.

## Related topics

- [Texture sets](texture_sets.md)
- [tsnc-encoder CLI tool](./../../tools/tsnc_encoder.md)
- [Integrating Intel(R) TSNC into your asset pipeline](../asset_integration.md)
- [The Intel(R) TSNC workflow](./workflow.md)
- [Runtime decoding](./runtime_decoding.md)
- [Integrating Intel(R) TSNC into a HLSL shader](../shader_integration.md)
- [Intel(R) TSNC API reference](../../api/index.md)
- [Intel(R) TSNC tools](../../tools/index.md)
