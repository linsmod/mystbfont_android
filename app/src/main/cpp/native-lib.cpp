#include <jni.h>
#include <string>
#include <android/asset_manager.h>
#include <android/asset_manager_jni.h>
#include <android/bitmap.h>
#include <android/log.h>
#include "stb_font_cache.h"
#include "stb_font_android.h"
#include "gles2_render.h"

#define LOG_TAG "stb_font_native"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, LOG_TAG, __VA_ARGS__)

// Simple Bitmap Renderer Implementation
typedef struct {
    void* pixels;
    int width;
    int height;
    int stride;
} bitmap_context_t;

// Minimal ops for rendering to a memory buffer (Bitmap)
static void* bitmap_create_texture_from_rgba(void* ctx, unsigned char* rgba, int width, int height, int pitch) {
    // Create a copy of the RGBA data for the texture
    auto* copy = (unsigned char*)malloc(height * pitch);
    if (copy) {
        memcpy(copy, rgba, height * pitch);
    }
    return copy;
}

static void bitmap_destroy_texture(void* ctx, void* texture) {
    free(texture);
}

static void bitmap_render_copy(void* ctx, void* texture, int x, int y, int w, int h) {
    auto* bctx = (bitmap_context_t*)ctx;
    auto* glyph_pixels = (unsigned char*)texture;
    auto* dst_pixels = (uint32_t*)bctx->pixels;

    for (int i = 0; i < h; ++i) {
        int target_y = y + i;
        if (target_y < 0 || target_y >= bctx->height) continue;

        for (int j = 0; j < w; ++j) {
            int target_x = x + j;
            if (target_x < 0 || target_x >= bctx->width) continue;

            // Simple alpha blending
            unsigned char a = glyph_pixels[(i * w + j) * 4 + 3];
            if (a == 0) continue;

            uint32_t* dst = &dst_pixels[target_y * (bctx->stride / 4) + target_x];

            // Simple alpha blending for black text on white background
            if (a == 255) {
                *dst = 0xFF000000; // Black
            } else {
                unsigned char inv_a = 255 - a;
                // Simple lerp: color = 0 * (a/255) + 255 * (inv_a/255)
                unsigned char c = inv_a;
                *dst = 0xFF000000 | (c << 16) | (c << 8) | c;
            }
        }
    }
}

static texture_renderer_ops_t bitmap_ops = {
    .create_texture_from_rgba = bitmap_create_texture_from_rgba,
    .destroy_texture = bitmap_destroy_texture,
    .render_copy = bitmap_render_copy,
};

extern "C" JNIEXPORT jlong JNICALL
Java_com_example_myapplication_MainActivity_initFontCache(JNIEnv* env, jobject thiz, jobject asset_manager, jstring font_path, jint size) {
    auto* am = AAssetManager_fromJava(env, asset_manager);
    const char* path = env->GetStringUTFChars(font_path, nullptr);

    auto* cache = stb_font_cache_create(&bitmap_ops, nullptr);
    if (cache) {
        stb_font_cache_set_face_size(cache, size);
        if (stb_font_load_from_asset(cache, am, path, 0) != 0) {
            stb_font_cache_destroy(cache);
            cache = nullptr;
            LOGE("Failed to load font from asset: %s", path);
        }
    }

    env->ReleaseStringUTFChars(font_path, path);
    return (jlong)cache;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_example_myapplication_MainActivity_addFontFallback(JNIEnv* env, jobject thiz, jlong cache_ptr, jobject asset_manager, jstring font_path) {
    auto* cache = (stb_font_cache_t*)cache_ptr;
    auto* am = AAssetManager_fromJava(env, asset_manager);
    if (!cache || !am) return JNI_FALSE;

    const char* path = env->GetStringUTFChars(font_path, nullptr);
    int ret = stb_font_add_from_asset(cache, am, path, 0);
    env->ReleaseStringUTFChars(font_path, path);

    return ret == 0 ? JNI_TRUE : JNI_FALSE;
}

extern "C" JNIEXPORT void JNICALL
Java_com_example_myapplication_MainActivity_renderText(JNIEnv* env, jobject thiz, jlong cache_ptr, jobject bitmap, jstring text, jint x, jint y) {
    auto* cache = (stb_font_cache_t*)cache_ptr;
    if (!cache) return;

    AndroidBitmapInfo info;
    void* pixels;
    if (AndroidBitmap_getInfo(env, bitmap, &info) < 0) return;
    if (AndroidBitmap_lockPixels(env, bitmap, &pixels) < 0) return;

    bitmap_context_t bctx = { pixels, (int)info.width, (int)info.height, (int)info.stride };
    cache->ops_ctx = &bctx;

    const char* str = env->GetStringUTFChars(text, nullptr);
    stb_font_draw_text(cache, x, y, str, -1);
    env->ReleaseStringUTFChars(text, str);

    AndroidBitmap_unlockPixels(env, bitmap);
}

extern "C" JNIEXPORT void JNICALL
Java_com_example_myapplication_MainActivity_destroyFontCache(JNIEnv* env, jobject thiz, jlong cache_ptr) {
    auto* cache = (stb_font_cache_t*)cache_ptr;
    if (cache) {
        stb_font_cache_destroy(cache);
    }
}

extern "C" JNIEXPORT jstring JNICALL
Java_com_example_myapplication_MainActivity_stringFromJNI(
        JNIEnv* env,
        jobject /* this */) {
    std::string hello = "stb_font_c Multilingual Demo";
    return env->NewStringUTF(hello.c_str());
}

/*=============================================================================
 * GLES2 Rendering Functions
 *===========================================================================*/

extern "C" JNIEXPORT jlong JNICALL
Java_com_example_myapplication_MainActivity_createGLES2Renderer(JNIEnv* env, jobject thiz) {
    gles2_renderer_t* renderer = gles2_create_renderer();
    return (jlong)renderer;
}

extern "C" JNIEXPORT void JNICALL
Java_com_example_myapplication_MainActivity_destroyGLES2Renderer(JNIEnv* env, jobject thiz, jlong renderer_ptr) {
    gles2_renderer_t* renderer = (gles2_renderer_t*)renderer_ptr;
    if (renderer) {
        gles2_destroy_renderer(renderer);
    }
}

extern "C" JNIEXPORT jlong JNICALL
Java_com_example_myapplication_MainActivity_initFontCacheGLES2(JNIEnv* env, jobject thiz,
                                                                jlong renderer_ptr,
                                                                jobject asset_manager,
                                                                jstring font_path,
                                                                jint size) {
    gles2_renderer_t* renderer = (gles2_renderer_t*)renderer_ptr;
    if (!renderer) return 0;

    auto* am = AAssetManager_fromJava(env, asset_manager);
    const char* path = env->GetStringUTFChars(font_path, nullptr);

    const texture_renderer_ops_t* ops = gles2_get_renderer_ops(renderer);
    auto* cache = stb_font_cache_create(ops, renderer);

    if (cache) {
        stb_font_cache_set_face_size(cache, size);
        if (stb_font_load_from_asset(cache, am, path, 0) != 0) {
            stb_font_cache_destroy(cache);
            cache = nullptr;
            LOGE("Failed to load font from asset: %s", path);
        }
    }

    env->ReleaseStringUTFChars(font_path, path);
    return (jlong)cache;
}

extern "C" JNIEXPORT void JNICALL
Java_com_example_myapplication_MainActivity_renderTextGLES2(JNIEnv* env, jobject thiz,
                                                             jlong cache_ptr,
                                                             jstring text,
                                                             jint x, jint y,
                                                             jint width, jint height) {
    auto* cache = (stb_font_cache_t*)cache_ptr;
    if (!cache) return;

    gles2_renderer_t* renderer = (gles2_renderer_t*)cache->ops_ctx;
    if (!renderer) return;

    gles2_begin_frame(renderer, width, height);

    const char* str = env->GetStringUTFChars(text, nullptr);
    stb_font_draw_text(cache, x, y, str, -1);
    env->ReleaseStringUTFChars(text, str);

    gles2_end_frame(renderer);
}

/*=============================================================================
 * FontRenderer Native Methods
 *===========================================================================*/

extern "C" JNIEXPORT jlong JNICALL
Java_com_example_myapplication_FontRenderer_createGLES2Renderer(JNIEnv* env, jobject thiz) {
    gles2_renderer_t* renderer = gles2_create_renderer();
    return (jlong)renderer;
}

extern "C" JNIEXPORT void JNICALL
Java_com_example_myapplication_FontRenderer_destroyGLES2Renderer(JNIEnv* env, jobject thiz, jlong renderer_ptr) {
    gles2_renderer_t* renderer = (gles2_renderer_t*)renderer_ptr;
    if (renderer) {
        gles2_destroy_renderer(renderer);
    }
}

extern "C" JNIEXPORT jlong JNICALL
Java_com_example_myapplication_FontRenderer_initFontCacheGLES2(JNIEnv* env, jobject thiz,
                                                               jlong renderer_ptr,
                                                               jobject asset_manager,
                                                               jstring font_path,
                                                               jint size) {
    gles2_renderer_t* renderer = (gles2_renderer_t*)renderer_ptr;
    if (!renderer) return 0;

    auto* am = AAssetManager_fromJava(env, asset_manager);
    const char* path = env->GetStringUTFChars(font_path, nullptr);

    const texture_renderer_ops_t* ops = gles2_get_renderer_ops(renderer);
    auto* cache = stb_font_cache_create(ops, renderer);

    if (cache) {
        stb_font_cache_set_face_size(cache, size);
        if (stb_font_load_from_asset(cache, am, path, 0) != 0) {
            stb_font_cache_destroy(cache);
            cache = nullptr;
            LOGE("Failed to load font from asset: %s", path);
        }
    }

    env->ReleaseStringUTFChars(font_path, path);
    return (jlong)cache;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_example_myapplication_FontRenderer_addFontFallbackGLES2(JNIEnv* env, jobject thiz,
                                                                 jlong cache_ptr,
                                                                 jobject asset_manager,
                                                                 jstring font_path) {
    auto* cache = (stb_font_cache_t*)cache_ptr;
    auto* am = AAssetManager_fromJava(env, asset_manager);
    if (!cache || !am) return JNI_FALSE;

    const char* path = env->GetStringUTFChars(font_path, nullptr);
    int ret = stb_font_add_from_asset(cache, am, path, 0);
    env->ReleaseStringUTFChars(font_path, path);

    return ret == 0 ? JNI_TRUE : JNI_FALSE;
}

extern "C" JNIEXPORT void JNICALL
Java_com_example_myapplication_FontRenderer_renderTextGLES2(JNIEnv* env, jobject thiz,
                                                           jlong cache_ptr,
                                                           jstring text,
                                                           jint x, jint y,
                                                           jint width, jint height) {
    auto* cache = (stb_font_cache_t*)cache_ptr;
    if (!cache) return;

    gles2_renderer_t* renderer = (gles2_renderer_t*)cache->ops_ctx;
    if (!renderer) return;

    gles2_begin_frame(renderer, width, height);

    const char* str = env->GetStringUTFChars(text, nullptr);
    stb_font_draw_text(cache, x, y, str, -1);
    env->ReleaseStringUTFChars(text, str);

    gles2_end_frame(renderer);
}

extern "C" JNIEXPORT void JNICALL
Java_com_example_myapplication_FontRenderer_destroyFontCacheGLES2(JNIEnv* env, jobject thiz,
                                                                  jlong cache_ptr) {
    auto* cache = (stb_font_cache_t*)cache_ptr;
    if (cache) {
        stb_font_cache_destroy(cache);
    }
}
