import os, subprocess, sys

py = sys.executable
shdr = r"D:\stuff\AGENT\grandppltedx-rom\los24-bringup\add_shdr5.py"
readelf = r"D:\stuff\AGENT\_tools\android-sdk\ndk\30.0.16248370\toolchains\llvm\prebuilt\windows-x86_64\bin\llvm-readelf.exe"
src_root = r"D:\stuff\AGENT\grandppltedx-rom\cm11-build\proprietary\lib"
stage = r"D:\stuff\AGENT\grandppltedx-rom\los24-bringup\mali_a17\mtk_cam_stage"
os.makedirs(stage, exist_ok=True)

system_libs = {
    "libc.so", "libm.so", "libdl.so", "liblog.so", "libz.so", "libc++.so",
    "libutils.so", "libcutils.so", "libbinder.so", "libui.so", "libgui.so",
    "libcamera_client.so", "libcamera_metadata.so", "libhardware.so",
    "libEGL.so", "libGLESv2.so", "libGLESv1_CM.so", "libstdc++.so",
    "libnativewindow.so", "libsync.so", "libion.so", "libmedia.so",
    "libstagefright.so", "libstagefright_foundation.so", "libjpeg.so",
    "libskia.so", "libexpat.so", "libsqlite.so", "libcrypto.so", "libssl.so",
    "libstlport.so", "libicui18n.so", "libicuuc.so", "libpng.so"
}

def get_needed(path):
    out = subprocess.check_output([readelf, "-d", path], stderr=subprocess.STDOUT, text=True, errors="ignore")
    deps = []
    for line in out.splitlines():
        if "(NEEDED)" in line and "[" in line:
            deps.append(line.split("[")[1].split("]")[0])
    return deps

queue = [os.path.join(src_root, "hw", "camera.mt6737t.so")]
seen = set()
staged = []
missing = []

while queue:
    cur = queue.pop(0)
    name = os.path.basename(cur)
    if name in seen:
        continue
    seen.add(name)
    dst = os.path.join(stage, name)
    subprocess.check_call([py, shdr, cur, dst], stdout=subprocess.DEVNULL)
    staged.append(name)
    for dep in get_needed(cur):
        if dep in seen or dep in system_libs:
            continue
        cand = os.path.join(src_root, dep)
        if os.path.exists(cand):
            queue.append(cand)
        else:
            missing.append(dep)

print(f"STAGED_COUNT={len(staged)}")
print("MISSING_VENDOR=" + ",".join(sorted(set(missing))))
print("STAGED_LIST=" + ",".join(sorted(staged)))
