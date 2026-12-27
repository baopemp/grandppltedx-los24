import os, subprocess
readelf = r"D:\stuff\AGENT\_tools\android-sdk\ndk\30.0.16248370\toolchains\llvm\prebuilt\windows-x86_64\bin\llvm-readelf.exe"
stage = r"D:\stuff\AGENT\grandppltedx-rom\los24-bringup\mali_a17\mtk_cam_stage"
sysdir = r"D:\stuff\AGENT\grandppltedx-rom\los24-bringup\mali_a17\a17_sys_libs"

def get_syms(path):
    out = subprocess.check_output([readelf, "--dyn-syms", path], stderr=subprocess.STDOUT, text=True, errors="ignore")
    defs, undefs = set(), set()
    for line in out.splitlines():
        parts = line.split()
        if len(parts) >= 8 and parts[0].endswith(":"):
            ndx = parts[6]
            sym = parts[7].split("@")[0]
            if ndx == "UND": undefs.add(sym)
            else: defs.add(sym)
    return defs, undefs

cam_defs, cam_undefs = set(), set()
for fn in os.listdir(stage):
    if fn.endswith(".so"):
        d, u = get_syms(os.path.join(stage, fn))
        cam_defs |= d
        cam_undefs |= u

sys_defs = set()
for fn in os.listdir(sysdir):
    if fn.endswith(".so"):
        d, _ = get_syms(os.path.join(sysdir, fn))
        sys_defs |= d

missing = sorted(s for s in (cam_undefs - cam_defs - sys_defs) if s and s.startswith("_Z"))
print(f"MISSING_CPP_SYMS={len(missing)}")
for s in missing[:60]:
    print("  " + s)
