/* The window drawn with OpenGL (ES 3 on Android) instead of SDL's renderer, for --shader (docs/PORT.md 0.2.7): the frame
 * goes through a RetroArch preset (view_shader.inc) into the window.  Part of tomba2_view.c; port/android/shader_preview.c
 * uses it for the launcher's previews with an EGL context of its own (VIEW_GL_PREVIEW). */
#ifdef __ANDROID__
#include <GLES3/gl3.h>
#ifndef GL_APIENTRY
#define GL_APIENTRY
#endif
#define GLCALL GL_APIENTRY
#else
#include <SDL_opengl.h>
#define GLCALL APIENTRY
#endif
#include <stdarg.h>
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;

#define GL_FUNCS(F) \
    F(void, ActiveTexture, (GLenum)) F(void, AttachShader, (GLuint, GLuint)) F(void, BindAttribLocation, (GLuint, GLuint, const char *)) \
    F(void, BindBuffer, (GLenum, GLuint)) F(void, BindFramebuffer, (GLenum, GLuint)) F(void, BindTexture, (GLenum, GLuint)) \
    F(void, BufferData, (GLenum, GLsizeiptr, const void *, GLenum)) F(GLenum, CheckFramebufferStatus, (GLenum)) F(void, Clear, (GLbitfield)) \
    F(void, ClearColor, (GLfloat, GLfloat, GLfloat, GLfloat)) F(void, CompileShader, (GLuint)) F(GLuint, CreateProgram, (void)) \
    F(GLuint, CreateShader, (GLenum)) F(void, Disable, (GLenum)) F(void, DisableVertexAttribArray, (GLuint)) F(void, DrawArrays, (GLenum, GLint, GLsizei)) \
    F(void, Enable, (GLenum)) F(void, EnableVertexAttribArray, (GLuint)) F(void, FramebufferTexture2D, (GLenum, GLenum, GLenum, GLuint, GLint)) \
    F(void, GenBuffers, (GLsizei, GLuint *)) F(void, GenFramebuffers, (GLsizei, GLuint *)) F(void, GenTextures, (GLsizei, GLuint *)) \
    F(void, GenerateMipmap, (GLenum)) F(GLint, GetAttribLocation, (GLuint, const char *)) F(GLenum, GetError, (void)) \
    F(void, GetProgramInfoLog, (GLuint, GLsizei, GLsizei *, char *)) F(void, GetProgramiv, (GLuint, GLenum, GLint *)) \
    F(void, GetShaderInfoLog, (GLuint, GLsizei, GLsizei *, char *)) F(void, GetShaderiv, (GLuint, GLenum, GLint *)) \
    F(const GLubyte *, GetString, (GLenum)) F(GLint, GetUniformLocation, (GLuint, const char *)) F(void, LinkProgram, (GLuint)) \
    F(void, PixelStorei, (GLenum, GLint)) F(void, ReadPixels, (GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, void *)) \
    F(void, ShaderSource, (GLuint, GLsizei, const char *const *, const GLint *)) \
    F(void, TexImage2D, (GLenum, GLint, GLint, GLsizei, GLsizei, GLint, GLenum, GLenum, const void *)) F(void, TexParameteri, (GLenum, GLenum, GLint)) \
    F(void, Uniform1f, (GLint, GLfloat)) F(void, Uniform1i, (GLint, GLint)) F(void, Uniform2f, (GLint, GLfloat, GLfloat)) \
    F(void, Uniform4f, (GLint, GLfloat, GLfloat, GLfloat, GLfloat)) F(void, UniformMatrix4fv, (GLint, GLsizei, GLboolean, const GLfloat *)) \
    F(void, UseProgram, (GLuint)) F(void, VertexAttrib4f, (GLuint, GLfloat, GLfloat, GLfloat, GLfloat)) \
    F(void, VertexAttribPointer, (GLuint, GLint, GLenum, GLboolean, GLsizei, const void *)) F(void, Viewport, (GLint, GLint, GLsizei, GLsizei))
#define F(ret, name, args) static ret (GLCALL *p_gl##name) args;
GL_FUNCS(F)
#undef F

static int gl_es;
static GLuint bprog, quad_vbo, vram_tex;               /* vram_tex: the port of the first game binds it back; 0 here */
static const char *port_shader_path;
static char port_shader_params[64][96];
static int port_n_shader_params;
static void port_printf(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
#if defined(__ANDROID__) && defined(VIEW_GL_PREVIEW)
    __android_log_vprint(ANDROID_LOG_INFO, "tomba2-shader", fmt, ap);
#else
    fputs("tomba2-view: ", stderr);
    vfprintf(stderr, fmt, ap);
#endif
    va_end(ap);
}
static void quad_draw(float x0, float y0, float x1, float y1, float u0, float v0, float u1, float v1) {
    float q[24] = { x0, y1, u0, v0,  x1, y1, u1, v0,  x0, y0, u0, v1,   x1, y1, u1, v0,  x1, y0, u1, v1,  x0, y0, u0, v1 };
    p_glBindBuffer(GL_ARRAY_BUFFER, quad_vbo);
    p_glBufferData(GL_ARRAY_BUFFER, sizeof q, q, GL_STREAM_DRAW);
    p_glDisableVertexAttribArray(1); p_glDisableVertexAttribArray(3); p_glDisableVertexAttribArray(4);
    p_glEnableVertexAttribArray(0);
    p_glEnableVertexAttribArray(2);
    p_glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 16, (const void *)0);
    p_glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 16, (const void *)8);
    p_glDrawArrays(GL_TRIANGLES, 0, 6);
}
#include "view_png.inc"
static unsigned char *port_png_rgba(const char *path, int *w, int *h) { return read_png_rgba(path, w, h); }
#include "view_shader.inc"

/* "NAME=VALUE;NAME=VALUE" */
static void shader_params(const char *p) {
    port_n_shader_params = 0;
    while (*p && port_n_shader_params < 64) {
        size_t l = strcspn(p, ";");
        if (l > 0 && l < 96 && memchr(p, '=', l)) {
            memcpy(port_shader_params[port_n_shader_params], p, l);
            port_shader_params[port_n_shader_params++][l] = 0;
        }
        p += l + (p[l] != 0);
    }
}
/* a context is current: the functions, the plain blit; 0: this OpenGL is too old */
static int gl_start(void *(*get)(const char *)) {
    int missing = 0;
#define F(ret, name, args) if (!(p_gl##name = (ret (GLCALL *) args)get("gl" #name))) { missing++; port_printf("[shader] no gl" #name "\n"); }
    GL_FUNCS(F)
#undef F
    if (missing) return 0;
    const char *v = (const char *)p_glGetString(GL_VERSION);
    gl_es = v && !strncmp(v, "OpenGL ES", 9);
    const char *vs[2] = { gl_es ? "#version 100\nprecision highp float;\n" : "#version 110\n",
        "attribute vec2 a_pos; attribute vec2 a_uv; varying vec2 v_uv;\nvoid main() { gl_Position = vec4(a_pos, 0.0, 1.0); v_uv = a_uv; }\n" };
    const char *fs[2] = { vs[0], "uniform sampler2D u_tex; varying vec2 v_uv;\nvoid main() { gl_FragColor = vec4(texture2D(u_tex, v_uv).rgb, 1.0); }\n" };
    GLuint a = p_glCreateShader(GL_VERTEX_SHADER), b = p_glCreateShader(GL_FRAGMENT_SHADER);
    GLint ok = 0;
    p_glShaderSource(a, 2, vs, 0); p_glCompileShader(a);
    p_glShaderSource(b, 2, fs, 0); p_glCompileShader(b);
    bprog = p_glCreateProgram();
    p_glAttachShader(bprog, a); p_glAttachShader(bprog, b);
    p_glBindAttribLocation(bprog, 0, "a_pos"); p_glBindAttribLocation(bprog, 2, "a_uv");
    p_glLinkProgram(bprog);
    p_glGetProgramiv(bprog, GL_LINK_STATUS, &ok);
    p_glGenBuffers(1, &quad_vbo);
    port_printf("OpenGL %s, %s\n", v ? v : "?", (const char *)p_glGetString(GL_RENDERER));
    return ok;
}
/* the context is gone, and with it every object of it: all of the preset is loaded again */
static void gl_forget(void) {
    free(shp); shp = 0;
    free(sh_kv); sh_kv = 0;
    n_sh_kv = sh_file = sh_files = sh_n = sh_state = n_sh_par = n_sh_lut = 0;
    memset(sh_par, 0, sizeof sh_par);
    memset(sh_lut, 0, sizeof sh_lut);
    memset(sh_hist, 0, sizeof sh_hist); memset(sh_hist_fbo, 0, sizeof sh_hist_fbo);
    memset(sh_hist_w, 0, sizeof sh_hist_w); memset(sh_hist_h, 0, sizeof sh_hist_h);
    sh_hist_n = sh_hist_cur = sh_use_prev = 0;
    sh_frame = 0;
    sh_vbo = sh_win_fbo = sl_black = 0;
}
static GLuint gl_frame_tex;
static int gl_frame_w, gl_frame_h;
static void gl_upload(const u8 *px, int w, int h, int rgba) {
    if (!gl_frame_tex) gl_frame_tex = sh_new_tex(0, GL_CLAMP_TO_EDGE);
    p_glActiveTexture(GL_TEXTURE0);
    p_glBindTexture(GL_TEXTURE_2D, gl_frame_tex);
    p_glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    p_glTexImage2D(GL_TEXTURE_2D, 0, rgba ? GL_RGBA8 : GL_RGB8, w, h, 0, rgba ? GL_RGBA : GL_RGB, GL_UNSIGNED_BYTE, px);
    p_glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    gl_frame_w = w; gl_frame_h = h;
}
/* the frame in the middle of a W x H target (the window, or sh_win_fbo), the shape aw : ah; 0: without the preset */
static int gl_draw(int W, int H, int aw, int ah) {
    int fw = W, fh = (int)((long long)W * ah / aw), w = gl_frame_w, h = gl_frame_h;
    if (fh > H) { fh = H; fw = (int)((long long)H * aw / ah); }
    p_glBindFramebuffer(GL_FRAMEBUFFER, sh_win_fbo);
    p_glViewport(0, 0, W, H);
    p_glClearColor(0, 0, 0, 1);
    p_glClear(GL_COLOR_BUFFER_BIT);
    if (port_shader_path && sh_present(gl_frame_tex, 0, 0, 1, 1, h, W, H, w, h, h < 240 ? h : 240, fw, fh)) return 1;
    p_glBindFramebuffer(GL_FRAMEBUFFER, sh_win_fbo);
    p_glViewport((W - fw) / 2, (H - fh) / 2, fw, fh);
    p_glBindTexture(GL_TEXTURE_2D, gl_frame_tex);
    p_glUseProgram(bprog);
    quad_draw(-1, -1, 1, 1, 0, 0, 1, 1);
    return 0;
}
/* a picture (RGBA) through the preset into out (W x H, RGBA, the top line first); 1: drawn through it */
static int gl_preview(const u8 *rgba, int w, int h, u8 *out, int W, int H) {
    GLuint t = 0;
    int ow = 0, oh = 0, of = 0;
    gl_upload(rgba, w, h, 1);
    if (!sh_target(&t, &sh_win_fbo, &ow, &oh, &of, W, H, GL_RGBA8)) return 0;
    int ok = gl_draw(W, H, W, H);
    u8 *line = malloc((size_t)W * 4);
    p_glBindFramebuffer(GL_FRAMEBUFFER, sh_win_fbo);
    p_glPixelStorei(GL_PACK_ALIGNMENT, 4);
    p_glReadPixels(0, 0, W, H, GL_RGBA, GL_UNSIGNED_BYTE, out);
    for (int y = 0; line && y < H / 2; y++) {
        u8 *a = out + (size_t)y * W * 4, *b = out + (size_t)(H - 1 - y) * W * 4;
        memcpy(line, a, (size_t)W * 4); memcpy(a, b, (size_t)W * 4); memcpy(b, line, (size_t)W * 4);
    }
    free(line);
    for (size_t i = 3; i < (size_t)W * H * 4; i += 4) out[i] = 255;
    return ok;
}
