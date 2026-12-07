---
name: ui-text
description: Add or change text the launcher shows on screen, in Spanish, English and Portuguese (Brazil). Use whenever a change adds or edits an L("...", "...") string, a setup-panel row, a message or a config.ini comment.
---

# UI text in three languages

1. In the code, write `L("texto en español", "English text")` where it is used (`src/lang.h`).
2. Add the Portuguese to `src/lang_pt.c`, keyed by the **exact** English text, next to related entries. Changing
   an English text changes its key in `lang_pt.c` too.
3. For a new `config.ini` key:
   - add it with its comment to the template in `src/config.c`, in all three languages;
   - read it with a default, so an older `config.ini` without the key keeps working.
4. Run `make test`: `tools/lang_check.py` must print `0 missing, 0 unused`.
5. Check the text fits on screen: run it in PCSX2 at 1280x720 with `[ui] idioma = pt`. Long Portuguese and Spanish
   strings overflow first.

Text rules:
- Keep it short.
- Use the same terms as the rest of the UI and the manual (`site/manual.html`).
- Use only glyphs the fonts in `src/data/font_data.c` carry. To add one, add it to `EXTRAS` in `tools/font.py` and
  regenerate.
