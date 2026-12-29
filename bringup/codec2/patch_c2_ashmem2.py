import os
d = r"D:\stuff\AGENT\grandppltedx-rom\los24-bringup\logs_20261229"
s_alloc = open(os.path.join(d, "ion_alloc_stub.bin"), "rb").read()
s_dup   = open(os.path.join(d, "ion_dup_stub.bin"), "rb").read()
s_free  = open(os.path.join(d, "ion_free_stub.bin"), "rb").read()
s_sync  = bytes.fromhex("00207047")

def check_and_patch(src, dst, delta):
    b = bytearray(open(os.path.join(d, src), "rb").read())
    offs = {
        "free":     0x811f8 - delta,
        "alloc":    0x81360 - delta,
        "share":    0x81628 - delta,
        "alloc_fd": 0x8175c - delta,
        "import":   0x818f4 - delta,
        "sync_fd":  0x81a0c - delta,
    }
    for k, off in offs.items():
        hdr = b[off:off+2]
        assert hdr in (bytes.fromhex("2de9"), bytes.fromhex("70b5"), bytes.fromhex("f0b5"), bytes.fromhex("b0b5")), f"{src} {k} @ 0x{off:x} got {b[off:off+4].hex()}"
    b[offs["free"]:offs["free"]+len(s_free)]         = s_free
    b[offs["alloc"]:offs["alloc"]+len(s_alloc)]      = s_alloc
    b[offs["share"]:offs["share"]+len(s_dup)]        = s_dup
    b[offs["alloc_fd"]:offs["alloc_fd"]+len(s_alloc)]= s_alloc
    b[offs["import"]:offs["import"]+len(s_dup)]      = s_dup
    b[offs["sync_fd"]:offs["sync_fd"]+len(s_sync)]   = s_sync
    outp = os.path.join(d, dst)
    open(outp, "wb").write(b)
    print(f"Patched {dst} ({len(b)} B) cleanly!")

check_and_patch("apex_libcodec2_vndk.so", "apex_libcodec2_vndk.ashmem2.so", 0)
check_and_patch("libcodec2_vndk.so", "libcodec2_vndk.ashmem2.so", 0x544)