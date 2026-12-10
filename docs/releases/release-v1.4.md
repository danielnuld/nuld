Your settings from a phone or PC, favourites, ZSO games, and a setup panel in tabs.

## New

- **Settings from your phone or PC.** START, then the new **PHONE** tab (with the network cable in): scan the QR
  code, or open the address it shows, on a phone or PC on the same network. From there you can:
  - change every setting, including the ones the pad cannot type, such as IPs, servers and in-game menu buttons;
  - mark favourites;
  - set each PS2 game's options.

  Every change shows on the TV and is saved at once. The address carries a code that changes each time you open the
  tab, and the page only works while the tab is open. The guide is in the
  [wiki](https://github.com/danielnuld/nuld/wiki/Web-Config).
- **Favourites.** Mark any game, PS1 games and apps too, from its △ panel (the first row) or from the phone. The
  home gets a **FAV** filter after ALL, and a favourite shows a FAV tag. Saved in `juegos.ini`.
- **Setup panel in tabs.** Every `config.ini` key is now in the panel, grouped in tabs (GAMES, DISPLAY, NETWORK,
  JELLYFIN, MEMORY CARD, ACHIEVEMENTS, SYSTEM), moved through with **L1 / R1**, with each key's help at the bottom.
  START saves.
- **ZSO games** (compressed ISOs, the maxcso / OPL format), from USB, MX4SIO, HDD and MMCE, and from the home game
  server. They list, show their covers and achievements, and start like any ISO.
- **Faster scrolling.** Holding a direction repeats it. **L2 / R2** jump to the previous or next letter.
- **PS1 titles from OPL.** VCDs with odd file names show the title from OPL's `conf_apps.cfg`.
- **Covers on a game source.** `[portadas] carpeta` keeps the covers on the internal HDD, MX4SIO, iLink, MMCE or
  UDPBD instead of the USB (they load faster from the internal disk).
- **The network waits longer for the cable.** Some consoles take a few seconds more to bring the link up. NULD now
  waits 20 s, and tries again when covers, achievements or the update need the network.
- **Translations in `.po` files**: Spanish and Portuguese (Brazil) can now be edited with Poedit or Weblate.

## Fixed

- A bad answer for one cover no longer stops the download of the others.

## Known issues

- **The PS2 logo row moved.** The setup panel's **PS2 logo** row is now under DISPLAY.
- **No covers on the web page.** The phone's Games page lists titles without covers for now.
- **Long lists on the web page.** The page shows the first 300 games of a list; use the search or a filter to reach
  the rest.
- **ZSO is new.** ZSO games from USB, MX4SIO, HDD and MMCE have only run in an emulator so far, and they may load
  slower than the ISO. If one does not start or stutters, keep that game as an ISO and tell us which one.

## Updating

With the network cable in, START at the update notice. Otherwise copy `launcher.elf` **and** `neutrino/` from the
zip over the ones on your drive. The game server needs Python's `lz4` for ZSO games (`server/README.txt`).
