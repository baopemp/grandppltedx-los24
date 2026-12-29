import os, re, subprocess, sys

py = sys.executable
shdr = r"D:\stuff\AGENT\grandppltedx-rom\los24-bringup\add_shdr5.py"
readelf = r"D:\stuff\AGENT\_tools\android-sdk\ndk\30.0.16248370\toolchains\llvm\prebuilt\windows-x86_64\bin\llvm-readelf.exe"
src_root = r"D:\stuff\AGENT\grandppltedx-rom\cm11-build\proprietary\lib"
stage = r"D:\stuff\AGENT\grandppltedx-rom\los24-bringup\mali_a17\mtk_cam_stage"

system_libs = {
    "libc.so", "libm.so", "libdl.so", "liblog.so", "libz.so", "libc++.so",
    "libutils.so", "libcutils.so", "libbinder.so", "libui.so", "libgui.so",
    "libcamera_client.so", "libcamera_metadata.so", "libhardware.so",
    "libEGL.so", "libGLESv2.so", "libGLESv1_CM.so", "libstdc++.so",
    "libnativewindow.so", "libsync.so", "libion.so", "libmedia.so",
    "libstagefright.so", "libstagefright_foundation.so", "libjpeg.so",
    "libskia.so", "libexpat.so", "libsqlite.so", "libcrypto.so", "libssl.so",
    "libstlport.so", "libicui18n.so", "libicuuc.so", "libpng.so",
    "libnvram.so", "libcustom_nvram.so", "libnvram_platform.so", "libnvram_sec.so", "libion_mtk.so"
}

def get_needed(path):
    out = subprocess.check_output([readelf, "-d", path], stderr=subprocess.STDOUT, text=True, errors="ignore")
    deps = []
    for line in out.splitlines():
        if "(NEEDED)" in line and "[" in line:
            deps.append(line.split("[")[1].split("]")[0])
    # Also scan strings for dlopen'd libcam*.so / libmmsdk*.so / libmtkjpeg.so / libJpgEncPipe.so
    data = open(path, "rb").read()
    for m in re.finditer(rb'(lib[A-Za-z0-9_.-]+\.so)\x00', data):
        s = m.group(1).decode("ascii", "ignore")
        if s.startswith(("libcam", "libfeature", "libimageio", "libJpg", "libmtkjpeg", "libmmsdk", "libcustom_cam")):
            if s not in deps:
                deps.append(s)
    return deps

seen = set(os.listdir(stage))
queue = [os.path.join(src_root, "libcam_platform.so")]
# Also seed any dlopen'd libs referenced by already-staged libs
for fn in list(seen):
    if fn.endswith(".so"):
        for dep in get_needed(os.path.join(stage, fn)):
            if dep not in seen and dep not in system_libs:
                cand = os.path.join(src_root, dep)
                if os.path.exists(cand):
                    queue.append(cand)

added = []
while queue:
    cur = queue.pop(0)
    name = os.path.basename(cur)
    if name in seen or name in system_libs:
        continue
    seen.add(name)
    dst = os.path.join(stage, name)
    subprocess.check_call([py, shdr, cur, dst], stdout=subprocess.DEVNULL)
    added.append(name)
    for dep in get_needed(cur):
        if dep not in seen and dep not in system_libs:
            cand = os.path.join(src_root, dep)
            if os.path.exists(cand):
                queue.append(cand)

print(f"ADDED_COUNT={len(added)}")
for a in sorted(added):
    print("  " + a)