[Intel(R) TSNC SDK Documentation](../index.md) &gt; [Intel(R) TSNC SDK programming guide](index.md) &gt; Resumable compression sessions

# Resumable compression sessions

The optional compression-session API supports bounded training work, intermediate bundles, optimizer telemetry, pausing between chunks, and cancellation. Include `host/tsnc_compress/tsnc_compress_session.h` explicitly. The default aggregate header does not expose this API.

## Lifecycle

Use the session entry points in this order:

1. Create a normal compression context.
2. Begin a session with compression parameters, input textures, and a telemetry mode.
3. Run one or more bounded iteration chunks.
4. At a completed chunk boundary, optionally read telemetry or create an intermediate bundle.
5. Finish after all requested iterations, or cancel the session.
6. Destroy the compression context.

The run-iterations call submits its chunk and waits for completion. This establishes a safe checkpoint boundary. Pausing does not require another API call: stop submitting chunks while the session remains ready.

Pass `TSNC_COMPRESS_SESSION_TELEMETRY_DISABLED` when the application only needs `TsncCompressSessionStatus`, intermediate bundles, or the final bundle. Pass `TSNC_COMPRESS_SESSION_TELEMETRY_ENABLED` when optimizer telemetry will be queried. The mode is fixed for the lifetime of the session.

Submitted DirectX(R) 12 work cannot be recalled. Choose a small chunk size when low pause or cancellation latency matters. The chunk size does not need to match preview cadence; an application can run several small chunks before creating a preview.

## Intermediate bundles

The checkpoint entry point creates a valid texture bundle without releasing training resources. The caller supplies bundle-data storage using the same size query as normal compression. Training can resume after the checkpoint is assembled.

Finish requires every configured iteration to be complete. It creates the final bundle and releases resources owned by the session. Cancel releases those resources without producing an implicit bundle.

## Optimizer telemetry

Telemetry is opt-in because it allocates an optimizer snapshot readback buffer and records GPU copies at iteration-chunk boundaries. Disabling telemetry does not affect iteration status, checkpoint creation, final bundle creation, or compression output.

The telemetry layout query returns stable packed ranges for:

- Every MLP layer's input-major weights and biases.
- Every latent surface and mip.
- Per-texel interpolation parameters and per-block endpoint parameters.

At the final iteration of each submitted chunk, the implementation copies optimizer tensors after backward propagation and before Adam updates them. The telemetry read call derives and returns the post-update value, consumed gradient, updated moments, and signed delta. The normal optimizer shader is unchanged.

The telemetry read returns one complete checkpoint. Applications own any retained history and should account for its size. For long training runs, stream checkpoints to disk instead of retaining every value in memory.

`tsncCompressSessionGetTelemetryLayout` and `tsncCompressSessionReadTelemetry` return `TSNC_ERROR_NOT_INITIALIZED` for a session begun with telemetry disabled.

## Threading and ownership

A compression context is single-session and should be owned by one worker thread. Session status queries are not cross-thread synchronization primitives. Publish copied status, bundles, previews, and telemetry to other threads using application-owned synchronization.

Input image memory only needs to remain valid until session begin returns. Intermediate and final texture bundles refer to caller-owned bundle-data storage, which must remain alive while those bundles are used.

The existing synchronous and asynchronous compression entry points remain available and do not require the session header.
