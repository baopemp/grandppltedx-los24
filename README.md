# LineageOS 24.0 (Android 17) for Samsung Galaxy J2 Prime (SM-G532G)

Codename `grandppltedx`, MediaTek MT6737T, 32-bit ARM. Release `v20261227-alpha` (build `CP2A.260605.016`, 2026-12-27).

**Early alpha. Many things do not work yet** (see [Status](#status)). This is an unofficial binary port: a finished LineageOS 24.0 build made for the Galaxy S2 (i9100) with its hardware layer replaced by code that runs on the SM-G532G. See [Provenance](#provenance) for where every piece came from.

The earlier LineageOS 11.0 project for this phone is a separate repo: [android_device_samsung_grandppltedx](https://github.com/baopemp/android_device_samsung_grandppltedx) (`cm-11.0`).

## Warnings

* The install **repartitions internal storage and erases everything** (apps, photos, internal storage). Back up first.
* Back up EFS and NVRAM too if you care about your IMEI and radio addresses.
* Stock Samsung firmware has a 3 GiB `/system`. This port uses a **2 GiB `/system`** with its own partition table (see [Partition layout](#partition-layout)). Do not mix in partition tables from other projects.
* Root ADB is always on in this build. Do not use it as a daily driver on untrusted hosts.
* Flash at your own risk. A wrong flash can brick the phone.

## Release files

| File | Purpose |
| :--- | :--- |
| `lineage-24.0-20261227-UNOFFICIAL-grandppltedx-2g.zip` | The ROM, flashed in TWRP. Writes the 2 GiB system image to `mmcblk0p26`, `boot_trampoline.img` to `mmcblk0p14`, `recovery_dual_a17.img` to `mmcblk0p13`. Refuses to run if `/system` is under 2 GiB. |
| `recovery-dual-a17-2g.tar` | Odin AP package: `pgpt.img` (2 GiB partition table) + `recovery.img` (dual recovery). Use this when coming from stock. Same format as the `recovery-dual-pwrwp` package of the 11.0 release. |
| `pgpt_2g_sys.tar` | Odin package, partition table only. |
| `pgpt_stock_restore.tar` | Odin package, Samsung's original table (3 GiB system, 4 GiB data). |
| `twrp-3.6.1_9-grandpplte-patched.tar` / `.img` | Plain patched TWRP 3.6.1 (Odin tar / raw image). For a phone that already has the 2 GiB table. No A17 boot slot. |
| `recovery_dual_a17.img` | The dual recovery image by itself. |
| `boot_trampoline.img` | The boot image by itself. |
| `SHA256SUMS.txt` | SHA-256 of every file. |
| `README.md` | This file. |

## Install from stock Samsung firmware

You need a Windows PC, Samsung USB drivers, Odin 3.x, a USB cable, the release files, and optionally a microSD card.

1. Back up everything. Charge above 50 percent.
2. On the phone: Settings, About phone, Software info, tap Build number 7 times. In Developer options turn on **OEM unlock** and **USB debugging**.
3. Power off. Hold **Volume Down + Home + Power**, then press **Volume Up** to enter Download Mode. Check that **FRP LOCK: OFF** is shown. If it says ON, stop and fix that first.
4. Open Odin and connect the phone (a blue COM box appears). In Options **uncheck Auto Reboot**. Leave Re-Partition unchecked (no PIT file; the table is inside the tar).
5. Put `recovery-dual-a17-2g.tar` in the **AP** slot and click Start. Wait for PASS.
6. Hold **Volume Down + Power** until the screen goes black, then immediately hold **Volume Up + Home + Power** until TWRP opens. Do not let it boot stock; the new table does not match the stock system.
7. In TWRP: **Wipe, Format Data**, type `yes`. Then **Advanced Wipe, Cache**. Wiping System is not needed, the ROM zip overwrites the whole partition. If a partition will not mount: Advanced Wipe, select it, Repair or Change File System, Change File System, EXT4.
8. Put the ROM zip on the phone: via microSD, via MTP while in TWRP, or `adb push lineage-24.0-20261227-UNOFFICIAL-grandppltedx-2g.zip /sdcard/`. Do this after Format Data.
9. TWRP **Install**, select the zip, swipe. It prints the detected `/system` size, writes about 2 GiB (several minutes), and ends with "Flash complete".
10. **Reboot, System.** First boot takes several minutes.

To open TWRP later: power off, hold **Volume Up + Home + Power** (same dual-boot scheme as the LineageOS 11.0 release).

If setup stalls or a factory-reset screen appears on first boot, reboot once. If setup still will not finish:

```
adb shell settings put global device_provisioned 1
adb shell settings --user 0 put secure user_setup_complete 1
```

### Updating a phone that already has this port

Boot TWRP, flash the new zip, wipe Cache, reboot. A clean install (Format Data) is recommended during alpha.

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

Other partitions (EFS, modem, bootloader and so on) keep their stock size and position. `pgpt.img` is the primary GPT of the tested phone; `partitions/sgpt_2g_sys.bin` is the matching backup GPT.

## Status

Working (tested on a real SM-G532G):

* Display, touch, Material 3 Expressive Settings, rounded corners
* Speaker audio, microphone, MP3 and AAC playback
* Dual SIM modem: both IMEIs, baseband, SIM detection, signal
* Wi-Fi, Bluetooth, FM radio, flashlight, brightness, sensors, vibrator
* USB: root ADB, MTP, PTP, RNDIS, MIDI
* Internal storage, microSD, Home / Back / Recents keys

Not working or incomplete:

* Camera (photos and video). Only the flashlight works; 33 C++ symbols of the stock camera library are still unresolved
* GPS
* Hardware video decoding (software decoders only, video is slow)
* Occasional screen glitches and telephony quirks; calls and mobile data only lightly tested
* Google Apps untested (the upstream i9100 MindTheGapps zip is not guaranteed to work)

## Provenance

### Base ROM

* Upstream: [rINanDO/galaxys2-patches](https://github.com/rINanDO/galaxys2-patches), release [`lineage-24.0-20261225`](https://github.com/rINanDO/galaxys2-patches/releases/tag/lineage-24.0-20261225) ("LineageOS 24.0 for i9100")
* File: `lineage-24.0-20261225-UNOFFICIAL-i9100.zip`, 775,283,646 bytes
* SHA-256: `7ac39b4499f64e0ab3afa7de51f5849e1a5c16fde71b418da5b3413868c7e5c4` (equals the digest GitHub shows for that asset)

It is a LineageOS 24.0 / Android 17 build (`CP2A.260605.016`) for the Galaxy S2 (i9100, Exynos 4210); its system image is the starting point. Not used from upstream: its TWRP, PIT, REPIT, Magisk and MindTheGapps zips. Credit for the Android 17 userspace and the i9100 tree belongs to rINanDO and the LineageOS project.

### What was changed

The i9100 system was installed to a 2 GiB partition on the SM-G532G and edited in place on the running phone. A raw dump of `mmcblk0p26` is `system.img.gz` inside the ROM zip. Main changes:

* **Graphics:** i9100 HWC/gralloc replaced; patched stock Mali-T720 userspace plus our own framebuffer hardware composer (`bringup/hwcomposer/`)
* **Audio:** stock MT6737T audio HAL wrapped for the Android 17 audio service (`bringup/audio/`)
* **Radio:** MT6737T modem boot services and the stock MTK build of the Samsung RIL, single and dual SIM (`bringup/ril/`)
* **Media:** replacement `libion.so` (`bringup/codec2/`) because the phone's ION driver breaks Codec2 software decoders
* **Wi-Fi, Bluetooth, FM, sensors:** stock MT6735/MT6737 blobs and firmware with small compatibility fixes (`bringup/init/mtk_wcn.rc`, `bringup/tools/add_shdr5.py`)
* **Flashlight:** `bringup/camera/camera_torch_hal.c`
* **USB modes:** `bringup/init/init.mt6735.usb.rc`
* **Overlays:** SM-G532G hardware keys and rounded corners (`bringup/overlays/`)
* Build properties renamed to SM-G532G / grandppltedx. i9100 HAL file names (for example `audio.primary.exynos4.so`, `camera.smdk4210.so`) are kept on purpose because the board properties still say exynos4

### Vendor blobs

Drivers and firmware for the MT6737T (modem, audio, Mali GPU, Wi-Fi/BT/FM, sensors, camera) are Samsung and MediaTek property, taken from the stock Android 6.0 firmware of the SM-G532G (baseband `G532GDXU1ARC3`), via the `proprietary/` set of the LineageOS 11.0 device tree and from the phone itself. They are redistributed only so the phone can work and are not covered by this repo's sources.

### Kernel

Linux `3.18.140-baopemp-a17`. Base: the grandppltedx 3.18.112 tree ([almondnguyen/lineage-16.0-treble](https://github.com/almondnguyen/lineage-16.0-treble)) merged with upstream Linux v3.18.140 ([gregkh/linux](https://github.com/gregkh/linux)), plus Android 17 changes (for example the SELinux policy loader skips `AVTAB_XPERMS_NLMSG` rules). Build script `tools/build_a17_kernel.py`, workflow `.github/workflows/build-kernel.yml`. GPL v2; the corresponding source is that tree plus this script.

### Recovery and boot images

* `twrp-3.6.1_9-grandpplte-patched`: TWRP 3.6.1_9 for the grandpplte family, patched by this project (skips the "Unmodified System Partition" prompt, adds the `SEANDROIDENFORCE` footer so no SEAndroid warning appears). Same build as the LineageOS 11.0 release.
* `recovery_dual_a17.img`, `boot_trampoline.img`: dual-slot recovery and boot trampoline in the same scheme as the 11.0 release (the stock bootloader write-protects `/system` in a normal boot, so TWRP does the system writes). Both carry the `SEANDROIDENFORCE` footer.
* The images inside the ROM zip are byte copies of the phone's `mmcblk0p13` and `mmcblk0p14` (zero padded to 16 MiB).

### Partition table

`pgpt.img` was read from the tested phone after resizing p26 to 2 GiB and is identical to `partitions/pgpt_2g_sys.bin`.

### How the ROM zip was made

1. Phone booted into TWRP after the last bring-up session.
2. `dd` of `mmcblk0p13`, `mmcblk0p14` and `mmcblk0p26` (2,147,483,648 bytes), `gzip -1` on the phone for the system image.
3. Packed with a small `update-binary` script into one stored zip.

It is a raw dump, so it contains whatever state the system partition had at that time. `/data` is not included.

### This repo

Sources, init files, manifest, overlays, helper tools and the partition table used during bring-up. The system image and proprietary blobs are not in git, only in the release zip.

## Repository layout

| Path | Contents |
| :--- | :--- |
| `.github/workflows/` | kernel build workflow |
| `tools/build_a17_kernel.py` | kernel patch and build script |
| `bringup/hwcomposer/` | hardware composer, region and ION shims |
| `bringup/audio/` | audio HAL wrapper and shim |
| `bringup/ril/` | RIL shim, `rild.rc`, modem boot rc |
| `bringup/camera/` | flashlight HAL, camera symbol audit scripts |
| `bringup/codec2/` | ashmem `libion.so`, MP3 decoder test |
| `bringup/init/` | init `.rc` files, VINTF manifest |
| `bringup/overlays/` | resource overlay sources |
| `bringup/tools/` | ELF fixup and dlopen test tools |
| `partitions/` | 2 GiB GPT binaries (pgpt, sgpt, Odin tar) |

## Credits

rINanDO (Android 17 / LineageOS 24.0 base for i9100), the LineageOS project, the TWRP team, gregkh and almondnguyen (kernel base), Samsung and MediaTek (vendor blobs and firmware).
