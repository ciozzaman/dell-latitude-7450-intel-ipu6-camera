#define _GNU_SOURCE
#include <dlfcn.h>
#include <stdio.h>
#include <string.h>

typedef void GstElement;
typedef void GstElementFactory;

extern void g_object_set(void *, const char *, ...);
extern const char *gst_object_get_name(void *);

typedef GstElement *(*make_fn)(const char *, const char *);
typedef GstElement *(*create_fn)(void *, const char *);
typedef GstElement *(*props_fn)(
    void *, unsigned int, const char * const *, const void *, const char *);

static void fix(GstElement *e, const char *factory)
{
    if (e && factory && strcmp(factory, "pipewiresrc") == 0) {
        g_object_set(e, "always-copy", 1, NULL);
        fprintf(stderr, "[snapshot-copy] always-copy applicato\n");
    }
}

GstElement *gst_element_factory_make(const char *factory, const char *name)
{
    static make_fn real;
    if (!real) real = (make_fn)dlsym(RTLD_NEXT, "gst_element_factory_make");
    GstElement *e = real ? real(factory, name) : NULL;
    fix(e, factory);
    return e;
}

GstElement *gst_element_factory_create(void *factory, const char *name)
{
    static create_fn real;
    if (!real) real = (create_fn)dlsym(RTLD_NEXT, "gst_element_factory_create");
    GstElement *e = real ? real(factory, name) : NULL;
    fix(e, gst_object_get_name(factory));
    return e;
}

GstElement *gst_element_factory_create_with_properties(
    void *factory, unsigned int n, const char * const *names,
    const void *values, const char *name)
{
    static props_fn real;
    if (!real) real = (props_fn)dlsym(
        RTLD_NEXT, "gst_element_factory_create_with_properties");
    GstElement *e = real ? real(factory, n, names, values, name) : NULL;
    fix(e, gst_object_get_name(factory));
    return e;
}
