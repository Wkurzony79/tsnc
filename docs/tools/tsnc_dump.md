[Intel(R) TSNC SDK Documentation](../index.md) &gt; [Intel(R) Texture Set Neural Compression (TSNC) Tools](index.md) &gt; tsnc-dump

# tsnc-dump

`tsnc-dump` is a command-line tool that reads a serialized TSNC texture bundle, and dumps the contents to the command line and (optionally to disk).

The tool uses the TSNC texture bundle API, and can write latent space images as BMP, PNG, or JPEG files.

## Syntax

```text
tsnc-dump <input.tsnc> --output <folder> [options]
```

Short options are also supported by the command-line parser.
```text
tsnc-dump <input.tsnc> -O <folder> [options]
```

## Positional arguments

| Argument | Description |
|---|---|
| `<input.tsnc>` | Path to the serialized TSNC texture bundle to dump. The tool treats the first command-line argument as the input file. |

## Options

| Long option | Short option | Argument | Repeatability | Description |
|---|---|---|---|---|
| `--silent` | `-S` | None | Once | Suppress the header and routine progress output. Errors and dumped metadata remain visible. |
| `--force` | `-f` | None | Once | Overwrite existing output files without prompting. |
| `--output` | `-O` | `path` | Once | Output folder path to write decoded images to. |
| `--format` | `-F` | `format` | Once | Specify the image format for dumped latent images. Valid values handled by the tool are `bmp`, `jpg`, `jpeg`, and `png`. The default is `bmp`. |
| `--jpg-quality` | `-Q` | `quality` | Once | Specify the quality level to use when writing JPEG images. Valid values are 0 through 100. The default is 100. |

## Required inputs

| Input | Description |
|---|---|
| `<input.tsnc>` | The encoded TSNC texture bundle to load and dump. |
| `--output <folder>` / `-O <folder>` | The output directory for dumped latent image files. The tool checks that this path exists as a directory or attempts to create it. |

## Output files

For each dumped latent image and mip level, the tool writes a file using the following naming pattern:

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

Bundle metadata, weights, biases, and latent data remain on standard output so they can be redirected or parsed independently. Operational feedback is written to standard error.

Use `--silent` to suppress the banner and routine progress without suppressing errors or standard-output metadata.

## Examples

Dump a texture bundle to BMP images:

```text
tsnc-dump material.tsnc --output myfolder
```

Dump using PNG output:

```text
tsnc-dump material.tsnc --output myfolder --format png
```

Dump to JPEG with a lower quality setting:

```text
tsnc-dump material.tsnc --output myfolder --format jpg --jpg-quality 85
```

Suppress the banner output:

```text
tsnc-dump material.tsnc --silent --output myfolder
```

## Notes

- The input file must be a serialized TSNC texture bundle.
- The output directory is required; if it does not exist, the tool attempts to create it.
- The dump emits one image per decoded output image per mip level, if requested.
- The tool currently dumps all mip levels present in the bundle.
- If any output files already exist, the tool lists them and asks once for confirmation before dumping. Use `--force` / `-f` to overwrite without prompting.