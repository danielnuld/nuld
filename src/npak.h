#pragma once
extern volatile int npak_left; // files to go while it works
int npak_unpack(const char *dir); // dir/neutrino.pak over dir: files written, 0 no pack, -1 failed (kept)
