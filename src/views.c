#include "views.h"
#include "config.h" // game_fav (the FAV filter)

// views (phase 10): the one shown, restored from estado.ini, which the icon thread rewrites when state_dirty is set
const char *const view_names[V_N] = {N_("CAROUSEL"), N_("GRID"), N_("LIST")};
const char *view_key[V_N] = {"carrusel", "cuadricula", "lista"};
const int view_icon[V_N] = {UI_CAROUSEL_18, UI_GRID_18, UI_LIST_18};
int view;
volatile int state_dirty;

// ---- views (phase 10): every view only gives each cover a target box; each frame the drawn box eases towards it
// (0.2, as the carousel always did) and snaps when close, so rests are pixel-exact and a view switch is the same
// motion: every cover flies from its old place to its new one, started in a wave from the selection ----
box shown_box[MAXC];
unsigned char wave[MAXC]; // frames before a cover starts moving after a view switch
int gtop, ltop;           // first grid row / first list row on screen (targets)
// filters (phase 11, L1/R1): views lay out positions, not indices; pos[i] < 0 = hidden (fades where it is)
const char *const filter_names[F_N] = {N_("ALL"), "FAV", "PS2", "PS1", "APPS"};
int filter, pos[MAXC], order[MAXC], nord;

static int shown_in(int i, int fl)
{
	return fl == F_ALL || (fl == F_FAV && game_fav(i)) || (fl == F_PS2 && is_ps2(i)) || (fl == F_PS1 && is_ps1(i)) || (fl == F_APP && cv[i].kind == K_APP);
}

int filter_has(int fl)
{
	for (int i = 0; i < ncv; i++)
		if (shown_in(i, fl)) return 1;
	return 0;
}

void refilter(void)
{
	nord = 0;
	for (int i = 0; i < ncv; i++) pos[i] = shown_in(i, filter) ? (order[nord] = i, nord++) : -1;
}
float lscroll, pill_y, lpres; // list: eased first row, highlight y, presence 0..1 (rows slide in / out)
int vlabel, label_filter; // frames left showing the view's (or, label_filter, the filter's) name

float edge_fade(float y, float h, float top, float bottom, float soft) // 1 inside [top, bottom], 0 soft px out
{
	float a = 1;
	if (y < top) a = 1 - (top - y) / soft;
	if (y + h > bottom && 1 - (y + h - bottom) / soft < a) a = 1 - (y + h - bottom) / soft;
	return clampf(a);
}

box target(int i, int sel)
{
	box b = {0};
	if (pos[i] < 0) { b = shown_box[i]; b.a = 0, b.f = 0; return b; } // filtered out: fades where it is
	if (view == V_CAROUSEL) { // the phase-3 row at rest: selected 256x368 at x 512, the others 184x264, D apart
		int di = pos[i] - pos[sel];
		b.w = di ? SW : LW, b.h = COVER_TALL(sq_e(&cv[i]), b.w, di ? SH : LH), b.a = di ? 0.82f : 1, b.f = !di; // others at 82 % (design)
		b.x = GFX_W / 2 + di * D + (di < 0 ? -E : di > 0 ? E : 0) - b.w / 2, b.y = CY - b.h / 2;
	} else if (view == V_GRID) {
		int r = pos[i] / GCOLS - gtop, focus = i == sel;
		float sc = focus ? 1.12f : 1, ty = GY0 + r * GPY;
		b.w = COVER_HW * sc, b.h = COVER_TALL(sq_e(&cv[i]), COVER_HW, COVER_HH) * sc, b.f = focus;
		b.x = GX0 + pos[i] % GCOLS * GPX + (COVER_HW - b.w) / 2, b.y = ty + (COVER_HH - b.h) / 2;
		b.a = (focus ? 1 : 0.82f) * edge_fade(ty, COVER_HH, GY0 - 8, GY0 + GPY + COVER_HH + 8, 60);
	} else if (i == sel) b.x = LCX, b.w = LW, b.h = COVER_TALL(sq_e(&cv[i]), LW, LH), b.y = LCY + (LH - b.h) / 2, b.a = 1, b.f = 1;
	else b.x = LX, b.y = LY0 + (pos[i] - ltop) * LROW, b.w = 36, b.h = 52; // folded into its row, invisible
	return b;
}

void ease_to(float *v, float t, float rate, float snap) { *v += (t - *v) * rate; if (fabsf(t - *v) < snap) *v = t; }

void animate(int sel, float rate)
{
	for (int i = 0; i < ncv; i++) {
		if (wave[i]) { wave[i]--; continue; }
		box t = target(i, sel), *c = &shown_box[i];
		ease_to(&c->x, t.x, rate, 0.3f), ease_to(&c->y, t.y, rate, 0.3f);
		ease_to(&c->w, t.w, rate, 0.3f), ease_to(&c->h, t.h, rate, 0.3f);
		ease_to(&c->a, t.a, rate, 0.004f), ease_to(&c->f, t.f, rate, 0.004f);
	}
}
