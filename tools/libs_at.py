#!/usr/bin/env python3
"""nm launcher.elf | libs_at.py NAME=address...: are the network and TLS libraries where a console did not freeze?
If not, add the difference to the pads in src/pad.c (AddSession: .text; the Rx stack: .rodata, less what .text took;
_sif_cmd_data: .bss, less those two), and try the result on a console. A stripped ELF has no symbols: nothing to check."""
import os
import sys

have = {p[2]: int(p[0], 16) for p in (l.split() for l in sys.stdin) if len(p) == 3}
bad = 0
for want in sys.argv[1:] if have else []:
    name, at = want.split("=")
    off = int(at, 16) - have[name] if name in have else None
    if off != 0:
        bad = 1
        print(f"libs_at: {name} is {'missing' if off is None else f'{off:+d} bytes from its place'}")
if bad:
    print("libs_at: this build can freeze on a console, see src/pad.c")
sys.exit(bad if os.environ.get("CI") else 0)
