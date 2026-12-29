#include <stddef.h>
#include <stdint.h>

static inline int sys4(int nr, int a0, int a1, int a2, int a3) {
    register int r0 __asm__("r0") = a0;
    register int r1 __asm__("r1") = a1;
    register int r2 __asm__("r2") = a2;
    register int r3 __asm__("r3") = a3;
    register int r7 __asm__("r7") = nr;
    __asm__ volatile("svc #0" : "+r"(r0) : "r"(r1), "r"(r2), "r"(r3), "r"(r7) : "memory");
    return r0;
}

__attribute__((section(".text.patch"), visibility("default")))
int ion_alloc_fd_ashmem(int fd, size_t len, size_t align, unsigned int heap_mask,
                        unsigned int flags, int *handle_fd) {
    (void)fd; (void)align; (void)heap_mask; (void)flags;
    if (!handle_fd) return -22;
    size_t sz = (len + 4095u) & ~4095u;
    if (sz == 0) sz = 4096u;
    volatile uint32_t path[3];
    path[0] = 0x7665642fu; /* "/dev" */
    path[1] = 0x6873612fu; /* "/ash" */
    path[2] = 0x006d656du; /* "mem\0" */
    int afd = sys4(322, -100, (int)(uintptr_t)path, 0x80002, 0);
    if (afd < 0) return afd;
    int rc = sys4(54, afd, 0x40047703, (int)sz, 0);
    if (rc < 0) {
        sys4(6, afd, 0, 0, 0);
        return rc;
    }
    *handle_fd = afd;
    return 0;
}