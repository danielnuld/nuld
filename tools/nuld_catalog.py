#!/usr/bin/env python3
"""nuld-catalog: the game server's list of PS2 games for the NULD launcher (phase 17).

GET  /catalog        one line per ISO or ZSO under <root>/DVD and <root>/CD, tab-separated:
                     path  size  serial  hash  title   (serial SLUS_213.76 form, hash = rcheevos rc_hash_ps2,
                     "-" while not hashed yet or unreadable). Answered from the cache, never waiting for a hash:
                     a background thread hashes new or changed ISOs (key: path, size, mtime) with nuld_hash.
                     A ZSO (X.zso) is listed as udpfs_server.py --enable-compression serves it, X.zso.iso with the
                     size of the ISO inside, so the PS2 starts it as any ISO and the server decompresses it.
                     Then the apps under <root>/APPS, OPL layout (a loose .elf, or a folder with title.cfg "title=" and
                     "boot="): path APPS/<URL-quoted path under APPS>, serial and hash "-".
GET  /app/<quoted path>  the app's ELF (the launcher downloads it to its USB and runs it)
GET  /art/<quoted name>  <root>/ART/<name>, OPL's art next to the games (the launcher asks for <SERIAL>_COV.png|jpg
                     and <ELF>_COV.png|jpg of the server's games and apps that have no cover yet)
GET  /cover/<name>.c16  the same ART/ as .c16, converted with covers.py (numpy, Pillow; nothing is written) and
                     kept in RAM: <name> is the cover file name the launcher would read on its USB, a serial's
                     SLUS-20946 / SLUS-20946_s / SLUS-20946_h (tall) or an app's title (square). The scanner
                     also downloads missing game art from xlenore/ps2-covers into ART/ and converts everything
                     into RAM, so the launcher needs no internet, no USB and no conversion wait for covers
POST /vmc/<name>     creates <root>/VMC/<name>.bin (empty 8 MB card, the launcher's format) if missing.
GET  /vmc/<name>/list               the card's root, one "name<TAB>mode<TAB>modified hex" line per entry
GET  /vmc/<name>/file/<dir>/<file>  one file of a save (the launcher's save icon, phase 20)

Runs as a user service on nuld next to udpfs_server.py: tools/nuld_catalog.py --root /srv/data/ps2 --port 18290
"""
import argparse, json, os, re, struct, subprocess, sys, threading, time
import urllib.request

try:  # udpfs_server.py serves X.zso.iso only with Python's lz4 (on the same server)
    import lz4.block  # noqa: F401
    LZ4 = True
except ImportError:
    LZ4 = False
from urllib.parse import quote, unquote
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

OPL_PREFIX = re.compile(r"^[A-Z]{4}_\d{3}\.\d{2}\.")  # "SLUS_209.46.God of War.iso" (OPL naming)
SERIAL = re.compile(r"[A-Z]{4}_\d{3}\.\d{2}")         # the cache's serial form, nuld_hash's: SLUS_209.46
XLENORE = "https://raw.githubusercontent.com/xlenore/ps2-covers/main/covers/default/{}.jpg"
# the launcher's cover sizes (src/cover.h): selected, carousel, grid tile; apps are square (CD case shape)
COVER_SIZE = {"": (256, 368), "_s": (184, 264), "_h": (128, 184)}
COVER_SIZE_SQ = {"": (256, 256), "_s": (184, 184), "_h": (128, 128)}

_COVER = None
_BUSY = object()  # cover_bytes: the named cover is being converted right now (lock released while it runs)


def cover_lib():  # covers.py's pipeline (numpy, Pillow), loaded once; None without them
    global _COVER
    if _COVER is None:
        try:
            try:
                here = os.path.dirname(os.path.abspath(__file__))
            except NameError:  # embedded or -c: covers.py has to be on sys.path already
                here = "."
            sys.path.insert(0, here)
            from PIL import Image
            from covers import c16_bytes, quantize, resize, to_linear, to_srgb
            _COVER = (Image, quantize, resize, to_linear, to_srgb, c16_bytes)
        except ImportError as e:
            print(f"no cover conversion: {e} (python3 -m pip install numpy Pillow)", flush=True)
            _COVER = False
    return _COVER or None


def cover_split(path):  # "/cover/NAME.c16" -> (name, suffix) as the launcher names its cover files, else None
    base = unquote(path[len("/cover/"):])
    sfx = ""
    for s in ("_h", "_s"):
        if base.endswith(s + ".c16"):
            base, sfx = base[: -4 - len(s)], s
            break
    else:
        if not base.endswith(".c16"):
            return None
        base = base[:-4]
    if not base or "/" in base or "\\" in base or base.startswith("."):
        return None
    return base, sfx


def c16_half(lib, big):  # the grid tile from the big cover's RGB555 levels (cover.c cover_half): 2x2 texels
    quantize, to_linear, to_srgb, c16_bytes = lib[1], lib[3], lib[4], lib[5]
    lin = to_linear(big * 8 / 255.0)  # averaged in linear light (a level k shows as k * 8), dithered again
    m = (lin[0::2, 0::2] + lin[0::2, 1::2] + lin[1::2, 0::2] + lin[1::2, 1::2]) / 4
    return c16_bytes(quantize(to_srgb(m) * 255, True))


def c16_set(lib, path, tall):  # the three .c16 of one art file, sharing the big conversion: {suffix: bytes}
    Image, quantize, resize, to_linear, to_srgb, c16_bytes = lib
    size = COVER_SIZE if tall else COVER_SIZE_SQ
    big = quantize(resize(Image.open(path), size[""]), True)
    out = {"": c16_bytes(big), "_s": c16_bytes(quantize(resize(Image.open(path), size["_s"]), True))}
    out["_h"] = c16_half(lib, big)
    return out


def title_of(name):  # as the launcher's iso_title
    t = name[12:] if OPL_PREFIX.match(name) else name
    root, ext = os.path.splitext(t)
    root, ext = os.path.splitext(root) if ext.lower() == ".iso" and root.lower().endswith(".zso") else (root, ext)
    return root if ext.lower() in (".iso", ".vcd", ".elf", ".zso") else t


def zso_size(path):  # the ISO's size in a ZSO header ("ZISO", maxcso), None if not one
    try:
        with open(path, "rb") as f:
            h = f.read(24)
    except OSError:
        return None
    return struct.unpack("<Q", h[8:16])[0] if len(h) == 24 and h[:4] == b"ZISO" else None


class Catalog:
    def __init__(self, root, tool, cache):
        self.root, self.tool, self.cache_path = root, tool, cache
        self.lock = threading.Lock()
        self.covers, self.cover_cond = {}, threading.Condition()  # name -> {suffix: .c16} in RAM; see cover_bytes
        try:
            self.cache = json.load(open(cache))
        except (OSError, ValueError):
            self.cache = {}  # path -> [size, mtime, serial, hash]

    def isos(self):
        for d in ("DVD", "CD"):
            try:
                names = sorted(os.listdir(os.path.join(self.root, d)))
            except OSError:
                continue
            for n in names:
                p = os.path.join(d, n)
                ext = (".iso", ".zso") if LZ4 else ".iso"
                if n.lower().endswith(ext) and os.path.isfile(os.path.join(self.root, p)):
                    st = os.stat(os.path.join(self.root, p))
                    yield p, st.st_size, int(st.st_mtime)

    def apps(self):  # (path under APPS, title) per app, as the launcher's load_games reads its USB
        d = os.path.join(self.root, "APPS")
        try:
            names = sorted(os.listdir(d))
        except OSError:
            return
        for n in names:
            p = os.path.join(d, n)
            if n.lower().endswith(".elf") and os.path.isfile(p):
                yield n, title_of(n)
            elif os.path.isfile(os.path.join(p, "title.cfg")):
                cfg = {}
                for line in open(os.path.join(p, "title.cfg"), encoding="utf-8", errors="replace"):
                    k, _, v = line.partition("=")
                    cfg[k.strip().lower()] = v.strip()
                if cfg.get("boot") and os.path.isfile(os.path.join(p, cfg["boot"])):
                    yield n + "/" + cfg["boot"], cfg.get("title") or n

    def app_get(self, path):  # (status, bytes) for GET /app/<quoted path>: only what apps() lists
        rel = unquote(path[len("/app/"):])
        if rel not in {a for a, _ in self.apps()}:
            return 404, b""
        return 200, open(os.path.join(self.root, "APPS", rel), "rb").read()

    def art_get(self, path):  # (status, bytes) for GET /art/<quoted name>: one file of <root>/ART, no subfolders
        name = unquote(path[len("/art/"):])
        p = os.path.join(self.root, "ART", name)
        if "/" in name or "\\" in name or name.startswith(".") or not os.path.isfile(p):
            return 404, b""
        return 200, open(p, "rb").read()

    def cover_art(self, name):  # (art file, tall) of a cover request (a game serial or an app title), None if no art
        if re.fullmatch(r"[A-Z]{4}-\d{5}", name):
            stem, tall = name[:4] + "_" + name[5:8] + "." + name[8:], True  # SLUS-20946 -> OPL's SLUS_209.46
        else:  # an app: square, art named after its ELF file, found by its title
            stem = next((a.rsplit("/", 1)[-1] for a, t in self.apps() if t == name), None)
            if not stem:
                return None
            tall = False
        for ext in (".png", ".jpg"):
            p = os.path.join(self.root, "ART", stem + "_COV" + ext)
            if os.path.isfile(p):
                return p, tall
        return None

    def cover_bytes(self, name, art):  # the three .c16 of one art file from RAM, converting them once
        # the conversion runs OUTSIDE the lock: the scanner converting a new game must not stall the console's
        # requests for other games (it held the lock for the whole conversion: multi-second cover hiccups)
        with self.cover_cond:
            while True:
                got = self.covers.get(name, False)  # False: not tried; _BUSY: converting; None: failed
                if got is _BUSY:
                    self.cover_cond.wait()  # this very game is in flight: wait for its result
                elif got is not False:
                    return got
                else:
                    self.covers[name] = _BUSY  # we convert it
                    break
        try:
            got = c16_set(cover_lib(), art[0], art[1])
        except Exception as e:
            print(f"cover {name}: conversion failed ({e})", flush=True)
            got = None
        with self.cover_cond:
            self.covers[name] = got
            self.cover_cond.notify_all()
        return got

    def cover_get(self, path):  # (status, bytes) for GET /cover/<name>.c16: ART/ converted into RAM, nothing stored
        # <name> is the cover file name the launcher would read on its USB: a serial (SLUS-20946, tall) or an app's
        # title (square); _s / _h pick the carousel / grid sizes. A game's art is named after its serial (OPL's), an
        # app's after its ELF file, found here by the title. Titles with spaces cannot arrive: an HTTP path has no
        # spaces (art_import's same limitation). Changed art needs a restart: the conversion is cached in RAM
        r = cover_split(path)
        if not r or cover_lib() is None:
            return 404, b""
        name, sfx = r
        art = self.cover_art(name)
        if not art:
            return 404, b""
        got = self.cover_bytes(name, art)
        return (200, got[sfx]) if got and sfx in got else (404, b"")

    def text(self):
        out = []
        with self.lock:
            for p, size, mtime in self.isos():
                c = self.cache.get(p)
                serial, h = (c[2], c[3]) if c and c[0] == size and c[1] == mtime else ("-", "-")
                if p.lower().endswith(".zso"):  # as udpfs_server.py lists it
                    p, size = p + ".iso", zso_size(os.path.join(self.root, p))
                    if size is None:
                        continue
                out.append(f"{p}\t{size}\t{serial}\t{h}\t{title_of(os.path.basename(p))}\n")
        for a, title in self.apps():
            size = os.path.getsize(os.path.join(self.root, "APPS", a))
            out.append(f"APPS/{quote(a)}\t{size}\t-\t-\t{title}\n")
        return "".join(out)

    def refresh(self):  # hash what is new or changed; drop what is gone
        todo = [(p, s, m) for p, s, m in self.isos() if (c := self.cache.get(p)) is None or c[:2] != [s, m]]
        for p, size, mtime in todo:
            r = subprocess.run([self.tool, "hash", os.path.join(self.root, p)], capture_output=True, text=True)
            serial, h = (r.stdout.split("\t") + ["-", "-"])[:2] if r.stdout else ("-", "-")
            with self.lock:
                self.cache[p] = [size, mtime, serial.strip(), h.strip()]
            print(f"hashed {p}: {serial.strip()} {h.strip()}", flush=True)
        with self.lock:
            present = {p for p, _, _ in self.isos()}
            for p in [p for p in self.cache if p not in present]:
                del self.cache[p]
            if todo:
                tmp = self.cache_path + ".tmp"
                json.dump(self.cache, open(tmp, "w"))
                os.replace(tmp, self.cache_path)

    def fetch_covers(self):  # download the art missing from ART/ for every game with a serial (scanner thread)
        os.makedirs(os.path.join(self.root, "ART"), exist_ok=True)
        with self.lock:
            serials = [c[2] for c in self.cache.values()]
        got = 0
        for serial in serials:
            if not SERIAL.fullmatch(serial):
                continue
            stem = os.path.join(self.root, "ART", serial + "_COV")
            if os.path.isfile(stem + ".jpg") or os.path.isfile(stem + ".png"):
                continue
            s = serial.replace("_", "-").replace(".", "")  # SLUS_209.46 -> SLUS-20946, xlenore's form
            try:
                with urllib.request.urlopen(XLENORE.format(s), timeout=20) as r:
                    data = r.read()
            except Exception as e:
                print(f"art {s}: none online ({e})", flush=True)
                continue
            tmp = stem + ".jpg.part"  # replaced in one go: no half art file for a crashed download
            with open(tmp, "wb") as f:
                f.write(data)
            os.replace(tmp, stem + ".jpg")
            got += 1
            print(f"art {serial}: downloaded ({len(data)} bytes)", flush=True)
        if got:
            print(f"art: {got} new covers", flush=True)

    def warm_covers(self):  # convert every game's and app's art into RAM before the console asks (scanner thread)
        with self.lock:
            serials = [c[2] for c in self.cache.values()]
        names = [s.replace("_", "-").replace(".", "") for s in serials]  # SLUS_209.46 -> SLUS-20946
        names += [t for _, t in self.apps()]
        for n in names:
            art = self.cover_art(n)
            if art:
                self.cover_bytes(n, art)
        got = sum(1 for v in self.covers.values() if v)
        print(f"covers: {got} in RAM, {len(names)} games and apps", flush=True)

    def vmc_get(self, path):  # (status, bytes) for GET /vmc/<name>/list or /vmc/<name>/file/<dir>/<file>
        m = re.fullmatch(r"/vmc/([A-Za-z0-9_.-]+)/(list|file/([^/]+)/([^/]+))", path)
        if not m or ".." in path:
            return 404, b""
        card = os.path.join(self.root, "VMC", m.group(1) + ".bin")
        if not os.path.exists(card):
            return 404, b""
        args = ["vmc-list", card] if m.group(2) == "list" else \
            ["vmc-read", card, unquote(m.group(3)) + "/" + unquote(m.group(4))]
        r = subprocess.run([self.tool] + args, capture_output=True)
        return (200, r.stdout) if r.returncode == 0 else (404, b"")

    def vmc(self, name):
        if not re.fullmatch(r"[A-Za-z0-9_.-]{1,32}", name) or name.startswith("."):
            return 400
        path = os.path.join(self.root, "VMC", name + ".bin")
        old = os.path.join(self.root, "VMC", "ORBIT.bin")  # the shared card's name until v1.1
        if name == "NULD" and not os.path.exists(path) and os.path.exists(old):
            os.replace(old, path)
        if os.path.exists(path):
            if os.path.getsize(path) == 8 * 1024 * 1024:
                return 200
            # a card cut short (a write over udpfs that stalled, 2026-10-03) is no card: kept aside, never deleted
            os.replace(path, path + time.strftime(".short-%Y%m%d-%H%M%S"))
        os.makedirs(os.path.dirname(path), exist_ok=True)
        return 201 if subprocess.run([self.tool, "vmc", path]).returncode == 0 else 500


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--root", default="/srv/data/ps2")
    ap.add_argument("--port", type=int, default=18290)
    ap.add_argument("--tool", default=os.path.join(os.path.dirname(os.path.abspath(__file__)), "nuld_hash"))
    ap.add_argument("--cache", default=os.path.expanduser("~/.cache/nuld-catalog.json"))
    ap.add_argument("--rescan", type=int, default=60, help="seconds between scans for new ISOs")
    a = ap.parse_args()
    if not LZ4:
        print("no Python lz4: ZSO games not listed (sudo apt install python3-lz4)", flush=True)
    os.makedirs(os.path.dirname(a.cache), exist_ok=True)
    cat = Catalog(a.root, a.tool, a.cache)

    def scanner():
        while True:
            try:
                cat.refresh()
                cat.fetch_covers()  # art for games hashed since the last pass
                cat.warm_covers()  # convert it into RAM: the console's requests then answer at once
            except Exception as e:  # keep serving the last good list
                print("scan failed:", e, flush=True)
            time.sleep(a.rescan)

    threading.Thread(target=scanner, daemon=True).start()

    class H(BaseHTTPRequestHandler):
        def send(self, code, body=b""):
            self.send_response(code)
            self.send_header("Content-Type", "text/plain; charset=utf-8")
            self.send_header("Content-Length", str(len(body)))
            self.send_header("Connection", "close")
            self.end_headers()
            self.wfile.write(body)

        def do_GET(self):
            if self.path == "/catalog":
                self.send(200, cat.text().encode())
            elif self.path.startswith("/app/"):
                self.send(*cat.app_get(self.path))
            elif self.path.startswith("/art/"):
                self.send(*cat.art_get(self.path))
            elif self.path.startswith("/cover/"):
                self.send(*cat.cover_get(self.path))
            else:
                self.send(*cat.vmc_get(self.path))

        def do_POST(self):
            m = re.fullmatch(r"/vmc/([^/]+)", self.path)
            self.send(cat.vmc(m.group(1)) if m else 404)

        def log_message(self, fmt, *args):
            print("%s %s" % (self.client_address[0], fmt % args), flush=True)

    ThreadingHTTPServer(("0.0.0.0", a.port), H).serve_forever()


if __name__ == "__main__":
    main()
