LineageOS 24.0 (Android 17) for Samsung Galaxy J2 Prime / Grand Prime Plus
SM-G532G  (codename grandppltedx, MediaTek MT6737T, 32-bit ARM)
===========================================================================

Release : v20261227-alpha   (build CP2A.260605.016, 2026-12-27)
Repo    : https://github.com/baopemp/grandppltedx-los24
Status  : EARLY ALPHA. Many things do not work yet. Read WHAT WORKS below.

This is an unofficial binary port. It is NOT built from LineageOS sources for
this phone. It takes a finished LineageOS 24.0 build made for a different
device (Galaxy S2, i9100) and replaces the hardware layer with code that runs
on the SM-G532G. See PROVENANCE for exactly where every piece came from.

The previous project for this phone (LineageOS 11.0, Android 4.4) is a
separate repo and is not affected by this one:
  https://github.com/baopemp/android_device_samsung_grandppltedx  (cm-11.0)


---------------------------------------------------------------------------
1. WARNINGS
---------------------------------------------------------------------------

* This install REPARTITIONS the internal storage. Everything on the phone
  is erased: apps, photos, internal storage.
* Back up your data first. Back up EFS (IMEI, Wi-Fi/BT addresses) and NVRAM
  too if you care about them. A damaged EFS means no IMEI.
* Samsung's stock firmware has a 3 GiB /system partition. Android 17 does
  not fit comfortably, so this port uses a 2 GiB /system partition with a
  different partition table (see section 6). Do not mix partition tables
  from other projects with this one.
* Root ADB is always on in this build (userdebug style). Do not use it as a
  daily driver on untrusted networks or USB hosts.
* You flash at your own risk. A wrong flash can brick the phone. I am not
  responsible for damage.


---------------------------------------------------------------------------
2. FILES IN THE RELEASE
---------------------------------------------------------------------------

lineage-24.0-20261227-UNOFFICIAL-grandppltedx-2g.zip
    The ROM. Flash it in TWRP. It writes the 2 GiB system image to
    /system (mmcblk0p26), boot_trampoline.img to boot (mmcblk0p14) and
    recovery_dual_a17.img to recovery (mmcblk0p13). It refuses to run if
    /system is smaller than 2 GiB.

recovery-dual-a17-2g.tar
    Odin package (AP slot). Holds pgpt.img (the 2 GiB partition table) and
    recovery.img (the dual recovery). This is the one you need when coming
    from stock Samsung firmware. Same format as the recovery-dual-pwrwp
    package in the LineageOS 11.0 release.

pgpt_2g_sys.tar
    Odin package with only the 2 GiB partition table (pgpt.img).

pgpt_stock_restore.tar
    Odin package with Samsung's original partition table (3 GiB system,
    4 GiB data). Use it to go back to stock sizes (section 5).

twrp-3.6.1_9-grandpplte-patched.tar / .img
    Plain patched TWRP 3.6.1. The .tar is for Odin (AP slot), the .img is
    the raw recovery image. Works on a phone that already has the 2 GiB
    table and just needs a recovery. It does not contain the A17 boot slot.

recovery_dual_a17.img
    The dual recovery image by itself (what is inside recovery-dual-a17-2g.tar
    and what the ROM zip writes to mmcblk0p13).

boot_trampoline.img
    The boot image by itself (what the ROM zip writes to mmcblk0p14).

SHA256SUMS.txt
    SHA-256 of every file above.

README.txt
    This file.


---------------------------------------------------------------------------
3. INSTALL FROM STOCK SAMSUNG FIRMWARE
---------------------------------------------------------------------------

You need: a Windows PC, Samsung USB drivers, Odin 3.x, a USB cable, the
release files, and a microSD card (optional, see step 3.9).

3.1  Back up everything (see WARNINGS). Charge the phone above 50 percent.

3.2  Unlock developer options on the phone:
       Settings > About phone > Software info > tap Build number 7 times.
       Settings > Developer options: turn on OEM unlock and USB debugging.

3.3  Power the phone off. Enter Download Mode: hold Volume Down + Home +
     Power, then press Volume Up at the warning screen.
     Make sure the screen shows FRP LOCK: OFF. If it says ON, stop. Boot
     Android, make sure OEM unlock is on and no Google/Samsung account is
     locking the phone, then try again.

3.4  Open Odin on the PC and connect the phone. A blue box with a COM port
     appears.

3.5  In Odin, open the Options tab. UNCHECK Auto Reboot. Leave Re-Partition
     unchecked (no PIT file is used; the table is inside the tar).

3.6  Put recovery-dual-a17-2g.tar in the AP slot (older Odin: PDA) and
     click Start. Wait for PASS. This writes the new partition table and
     the dual recovery.

3.7  The phone is still in Download Mode. Hold Volume Down + Power until
     the screen goes black, then IMMEDIATELY hold Volume Up + Home + Power
     until TWRP opens. Do not let it boot into stock: the new partition
     table does not match the stock system.

3.8  In TWRP:
       Wipe > Format Data, type yes.
       Wipe > Advanced Wipe > select Cache > swipe.
     (Wiping System is not needed, the ROM zip overwrites the whole
     partition. If TWRP cannot mount a partition after repartitioning,
     Advanced Wipe > select it > Repair or Change File System > Change
     File System > EXT4.)

3.9  Get the ROM zip onto the phone. Either:
       - copy it to a microSD card on the PC and insert the card, or
       - connect the phone to the PC while in TWRP (MTP) and copy it to
         internal storage, or
       - adb push lineage-24.0-20261227-UNOFFICIAL-grandppltedx-2g.zip /sdcard/
     Internal storage must be formatted first (step 3.8), otherwise the
     partition may not be mountable.

3.10 In TWRP: Install > select the zip (from Internal Storage or External
     SD) > swipe to confirm. It prints the detected /system size and then
     writes about 2 GiB. This takes several minutes. Wait for
     "Flash complete".

3.11 Reboot > System. The first boot takes several minutes and shows the
     boot animation. Do not interrupt it.

3.12 Normal start boots Android. To open TWRP later, power off, then hold
     Volume Up + Home + Power. (Same dual-boot scheme as the LineageOS 11.0
     release.)

If the setup wizard stalls or the phone drops to a "factory data reset"
screen on first boot, reboot once. If setup still does not finish, from a
PC with USB debugging working:
     adb shell settings put global device_provisioned 1
     adb shell settings --user 0 put secure user_setup_complete 1


---------------------------------------------------------------------------
4. UPDATING WHEN YOU ALREADY HAVE THIS PORT (2 GiB LAYOUT)
---------------------------------------------------------------------------

Boot TWRP (Volume Up + Home + Power), flash the new ROM zip, wipe Cache,
reboot. A clean install (Format Data) is recommended while this is alpha.


---------------------------------------------------------------------------
5. RETURNING TO THE STOCK PARTITION LAYOUT
---------------------------------------------------------------------------

1. Download Mode, Odin, Auto Reboot unchecked.
2. Flash pgpt_stock_restore.tar in the AP slot. Wait for PASS.
3. To get a working phone again, flash complete stock firmware for your
   SM-G532G variant with Odin, or flash another ROM in TWRP and format
   System, Cache and Data first.


---------------------------------------------------------------------------
6. PARTITION LAYOUT (2 GiB LAYOUT)
---------------------------------------------------------------------------

mmcblk0p13   16 MiB   recovery   recovery_dual_a17.img
mmcblk0p14   16 MiB   boot       boot_trampoline.img
mmcblk0p26    2 GiB   /system    ext4 (2097152 KB), SAR (system as root)
mmcblk0p27   64 MiB   /cache
mmcblk0p29  ~5.03 GiB /data      ext4 (5270528 KB), also internal storage
mmcblk1p1             microSD card

All other partitions (EFS, modem, bootloader and so on) keep their stock
size and position. pgpt.img is the primary GPT (first 34 sectors) of the
phone as tested. sgpt_2g_sys.bin in the repo (partitions/) is the matching
backup GPT.


---------------------------------------------------------------------------
7. WHAT WORKS / WHAT DOES NOT (2026-12-27)
---------------------------------------------------------------------------

Working (tested on a real SM-G532G):
  - Display, touch, Material 3 Expressive Settings, rounded corners
  - Audio playback (speaker), microphone, MP3 and AAC playback
  - Dual SIM modem: both IMEIs, baseband, SIM detection, signal bars
  - Wi-Fi, Bluetooth, FM radio, flashlight (torch), brightness, sensors,
    vibrator
  - USB: ADB (root), MTP, PTP, RNDIS, MIDI
  - Internal storage and microSD card
  - Home / Back / Recents hardware keys

Not working or incomplete:
  - Camera (photo/video). Only the flashlight works. The camera library
    from the stock firmware is staged but 33 C++ symbols are still missing.
  - GPS
  - Hardware video decoding (software decoders only, expect slow video)
  - Occasional screen glitches / flicker and telephony quirks remain
  - Mobile data and calls are only lightly tested
  - Google Apps: not tested. The i9100 MindTheGapps zip from the upstream
    project is not guaranteed to work here.


---------------------------------------------------------------------------
8. PROVENANCE
---------------------------------------------------------------------------

8.1 Base ROM (system image)

  Upstream project : https://github.com/rINanDO/galaxys2-patches
  Release used     : lineage-24.0-20261225  ("LineageOS 24.0 for i9100")
  Release page     : https://github.com/rINanDO/galaxys2-patches/releases/tag/lineage-24.0-20261225
  File used        : lineage-24.0-20261225-UNOFFICIAL-i9100.zip
  Size             : 775,283,646 bytes
  SHA-256          : 7ac39b4499f64e0ab3afa7de51f5849e1a5c16fde71b418da5b3413868c7e5c4
                     (equal to the digest GitHub shows for that asset)

  That upstream zip is a LineageOS 24.0 / Android 17 userdebug-style build
  (CP2A.260605.016) for the Samsung Galaxy S2 (i9100, Exynos 4210). Its
  system image is the starting point of this port. Not used from upstream:
  its TWRP, PIT file, REPIT zip, Magisk and MindTheGapps zips.
  All credit for the Android 17 userspace, framework changes and the i9100
  Lineage tree belongs to rINanDO and the LineageOS project.

8.2 What was changed on top of the upstream system image

  The i9100 system was installed to a 2 GiB partition on the SM-G532G, then
  edited in place on the running phone. The result (a raw dump of
  mmcblk0p26) is system.img.gz inside the ROM zip. Changes, in short:
    - Graphics: i9100 Exynos HWC/gralloc replaced. Mali-T720 userspace
      driver from the stock firmware (patched), plus our own hardware
      composer (bringup/hwcomposer/hwcomposer_fb.c, framebuffer based).
    - Audio: stock MT6737T audio HAL wrapped for the Android 17 audio
      service (bringup/audio/audio_mtk_wrap.c, mtk_aud_shim.c).
    - Radio: MT6737T modem boot services plus the stock MTK build of the
      Samsung RIL, single and dual SIM
      (bringup/ril/mtk_ril_shim.c, rild.rc, mtk_ril.rc, manifest.xml).
    - Media: replacement libion.so (bringup/codec2/libion_ashmem.c) because
      the phone's ION driver breaks Android 17 Codec2 software decoders.
    - Wi-Fi, Bluetooth, FM, sensors: stock MT6735/MT6737 blobs and firmware
      with small compatibility patches (bringup/init/mtk_wcn.rc and the
      ELF fixup tool bringup/tools/add_shdr5.py).
    - Flashlight: bringup/camera/camera_torch_hal.c
    - USB gadget modes: bringup/init/init.mt6735.usb.rc
    - SM-G532G hardware key and rounded-corner overlays:
      bringup/overlays/buttons_rro and bringup/overlays/rounded_rro
    - Build properties renamed to SM-G532G / grandppltedx. The i9100 HAL
      file names (for example audio.primary.exynos4.so, camera.smdk4210.so)
      are kept on purpose because the board properties still say exynos4.

8.3 Vendor blobs (proprietary files)

  Hardware drivers and firmware for MT6737T (modem, audio, Mali GPU, Wi-Fi/
  BT/FM, sensors, camera) are Samsung/MediaTek property taken from the stock
  Android 6.0 firmware of the SM-G532G (baseband G532GDXU1ARC3), through
  the proprietary/ file set of the earlier LineageOS 11.0 device tree:
    https://github.com/baopemp/android_device_samsung_grandppltedx (cm-11.0)
  and from the phone itself. They are redistributed here only so the phone
  can work. They are not covered by the sources' license.

8.4 Kernel

  Linux 3.18.140-baopemp-a17 for MT6737T. Source: the grandppltedx 3.18.112
  tree (almondnguyen/lineage-16.0-treble) merged with upstream Linux v3.18.140
  (gregkh/linux), with changes for Android 17 (for example the SELinux
  policy loader skips AVTAB_XPERMS_NLMSG rules). Patch/build script:
  tools/build_a17_kernel.py, workflow .github/workflows/build-kernel.yml.
  The kernel is GPL v2; its corresponding source is that tree plus this
  script.

8.5 Recovery and boot images

  - twrp-3.6.1_9-grandpplte-patched: TWRP 3.6.1_9 for the grandpplte family,
    patched by this project (skips the "Unmodified System Partition" prompt,
    SEANDROIDENFORCE footer so the SEAndroid warning does not appear). This
    is the same build as in the LineageOS 11.0 release.
  - recovery_dual_a17.img and boot_trampoline.img: dual-slot recovery and
    boot trampoline from the same scheme as the 11.0 release (the stock
    bootloader write-protects /system during a normal boot, so boot and
    recovery are arranged so TWRP does the system writes). Both carry the
    SEANDROIDENFORCE footer.
  - Both images inside the ROM zip are byte copies of what is on the
    phone's mmcblk0p13 and mmcblk0p14 (zero padded to 16 MiB).

8.6 Partition table

  pgpt.img is the GPT read from the tested phone after resizing p26 to
  2 GiB. It is verified identical to partitions/pgpt_2g_sys.bin in this repo.

8.7 How the ROM zip was made

  1. Phone booted into TWRP after the last bring-up session.
  2. dd of mmcblk0p13, mmcblk0p14 and mmcblk0p26 (2,147,483,648 bytes),
     gzip -1 on the phone for the system image.
  3. Packed with a small update-binary script (see the release assets and
     the repo) into one zip, stored (not recompressed).
  Because it is a raw dump, the image includes whatever state the phone
  system partition had at that time. It does not include /data.

8.8 This repo

  The sources, init files, manifest, overlays, helper tools and partition
  table in this repo are the work files used during bring-up. The full
  system image and proprietary blobs are not stored in git; they are only in
  the release zip.


---------------------------------------------------------------------------
9. REPOSITORY LAYOUT
---------------------------------------------------------------------------

README.txt                     this file
.github/workflows/             kernel build workflow
tools/build_a17_kernel.py      kernel patch/build script
bringup/hwcomposer/            hardware composer, region and ION shims
bringup/audio/                 audio HAL wrapper and shim
bringup/ril/                   RIL shim, rild.rc, modem boot rc
bringup/camera/                flashlight HAL, camera symbol audit scripts
bringup/codec2/                ashmem libion.so, MP3 decoder test
bringup/init/                  init .rc files, VINTF manifest
bringup/overlays/              resource overlay sources
bringup/tools/                 ELF fixup and dlopen test tools
partitions/                    2 GiB GPT binaries (pgpt, sgpt, Odin tar)


---------------------------------------------------------------------------
10. CREDITS
---------------------------------------------------------------------------

  rINanDO (galaxys2-patches)   Android 17 / LineageOS 24.0 base for i9100
  LineageOS project            LineageOS 24.0
  TWRP team                    TWRP 3.6.1
  gregkh, almondnguyen         Linux 3.18.140 and the 3.18.112 kernel base
  Samsung and MediaTek         vendor blobs and firmware
