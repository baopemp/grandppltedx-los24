#include <errno.h>
#include <fcntl.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <android/log.h>

#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, "camera_torch_hal", __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, "camera_torch_hal", __VA_ARGS__)

typedef struct hw_module_t hw_module_t;
typedef struct hw_device_t {
    uint32_t tag;
    uint32_t version;
    hw_module_t *module;
    uint32_t reserved[12];
    int (*close)(struct hw_device_t *device);
} hw_device_t;

typedef struct hw_module_methods_t {
    int (*open)(const hw_module_t *module, const char *id, hw_device_t **device);
} hw_module_methods_t;

struct hw_module_t {
    uint32_t tag;
    uint16_t module_api_version;
    uint16_t hal_api_version;
    const char *id;
    const char *name;
    const char *author;
    hw_module_methods_t *methods;
    void *dso;
    uint32_t reserved[32 - 7];
};

typedef struct camera_device camera_device_t;
typedef struct camera_device_ops {
    int (*set_preview_window)(camera_device_t *, void *);
    void (*set_callbacks)(camera_device_t *, void *, void *, void *, void *, void *);
    void (*enable_msg_type)(camera_device_t *, int32_t);
    void (*disable_msg_type)(camera_device_t *, int32_t);
    int (*msg_type_enabled)(camera_device_t *, int32_t);
    int (*start_preview)(camera_device_t *);
    void (*stop_preview)(camera_device_t *);
    int (*preview_enabled)(camera_device_t *);
    int (*store_meta_data_in_buffers)(camera_device_t *, int);
    int (*start_recording)(camera_device_t *);
    void (*stop_recording)(camera_device_t *);
    int (*recording_enabled)(camera_device_t *);
    void (*release_recording_frame)(camera_device_t *, const void *);
    int (*auto_focus)(camera_device_t *);
    int (*cancel_auto_focus)(camera_device_t *);
    int (*take_picture)(camera_device_t *);
    int (*cancel_picture)(camera_device_t *);
    int (*set_parameters)(camera_device_t *, const char *);
    char *(*get_parameters)(camera_device_t *);
    void (*put_parameters)(camera_device_t *, char *);
    int (*send_command)(camera_device_t *, int32_t, int32_t, int32_t);
    void (*release)(camera_device_t *);
    int (*dump)(camera_device_t *, int);
} camera_device_ops_t;

struct camera_device {
    hw_device_t common;
    camera_device_ops_t *ops;
    void *priv;
};

typedef struct camera_info {
    int facing;
    int orientation;
    uint32_t device_version;
    const void *static_camera_characteristics;
    int resource_cost;
    char **conflicting_devices;
    size_t conflicting_devices_length;
} camera_info_t;

typedef struct camera_module_callbacks {
    void (*camera_device_status_change)(const struct camera_module_callbacks *, int camera_id, int new_status);
    void (*torch_mode_status_change)(const struct camera_module_callbacks *, const char *camera_id, int new_status);
} camera_module_callbacks_t;

typedef struct camera_module {
    hw_module_t common;
    int (*get_number_of_cameras)(void);
    int (*get_camera_info)(int camera_id, camera_info_t *info);
    int (*set_callbacks)(const camera_module_callbacks_t *callbacks);
    void (*get_vendor_tag_ops)(void *ops);
    int (*open_legacy)(const hw_module_t *module, const char *id, uint32_t halVersion, hw_device_t **device);
    int (*set_torch_mode)(const char *camera_id, bool enabled);
    int (*init)(void);
    void *reserved[5];
} camera_module_t;

static const camera_module_callbacks_t *g_cbs = NULL;

static int stub_ret0(camera_device_t *d) { (void)d; return 0; }
static int stub_ret0_1(camera_device_t *d, int a) { (void)d; (void)a; return 0; }
static int stub_ret0_p(camera_device_t *d, void *a) { (void)d; (void)a; return 0; }
static void stub_void(camera_device_t *d) { (void)d; }
static void stub_void_1(camera_device_t *d, int32_t a) { (void)d; (void)a; }
static void stub_void_p(camera_device_t *d, const void *a) { (void)d; (void)a; }
static void stub_set_cbs(camera_device_t *d, void *a, void *b, void *c, void *e, void *f) {
    (void)d; (void)a; (void)b; (void)c; (void)e; (void)f;
}
static int write_rear_flash(bool enabled) {
    int fd = open("/sys/class/camera/flash/rear_flash", O_WRONLY);
    if (fd < 0) {
        LOGE("open rear_flash failed: %d", errno);
        return -errno;
    }
    const char *val = enabled ? "1\n" : "0\n";
    ssize_t w = write(fd, val, 2);
    close(fd);
    return (w >= 1) ? 0 : -EIO;
}

static int stub_set_params(camera_device_t *d, const char *p) {
    (void)d;
    if (p) {
        if (strstr(p, "flash-mode=torch")) {
            LOGI("stub_set_params: flash-mode=torch -> ON");
            write_rear_flash(true);
        } else if (strstr(p, "flash-mode=off")) {
            LOGI("stub_set_params: flash-mode=off -> OFF");
            write_rear_flash(false);
        }
    }
    return 0;
}
static char *stub_get_params(camera_device_t *d) {
    (void)d;
    return strdup(
        "flash-mode=off;flash-mode-values=off,on,torch;"
        "preview-size=640x480;preview-size-values=640x480;"
        "picture-size=640x480;picture-size-values=640x480;"
        "video-size=640x480;video-size-values=640x480;preferred-preview-size-for-video=640x480;"
        "preview-format=yuv420sp;preview-format-values=yuv420sp;"
        "picture-format=jpeg;picture-format-values=jpeg;"
        "video-frame-format=yuv420sp;"
        "preview-frame-rate=30;preview-frame-rate-values=15,30;"
        "preview-fps-range=15000,30000;preview-fps-range-values=(15000,30000);"
        "focus-mode=fixed;focus-mode-values=fixed;"
        "focus-distances=0.5,1.0,Infinity;"
        "whitebalance=auto;whitebalance-values=auto;"
        "antibanding=auto;antibanding-values=auto;"
        "effect=none;effect-values=none;"
        "scene-mode=auto;scene-mode-values=auto;"
        "min-exposure-compensation=-2;max-exposure-compensation=2;exposure-compensation=0;exposure-compensation-step=0.5;"
        "auto-exposure-lock=false;auto-exposure-lock-supported=false;"
        "auto-whitebalance-lock=false;auto-whitebalance-lock-supported=false;"
        "video-stabilization=false;video-stabilization-supported=false;"
        "zoom-supported=false;smooth-zoom-supported=false;video-snapshot-supported=false;"
        "max-num-detected-faces-hw=0;max-num-focus-areas=0;max-num-metering-areas=0;"
        "jpeg-quality=90;jpeg-thumbnail-quality=85;"
        "jpeg-thumbnail-width=160;jpeg-thumbnail-height=120;jpeg-thumbnail-size-values=160x120,0x0;"
        "focal-length=3.5;horizontal-view-angle=54.8;vertical-view-angle=42.5"
    );
}
static void stub_put_params(camera_device_t *d, char *p) { (void)d; free(p); }
static int stub_cmd(camera_device_t *d, int32_t a, int32_t b, int32_t c) { (void)d; (void)a; (void)b; (void)c; return 0; }

static camera_device_ops_t g_ops = {
    .set_preview_window = stub_ret0_p,
    .set_callbacks = stub_set_cbs,
    .enable_msg_type = stub_void_1,
    .disable_msg_type = stub_void_1,
    .msg_type_enabled = stub_ret0_1,
    .start_preview = stub_ret0,
    .stop_preview = stub_void,
    .preview_enabled = stub_ret0,
    .store_meta_data_in_buffers = stub_ret0_1,
    .start_recording = stub_ret0,
    .stop_recording = stub_void,
    .recording_enabled = stub_ret0,
    .release_recording_frame = stub_void_p,
    .auto_focus = stub_ret0,
    .cancel_auto_focus = stub_ret0,
    .take_picture = stub_ret0,
    .cancel_picture = stub_ret0,
    .set_parameters = stub_set_params,
    .get_parameters = stub_get_params,
    .put_parameters = stub_put_params,
    .send_command = stub_cmd,
    .release = stub_void,
    .dump = stub_ret0_1,
};

static int cam_close(hw_device_t *dev) {
    free(dev);
    return 0;
}

static int cam_open(const hw_module_t *module, const char *id, hw_device_t **device) {
    if (!id || strcmp(id, "0") != 0 || !device) return -EINVAL;
    camera_device_t *d = (camera_device_t *)calloc(1, sizeof(camera_device_t));
    if (!d) return -ENOMEM;
    d->common.tag = 0x48574454;
    d->common.version = 0x0100;
    d->common.module = (hw_module_t *)module;
    d->common.close = cam_close;
    d->ops = &g_ops;
    *device = &d->common;
    return 0;
}

static int cam_get_number(void) { return 1; }

static int cam_get_info(int camera_id, camera_info_t *info) {
    if (camera_id != 0 || !info) return -EINVAL;
    memset(info, 0, sizeof(*info));
    info->facing = 0;
    info->orientation = 90;
    info->device_version = 0x0100;
    info->resource_cost = 100;
    return 0;
}

static int cam_set_callbacks(const camera_module_callbacks_t *callbacks) {
    g_cbs = callbacks;
    if (g_cbs && g_cbs->torch_mode_status_change) {
        g_cbs->torch_mode_status_change(g_cbs, "0", 1);
    }
    return 0;
}

static void cam_get_vendor_tag_ops(void *ops) { (void)ops; }

static int cam_open_legacy(const hw_module_t *module, const char *id, uint32_t halVersion, hw_device_t **device) {
    (void)halVersion;
    return cam_open(module, id, device);
}

static int cam_set_torch_mode(const char *camera_id, bool enabled) {
    if (!camera_id || strcmp(camera_id, "0") != 0) return -EINVAL;
    int fd = open("/sys/class/camera/flash/rear_flash", O_WRONLY);
    if (fd < 0) {
        LOGE("open rear_flash failed: %d", errno);
        return -errno;
    }
    const char *val = enabled ? "1\n" : "0\n";
    ssize_t w = write(fd, val, 2);
    close(fd);
    if (w < 1) return -EIO;
    LOGI("set_torch_mode(0, %d) OK", enabled ? 1 : 0);
    if (g_cbs && g_cbs->torch_mode_status_change) {
        g_cbs->torch_mode_status_change(g_cbs, camera_id, enabled ? 2 : 1);
    }
    return 0;
}

static int cam_init(void) {
    LOGI("camera_torch_hal init OK");
    return 0;
}

static hw_module_methods_t cam_methods = { .open = cam_open };

camera_module_t HMI = {
    .common = {
        .tag = 0x48574d54,
        .module_api_version = 0x0204,
        .hal_api_version = 0,
        .id = "camera",
        .name = "MT6737T Torch Camera HAL 2.4",
        .author = "grandppltedx",
        .methods = &cam_methods,
    },
    .get_number_of_cameras = cam_get_number,
    .get_camera_info = cam_get_info,
    .set_callbacks = cam_set_callbacks,
    .get_vendor_tag_ops = cam_get_vendor_tag_ops,
    .open_legacy = cam_open_legacy,
    .set_torch_mode = cam_set_torch_mode,
    .init = cam_init,
};