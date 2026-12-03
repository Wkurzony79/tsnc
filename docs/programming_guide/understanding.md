[Intel(R) TSNC SDK Documentation](../index.md) > [Intel(R) TSNC SDK programming guide](index.md) > Understanding Intel(R) TSNC?

# Understanding Intel(R) Texture Set Neural Compression (TSNC)

## SDK architecture

The **Intel® TSNC** SDK provides a complete toolkit for compressing assets during development and efficiently decompressing them within applications at runtime. The SDK is organized into two primary areas: **development-time tools**, which prepare compressed content, and **in-application APIs**, which allow applications to consume that content efficiently.

At development time, the SDK includes the **Intel® TSNC Compression API**, a C/C++ library that enables applications and build pipelines to compress image assets into the TSNC format. Compression is performed using **DirectX 12 compute shaders**, allowing the workload to be accelerated by the GPU during asset preparation. For users who prefer command-line workflows, the SDK also includes the **Intel® TSNC Compressor CLI**, which exposes the same functionality through a standalone executable. Together, these components are intended to be integrated into content creation pipelines, automated build systems, and asset processing tools.

To simplify asset validation and testing, the SDK also provides an **Intel® TSNC Decompressor CLI**. This command-line utility can be used to inspect, verify, and decompress TSNC-compressed assets outside of a host application. The SDK further includes comprehensive **documentation** that describes the APIs, workflows, supported formats, and integration requirements, as well as **sample applications** that demonstrate practical usage patterns and serve as reference implementations.

At runtime, applications can access compressed assets through the **Intel® TSNC Decompression API**. This C/C++ library performs decompression on the CPU and is designed for straightforward integration into existing native applications and engines. The runtime API provides a simple programming interface for loading TSNC data and recovering the original image representation when CPU-side access is required.

For GPU-based workflows, the SDK also includes the **Intel® TSNC Decompression HLSL API**. This component provides shader-accessible decompression functionality implemented in HLSL, enabling applications to decompress TSNC data directly within graphics or compute pipelines. This approach is particularly useful when compressed assets are consumed by GPU workloads, minimizing data transfers and allowing decompression to occur where the data is ultimately processed.

The overall architecture is designed to separate asset preparation from asset consumption. Compression is performed during development using the Compression API or CLI tools, while applications use either the CPU-based Decompression API or the GPU-oriented HLSL API depending on their runtime requirements. Supporting documentation, sample applications, and open-source licensing complete the package, making the SDK suitable for integration into a wide range of graphics, visualization, and content processing workflows.

## Related topics

- [The Intel(R) TSNC workflow](./what/workflow.md)
- [Offline encoding](./what/offline_encoding.md)
- [Intel(R) TSNC API reference](../api/index.md)
- [Intel(R) TSNC tools](../tools/index.md)
