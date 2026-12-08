#pragma once
// Interface language (phase 18): config.ini [ui] idioma = es | en | pt, read first by load_config. Each on-screen text
// is written in English where it is used, _("English"), or N_("English") in a static table, translated where it is
// shown. The Spanish and Portuguese (Brazil) are in po/*.po, compiled by tools/po.py into src/data/lang_tab.h.
// Spanish until the config is read (the first splash frames).
enum { LANG_ES, LANG_EN, LANG_PT, LANG_N };
extern int lang;
const char *tr(const char *en);
const char *tr_in(int l, const char *en); // in language l
#define _(en) tr(en)
#define N_(en) en
