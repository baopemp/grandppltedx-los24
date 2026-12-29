import struct
import sys

src = sys.argv[1]
dst = sys.argv[2]

data = bytearray(open(src, "rb").read())

# Parse ELF32 PT_LOAD segments to map vaddr -> file offset accurately
e_phoff = struct.unpack_from("<I", data, 28)[0]
e_phentsize, e_phnum = struct.unpack_from("<HH", data, 42)
loads = []
for i in range(e_phnum):
    off = e_phoff + i * e_phentsize
    p_type, p_offset, p_vaddr, p_paddr, p_filesz, p_memsz, p_flags, p_align = struct.unpack_from("<IIIIIIII", data, off)
    if p_type == 1:
        loads.append((p_vaddr, p_offset, p_filesz))

def v2f(vaddr):
    for pv, po, pf in loads:
        if pv <= vaddr < pv + pf:
            return po + (vaddr - pv)
    raise ValueError(f"vaddr {hex(vaddr)} not in PT_LOAD")

def encode_thumb_bl(pc, target):
    delta = target - (pc + 4)
    if delta < -(1 << 24) or delta >= (1 << 24) or (delta & 1):
        raise ValueError(f"BL out of range: {hex(pc)} -> {hex(target)}")
    s = (delta >> 24) & 1
    i1 = (delta >> 23) & 1
    i2 = (delta >> 22) & 1
    j1 = (~(i1 ^ s)) & 1
    j2 = (~(i2 ^ s)) & 1
    imm10 = (delta >> 12) & 0x3FF
    imm11 = (delta >> 1) & 0x7FF
    hw1 = 0xF000 | (s << 10) | imm10
    hw2 = 0xD000 | (j1 << 13) | (j2 << 11) | imm11
    return struct.pack("<HH", hw1, hw2)

def encode_thumb_b16(pc, target):
    delta = target - (pc + 4)
    if delta < -2048 or delta > 2046 or (delta & 1):
        raise ValueError(f"B16 out of range: {hex(pc)} -> {hex(target)}")
    imm11 = (delta >> 1) & 0x7FF
    hw = 0xE000 | imm11
    return struct.pack("<H", hw)

# 1. HciLayer::impl::on_hci_event (hci_layer.cc:493): COMMAND_COMPLETE with empty queue
f1 = v2f(0x75558c)
assert data[f1:f1+2] == b"\x07\x20", f"Unexpected bytes at 0x75558c (file {hex(f1)}): {data[f1:f1+2].hex()}"
data[f1:f1+2] = b"\x05\x20"

# 2. HciLayer::impl::on_hci_event (hci_layer.cc:502): COMMAND_STATUS with empty queue
f2 = v2f(0x7557a8)
assert data[f2:f2+2] == b"\x07\x20", f"Unexpected bytes at 0x7557a8 (file {hex(f2)}): {data[f2:f2+2].hex()}"
data[f2:f2+2] = b"\x05\x20"

# 3. on_command_status_or_complete (hci_layer.cc:256): opcode mismatch -> warn + clean return without popping queue
f3 = v2f(0x7588b4)
orig_3 = bytes.fromhex("07204ff48072634683f1cefb")
assert bytes(data[f3:f3+12]) == orig_3, f"Unexpected bytes at 0x7588b4 (file {hex(f3)}): {data[f3:f3+12].hex()}"
patch_3 = b"\x05\x20\xff\x22\x63\x46" + encode_thumb_bl(0x7588ba, 0x8dc05c) + encode_thumb_b16(0x7588be, 0x75867a)
assert len(patch_3) == 12
data[f3:f3+12] = patch_3

open(dst, "wb").write(data)
print("PATCHED_OK:", dst, "len=", len(data), "bias=", hex(0x75558c - f1))
print("patch_3 hex:", patch_3.hex())
