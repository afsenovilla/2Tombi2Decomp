/* libshader.so, the launcher's shader previews (ShaderActivity, docs/PORT.md 0.2.7): one picture through a preset with the
 * viewer's own engine (port/tools/view/view_gl.inc), in an EGL context without a window. */
#include <EGL/egl.h>
#include <android/log.h>
#include <dlfcn.h>
#include <jni.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define VIEW_GL_PREVIEW
#include "../tools/view/view_gl.inc"

static void *gles;
static void *get(const char *name) { return dlsym(gles, name); }

/* 0: drawn into out (W * H pixels, 0xAARRGGBB), 1: without the preset, which failed, -1: no OpenGL ES 3 */
JNIEXPORT jint JNICALL Java_io_github_tomba2_port_ShaderActivity_render(JNIEnv *env, jclass cls, jstring jpreset, jstring jparams,
        jintArray jin, jint w, jint h, jintArray jout, jint W, jint H) {
    static const EGLint want[] = { EGL_SURFACE_TYPE, EGL_PBUFFER_BIT, EGL_RENDERABLE_TYPE, 0x40 /* EGL_OPENGL_ES3_BIT */,
                                   EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_ALPHA_SIZE, 8, EGL_NONE },
                        size[] = { EGL_WIDTH, 16, EGL_HEIGHT, 16, EGL_NONE }, es3[] = { EGL_CONTEXT_CLIENT_VERSION, 3, EGL_NONE };
    EGLDisplay d = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    EGLConfig cfg;
    EGLint n = 0;
    int rc = -1;
    (void)cls;
    if (!gles) gles = dlopen("libGLESv3.so", RTLD_NOW);
    if (!gles || d == EGL_NO_DISPLAY || !eglInitialize(d, 0, 0) || !eglChooseConfig(d, want, &cfg, 1, &n) || n < 1) return -1;
    EGLSurface s = eglCreatePbufferSurface(d, cfg, size);
    EGLContext c = eglCreateContext(d, cfg, EGL_NO_CONTEXT, es3);
    const char *preset = (*env)->GetStringUTFChars(env, jpreset, 0), *params = (*env)->GetStringUTFChars(env, jparams, 0);
    size_t in = (size_t)w * h, out = (size_t)W * H;
    u8 *a = malloc(in * 4), *b = malloc(out * 4);
    if (s != EGL_NO_SURFACE && c != EGL_NO_CONTEXT && a && b && eglMakeCurrent(d, s, s, c)) {
        gl_forget();
        gl_frame_tex = 0;
        if (gl_start(get)) {
            jint *p = (*env)->GetIntArrayElements(env, jin, 0);
            for (size_t i = 0; i < in; i++) { a[i * 4] = p[i] >> 16; a[i * 4 + 1] = p[i] >> 8; a[i * 4 + 2] = p[i]; a[i * 4 + 3] = 255; }
            (*env)->ReleaseIntArrayElements(env, jin, p, JNI_ABORT);
            port_shader_path = *preset ? preset : NULL;
            shader_params(params);
            rc = gl_preview(a, w, h, b, W, H) || !*preset ? 0 : 1;
            port_shader_path = NULL;
            p = (*env)->GetIntArrayElements(env, jout, 0);
            for (size_t i = 0; i < out; i++) p[i] = (jint)(0xFF000000u | b[i * 4] << 16 | b[i * 4 + 1] << 8 | b[i * 4 + 2]);
            (*env)->ReleaseIntArrayElements(env, jout, p, 0);
        }
        eglMakeCurrent(d, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
    }
    free(a); free(b);
    (*env)->ReleaseStringUTFChars(env, jpreset, preset);
    (*env)->ReleaseStringUTFChars(env, jparams, params);
    if (c != EGL_NO_CONTEXT) eglDestroyContext(d, c);
    if (s != EGL_NO_SURFACE) eglDestroySurface(d, s);
    return rc;
}
