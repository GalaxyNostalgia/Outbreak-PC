/* An OpenGL context without a window, for tests: EGL's surfaceless platform, loaded when it's asked
 * for so that nothing else depends on it. Linux only. */
#include "gpu.h"
#include "log.h"

#ifdef _WIN32
int gl_headless_context(void) { return 0; }
void *gl_headless_proc(const char *name) { (void)name; return 0; }
#else
#include <dlfcn.h>
#include <stdint.h>
#include <string.h>

typedef void *(*GetProcFn)(const char *);
static GetProcFn get_proc;

void *gl_headless_proc(const char *name) { return get_proc ? get_proc(name) : 0; }

int gl_headless_context(void) {
    void *lib = dlopen("libEGL.so.1", RTLD_NOW | RTLD_GLOBAL);
    if (!lib) {
        log_warn("gpu: %s", dlerror());
        return 0;
    }
    *(void **)&get_proc = dlsym(lib, "eglGetProcAddress");
    if (!get_proc) return 0;
    void *(*display)(unsigned, void *, const int32_t *);
    unsigned (*init)(void *, int32_t *, int32_t *), (*bind)(unsigned), (*current)(void *, void *, void *, void *);
    unsigned (*choose)(void *, const int32_t *, void **, int32_t, int32_t *);
    void *(*create)(void *, void *, void *, const int32_t *);
    *(void **)&display = get_proc("eglGetPlatformDisplayEXT");
    *(void **)&init = dlsym(lib, "eglInitialize");
    *(void **)&bind = dlsym(lib, "eglBindAPI");
    *(void **)&choose = dlsym(lib, "eglChooseConfig");
    *(void **)&create = dlsym(lib, "eglCreateContext");
    *(void **)&current = dlsym(lib, "eglMakeCurrent");
    if (!display || !init || !bind || !choose || !create || !current) return 0;
    static const int32_t config[] = {0x3040 /* RENDERABLE_TYPE */, 8 /* OPENGL */, 0x3033 /* SURFACE_TYPE */, 0, 0x3038};
    static const int32_t context[] = {0x3098 /* MAJOR */, 3, 0x30FB /* MINOR */, 3, 0x30FD /* PROFILE */, 1 /* core */, 0x3038};
    int32_t n = 0;
    void *cfg = 0, *d = display(0x31DD /* SURFACELESS_MESA */, 0, 0), *c;
    if (!d || !init(d, 0, 0) || !bind(0x30A2 /* OPENGL_API */) || !choose(d, config, &cfg, 1, &n)) return 0;
    c = create(d, n ? cfg : 0, 0, context);
    return c && current(d, 0, 0, c);
}
#endif
