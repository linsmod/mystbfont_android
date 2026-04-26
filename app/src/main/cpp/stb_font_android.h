#ifndef STB_FONT_ANDROID_H
#define STB_FONT_ANDROID_H

#include <jni.h>
#include <android/asset_manager.h>
#include "stb_font_cache.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Load a font from Android assets
 * @param cache Font cache
 * @param asset_manager Android AssetManager
 * @param filename Asset path
 * @param index Font index (usually 0)
 * @return 0 on success, non-zero on failure
 */
int stb_font_load_from_asset(stb_font_cache_t* cache,
                            AAssetManager* asset_manager,
                            const char* filename,
                            int index);

/**
 * @brief Add a fallback font from Android assets
 */
int stb_font_add_from_asset(stb_font_cache_t* cache,
                           AAssetManager* asset_manager,
                           const char* filename,
                           int index);

/**
 * @brief Add a format variant from Android assets
 */
int stb_font_add_format_from_asset(stb_font_cache_t* cache,
                                  uint8_t format_mask,
                                  AAssetManager* asset_manager,
                                  const char* filename,
                                  int index);

#ifdef __cplusplus
}
#endif

#endif // STB_FONT_ANDROID_H
