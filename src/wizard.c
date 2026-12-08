#include "wizard.h"
#include "settings.h"
#include "config.h"
#include "saves.h"
#include "games.h"
#include "selfupd.h"
#include "home.h"

// ---- setup wizard (#15): the config.ini basics, the boot stub on a chosen memory card and how FreeMcBoot 1.966
// starts it (fmcb.c). Opens by itself on the first boot (no config.ini) and with START; saving restarts NULD only
// when the sources or the network changed (read at boot). ponytail: no IP editor, DHCP or the fixed IP config.ini already has ----
static const char w_chip[] = {SRC_USB, SRC_HDD, SRC_MX4SIO, SRC_ILINK, SRC_MMCE, SRC_UDPBD, SRC_UDPFS}; // checkboxes
#define W_NCHIP (int)sizeof(w_chip)
static int w_cur; // the source checkbox under the cursor; w_val[W_SRC] is the mask (1 << SRC_*)
static const char *const w_mcm[3] = {"juego", "compartida", "fisica"}, *const w_vid[3] = {"nativo", "480p", "1080i"};
static const char *const w_lk[] = {"Auto", "R1", "L1", "R2", "L2", N_("Triangle"), N_("Circle"), N_("Square"), N_("Cross"), "Start", "Select"};
#define W_NLK 11 // w_val[W_FMCB]: 0 no change, 1 autoboot, 2..W_NLK a button, W_NLK + 1 an item in FMCB's menu
#define W_STUB "mc?:/BOOT/NULD.ELF"
#define FMCB_ROOM 1024
int wiz = -1, w_val[W_ROWS]; // the selected row, -1 closed; each row's choice
volatile int w_job, w_done;  // for the icon thread (libmc): 1 read the FMCB configs, 2 save; w_done when over
static char *fmcb_txt[2];           // each card's FREEMCB.CNF with FMCB_ROOM bytes to grow, NULL if none
static int fmcb_len[2];
char w_ip[24], w_sum[UPD_MAXF + 2][100]; // the fixed IP config.ini has ("" none); what saving / updating did
int w_nsum;
int w_restart, w_quiet; // the save changed what is only read at boot (sources, network); nothing to report: just close

static int w_fmcb_card(void) // the FREEMCB.CNF to edit: the chosen card's, else the other's; -1 none
{
	int c = w_val[W_CARD];
	if (c >= 0 && fmcb_txt[c]) return c;
	return fmcb_txt[0] ? 0 : fmcb_txt[1] ? 1 : -1;
}

void wiz_open(void)
{
	const char *o = set_get(&cfg, "juegos", "origen"), *ip = set_get(&cfg, "red", "ip");
	memset(w_val, 0, sizeof(w_val));
	w_val[W_LANG] = lang, w_val[W_THEME] = theme_id, w_val[W_SRC] = src_mask(o), w_val[W_VIDEO] = 1, w_val[W_CARD] = mcn[0] >= 0 ? 0 : mcn[1] >= 0 ? 1 : -1;
	if (!w_val[W_SRC]) w_val[W_SRC] = 1u << SRC_USB;
	w_cur = 0;
	for (int k = 0; k < 3; k++) {
		if (!strcasecmp(set_get(&cfg, "memorycard", "modo"), w_mcm[k])) w_val[W_MC] = k;
		if (!strcasecmp(set_get(&cfg, "video", "modo"), w_vid[k])) w_val[W_VIDEO] = k;
	}
	snprintf(w_ip, sizeof(w_ip), "%s", strcasecmp(ip, "dhcp") ? ip : "");
	w_val[W_NET] = *w_ip != 0;
	w_nsum = 0, w_done = 0, w_job = 1, wiz = upd_avail ? W_UPD : W_LANG;
	SignalSema(icon_sema);
}

static void wiz_save(void) // icon thread
{
	static char out[16384];
	ini_set(&cfg, "ui", "idioma", lang_key[w_val[W_LANG]]);
	ini_set(&cfg, "ui", "tema", themes[w_val[W_THEME]].key);
	char list[64] = ""; // hdd also covers HD Loader disks (src_mask)
	for (int k = 0; k < W_NCHIP; k++)
		if (w_val[W_SRC] & 1u << w_chip[k]) snprintf(list + strlen(list), sizeof(list) - strlen(list), "%s%s", *list ? ", " : "", src_key[(int)w_chip[k]]);
	w_restart = src_mask(list) != src_want || strcasecmp(w_val[W_NET] ? w_ip : "dhcp", set_get(&cfg, "red", "ip"));
	ini_set(&cfg, "juegos", "origen", list);
	ini_set(&cfg, "memorycard", "modo", w_mcm[w_val[W_MC]]);
	ini_set(&cfg, "video", "modo", w_vid[w_val[W_VIDEO]]);
	ini_set(&cfg, "red", "ip", w_val[W_NET] ? w_ip : "dhcp");
	static char tpl[8192];
	int n = config_text(w_val[W_LANG], tpl, sizeof(tpl)) > 0 ? ini_render(tpl, &cfg, out, sizeof(out)) : -1;
	FILE *f = n > 0 ? fopen(CONFIG, "wb") : NULL;
	int ok = f && fwrite(out, 1, n, f) == (size_t)n;
	if (f) ok &= fclose(f) == 0;
	snprintf(w_sum[0], 100, "%s: %s", CONFIG, ok ? _("saved") : _("ERROR saving"));
	w_nsum = 1;
	w_quiet = ok && !w_restart && !w_val[W_FMCB];
	int c = w_val[W_CARD], stub = c >= 0 && stub_write(c), v = w_val[W_FMCB], fp = w_fmcb_card();
	if (c >= 0) snprintf(w_sum[w_nsum++], 100, "mc%d:/BOOT/NULD.ELF: %s", c, stub ? "ok" : "ERROR"), w_quiet &= stub;
	if (v > 0 && fp >= 0 && stub) {
		char *t = fmcb_txt[fp], key[24];
		int bn, max = fmcb_len[fp] + FMCB_ROOM;
		void *bak = mc_read(fp, "/SYS-CONF/FREEMCB.CNF.bak", &bn); // the first original is the one kept
		ok = bak || mc_write(fp, "/SYS-CONF/FREEMCB.CNF.bak", t, strlen(t));
		free(bak);
		snprintf(key, sizeof(key), "LK_%s_E1", w_lk[v <= W_NLK ? v - 1 : 0]);
		ok = ok && (v <= W_NLK ? cnf_set(t, max, key, W_STUB) : cnf_menu_add(t, max, "NULD", W_STUB) > 0);
		ok = ok && mc_write(fp, "/SYS-CONF/FREEMCB.CNF", t, strlen(t));
		snprintf(w_sum[w_nsum++], 100, "mc%d:/SYS-CONF/FREEMCB.CNF: %s", fp, ok ? (v <= W_NLK ? key : _("menu + NULD")) : "ERROR");
	}
}


void wiz_job(void) // icon thread, woken by wiz_open and by Save
{
	int job = w_job;
	if (job == 1)
		for (int p = 0; p < 2; p++) {
			int n;
			free(fmcb_txt[p]), fmcb_txt[p] = NULL;
			char *b = mcn[p] >= 0 ? mc_read(p, "/SYS-CONF/FREEMCB.CNF", &n) : NULL;
			if (b && (fmcb_txt[p] = malloc(n + FMCB_ROOM))) memcpy(fmcb_txt[p], b, n), fmcb_txt[p][n] = 0, fmcb_len[p] = n;
			free(b);
		}
	else if (job == 2) wiz_save();
	else if (job == 3) update_install(), w_restart = 1, w_quiet = 0, job = 2; // its summary, like a save
	if (job) w_job = 0, w_done = job;
}

static void wiz_value(int r, char *a, int n) // the row's choice in words
{
	int v = w_val[r], fp = w_fmcb_card();
	char cur[64] = "";
	switch (r) {
	case W_LANG: snprintf(a, n, "%s", v == LANG_EN ? "English" : v == LANG_PT ? "Português" : "Español"); break;
	case W_THEME: snprintf(a, n, "%s", themes[v].name); break;
	case W_MC: snprintf(a, n, "%s", v == 0 ? _("Per-game virtual") : v == 1 ? _("Shared virtual") : _("Physical")); break;
	case W_VIDEO: snprintf(a, n, "%s", v == 0 ? _("Native") : w_vid[v]); break;
	case W_NET: snprintf(a, n, "%s", v ? w_ip : "DHCP"); break;
	case W_CARD: if (v < 0) snprintf(a, n, _("No memory card")); else snprintf(a, n, "MC%d", v + 1); break;
	case W_FMCB:
		if (w_done < 1) snprintf(a, n, _("Reading..."));
		else if (fp < 0 || w_val[W_CARD] < 0) snprintf(a, n, _("FreeMcBoot not found"));
		else if (!v) snprintf(a, n, _("No change (auto: %s)"), cnf_get(fmcb_txt[fp], "LK_Auto_E1", cur, sizeof(cur)) ? cur : "-");
		else if (v == 1) snprintf(a, n, _("Autoboot"));
		else if (v <= W_NLK) snprintf(a, n, _("Button %s"), _(w_lk[v - 1]));
		else snprintf(a, n, _("Item in FMCB's menu"));
		break;
	case W_UPD: snprintf(a, n, _("Update NULD to %s"), upd.version); break;
	default: snprintf(a, n, "%s", _("Save"));
	}
}

void wiz_change(int d) // left / right on the selected row
{
	int r = wiz, *v = &w_val[r];
	if (r == W_LANG) *v = (*v + d + LANG_N) % LANG_N, lang = *v; // the panel itself switches language at once
	else if (r == W_THEME) *v = (*v + d + themes_n) % themes_n, theme_set(*v); // shown at once behind the panel, as the language
	else if (r == W_SRC) w_cur = w_cur + d < 0 ? 0 : w_cur + d >= W_NCHIP ? W_NCHIP - 1 : w_cur + d; // the cursor
	else if (r == W_MC || r == W_VIDEO) *v = (*v + d + 3) % 3;
	else if (r == W_NET) *v = *w_ip ? !*v : 0;
	else if (r == W_CARD && mcn[0] >= 0 && mcn[1] >= 0) *v = !*v;
	else if (r == W_FMCB && w_done >= 1 && w_fmcb_card() >= 0) *v = (*v + d + W_NLK + 2) % (W_NLK + 2);
}

int wiz_toggle(void) // X on the sources row; 0 if refused (the last one stays checked)
{
	unsigned m = w_val[W_SRC] ^ 1u << w_chip[w_cur];
	if (!m) return 0;
	if (m & 1u << w_chip[w_cur]) { // MX4SIO and MMCE share slot 2's SIO2: checking one unchecks the other
		if (w_chip[w_cur] == SRC_MX4SIO) m &= ~(1u << SRC_MMCE);
		if (w_chip[w_cur] == SRC_MMCE) m &= ~(1u << SRC_MX4SIO);
	}
	w_val[W_SRC] = m;
	return 1;
}

static void wiz_chips(int x, int ry, int sel) // the sources row's checkboxes, right-aligned
{
	int w = 0;
	for (int k = 0; k < W_NCHIP; k++) w += gfx_text_width(&gfx_font_mono, src_label[(int)w_chip[k]]) + 24 + (k ? 6 : 0);
	for (int k = 0; k < W_NCHIP; k++) {
		const char *t = src_label[(int)w_chip[k]];
		int on = w_val[W_SRC] & 1u << w_chip[k], cw = gfx_text_width(&gfx_font_mono, t) + 24, cur = sel && k == w_cur;
		if (on) gfx_rect(x - w, ry + 5, cw, 30, cur ? ACID : STEEL); // checked: solid; unchecked: a frame, dim text
		else frame1(x - w, ry + 5, cw, 30, cur ? ACID : ROW);
		gfx_text(&gfx_font_mono, x - w + 12, ry + 11, t, on ? (cur ? INV : TEXT) : cur ? TEXT2 : DIM);
		w -= cw + 6;
	}
}

void wiz_panel(void) // design: the △ options panel
{
	char a[128];
	int r0 = upd_avail ? W_UPD : W_LANG, x = 270, y = upd_avail ? 74 : 96, w = 740, h = 70 + (W_ROWS - r0) * 46 + 40;
	panel_dim = wiz == W_THEME ? 0x20 : 0x60; // on the theme's row the home stays in sight: it is the preview
	panel(x, y, w, h, UI_GEAR_18, _("NULD setup"));
	panel_dim = 0x60;
	int ry = y + 70;
	if (w_done == 2 || w_job == 3) { // the summary (an update fills it as it goes)
		for (int k = 0; k < w_nsum; k++, ry += 40) gfx_text(&gfx_font_mono, x + 28, ry + 10, w_sum[k], TEXT);
		if (w_job != 3) gfx_text(&gfx_font_ui, x + 28, y + h - 50, w_restart ? _("X: restart NULD") : _("X: close"), ACID);
		else if (upd_phase && upd_k >= 0) { // the current file: its download, then its write to the USB
			int size = upd.f[upd_k].size, got = upd_phase == 1 ? net_got : upd_done, pct = size > 0 ? (int)(100LL * got / size) : 0;
			pct = pct > 100 ? 100 : pct;
			int bx = x + 28, by = y + h - 70, bw = w - 56 - 70;
			gfx_rect(bx, by + 4, bw, 6, STEEL);
			gfx_rect(bx, by + 4, bw * pct / 100, 6, upd_phase == 1 ? ACID : TEXT);
			snprintf(a, sizeof(a), "%d%%", pct);
			gfx_text(&gfx_font_mono, x + w - 28 - gfx_text_width(&gfx_font_mono, a), by - 3, a, TEXT);
		}
		return;
	}
	static const char *const lab[W_ROWS] = {"", N_("Language"), N_("Theme"), N_("Games from"), "Memory card", N_("Video"),
	                                        N_("Network"), N_("Boot stub on"), "FreeMcBoot", ""};
	for (int r = r0; r < W_ROWS; r++, ry += 46) {
		if (r == wiz) sel_row(x + 12, ry, w - 24, 40);
		if (r == W_SRC) { gfx_text(&gfx_font_ui, x + 28, ry + 8, _(lab[r]), r == wiz ? TEXT : TEXT2), wiz_chips(x + w - 24, ry, r == wiz); continue; }
		wiz_value(r, a, sizeof(a));
		if (r == W_SAVE || r == W_UPD) { gfx_text(&gfx_font_ui, x + (w - gfx_text_width(&gfx_font_ui, a)) / 2, ry + 8, a, r == wiz ? TEXT : ACID); continue; }
		gfx_text(&gfx_font_ui, x + 28, ry + 8, _(lab[r]), r == wiz ? TEXT : TEXT2);
		value_tag(x + w - 24, ry, a, r == wiz, 1, 1);
	}
	if (wiz == W_FMCB && w_val[W_FMCB] > 1 && w_val[W_FMCB] <= W_NLK && w_fmcb_card() >= 0) { // what that button runs now
		char key[24], cur[64];
		snprintf(key, sizeof(key), "LK_%s_E1", w_lk[w_val[W_FMCB] - 1]);
		snprintf(a, sizeof(a), _("That button now runs: %s"), cnf_get(fmcb_txt[w_fmcb_card()], key, cur, sizeof(cur)) ? cur : "-");
		gfx_text(&gfx_font_mono, x + 28, y + h - 30, a, LABEL);
	}
}
