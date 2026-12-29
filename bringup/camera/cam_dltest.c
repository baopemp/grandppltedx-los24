#include <dlfcn.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct hw_module_t {
    uint32_t tag;
    uint16_t module_api_version;
    uint16_t hal_api_version;
    const char *id;
    const char *name;
    const char *author;
    void *methods;
    void *dso;
    uint32_t reserved[32 - 7];
} hw_module_t;

typedef struct camera_info {
    int facing;
    int orientation;
    uint32_t device_version;
    const void *static_camera_characteristics;
    int resource_cost;
    char **conflicting_devices;
    size_t conflicting_devices_length;
} camera_info_t;

typedef struct camera_module {
    hw_module_t common;
    int (*get_number_of_cameras)(void);
    int (*get_camera_info)(int camera_id, camera_info_t *info);
    int (*set_callbacks)(const void *callbacks);
    void (*get_vendor_tag_ops)(void *ops);
    int (*open_legacy)(const hw_module_t *module, const char *id, uint32_t halVersion, void **device);
    int (*set_torch_mode)(const char *camera_id, int enabled);
    int (*init)(void);
} camera_module_t;

int main(void) {
    void *h = dlopen("/data/local/tmp/mtk_cam/camera.mt6737t.so", RTLD_NOW);
    if (!h) {
        printf("DLOPEN_FAIL: %s\n", dlerror());
        return 1;
    }
    camera_module_t *m = (camera_module_t *)dlsym(h, "HMI");
    printf("DLOPEN_OK h=%p HMI=%p\n", h, m);
    if (!m) return 2;
    printf("name=%s api=0x%x\n", m->common.name ? m->common.name : "null", m->common.module_api_version);
    if (m->init) {
        int irc = m->init();
        printf("init()=%d\n", irc);
    }
    int n = m->get_number_of_cameras ? m->get_number_of_cameras() : -1;
    printf("num_cameras=%d\n", n);
    for (int i = 0; i < n && i < 4; i++) {
        camera_info_t info;
        memset(&info, 0, sizeof(info));
        int rc = m->get_camera_info(i, &info);
        printf("cam[%d]: rc=%d facing=%d orient=%d ver=0x%x\n", i, rc, info.facing, info.orientation, info.device_version);
    }
    return 0;
}
