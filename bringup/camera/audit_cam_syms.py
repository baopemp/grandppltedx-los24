import os, subprocess

readelf = r"D:\stuff\AGENT\_tools\android-sdk\ndk\30.0.16248370\toolchains\llvm\prebuilt\windows-x86_64\bin\llvm-readelf.exe"
stage = r"D:\stuff\AGENT\grandppltedx-rom\los24-bringup\mali_a17\mtk_cam_stage"

def get_syms(path):
    out = subprocess.check_output([readelf, "--dyn-syms", path], stderr=subprocess.STDOUT, text=True, errors="ignore")
    defs, undefs = set(), set()
    for line in out.splitlines():
        parts = line.split()
        if len(parts) >= 8 and parts[0].endswith(":"):
            ndx = parts[6]
            sym = parts[7].split("@")[0]
            if ndx == "UND":
                undefs.add(sym)
            else:
                defs.add(sym)
    return defs, undefs

all_defs = set()
all_undefs = set()
for fn in os.listdir(stage):
    if not fn.endswith(".so"): continue
    d, u = get_syms(os.path.join(stage, fn))
    all_defs |= d
    all_undefs |= u

ext_undefs = sorted(u for u in (all_undefs - all_defs) if u and not u.startswith("__aeabi_") and not u.startswith("__gnu_"))
cam_ui_gui = [s for s in ext_undefs if any(k in s for k in ["CameraParameters", "GraphicBuffer", "BufferQueue", "IGraphicBuffer", "Surface", "Fence", "Region", "Parcel", "IPCThread", "Sensor", "IServiceManager", "ProcessState", "DisplayEvent", "String8", "String16", "VectorImpl", "SortedVector", "RefBase", "Thread", "Mutex", "Condition", "BlobCache", "PixelFormat", "bytesPerPixel", "native_handle"])]
print(f"TOTAL_EXT_UNDEFS={len(ext_undefs)} CAM_UI_GUI_COUNT={len(cam_ui_gui)}")
for s in cam_ui_gui[:80]:
    print("  " + s)
