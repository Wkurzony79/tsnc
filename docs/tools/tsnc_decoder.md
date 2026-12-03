[Intel(R) TSNC SDK Documentation](../index.md) &gt; [Intel(R) Texture Set Neural Compression (TSNC) Tools](index.md) &gt; tsnc-decoder

# tsnc-decoder

`tsnc-decoder` is a command-line tool that reads a serialized TSNC texture bundle, reconstructs the decoded output images, and writes each decoded image and mip level to an output directory. Decoding can run on the CPU or through a Direct3D 12 compute dispatch on a selected GPU.

The GPU backend uses the TSNC HLSL FMA fallback implementation. Its DXIL permutations are embedded in the executable, so the decoder does not load shader source, DXIL files, or DXC runtime DLLs from its working directory.

## Syntax

```text
tsnc-decoder <input.tsnc> --output <folder> [options]
```

Short options are also supported by the command-line parser.
```text
tsnc-decoder <input.tsnc> -O <folder> [options]
```

## Positional arguments

| Argument | Description |
|---|---|
| `<input.tsnc>` | Path to the serialized TSNC texture bundle to decode. The tool treats the first command-line argument as the input file. |

## Options

| Long option | Short option | Argument | Repeatability | Description |
|---|---|---|---|---|
| `--silent` | `-S` | None | Once | Suppress the header and routine progress output during decoding. Errors and output mappings remain visible. |
| `--force` | `-f` | None | Once | Overwrite all existing output files without prompting. |
| `--backend` | `-BE` | `backend` | Once | Select `cpu` or `gpu` decoding. The default is `cpu`. |
| `--gpu-list` | `-GL` | None | Once | List compatible GPUs and their unique names, then exit. |
| `--gpu` | `-G` | `name` | Once | Select a GPU by a name reported by `--gpu-list`. The default is `gpu-0`. |
| `--output` | `-O` | `path` | Once | Output folder path to write decoded images to. |
| `--worker-threads` | `-WT` | `threads` | Once | Specify the number of CPU worker threads to use for decoding. The default is 1. |
| `--blocks` | `-B` | `blocks` | Once | Specify the number of BC1 blocks to process in a batch on a CPU worker thread. The default is 8. |
| `--format` | `-F` | `format` | Once | Specify the image format for decompressed output images. Valid values handled by the tool are `bmp`, `jpg`, `jpeg`, and `png`. The default is `bmp`. |
| `--jpg-quality` | `-Q` | `quality` | Once | Specify the quality level to use when writing JPEG images. Valid values are 0 through 100. The default is 100. |

## Required inputs

| Input | Description |
|---|---|
| `<input.tsnc>` | The encoded TSNC texture bundle to load and decode. |
| `--output <folder>` / `-O <folder>` | The output directory for decoded image files. The tool checks that this path exists as a directory or attempts to create it. |

## Output files

For each decoded output image and mip level, the tool writes a file using the following naming pattern:

```text
tsnc_output_<image_index>_mip_<mip_index>.<extension>
```

The extension is selected from the output format:

| Format option | Output extension | Notes |
|---|---|---|
| `bmp` | `.bmp` | Default output format. |
| `png` | `.png` | Writes PNG image data. |
| `jpg` or `jpeg` | `.jpg` | Uses the JPEG quality configured by `--jpg-quality` / `-Q`. |

## Progress and output

Operational feedback is written to standard error. Each mip has separate evaluation and writing task lines. Each line shows a spinner while active and is marked when that phase completes. After the writing phase completes, each successfully written target is printed as an indented output record.

When output is redirected, completed phases and written targets use stable `[ok]` records. Use `--silent` to suppress the banner and routine progress while retaining errors and file mappings.

## Examples

Decode a texture bundle to BMP images:

```text
tsnc_decoder material.tsnc --output decoded
```

Decode using PNG output:

```text
tsnc_decoder material.tsnc --output decoded --format png
```

Decode using four worker threads and larger block batches:

```text
tsnc_decoder material.tsnc --output decoded --worker-threads 4 --blocks 16
```

Decode to JPEG with a lower quality setting:

```text
tsnc_decoder material.tsnc --output decoded --format jpg --jpg-quality 85
```

Suppress the banner output:

```text
tsnc_decoder material.tsnc --silent --output decoded
```

List compatible GPUs and decode on a selected GPU:

```text
tsnc_decoder --gpu-list
tsnc_decoder material.tsnc --output decoded --backend gpu --gpu gpu-1
```

## Notes

- The input file must be a serialized TSNC texture bundle.
- `--gpu-list` is a list-and-exit operation and does not require an input or output path.
- The GPU backend uses Shader Model 6.2 FMA shaders rather than the LinAlg path. FLOAT16 network data is expanded to FLOAT32 during upload to avoid requiring native 16-bit shader operations.
- The decoder executable contains every supported depth, output-count, and activation-function DXIL permutation. No shader files or DXC DLLs need to accompany it at runtime.
- The output directory is required; if it does not exist, the tool attempts to create it.
- Before processing a mip, the tool prompts separately for each output file that already exists. Choose `Y` to overwrite that file, `N` to keep it and continue, or `A` to overwrite that file and every later collision across all remaining mips. Answers are case-insensitive; invalid answers prompt again, and closed input cancels the command. Use `--force` / `-f` to select overwrite-all without prompting.
- The decoder emits one image per decoded output image per mip level.
- The tool currently decodes all mip levels present in the bundle.
