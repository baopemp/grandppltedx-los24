#define _GNU_SOURCE
#include <dlfcn.h>
#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <android/log.h>

#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, "mtk_ril_shim", __VA_ARGS__)

int pthread_mutexattr_settype(pthread_mutexattr_t *attr, int type) {
    static int (*real_init)(pthread_mutexattr_t *) = NULL;
    static int (*real_settype)(pthread_mutexattr_t *, int) = NULL;
    if (!real_init) real_init = dlsym(RTLD_NEXT, "pthread_mutexattr_init");
    if (!real_settype) real_settype = dlsym(RTLD_NEXT, "pthread_mutexattr_settype");
    if (attr && real_init) real_init(attr);
    return real_settype ? real_settype(attr, type) : 0;
}

uint16_t *strdup8to16(const char *s, size_t *out_len) {
    if (!s) { if (out_len) *out_len = 0; return NULL; }
    size_t n = strlen(s);
    uint16_t *dst = (uint16_t *)malloc((n + 1) * sizeof(uint16_t));
    if (!dst) return NULL;
    for (size_t i = 0; i < n; i++) dst[i] = (uint8_t)s[i];
    dst[n] = 0;
    if (out_len) *out_len = n;
    return dst;
}

char *strndup16to8(const uint16_t *s, size_t n) {
    if (!s) return NULL;
    char *dst = (char *)malloc(n + 1);
    if (!dst) return NULL;
    size_t i = 0;
    for (; i < n && s[i]; i++) dst[i] = (char)(s[i] & 0x7f);
    dst[i] = 0;
    return dst;
}

char *strdup16to8(const uint16_t *s) {
    if (!s) return NULL;
    size_t n = 0;
    while (s[n]) n++;
    return strndup16to8(s, n);
}