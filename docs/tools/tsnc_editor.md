[Intel(R) TSNC SDK Documentation](../index.md) &gt; [Intel(R) Texture Set Neural Compression (TSNC) Tools](index.md) &gt; tsnc-editor

# tsnc-editor

`tsnc-editor` is a native Windows application for creating and inspecting TSNC texture sets. It uses DirectX(R) 12 for rendering and Dear ImGui for its dockable user interface.

On first launch, texture-set and compression controls are stacked on the left, the preview occupies the center, and the model inspector and training diagnostics are stacked on the right. Subsequent launches preserve user changes to the dock layout.

## Image compression

Add image paths through **File > Add image path**, or drag files onto the application window. The editor retains its focused workflow of three or four RGB images per texture set even though the lower-level compression API accepts flexible source channel layouts. Inputs must have matching dimensions and dimensions divisible by four.

The image loader accepts formats supported by stb_image, including PNG, JPEG, BMP, TGA, HDR, PSD, GIF, PIC, PNM, PPM, and PGM. Images are converted to three-channel data before compression, matching `tsnc-encoder`.

The **Texture Set** table shows each input's name, width, height, source channel count, mip count, and compression representation. Use the arrow controls to change input order before compression; BC comparison selections move with their textures. Loaded bundles expose corresponding output dimensions, channels, mip count, and network format.

The **Compression** panel exposes:

- Preview, low, medium, and high quality presets.
- MLP depth, training-window size, and iteration count.
- ReLU, SiLU, and GELU activation functions.
- MLP and latent learning rates.
- Four latent downscale factors.
- Checkpoint cadence.
- Optional automatic intermediate preview checkpoints.
- Independent MLP-history and latent-history collection switches.
- A footprint comparison between the requested TSNC payload and independently selectable Raw RGBA8, BC1, BC2, BC3, BC4, BC5, BC6H, or BC7 storage for each input.

The footprint view uses stacked horizontal bars. Input segments represent source textures, while TSNC segments represent the four requested latent surfaces and the serialized FP16 MLP payload. It reports latent dimensions, byte totals, the resulting compression ratio, and the latest serialized bundle size when available.

Compression runs on a worker thread. Use **Pause**, **Resume**, **Step**, **Checkpoint**, and **Cancel** without blocking the editor. **Step** runs exactly one iteration and records a checkpoint while remaining paused. Cancellation takes effect at the next completed iteration chunk.

Starting or restarting compression clears the previous reconstructed output, error, latent, and graph views before new checkpoints arrive. Disabling automatic preview checkpoints does not disable history collection or explicit **Step** and **Checkpoint** actions.

Use **Clear history** to release the temporary telemetry cache after training. During active training, clearing replaces the cache with an empty archive so later checkpoints continue recording.

## Live preview

At each checkpoint, the editor creates a valid intermediate texture bundle and reconstructs its output images. The preview provides:

- Image and output-mip selection.
- Input, output, and reconstruction-error sources in one viewport.
- Optional split comparison with an independent source selector for each side.
- A divider that can be dragged directly in the viewport.
- Input-versus-output PSNR when both are available.

Unavailable sources are disabled. For example, a standalone `.tsnc` bundle has no source input or error image, and input/error are unavailable for output mips above mip zero. The viewport supports mouse-wheel zoom and middle-button panning.

Use **File > Save texture set path** to serialize the latest intermediate or completed bundle. The editor writes through a temporary file and replaces the destination after a successful write.

## Model inspection

The **Model Inspector** presents the three-layer MLP and each latent surface. Both visualizers use the remaining panel area to make neurons and texels easier to select.

Selecting an MLP neuron exposes its bias and incoming connections. Training diagnostics support:

- One exact incoming edge or the neuron bias.
- Mean values across all incoming parameters.
- One graph series for every incoming parameter.

For latent surfaces, select a surface and mip, then click a texel. A square marks the selected texel. The component selector can inspect the texel interpolation parameter or one of the six BC1 endpoint components.

Switch the model visualization to **Stability** to highlight parameters whose values remained stable over the selected checkpoint window. Stable MLP parameters and neurons are highlighted in the network view. Stable interpolation parameters are highlighted per texel, while stable endpoint parameters highlight their associated BC1 blocks. The stable-window slider controls how many recent checkpoints constitute a long period.

## Training diagnostics

Each history checkpoint records the enabled MLP and/or latent trainable scalars:

- Value after the optimizer update.
- Gradient consumed by the update.
- Adam first moment.
- Adam second moment.
- Signed delta applied to the value.

History is streamed to a temporary C file rather than retained entirely in memory. Disabling either category omits that range from the file; disabling both avoids creating a history file. The compression panel reports an estimated history size before training. Increasing checkpoint frequency increases GPU readback cost and temporary storage usage.

Stable portions of diagnostic curves are highlighted using the same checkpoint-window setting as the model inspector.

The temporary history is deleted when the editor document closes. It is not embedded in the `.tsnc` format.

## Browsing existing bundles

Use **File > Open texture set path** or drag a `.tsnc` file onto the window. A modal remains visible while the editor reconstructs outputs on a worker thread. The stored MLP and latent data become available when decoding completes.

Existing `.tsnc` files do not contain optimizer history. The diagnostics panel explicitly reports that training history is unavailable while browsing one.

## Runtime requirements

`tsnc-editor` requires Windows, DirectX(R) 12, and the DirectX(R) 12 Agility SDK runtime copied beside the executable during the build. Dear ImGui is built from the pinned `external/imgui` submodule.
