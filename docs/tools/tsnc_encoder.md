[Intel(R) TSNC SDK Documentation](../index.md) &gt; [Intel(R) Texture Set Neural Compression (TSNC) Tools](index.md) &gt; tsnc-encoder

# tsnc-encoder

`tsnc-encoder` is a command-line tool that loads R, RG, or RGB image data, compresses 6 to 12 aggregate channels with the TSNC compressor, serializes the resulting texture bundle, and writes the encoded bundle to an output file. RGBA inputs are converted to RGB during loading.

The tool can optionally generate a mip-map chain before compression and can optionally print a quality metric by decompressing the encoded result and calculating PSNR against the input reference.

## Syntax

```text
tsnc-encoder --input <path> [--input <path> ...] --output <path> [options]
```

Supply precomputed mip levels by identifying the zero-based input index and mip
level. Mip level 0 is the corresponding `--input` image.

```text
tsnc-encoder --input <path> --input-mip <input-index> <mip-level> <path> [options]
```

Short options are also supported by the command-line parser.

```text
tsnc-encoder -I <path> [-I <path> ...] -O <path> [options]
```

List the GPUs that can run the encoder without supplying input or output paths:

```text
tsnc-encoder --gpu-list
```

## Options

| Long option | Short option | Argument | Repeatability | Description |
|---|---|---|---|---|
| `--force` | `-f` | None | Once | Overwrite existing output files without prompting. |
| `--silent` | `-S` | None | Once | Suppress the header and routine progress output during encoding. Errors and output mappings remain visible. |
| `--gpu-list` | `-GL` | None | Once | List compatible GPUs and their unique names, then exit. |
| `--gpu` | `-G` | `name` | Once | Select a GPU by a name reported by `--gpu-list`. The default is `gpu-0`. |
| `--output` | `-O` | `path` | Once | Output file to write encoded TSNC file to |
| `--input` | `-I` | `path` | Repeatable | Input file including an image to compress |
| `--input-mip` | `-IM` | `input index mip level path` | Repeatable | Add a precomputed mip level to a zero-based input index. Mip level 0 is supplied by `--input`. |
| `--quality` | `-Q` | `preset` | Once | The quality preset to use for hyperparameters during compression. Valid values are `preview`, `low`, `medium`, or `high`. The default is `high`. |
| `--depth` | `-D` | `depth` | Once | The depth of the MLP. Valid values are `16`, `32`, and `64`. The default `high` preset uses `32`. Overrides the selected quality preset. |
| `--window` | `-W` | `pixels` | Once | The size of the compression window. Valid values are in the range [1..n]. The default `high` preset uses `512`. Overrides the selected quality preset. |
| `--iterations` | `-IT` | `iterations` | Once | The number of training steps to perform. Valid values are in the range [1..n]. The default `high` preset uses `10,000`. Overrides the selected quality preset. |
| `--activation` | `-A` | `activation` | Once | The activation function to use. Valid values are `RELU`, `SILU`, and `GELU`, matched case-insensitively. The default `high` preset uses `SILU`. Overrides the selected quality preset. |
| `--mlp-learn` | `-ML` | `learning rate` | Once | The learning rate to use for the MLP. Valid values are in the range (0..n]. The default `high` preset uses `0.01`. Overrides the selected quality preset. |
| `--latent-learn` | `-LL` | `learning rate` | Once | The learning rate to use for latent values. Valid values are in the range (0..n]. The default `high` preset uses `0.1`. Overrides the selected quality preset. |
| `--factor` | `-F` | `factor factor factor factor` | Once | The four downscale factors to apply for latent surfaces. The default `high` preset uses `1`, `1`, `2`, `2`. Overrides the selected quality preset. |
| `--generate-mip-chain` | `-GMC` | None | Once | Generate a mip-map chain for the input images. |
| `--mip-chain-prefilter` | `-MCP` | `prefilter` | Once | Set the prefilter for mip-chain generation. Valid values handled by the tool are `point`, `bilinear`, `triangle`, and `gaussian`. The default is 'gaussian'. |
| `--mip-prefilter-progressive` | `-MPP` | None | Once | Generate each mip from the preceding mip. This is the default and is mutually exclusive with `--mip-prefilter-base`. |
| `--mip-prefilter-base` | `-MPB` | None | Once | Generate every mip directly from mip 0. Mutually exclusive with `--mip-prefilter-progressive`. |
| `--quality-metrics` | `-QM` | None | Once | Generate quality metrics for compressed images against the input reference. |
| `--dump-generated-mips` | `-DM` | `path` | Once | Write generated mip levels to the specified directory. Requires `--generate-mip-chain`. |
| `--format` | `-FM` | `format` | Once | Select `bmp`, `png`, `jpg`, or `jpeg` for generated mip files. The default is `bmp`. |
| `--jpg-quality` | `-JQ` | `quality` | Once | Set generated JPEG quality from 0 through 100. The default is 100. |

## Required inputs

| Input | Description |
|---|---|
| `--input <path>` / `-I <path>` | Supplies an image to compress. Repeat for 2 to 12 images containing 6 to 12 channels in total after RGBA inputs are converted to RGB. |
| `--output <path>` / `-O <path>` | Specifies the output file that receives the serialized TSNC texture bundle. |

## GPU selection

Run `tsnc-encoder --gpu-list` to list the physical GPUs that can create the Direct3D 12 feature-level 12.0 device required by the encoder. Software adapters such as WARP and adapters that do not meet that requirement are omitted. Each entry includes a unique name, the DXGI description, vendor and device IDs, adapter LUID, dedicated video memory, and shared system memory.

```text
Compatible GPUs:
gpu-0
	Description: Intel(R) Graphics
	Vendor ID: 0x8086
	Device ID: 0x7d45
	Adapter LUID: 0x0000000000031475
	Dedicated video memory: 128 MiB
	Shared system memory: 16317 MiB
```

Pass the reported name to `--gpu` to run compression and training on that device:

```text
tsnc-encoder --input albedo.png --input normal.png --input arm.png --output material.tsnc --gpu gpu-0
```

GPU names are assigned contiguously in the current DXGI adapter order after incompatible adapters are filtered out. Run `--gpu-list` again after hardware or driver changes instead of assuming a previously reported name still identifies the same device. If `--gpu` is omitted, the encoder selects `gpu-0`, preserving the default first-compatible-GPU behavior.

`--gpu-list` is a list-and-exit operation and does not require input or output paths. Other valid options supplied with it are ignored with a warning. Unknown options and syntactically invalid arguments still produce the normal command-line error.

## Compression controls

The encoder starts from a quality preset and then applies any explicit command-line overrides. Supported preset values are `preview`, `low`, `medium`, and `high`. If `--quality` / `-Q` is omitted, the encoder uses `high`.

Each preset supplies the following default compression parameters:

| Preset | `--depth` | `--window` | `--iterations` | `--activation` | `--mlp-learn` | `--latent-learn` | `--factor` |
|---|---:|---:|---:|---|---:|---:|---|
| `preview` | 16 | 512 | 100 | `RELU` | 0.01 | 0.1 | `1 2 4 8` |
| `low` | 16 | 512 | 10000 | `RELU` | 0.01 | 0.1 | `1 2 4 8` |
| `medium` | 32 | 512 | 10000 | `SILU` | 0.01 | 0.1 | `1 1 2 4` |
| `high` (default) | 32 | 512 | 10000 | `SILU` | 0.01 | 0.1 | `1 1 2 2` |

The compression control options override the corresponding preset values.

## Mip-chain generation

Use `--generate-mip-chain` / `-GMC` to generate a mip-map chain for each input image before compression. The default prefilter is `gaussian`. Use `--mip-chain-prefilter` / `-MCP` to select a prefilter. The tool handles `point`, `bilinear`, `triangle`, and `gaussian`.

Mip generation is progressive by default: each level is filtered from the preceding mip. Use `--mip-prefilter-progressive` / `-MPP` to select that behavior explicitly, or use `--mip-prefilter-base` / `-MPB` to filter every generated level directly from mip 0. The two options are mutually exclusive; supplying both is an error.

Use `--dump-generated-mips <path>` / `-DM <path>` to write those generated levels as image files. The tool names them `tsnc_generated_mip_<input_index>_mip_<mip_index>.<extension>`.

## Precomputed mip chains

Use `--input-mip <input-index> <mip-level> <path>` / `-IM` to supply mip
levels generated by an asset pipeline. Input indexes are zero-based and follow
the order of the repeatable `--input` options. Mip level 0 always comes from
`--input`, so explicit mip levels begin at 1. The indexed options may appear
before or after the corresponding `--input` options.

Each input must supply a contiguous range of levels beginning with mip 1. A
partial chain is valid, but every input image in the texture set must have the
same number of levels. Each level must have the dimensions obtained by halving
the preceding level, clamped to 1 in each dimension, and must retain the channel
layout of its own mip-0 image. All input images must still have matching base
dimensions.

Four-channel mip levels are converted to RGB before channel-layout validation,
so RGB and RGBA files may be mixed within one supplied mip chain.

The encoder packs the supplied levels consecutively from largest to smallest,
matching the `TsncCompressTexture` input layout. `--input-mip` and
`--generate-mip-chain` are mutually exclusive.

## Progress and output

Operational feedback is written to standard error. In an interactive console, active work uses a braille spinner, mip generation and network training use progress bars, and completed or failed tasks are marked accordingly. Training progress includes completed iterations and an estimated time remaining.

The final bundle write is shown as one task that is marked complete after the file is written. Generated mip files are marked as they are written when `--dump-generated-mips` is enabled. When standard error is redirected, animation is omitted and each completed or failed task is written once as a stable log record.

Result mappings such as `input.png -> output.tsnc` remain on standard output. Use `--silent` to suppress the banner and routine progress while retaining errors and result mappings.

## Quality metrics

Use `--quality-metrics` / `-QM` to request a quality metric after compression. The tool shows a spinner while it decompresses mip level 0 and computes PSNR for each input texture, then replaces the spinner with a completed compression result and the measured PSNR.

## Examples

Compress multiple images:

```text
tsnc-encoder --input albedo.png --input normal.png --output material.tsnc
```

List compatible GPUs and select one for training:

```text
tsnc-encoder --gpu-list
tsnc-encoder --input albedo.png --input normal.png --input arm.png --output material.tsnc --gpu gpu-1
```

Compress with explicit training controls:

```text
tsnc-encoder --input albedo.png --input normal.png --output material.tsnc --output albedo.tsnc --quality medium --depth 32 --iterations 10000 --activation RELU
```

Generate mip chains directly from mip 0 using the Gaussian prefilter and print quality metrics:

```text
tsnc-encoder --input albedo.png --input normal.png --output material.tsnc --generate-mip-chain --mip-chain-prefilter gaussian --mip-prefilter-base --quality-metrics
```

Compress two externally generated, three-level mip chains:

```text
tsnc-encoder --input albedo-mip0.png --input normal-mip0.png --input-mip 0 1 albedo-mip1.png --input-mip 0 2 albedo-mip2.png --input-mip 1 1 normal-mip1.png --input-mip 1 2 normal-mip2.png --output material.tsnc
```

## Notes

- The tool creates a D3D12 device and uses GPU-backed TSNC compression.
- R, RG, and RGB input images retain their native channels. Four-channel images are converted to RGB by discarding alpha without compositing or premultiplication. Source channels are packed into RGB outputs in command-line order.
- All inputs must have matching dimensions and mip counts.
- Supplied mip chains may be partial but cannot contain skipped levels.
- Toksvig mip filtering is available for RGB inputs, including RGBA files converted to RGB during loading; selecting it for R or RG data returns an invalid-argument error.
- The output is a serialized TSNC texture bundle.
- If the output bundle or any generated mip file already exists, the tool lists every collision and asks once for confirmation before writing any output. Use `--force` / `-f` to overwrite without prompting.