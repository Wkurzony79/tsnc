[Intel(R) TSNC SDK Documentation](../index.md) > [Intel(R) TSNC SDK programming guide](index.md) > Frequently asked questions?

# Frequently asked questions

## Does **Intel(R) TSNC** only work on Intel(R) hardware?
No. **Intel(R) TSNC** will work on virtually any GPU hardware. We understand that it is not practical nor desireable to create separately compressed assets for different target hardware, and as such **Intel(R) TSNC** will work virtually anywhere that supports DirectX(R)12.

Moreover, the compressor component (which runs on GPU) will also run on virtually any DirectX(R)12 hardware.

## Does **Intel(R) TSNC** save video memory?
Yes, if you choose to keep textures neurally compressed all the way until they are sampled.

## Does **Intel(R) TSNC** make my applications download package and/or installation footprint smaller?
It depends on the source textures, selected quality preset, conventional texture
formats being replaced, and compression used by the application package. TSNC
data is already densely encoded, so a general-purpose lossless package compressor
usually reduces it less than it reduces uncompressed or BCn texture data.

In one test using three 4096x4096 textures, a conventional BC7/BC5/BC1 set was
40 MB. The equivalent measured TSNC files were 20 MB with the High preset and
10.63 MB with the Low preset. After applying either 7-Zip LZMA2 or Zstd, both
TSNC variants remained smaller than the packaged BCn set, although the margin
narrowed. These measurements demonstrate possible package savings, not a
universal ratio or an equal-quality comparison. Applications should measure
representative assets with their production quality targets and package
compressor. See [Performance & memory](what/performance.md#package-size-example)
for the test details.

## Does **Intel(R) TSNC** use generative AI to create textures?
No. **Intel(R) TSNC** is a method to make texture assets smaller, not to generate them. Artists retain full control of how textures are created and their appearance.

## Does **Intel(R) TSNC** use generative AI to create mip levels?
No. **Intel(R) TSNC** is a method to make texture assets smaller, not to generate them. Artists retain full control of how textures are created and their appearance.

## Does **Intel(R) TSNC** upscale textures?
No. There are no upscaling features included in **Intel(R) TSNC**.

## Does **Intel(R) TSNC** require Shader Model 6.10 & Linear Algebra as a minimum specification?
No. **Intel(R) TSNC** also includes a well-optimized fallback path that can run on virtually any DirectX(R)12 GPU. However, best performance is acheived on GPUs which have support for Shader Model 6.10, specifically Tier 1 of HLSL's Linear Algebra APIs.

## Are there any limitations on texture formats and size?
The **Intel(R) TSNC** SDK is designed to compress data which is sourced from a raw, uncompressed format. That said, it will accept images in BMP, JPG and PNG formats as an input. The **Intel(R) TSNC** compression API will also accept uncompressed floating point data as an input. The maximum supported size of any single image in the SDK is 16K x16K. This matches the maximum supported size of textures supported by DirectX(R)12. The latent surfaces produced by **Intel(R) TSNC** are always stored in BC1 format, where a 4x4 block is 64bits in size. The mip-levels for a given texture set may be present or not, depending on the user's preference, **Intel(R) TSNC** does not require a mip chain to be present. Currently the **Intel(R) TSNC** SDK does not support 3D volume textures or cubemaps. If these features are of interest please let us know.

An **Intel(R) TSNC** texture set contains between 6 and 12 source channels. These channels may be supplied by 2 to 12 images, with 1 to 4 interleaved channels in each image. The compressor packs the source channels into 2 to 4 RGB outputs for training and decoding. Regardless of the number of source channels, the compressor produces a latent surface pyramid containing 4 images with the specified downscale factors. Compression quality and ratio both depend on the number and correlation of channels in the set.

## Does **Intel(R) TSNC** require PyTorch, TensorFlow, etc?
No. The **Intel(R) TSNC** SDK has been built to remove any large software dependencies from it. Training uses a custom implementation of the Adam optimization algorithm in HLSL. The shaders are compiled to DXIL with the checked-in DirectX Shader Compiler and run in a conventional DirectX(R) 12 environment.

## What are the hardware requirements for performing **Intel(R) TSNC** compression?
Any DirectX(R)12-class GPU will be sufficient to perform neural texture compression with **Intel(R) TSNC**. The more powerful the GPU you have, the faster the compression is likely to be. The **Intel(R) TSNC** compression API and command line interface (CLI) tool also include a preview mode which can produce recognizable, but crude compression output very quickly.
