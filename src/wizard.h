#pragma once
// setup wizard (#15): the render thread drives it, the icon thread reads and writes the cards and config.ini
#include "launcher.h"

extern int wiz;   // render thread: the selected row of the panel's tab, -1 closed
extern ini w_cfg; // the panel's copy of cfg (render thread; the icon thread saves it)
extern volatile int w_job, w_done;
extern char w_sum[UPD_MAXF + 2][100];
extern int w_nsum;
extern int w_restart, w_quiet;
void wiz_open(void);
void wiz_job(void);
void wiz_input(unsigned pressed, unsigned rep); // rep: the held direction repeating this frame (no edge sound)
void wiz_panel(void);
