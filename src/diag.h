#pragma once
// Always built in since v1.6: without this patch (crash.c, the vblank code in gfx.c, the steps) the launcher freezes on
// a console while it reads an HTTPS answer. Why is not known, so nothing here is to be removed or trimmed until it is.
// The picture is only tinted with make TINT=1.
// For a boot that freezes on a console. The picture is tinted with the colour of the last step a thread
// began (GS BGCOLOR, blended in by the PCRTC). If the render thread shows no new frame for 2 s and the vblank interrupt
// still runs, the whole screen alternates every second between that colour and the render thread's own.
// Tint only and a still picture: the EE takes no interrupts any more.
#define DG_LOADER 0x0000FF // blue: the loader, up to the list of games
#define DG_COVER 0xFF00FF  // magenta: the cover thread reads a cover
#define DG_DISC 0xFFFF00   // yellow: the disc thread asks the drive (clock, disc type)
#define DG_WORKER 0x00FF00 // green: the worker, off the network (covers import, unlocks, its log)
#define DG_NET 0x00FFFF    // cyan: DNS, connect
#define DG_TLS 0xFF0000    // red: TLS handshake
#define DG_READ 0xFF8000   // orange: the answer is being read
#define DG_IDLE 0xFFFFFF   // white: the worker is done and waits
#define DG_R_CPU 0x8000FF  // violet, render: anywhere else (drawing code, waiting for the vblank)
#define DG_R_GS 0x404040   // grey, render: waiting for the GS / GIF to finish
#define DG_R_LOG 0x804000  // brown, render: writing launcher.txt after the splash
#ifdef TINT
#define DIAG_ALP 0xC0
#define DIAG_MASK 0xFFFFFF
#else
#define DIAG_ALP 0xFF // the whole picture, no tint: black behind it, unless the render thread is stuck
#define DIAG_MASK 0
#endif
#ifdef DIAG
extern volatile unsigned diag_step, diag_render;
#define DIAG_BG(c) (*(volatile unsigned long long *)0x120000E0 = ((c) >> 16 & 255) | ((c) & 0xFF00) | ((c) & 255ull) << 16)
void crash_init(void); const char *crash_msg(void); // crash.c
#define diag(c) (diag_step = (c), DIAG_BG((c) & DIAG_MASK))
#define diag_r(c) (diag_render = (c))
#else
#define diag(c) ((void)0)
#define diag_r(c) ((void)0)
#endif
