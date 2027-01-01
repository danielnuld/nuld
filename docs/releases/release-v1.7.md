PS1 games in the PS2's own PS1 mode, from a USB drive or an SD card: no disc and no POPS, on the SCPH-75000 and 77000.

<!-- notice
en: PS1 games without a disc or emulator (SCPH-75000/77000).
en: Put your .bin files in the PS1 folder.
en: On other consoles they still use POPStarter.
es: Juegos de PS1 sin disco ni emulador (SCPH-75000/77000).
es: Pon tus archivos .bin en la carpeta PS1.
es: En las demás consolas siguen usando POPStarter.
pt: Jogos de PS1 sem disco nem emulador (SCPH-75000/77000).
pt: Coloque seus arquivos .bin na pasta PS1.
pt: Nos outros consoles continuam usando o POPStarter.
-->

## New

- **PS1 games in the console's own PS1 mode.** The one the PS2 uses for an original disc. NULD now starts it and feeds it
  the game from USB or MX4SIO instead of the disc drive. Put one `.bin` per disc in `PS1/`; the `.VCD` files in `POPS/` work too.
- **Saves without a memory card.** Each game has its own, `<game>.mcd`, next to the game.
- **Games with several discs.** Name them the same except for the number: `Game (Disc 1).bin`, `Game (Disc 2).bin`. Each
  one is in the list and starts by itself; when the
  game asks for another disc, change it from the in-game menu, and not before. They share one save file.
- **In-game menu in PS1 games:** the same buttons as in PS2 games. It only changes discs: restart and power off are
  not there yet. The game is not paused.
- **Play with** (△ on a PS1 game): the console's own PS1 or POPStarter, for each game or for all of them.

## Which consoles

- **SCPH-75000 and 77000 with ROM 2.20.** Tested on one SCPH-75001.
- **Every other PS2, fat models included: not supported yet.** NULD uses POPStarter there, as before.

## Known issues

- **Few games have been tried**: Tony Hawk's Pro Skater, Tekken 3, Marvel vs. Capcom and the start of Resident Evil 2.
  Others may fail; tell us which.
- **Games run a little slower than on a real PS1** at times, more so from MX4SIO.
- **Music in CD audio tracks** needs the disc as a single `.bin` with its `.cue` next to it, both with the same name.
  One `.bin` per track, or a `.VCD`, plays without that music. Not heard on a console yet.
- **Changing discs** has not been tried yet with a game that asks for it. Resident Evil 2 does not: its discs are two
  separate games, so start the second one from the list. Changing it half way leaves a black screen.
