#include <dlfcn.h>
#include <stdio.h>
int main(int argc, char **argv) {
    void *h = dlopen(argv[1], RTLD_NOW);
    if (!h) { printf("DLOPEN_FAIL: %s\n", dlerror()); return 1; }
    printf("DLOPEN_OK: %p\n", h);
    return 0;
}