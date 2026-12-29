# LineageOS 24.0 (Android 17) for Samsung Galaxy J2 Prime (SM-G532G)

Codename `grandppltedx`, MediaTek MT6737T, 32-bit ARM. Release `v20261229-alpha` (build `CP2A.260605.016`, 2026-12-29).

**Alpha release.** This is an unofficial binary port: a finished LineageOS 24.0 build made for the Galaxy S2 (i9100) with its hardware layer replaced by native MT6737T libraries, shims, and wrappers for the SM-G532G. See [Provenance](#provenance) for where every piece came from.

The earlier LineageOS 11.0 project for this phone is a separate repo: [android_device_samsung_grandppltedx](https://github.com/baopemp/android_device_samsung_grandppltedx) (`cm-11.0`).

## Warnings

* The install **repartitions internal storage and erases everything** (apps, photos, internal storage). Back up first.
* Back up `/efs` and `/nvdata` before flashing anything. Those partitions hold your device's unique IMEI, Wi-Fi MAC, Bluetooth MAC, and radio calibration data.
* Stock Samsung firmware has a 3 GiB `/system`. This port uses a **2 GiB `/system`** with its own partition table (see [Partition layout](#partition-layout)). Do not mix in partition tables from other projects.
* Root ADB is always on in this build. Do not use it as a daily driver on untrusted hosts.
* Flash at your own risk. A wrong flash can brick the phone.

## Release files

| File | Purpose |
| :--- | :--- |
| `lineage-24.0-20261229-UNOFFICIAL-grandppltedx-2g.zip` | The ROM, flashed in TWRP. Writes the clean 2 GiB system image to `mmcblk0p26`, `boot_trampoline.img` to `mmcblk0p14`, `recovery_dual_a17.img` to `mmcblk0p13`. Refuses to run if `/system` is under 2 GiB. |
| `recovery-dual-a17-2g.tar` | Odin AP package: `pgpt.img` (2 GiB partition table) + `recovery.img` (dual recovery). Use this when coming from stock. |
| `pgpt_2g_sys.tar` | Odin package, partition table only. |
| `pgpt_stock_restore.tar` | Odin package, Samsung's original table (3 GiB system, 4 GiB data). |
| `twrp-3.6.1_9-grandpplte-patched.tar` / `.img` | Plain patched TWRP 3.6.1 (Odin tar / raw image) for a phone that already has the 2 GiB table. No A17 boot slot. |
| `recovery_dual_a17.img` | The dual recovery image by itself. |
| `boot_trampoline.img` | The boot image by itself. |
| `SHA256SUMS.txt` | SHA-256 of every file. |
| `README.md` | This file. |

## Install from stock Samsung firmware

You need a Windows PC, Samsung USB drivers, Odin 3.x, a USB cable, the release files, and optionally a microSD card.

1. Back up everything, including `/efs` and `/nvdata`. Charge above 50 percent.
2. On the phone: Settings, About phone, Software info, tap Build number 7 times. In Developer options turn on **OEM unlock** and **USB debugging**.
3. Power off. Hold **Volume Down + Home + Power**, then press **Volume Up** to enter Download Mode. Check that **FRP LOCK: OFF** is shown. If it says ON, stop and fix that first.
4. Open Odin and connect the phone (a blue COM box appears). In Options **uncheck Auto Reboot**. Leave Re-Partition unchecked (no PIT file; the table is inside the tar).
5. Put `recovery-dual-a17-2g.tar` in the **AP** slot and click Start. Wait for PASS.
6. Hold **Volume Down + Power** until the screen goes black, then immediately hold **Volume Up + Home + Power** until TWRP opens. Do not let it boot stock; the new table does not match the stock system.
7. In TWRP: **Wipe, Format Data**, type `yes`. Then **Advanced Wipe, Cache**. Wiping System is not needed, the ROM zip overwrites the whole partition. If a partition will not mount: Advanced Wipe, select it, Repair or Change File System, Change File System, EXT4.
8. Copy `lineage-24.0-20261229-UNOFFICIAL-grandppltedx-2g.zip` to the phone via microSD, MTP in TWRP, or `adb push` after Format Data.
9. TWRP **Install**, select the zip, swipe. It prints the detected `/system` size, writes 2 GiB (several minutes), and ends with "Flash complete".
10. **Reboot, System.** On first boot, `/system/bin/mtk_ril_setup.sh` automatically copies your device's own modem IMEI and calibration files from `/nvdata` into `/data/nvram/md/NVRAM/` and reads your Bluetooth MAC dynamically from `/efs/bluetooth/bt_addr`.

To open TWRP later: power off, hold **Volume Up + Home + Power** (same dual-boot scheme as the LineageOS 11.0 release).

### Updating from an earlier A17 build

Boot TWRP, flash the new zip, wipe Cache and Dalvik, reboot. A clean wipe of Data (preserving internal storage) or Format Data is recommended.

### Back to the stock partition layout

Download Mode, Odin with Auto Reboot unchecked, flash `pgpt_stock_restore.tar` in AP, then flash complete stock firmware for your variant (or another ROM in TWRP after formatting System, Cache and Data).

## Partition layout

| Partition | Size | Use |
| :--- | :--- | :--- |
| `mmcblk0p13` | 16 MiB | recovery (`recovery_dual_a17.img`) |
| `mmcblk0p14` | 16 MiB | boot (`boot_trampoline.img`) |
| `mmcblk0p26` | 2 GiB (2097152 KB) | `/system`, ext4, system-as-root |
| `mmcblk0p27` | 64 MiB | `/cache` |
| `mmcblk0p29` | about 5.03 GiB (5270528 KB) | `/data` and internal storage |
| `mmcblk1p1` | card size | microSD |

Other partitions (EFS, nvdata, modem, bootloader, and so on) keep their stock size and position.

## Status

Working (verified on a real SM-G532G after clean TWRP factory reset):

* Clean first boot straight into SetupWizard with 0 crashes, 0 ANRs, and 0 tombstones
* Display, touch, bootanimation, Material 3 Expressive Settings, rounded corners, screen-aware Mali-T720 GPU boosting
* Triple-buffered multithreaded NEON framebuffer HWC (`59.71 Hz` VSYNC, `0` missed frames, window blurs disabled)
* Speaker audio, microphone capture, MP3 / AAC / AAudio playback (Codec2 ashmem-patched software decoders, zero underruns)
* MP4 video playback (`1080p` AVC + `44.1 kHz` AAC verified in Glimpse) and MTK OMX HW video codec registration (`OMX.MTK.`)
* Dual SIM modem (`MT6737T` `md1`): both SIMs loaded, baseband, IMEI, 4G LTE on active data SIM, mobile data (`rmnet0` validated), voice calls and speakerphone (`SpeechDriverLAD` via `/dev/ccci_aud`), automatic 4G/3G baseband migration on DDS switch
* Per-device portability: zero hardcoded MACs/IMEIs/carrier data; `/system/bin/mtk_ril_setup.sh` syncs `/nvdata/md/NVRAM/{NVD_IMEI,CALIBRAT}` and loads `persist.service.bdroid.bdaddr` from `/efs/bluetooth/bt_addr`
* Rear and front cameras, consecutive JPEG capture, true-color MP4 video recording (`YV12`/`I420` chroma swap fixed), and Quick Settings torch
* Wi-Fi (`wlan0`), Bluetooth (`CONSYS_6735`), FM radio (`MT6627` with headphones), brightness control, accelerometer/proximity sensors, vibrator
* USB: root ADB, MTP, PTP, RNDIS, MIDI, Accessory, Audio Source, Mass Storage
* Internal storage, microSD, SM-G532G Home / Back / Recents key overlay

Known limitations:

* GPS (`/dev/stpgps` + `mnld`) is not bridged yet
* MT6737T is 4G+2G DSDS hardware; the non-data standby SIM drops to 2G GSM (which has no service in regions that shut down 2G networks)
* Minor UI flicker can still occur on rapid Quick Settings tile expansion due to `mtkfb` panel timing
* Google Apps are untested (upstream i9100 MindTheGapps is not guaranteed to work)
* Only tested on `SM-G532G` (`grandppltedx`); `SM-G532F`/`SM-G532M` are untested

## Provenance

### Base ROM

* Upstream: [rINanDO/galaxys2-patches](https://github.com/rINanDO/galaxys2-patches), release [`lineage-24.0-20261225`](https://github.com/rINanDO/galaxys2-patches/releases/tag/lineage-24.0-20261225) ("LineageOS 24.0 for i9100")
* File: `lineage-24.0-20261225-UNOFFICIAL-i9100.zip`, 775,283,646 bytes
* SHA-256: `7ac39b4499f64e0ab3afa7de51f5849e1a5c16fde71b418da5b3413868c7e5c4`

Credit for the Android 17 userspace and the i9100 tree belongs to rINanDO and the LineageOS project.

### What was changed

The i9100 system was installed onto a 2 GiB partition on the SM-G532G and customized cleanly in `/system` and `/system/vendor` (nothing depends on `/data` overlays or personal state). Main changes:

* Graphics: patched stock Mali-T720 userspace (`libGLES_mali.so` + `libux.so` region shim), `libion_smart.so` (`libion.so` wrapper), and multithreaded NEON triple-buffered framebuffer HWC (`bringup/hwcomposer/`)
* Audio: stock MT6737T `audio.primary.mt6737t.so` wrapped for Android 17 (`bringup/audio/`), `patch_audio.py` disabling low-latency 512-frame shrink and `AudioParamParser` inotify spin
* Radio & NVRAM: MT6737T `ccci_fsd`/`ccci_mdinit` + stock `libsec-ril.so`/`libsec-ril-dsds.so`, `mtk_ril_shim.c` (`440->280` card status, `56->44` data reg state, `6->5` networks, synthetic LTE radio capability, LTE-aware bitmap + dedup, auto-DDS baseband migration), `rild2/libril.so` slot-1 patch, `libnvram.so` `NVM_GetLIDByName` heap-overflow fix (`bringup/nvram/patch_nvram.py`), and `mtk_ril_setup.sh` first-boot NVRAM sync + dynamic BT MAC loader (`bringup/ril/`)
* Camera & torch: full native MT6737T camera (`camera.mt6737t.so` + 62 isolated libs in `/vendor/lib/mtk_cam/`), `mtk_cam_shim.cpp` (36 C++ symbol bridges + mutex/thread/sensor guards), and `camera_mtk_wrap.c` (mutex-guarded 64-slot `ANativeWindowBuffer` pool, `-ENOSYS` raw YUV recording mode, in-place U/V chroma swap, and rear flash torch) (`bringup/camera/`)
* Media & Codec2: static-ION-to-ashmem binary patches for both `libcodec2_vndk.so` and `libcodec2_vndk_apex_patched.so`, MTK OMX HW video codec staging (`OMX.MTK.`), `mediacodec.policy` seccomp additions, `media_codecs.xml` (`bringup/codec2/`, `bringup/media/`)
* Wi-Fi, Bluetooth, FM, sensors: stock MT6735/MT6737 blobs and firmware, `libbluetooth_jni_patched.so` bind-mount, dynamic `ro.bt.bdaddr_path=/efs/bluetooth/bt_addr` + `setprop persist.service.bdroid.bdaddr` (zero hardcoded MACs), `/dev/fm` permissions persisted on `sys.boot_completed=1`, backlight permissions (`bringup/init/`)
* Performance & USB: `mtk_perf.rc` (screen-aware GPU boost, balanced `interactive` CPU governor, `deadline` I/O, zRAM VM tuning) and full USB gadget modes in `init.mt6735.usb.rc` (`bringup/init/`)
* Overlays: SM-G532G hardware buttons and Material 3 rounded corners (`bringup/overlays/`)
* Clean first boot: removed the circular `com.android.providers.telephony/databases` symlink from `mtk_ril.rc` and verified zero personal identifiers in `/system`, `/vendor`, and git

### Vendor blobs

Drivers and firmware for the MT6737T (modem, audio, Mali GPU, Wi-Fi/BT/FM, sensors, camera, OMX video) are Samsung and MediaTek property from the stock Android 6.0 SM-G532G firmware (baseband `G532GDXU1ARC3`). They are not stored in git.

### Kernel

Linux `3.18.140-baopemp-a17`. Base: grandppltedx 3.18.112 tree ([almondnguyen/lineage-16.0-treble](https://github.com/almondnguyen/lineage-16.0-treble)) merged with upstream Linux v3.18.140 ([gregkh/linux](https://github.com/gregkh/linux)), plus Android 17 SELinux `AVTAB_XPERMS_NLMSG` compatibility. Build script: `tools/build_a17_kernel.py`. Workflow: `.github/workflows/build-kernel.yml`.

### Repository layout

| Path | Contents |
| :--- | :--- |
| `.github/workflows/` | kernel build workflow |
| `tools/build_a17_kernel.py` | kernel patch and build script |
| `bringup/hwcomposer/` | hardware composer, region, and smart ION shims |
| `bringup/audio/` | audio HAL wrapper, shim, and binary patcher |
| `bringup/ril/` | RIL shim, `rild.rc`, `mtk_ril.rc`, and `mtk_ril_setup.sh` |
| `bringup/nvram/` | `libnvram.so` heap-overflow patcher |
| `bringup/camera/` | full camera wrapper, C++ shim, torch HAL, staging/audit scripts |
| `bringup/codec2/` | ashmem `libion` patches, Thumb-2 syscall stubs, MP3 test |
| `bringup/media/` | `media_codecs.xml`, `mediacodec.policy`, `mtk_omx_core.cfg` |
| `bringup/init/` | init `.rc` files, `mtk_wifi_init.sh`, VINTF manifest, vendor init `.rc`s |
| `bringup/props/` | sanitized `system.build.prop` and `vendor.build.prop` references |
| `bringup/overlays/` | resource overlay sources |
| `bringup/tools/` | ELF fixup and dlopen test tools |
| `partitions/` | 2 GiB GPT binaries (`pgpt`, `sgpt`, Odin tar) |

## Credits

rINanDO (Android 17 / LineageOS 24.0 base for i9100), the LineageOS project, the TWRP team, gregkh and almondnguyen (kernel base), Samsung and MediaTek (vendor blobs and firmware).
