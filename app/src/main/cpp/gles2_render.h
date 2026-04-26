#ifndef GLES2_RENDER_H
#define GLES2_RENDER_H

#include <GLES2/gl2.h>
#include "stb_font_cache.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief GLES2 renderer context
 */
typedef struct {
    GLuint shader_program;
    GLuint position_attrib;
    GLuint texcoord_attrib;
    GLuint texture_uniform;
    GLuint color_uniform;
    GLuint projection_uniform;
    float projection_matrix[16];
} gles2_renderer_t;

/**
 * @brief GLES2 texture wrapper
 */
typedef struct {
    GLuint texture_id;
    int width;
    int height;
} gles2_texture_t;

/**
 * @brief Create GLES2 renderer
 * @return Pointer to renderer context, or NULL on failure
 */
gles2_renderer_t* gles2_create_renderer(void);

/**
 * @brief Destroy GLES2 renderer
 * @param renderer Renderer context
 */
void gles2_destroy_renderer(gles2_renderer_t* renderer);

/**
 * @brief Get texture renderer ops for GLES2
 * @param renderer GLES2 renderer context
 * @return Pointer to texture_renderer_ops_t
 */
const texture_renderer_ops_t* gles2_get_renderer_ops(gles2_renderer_t* renderer);

/**
 * @brief Begin rendering frame
 * @param renderer GLES2 renderer context
 * @param width Viewport width
 * @param height Viewport height
 */
void gles2_begin_frame(gles2_renderer_t* renderer, int width, int height);

/**
 * @brief End rendering frame
 * @param renderer GLES2 renderer context
 */
void gles2_end_frame(gles2_renderer_t* renderer);

#ifdef __cplusplus
}
#endif

#endif // GLES2_RENDER_H
