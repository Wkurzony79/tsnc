#pragma once

#include <host/tsnc_compress/tsnc_compress.h>
#include <host/tsnc_shared/tsnc_texture.h>

typedef struct EncoderInputPathSet
{
    const char* paths[TSNC_COMPRESSION_MAX_INPUT_IMAGES][TSNC_TEXTURE_MAX_MIP_LEVELS];
    uint32_t    inputCount;
} EncoderInputPathSet;

TsncReturnCode encoderInputAddBasePath(EncoderInputPathSet* pathSet, const char* path, char* errorMessage, size_t errorMessageCapacity);
TsncReturnCode encoderInputAddMipPath(EncoderInputPathSet* pathSet, int32_t inputIndex, int32_t mipLevel, const char* path, char* errorMessage, size_t errorMessageCapacity);
bool           encoderInputHasMipPaths(const EncoderInputPathSet* pathSet);
uint32_t       encoderInputGetMipCount(const EncoderInputPathSet* pathSet, uint32_t inputIndex);
int32_t        encoderInputGetDesiredImageChannelCount(const char* path);
bool           encoderInputDimensionsAreSupported(int32_t width, int32_t height);
TsncReturnCode encoderInputValidatePathSet(const EncoderInputPathSet* pathSet, bool generateMipChain, char* errorMessage, size_t errorMessageCapacity);
TsncReturnCode encoderInputLoadTextureCollection(const EncoderInputPathSet* pathSet, TsncCompressTextureCollection* outTextures, uint32_t* outTotalChannelCount, char* errorMessage, size_t errorMessageCapacity);
void encoderInputReleaseTextureCollection(TsncCompressTextureCollection* textures);