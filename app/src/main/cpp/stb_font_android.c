#include "stb_font_android.h"
#include <stdlib.h>
#include <android/log.h>

#define LOG_TAG "stb_font_android"
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, LOG_TAG, __VA_ARGS__)

static int read_font_asset(AAssetManager* asset_manager, const char* filename, stb_font_memory_t* memory) {
    AAsset* asset = AAssetManager_open(asset_manager, filename, AASSET_MODE_BUFFER);
    if (!asset) {
        LOGE("Failed to open asset: %s", filename);
        return -1;
    }

    off_t size = AAsset_getLength(asset);
    if (size <= 0) {
        LOGE("Invalid asset size: %s", filename);
        AAsset_close(asset);
        return -1;
    }

    if (stb_font_memory_alloc(memory, (size_t)size) != 0) {
        LOGE("Failed to allocate memory for font asset: %s", filename);
        AAsset_close(asset);
        return -1;
    }

    int read = AAsset_read(asset, memory->data, (size_t)size);
    AAsset_close(asset);

    if (read != size) {
        LOGE("Failed to read asset: %s", filename);
        stb_font_memory_free(memory);
        return -1;
    }

    return 0;
}

int stb_font_load_from_asset(stb_font_cache_t* cache,
                            AAssetManager* asset_manager,
                            const char* filename,
                            int index) {
    if (!cache || !asset_manager || !filename) return -1;

    stb_font_memory_t memory = {0};
    if (read_font_asset(asset_manager, filename, &memory) != 0) return -1;

    int ret = stb_font_load_managed(cache, &memory, index);
    if (ret != 0) {
        stb_font_memory_free(&memory);
        return -1;
    }
    return 0;
}

int stb_font_add_from_asset(stb_font_cache_t* cache,
                           AAssetManager* asset_manager,
                           const char* filename,
                           int index) {
    if (!cache || !asset_manager || !filename) return -1;

    stb_font_memory_t memory = {0};
    if (read_font_asset(asset_manager, filename, &memory) != 0) return -1;

    int ret = stb_font_add_managed(cache, &memory, index);
    if (ret != 0) {
        stb_font_memory_free(&memory);
        return -1;
    }
    return 0;
}

int stb_font_add_format_from_asset(stb_font_cache_t* cache,
                                  uint8_t format_mask,
                                  AAssetManager* asset_manager,
                                  const char* filename,
                                  int index) {
    if (!cache || !asset_manager || !filename) return -1;

    stb_font_memory_t memory = {0};
    if (read_font_asset(asset_manager, filename, &memory) != 0) return -1;

    int ret = stb_font_add_format_font_managed(cache, format_mask, &memory, index);
    if (ret != 0) {
        stb_font_memory_free(&memory);
        return -1;
    }
    return 0;
}
