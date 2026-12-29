#include <stddef.h>
#include <stdint.h>

static inline int sys3(int nr, int a0, int a1, int a2) {
    register int r0 __asm__("r0") = a0;
    register int r1 __asm__("r1") = a1;
    register int r2 __asm__("r2") = a2;
    register int r7 __asm__("r7") = nr;
    __asm__ volatile("svc #0" : "+r"(r0) : "r"(r1), "r"(r2), "r"(r7) : "memory");
    return r0;
}

static inline int sys6(int nr, int a0, int a1, int a2, int a3, int a4, int a5) {
    register int r0 __asm__("r0") = a0;
    register int r1 __asm__("r1") = a1;
    register int r2 __asm__("r2") = a2;
    register int r3 __asm__("r3") = a3;
    register int r4 __asm__("r4") = a4;
    register int r5 __asm__("r5") = a5;
    register int r7 __asm__("r7") = nr;
    __asm__ volatile("svc #0" : "+r"(r0) : "r"(r1), "r"(r2), "r"(r3), "r"(r4), "r"(r5), "r"(r7) : "memory");
    return r0;
}

__attribute__((section(".text.map"), visibility("default")))
int ion_map_ashmem(int fd, int handle, size_t length, int prot, int flags,
                   int offset, unsigned char **ptr, int *map_fd) {
    (void)fd;
    if (!ptr || !map_fd) return -22;
    int mfd = sys3(221, handle, 1030, 0); /* fcntl F_DUPFD_CLOEXEC */
    if (mfd < 0) return mfd;
    int p = sys6(192, 0, (int)length, prot, flags, mfd, (int)((unsigned int)offset >> 12)); /* __NR_mmap2 */
    if ((unsigned int)p >= 0xfffff000u) {
        sys3(6, mfd, 0, 0);
        return p;
    }
    *ptr = (unsigned char *)(uintptr_t)p;
    *map_fd = mfd;
    return 0;
}