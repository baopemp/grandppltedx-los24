# grandppltedx-los24

Experimental LineageOS 24.0 (Android 17, `CP2A.260605.016`) binary-port bring-up tree, shims, overlays, 2 GiB GPT layout, and `Linux 3.18.140-baopemp-a17` kernel builder for Samsung Galaxy J2 Prime / Grand Prime Plus (`SM-G532G` / `grandppltedx`, MediaTek `MT6737T` / `mt6735`, ARMv7 32-bit, Mali-T720 MP2).

Kept completely separate from `baopemp/android_device_samsung_grandppltedx` (`cm-11.0`).

## Current Bring-Up Status (2026-12-27 Alpha)

### Working
* Display & HWC (`bringup/hwcomposer/hwcomposer_fb.c`): shadow-buffered direct `HWC_OVERLAY` compositor with NEON `PREMULT` blending, `dim_rect()` for `SOLID_COLOR` dim layers, `59.71 Hz` VSYNC, triple buffering, and `0` Mali `TRANSLATION_FAULT`s.
* Native MTK Audio (`bringup/audio/`): wraps `audio.primary.mt6737t.so` with `audio_mtk_wrap.c` and `mtk_aud_shim.c` (`AudioALSAHardware`), speaker playback (`pcm8p`), and microphone capture (`pcm1c` at 48 kHz).
* Dual SIM RIL / Modem (`bringup/ril/`): `MT6737T` `md1` boots cleanly via `ccci_fsd`/`ccci_mdinit`; `libsec-ril.so` + `libsec-ril-dsds.so` with `mtk_ril_shim.c` (`pthread_mutexattr_init` fix) expose baseband `G532GDXU1ARC3`, both IMEIs (Slot 0 and Slot 1), USIM detection, and cellular signal.
* MP3 / Codec2 (`bringup/codec2/libion_ashmem.c`): ashmem-backed `libion.so` replacing AOSP ION for `mediaswcodec` so `c2.android.mp3.decoder` decodes cleanly without `3.18.140` `ION_IOC_FREE` corruption.
* Wi-Fi (`CONSYS_6735`), Bluetooth (early `/dev/stpbt` boot race fixed), FM Radio (`MT6627`), Quick Settings Torch (`bringup/camera/camera_torch_hal.c`), Brightness control, Sensors (`BMA254` / `STK3013`), Vibrator, internal emulated storage, and external SD card.
* USB interfaces (`bringup/init/init.mt6735.usb.rc`): `adb`, `mtp`, `mtp,adb`, `ptp`, `ptp,adb`, `rndis`, `rndis,adb`, `midi`, `accessory`, `audio_source`, and `mass_storage` triggers over `/sys/class/android_usb/android0/`.
* UI & overlays (`bringup/overlays/`): Material 3 Expressive Settings, `grandppltedx_rounded_rro` (`28dp`/`20dp`/`8dp` corners), and `grandppltedx_buttons_rro` (`config_deviceHardwareKeys=83`, `config_deviceHardwareWakeKeys=65`, no key backlight).

### Known Limitations / WIP
* Full camera sensor HAL (`camera.mt6737t.so`) is staged and audited (33 missing Android 6.0 C++ symbols remaining); currently Quick Settings Torch only.
* GPS (`mnld` / `/dev/stpgps`) not yet bridged.
* Hardware video codecs (`OMX.MTK.*`) are not bridged; software Codec2 decoders are used.
* Early experimental release: expect rough edges and occasional visual/telephony quirks.

## 2 GiB System Partition Layout

Stock `SM-G532G` `/system` (`mmcblk0p26`) is too small for Android 17. This port uses a `2 GiB` (`2,097,152` KB) `/system` partition:
* `mmcblk0p13` (`16 MiB`): `recovery` (`recovery.img`)
* `mmcblk0p14` (`16 MiB`): `boot` (`boot.img`)
* `mmcblk0p26` (`2 GiB`): `system` (EXT4 SAR)
* `mmcblk0p27` (`64 MiB`): `cache`
* `mmcblk0p29` (`~5.03 GiB`): `userdata`

The GPT binaries are included under `partitions/` (`pgpt_2g_sys.bin`, `pgpt_2g_sys.tar`, `sgpt_2g_sys.bin`).

## Installation (First-Time / Repartitioned Devices)

1. Back up EFS, NVRAM, and personal data before repartitioning.
2. Flash `pgpt_2g_sys.tar` in Odin (BL/AP slot) to apply the `2 GiB` `/system` partition layout (or verify `mmcblk0p26` is already `2097152` KB).
3. Boot TWRP and format `/data` and `/cache`.
4. Flash the `lineage-24.0-*-UNOFFICIAL-grandppltedx-2g.zip` archive in TWRP. It verifies `mmcblk0p26` is at least `2 GiB`, writes `system.img.gz` to `mmcblk0p26`, flashes `boot.img` to `mmcblk0p14`, and flashes `recovery.img` to `mmcblk0p13`.
5. Reboot to system.

## Repository Layout

* `.github/workflows/build-kernel.yml`: GitHub Actions workflow for `3.18.140-baopemp-a17`.
* `tools/build_a17_kernel.py`: kernel build and patch script.
* `bringup/`: shims, HAL wrappers, init `.rc` files, VINTF manifest, RRO sources, and diagnostic utilities.
* `partitions/`: `2 GiB` `/system` GPT binaries (`pgpt_2g_sys.bin`, `pgpt_2g_sys.tar`, `sgpt_2g_sys.bin`).
