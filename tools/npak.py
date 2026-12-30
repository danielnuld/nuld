#!/usr/bin/env python3
"""neutrino.pak: a Neutrino folder in one file (src/npak.c). Usage: python3 tools/npak.py DIR OUT"""
import os, struct, sys


def pack(src):
    files = sorted(os.path.relpath(os.path.join(d, f), src).replace("\\", "/") for d, _, fs in os.walk(src) for f in fs)
    out = b"NPAK" + struct.pack("<I", len(files))
    for f in files:
        name, data = f.encode(), open(os.path.join(src, f), "rb").read()
        assert len(name) < 56, f
        out += name.ljust(56, b"\0") + struct.pack("<I", len(data)) + data
    return out


if __name__ == "__main__":
    open(sys.argv[2], "wb").write(pack(sys.argv[1]))
