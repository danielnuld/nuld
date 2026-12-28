#pragma once
// make DIAG=1: for a boot that freezes on a console. The picture is tinted with the colour of the last step a thread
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
#ifdef DIAG
extern volatile unsigned diag_step, diag_render;
#define DIAG_BG(c) (*(volatile unsigned long long *)0x120000E0 = ((c) >> 16 & 255) | ((c) & 0xFF00) | ((c) & 255ull) << 16)
#define diag(c) (diag_step = (c), DIAG_BG(c))
#define diag_r(c) (diag_render = (c))
#else
#define diag(c) ((void)0)
#define diag_r(c) ((void)0)
#endif
