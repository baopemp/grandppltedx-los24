#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <unistd.h>

#define ASHMEM_SET_NAME _IOW(0x77, 1, char[256])
#define ASHMEM_SET_SIZE _IOW(0x77, 3, size_t)

struct ion_heap_data {
    char name[32];
    uint32_t type;
    uint32_t heap_id;
    uint32_t reserved0;
    uint32_t reserved1;
    uint32_t reserved2;
};

static int alloc_ashmem_fd(size_t len) {
    size_t sz = (len + 4095u) & ~4095u;
    if (sz == 0) sz = 4096u;
    int afd = open("/dev/ashmem", O_RDWR | O_CLOEXEC);
    if (afd < 0) return -errno;
    char name[256];
    strcpy(name, "c2_ion_ashmem");
    ioctl(afd, ASHMEM_SET_NAME, name);
    if (ioctl(afd, ASHMEM_SET_SIZE, sz) < 0) {
        int err = -errno;
        close(afd);
        return err;
    }
    return afd;
}

int ion_open(void) {
    int fd = open("/dev/null", O_RDONLY | O_CLOEXEC);
    return fd < 0 ? -errno : fd;
}

int ion_close(int fd) {
    if (fd < 0) return -EINVAL;
    return close(fd) < 0 ? -errno : 0;
}

int ion_is_legacy(int fd) {
    (void)fd;
    return 1;
}

int ion_is_using_modular_heaps(int fd) {
    (void)fd;
    return 0;
}

int ion_alloc_fd(int fd, size_t len, size_t align, unsigned int heap_mask,
                 unsigned int flags, int *handle_fd) {
    (void)fd; (void)align; (void)heap_mask; (void)flags;
    if (!handle_fd) return -EINVAL;
    int afd = alloc_ashmem_fd(len);
    if (afd < 0) return afd;
    *handle_fd = afd;
    return 0;
}

int ion_alloc(int fd, size_t len, size_t align, unsigned int heap_mask,
              unsigned int flags, int *handle) {
    return ion_alloc_fd(fd, len, align, heap_mask, flags, handle);
}

int ion_free(int fd, int handle) {
    (void)fd;
    if (handle >= 0) close(handle);
    return 0;
}

int ion_share(int fd, int handle, int *share_fd) {
    (void)fd;
    if (!share_fd || handle < 0) return -EINVAL;
    int nfd = fcntl(handle, F_DUPFD_CLOEXEC, 0);
    if (nfd < 0) return -errno;
    *share_fd = nfd;
    return 0;
}

int ion_import(int fd, int share_fd, int *handle) {
    return ion_share(fd, share_fd, handle);
}

int ion_map(int fd, int handle, size_t length, int prot, int flags,
            off_t offset, unsigned char **ptr, int *map_fd) {
    (void)fd;
    if (!ptr || !map_fd || handle < 0) return -EINVAL;
    int mfd = fcntl(handle, F_DUPFD_CLOEXEC, 0);
    if (mfd < 0) return -errno;
    void *p = mmap(NULL, length, prot, flags, mfd, offset);
    if (p == MAP_FAILED) {
        int err = -errno;
        close(mfd);
        return err;
    }
    *ptr = (unsigned char *)p;
    *map_fd = mfd;
    return 0;
}

int ion_sync_fd(int fd, int handle_fd) {
    (void)fd; (void)handle_fd;
    return 0;
}

int ion_query_heap_cnt(int fd, int *cnt) {
    (void)fd;
    if (!cnt) return -EINVAL;
    *cnt = 1;
    return 0;
}

int ion_query_get_heaps(int fd, int cnt, void *buffers) {
    (void)fd;
    if (!buffers || cnt <= 0) return -EINVAL;
    struct ion_heap_data *h = (struct ion_heap_data *)buffers;
    memset(h, 0, sizeof(*h));
    strcpy(h->name, "system");
    h->type = 0;
    h->heap_id = 0;
    return 0;
}
