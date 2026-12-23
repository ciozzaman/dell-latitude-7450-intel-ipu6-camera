#define _GNU_SOURCE
#include <dlfcn.h>
#include <stdio.h>

typedef int (*set_fn)(int, void *);
typedef void (*nr_fn)(void *, int);

int camera_set_parameters(int id, void *params)
{
    static void *hal;
    static set_fn original;
    static nr_fn set_nr;

    if (!hal)
        hal = dlopen("/usr/lib/libcamhal/plugins/ipu6epmtl.so",
                     RTLD_NOW | RTLD_NOLOAD);

    if (hal && !original)
        original = (set_fn)dlsym(hal, "camera_set_parameters");

    if (hal && !set_nr)
        set_nr = (nr_fn)dlsym(hal,
            "_ZN7icamera10Parameters9setNrModeENS_16camera_nr_mode_tE");

    if (!original || !set_nr) {
        fprintf(stderr, "[NR-OFF] ERRORE: simbolo non trovato\n");
        return -1;
    }

    set_nr(params, 0);
    fprintf(stderr, "[NR-OFF] NR impostato OFF, camera id=%d\n", id);
    fflush(stderr);

    return original(id, params);
}
