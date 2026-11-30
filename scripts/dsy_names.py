"""Name a main.dol's SDK functions with Dolphin's signature database (Dolphin's Sys/totaldb.dsy).

Each database entry is (checksum, size, name): Dolphin's checksum of a function's instructions with addresses
masked out (HashSignatureDB::ComputeCodeChecksum). Every function start in the DOL (port_addresses.Dol) is hashed
one instruction at a time, and each length that hits an entry of that size and checksum is a candidate. Only names
that land on exactly one address are printed as sure.

usage: python dsy_names.py <main.dol> <totaldb.dsy> [name ...]   (no names: every unique match)
"""
import os
import struct
import sys
from collections import defaultdict

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from port_addresses import Dol  # noqa: E402


def load_dsy(path):
    b = open(path, "rb").read()
    (n,) = struct.unpack_from("<I", b, 0)
    out = {}
    for i in range(n):
        csum, size = struct.unpack_from("<II", b, 4 + i * 136)
        name = b[12 + i * 136:12 + i * 136 + 128].split(b"\0")[0].decode("latin-1")
        out.setdefault((size, csum), []).append(name)
    return out


def step(sum_, ins):
    op = ins & 0xFC000000
    aux = op >> 26
    op2 = op3 = 0
    if aux == 4:
        op2 = ins & 0x3F
        if op2 in (0, 8, 16, 21, 22):
            op3 = ins & 0x7C0
    elif aux in (7, 8, 10, 11, 12, 13, 14, 15):
        op2 = ins & 0x03FF0000
    elif aux in (19, 31, 63):
        op2 = ins & 0x7FF
    elif aux == 59:
        op2 = ins & 0x3F
        if op2 < 16:
            op3 = ins & 0x7C0
    elif 32 <= aux < 56:
        op2 = ins & 0x03FF0000
    sum_ = ((sum_ << 17) & 0xFFFE0000) | ((sum_ >> 15) & 0x1FFFF)
    return sum_ ^ (op | op2 | op3)


def main():
    dol = Dol(sys.argv[1])
    db = load_dsy(sys.argv[2])
    sizes = {s for s, _ in db}
    max_size = max(sizes)
    found = defaultdict(set)  # name -> addresses
    for s in dol.starts:
        limit = min(dol.ends[s] + 0x80, s + max_size)
        sum_ = 0
        a = s
        while a < limit:
            sum_ = step(sum_, dol.w(a))
            a += 4
            size = a - s
            if size in sizes:
                for name in db.get((size, sum_), ()):
                    found[name].add(s)
    wanted = sys.argv[3:]
    for name in sorted(found, key=lambda n: min(found[n])):
        if wanted and name not in wanted:
            continue
        addrs = sorted(found[name])
        if len(addrs) == 1:
            print(f"{addrs[0]:08X} {name}")
        elif wanted:
            print(f"?? {name}: {' '.join(f'{x:08X}' for x in addrs)}")
    for name in wanted:
        if name not in found:
            print(f"-- {name}: not found")


if __name__ == "__main__":
    main()
