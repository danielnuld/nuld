#pragma once
// covers: on demand (#3, cover thread), OPL art import and download (phase 8, loader thread)
#include "launcher.h"

void load_covers(entry *e);
extern volatile char cover_req[MAXC], cover_done[MAXC]; // render thread asks, cover / loader threads fill (cover_lock)
extern int cover_seen[MAXC], frame_n;                  // render thread
extern int cover_sema, cover_lock;                     // created by the loader
void cover_evict(void);
extern u8 cover_stack[0x4000];
void cover_thread(void *arg);
extern volatile int dl_state, dl_done, dl_total, dl_got; // loader thread; the render thread shows them
void covers_dir(void); // [portadas] carpeta -> COVERS (loader thread, after src_init)
void art_import(void);
void download_covers(void);
