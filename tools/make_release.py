#!/usr/bin/env python3
"""Build the release zip: dist/NULD-<version>.zip (run after build.sh, tools/build_neutrino.sh,
addons/ps1/build.sh . dist/ps1.elf and build.sh nuld_hash). Usage: python tools/make_release.py v1.0

Layout, to be copied to the root of the USB drive (server/ goes to the game server instead):
  launcher.elf  nuld/ps1.elf  neutrino/ (NULD's fork, whole)  DVD/  CD/  PS1/
  server/ (nuld_catalog.py, nuld_hash, udpfs_server.py, systemd units)  tools/covers.py  QUICKSTART.txt  LICENSE
"""
import hashlib, os, sys, zipfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ver = sys.argv[1]
ndev, udpfs = os.path.join(ROOT, "dist", "neutrino"), os.path.join(ROOT, "dist", "udpfs_server.py")
name = f"NULD-{ver}"
out = os.path.join(ROOT, "dist", name + ".zip")

QUICKSTART = f"""NULD {ver} - quick start
============================

1. Copy launcher.elf, nuld/, neutrino/, DVD/, CD/ and PS1/ to the root of a FAT32 or exFAT USB drive.
2. Put your PS2 ISOs in DVD/ (CD games in CD/). Homebrew: APPS/.
   PS1 games: .bin files in PS1/ on an SCPH-75000 or 77000; on the others, POPStarter VCDs in POPS/.
3. On the PS2, start mass0:/launcher.elf (uLaunchELF, or FreeMcBoot's autoboot).
4. Pick a game and press X. The first boot writes mass0:/nuld/config.ini with every setting, commented.

Buttons: left/right (or up/down) move, L1/R1 filter, square changes the view, triangle per-game options,
circle achievements, X play, SELECT data overlay.
In a game: L1+L2+R1+R2+START+SELECT opens the menu (restart, power off).

Optional
- English / Português: in config.ini set  [ui] idioma = en  or  idioma = pt  (Spanish is the default).
- Covers: plug in the network cable; the missing ones download at boot.
  Your own: tools/covers.py turns PNG/JPG files named by serial (SLUS-21376.png) into the .c16 pair for
  mass0:/covers/ (python3 covers.py IN_DIR OUT_DIR; needs numpy and Pillow).
  No DNS on your router? Set  [red] dns = 1.1.1.1  in config.ini.
- Back to NULD from a game: NULD installs BOOT/NULD.ELF on your memory card; set it as FMCB's autoboot.
- Coming from ORBIT (v1.1 or older): the first boot moves mass0:/orbit/ to mass0:/nuld/, keeps BOOT/ORBIT.ELF
  up to date (an FMCB autoboot pointing at it keeps working) and keeps using VMC/ORBIT.bin as the shared card.
- Achievements: sign in to RetroAchievements from the setup panel's PHONE tab (network cable in).
- Games from a home server: see server/README.txt (wired network needed).

Website and setup video: https://danielnuld.github.io/nuld/
Source: https://github.com/danielnuld/nuld (GPL-3.0; the Neutrino fork is AFL-3.0)
"""

SERVER = """NULD game server (Linux)
=========================

Serves your ISOs to the PS2 over the network, with udpfs (Neutrino's) and NULD's catalog.

1. Put the ISOs in <root>/DVD (and <root>/CD), e.g. /srv/data/ps2/DVD. ZSO files (maxcso
   --block=2048) work too: the server decompresses them, with Python's lz4 (sudo apt install python3-lz4, or
   pip install lz4).
2. Copy this folder to the server, e.g. ~/nuld, and install both services (user services):
     mkdir -p ~/.config/systemd/user && cp *.service ~/.config/systemd/user/
     edit the --root in both if your folder is not /srv/data/ps2
     systemctl --user daemon-reload && systemctl --user enable --now udpfs nuld-catalog
     loginctl enable-linger $USER      (keep them running without a login)
3. Allow UDP 62966 (udpfs) and TCP 18290 (catalog) in the firewall.
4. On the PS2, config.ini:  [juegos] origen = usb, udpfs   and   servidor = <server IP>
5. Use a cable: udpfs does not survive WiFi packet loss.

nuld_hash is a static x86_64 Linux binary (the launcher's own ISO and memory-card code). nuld_catalog.py needs
only Python 3. curl http://<server>:18290/catalog lists what the PS2 will see.
"""

UNITS = {
    "nuld-catalog.service": """[Unit]
Description=NULD game catalog for the PS2 launcher
After=network-online.target

[Service]
Environment=PYTHONUNBUFFERED=1
ExecStart=/usr/bin/python3 %h/nuld/nuld_catalog.py --root /srv/data/ps2 --port 18290
Restart=always
RestartSec=5

[Install]
WantedBy=default.target
""",
    "udpfs.service": """[Unit]
Description=UDPFS server for the PS2 (Neutrino)
After=network-online.target

[Service]
Environment=PYTHONUNBUFFERED=1
ExecStart=/usr/bin/python3 %h/nuld/udpfs_server.py --root-dir /srv/data/ps2 --enable-compression
Restart=on-failure
RestartSec=5

[Install]
WantedBy=default.target
""",
}

os.makedirs(os.path.dirname(out), exist_ok=True)
with zipfile.ZipFile(out, "w", zipfile.ZIP_DEFLATED) as z:
    def add(src, arc, mode=0o644):
        info = zipfile.ZipInfo.from_file(src, f"{name}/{arc}")
        info.external_attr = (mode | 0o100000) << 16
        with open(src, "rb") as f:
            z.writestr(info, f.read(), zipfile.ZIP_DEFLATED)

    def text(arc, s, mode=0o644):
        info = zipfile.ZipInfo(f"{name}/{arc}", (2026, 10, 4, 0, 0, 0))
        info.external_attr = (mode | 0o100000) << 16
        z.writestr(info, s.replace("\n", "\r\n") if arc.endswith(".txt") else s, zipfile.ZIP_DEFLATED)

    add(os.path.join(ROOT, "launcher.elf"), "launcher.elf")
    add(os.path.join(ROOT, "dist", "ps1.elf"), "nuld/ps1.elf")
    for dirpath, _, files in os.walk(ndev):
        for f in files:
            p = os.path.join(dirpath, f)
            add(p, "neutrino/" + os.path.relpath(p, ndev).replace("\\", "/"))
    text("DVD/put your PS2 DVD ISOs here.txt", "")
    text("CD/put your PS2 CD ISOs here.txt", "")
    text("PS1/put your PS1 .bin files here.txt", "")
    add(os.path.join(ROOT, "tools", "covers.py"), "tools/covers.py", 0o755)
    add(os.path.join(ROOT, "tools", "nuld_catalog.py"), "server/nuld_catalog.py", 0o755)
    add(os.path.join(ROOT, "nuld_hash"), "server/nuld_hash", 0o755)
    add(udpfs, "server/udpfs_server.py", 0o755)
    for n, s in UNITS.items():
        text("server/" + n, s)
    text("server/README.txt", SERVER)
    text("QUICKSTART.txt", QUICKSTART)
    add(os.path.join(ROOT, "LICENSE"), "LICENSE")

h = hashlib.sha256(open(out, "rb").read()).hexdigest().upper()
print(out, os.path.getsize(out), "bytes")
print("launcher.elf SHA-256", hashlib.sha256(open(os.path.join(ROOT, "launcher.elf"), "rb").read()).hexdigest().upper())
print("zip SHA-256", h)

# self-update assets (#15): update.txt + update.sig + NULD's files, uploaded next to the zip
import subprocess
subprocess.run([sys.executable, os.path.join(ROOT, "tools", "make_update.py"), ver], check=True)
