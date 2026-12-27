#include <stdint.h>
#include <stddef.h>

void android_memset16(uint16_t* dst, uint16_t value, size_t size) {
    size_t n = size >> 1;
    while (n--) {
        *dst++ = value;
    }
}

void android_memset32(uint32_t* dst, uint32_t value, size_t size) {
    size_t n = size >> 2;
    while (n--) {
        *dst++ = value;
    }
}

void _ZN7android9CallStackC1EPKci(void* self, const char* logtag, int32_t ignoreDepth) {
    (void)self;
    (void)logtag;
    (void)ignoreDepth;
}

void _ZN7android9CallStackD1Ev(void* self) {
    (void)self;
}
