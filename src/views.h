#pragma once
// views and filters (phase 10, 11): each cover's target box, eased each frame. Render thread only.
#include "launcher.h"

enum { V_CAROUSEL, V_GRID, V_LIST, V_N };
#define view_name(i) _(view_names[i]) // phase 18
typedef struct { float x, y, w, h, a, f; } box; // a: alpha 0..1, f: focus (frame + glow) 0..1
enum { F_ALL, F_FAV, F_PS2, F_PS1, F_APP, F_N };
#define filter_name(i) _(filter_names[i])
#define GCOLS 7      // grid: 7 x 128 px tiles, 40 px gaps, centred; rows every 220 px from y 176, two on screen
#define GPX 168
#define GX0 72
#define GY0 176
#define GPY 220
#define LROW 52      // list: 52 px rows from x 64 to 720, y 166, 8 on screen; the selected cover on the right
#define LX 64
#define LWID 656
#define LY0 166
#define LVIS 8
#define LCX 880
#define LCY 182
extern const char *const view_names[V_N];
extern const char *view_key[V_N];
extern const int view_icon[V_N];
extern int view;                 // render thread; load_config (loader) restores it from estado.ini before the home
extern volatile int state_dirty; // set by the render thread, cleared by the icon thread when it writes estado.ini
extern box shown_box[MAXC];
extern unsigned char wave[MAXC];
extern int gtop, ltop;
extern const char *const filter_names[F_N];
extern int filter, pos[MAXC], order[MAXC], nord;
extern float lscroll, pill_y, lpres;
extern int vlabel, label_filter;
int filter_has(int fl);
void refilter(void);
float edge_fade(float y, float h, float top, float bottom, float soft);
box target(int i, int sel);
void ease_to(float *v, float t, float rate, float snap);
void animate(int sel, float rate);
