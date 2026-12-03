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

#include "tsnc_editor_ui.h"

#include "tsnc_editor_renderer.h"

#include <float.h>
#include <host/tsnc_shared/tsnc_bc1.h>
#include <host/tsnc_shared/tsnc_error.h>
#include <host/tsnc_shared/tsnc_half.h>
#include <imgui.h>
#include <imgui_internal.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

#define GRAPH_METRIC_COUNT (5)
#define MAX_NEURON_INPUTS  (65)

typedef enum PathAction
{
    PATH_ACTION_NONE = 0,
    PATH_ACTION_ADD_IMAGE,
    PATH_ACTION_OPEN_BUNDLE,
    PATH_ACTION_SAVE_BUNDLE
} PathAction;

typedef enum DiagnosticSelection
{
    DIAGNOSTIC_SELECTION_MLP = 0,
    DIAGNOSTIC_SELECTION_LATENT
} DiagnosticSelection;

typedef enum ModelVisualizationMode
{
    MODEL_VISUALIZATION_VALUES = 0,
    MODEL_VISUALIZATION_STABILITY
} ModelVisualizationMode;

typedef enum PreviewSource
{
    PREVIEW_SOURCE_INPUT = 0,
    PREVIEW_SOURCE_OUTPUT,
    PREVIEW_SOURCE_ERROR,
    PREVIEW_SOURCE_COUNT
} PreviewSource;

typedef struct StabilityCache
{
    uint64_t signature;
    uint32_t firstValueIndex;
    uint32_t valueCount;
    uint8_t* stableValues;
} StabilityCache;

typedef struct TextureCanvasGeometry
{
    ImVec2 canvasMin;
    ImVec2 canvasMax;
    ImVec2 imageMin;
    ImVec2 imageMax;
    bool   valid;
} TextureCanvasGeometry;

typedef struct GraphCache
{
    uint64_t                    signature;
    EditorTelemetrySet          set;
    TsncCompressTelemetryValue* aggregateValues;
    bool                        aggregate;
} GraphCache;

struct EditorUi
{
    EditorDocument* document;
    HWND            window;

    EditorTexture originalTextures[EDITOR_MAX_IMAGES];
    EditorTexture previewTextures[EDITOR_MAX_IMAGES];
    EditorTexture errorTextures[EDITOR_MAX_IMAGES];
    EditorTexture latentTexture;
    EditorTexture latentStabilityTexture;
    uint8_t*      previewPixels[EDITOR_MAX_IMAGES];
    uint32_t      previewPixelWidths[EDITOR_MAX_IMAGES];
    uint32_t      previewPixelHeights[EDITOR_MAX_IMAGES];
    uint32_t      previewTextureMips[EDITOR_MAX_IMAGES];
    float         previewPsnr[EDITOR_MAX_IMAGES];
    bool          previewPsnrValid[EDITOR_MAX_IMAGES];

    int32_t selectedImage;
    int32_t selectedPreviewMip;
    int32_t previewLeftSource;
    int32_t previewRightSource;
    bool    previewSplitEnabled;
    bool    previewSplitterDragging;
    float   previewZoom;
    ImVec2  previewPan;
    float   compareSplit;

    int32_t                qualityPreset;
    int32_t                inputStorageFormats[EDITOR_MAX_IMAGES];
    int32_t                selectedMlpLayer;
    int32_t                selectedMlpNeuron;
    int32_t                selectedMlpInput;
    int32_t                mlpGraphMode;
    int32_t                selectedLatent;
    int32_t                selectedLatentMip;
    int32_t                selectedLatentX;
    int32_t                selectedLatentY;
    int32_t                selectedLatentComponent;
    int32_t                loadedLatent;
    int32_t                loadedLatentMip;
    uint64_t               latentGeneration;
    DiagnosticSelection    diagnosticSelection;
    ModelVisualizationMode modelVisualizationMode;
    int32_t                stabilityDuration;
    StabilityCache         mlpStability;
    StabilityCache         latentStability;
    uint64_t               latentStabilityTextureSignature;

    PathAction pendingPathAction;
    bool       openPathPopup;
    char       path[EDITOR_PATH_CAPACITY];

    GraphCache graph;
};

static void setStatus(EditorUi* ui, TsncReturnCode result, const char* operation)
{
    editorDocumentLock(ui->document);
    ui->document->lastResult = result;
    if (result == TSNC_OK)
        sprintf_s(ui->document->statusMessage, "%s", operation);
    else
        sprintf_s(ui->document->statusMessage, "%s failed (0x%08x)", operation, result);
    editorDocumentUnlock(ui->document);
}

static bool hasExtension(const char* path, const char* extension)
{
    const char* pathExtension = strrchr(path, '.');
    if (!pathExtension)
        return false;
    while (*pathExtension && *extension)
    {
        char left  = *pathExtension++;
        char right = *extension++;
        if (left >= 'A' && left <= 'Z')
            left = (char)(left - 'A' + 'a');
        if (right >= 'A' && right <= 'Z')
            right = (char)(right - 'A' + 'a');
        if (left != right)
            return false;
    }
    return *pathExtension == 0 && *extension == 0;
}

static void releaseGraph(GraphCache* graph)
{
    editorTelemetrySetDestroy(&graph->set);
    free(graph->aggregateValues);
    memset(graph, 0, sizeof(GraphCache));
}

static void releaseStabilityCache(StabilityCache* cache)
{
    free(cache->stableValues);
    memset(cache, 0, sizeof(StabilityCache));
}

static bool stabilityCacheContains(const StabilityCache* cache, uint32_t valueIndex)
{
    return cache->stableValues && valueIndex >= cache->firstValueIndex && valueIndex < cache->firstValueIndex + cache->valueCount && cache->stableValues[valueIndex - cache->firstValueIndex] != 0;
}

static bool refreshStabilityCache(EditorUi* ui, StabilityCache* cache, uint64_t signature, uint32_t firstValueIndex, uint32_t valueCount)
{
    if (cache->signature == signature && cache->stableValues)
        return true;

    releaseStabilityCache(cache);
    cache->stableValues = (uint8_t*)malloc(valueCount);
    if (!cache->stableValues)
        return false;
    if (!editorDocumentReadStabilityRange(ui->document, firstValueIndex, valueCount, (uint32_t)ui->stabilityDuration, cache->stableValues))
    {
        releaseStabilityCache(cache);
        return false;
    }

    cache->signature       = signature;
    cache->firstValueIndex = firstValueIndex;
    cache->valueCount      = valueCount;
    return true;
}

static bool refreshMlpStability(EditorUi* ui, TsncCompressTelemetryLayout* outLayout)
{
    editorDocumentLock(ui->document);
    const bool     historyAvailable    = ui->document->trainingHistoryAvailable;
    const bool     mlpHistoryAvailable = ui->document->mlpHistoryAvailable;
    const uint32_t checkpointCount     = ui->document->telemetryCheckpointCount;
    *outLayout                         = ui->document->telemetryLayout;
    editorDocumentUnlock(ui->document);
    if (!historyAvailable || !mlpHistoryAvailable || outLayout->mlpLayerCount == 0)
    {
        releaseStabilityCache(&ui->mlpStability);
        return false;
    }

    const TsncCompressMlpTelemetryLayout* firstLayer      = &outLayout->mlpLayers[0];
    const TsncCompressMlpTelemetryLayout* lastLayer       = &outLayout->mlpLayers[outLayout->mlpLayerCount - 1];
    const uint32_t                        firstValueIndex = firstLayer->weights.firstValueIndex;
    const uint32_t                        rangeEnd        = lastLayer->biases.firstValueIndex + lastLayer->biases.valueCount;
    const uint32_t                        valueCount      = rangeEnd - firstValueIndex;
    uint64_t                              signature       = checkpointCount;
    signature                                             = signature * 131 + (uint32_t)ui->stabilityDuration;
    signature                                             = signature * 131 + firstValueIndex;
    signature                                             = signature * 131 + valueCount;
    return refreshStabilityCache(ui, &ui->mlpStability, signature ? signature : 1, firstValueIndex, valueCount);
}

static void releasePreviewPixels(EditorUi* ui, uint32_t index)
{
    free(ui->previewPixels[index]);
    ui->previewPixels[index]       = NULL;
    ui->previewPixelWidths[index]  = 0;
    ui->previewPixelHeights[index] = 0;
    ui->previewTextureMips[index]  = UINT32_MAX;
    ui->previewPsnr[index]         = 0.0f;
    ui->previewPsnrValid[index]    = false;
}

static void buildErrorTexture(EditorUi* ui, uint32_t index)
{
    editorRendererReleaseTexture(&ui->errorTextures[index]);
    if (!ui->previewPixels[index] || index >= ui->document->imageCount)
        return;

    editorDocumentLock(ui->document);
    const EditorImage* image = &ui->document->images[index];
    if (!image->rgbaPixels || image->width != ui->previewPixelWidths[index] || image->height != ui->previewPixelHeights[index])
    {
        editorDocumentUnlock(ui->document);
        return;
    }

    const size_t pixelCount   = (size_t)image->width * image->height;
    uint8_t*     pixels       = (uint8_t*)malloc(pixelCount * 4);
    double       squaredError = 0.0;
    if (pixels)
    {
        for (size_t pixelIndex = 0; pixelIndex < pixelCount; ++pixelIndex)
        {
            const uint8_t* source      = image->rgbaPixels + pixelIndex * 4;
            const uint8_t* compressed  = ui->previewPixels[index] + pixelIndex * 4;
            const uint32_t differenceR = source[0] > compressed[0] ? source[0] - compressed[0] : compressed[0] - source[0];
            const uint32_t differenceG = source[1] > compressed[1] ? source[1] - compressed[1] : compressed[1] - source[1];
            const uint32_t differenceB = source[2] > compressed[2] ? source[2] - compressed[2] : compressed[2] - source[2];
            const uint32_t difference  = TSNC_MAX(differenceR, TSNC_MAX(differenceG, differenceB));
            squaredError += (double)differenceR * differenceR + (double)differenceG * differenceG + (double)differenceB * differenceB;
            pixels[pixelIndex * 4 + 0] = (uint8_t)TSNC_MIN(difference * 4, 255);
            pixels[pixelIndex * 4 + 1] = (uint8_t)TSNC_MIN(difference * 2, 255);
            pixels[pixelIndex * 4 + 2] = (uint8_t)TSNC_MIN(difference / 2, 255);
            pixels[pixelIndex * 4 + 3] = 255;
        }
    }
    const uint32_t width  = image->width;
    const uint32_t height = image->height;
    editorDocumentUnlock(ui->document);

    const double meanSquaredError = squaredError / (double)(pixelCount * 3);
    ui->previewPsnr[index]        = meanSquaredError == 0.0 ? 100.0f : (float)(10.0 * log10((255.0 * 255.0) / meanSquaredError));
    ui->previewPsnrValid[index]   = true;

    if (pixels)
    {
        editorRendererUploadRgba8(pixels, width, height, &ui->errorTextures[index]);
        free(pixels);
    }
}

static void consumePreviews(EditorUi* ui)
{
    editorDocumentUpdate(ui->document);
    if (editorDocumentConsumePreviewReset(ui->document))
    {
        for (uint32_t index = 0; index < EDITOR_MAX_IMAGES; ++index)
        {
            editorRendererReleaseTexture(&ui->previewTextures[index]);
            editorRendererReleaseTexture(&ui->errorTextures[index]);
            releasePreviewPixels(ui, index);
        }
        editorRendererReleaseTexture(&ui->latentTexture);
        editorRendererReleaseTexture(&ui->latentStabilityTexture);
        ui->selectedPreviewMip              = 0;
        ui->loadedLatent                    = -1;
        ui->loadedLatentMip                 = -1;
        ui->latentGeneration                = 0;
        ui->latentStabilityTextureSignature = 0;
        releaseGraph(&ui->graph);
        releaseStabilityCache(&ui->mlpStability);
        releaseStabilityCache(&ui->latentStability);
    }
    for (uint32_t index = 0; index < EDITOR_MAX_IMAGES; ++index)
    {
        EditorPreview preview = {};
        if (!editorDocumentConsumePreview(ui->document, index, &preview))
            continue;

        editorDocumentLock(ui->document);
        const bool isOriginal = ui->document->mode == EDITOR_DOCUMENT_IMAGES && !ui->document->bundleValid;
        editorDocumentUnlock(ui->document);

        if (isOriginal)
        {
            editorRendererUploadRgba8(preview.pixels, preview.width, preview.height, &ui->originalTextures[index]);
            free(preview.pixels);
        }
        else
        {
            editorRendererUploadRgba8(preview.pixels, preview.width, preview.height, &ui->previewTextures[index]);
            releasePreviewPixels(ui, index);
            ui->previewPixels[index]       = preview.pixels;
            ui->previewPixelWidths[index]  = preview.width;
            ui->previewPixelHeights[index] = preview.height;
            ui->previewTextureMips[index]  = preview.mipIndex;
            buildErrorTexture(ui, index);
        }
    }
}

static void submitPath(EditorUi* ui, PathAction action, const char* path)
{
    if (!path || !path[0])
        return;

    editorDocumentLock(ui->document);
    const EditorDocumentMode previousMode = ui->document->mode;
    editorDocumentUnlock(ui->document);

    TsncReturnCode result = TSNC_OK;
    if (action == PATH_ACTION_ADD_IMAGE)
        result = editorDocumentAddImagePath(ui->document, path);
    else if (action == PATH_ACTION_OPEN_BUNDLE)
        result = editorDocumentBeginOpenBundlePath(ui->document, path);
    else if (action == PATH_ACTION_SAVE_BUNDLE)
        result = editorDocumentSaveBundlePath(ui->document, path);

    if (result == TSNC_OK && action != PATH_ACTION_SAVE_BUNDLE)
    {
        if (action == PATH_ACTION_OPEN_BUNDLE || previousMode != EDITOR_DOCUMENT_IMAGES)
        {
            for (uint32_t index = 0; index < EDITOR_MAX_IMAGES; ++index)
                editorRendererReleaseTexture(&ui->originalTextures[index]);
        }
        for (uint32_t index = 0; index < EDITOR_MAX_IMAGES; ++index)
        {
            editorRendererReleaseTexture(&ui->previewTextures[index]);
            editorRendererReleaseTexture(&ui->errorTextures[index]);
            releasePreviewPixels(ui, index);
        }
        editorRendererReleaseTexture(&ui->latentTexture);
        editorRendererReleaseTexture(&ui->latentStabilityTexture);
        ui->loadedLatent                    = -1;
        ui->loadedLatentMip                 = -1;
        ui->latentGeneration                = 0;
        ui->latentStabilityTextureSignature = 0;
        releaseGraph(&ui->graph);
        releaseStabilityCache(&ui->mlpStability);
        releaseStabilityCache(&ui->latentStability);
    }
    if (action != PATH_ACTION_OPEN_BUNDLE || result != TSNC_OK)
        setStatus(ui, result, result == TSNC_OK ? "File operation complete" : "File operation");
}

static void requestPath(EditorUi* ui, PathAction action)
{
    ui->pendingPathAction = action;
    ui->openPathPopup     = true;
    ui->path[0]           = 0;
}

static void drawPathPopup(EditorUi* ui)
{
    if (ui->openPathPopup)
    {
        ImGui::OpenPopup("File path");
        ui->openPathPopup = false;
    }

    if (!ImGui::BeginPopupModal("File path", NULL, ImGuiWindowFlags_AlwaysAutoResize))
        return;

    ImGui::SetNextItemWidth(560.0f);
    const bool  submitted = ImGui::InputText("Path", ui->path, sizeof(ui->path), ImGuiInputTextFlags_EnterReturnsTrue);
    const char* command   = ui->pendingPathAction == PATH_ACTION_SAVE_BUNDLE ? "Save" : "Open";
    if ((ImGui::Button(command) || submitted) && ui->path[0])
    {
        submitPath(ui, ui->pendingPathAction, ui->path);
        ui->pendingPathAction = PATH_ACTION_NONE;
        ImGui::CloseCurrentPopup();
    }
    ImGui::SameLine();
    if (ImGui::Button("Cancel"))
    {
        ui->pendingPathAction = PATH_ACTION_NONE;
        ImGui::CloseCurrentPopup();
    }
    ImGui::EndPopup();
}

static void drawLoadingModal(EditorUi* ui)
{
    editorDocumentLock(ui->document);
    const EditorCompressionState state   = ui->document->compressionState;
    const bool                   loading = state == EDITOR_COMPRESSION_LOADING || state == EDITOR_COMPRESSION_DECODING_PREVIEW;
    editorDocumentUnlock(ui->document);

    if (loading)
        ImGui::OpenPopup("Loading");
    if (!ImGui::BeginPopupModal("Loading", NULL, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoMove))
        return;

    if (!loading)
    {
        ImGui::CloseCurrentPopup();
    }
    else
    {
        const int32_t dotCount = (int32_t)(ImGui::GetTime() * 2.0) % 4;
        char          message[32];
        const char*   operation = state == EDITOR_COMPRESSION_LOADING ? "Loading texture set" : "Decoding preview mip";
        sprintf_s(message, "%s%.*s", operation, dotCount, "...");
        ImGui::TextUnformatted(message);
        ImGui::ProgressBar((float)-ImGui::GetTime(), ImVec2(320.0f, 0.0f), "");
    }
    ImGui::EndPopup();
}

static ImTextureRef textureReference(const EditorTexture* texture)
{
    return ImTextureRef((ImTextureID)texture->gpuDescriptor.ptr);
}

static bool drawTextureCanvas(EditorUi* ui, const EditorTexture* primary, const EditorTexture* secondary, bool comparison, ImVec2* outUv, TextureCanvasGeometry* outGeometry = NULL)
{
    if (outGeometry)
        memset(outGeometry, 0, sizeof(TextureCanvasGeometry));
    ImVec2 available = ImGui::GetContentRegionAvail();
    available.x      = TSNC_MAX(available.x, 64.0f);
    available.y      = TSNC_MAX(available.y, 64.0f);
    ImGui::InvisibleButton("##texture-canvas", available, ImGuiButtonFlags_MouseButtonMiddle | ImGuiButtonFlags_MouseButtonLeft);

    const ImVec2 canvasMin = ImGui::GetItemRectMin();
    const ImVec2 canvasMax = ImGui::GetItemRectMax();
    ImDrawList*  drawList  = ImGui::GetWindowDrawList();
    drawList->AddRectFilled(canvasMin, canvasMax, IM_COL32(12, 15, 17, 255));

    if (!primary || !primary->resource)
        return false;

    if (ImGui::IsItemHovered())
    {
        const float wheel = ImGui::GetIO().MouseWheel;
        if (wheel != 0.0f)
            ui->previewZoom = TSNC_CLAMP(ui->previewZoom * (wheel > 0.0f ? 1.1f : 0.9f), 0.1f, 16.0f);
    }
    if (ImGui::IsItemActive() && ImGui::IsMouseDragging(ImGuiMouseButton_Middle))
    {
        ui->previewPan.x += ImGui::GetIO().MouseDelta.x;
        ui->previewPan.y += ImGui::GetIO().MouseDelta.y;
    }

    const float  fitScale = TSNC_MIN(available.x / primary->width, available.y / primary->height);
    const ImVec2 imageSize(primary->width * fitScale * ui->previewZoom, primary->height * fitScale * ui->previewZoom);
    const ImVec2 imageMin(canvasMin.x + (available.x - imageSize.x) * 0.5f + ui->previewPan.x, canvasMin.y + (available.y - imageSize.y) * 0.5f + ui->previewPan.y);
    const ImVec2 imageMax(imageMin.x + imageSize.x, imageMin.y + imageSize.y);
    if (outGeometry)
    {
        outGeometry->canvasMin = canvasMin;
        outGeometry->canvasMax = canvasMax;
        outGeometry->imageMin  = imageMin;
        outGeometry->imageMax  = imageMax;
        outGeometry->valid     = true;
    }
    drawList->PushClipRect(canvasMin, canvasMax, true);
    drawList->AddImage(textureReference(primary), imageMin, imageMax);

    if (comparison && secondary && secondary->resource)
    {
        float       splitX           = imageMin.x + imageSize.x * ui->compareSplit;
        const float splitterDistance = fabsf(ImGui::GetIO().MousePos.x - splitX);
        if ((ImGui::IsItemHovered() && splitterDistance <= 8.0f) || ui->previewSplitterDragging)
            ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeEW);
        if (ImGui::IsItemHovered() && ImGui::IsMouseClicked(ImGuiMouseButton_Left) && splitterDistance <= 8.0f)
            ui->previewSplitterDragging = true;
        if (ui->previewSplitterDragging)
        {
            if (ImGui::IsMouseDown(ImGuiMouseButton_Left))
            {
                ui->compareSplit = TSNC_CLAMP((ImGui::GetIO().MousePos.x - imageMin.x) / imageSize.x, 0.02f, 0.98f);
                splitX           = imageMin.x + imageSize.x * ui->compareSplit;
            }
            else
            {
                ui->previewSplitterDragging = false;
            }
        }
        drawList->PushClipRect(imageMin, ImVec2(splitX, imageMax.y), true);
        drawList->AddImage(textureReference(secondary), imageMin, imageMax);
        drawList->PopClipRect();
        drawList->AddLine(ImVec2(splitX, imageMin.y), ImVec2(splitX, imageMax.y), IM_COL32(255, 255, 255, 220), 2.0f);
    }
    drawList->PopClipRect();

    if (outUv && ImGui::IsItemClicked(ImGuiMouseButton_Left))
    {
        const ImVec2 mouse = ImGui::GetIO().MousePos;
        outUv->x           = (mouse.x - imageMin.x) / imageSize.x;
        outUv->y           = (mouse.y - imageMin.y) / imageSize.y;
        return outUv->x >= 0.0f && outUv->x < 1.0f && outUv->y >= 0.0f && outUv->y < 1.0f;
    }
    return false;
}

static void drawMainMenu(EditorUi* ui)
{
    if (!ImGui::BeginMainMenuBar())
        return;

    editorDocumentLock(ui->document);
    const bool active      = ui->document->workerThread != NULL;
    const bool bundleValid = ui->document->bundleValid;
    editorDocumentUnlock(ui->document);

    if (ImGui::BeginMenu("File"))
    {
        if (ImGui::MenuItem("Add image path...", "Ctrl+O", false, !active))
            requestPath(ui, PATH_ACTION_ADD_IMAGE);
        if (ImGui::MenuItem("Open texture set path...", "Ctrl+Shift+O", false, !active))
            requestPath(ui, PATH_ACTION_OPEN_BUNDLE);
        if (ImGui::MenuItem("Save texture set path...", "Ctrl+S", false, bundleValid && !active))
            requestPath(ui, PATH_ACTION_SAVE_BUNDLE);
        ImGui::Separator();
        if (ImGui::MenuItem("Exit", "Alt+F4"))
            PostMessageW(ui->window, WM_CLOSE, 0, 0);
        ImGui::EndMenu();
    }
    ImGui::EndMainMenuBar();
}

static void drawTextureSetPanel(EditorUi* ui)
{
    ImGui::Begin("Texture Set");
    editorDocumentLock(ui->document);
    const bool busy = ui->document->workerThread != NULL;
    editorDocumentUnlock(ui->document);
    ImGui::BeginDisabled(busy);
    if (ImGui::Button("Add image"))
        requestPath(ui, PATH_ACTION_ADD_IMAGE);
    ImGui::SameLine();
    if (ImGui::Button("Open set"))
        requestPath(ui, PATH_ACTION_OPEN_BUNDLE);
    ImGui::EndDisabled();

    ImGui::Separator();
    int32_t moveFrom = -1;
    int32_t moveTo   = -1;
    editorDocumentLock(ui->document);
    const EditorDocumentMode mode = ui->document->mode;
    if (mode == EDITOR_DOCUMENT_IMAGES || mode == EDITOR_DOCUMENT_BUNDLE)
    {
        const ImGuiTableFlags tableFlags = ImGuiTableFlags_BordersInnerV | ImGuiTableFlags_RowBg | ImGuiTableFlags_Resizable | ImGuiTableFlags_ScrollX | ImGuiTableFlags_ScrollY |
                                           ImGuiTableFlags_SizingStretchProp;
        if (ImGui::BeginTable("Texture metadata", 7, tableFlags, ImVec2(0.0f, 0.0f)))
        {
            ImGui::TableSetupColumn("Order", ImGuiTableColumnFlags_WidthFixed, 54.0f);
            ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthStretch, 2.5f);
            ImGui::TableSetupColumn("Width", ImGuiTableColumnFlags_WidthFixed, 58.0f);
            ImGui::TableSetupColumn("Height", ImGuiTableColumnFlags_WidthFixed, 58.0f);
            ImGui::TableSetupColumn("Channels", ImGuiTableColumnFlags_WidthFixed, 66.0f);
            ImGui::TableSetupColumn("Mips", ImGuiTableColumnFlags_WidthFixed, 42.0f);
            ImGui::TableSetupColumn("Format", ImGuiTableColumnFlags_WidthFixed, 82.0f);
            ImGui::TableHeadersRow();

            if (mode == EDITOR_DOCUMENT_IMAGES)
            {
                for (uint32_t index = 0; index < ui->document->imageCount; ++index)
                {
                    const EditorImage* image = &ui->document->images[index];
                    ImGui::PushID((int32_t)index);
                    ImGui::TableNextRow();
                    ImGui::TableSetColumnIndex(0);
                    ImGui::BeginDisabled(busy || index == 0);
                    if (ImGui::ArrowButton("##up", ImGuiDir_Up))
                    {
                        moveFrom = (int32_t)index;
                        moveTo   = (int32_t)index - 1;
                    }
                    ImGui::EndDisabled();
                    ImGui::SameLine(0.0f, 2.0f);
                    ImGui::BeginDisabled(busy || index + 1 == ui->document->imageCount);
                    if (ImGui::ArrowButton("##down", ImGuiDir_Down))
                    {
                        moveFrom = (int32_t)index;
                        moveTo   = (int32_t)index + 1;
                    }
                    ImGui::EndDisabled();

                    ImGui::TableSetColumnIndex(1);
                    if (ImGui::Selectable(image->name, ui->selectedImage == (int32_t)index))
                        ui->selectedImage = (int32_t)index;
                    ImGui::TableSetColumnIndex(2);
                    ImGui::Text("%u", image->width);
                    ImGui::TableSetColumnIndex(3);
                    ImGui::Text("%u", image->height);
                    ImGui::TableSetColumnIndex(4);
                    ImGui::Text("%u", image->sourceChannels);
                    ImGui::TableSetColumnIndex(5);
                    ImGui::Text("%u", image->mipLevels);
                    ImGui::TableSetColumnIndex(6);
                    ImGui::TextUnformatted("RGB8");
                    ImGui::PopID();
                }
            }
            else
            {
                uint32_t           width              = 0;
                uint32_t           height             = 0;
                uint32_t           mipCount           = 0;
                uint32_t           outputTextureCount = 0;
                TsncValueFormat    networkFormat      = TSNC_VALUE_FORMAT_UNKNOWN;
                TsncLatentSurface* baseLatent         = NULL;
                if (tsncTextureBundleGetLatentSurfaceAtIndex(&ui->document->bundle, 0, &baseLatent) == TSNC_OK)
                {
                    tsncLatentSurfaceGetWidth(baseLatent, &width);
                    tsncLatentSurfaceGetHeight(baseLatent, &height);
                    tsncLatentSurfaceGetMipCount(baseLatent, &mipCount);
                }
                const TsncReturnCode outputCountResult = tsncTextureBundleGetOutputTextureCount(&ui->document->bundle, &outputTextureCount);
                tsncTextureBundleGetNetworkFormat(&ui->document->bundle, &networkFormat);
                const uint32_t outputCount = outputCountResult == TSNC_OK ? TSNC_MIN(outputTextureCount, ui->document->previewCount) : 0;
                const uint32_t channels    = outputCount ? TSNC_MAX_CHANNELS_PER_TEXTURE : 0;
                const char*    format      = networkFormat == TSNC_VALUE_FORMAT_FLOAT16 ? "TSNC FP16" : networkFormat == TSNC_VALUE_FORMAT_FLOAT32 ? "TSNC FP32" : "TSNC";
                for (uint32_t index = 0; index < outputCount; ++index)
                {
                    char name[32];
                    sprintf_s(name, "Output %u", index + 1);
                    ImGui::TableNextRow();
                    ImGui::TableSetColumnIndex(0);
                    ImGui::Text("%u", index + 1);
                    ImGui::TableSetColumnIndex(1);
                    if (ImGui::Selectable(name, ui->selectedImage == (int32_t)index))
                        ui->selectedImage = (int32_t)index;
                    ImGui::TableSetColumnIndex(2);
                    ImGui::Text("%u", width);
                    ImGui::TableSetColumnIndex(3);
                    ImGui::Text("%u", height);
                    ImGui::TableSetColumnIndex(4);
                    ImGui::Text("%u", channels);
                    ImGui::TableSetColumnIndex(5);
                    ImGui::Text("%u", mipCount);
                    ImGui::TableSetColumnIndex(6);
                    ImGui::TextUnformatted(format);
                }
            }
            ImGui::EndTable();
        }
    }
    else
    {
        ImGui::TextDisabled("No texture set loaded");
    }
    editorDocumentUnlock(ui->document);

    if (moveFrom >= 0 && moveTo >= 0)
    {
        const int32_t        selectedImage = ui->selectedImage;
        const TsncReturnCode result        = editorDocumentMoveImage(ui->document, (uint32_t)moveFrom, (uint32_t)moveTo);
        if (result == TSNC_OK)
        {
            const int32_t movedFormat = ui->inputStorageFormats[moveFrom];
            if (moveFrom < moveTo)
                memmove(&ui->inputStorageFormats[moveFrom], &ui->inputStorageFormats[moveFrom + 1], (size_t)(moveTo - moveFrom) * sizeof(int32_t));
            else
                memmove(&ui->inputStorageFormats[moveTo + 1], &ui->inputStorageFormats[moveTo], (size_t)(moveFrom - moveTo) * sizeof(int32_t));
            ui->inputStorageFormats[moveTo] = movedFormat;
            if (selectedImage == moveFrom)
                ui->selectedImage = moveTo;
            else if (moveFrom < moveTo && selectedImage > moveFrom && selectedImage <= moveTo)
                ui->selectedImage--;
            else if (moveFrom > moveTo && selectedImage >= moveTo && selectedImage < moveFrom)
                ui->selectedImage++;
        }
        else
        {
            setStatus(ui, result, "Reorder input textures");
        }
    }
    ImGui::End();
}

static void applyPreset(EditorUi* ui, int32_t preset)
{
    TsncCompressParameters parameters = {};
    if (tsncCompressGetOptionsForPreset((TsncCompressQualityPreset)preset, &parameters) == TSNC_OK)
        ui->document->parameters = parameters;
}

static void formatByteCount(uint64_t bytes, char* buffer, size_t bufferSize)
{
    if (bytes >= 1024ull * 1024ull)
        sprintf_s(buffer, bufferSize, "%.2f MiB", (double)bytes / (1024.0 * 1024.0));
    else if (bytes >= 1024ull)
        sprintf_s(buffer, bufferSize, "%.2f KiB", (double)bytes / 1024.0);
    else
        sprintf_s(buffer, bufferSize, "%llu B", (unsigned long long)bytes);
}

static void drawFootprintBar(const char* identifier, const uint64_t* segmentBytes, uint32_t segmentCount, uint64_t scaleBytes, const ImU32* colors)
{
    const ImVec2 size(ImGui::GetContentRegionAvail().x, 22.0f);
    ImGui::InvisibleButton(identifier, size);
    const ImVec2 minimum  = ImGui::GetItemRectMin();
    const ImVec2 maximum  = ImGui::GetItemRectMax();
    ImDrawList*  drawList = ImGui::GetWindowDrawList();
    drawList->AddRectFilled(minimum, maximum, IM_COL32(26, 31, 34, 255), 2.0f);

    float currentX = minimum.x;
    for (uint32_t segmentIndex = 0; segmentIndex < segmentCount; ++segmentIndex)
    {
        const float width = scaleBytes ? size.x * (float)((double)segmentBytes[segmentIndex] / (double)scaleBytes) : 0.0f;
        if (width > 0.0f)
            drawList->AddRectFilled(ImVec2(currentX, minimum.y), ImVec2(TSNC_MIN(currentX + width, maximum.x), maximum.y), colors[segmentIndex], 2.0f);
        currentX += width;
    }
    drawList->AddRect(minimum, maximum, IM_COL32(86, 96, 101, 255), 2.0f);
}

static void drawFootprintComparison(EditorUi* ui)
{
    editorDocumentLock(ui->document);
    const uint32_t      imageCount                 = ui->document->imageCount;
    EditorStorageFormat formats[EDITOR_MAX_IMAGES] = {};
    for (uint32_t imageIndex = 0; imageIndex < EDITOR_MAX_IMAGES; ++imageIndex)
        formats[imageIndex] = (EditorStorageFormat)ui->inputStorageFormats[imageIndex];
    EditorFootprintComparison footprint             = {};
    const bool                calculated            = editorDocumentCalculateFootprints(ui->document, formats, &footprint);
    size_t                    actualSerializedBytes = 0;
    if (ui->document->bundleValid)
        tsncTextureBundleGetBufferSize(&ui->document->bundle, &actualSerializedBytes);
    editorDocumentUnlock(ui->document);
    if (!calculated)
        return;

    static const char* formatNames[] = {"Raw RGBA8", "BC1", "BC2", "BC3", "BC4", "BC5", "BC6H", "BC7"};
    ImGui::SeparatorText("Footprint comparison");
    for (uint32_t imageIndex = 0; imageIndex < imageCount; ++imageIndex)
    {
        char label[32];
        sprintf_s(label, "Texture %u", imageIndex + 1);
        ImGui::SetNextItemWidth(-1.0f);
        ImGui::Combo(label, &ui->inputStorageFormats[imageIndex], formatNames, EDITOR_STORAGE_FORMAT_COUNT);
    }

    const uint64_t scaleBytes                     = TSNC_MAX(footprint.inputTotalBytes, footprint.tsncTotalBytes);
    const ImU32    inputColors[EDITOR_MAX_IMAGES] = {
        IM_COL32(82, 156, 210, 255),
        IM_COL32(224, 151, 65, 255),
        IM_COL32(99, 186, 117, 255),
        IM_COL32(205, 105, 126, 255),
    };
    const ImU32 tsncColors[TSNC_TEXTURE_BUNDLE_MAX_LATENTS + 1] = {
        IM_COL32(66, 184, 174, 255),
        IM_COL32(101, 203, 153, 255),
        IM_COL32(156, 211, 116, 255),
        IM_COL32(218, 194, 91, 255),
        IM_COL32(142, 134, 201, 255),
    };

    char bytes[32];
    formatByteCount(footprint.inputTotalBytes, bytes, sizeof(bytes));
    ImGui::Text("Selected BC inputs  %s", bytes);
    drawFootprintBar("##input-footprint", footprint.inputBytes, footprint.inputCount, scaleBytes, inputColors);
    for (uint32_t inputIndex = 0; inputIndex < footprint.inputCount; ++inputIndex)
    {
        formatByteCount(footprint.inputBytes[inputIndex], bytes, sizeof(bytes));
        ImGui::TextColored(ImColor(inputColors[inputIndex]), "T%u  %s  %s", inputIndex + 1, formatNames[ui->inputStorageFormats[inputIndex]], bytes);
    }

    uint64_t tsncSegments[TSNC_TEXTURE_BUNDLE_MAX_LATENTS + 1] = {};
    for (uint32_t latentIndex = 0; latentIndex < footprint.latentCount; ++latentIndex)
        tsncSegments[latentIndex] = footprint.latentBytes[latentIndex];
    tsncSegments[TSNC_TEXTURE_BUNDLE_MAX_LATENTS] = footprint.networkBytes;
    formatByteCount(footprint.tsncTotalBytes, bytes, sizeof(bytes));
    ImGui::Text("TSNC payload estimate  %s", bytes);
    drawFootprintBar("##tsnc-footprint", tsncSegments, TSNC_TEXTURE_BUNDLE_MAX_LATENTS + 1, scaleBytes, tsncColors);

    if (actualSerializedBytes > 0)
    {
        formatByteCount(actualSerializedBytes, bytes, sizeof(bytes));
        ImGui::Text("Latest serialized bundle  %s", bytes);
    }

    ImGui::Text("Ratio: %.2fx", footprint.tsncTotalBytes ? (double)footprint.inputTotalBytes / footprint.tsncTotalBytes : 0.0);
    for (uint32_t latentIndex = 0; latentIndex < footprint.latentCount; ++latentIndex)
    {
        formatByteCount(footprint.latentBytes[latentIndex], bytes, sizeof(bytes));
        ImGui::TextColored(ImColor(tsncColors[latentIndex]), "L%u  %ux%u  %s", latentIndex, footprint.latentWidths[latentIndex], footprint.latentHeights[latentIndex], bytes);
    }
    formatByteCount(footprint.networkBytes, bytes, sizeof(bytes));
    ImGui::TextColored(ImColor(tsncColors[TSNC_TEXTURE_BUNDLE_MAX_LATENTS]), "MLP  %s", bytes);
}

static void drawCompressionPanel(EditorUi* ui)
{
    ImGui::Begin("Compression");
    editorDocumentLock(ui->document);
    const EditorCompressionState state      = ui->document->compressionState;
    const bool                   active     = state == EDITOR_COMPRESSION_RUNNING || state == EDITOR_COMPRESSION_PAUSED;
    const bool                   busy       = ui->document->workerThread != NULL;
    const bool                   hasHistory = ui->document->telemetryFile != NULL;
    const uint32_t               imageCount = ui->document->imageCount;
    TsncCompressSessionStatus    status     = ui->document->sessionStatus;
    editorDocumentUnlock(ui->document);

    static const char* presets[] = {"Preview", "Low", "Medium", "High"};
    ImGui::BeginDisabled(busy);
    if (ImGui::Combo("Quality", &ui->qualityPreset, presets, 4))
        applyPreset(ui, ui->qualityPreset);

    static const uint32_t depths[]   = {16, 32, 64};
    int32_t               depthIndex = ui->document->parameters.depth == 64 ? 2 : (ui->document->parameters.depth == 32 ? 1 : 0);
    if (ImGui::Combo("MLP depth", &depthIndex, "16\00032\00064\000"))
        ui->document->parameters.depth = depths[depthIndex];
    ImGui::InputScalar("Window", ImGuiDataType_U32, &ui->document->parameters.window);
    ImGui::InputScalar("Iterations", ImGuiDataType_U32, &ui->document->parameters.iterationCount);

    int activation = (int)ui->document->parameters.activationFunction;
    if (ImGui::Combo("Activation", &activation, "ReLU\000SiLU\000GELU\000"))
        ui->document->parameters.activationFunction = (TsncActiviationFunction)activation;
    ImGui::InputFloat("MLP learning rate", &ui->document->parameters.learningRateForMlp, 0.0001f, 0.001f, "%.6f");
    ImGui::InputFloat("Latent learning rate", &ui->document->parameters.learningRateForLatent, 0.0001f, 0.001f, "%.6f");

    int factors[4];
    for (uint32_t index = 0; index < 4; ++index)
        factors[index] = (int)ui->document->parameters.downscaleFactors[index];
    if (ImGui::InputInt4("Latent factors", factors))
    {
        for (uint32_t index = 0; index < 4; ++index)
            ui->document->parameters.downscaleFactors[index] = (uint32_t)TSNC_MAX(factors[index], 1);
    }
    ImGui::Checkbox("Emit preview checkpoints", &ui->document->emitCheckpoints);
    ImGui::InputScalar("Checkpoint cadence", ImGuiDataType_U32, &ui->document->checkpointCadence);
    ui->document->checkpointCadence   = TSNC_MAX(ui->document->checkpointCadence, 1);
    ui->document->chunkIterationCount = TSNC_MIN(ui->document->chunkIterationCount, ui->document->checkpointCadence);
    ImGui::SeparatorText("History collection");
    ImGui::Checkbox("MLP history", &ui->document->collectMlpHistory);
    ImGui::Checkbox("Latent history", &ui->document->collectLatentHistory);
    ImGui::EndDisabled();

    const uint64_t estimatedBytes = editorDocumentEstimateTelemetryBytes(ui->document);
    if (estimatedBytes > 0)
        ImGui::Text("History estimate: %.2f GiB", (double)estimatedBytes / (1024.0 * 1024.0 * 1024.0));

    ImGui::Separator();
    if (state == EDITOR_COMPRESSION_LOADING || state == EDITOR_COMPRESSION_DECODING_PREVIEW)
    {
        ImGui::TextDisabled("Loading texture set");
    }
    else if (!active)
    {
        ImGui::BeginDisabled(busy || imageCount < EDITOR_MIN_IMAGES);
        if (ImGui::Button("Start"))
            setStatus(ui, editorDocumentStartCompression(ui->document), "Compression started");
        ImGui::EndDisabled();
        if (imageCount < EDITOR_MIN_IMAGES)
            ImGui::TextDisabled("Add at least three matching textures");
    }
    else
    {
        const bool paused = state == EDITOR_COMPRESSION_PAUSED;
        if (ImGui::Button(paused ? "Resume" : "Pause"))
            editorDocumentSetPaused(ui->document, !paused);
        if (paused)
        {
            ImGui::SameLine();
            if (ImGui::Button("Step"))
                editorDocumentRequestSingleStep(ui->document);
        }
        ImGui::SameLine();
        if (ImGui::Button("Checkpoint"))
            editorDocumentRequestCheckpoint(ui->document);
        ImGui::SameLine();
        if (ImGui::Button("Cancel"))
            editorDocumentCancelCompression(ui->document);
    }
    if (hasHistory)
    {
        if (active)
            ImGui::SameLine();
        if (ImGui::Button("Clear history"))
        {
            const TsncReturnCode result = editorDocumentClearTelemetryHistory(ui->document);
            if (result != TSNC_OK)
                setStatus(ui, result, "Clear training history");
            releaseGraph(&ui->graph);
            releaseStabilityCache(&ui->mlpStability);
            releaseStabilityCache(&ui->latentStability);
        }
    }

    const float progress = status.totalIterationCount ? (float)status.completedIterationCount / status.totalIterationCount : 0.0f;
    char        progressLabel[64];
    sprintf_s(progressLabel, "%u / %u", status.completedIterationCount, status.totalIterationCount);
    ImGui::ProgressBar(progress, ImVec2(-1.0f, 0.0f), progressLabel);
    drawFootprintComparison(ui);
    ImGui::End();
}

static void drawPreviewPanel(EditorUi* ui)
{
    ImGui::Begin("Preview");
    editorDocumentLock(ui->document);
    const uint32_t previewCount = ui->document->previewCount;
    const uint32_t imageCount   = ui->document->imageCount;
    const bool     bundleValid  = ui->document->bundleValid;
    const bool     workerActive = ui->document->workerThread != NULL;
    editorDocumentUnlock(ui->document);

    const uint32_t selectableCount = TSNC_MAX(previewCount, imageCount);
    if (selectableCount == 0)
    {
        ImGui::TextDisabled("No preview available");
        ImGui::End();
        return;
    }

    ui->selectedImage = TSNC_CLAMP(ui->selectedImage, 0, (int32_t)selectableCount - 1);
    ImGui::SetNextItemWidth(140.0f);
    ImGui::SliderInt("Image", &ui->selectedImage, 0, (int32_t)selectableCount - 1);

    const uint32_t mipCount = TSNC_MAX(editorDocumentGetPreviewMipCount(ui->document, (uint32_t)ui->selectedImage), 1u);
    ui->selectedPreviewMip  = TSNC_CLAMP(ui->selectedPreviewMip, 0, (int32_t)mipCount - 1);
    if (mipCount > 1)
    {
        ImGui::SameLine();
        ImGui::SetNextItemWidth(110.0f);
        ImGui::BeginDisabled(workerActive);
        ImGui::SliderInt("Mip", &ui->selectedPreviewMip, 0, (int32_t)mipCount - 1);
        ImGui::EndDisabled();
    }
    ImGui::SameLine();
    if (ImGui::Button("Reset view"))
    {
        ui->previewZoom = 1.0f;
        ui->previewPan  = ImVec2(0.0f, 0.0f);
    }

    const uint32_t imageIndex = (uint32_t)ui->selectedImage;
    const uint32_t mipIndex   = (uint32_t)ui->selectedPreviewMip;
    if (bundleValid && !workerActive && imageIndex < previewCount && (ui->previewTextureMips[imageIndex] != mipIndex || !ui->previewTextures[imageIndex].resource))
    {
        const TsncReturnCode result = editorDocumentBeginDecodePreviewMip(ui->document, imageIndex, mipIndex);
        if (result != TSNC_OK)
            setStatus(ui, result, "Decode preview mip");
    }

    bool sourceAvailable[PREVIEW_SOURCE_COUNT] = {
        mipIndex == 0 && imageIndex < imageCount && ui->originalTextures[imageIndex].resource != NULL,
        imageIndex < previewCount && ui->previewTextures[imageIndex].resource != NULL && ui->previewTextureMips[imageIndex] == mipIndex,
        mipIndex == 0 && imageIndex < imageCount && ui->errorTextures[imageIndex].resource != NULL,
    };
    const bool anySourceAvailable = sourceAvailable[PREVIEW_SOURCE_INPUT] || sourceAvailable[PREVIEW_SOURCE_OUTPUT] || sourceAvailable[PREVIEW_SOURCE_ERROR];
    if (!anySourceAvailable)
    {
        ImGui::TextDisabled(workerActive ? "Decoding selected mip" : "No source available for this image and mip");
        ImGui::End();
        return;
    }
    const int32_t fallbackSource = sourceAvailable[PREVIEW_SOURCE_OUTPUT] ? PREVIEW_SOURCE_OUTPUT : sourceAvailable[PREVIEW_SOURCE_INPUT] ? PREVIEW_SOURCE_INPUT : PREVIEW_SOURCE_ERROR;
    if (ui->previewLeftSource < 0 || ui->previewLeftSource >= PREVIEW_SOURCE_COUNT || !sourceAvailable[ui->previewLeftSource])
        ui->previewLeftSource = fallbackSource;
    if (ui->previewRightSource < 0 || ui->previewRightSource >= PREVIEW_SOURCE_COUNT || !sourceAvailable[ui->previewRightSource])
        ui->previewRightSource = fallbackSource;

    static const char* sourceNames[PREVIEW_SOURCE_COUNT] = {"Input", "Output", "Error"};
    const char*        leftLabel                         = ui->previewSplitEnabled ? "Left source" : "Source";
    ImGui::SetNextItemWidth(145.0f);
    if (ImGui::BeginCombo(leftLabel, sourceNames[ui->previewLeftSource]))
    {
        for (int32_t source = 0; source < PREVIEW_SOURCE_COUNT; ++source)
        {
            ImGui::BeginDisabled(!sourceAvailable[source]);
            if (ImGui::Selectable(sourceNames[source], ui->previewLeftSource == source) && sourceAvailable[source])
                ui->previewLeftSource = source;
            ImGui::EndDisabled();
        }
        ImGui::EndCombo();
    }
    ImGui::SameLine();
    ImGui::Checkbox("Split view", &ui->previewSplitEnabled);
    if (ui->previewSplitEnabled)
    {
        ImGui::SameLine();
        ImGui::SetNextItemWidth(145.0f);
        if (ImGui::BeginCombo("Right source", sourceNames[ui->previewRightSource]))
        {
            for (int32_t source = 0; source < PREVIEW_SOURCE_COUNT; ++source)
            {
                ImGui::BeginDisabled(!sourceAvailable[source]);
                if (ImGui::Selectable(sourceNames[source], ui->previewRightSource == source) && sourceAvailable[source])
                    ui->previewRightSource = source;
                ImGui::EndDisabled();
            }
            ImGui::EndCombo();
        }
    }

    if (ui->previewPsnrValid[imageIndex] && mipIndex == 0)
        ImGui::Text("Input vs output PSNR: %.2f dB", ui->previewPsnr[imageIndex]);
    else
        ImGui::TextDisabled("Input vs output PSNR unavailable");

    EditorTexture* sources[PREVIEW_SOURCE_COUNT] = {
        &ui->originalTextures[imageIndex],
        &ui->previewTextures[imageIndex],
        &ui->errorTextures[imageIndex],
    };
    if (ui->previewSplitEnabled)
        drawTextureCanvas(ui, sources[ui->previewRightSource], sources[ui->previewLeftSource], true, NULL);
    else
        drawTextureCanvas(ui, sources[ui->previewLeftSource], NULL, false, NULL);
    ImGui::End();
}

static float readNetworkValue(const void* values, TsncValueFormat format, uint32_t index)
{
    if (format == TSNC_VALUE_FORMAT_FLOAT16)
        return tsncFloat16ToFloat32(((const TsncFloat16*)values)[index]);
    return ((const float*)values)[index];
}

static void drawMlpGraph(EditorUi* ui, const TsncTextureBundle* bundle, const TsncCompressTelemetryLayout* telemetryLayout, bool stabilityAvailable)
{
    uint32_t layerCount = 0;
    if (tsncTextureBundleGetNetworkLayerCount(bundle, &layerCount) != TSNC_OK || layerCount == 0)
        return;

    uint32_t          nodeCounts[TSNC_TEXTURE_BUNDLE_MAX_LAYERS + 1] = {};
    TsncNetworkLayer* layers[TSNC_TEXTURE_BUNDLE_MAX_LAYERS]         = {};
    for (uint32_t layerIndex = 0; layerIndex < layerCount; ++layerIndex)
    {
        tsncTextureBundleGetNetworkLayerAtIndex(bundle, layerIndex, &layers[layerIndex]);
        tsncNetworkLayerGetInputCount(layers[layerIndex], &nodeCounts[layerIndex]);
        tsncNetworkLayerGetOutputCount(layers[layerIndex], &nodeCounts[layerIndex + 1]);
    }

    ImVec2 size = ImGui::GetContentRegionAvail();
    size.x      = TSNC_MAX(size.x, 64.0f);
    size.y -= ImGui::GetFrameHeightWithSpacing() * 3.0f + ImGui::GetTextLineHeightWithSpacing() * 2.0f;
    size.y = TSNC_MAX(size.y, 120.0f);
    ImGui::InvisibleButton("##mlp-canvas", size);
    const ImVec2 origin   = ImGui::GetItemRectMin();
    ImDrawList*  drawList = ImGui::GetWindowDrawList();
    drawList->AddRectFilled(origin, ImVec2(origin.x + size.x, origin.y + size.y), IM_COL32(12, 15, 17, 255), 3.0f);

    const float columnSpacing = size.x / (layerCount + 1);
    if (ui->selectedMlpLayer >= (int32_t)layerCount)
        ui->selectedMlpLayer = (int32_t)layerCount - 1;

    for (uint32_t column = 0; column <= layerCount; ++column)
    {
        const uint32_t count   = nodeCounts[column];
        const float    x       = origin.x + columnSpacing * (column + 0.5f);
        const float    spacing = size.y / (count + 1);
        for (uint32_t node = 0; node < count; ++node)
        {
            const ImVec2 position(x, origin.y + spacing * (node + 1));
            const bool   selected = column > 0 && ui->selectedMlpLayer == (int32_t)column - 1 && ui->selectedMlpNeuron == (int32_t)node;
            bool         stable   = false;
            if (stabilityAvailable && column > 0 && column <= telemetryLayout->mlpLayerCount)
            {
                const TsncCompressMlpTelemetryLayout* layer = &telemetryLayout->mlpLayers[column - 1];
                stable                                      = stabilityCacheContains(&ui->mlpStability, layer->biases.firstValueIndex + node);
                for (uint32_t input = 0; stable && input < layer->inputCount; ++input)
                    stable = stabilityCacheContains(&ui->mlpStability, layer->weights.firstValueIndex + input * layer->outputCount + node);
            }
            const ImU32 color = selected ? IM_COL32(246, 190, 70, 255) : stable ? IM_COL32(68, 214, 147, 255) : stabilityAvailable ? IM_COL32(86, 94, 98, 255) : IM_COL32(71, 181, 173, 255);
            drawList->AddCircleFilled(position, selected ? 5.0f : stable ? 4.0f : 3.0f, color);
            if (column > 0 && ImGui::IsItemHovered() && ImGui::IsMouseClicked(ImGuiMouseButton_Left))
            {
                const ImVec2 mouse = ImGui::GetIO().MousePos;
                const float  dx    = mouse.x - position.x;
                const float  dy    = mouse.y - position.y;
                if (dx * dx + dy * dy <= 64.0f)
                {
                    ui->selectedMlpLayer    = (int32_t)column - 1;
                    ui->selectedMlpNeuron   = (int32_t)node;
                    ui->diagnosticSelection = DIAGNOSTIC_SELECTION_MLP;
                    ui->graph.signature     = 0;
                }
            }
        }
    }

    const uint32_t selectedColumn = (uint32_t)ui->selectedMlpLayer + 1;
    const uint32_t inputCount     = nodeCounts[selectedColumn - 1];
    const uint32_t outputCount    = nodeCounts[selectedColumn];
    ui->selectedMlpNeuron         = TSNC_CLAMP(ui->selectedMlpNeuron, 0, (int32_t)outputCount - 1);
    const float targetX           = origin.x + columnSpacing * (selectedColumn + 0.5f);
    const float targetY           = origin.y + size.y / (outputCount + 1) * (ui->selectedMlpNeuron + 1);
    const float sourceX           = origin.x + columnSpacing * (selectedColumn - 1 + 0.5f);
    for (uint32_t input = 0; input < inputCount; ++input)
    {
        const float sourceY = origin.y + size.y / (inputCount + 1) * (input + 1);
        bool        stable  = false;
        if (stabilityAvailable && ui->selectedMlpLayer < (int32_t)telemetryLayout->mlpLayerCount)
        {
            const TsncCompressMlpTelemetryLayout* layer = &telemetryLayout->mlpLayers[ui->selectedMlpLayer];
            stable                                      = stabilityCacheContains(&ui->mlpStability, layer->weights.firstValueIndex + input * layer->outputCount + (uint32_t)ui->selectedMlpNeuron);
        }
        drawList->AddLine(ImVec2(sourceX, sourceY), ImVec2(targetX, targetY), stable ? IM_COL32(68, 214, 147, 210) : IM_COL32(63, 91, 97, 100), stable ? 2.0f : 1.0f);
    }

    TsncNetworkLayer* selectedLayer       = layers[ui->selectedMlpLayer];
    TsncValueFormat   format              = TSNC_VALUE_FORMAT_UNKNOWN;
    uint32_t          selectedInputCount  = 0;
    uint32_t          selectedOutputCount = 0;
    void*             weights             = NULL;
    void*             biases              = NULL;
    tsncNetworkLayerGetFormat(selectedLayer, &format);
    tsncNetworkLayerGetInputCount(selectedLayer, &selectedInputCount);
    tsncNetworkLayerGetOutputCount(selectedLayer, &selectedOutputCount);
    tsncNetworkLayerGetWeights(selectedLayer, &weights);
    tsncNetworkLayerGetBiases(selectedLayer, &biases);
    ui->selectedMlpInput = TSNC_CLAMP(ui->selectedMlpInput, 0, (int32_t)selectedInputCount);

    ImGui::SliderInt("Neuron", &ui->selectedMlpNeuron, 0, (int32_t)selectedOutputCount - 1);
    ImGui::SliderInt("Incoming edge", &ui->selectedMlpInput, 0, (int32_t)selectedInputCount, ui->selectedMlpInput == (int32_t)selectedInputCount ? "Bias" : "%d");
    if (weights && biases)
    {
        const float bias = readNetworkValue(biases, format, (uint32_t)ui->selectedMlpNeuron);
        ImGui::Text("Bias: %.7g", bias);
        if (ui->selectedMlpInput < (int32_t)selectedInputCount)
        {
            const uint32_t weightIndex = (uint32_t)ui->selectedMlpInput * selectedOutputCount + (uint32_t)ui->selectedMlpNeuron;
            ImGui::Text("Selected weight: %.7g", readNetworkValue(weights, format, weightIndex));
        }
    }
    ImGui::Combo("Graph mode", &ui->mlpGraphMode, "Exact edge / bias\000Incoming mean\000All incoming\000");
}

static bool refreshLatentTexture(EditorUi* ui)
{
    editorDocumentLock(ui->document);
    if (!ui->document->bundleValid)
    {
        editorDocumentUnlock(ui->document);
        return false;
    }

    uint32_t latentCount = 0;
    tsncTextureBundleGetLatentCount(&ui->document->bundle, &latentCount);
    if (latentCount == 0)
    {
        editorDocumentUnlock(ui->document);
        return false;
    }
    ui->selectedLatent         = TSNC_CLAMP(ui->selectedLatent, 0, (int32_t)latentCount - 1);
    TsncLatentSurface* surface = NULL;
    tsncTextureBundleGetLatentSurfaceAtIndex(&ui->document->bundle, (uint32_t)ui->selectedLatent, &surface);
    uint32_t mipCount = 0;
    tsncLatentSurfaceGetMipCount(surface, &mipCount);
    ui->selectedLatentMip = TSNC_CLAMP(ui->selectedLatentMip, 0, (int32_t)mipCount - 1);
    uint32_t width        = 0;
    uint32_t height       = 0;
    void*    data         = NULL;
    tsncGetMipDimensionsForMipLevel(surface, (uint32_t)ui->selectedLatentMip, &width, &height);
    tsncLatentSurfaceGetDataForMipLevel(surface, (uint32_t)ui->selectedLatentMip, &data);
    const uint64_t generation = ui->document->previewGeneration;

    TsncColorRgba8* pixels = (TsncColorRgba8*)malloc((size_t)width * height * sizeof(TsncColorRgba8));
    if (pixels)
        tsncDecodeBc1Image((const TsncBc1Block*)data, pixels, width, height);
    editorDocumentUnlock(ui->document);
    if (!pixels)
        return false;

    editorRendererUploadRgba8(pixels, width, height, &ui->latentTexture);
    free(pixels);
    ui->latentGeneration = generation;
    ui->loadedLatent     = ui->selectedLatent;
    ui->loadedLatentMip  = ui->selectedLatentMip;
    return true;
}

static bool refreshLatentStabilityTexture(EditorUi* ui)
{
    editorDocumentLock(ui->document);
    const bool                        historyAvailable       = ui->document->trainingHistoryAvailable;
    const bool                        latentHistoryAvailable = ui->document->latentHistoryAvailable;
    const uint32_t                    checkpointCount        = ui->document->telemetryCheckpointCount;
    const TsncCompressTelemetryLayout layout                 = ui->document->telemetryLayout;
    editorDocumentUnlock(ui->document);
    if (!historyAvailable || !latentHistoryAvailable || layout.latentCount == 0)
    {
        releaseStabilityCache(&ui->latentStability);
        editorRendererReleaseTexture(&ui->latentStabilityTexture);
        ui->latentStabilityTextureSignature = 0;
        return false;
    }

    const uint32_t                           latentIndex     = (uint32_t)TSNC_CLAMP(ui->selectedLatent, 0, (int32_t)layout.latentCount - 1);
    const TsncCompressLatentTelemetryLayout* latent          = &layout.latents[latentIndex];
    const uint32_t                           mipIndex        = (uint32_t)TSNC_CLAMP(ui->selectedLatentMip, 0, (int32_t)latent->mipCount - 1);
    const uint32_t                           width           = tsncTextureGetMipDimension(latent->width, mipIndex);
    const uint32_t                           height          = tsncTextureGetMipDimension(latent->height, mipIndex);
    const uint32_t                           blockWidth      = TSNC_ALIGN_UP(width, TSNC_BC1_BLOCK_WIDTH) / TSNC_BC1_BLOCK_WIDTH;
    const uint32_t                           blockHeight     = TSNC_ALIGN_UP(height, TSNC_BC1_BLOCK_HEIGHT) / TSNC_BC1_BLOCK_HEIGHT;
    const uint32_t                           firstValueIndex = latent->values.firstValueIndex + latent->mipValueOffsets[mipIndex];
    const uint32_t                           valueCount      = width * height + blockWidth * blockHeight * 6;

    uint64_t cacheSignature = checkpointCount;
    cacheSignature          = cacheSignature * 131 + (uint32_t)ui->stabilityDuration;
    cacheSignature          = cacheSignature * 131 + latentIndex;
    cacheSignature          = cacheSignature * 131 + mipIndex;
    cacheSignature          = cacheSignature * 131 + firstValueIndex;
    cacheSignature          = cacheSignature * 131 + valueCount;
    if (!refreshStabilityCache(ui, &ui->latentStability, cacheSignature ? cacheSignature : 1, firstValueIndex, valueCount))
        return false;

    uint64_t textureSignature = ui->latentStability.signature * 131 + (uint32_t)ui->selectedLatentComponent;
    if (ui->latentStabilityTextureSignature == textureSignature && ui->latentStabilityTexture.resource)
        return true;

    uint8_t* pixels = (uint8_t*)calloc((size_t)width * height, 4);
    if (!pixels)
        return false;
    for (uint32_t y = 0; y < height; ++y)
    {
        for (uint32_t x = 0; x < width; ++x)
        {
            uint32_t valueOffset = y * width + x;
            if (ui->selectedLatentComponent > 0)
            {
                const uint32_t blockIndex = (y / TSNC_BC1_BLOCK_HEIGHT) * blockWidth + x / TSNC_BC1_BLOCK_WIDTH;
                valueOffset               = width * height + blockIndex * 6 + (uint32_t)ui->selectedLatentComponent - 1;
            }
            if (ui->latentStability.stableValues[valueOffset])
            {
                const size_t pixelOffset = ((size_t)y * width + x) * 4;
                pixels[pixelOffset + 0]  = 44;
                pixels[pixelOffset + 1]  = 220;
                pixels[pixelOffset + 2]  = 156;
                pixels[pixelOffset + 3]  = 112;
            }
        }
    }

    const bool uploaded = editorRendererUploadRgba8(pixels, width, height, &ui->latentStabilityTexture);
    free(pixels);
    if (!uploaded)
        return false;
    ui->latentStabilityTextureSignature = textureSignature;
    return true;
}

static void drawLatentView(EditorUi* ui)
{
    editorDocumentLock(ui->document);
    const bool     bundleValid = ui->document->bundleValid;
    const uint64_t generation  = ui->document->previewGeneration;
    uint32_t       latentCount = 0;
    if (bundleValid)
        tsncTextureBundleGetLatentCount(&ui->document->bundle, &latentCount);
    editorDocumentUnlock(ui->document);
    if (!bundleValid || latentCount == 0)
    {
        ImGui::TextDisabled("No latent surfaces loaded");
        return;
    }

    ImGui::SliderInt("Surface", &ui->selectedLatent, 0, (int32_t)latentCount - 1);
    if (ui->latentGeneration != generation || ui->loadedLatent != ui->selectedLatent || ui->loadedLatentMip != ui->selectedLatentMip || !ui->latentTexture.resource)
        refreshLatentTexture(ui);

    editorDocumentLock(ui->document);
    TsncLatentSurface* surface = NULL;
    tsncTextureBundleGetLatentSurfaceAtIndex(&ui->document->bundle, (uint32_t)ui->selectedLatent, &surface);
    uint32_t mipCount = 0;
    tsncLatentSurfaceGetMipCount(surface, &mipCount);
    editorDocumentUnlock(ui->document);

    const int32_t previousMip = ui->selectedLatentMip;
    ImGui::SliderInt("Mip", &ui->selectedLatentMip, 0, (int32_t)mipCount - 1);
    if (previousMip != ui->selectedLatentMip)
    {
        refreshLatentTexture(ui);
        ui->graph.signature = 0;
    }

    ImGui::Text("Texel: %d, %d", ui->selectedLatentX, ui->selectedLatentY);
    ImGui::Combo("Component", &ui->selectedLatentComponent, "Interpolation\000Endpoint 0 R\000Endpoint 0 G\000Endpoint 0 B\000Endpoint 1 R\000Endpoint 1 G\000Endpoint 1 B\000");
    const bool stabilityAvailable = ui->modelVisualizationMode == MODEL_VISUALIZATION_STABILITY && refreshLatentStabilityTexture(ui);

    ImVec2                uv;
    TextureCanvasGeometry geometry = {};
    if (drawTextureCanvas(ui, &ui->latentTexture, NULL, false, &uv, &geometry))
    {
        ui->selectedLatentX     = TSNC_CLAMP((int32_t)(uv.x * ui->latentTexture.width), 0, (int32_t)ui->latentTexture.width - 1);
        ui->selectedLatentY     = TSNC_CLAMP((int32_t)(uv.y * ui->latentTexture.height), 0, (int32_t)ui->latentTexture.height - 1);
        ui->diagnosticSelection = DIAGNOSTIC_SELECTION_LATENT;
        ui->graph.signature     = 0;
    }
    if (geometry.valid && ui->latentTexture.width > 0 && ui->latentTexture.height > 0)
    {
        ImDrawList* drawList = ImGui::GetWindowDrawList();
        drawList->PushClipRect(geometry.canvasMin, geometry.canvasMax, true);
        if (stabilityAvailable)
            drawList->AddImage(textureReference(&ui->latentStabilityTexture), geometry.imageMin, geometry.imageMax);

        const float cellWidth  = (geometry.imageMax.x - geometry.imageMin.x) / ui->latentTexture.width;
        const float cellHeight = (geometry.imageMax.y - geometry.imageMin.y) / ui->latentTexture.height;
        const float centerX    = geometry.imageMin.x + ((float)ui->selectedLatentX + 0.5f) * cellWidth;
        const float centerY    = geometry.imageMin.y + ((float)ui->selectedLatentY + 0.5f) * cellHeight;
        const float halfWidth  = TSNC_MAX(cellWidth * 0.5f, 3.0f);
        const float halfHeight = TSNC_MAX(cellHeight * 0.5f, 3.0f);
        drawList->AddRect(ImVec2(centerX - halfWidth, centerY - halfHeight), ImVec2(centerX + halfWidth, centerY + halfHeight), IM_COL32(255, 202, 72, 255), 0.0f, 0, 2.0f);
        drawList->PopClipRect();
    }
}

static void drawModelPanel(EditorUi* ui)
{
    ImGui::Begin("Model Inspector");
    editorDocumentLock(ui->document);
    const bool     bundleValid     = ui->document->bundleValid;
    const uint32_t checkpointCount = ui->document->telemetryCheckpointCount;
    editorDocumentUnlock(ui->document);

    int visualizationMode = (int)ui->modelVisualizationMode;
    if (ImGui::Combo("Visualization", &visualizationMode, "Values\000Stability\000"))
        ui->modelVisualizationMode = (ModelVisualizationMode)visualizationMode;
    if (ui->modelVisualizationMode == MODEL_VISUALIZATION_STABILITY)
    {
        const int32_t maximumDuration = (int32_t)TSNC_MAX(2u, TSNC_MIN(checkpointCount, 64u));
        ui->stabilityDuration         = TSNC_CLAMP(ui->stabilityDuration, 2, maximumDuration);
        ImGui::SliderInt("Stable window", &ui->stabilityDuration, 2, maximumDuration, "%d checkpoints");
    }

    if (bundleValid && ImGui::BeginTabBar("Model views"))
    {
        if (ImGui::BeginTabItem("MLP"))
        {
            TsncCompressTelemetryLayout telemetryLayout    = {};
            const bool                  stabilityAvailable = ui->modelVisualizationMode == MODEL_VISUALIZATION_STABILITY && refreshMlpStability(ui, &telemetryLayout);
            editorDocumentLock(ui->document);
            if (ui->document->bundleValid)
                drawMlpGraph(ui, &ui->document->bundle, &telemetryLayout, stabilityAvailable);
            editorDocumentUnlock(ui->document);
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("Latents"))
        {
            drawLatentView(ui);
            ImGui::EndTabItem();
        }
        ImGui::EndTabBar();
    }
    else if (!bundleValid)
    {
        ImGui::TextDisabled("No model loaded");
    }
    ImGui::End();
}

static uint64_t graphSignature(EditorUi* ui, uint32_t checkpointCount)
{
    uint64_t signature = checkpointCount;
    signature          = signature * 131 + (uint32_t)ui->diagnosticSelection;
    signature          = signature * 131 + (uint32_t)ui->selectedMlpLayer;
    signature          = signature * 131 + (uint32_t)ui->selectedMlpNeuron;
    signature          = signature * 131 + (uint32_t)ui->selectedMlpInput;
    signature          = signature * 131 + (uint32_t)ui->mlpGraphMode;
    signature          = signature * 131 + (uint32_t)ui->selectedLatent;
    signature          = signature * 131 + (uint32_t)ui->selectedLatentMip;
    signature          = signature * 131 + (uint32_t)ui->selectedLatentX;
    signature          = signature * 131 + (uint32_t)ui->selectedLatentY;
    signature          = signature * 131 + (uint32_t)ui->selectedLatentComponent;
    return signature ? signature : 1;
}

static bool refreshGraph(EditorUi* ui)
{
    editorDocumentLock(ui->document);
    const bool                        historyAvailable       = ui->document->trainingHistoryAvailable;
    const bool                        mlpHistoryAvailable    = ui->document->mlpHistoryAvailable;
    const bool                        latentHistoryAvailable = ui->document->latentHistoryAvailable;
    const uint32_t                    checkpointCount        = ui->document->telemetryCheckpointCount;
    const TsncCompressTelemetryLayout layout                 = ui->document->telemetryLayout;
    editorDocumentUnlock(ui->document);

    const bool selectedHistoryAvailable = ui->diagnosticSelection == DIAGNOSTIC_SELECTION_MLP ? mlpHistoryAvailable : latentHistoryAvailable;
    if (!historyAvailable || !selectedHistoryAvailable || checkpointCount == 0)
    {
        releaseGraph(&ui->graph);
        return false;
    }

    const uint64_t signature = graphSignature(ui, checkpointCount);
    if (ui->graph.signature == signature)
        return ui->graph.set.pointCount > 0;

    releaseGraph(&ui->graph);
    uint32_t indices[MAX_NEURON_INPUTS] = {};
    uint32_t indexCount                 = 0;
    bool     aggregate                  = false;

    if (ui->diagnosticSelection == DIAGNOSTIC_SELECTION_MLP)
    {
        const uint32_t                        layerIndex = (uint32_t)TSNC_CLAMP(ui->selectedMlpLayer, 0, (int32_t)layout.mlpLayerCount - 1);
        const TsncCompressMlpTelemetryLayout* layer      = &layout.mlpLayers[layerIndex];
        const uint32_t                        neuron     = (uint32_t)TSNC_CLAMP(ui->selectedMlpNeuron, 0, (int32_t)layer->outputCount - 1);
        if (ui->mlpGraphMode == 0)
        {
            const uint32_t input  = (uint32_t)TSNC_CLAMP(ui->selectedMlpInput, 0, (int32_t)layer->inputCount);
            indices[indexCount++] = input == layer->inputCount ? layer->biases.firstValueIndex + neuron : layer->weights.firstValueIndex + input * layer->outputCount + neuron;
        }
        else
        {
            for (uint32_t input = 0; input < layer->inputCount; ++input)
                indices[indexCount++] = layer->weights.firstValueIndex + input * layer->outputCount + neuron;
            indices[indexCount++] = layer->biases.firstValueIndex + neuron;
            aggregate             = ui->mlpGraphMode == 1;
        }
    }
    else
    {
        const uint32_t                           latentIndex = (uint32_t)TSNC_CLAMP(ui->selectedLatent, 0, (int32_t)layout.latentCount - 1);
        const TsncCompressLatentTelemetryLayout* latent      = &layout.latents[latentIndex];
        const uint32_t                           mip         = (uint32_t)TSNC_CLAMP(ui->selectedLatentMip, 0, (int32_t)latent->mipCount - 1);
        const uint32_t                           width       = tsncTextureGetMipDimension(latent->width, mip);
        const uint32_t                           height      = tsncTextureGetMipDimension(latent->height, mip);
        const uint32_t                           x           = (uint32_t)TSNC_CLAMP(ui->selectedLatentX, 0, (int32_t)width - 1);
        const uint32_t                           y           = (uint32_t)TSNC_CLAMP(ui->selectedLatentY, 0, (int32_t)height - 1);
        const uint32_t                           base        = latent->values.firstValueIndex + latent->mipValueOffsets[mip];
        if (ui->selectedLatentComponent == 0)
        {
            indices[indexCount++] = base + y * width + x;
        }
        else
        {
            const uint32_t blockWidth = TSNC_ALIGN_UP(width, TSNC_BC1_BLOCK_WIDTH) / TSNC_BC1_BLOCK_WIDTH;
            const uint32_t blockIndex = (y / TSNC_BC1_BLOCK_HEIGHT) * blockWidth + x / TSNC_BC1_BLOCK_WIDTH;
            indices[indexCount++]     = base + width * height + blockIndex * 6 + (uint32_t)ui->selectedLatentComponent - 1;
        }
    }

    if (!editorDocumentReadTelemetrySet(ui->document, indices, indexCount, &ui->graph.set))
        return false;

    ui->graph.aggregate = aggregate;
    if (aggregate)
    {
        ui->graph.aggregateValues = (TsncCompressTelemetryValue*)calloc(ui->graph.set.pointCount, sizeof(TsncCompressTelemetryValue));
        if (!ui->graph.aggregateValues)
        {
            releaseGraph(&ui->graph);
            return false;
        }
        for (uint32_t series = 0; series < ui->graph.set.seriesCount; ++series)
        {
            for (uint32_t point = 0; point < ui->graph.set.pointCount; ++point)
            {
                const TsncCompressTelemetryValue* source      = &ui->graph.set.values[(size_t)series * ui->graph.set.pointCount + point];
                TsncCompressTelemetryValue*       destination = &ui->graph.aggregateValues[point];
                destination->value += source->value / ui->graph.set.seriesCount;
                destination->gradient += source->gradient / ui->graph.set.seriesCount;
                destination->firstMoment += source->firstMoment / ui->graph.set.seriesCount;
                destination->secondMoment += source->secondMoment / ui->graph.set.seriesCount;
                destination->delta += source->delta / ui->graph.set.seriesCount;
            }
        }
    }
    ui->graph.signature = signature;
    return true;
}

static float metricValue(const TsncCompressTelemetryValue* value, uint32_t metric)
{
    if (metric == 0)
        return value->value;
    if (metric == 1)
        return value->gradient;
    if (metric == 2)
        return value->firstMoment;
    if (metric == 3)
        return value->secondMoment;
    return value->delta;
}

static void drawMetricPlot(EditorUi* ui, const char* label, uint32_t metric)
{
    ImGui::TextUnformatted(label);
    const ImVec2 size(ImGui::GetContentRegionAvail().x, 105.0f);
    char         identifier[64];
    sprintf_s(identifier, "##%s", label);
    ImGui::InvisibleButton(identifier, size);
    const ImVec2 minimum  = ImGui::GetItemRectMin();
    const ImVec2 maximum  = ImGui::GetItemRectMax();
    ImDrawList*  drawList = ImGui::GetWindowDrawList();
    drawList->AddRectFilled(minimum, maximum, IM_COL32(13, 17, 20, 255), 3.0f);

    const uint32_t seriesCount  = ui->graph.aggregate ? 1 : ui->graph.set.seriesCount;
    float          valueMinimum = FLT_MAX;
    float          valueMaximum = -FLT_MAX;
    for (uint32_t series = 0; series < seriesCount; ++series)
    {
        for (uint32_t point = 0; point < ui->graph.set.pointCount; ++point)
        {
            const TsncCompressTelemetryValue* values = ui->graph.aggregate ? ui->graph.aggregateValues : ui->graph.set.values + (size_t)series * ui->graph.set.pointCount;
            const float                       value  = metricValue(&values[point], metric);
            valueMinimum                             = TSNC_MIN(valueMinimum, value);
            valueMaximum                             = TSNC_MAX(valueMaximum, value);
        }
    }
    if (valueMinimum == FLT_MAX)
        return;
    if (fabsf(valueMaximum - valueMinimum) < 1.0e-12f)
    {
        valueMinimum -= 1.0f;
        valueMaximum += 1.0f;
    }

    drawList->PushClipRect(minimum, maximum, true);
    for (uint32_t series = 0; series < seriesCount; ++series)
    {
        const TsncCompressTelemetryValue* values = ui->graph.aggregate ? ui->graph.aggregateValues : ui->graph.set.values + (size_t)series * ui->graph.set.pointCount;
        const ImU32                       color  = ImColor::HSV(seriesCount > 1 ? (float)series / seriesCount : 0.48f, 0.65f, 0.95f);
        for (uint32_t point = 1; point < ui->graph.set.pointCount; ++point)
        {
            const float x0     = minimum.x + (maximum.x - minimum.x) * (float)(point - 1) / TSNC_MAX(ui->graph.set.pointCount - 1, 1u);
            const float x1     = minimum.x + (maximum.x - minimum.x) * (float)point / TSNC_MAX(ui->graph.set.pointCount - 1, 1u);
            const float y0     = maximum.y - (maximum.y - minimum.y) * (metricValue(&values[point - 1], metric) - valueMinimum) / (valueMaximum - valueMinimum);
            const float y1     = maximum.y - (maximum.y - minimum.y) * (metricValue(&values[point], metric) - valueMinimum) / (valueMaximum - valueMinimum);
            const bool  stable = editorTelemetryValueIsStable(values, ui->graph.set.pointCount, point, (uint32_t)ui->stabilityDuration);
            drawList->AddLine(ImVec2(x0, y0), ImVec2(x1, y1), stable ? IM_COL32(68, 214, 147, 255) : color, stable ? 2.5f : seriesCount > 12 ? 1.0f : 1.5f);
        }
    }
    drawList->PopClipRect();
    char range[96];
    sprintf_s(range, "%.4g .. %.4g", valueMinimum, valueMaximum);
    drawList->AddText(ImVec2(minimum.x + 6.0f, minimum.y + 5.0f), IM_COL32(190, 202, 205, 230), range);
}

static void drawDiagnosticsPanel(EditorUi* ui)
{
    ImGui::Begin("Training Diagnostics");
    editorDocumentLock(ui->document);
    const bool     historyAvailable         = ui->document->trainingHistoryAvailable;
    const bool     selectedHistoryAvailable = ui->diagnosticSelection == DIAGNOSTIC_SELECTION_MLP ? ui->document->mlpHistoryAvailable : ui->document->latentHistoryAvailable;
    const bool     bundleMode               = ui->document->mode == EDITOR_DOCUMENT_BUNDLE;
    const uint32_t checkpointCount          = ui->document->telemetryCheckpointCount;
    editorDocumentUnlock(ui->document);

    if (!historyAvailable)
    {
        ImGui::TextDisabled(bundleMode ? "Training history is not stored in TSNC files" : "No training history available");
        ImGui::End();
        return;
    }
    if (!selectedHistoryAvailable)
    {
        ImGui::TextDisabled(ui->diagnosticSelection == DIAGNOSTIC_SELECTION_MLP ? "MLP history collection was disabled" : "Latent history collection was disabled");
        ImGui::End();
        return;
    }
    ImGui::Text("%u checkpoint%s", checkpointCount, checkpointCount == 1 ? "" : "s");
    const int32_t maximumDuration = (int32_t)TSNC_MAX(2u, TSNC_MIN(checkpointCount, 64u));
    ui->stabilityDuration         = TSNC_CLAMP(ui->stabilityDuration, 2, maximumDuration);
    ImGui::SliderInt("Stable window", &ui->stabilityDuration, 2, maximumDuration, "%d checkpoints");
    if (refreshGraph(ui))
    {
        drawMetricPlot(ui, "Value", 0);
        drawMetricPlot(ui, "Gradient", 1);
        drawMetricPlot(ui, "First moment", 2);
        drawMetricPlot(ui, "Second moment", 3);
        drawMetricPlot(ui, "Applied delta", 4);
    }
    ImGui::End();
}

static void drawStatusBar(EditorUi* ui)
{
    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(ImVec2(viewport->WorkPos.x, viewport->WorkPos.y + viewport->WorkSize.y - 26.0f));
    ImGui::SetNextWindowSize(ImVec2(viewport->WorkSize.x, 26.0f));
    ImGui::Begin("##status", NULL, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoNav);
    editorDocumentLock(ui->document);
    ImGui::TextUnformatted(ui->document->statusMessage);
    editorDocumentUnlock(ui->document);
    ImGui::End();
}

EditorUi* editorUiCreate(EditorDocument* document, HWND window)
{
    EditorUi* ui = (EditorUi*)calloc(1, sizeof(EditorUi));
    if (!ui)
        return NULL;
    ui->document               = document;
    ui->window                 = window;
    ui->previewLeftSource      = PREVIEW_SOURCE_OUTPUT;
    ui->previewRightSource     = PREVIEW_SOURCE_INPUT;
    ui->previewZoom            = 1.0f;
    ui->compareSplit           = 0.5f;
    ui->loadedLatent           = -1;
    ui->loadedLatentMip        = -1;
    ui->stabilityDuration      = 5;
    ui->inputStorageFormats[0] = EDITOR_STORAGE_FORMAT_BC7;
    ui->inputStorageFormats[1] = EDITOR_STORAGE_FORMAT_BC5;
    ui->inputStorageFormats[2] = EDITOR_STORAGE_FORMAT_BC1;
    ui->inputStorageFormats[3] = EDITOR_STORAGE_FORMAT_BC7;
    for (uint32_t imageIndex = 0; imageIndex < EDITOR_MAX_IMAGES; ++imageIndex)
        ui->previewTextureMips[imageIndex] = UINT32_MAX;
    return ui;
}

void editorUiDestroy(EditorUi* ui)
{
    if (!ui)
        return;
    for (uint32_t index = 0; index < EDITOR_MAX_IMAGES; ++index)
    {
        editorRendererReleaseTexture(&ui->originalTextures[index]);
        editorRendererReleaseTexture(&ui->previewTextures[index]);
        editorRendererReleaseTexture(&ui->errorTextures[index]);
        releasePreviewPixels(ui, index);
    }
    editorRendererReleaseTexture(&ui->latentTexture);
    editorRendererReleaseTexture(&ui->latentStabilityTexture);
    releaseGraph(&ui->graph);
    releaseStabilityCache(&ui->mlpStability);
    releaseStabilityCache(&ui->latentStability);
    free(ui);
}

void editorUiSubmitDroppedPath(EditorUi* ui, const char* path)
{
    if (!ui || !path)
        return;
    submitPath(ui, hasExtension(path, ".tsnc") ? PATH_ACTION_OPEN_BUNDLE : PATH_ACTION_ADD_IMAGE, path);
}

static void drawEditorDockSpace(void)
{
    const ImGuiViewport* viewport    = ImGui::GetMainViewport();
    const ImGuiID        dockspaceId = ImHashStr("EditorDockSpace");
    if (!ImGui::DockBuilderGetNode(dockspaceId))
    {
        ImGui::DockBuilderAddNode(dockspaceId, ImGuiDockNodeFlags_DockSpace);
        ImGui::DockBuilderSetNodePos(dockspaceId, viewport->WorkPos);
        ImGui::DockBuilderSetNodeSize(dockspaceId, viewport->WorkSize);

        ImGuiID centerId = dockspaceId;
        ImGuiID leftId   = 0;
        ImGuiID rightId  = 0;
        ImGui::DockBuilderSplitNode(centerId, ImGuiDir_Left, 0.24f, &leftId, &centerId);
        ImGui::DockBuilderSplitNode(centerId, ImGuiDir_Right, 0.36f, &rightId, &centerId);

        ImGuiID textureSetId  = leftId;
        ImGuiID compressionId = 0;
        ImGui::DockBuilderSplitNode(textureSetId, ImGuiDir_Down, 0.58f, &compressionId, &textureSetId);

        ImGuiID modelInspectorId = rightId;
        ImGuiID diagnosticsId    = 0;
        ImGui::DockBuilderSplitNode(modelInspectorId, ImGuiDir_Down, 0.45f, &diagnosticsId, &modelInspectorId);

        ImGui::DockBuilderDockWindow("Texture Set", textureSetId);
        ImGui::DockBuilderDockWindow("Compression", compressionId);
        ImGui::DockBuilderDockWindow("Preview", centerId);
        ImGui::DockBuilderDockWindow("Model Inspector", modelInspectorId);
        ImGui::DockBuilderDockWindow("Training Diagnostics", diagnosticsId);
        ImGui::DockBuilderFinish(dockspaceId);
    }

    ImGui::DockSpaceOverViewport(dockspaceId, viewport, ImGuiDockNodeFlags_PassthruCentralNode);
}

void editorUiDraw(EditorUi* ui)
{
    consumePreviews(ui);
    drawMainMenu(ui);
    drawEditorDockSpace();
    drawTextureSetPanel(ui);
    drawCompressionPanel(ui);
    drawPreviewPanel(ui);
    drawModelPanel(ui);
    drawDiagnosticsPanel(ui);
    drawStatusBar(ui);
    drawPathPopup(ui);
    drawLoadingModal(ui);
}
