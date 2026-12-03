// Copyright (C) 2026 Intel Corporation

// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files (the "Software"),
// to deal in the Software without restriction, including without limitation
// the rights to use, copy, modify, merge, publish, distribute, sublicense,
// and/or sell copies of the Software, and to permit persons to whom
// the Software is furnished to do so, subject to the following conditions:

// The above copyright notice and this permission notice shall be included
// in all copies or substantial portions of the Software.

// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS
// OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL
// THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES
// OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE,
// ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE
// OR OTHER DEALINGS IN THE SOFTWARE.

#include <host/tsnc_shared/tsnc_assert.h>
#include <host/tsnc_shared/tsnc_bc1.h>
#include <host/tsnc_shared/tsnc_error.h>
#include <host/tsnc_shared/tsnc_half.h>
#include <host/tsnc_shared/tsnc_texture_bundle.h>
#include <host/tsnc_shared/tsnc_types.h>
#include <tsnc_cli_logger.h>
#include <tsnc_command_line.h>
#include <tsnc_timer.h>

#define STBIW_ASSERT(x) TSNC_ASSERT(x)
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include <errno.h>
#include <stb_image/stb_image_write.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#ifdef _WIN32
#    include <direct.h>
#    define TSNC_MKDIR(path)    _mkdir(path)
#    define TSNC_ISDIR(mode)    ((mode) & _S_IFDIR)
#    define TSNC_PATH_SEPARATOR "\\"
#else
#    include <unistd.h>
#    define TSNC_MKDIR(path)    mkdir(path, 0755)
#    define TSNC_ISDIR(mode)    S_ISDIR(mode)
#    define TSNC_PATH_SEPARATOR "/"
#endif

// Enumeration of the supported format types for dumping latent surfaces.
typedef enum ImageFormatType
{
    IMAGE_FORMAT_TYPE_BMP  = 0,  // dump in BMP format
    IMAGE_FORMAT_TYPE_PNG  = 1,  // dump in PNG format
    IMAGE_FORMAT_TYPE_JPEG = 2   // dump in JPEG format
} ImageFormatType;

// Parameters controlling data dumping which are driven from the command line interface.
static const char*     s_inputPaths            = NULL;
static const char*     s_outputPath            = NULL;
static bool            s_suppressHeader        = false;
static bool            s_dumpLayers            = true;
static bool            s_dumpLayerMetadata     = true;
static bool            s_dumpLayerWeights      = true;
static bool            s_dumpLayerBiases       = true;
static bool            s_dumpLatents           = true;
static bool            s_dumpLatentMetadata    = true;
static bool            s_dumpLatentData        = false;
static bool            s_dumpLatentColorValues = false;
static int32_t         s_dumpBcImageJpgQuality = 100;
static bool            s_dumpBcImages          = true;
static ImageFormatType s_dumpBcImageFormat     = IMAGE_FORMAT_TYPE_BMP;
static bool            s_forceOverwrite        = false;

// Helper function to decode a BC1 image into a new uncompressed RGBA image.
void* decodeBc1Image(const void* data, uint32_t width, uint32_t height)
{
    if (!data || width == 0 || height == 0)
        return NULL;

    TsncColorRgba8* output = (TsncColorRgba8*)malloc(width * height * sizeof(TsncColorRgba8));
    if (!output)
        return NULL;
    tsncDecodeBc1Image((const TsncBc1Block*)data, output, width, height);
    return output;
}

static void writeToOutput(const char* format, ...)
{
    va_list args;
    va_start(args, format);
    vprintf(format, args);
    va_end(args);
}

static const char* getOutputImageExtension()
{
    switch (s_dumpBcImageFormat)
    {
    case IMAGE_FORMAT_TYPE_BMP:
        return "bmp";
    case IMAGE_FORMAT_TYPE_JPEG:
        return "jpg";
    case IMAGE_FORMAT_TYPE_PNG:
        return "png";
    }
    return "";
}

static bool formatOutputImagePath(char path[TSNC_MAX_PATH], uint32_t latentIndex, uint32_t mipIndex)
{
    return sprintf_s(path, TSNC_MAX_PATH, "%s" TSNC_PATH_SEPARATOR "tsnc_output_%d_mip_%d.%s", s_outputPath, latentIndex, mipIndex, getOutputImageExtension()) >= 0;
}

static void dumpLayerWeights(TsncNetworkLayer* networkLayer, TsncValueFormat valueFormat)
{
    writeToOutput("  weights:\n");

    uint32_t currentLayerWeightCount = 0;
    tsncNetworkLayerGetWeightCount(networkLayer, &currentLayerWeightCount);

    void* weightBuffer = NULL;
    tsncNetworkLayerGetWeights(networkLayer, &weightBuffer);

    for (uint32_t currentWeightIndex = 0; currentWeightIndex < currentLayerWeightCount; ++currentWeightIndex)
    {
        if (currentWeightIndex % 4 == 0)
        {
            if (currentWeightIndex > 0)
                writeToOutput("\n");
            writeToOutput("   %04x  ", currentWeightIndex * tsncGetValueSizeInBytes(valueFormat));
        }

        switch (valueFormat)
        {
        case TSNC_VALUE_FORMAT_FLOAT16:
        {
            const TsncFloat16* floatWeights = (const TsncFloat16*)weightBuffer;
            writeToOutput("%09.6f ", tsncFloat16ToFloat32(floatWeights[currentWeightIndex]));
        }
        break;

        case TSNC_VALUE_FORMAT_FLOAT32:
        {
            const float* floatWeights = (const float*)weightBuffer;
            writeToOutput("%09.6f ", floatWeights[currentWeightIndex]);
        }
        break;
        }
    }

    writeToOutput("\n");
}

static void dumpLayerBiases(TsncNetworkLayer* networkLayer, TsncValueFormat valueFormat)
{
    writeToOutput("  biases:\n");

    uint32_t currentLayerBiasCount = 0;
    tsncNetworkLayerGetBiasCount(networkLayer, &currentLayerBiasCount);

    void* biasBuffer = NULL;
    tsncNetworkLayerGetBiases(networkLayer, &biasBuffer);

    for (uint32_t currentBiasIndex = 0; currentBiasIndex < currentLayerBiasCount; ++currentBiasIndex)
    {
        if (currentBiasIndex % 4 == 0)
        {
            if (currentBiasIndex > 0)
                writeToOutput("\n");

            writeToOutput("   %04x  ", currentBiasIndex * tsncGetValueSizeInBytes(valueFormat));
        }

        switch (valueFormat)
        {
        case TSNC_VALUE_FORMAT_FLOAT16:
        {
            const TsncFloat16* halfBiases = (const TsncFloat16*)biasBuffer;
            writeToOutput("%09.6f ", tsncFloat16ToFloat32(halfBiases[currentBiasIndex]));
        }
        break;

        case TSNC_VALUE_FORMAT_FLOAT32:
        {
            const float* floatBiases = (const float*)biasBuffer;
            writeToOutput("%09.6f ", floatBiases[currentBiasIndex]);
        }
        break;
        }
    }

    writeToOutput("\n");
}

static void dumpTextureBundleLayers(TsncTextureBundle* textureBundle)
{
    TSNC_ASSERT(textureBundle);

    TsncReturnCode returnCode = TSNC_OK;

    TsncValueFormat valueFormat = TSNC_VALUE_FORMAT_FLOAT32;
    returnCode                  = tsncTextureBundleGetNetworkFormat(textureBundle, &valueFormat);
    TSNC_ASSERT(returnCode == TSNC_OK);
    uint32_t layerCount = 0;
    returnCode          = tsncTextureBundleGetNetworkLayerCount(textureBundle, &layerCount);
    TSNC_ASSERT(returnCode == TSNC_OK);

    writeToOutput("layer_count: %d\n", layerCount);
    writeToOutput("\n");

    for (uint32_t currentLayerIndex = 0; currentLayerIndex < layerCount; ++currentLayerIndex)
    {
        TsncNetworkLayer* currentLayer = NULL;
        returnCode                     = tsncTextureBundleGetNetworkLayerAtIndex(textureBundle, currentLayerIndex, &currentLayer);
        TSNC_ASSERT(returnCode == TSNC_OK);

        if (s_dumpLayerMetadata)
        {
            // Get data from the layer.
            uint32_t        width       = 0;
            uint32_t        height      = 0;
            TsncValueFormat format      = TSNC_VALUE_FORMAT_FLOAT32;
            uint32_t        weightCount = 0;
            uint32_t        biasCount   = 0;

            returnCode = tsncNetworkLayerGetOutputCount(currentLayer, &width);
            TSNC_ASSERT(returnCode == TSNC_OK);
            returnCode = tsncNetworkLayerGetInputCount(currentLayer, &height);
            TSNC_ASSERT(returnCode == TSNC_OK);
            returnCode = tsncNetworkLayerGetFormat(currentLayer, &format);
            TSNC_ASSERT(returnCode == TSNC_OK);
            returnCode = tsncNetworkLayerGetWeightCount(currentLayer, &weightCount);
            TSNC_ASSERT(returnCode == TSNC_OK);
            returnCode = tsncNetworkLayerGetBiasCount(currentLayer, &biasCount);
            TSNC_ASSERT(returnCode == TSNC_OK);

            // Print the data for the layer.
            writeToOutput(" layer: %d\n", currentLayerIndex);
            writeToOutput("  width: %d\n", width);
            writeToOutput("  height: %d\n", height);
            writeToOutput("  format: %d\n", format);
            writeToOutput("  weight_count: %d\n", weightCount);
            writeToOutput("  bias_count: %d\n", biasCount);
            writeToOutput("  weight_size: %d\n", tsncGetLayerBufferSize(weightCount, format));
            writeToOutput("  bias_size: %d\n", tsncGetLayerBufferSize(biasCount, format));
        }

        if (s_dumpLayerWeights)
            dumpLayerWeights(currentLayer, valueFormat);

        if (s_dumpLayerBiases)
            dumpLayerBiases(currentLayer, valueFormat);
    }
}

static void dumpLatentData(TsncLatentSurface* latentSurface, uint32_t mipIndex)
{
    TSNC_ASSERT(latentSurface);

    size_t mipDataSize = 0;
    tsncLatentSurfaceGetDataSizeForMipLevel(latentSurface, mipIndex, &mipDataSize);
    TSNC_ASSERT(mipDataSize % 8 == 0);

    uint64_t* mipData = NULL;
    tsncLatentSurfaceGetDataForMipLevel(latentSurface, mipIndex, (void**)&mipData);

    const uint32_t bc1BlockCount = (uint32_t)(mipDataSize / 8);
    for (uint32_t currentBc1BlockIndex = 0; currentBc1BlockIndex < bc1BlockCount; ++currentBc1BlockIndex)
    {
        TsncBc1Block currentBlock;
        currentBlock.value = mipData[currentBc1BlockIndex];

        TsncColorRgba8 colors[TSNC_BC1_BLOCK_PIXELS];
        tsncDecodeBc1Block(&currentBlock, colors);

        writeToOutput("    %04x ", currentBc1BlockIndex * 8);
        writeToOutput("%016llx ", currentBlock.value);
        writeToOutput("    ");
        writeToOutput("%04x ", currentBlock.color0);
        writeToOutput("%04x ", currentBlock.color1);
        writeToOutput("%08x ", currentBlock.indices);

        if (s_dumpLatentColorValues)
        {
            for (uint32_t blockRowIndex = 0; blockRowIndex < TSNC_BC1_BLOCK_HEIGHT; ++blockRowIndex)
            {
                writeToOutput("     (%02x, %02x, %02x, %02x), (%02x, %02x, %02x, %02x), (%02x, %02x, %02x, %02x), (%02x, %02x, %02x, %02x)\n",
                              colors[blockRowIndex + 0].r,
                              colors[blockRowIndex + 0].g,
                              colors[blockRowIndex + 0].b,
                              colors[blockRowIndex + 0].a,
                              colors[blockRowIndex + 1].r,
                              colors[blockRowIndex + 1].g,
                              colors[blockRowIndex + 1].b,
                              colors[blockRowIndex + 1].a,
                              colors[blockRowIndex + 2].r,
                              colors[blockRowIndex + 2].g,
                              colors[blockRowIndex + 2].b,
                              colors[blockRowIndex + 2].a,
                              colors[blockRowIndex + 3].r,
                              colors[blockRowIndex + 3].g,
                              colors[blockRowIndex + 3].b,
                              colors[blockRowIndex + 3].a);
            }
        }

        writeToOutput("\n");
    }
}

static TsncReturnCode dumpLatentAsImage(TsncLatentSurface* latentSurface, uint32_t latentIndex, uint32_t mipIndex, uint32_t checklistItemIndex, TsncCliLogger* logger)
{
    TSNC_RETURN_ON_ERROR(latentSurface, TSNC_ERROR_NULL_POINTER);

    uint32_t          width         = 0;
    uint32_t          height        = 0;
    TsncTextureFormat textureFormat = TSNC_TEXTURE_FORMAT_BC1;
    uint32_t          mipCount      = 0;
    size_t            totalDataSize;

    TsncReturnCode returnCode = TSNC_OK;

    returnCode = tsncLatentSurfaceGetWidth(latentSurface, &width);
    TSNC_RETURN_ON_ERROR(returnCode == TSNC_OK, returnCode);
    returnCode = tsncLatentSurfaceGetHeight(latentSurface, &height);
    TSNC_RETURN_ON_ERROR(returnCode == TSNC_OK, returnCode);
    returnCode = tsncLatentSurfaceGetMipCount(latentSurface, &mipCount);
    TSNC_RETURN_ON_ERROR(returnCode == TSNC_OK, returnCode);
    returnCode = tsncLatentSurfaceGetDataSize(latentSurface, &totalDataSize);
    TSNC_RETURN_ON_ERROR(returnCode == TSNC_OK, returnCode);

    TSNC_RETURN_ON_ERROR(mipIndex < mipCount, TSNC_ERROR_OUT_OF_BOUNDS);

    void* mipData = NULL;
    tsncLatentSurfaceGetDataForMipLevel(latentSurface, mipIndex, &mipData);

    char pathBuffer[TSNC_MAX_PATH];
    if (!formatOutputImagePath(pathBuffer, latentIndex, mipIndex))
    {
        tsncCliLoggerWriteError(logger, "Error: Output image path exceeds maximum length.\n");
        return TSNC_ERROR_INVALID_ARGUMENT;
    }

    tsncCliLoggerBeginChecklistItem(logger, checklistItemIndex);

    TsncTimer timer;
    tsncTimerStart(&timer);

    // BC1 decode into raw pixel data.
    uint32_t mipWidth  = 0;
    uint32_t mipHeight = 0;
    tsncGetMipDimensionsForMipLevel(latentSurface, mipIndex, &mipWidth, &mipHeight);
    void* decompressedImageData = decodeBc1Image(mipData, mipWidth, mipHeight);
    if (!decompressedImageData)
    {
        tsncCliLoggerFailChecklistItem(logger, checklistItemIndex, "out of memory");
        return TSNC_ERROR_OUT_OF_MEMORY;
    }

    const uint64_t ns = tsncTimerStop(&timer);

    // Dump the BC images to a file.
    int32_t imageWritten = 0;
    switch (s_dumpBcImageFormat)
    {
    case IMAGE_FORMAT_TYPE_BMP:
        imageWritten = stbi_write_bmp(pathBuffer, mipWidth, mipHeight, TSNC_BC1_CHANNELS, decompressedImageData);
        break;
    case IMAGE_FORMAT_TYPE_JPEG:
        imageWritten = stbi_write_jpg(pathBuffer, mipWidth, mipHeight, TSNC_BC1_CHANNELS, decompressedImageData, s_dumpBcImageJpgQuality);
        break;
    case IMAGE_FORMAT_TYPE_PNG:
        imageWritten = stbi_write_png(pathBuffer, mipWidth, mipHeight, TSNC_BC1_CHANNELS, decompressedImageData, TSNC_BC1_CHANNELS * mipWidth);
        break;
    }

    free(decompressedImageData);
    if (!imageWritten)
    {
        tsncCliLoggerFailChecklistItem(logger, checklistItemIndex, "could not write output image");
        return TSNC_ERROR_IO;
    }

    char duration[64];
    tsncCliLoggerFormatDuration(ns, duration, TSNC_ARRAY_ELEMENT_COUNT(duration));
    tsncCliLoggerCompleteChecklistItem(logger, checklistItemIndex, "%ux%u, %s", mipWidth, mipHeight, duration);
    return TSNC_OK;
}

static TsncReturnCode decodeTextureBundle(TsncTextureBundle* textureBundle, TsncCliLogger* logger)
{
    TSNC_RETURN_ON_ERROR(textureBundle, TSNC_ERROR_NULL_POINTER);

    TsncReturnCode returnCode = TSNC_OK;

    uint32_t latentCount = 0;
    returnCode           = tsncTextureBundleGetLatentCount(textureBundle, &latentCount);
    TSNC_ASSERT(returnCode == TSNC_OK);

    writeToOutput("latent_count: %d\n", latentCount);
    writeToOutput("\n");

    uint32_t checklistItemIndex = 0;
    for (uint32_t currentLatentIndex = 0; currentLatentIndex < latentCount; ++currentLatentIndex)
    {
        TsncLatentSurface* currentLatentSurface = NULL;

        returnCode = tsncTextureBundleGetLatentSurfaceAtIndex(textureBundle, currentLatentIndex, &currentLatentSurface);
        TSNC_ASSERT(returnCode == TSNC_OK);

        if (s_dumpLatentMetadata)
        {
            uint32_t          width         = 0;
            uint32_t          height        = 0;
            TsncTextureFormat textureFormat = TSNC_TEXTURE_FORMAT_BC1;
            uint32_t          mipCount      = 0;
            size_t            totalDataSize;

            returnCode = tsncLatentSurfaceGetWidth(currentLatentSurface, &width);
            TSNC_ASSERT(returnCode == TSNC_OK);
            returnCode = tsncLatentSurfaceGetHeight(currentLatentSurface, &height);
            TSNC_ASSERT(returnCode == TSNC_OK);
            returnCode = tsncLatentSurfaceGetFormat(currentLatentSurface, &textureFormat);
            TSNC_ASSERT(returnCode == TSNC_OK);
            returnCode = tsncLatentSurfaceGetMipCount(currentLatentSurface, &mipCount);
            TSNC_ASSERT(returnCode == TSNC_OK);
            returnCode = tsncLatentSurfaceGetDataSize(currentLatentSurface, &totalDataSize);
            TSNC_ASSERT(returnCode == TSNC_OK);

            // Print the data for the layer.
            writeToOutput(" latent: %d\n", currentLatentIndex);
            writeToOutput("  width: %d\n", width);
            writeToOutput("  height: %d\n", height);
            writeToOutput("  format: %d\n", textureFormat);
            writeToOutput("  mip_count: %d\n", mipCount);
            writeToOutput("  total_size: %lld\n", totalDataSize);

            for (uint32_t currentMipIndex = 0; currentMipIndex < mipCount; ++currentMipIndex)
            {
                size_t mipDataSize = 0;

                returnCode = tsncLatentSurfaceGetDataSizeForMipLevel(currentLatentSurface, currentMipIndex, &mipDataSize);
                TSNC_ASSERT(returnCode == TSNC_OK);

                writeToOutput("  mip: %d\n", currentMipIndex);
                writeToOutput("   total_size: %lld\n", mipDataSize);

                if (s_dumpLatentData)
                    dumpLatentData(currentLatentSurface, currentMipIndex);

                if (s_dumpBcImages)
                {
                    returnCode = dumpLatentAsImage(currentLatentSurface, currentLatentIndex, currentMipIndex, checklistItemIndex, logger);
                    TSNC_RETURN_ON_ERROR(returnCode == TSNC_OK, returnCode);
                    checklistItemIndex++;
                }
            }
        }
    }

    return TSNC_OK;
}

static TsncReturnCode suppressHeaderCallback(void* userContext, int32_t argumentCount, const TsncArgument* arguments)
{
    TSNC_UNUSED(userContext);
    TSNC_UNUSED(argumentCount);
    TSNC_UNUSED(arguments);
    s_suppressHeader = true;
    return TSNC_OK;
}

static TsncReturnCode outputCallback(void* userContext, int32_t argumentCount, const TsncArgument* arguments)
{
    TSNC_UNUSED(userContext);
    TSNC_UNUSED(argumentCount);
    s_outputPath = arguments[0].value.pathValue;
    return TSNC_OK;
}

static TsncReturnCode forceOverwriteCallback(void* userContext, int32_t argumentCount, const TsncArgument* arguments)
{
    TSNC_UNUSED(userContext);
    TSNC_UNUSED(argumentCount);
    TSNC_UNUSED(arguments);
    s_forceOverwrite = true;
    return TSNC_OK;
}

static TsncReturnCode formatCallback(void* userContext, int32_t argumentCount, const TsncArgument* arguments)
{
    TSNC_UNUSED(userContext);
    TSNC_UNUSED(argumentCount);

    if (!strcmp(arguments[0].value.stringValue, "bmp"))
        s_dumpBcImageFormat = IMAGE_FORMAT_TYPE_BMP;
    else if (!strcmp(arguments[0].value.stringValue, "png"))
        s_dumpBcImageFormat = IMAGE_FORMAT_TYPE_PNG;
    else if (!strcmp(arguments[0].value.stringValue, "jpg") || !strcmp(arguments[0].value.stringValue, "jpeg"))
        s_dumpBcImageFormat = IMAGE_FORMAT_TYPE_JPEG;
    else
        return TSNC_ERROR_INVALID_ARGUMENT;

    return TSNC_OK;
}

static TsncReturnCode jpegQualityCallback(void* userContext, int32_t argumentCount, const TsncArgument* arguments)
{
    TSNC_UNUSED(userContext);
    TSNC_UNUSED(argumentCount);

    if (arguments[0].value.intValue < 0 || arguments[0].value.intValue > 100)
        return TSNC_ERROR_INVALID_ARGUMENT;

    s_dumpBcImageJpgQuality = arguments[0].value.intValue;
    return TSNC_OK;
}

static const TsncCommandLineArgumentSpecification s_pathArgument[]    = {{TSNC_ARG_PATH, "path"}};
static const TsncCommandLineArgumentSpecification s_formatArgument[]  = {{TSNC_ARG_STRING, "format"}};
static const TsncCommandLineArgumentSpecification s_qualityArgument[] = {{TSNC_ARG_INT, "quality"}};

static const TsncCommandLineDefinition s_commands[] = {
    {"force", "f", NULL, 0, TSNC_COMMAND_LINE_ONCE, forceOverwriteCallback, "Overwrite existing output files without prompting."},
    {"silent", "S", NULL, 0, TSNC_COMMAND_LINE_ONCE, suppressHeaderCallback, "Suppress header output during decoding."},
    {"output", "O", s_pathArgument, 1, TSNC_COMMAND_LINE_ONCE, outputCallback, "Output folder path to write decoded images to."},
    {"format", "F", s_formatArgument, 1, TSNC_COMMAND_LINE_ONCE, formatCallback, "Specify the image format for dumped latent images. Default is 'bmp'."},
    {"jpg-quality", "Q", s_qualityArgument, 1, TSNC_COMMAND_LINE_ONCE, jpegQualityCallback, "Specify the quality level to use when writing JPEG images. Default is '100'."}};

static void printIntelCopyrightHeader(TsncCliLogger* logger)
{
    tsncCliLoggerWriteHeader(logger, "tsnc_dump");
}

static TsncReturnCode ensureSingleDirectory(const char* path)
{
    if (TSNC_MKDIR(path) == 0)
        return TSNC_OK;

    if (errno != EEXIST)
        return TSNC_ERROR_IO;

    struct stat pathInfo;
    return stat(path, &pathInfo) == 0 && TSNC_ISDIR(pathInfo.st_mode) ? TSNC_OK : TSNC_ERROR_IO;
}

static TsncReturnCode ensureDirectory(const char* path)
{
    TSNC_RETURN_ON_ERROR(path, TSNC_ERROR_FILE_NOT_FOUND);
    TSNC_RETURN_ON_ERROR(*path != '\0', TSNC_ERROR_FILE_NOT_FOUND);
    TSNC_RETURN_ON_ERROR(strlen(path) < TSNC_MAX_PATH, TSNC_ERROR_INVALID_ARGUMENT);

    char buffer[TSNC_MAX_PATH];
    strncpy(buffer, path, sizeof(buffer) - 1);
    buffer[sizeof(buffer) - 1] = '\0';

    for (char* currentSubPath = buffer; *currentSubPath; ++currentSubPath)
    {
        if (*currentSubPath == '\\' || *currentSubPath == '/')
        {
            if (currentSubPath == buffer || currentSubPath[-1] == '\\' || currentSubPath[-1] == '/' || (currentSubPath == buffer + 2 && buffer[1] == ':'))
                continue;

            const char saved = *currentSubPath;
            *currentSubPath  = '\0';

            const TsncReturnCode returnCode = ensureSingleDirectory(buffer);

            *currentSubPath = saved;

            if (returnCode != TSNC_OK)
                return returnCode;
        }
    }

    return ensureSingleDirectory(buffer);
}

#if defined(TSNC_DUMP_NO_ENTRY_POINT)
TsncReturnCode dumpEnsureDirectory(const char* path)
{
    return ensureDirectory(path);
}
#endif

static TsncReturnCode confirmOutputOverwrite(TsncTextureBundle* textureBundle, TsncCliLogger* logger)
{
    TsncOutputCollisionCheck collisionCheck = {0, s_forceOverwrite};
    if (!s_dumpLatents || !s_dumpLatentMetadata || !s_dumpBcImages)
        return TSNC_OK;

    uint32_t       latentCount = 0;
    TsncReturnCode returnCode  = tsncTextureBundleGetLatentCount(textureBundle, &latentCount);
    TSNC_RETURN_ON_ERROR(returnCode == TSNC_OK, returnCode);

    uint32_t mipLevelCounts[TSNC_TEXTURE_BUNDLE_MAX_LATENTS] = {};
    uint32_t outputFileCount                                 = 0;

    for (uint32_t latentIndex = 0; latentIndex < latentCount; ++latentIndex)
    {
        TsncLatentSurface* latentSurface = NULL;
        returnCode                       = tsncTextureBundleGetLatentSurfaceAtIndex(textureBundle, latentIndex, &latentSurface);
        TSNC_RETURN_ON_ERROR(returnCode == TSNC_OK, returnCode);

        returnCode = tsncLatentSurfaceGetMipCount(latentSurface, &mipLevelCounts[latentIndex]);
        TSNC_RETURN_ON_ERROR(returnCode == TSNC_OK, returnCode);
        outputFileCount += mipLevelCounts[latentIndex];
    }

    if (outputFileCount == 0)
        return TSNC_OK;

    returnCode = tsncCliLoggerBeginChecklist(logger, "Output files:", outputFileCount);
    TSNC_RETURN_ON_ERROR(returnCode == TSNC_OK, returnCode);

    uint32_t checklistItemIndex = 0;
    for (uint32_t latentIndex = 0; latentIndex < latentCount; ++latentIndex)
    {
        for (uint32_t mipIndex = 0; mipIndex < mipLevelCounts[latentIndex]; ++mipIndex)
        {
            char path[TSNC_MAX_PATH];
            TSNC_RETURN_ON_ERROR(formatOutputImagePath(path, latentIndex, mipIndex), TSNC_ERROR_INVALID_ARGUMENT);
            returnCode = tsncCliLoggerAddChecklistItem(logger, checklistItemIndex, path);
            TSNC_RETURN_ON_ERROR(returnCode == TSNC_OK, returnCode);
            tsncCommandLineCheckOutputCollision(&collisionCheck, path);
            checklistItemIndex++;
        }
    }

    return tsncCommandLineConfirmOverwrite(&collisionCheck);
}

static int32_t runDump(int32_t argc, const char** argv, TsncCliLogger* logger)
{
    if (argc < 2)
    {
        printIntelCopyrightHeader(logger);
        tsncCommandLinePrintUsage(argv[0], s_commands, TSNC_ARRAY_ELEMENT_COUNT(s_commands));
        return 1;
    }

    s_inputPaths = argv[1];

    TsncReturnCode returnCode = tsncCommandLineParse(argc - 2, &argv[2], s_commands, TSNC_ARRAY_ELEMENT_COUNT(s_commands), NULL);
    if (returnCode != TSNC_OK)
    {
        printIntelCopyrightHeader(logger);
        tsncCliLoggerWriteError(logger, "Error: %s\n\n", tsncCommandLineParseResultToString(returnCode));
        tsncCommandLinePrintUsage(argv[0], s_commands, TSNC_ARRAY_ELEMENT_COUNT(s_commands));
        return 1;
    }

    if (s_outputPath == NULL || s_outputPath[0] == '\0')
    {
        printIntelCopyrightHeader(logger);
        tsncCliLoggerWriteError(logger, "Error: No output path specified. Use --output to specify the output directory.\n\n");
        tsncCommandLinePrintUsage(argv[0], s_commands, TSNC_ARRAY_ELEMENT_COUNT(s_commands));
        return 1;
    }

    tsncCliLoggerSetSilent(logger, s_suppressHeader);
    if (!s_suppressHeader)
        printIntelCopyrightHeader(logger);

    tsncCliLoggerBeginTask(logger, TSNC_CLI_TASK_MODE_SPINNER, "Preparing output directory");
    returnCode = ensureDirectory(s_outputPath);
    if (returnCode != TSNC_OK)
    {
        tsncCliLoggerFailTask(logger, "%s", s_outputPath);
        return returnCode;
    }
    tsncCliLoggerCompleteTask(logger, "%s", s_outputPath);

    // Open the TSNC file and read the contents into a memory buffer.
    tsncCliLoggerBeginTask(logger, TSNC_CLI_TASK_MODE_SPINNER, "Loading texture bundle");
    tsncCliLoggerUpdateTask(logger, "%s", s_inputPaths);
    FILE* file = NULL;
    fopen_s(&file, s_inputPaths, "rb");
    if (!file)
    {
        tsncCliLoggerFailTask(logger, "file not found");
        return TSNC_ERROR_FILE_NOT_FOUND;
    }

    fseek(file, 0, SEEK_END);
    int64_t bufferSize = ftell(file);
    fseek(file, 0, SEEK_SET);
    if (bufferSize <= 0)
    {
        fclose(file);
        tsncCliLoggerFailTask(logger, "file is empty");
        return TSNC_ERROR_FILE_NOT_FOUND;
    }

    void* buffer = malloc(bufferSize);
    if (!buffer)
    {
        fclose(file);
        tsncCliLoggerFailTask(logger, "out of memory");
        return TSNC_ERROR_OUT_OF_MEMORY;
    }

    const size_t readElements = fread_s(buffer, bufferSize, bufferSize, 1, file);
    fclose(file);
    if (readElements != 1)
    {
        free(buffer);
        tsncCliLoggerFailTask(logger, "could not read file");
        return TSNC_ERROR_IO;
    }

    // Create a texture bundle from the buffer we read into memory.
    TsncTextureBundle textureBundle;
    returnCode = tsncTextureBundleCreateFromBuffer(buffer, bufferSize, &textureBundle);
    if (returnCode != TSNC_OK)
    {
        free(buffer);
        tsncCliLoggerFailTask(logger, "invalid texture bundle");
        return returnCode;
    }
    tsncCliLoggerCompleteTask(logger, "%lld bytes", (long long)bufferSize);

    returnCode = confirmOutputOverwrite(&textureBundle, logger);
    if (returnCode != TSNC_OK)
    {
        free(buffer);
        return returnCode;
    }

    writeToOutput("%s: file format tsnc\n\n", s_inputPaths);

    uint64_t hash = 0;
    tsncTextureBundleGetHash(&textureBundle, &hash);
    writeToOutput("hash : 0x%016llx\n", hash);

    if (s_dumpLayers)
    {
        dumpTextureBundleLayers(&textureBundle);
    }

    if (s_dumpLatents)
    {
        writeToOutput("\n");
        returnCode = decodeTextureBundle(&textureBundle, logger);
        if (returnCode != TSNC_OK)
        {
            tsncCliLoggerEndChecklist(logger);
            free(buffer);
            return returnCode;
        }
    }

    tsncCliLoggerEndChecklist(logger);
    free(buffer);

    return TSNC_OK;
}

#if !defined(TSNC_DUMP_NO_ENTRY_POINT)
int32_t main(int32_t argc, const char** argv)
{
    TsncCliLogger* logger     = tsncCliLoggerCreate(false);
    const int32_t  returnCode = runDump(argc, argv, logger);
    tsncCliLoggerDestroy(logger);
    return returnCode;
}
#endif
