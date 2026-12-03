[Intel(R) TSNC SDK Documentation](../index.md) > **Intel(R) TSNC** SDK glossary

# Intel(R) Texture Set Neural Compression (TSNC) glossary

### Texture Set Neural Compression (TSNC)



Intel TSNC is an SDK and runtime approach for representing texture sets as highly compressed latent texture data plus a neural decoder, aimed at real-time 3D applications.

### Texture Set



A group of related texture images that are compressed and reconstructed together, allowing correlations between textures or channels to be exploited.

### Neural Compression



A compression method that stores a learned representation, typically latent data plus neural-network weights, rather than storing only independently encoded pixels.

### Latent Representation



A compact intermediate representation learned during compression; TSNC stores it as one or more latent surfaces.

### Latent Surface



A texture-like storage surface containing latent values consumed by the decoder network during decompression.

### Texture Bundle



The central TSNC container holding latent surfaces, MLP network layers, activation metadata, value formats, and serialization state.

### Decoder Network



The neural network used at decompression time to reconstruct output texture values from latent inputs.

### MLP



Multi-layer perceptron; TSNC uses MLP layers with weights, biases, dimensions, value format, and activation function metadata.

### Network Layer



One layer of the TSNC MLP decoder, described by width, height, weights, biases, and value format.

### Weight



A trainable numeric parameter in an MLP layer, stored in FLOAT16 or FLOAT32 format.

### Bias



A trainable numeric offset applied by a neural-network layer.

### Activation Function



A nonlinear function applied inside the decoder network. TSNC documents ReLU, SiLU, and GELU.

### ReLU



Rectified Linear Unit activation function.

### SiLU



Sigmoid Linear Unit activation function.

### GELU



Gaussian Error Linear Unit activation function.

### Compression Context



Opaque TSNC compressor state created for a D3D12 device before compression work is submitted.

### Decompression Context



Opaque TSNC runtime state used to decode texture bundles on the CPU.

### BC1



Block Compression 1 texture format. TSNC uses 4 by 4 pixel blocks, 16 pixels per block, and 8 bytes per block.

### BC1 Block



A single compressed 4 by 4 pixel block represented by TsncBc1Block.

### Mip Level



A reduced-resolution texture level in a mip chain.

### Mip Chain



The ordered set of mip levels for a texture or latent surface.

### Mip Pyramid



The generated hierarchy of mip levels produced from image data.

### Recursive Mip Generation



Mip-generation mode where mip n samples from mip n-1.

### Direct From Base Mip Generation



Mip-generation mode where generated mips always sample from the base mip.

### Prefilter



Filtering operation used when resampling images for mip generation. TSNC supports point, bilinear, triangle, Gaussian, Lanczos2, Lanczos3, Kaiser, Toksvig, bicubic, and sharpen filters.

### Rectilinear Tile



A rectangular image or latent-surface region, often aligned to BC1 block boundaries for extraction.

### Block Alignment



Adjustment of a rectangle so its origin and extent are compatible with BC1 block boundaries.

### Pixel Format



Format describing source pixel channel storage, such as RGB8_UNORM or RGB32_FLOAT.

### Texture Format



Format describing latent surface storage, such as BC1 compressed or uncompressed.

### Value Format



Format used for numeric values in TSNC data. `TsncValueFormat` defines FLOAT16, FLOAT32, and UINT8.

### FLOAT16



16-bit floating-point storage, used to reduce memory footprint for network values.

### FLOAT32



32-bit IEEE-754 floating-point storage.

### UNORM



Unsigned normalized integer representation used by graphics pixel formats.

### Quality Preset



Predefined compressor quality setting: preview, low, medium, or high.

### PSNR



Peak Signal-to-Noise Ratio, a quality metric comparing reconstructed output against a reference.

### Serialization



Writing a texture bundle or supporting data to a memory buffer or binary file representation.

### Deserialization



Reading serialized data back into TSNC structures.

### Memory Buffer



TSNC utility abstraction for byte-addressed reading and writing with a current offset.

### Offset



Current byte position inside a memory buffer used for sequential reads or writes.

### Return Code



A TsncReturnCode status value indicating success or a specific failure condition.

### Null Pointer Error



Failure condition reported when a required pointer argument is NULL.

### Out Of Bounds Error



Failure condition reported when a numeric value or index exceeds an allowed range.

### Invalid Argument Error



Failure condition reported when a parameter value is unsupported or inconsistent.

### D3D12



Direct3D 12 device/API used by the compression path for GPU work.

### Synchronous Compression



Compression mode where the CPU waits for GPU work to complete and the texture bundle to be assembled.

### Thread Safe Decompression



Property documented for block and pixel decompression functions intended for parallel CPU use.

### Magic Number



Constant used to identify a TSNC binary file format.

### File Format Version



Version value used to identify the current TSNC file format revision.

### Handle



Opaque identifier value; TSNC_INVALID_HANDLE represents an invalid handle.

### DWORD



32-bit data unit used in several TSNC maximum-size constants.

### Epsilon



Small floating-point threshold value used by utility code.

### Bitcast



Reinterpretation of a value as another type with the same bit pattern.

### Bitfield Extraction



Extracting a range of bits from a packed integer value.

### Assert Callback



Application-provided or built-in function used to handle TSNC assertions.

### Debug Formatting

Printf-style formatting helper used by TSNC debug utilities.

### Encoder Tool

Command-line tool for compressing texture inputs into TSNC output.

### Decoder Tool

Command-line tool for decoding or inspecting TSNC encoded texture data.
