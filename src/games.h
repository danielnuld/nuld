#pragma once
// the game list: ISOs / VCDs / apps of every source, the server's catalog (phase 17), HD Loader; the loader's
// network (net_ready) and the SELECT overlay's status
#include "launcher.h"

#include "iso.h"
#include "zso.h"

int fx_read(void *ctx, unsigned lba, void *buf, unsigned n);
iso_read_fn img_reader(int *fd, zso *z, void **ctx); // loader and ra threads: each with its own z
extern int udpfs_cat;     // loader thread, before load_games
int on_catalog(int i);
extern unsigned src_want; // load_config (loader); read by the wizard and the overlay
const char *net_err(int r);
extern int net_res;       // net_ready (loader thread); read by others for the log and the overlay
int net_ready(void);
void load_games(void);
int status_text(char *b, int max);
