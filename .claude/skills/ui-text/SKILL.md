---
name: ui-text
description: Add or change text the launcher shows on screen, in Spanish, English and Portuguese (Brazil). Use whenever a change adds or edits a _("...") string, a setup-panel row, a message or a config.ini comment.
---

# UI text in three languages

1. In the code, write the English text where it is used: `_("English text")` (`src/lang.h`). In a static table,
   mark each entry `N_("English text")` and wrap the use in `_()`. Leave unmarked what is the same in every language
   (`"PS2"`, `"480p"`).
2. Run `python3 tools/po.py update`: the new text lands in `po/nuld.pot`, `po/es.po` and `po/pt_BR.po` with an empty
   `msgstr`. Fill in the Spanish and the Portuguese (by hand or with Poedit). Changing an English text changes its
   `msgid`: update drops the old entry, so carry its translations over. Run update again to regenerate
   `src/data/lang_tab.h`.
3. For a new `config.ini` key:
   - add a row to `settings[]` in `src/settings.c` (its help in English with `N_()`, line breaks as in the file),
     then translate the help in `po/es.po` and `po/pt_BR.po` like any text, keeping the lines short;
   - read it with `set_get(&cfg, sec, key)`: the model's default covers an older `config.ini` without the key.
4. Run `make test`: `tools/po.py check` fails on an untranslated or fuzzy entry, different printf arguments, or
   an out-of-date `lang_tab.h`.
5. Check the text fits on screen: run it in PCSX2 at 1280x720 with `[ui] idioma = pt`. Long Portuguese and Spanish
   strings overflow first.

Text rules:
- Keep it short.
- Use the same terms as the rest of the UI and the manual (`site/manual.html`).
- Use only glyphs the fonts in `src/data/font_data.c` carry. To add one, add it to `EXTRAS` in `tools/font.py` and
  regenerate.
