#define _GNU_SOURCE
#include <dlfcn.h>
#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <sys/system_properties.h>
#include <android/log.h>

#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, "mtk_ril_shim", __VA_ARGS__)

static int is_rild2(void) {
    static int cached = -1;
    if (cached < 0) {
        const char *lp = getenv("LD_LIBRARY_PATH");
        cached = (lp && strstr(lp, "rild2") != NULL) ? 1 : 0;
    }
    return cached;
}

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

typedef int (*ril_resp_fn)(int slotId, int responseType, int serial, int e, void *response, size_t responseLen);

int _ZN5radio24getIccCardStatusResponseEiii9RIL_ErrnoPvj(
    int slotId, int responseType, int serial, int e, void *response, size_t responseLen) {
    static ril_resp_fn real_fn = NULL;
    if (!real_fn) real_fn = (ril_resp_fn)dlsym(RTLD_NEXT, "_ZN5radio24getIccCardStatusResponseEiii9RIL_ErrnoPvj");
    if (!real_fn) return 0;
    if (response && responseLen == 440) {
        uint8_t fixed[280];
        const uint8_t *src = (const uint8_t *)response;
        memcpy(fixed, src, 24);
        for (int i = 0; i < 8; i++) {
            memcpy(fixed + 24 + i * 32, src + 24 + i * 52, 32);
        }
        const int32_t *hdr = (const int32_t *)fixed;
        LOGI("getIccCardStatusResponse slot=%d 440->280 state=%d pin=%d gsm=%d apps=%d",
             slotId, hdr[0], hdr[1], hdr[2], hdr[5]);
        return real_fn(slotId, responseType, serial, e, fixed, 280);
    }
    return real_fn(slotId, responseType, serial, e, response, responseLen);
}

int _ZN5radio32getDataRegistrationStateResponseEiii9RIL_ErrnoPvj(
    int slotId, int responseType, int serial, int e, void *response, size_t responseLen) {
    static ril_resp_fn real_fn = NULL;
    if (!real_fn) real_fn = (ril_resp_fn)dlsym(RTLD_NEXT, "_ZN5radio32getDataRegistrationStateResponseEiii9RIL_ErrnoPvj");
    if (!real_fn) return 0;
    if (e == 0 && response && responseLen > 44 && (responseLen % 4) == 0) {
        responseLen = 44;
    }
    return real_fn(slotId, responseType, serial, e, response, responseLen);
}

typedef struct {
    int32_t version;
    int32_t session;
    int32_t phase;
    int32_t rat;
    char logicalModemUuid[64];
    int32_t status;
} ril_radio_cap_t;

int _ZN5radio26getRadioCapabilityResponseEiii9RIL_ErrnoPvj(
    int slotId, int responseType, int serial, int e, void *response, size_t responseLen) {
    static ril_resp_fn real_fn = NULL;
    if (!real_fn) real_fn = (ril_resp_fn)dlsym(RTLD_NEXT, "_ZN5radio26getRadioCapabilityResponseEiii9RIL_ErrnoPvj");
    if (!real_fn) return 0;
    if (e != 0 || !response || responseLen != sizeof(ril_radio_cap_t)) {
        ril_radio_cap_t cap;
        memset(&cap, 0, sizeof(cap));
        cap.version = 1;
        cap.session = 0;
        cap.phase = 0;
        cap.rat = 0x0009CE0E;
        strncpy(cap.logicalModemUuid, is_rild2() ? "com.samsung.mtk.md1" : "com.samsung.mtk.md0", sizeof(cap.logicalModemUuid) - 1);
        cap.status = 1;
        LOGI("getRadioCapabilityResponse rild2=%d -> synthetic LTE cap rat=0x%x uuid=%s",
             is_rild2(), cap.rat, cap.logicalModemUuid);
        return real_fn(slotId, responseType, serial, 0, &cap, sizeof(cap));
    }
    return real_fn(slotId, responseType, serial, e, response, responseLen);
}

static int s_applied_net_type = -1;
static int s_pending_net_type = -1;
static int s_last_allow_data = -1;

typedef void (*set_pref_fn)(void *sret, void *self, int32_t serial, int32_t netType);
typedef void (*set_allow_fn)(void *sret, void *self, int32_t serial, int32_t allow);

void _ZN9RadioImpl14setDataAllowedEib(void *sret, void *self, int32_t serial, int32_t allow) {
    static set_allow_fn real_allow = NULL;
    static set_pref_fn real_set_pref = NULL;
    if (!real_allow) real_allow = (set_allow_fn)dlsym(RTLD_NEXT, "_ZN9RadioImpl14setDataAllowedEib");
    if (!real_set_pref) {
        real_set_pref = (set_pref_fn)dlsym(RTLD_NEXT,
            "_ZN9RadioImpl23setPreferredNetworkTypeEiN7android8hardware5radio4V1_020PreferredNetworkTypeE");
    }
    int a = allow ? 1 : 0;
    if (real_allow) {
        real_allow(sret, self, serial, allow);
    } else if (sret) {
        memset(sret, 0, 24);
    }
    if (!a) {
        s_applied_net_type = -1;
    } else if (s_last_allow_data == 0 && s_applied_net_type != 9 && real_set_pref) {
        uint8_t dummy[24];
        s_pending_net_type = 9;
        LOGI("setDataAllowed rild2=%d allow 0->1 -> migrating 4G/3G baseband (netType=9)", is_rild2());
        real_set_pref(dummy, self, 0x70000000 | (serial & 0xffff), 9);
    }
    s_last_allow_data = a;
}

int _ZN5radio31setPreferredNetworkTypeResponseEiii9RIL_ErrnoPvj(
    int slotId, int responseType, int serial, int e, void *response, size_t responseLen) {
    static ril_resp_fn real_fn = NULL;
    if (!real_fn) real_fn = (ril_resp_fn)dlsym(RTLD_NEXT, "_ZN5radio31setPreferredNetworkTypeResponseEiii9RIL_ErrnoPvj");
    if (!real_fn) return 0;
    if (e == 0 && s_pending_net_type >= 0) {
        s_applied_net_type = s_pending_net_type;
        LOGI("setPreferredNetworkTypeResponse rild2=%d committed netType=%d", is_rild2(), s_applied_net_type);
    }
    return real_fn(slotId, responseType, serial, e, response, responseLen);
}

static void dispatch_set_pref(void *sret, void *self, int32_t serial, int32_t netType) {
    static set_pref_fn real_set_pref = NULL;
    static ril_resp_fn real_set_resp = NULL;
    if (!real_set_pref) {
        real_set_pref = (set_pref_fn)dlsym(RTLD_NEXT,
            "_ZN9RadioImpl23setPreferredNetworkTypeEiN7android8hardware5radio4V1_020PreferredNetworkTypeE");
    }
    if (!real_set_resp) {
        real_set_resp = (ril_resp_fn)dlsym(RTLD_NEXT,
            "_ZN5radio31setPreferredNetworkTypeResponseEiii9RIL_ErrnoPvj");
    }
    if (netType == 9 || netType == 11 || netType == 12) {
        char dds[16] = {0};
        __system_property_get("ril.dds.command_slot", dds);
        int want_slot2 = (dds[0] == '1');
        if ((is_rild2() != want_slot2) && real_set_resp) {
            int32_t slotId = *(int32_t *)((char *)self + 4);
            LOGI("setPreferredNetworkType rild2=%d serial=%d netType=%d skipped (dds=%s) -> fast OK",
                 is_rild2(), serial, netType, dds);
            real_set_resp(slotId, 0, serial, 0, NULL, 0);
            if (sret) memset(sret, 0, 24);
            return;
        }
    }
    if (netType == s_applied_net_type && real_set_resp) {
        int32_t slotId = *(int32_t *)((char *)self + 4);
        LOGI("setPreferredNetworkType rild2=%d serial=%d netType=%d already applied -> fast OK",
             is_rild2(), serial, netType);
        real_set_resp(slotId, 0, serial, 0, NULL, 0);
        if (sret) memset(sret, 0, 24);
        return;
    }
    s_pending_net_type = netType;
    LOGI("setPreferredNetworkType rild2=%d serial=%d netType=%d -> forwarding", is_rild2(), serial, netType);
    if (real_set_pref) {
        real_set_pref(sret, self, serial, netType);
    } else if (sret) {
        memset(sret, 0, 24);
    }
}

void _ZN9RadioImpl23setPreferredNetworkTypeEiN7android8hardware5radio4V1_020PreferredNetworkTypeE(
    void *sret, void *self, int32_t serial, int32_t netType) {
    dispatch_set_pref(sret, self, serial, netType);
}

void _ZN9RadioImpl29setPreferredNetworkTypeBitmapEii(
    void *sret, void *self, int32_t serial, int32_t bitmap) {
    int has_lte = (bitmap & (0x04000 | 0x80000)) != 0;
    int has_wcdma = (bitmap & 0x08E08) != 0;
    int has_gsm = (bitmap & 0x10006) != 0;
    int32_t netType = 9;
    if (has_lte && has_wcdma && has_gsm) netType = 9;
    else if (has_lte && has_wcdma) netType = 12;
    else if (has_lte) netType = 11;
    else if (has_wcdma && has_gsm) netType = 0;
    else if (has_wcdma) netType = 2;
    else if (has_gsm) netType = 1;
    LOGI("setPreferredNetworkTypeBitmap rild2=%d bitmap=0x%x -> netType=%d", is_rild2(), bitmap, netType);
    dispatch_set_pref(sret, self, serial, netType);
}

int _ZN5radio28getAvailableNetworksResponseEiii9RIL_ErrnoPvj(
    int slotId, int responseType, int serial, int e, void *response, size_t responseLen) {
    static ril_resp_fn real_fn = NULL;
    if (!real_fn) real_fn = (ril_resp_fn)dlsym(RTLD_NEXT, "_ZN5radio28getAvailableNetworksResponseEiii9RIL_ErrnoPvj");
    if (!real_fn) return 0;
    if (e == 0 && response && responseLen >= 24 && (responseLen % 24) == 0) {
        size_t count = responseLen / 24;
        char **src = (char **)response;
        char **dst = (char **)malloc(count * 5 * sizeof(char *));
        if (dst) {
            for (size_t i = 0; i < count; i++) {
                dst[i * 5 + 0] = src[i * 6 + 0];
                dst[i * 5 + 1] = src[i * 6 + 1];
                dst[i * 5 + 2] = src[i * 6 + 2];
                dst[i * 5 + 3] = src[i * 6 + 3];
                dst[i * 5 + 4] = src[i * 6 + 4];
            }
            LOGI("getAvailableNetworksResponse rild2=%d %zu ops (6->5)", is_rild2(), count);
            int rc = real_fn(slotId, responseType, serial, e, dst, count * 20);
            free(dst);
            return rc;
        }
    }
    return real_fn(slotId, responseType, serial, e, response, responseLen);
}
