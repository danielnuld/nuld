#pragma once
// The settings model (roadmap v1.4, setup panel rework): one row per config.ini key, in the file's order. The
// template of config.ini is made from it (comments in the interface language, through po/), every read takes its
// default from it, and the setup panel (and later the web config) lists it.
#include "ini.h"

enum { SET_GAMES, SET_DISPLAY, SET_NETWORK, SET_JELLYFIN, SET_CARDS, SET_ACH, SET_UPDATES, SET_N }; // the panel's tabs
typedef struct {
	const char *sec, *key, *def; // def: English template's; ldef[lang] instead when set (idioma, subtitulos)
	const char *vals;            // "a|b|c" one of, "a,b,c" a list of, "0-100" a number; NULL free text
	int section;                 // SET_*
	const char *ldef[3];
	const char *label;           // the setup panel's row, N_()
	const char *help;            // English, N_(); NULL: the previous key's help covers it. Lines of the file's comment
} setting;
extern const setting settings[];
extern const int settings_n;

const setting *set_find(const char *sec, const char *key);
const char *set_get(const ini *c, const char *sec, const char *key); // the value, or the model's default
int config_text(int lang, char *out, int max); // config.ini's template in that language; its length, -1 if too big
int set_valid(const setting *s, const char *v); // a value config.ini may hold for s: one of its vals, a number in range, one line of text
