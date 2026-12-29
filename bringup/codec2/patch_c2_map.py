import os
d = r"D:\stuff\AGENT\grandppltedx-rom\los24-bringup\logs_20261229"
s_map = open(os.path.join(d, "ion_map_stub.bin"), "rb").read()
for fn, off in [("apex_libcodec2_vndk.ashmem2.so", 0x81490), ("libcodec2_vndk.ashmem2.so", 0x80f4c)]:
    p = os.path.join(d, fn)
    b = bytearray(open(p, "rb").read())
    print(fn, f"map @ 0x{off:x}: orig={b[off:off+4].hex()}")
    assert b[off:off+2] == bytes.fromhex("2de9")
    b[off:off+len(s_map)] = s_map
    open(p, "wb").write(b)
    print(f"Patched ion_map ({len(s_map)} B) into {fn}")