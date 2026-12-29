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

__attribute__((section(".text.dup"), visibility("default")))
int ion_dup_ashmem(int fd, int in_fd, int *out_fd) {
    (void)fd;
    if (!out_fd) return -22;
    int nfd = sys3(221, in_fd, 1030, 0); /* __NR_fcntl=55, F_DUPFD_CLOEXEC=1030 */
    if (nfd < 0) return nfd;
    *out_fd = nfd;
    return 0;
}

__attribute__((section(".text.free"), visibility("default")))
int ion_free_ashmem(int fd, int handle) {
    (void)fd;
    if (handle >= 3) sys3(6, handle, 0, 0); /* __NR_close=6 */
    return 0;
}