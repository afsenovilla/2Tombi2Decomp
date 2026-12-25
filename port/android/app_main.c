/* libmain.so's entry in the Android app (docs/PORT.md 0.9): SDL2's thread shows the picture (port/tools/view/tomba2_view.c),
 * a second one runs the game (port/wasm/host.c); the pipes of `--window` join them.  The game's messages go to the log
 * file the launcher shows. */
#include <SDL.h>
#include <fcntl.h>
#include <jni.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <sys/syscall.h>
#include <unistd.h>

int port_main(int argc, char **argv);                                                       /* host.c */
int port_view_main(int argc, char **argv, int video, int audio, int pad);                   /* tomba2_view.c */
void port_view_pad(int bits);

static struct { int argc; char *argv[64]; } game;
static struct { int argc; char *argv[64]; int video, audio, pad; } view;
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t ready = PTHREAD_COND_INITIALIZER;
static int started, view_gone;

/* host.c port_spawn, on the game's thread */
int port_view_start(int argc, char **argv, int video, int audio, int pad) {
    pthread_mutex_lock(&lock);
    for (view.argc = 0; view.argc < argc && view.argc < 63; view.argc++) view.argv[view.argc] = strdup(argv[view.argc]);
    view.video = video; view.audio = audio; view.pad = pad;
    started = 1;
    pthread_cond_signal(&ready);
    pthread_mutex_unlock(&lock);
    return getpid();
}

/* the game ended (its own exit, or a fatal error with its reason in the log): the activity closes and ends the process.
 * Java is called from a thread of its own: the game runs on stacks that the Java machine does not know (host.c). */
static void *tell_java(void *code) {
    JNIEnv *env = SDL_AndroidGetJNIEnv();
    jobject act = env ? (jobject)SDL_AndroidGetActivity() : NULL;
    jmethodID m = act ? (*env)->GetMethodID(env, (*env)->GetObjectClass(env, act), "gameEnded", "(I)V") : NULL;
    if (m) (*env)->CallVoidMethod(env, act, m, (jint)(intptr_t)code);
    else _exit((int)(intptr_t)code);
    return NULL;
}
void port_app_exit(int code) {
    pthread_t t;
    fflush(NULL);
    if (view_gone || pthread_create(&t, NULL, tell_java, (void *)(intptr_t)code)) _exit(code);
    for (;;) pause();
}

/* the pad's motors, 0..255 each (tomba2_view.c, on SDL's thread) */
void port_app_rumble(int small, int big) {
    JNIEnv *env = SDL_AndroidGetJNIEnv();
    jobject act = env ? (jobject)SDL_AndroidGetActivity() : NULL;
    if (!act) return;
    jclass c = (*env)->GetObjectClass(env, act);
    jmethodID m = (*env)->GetMethodID(env, c, "rumble", "(II)V");
    if (m) (*env)->CallVoidMethod(env, act, m, small, big);
    if ((*env)->ExceptionCheck(env)) (*env)->ExceptionClear(env);
    (*env)->DeleteLocalRef(env, c);
    (*env)->DeleteLocalRef(env, act);
}

static void *game_thread(void *arg) {
    (void)arg;
    setpriority(PRIO_PROCESS, (id_t)syscall(SYS_gettid), -8);       /* Android's own value for a thread that draws (THREAD_PRIORITY_URGENT_DISPLAY) */
    port_app_exit(port_main(game.argc, game.argv));
    return NULL;
}

JNIEXPORT void JNICALL Java_io_github_tomba2_port_GameActivity_nativePadState(JNIEnv *env, jclass c, jint bits) {
    (void)env; (void)c;
    port_view_pad(bits);
}

JNIEXPORT void JNICALL Java_io_github_tomba2_port_GameActivity_nativeWait(JNIEnv *env, jclass c, jboolean on) {
    extern void port_host_pause(int on);
    (void)env; (void)c;
    port_host_pause(on);
}

int SDL_main(int argc, char **argv) {
    const char *log = getenv("TOMBA2_LOG"), *dir = getenv("TOMBA2_DIR");
    int fd = log ? open(log, O_WRONLY | O_CREAT | O_APPEND, 0644) : -1;
    if (fd >= 0) { dup2(fd, 1); dup2(fd, 2); close(fd); setvbuf(stdout, NULL, _IOLBF, 0); }
    if (dir) { if (chdir(dir)) perror(dir); }
    game.argv[game.argc++] = "tomba2";
    for (int i = 1; i < argc && game.argc < 62; i++) game.argv[game.argc++] = strdup(argv[i]);
    game.argv[game.argc++] = "--window";
    pthread_t t;
    if (pthread_create(&t, NULL, game_thread, NULL)) { fprintf(stderr, "[port] FATAL: no thread for the game\n"); return 1; }
    pthread_mutex_lock(&lock);
    while (!started) pthread_cond_wait(&ready, &lock);
    pthread_mutex_unlock(&lock);
    port_view_main(view.argc, view.argv, view.video, view.audio, view.pad);
    view_gone = 1;              /* the activity is going away */
    fflush(NULL);
    _exit(0);
}
