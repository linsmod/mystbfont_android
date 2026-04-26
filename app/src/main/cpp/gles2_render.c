#include "gles2_render.h"
#include <stdlib.h>
#include <string.h>
#include <android/log.h>

#define LOG_TAG "gles2_render"
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, LOG_TAG, __VA_ARGS__)

/* Vertex shader */
static const char* vertex_shader_source =
    "attribute vec2 a_position;\n"
    "attribute vec2 a_texcoord;\n"
    "uniform mat4 u_projection;\n"
    "varying vec2 v_texcoord;\n"
    "void main() {\n"
    "    gl_Position = u_projection * vec4(a_position, 0.0, 1.0);\n"
    "    v_texcoord = a_texcoord;\n"
    "}\n";

/* Fragment shader */
static const char* fragment_shader_source =
    "precision mediump float;\n"
    "uniform sampler2D u_texture;\n"
    "uniform vec4 u_color;\n"
    "varying vec2 v_texcoord;\n"
    "void main() {\n"
    "    vec4 tex_color = texture2D(u_texture, v_texcoord);\n"
    "    gl_FragColor = tex_color * u_color;\n"
    "}\n";

/* Compile shader */
static GLuint compile_shader(GLenum type, const char* source) {
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, NULL);
    glCompileShader(shader);

    GLint compiled;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);
    if (!compiled) {
        GLint log_length;
        glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &log_length);
        char* log = (char*)malloc(log_length);
        glGetShaderInfoLog(shader, log_length, NULL, log);
        LOGE("Shader compile error: %s", log);
        free(log);
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}

/* Create shader program */
static GLuint create_program(const char* vertex_source, const char* fragment_source) {
    GLuint vertex_shader = compile_shader(GL_VERTEX_SHADER, vertex_source);
    if (!vertex_shader) return 0;

    GLuint fragment_shader = compile_shader(GL_FRAGMENT_SHADER, fragment_source);
    if (!fragment_shader) {
        glDeleteShader(vertex_shader);
        return 0;
    }

    GLuint program = glCreateProgram();
    glAttachShader(program, vertex_shader);
    glAttachShader(program, fragment_shader);
    glLinkProgram(program);

    GLint linked;
    glGetProgramiv(program, GL_LINK_STATUS, &linked);
    if (!linked) {
        GLint log_length;
        glGetProgramiv(program, GL_INFO_LOG_LENGTH, &log_length);
        char* log = (char*)malloc(log_length);
        glGetProgramInfoLog(program, log_length, NULL, log);
        LOGE("Program link error: %s", log);
        free(log);
        glDeleteProgram(program);
        program = 0;
    }

    glDeleteShader(vertex_shader);
    glDeleteShader(fragment_shader);

    return program;
}

/* Create texture from RGBA data */
static void* gles2_create_texture_from_rgba(void* renderer_context, unsigned char* rgba, int width, int height, int pitch) {
    gles2_renderer_t* renderer = (gles2_renderer_t*)renderer_context;
    if (!renderer) return NULL;

    gles2_texture_t* texture = (gles2_texture_t*)malloc(sizeof(gles2_texture_t));
    if (!texture) return NULL;

    glGenTextures(1, &texture->texture_id);
    glBindTexture(GL_TEXTURE_2D, texture->texture_id);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba);

    texture->width = width;
    texture->height = height;

    return texture;
}

/* Create empty texture */
static void* gles2_create_texture(void* renderer_context, int width, int height, int format) {
    (void)format; /* Format parameter currently unused */
    gles2_renderer_t* renderer = (gles2_renderer_t*)renderer_context;
    if (!renderer) return NULL;

    gles2_texture_t* texture = (gles2_texture_t*)malloc(sizeof(gles2_texture_t));
    if (!texture) return NULL;

    glGenTextures(1, &texture->texture_id);
    glBindTexture(GL_TEXTURE_2D, texture->texture_id);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);

    texture->width = width;
    texture->height = height;

    return texture;
}

/* Destroy texture */
static void gles2_destroy_texture(void* renderer_context, void* texture) {
    (void)renderer_context;
    if (!texture) return;

    gles2_texture_t* tex = (gles2_texture_t*)texture;
    glDeleteTextures(1, &tex->texture_id);
    free(tex);
}

/* Set texture blend mode */
static void gles2_set_texture_blend_mode(void* renderer_context, void* texture, int blend_mode) {
    (void)renderer_context;
    (void)texture;
    (void)blend_mode;
    /* GLES2 blend mode is set globally, not per texture */
}

/* Set texture color modulation */
static void gles2_set_texture_color_mod(void* renderer_context, void* texture, uint8_t r, uint8_t g, uint8_t b) {
    (void)renderer_context;
    (void)texture;
    /* Color is set per-draw call via uniform */
}

/* Render texture */
static void gles2_render_copy(void* renderer_context, void* texture, int dst_rect_x, int dst_rect_y, int width, int height) {
    gles2_renderer_t* renderer = (gles2_renderer_t*)renderer_context;
    if (!renderer || !texture) return;

    gles2_texture_t* tex = (gles2_texture_t*)texture;

    glUseProgram(renderer->shader_program);

    /* Setup vertices */
    float vertices[] = {
        dst_rect_x, dst_rect_y, 0.0f, 0.0f,
        dst_rect_x + width, dst_rect_y, 1.0f, 0.0f,
        dst_rect_x, dst_rect_y + height, 0.0f, 1.0f,
        dst_rect_x + width, dst_rect_y + height, 1.0f, 1.0f
    };

    glVertexAttribPointer(renderer->position_attrib, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), vertices);
    glVertexAttribPointer(renderer->texcoord_attrib, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), vertices + 2);
    glEnableVertexAttribArray(renderer->position_attrib);
    glEnableVertexAttribArray(renderer->texcoord_attrib);

    /* Set uniforms */
    glUniformMatrix4fv(renderer->projection_uniform, 1, GL_FALSE, renderer->projection_matrix);
    glUniform4f(renderer->color_uniform, 1.0f, 1.0f, 1.0f, 1.0f);

    /* Bind texture */
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, tex->texture_id);
    glUniform1i(renderer->texture_uniform, 0);

    /* Draw */
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);

    glDisableVertexAttribArray(renderer->position_attrib);
    glDisableVertexAttribArray(renderer->texcoord_attrib);
}

/* Set render target */
static void gles2_set_render_target(void* renderer_context, void* target) {
    (void)renderer_context;
    (void)target;
    /* TODO: Implement framebuffer support */
}

/* Get render target */
static void* gles2_get_render_target(void* renderer_context) {
    (void)renderer_context;
    return NULL;
}

/* Set draw color */
static void gles2_set_render_draw_color(void* renderer_context, uint8_t r, uint8_t g, uint8_t b, uint8_t a) {
    (void)renderer_context;
    (void)r;
    (void)g;
    (void)b;
    (void)a;
    /* Color is set per-draw call via uniform */
}

/* Set blend mode */
static void gles2_set_render_draw_blend_mode(void* renderer_context, int blend_mode) {
    (void)renderer_context;
    if (blend_mode) {
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    } else {
        glDisable(GL_BLEND);
    }
}

/* Fill rect */
static void gles2_render_fill_rect(void* renderer_context, int rect_x, int rect_y, int width, int height) {
    (void)renderer_context;
    (void)rect_x;
    (void)rect_y;
    (void)width;
    (void)height;
    /* TODO: Implement */
}

/* Clear */
static void gles2_render_clear(void* renderer_context) {
    (void)renderer_context;
    glClear(GL_COLOR_BUFFER_BIT);
}

/* Get error */
static int gles2_get_error(void* renderer_context, char* buffer, int buffer_size) {
    (void)renderer_context;
    GLenum error = glGetError();
    if (error == GL_NO_ERROR) {
        buffer[0] = '\0';
        return 0;
    }
    snprintf(buffer, buffer_size, "GL error: 0x%x", error);
    return (int)strlen(buffer);
}

/* Renderer ops */
static texture_renderer_ops_t gles2_ops = {
    .create_texture_from_rgba = gles2_create_texture_from_rgba,
    .create_texture = gles2_create_texture,
    .destroy_texture = gles2_destroy_texture,
    .set_texture_blend_mode = gles2_set_texture_blend_mode,
    .set_texture_color_mod = gles2_set_texture_color_mod,
    .render_copy = gles2_render_copy,
    .set_render_target = gles2_set_render_target,
    .get_render_target = gles2_get_render_target,
    .set_render_draw_color = gles2_set_render_draw_color,
    .set_render_draw_blend_mode = gles2_set_render_draw_blend_mode,
    .render_fill_rect = gles2_render_fill_rect,
    .render_clear = gles2_render_clear,
    .get_error = gles2_get_error
};

/* Create renderer */
gles2_renderer_t* gles2_create_renderer(void) {
    gles2_renderer_t* renderer = (gles2_renderer_t*)calloc(1, sizeof(gles2_renderer_t));
    if (!renderer) return NULL;

    renderer->shader_program = create_program(vertex_shader_source, fragment_shader_source);
    if (!renderer->shader_program) {
        free(renderer);
        return NULL;
    }

    /* Get attribute/uniform locations */
    renderer->position_attrib = glGetAttribLocation(renderer->shader_program, "a_position");
    renderer->texcoord_attrib = glGetAttribLocation(renderer->shader_program, "a_texcoord");
    renderer->texture_uniform = glGetUniformLocation(renderer->shader_program, "u_texture");
    renderer->color_uniform = glGetUniformLocation(renderer->shader_program, "u_color");
    renderer->projection_uniform = glGetUniformLocation(renderer->shader_program, "u_projection");

    /* Enable blending for text */
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    return renderer;
}

/* Destroy renderer */
void gles2_destroy_renderer(gles2_renderer_t* renderer) {
    if (!renderer) return;
    if (renderer->shader_program) {
        glDeleteProgram(renderer->shader_program);
    }
    free(renderer);
}

/* Get renderer ops */
const texture_renderer_ops_t* gles2_get_renderer_ops(gles2_renderer_t* renderer) {
    (void)renderer;
    return &gles2_ops;
}

/* Set up orthographic projection matrix */
static void set_orthographic(float* matrix, float left, float right, float bottom, float top) {
    memset(matrix, 0, 16 * sizeof(float));
    matrix[0] = 2.0f / (right - left);
    matrix[5] = 2.0f / (top - bottom);
    matrix[10] = -1.0f;
    matrix[12] = -(right + left) / (right - left);
    matrix[13] = -(top + bottom) / (top - bottom);
    matrix[15] = 1.0f;
}

/* Begin frame */
void gles2_begin_frame(gles2_renderer_t* renderer, int width, int height) {
    if (!renderer) return;

    glViewport(0, 0, width, height);
    glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    /* Set up orthographic projection */
    set_orthographic(renderer->projection_matrix, 0.0f, (float)width, (float)height, 0.0f);
}

/* End frame */
void gles2_end_frame(gles2_renderer_t* renderer) {
    (void)renderer;
    /* Present is handled by Android surface */
}
