"""Small tools for finding addresses in a main.dol by hand (needs: pip install capstone).

  python dolhunt.py <dol> dis <addr> [count]       disassemble, function starts marked with ----
  python dolhunt.py <dol> func <addr>              the whole function holding addr
  python dolhunt.py <dol> callers <addr>           every bl/b to addr
  python dolhunt.py <dol> refs <addr>              every lis+addi/ori/load/store pair, or r13/r2 offset, reaching addr
  python dolhunt.py <dol> str <text>               where a string is, and the code that refers to it
"""
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from port_addresses import Dol, refs  # noqa: E402
import capstone  # noqa: E402

md = capstone.Cs(capstone.CS_ARCH_PPC, capstone.CS_MODE_32 | capstone.CS_MODE_BIG_ENDIAN)


def dis(dol, start, count):
    starts = set(dol.starts)
    for a in range(start, start + count * 4, 4):
        if a in starts:
            print(f"---- {a:08X}")
        w = dol.w(a)
        ins = list(md.disasm(struct.pack(">I", w), a))
        text = f"{ins[0].mnemonic} {ins[0].op_str}" if ins else f".word 0x{w:08X}"
        print(f"  {a:08X}  {w:08X}  {text}")


def branch_target(a, ins):
    if ins >> 26 != 18:
        return None
    off = ins & 0x03FFFFFC
    if off & 0x02000000:
        off -= 0x04000000
    return off if ins & 2 else a + off


def main():
    dol = Dol(sys.argv[1])
    cmd = sys.argv[2]
    if cmd == "dis":
        dis(dol, int(sys.argv[3], 16), int(sys.argv[4], 0) if len(sys.argv) > 4 else 40)
    elif cmd == "func":
        s = dol.func_of(int(sys.argv[3], 16))
        dis(dol, s, (dol.ends[s] - s) // 4)
    elif cmd == "callers":
        t = int(sys.argv[3], 16)
        for lo, hi in dol.text:
            for a in range(lo, hi, 4):
                if branch_target(a, dol.w(a)) == t:
                    print(f"{a:08X} in {dol.func_of(a):08X} {'bl' if dol.w(a) & 1 else 'b'}")
    elif cmd == "refs":
        t = int(sys.argv[3], 16)
        for s in dol.starts:
            for i, addr in refs(dol, s).items():
                if addr == t:
                    print(f"{s + i * 4:08X} in {s:08X}")
    elif cmd == "str":
        needle = sys.argv[3].encode()
        lo = min(dol.words)
        hi = max(dol.words) + 4
        blob = b"".join(struct.pack(">I", dol.w(a)) for a in range(lo, hi, 4))
        i = blob.find(needle)
        while i >= 0:
            addr = lo + i
            print(f"string at {addr:08X}")
            for s in dol.starts:
                for k, r in refs(dol, s).items():
                    if r == addr:
                        print(f"   used at {s + k * 4:08X} in {s:08X}")
            i = blob.find(needle, i + 1)


if __name__ == "__main__":
    main()
