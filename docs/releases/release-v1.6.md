RetroAchievements without a PC: NULD signs in, watches the achievements in the game and sends them by itself. The
in-game menu also opens in games where it did not, on a newer Neutrino.

<!-- notice
en: RetroAchievements without a PC (softcore).
en: The in-game menu opens in more games.
en: Restart NULD after updating to finish.
es: RetroAchievements sin PC (softcore).
es: El menú del juego abre en más juegos.
es: Reinicia NULD al actualizar para terminar.
pt: RetroAchievements sem PC (softcore).
pt: O menu do jogo abre em mais jogos.
pt: Reinicie o NULD após atualizar para concluir.
-->

## New

- **Achievements without a PC.** Sign in to RetroAchievements from the PHONE tab of the setup panel, once. NULD downloads the game's set and Neutrino checks it while you play. An unlock shows a notice, is saved on
  the game's drive and reaches your account the next time NULD starts with the network cable in. Softcore only.

## Fixed

- **The in-game menu did not open in some games**: those whose controller library Neutrino did not recognize. It now
  looks for the controller from the game's first instruction.
- **The console could freeze while NULD started**, just after listing the games or while it loaded achievements. The
  cause is not known yet: this version avoids it, and if it happens anyway `launcher.txt` says where.

## Changed

- **Neutrino is updated as a whole**, on a newer upstream version. Changes made by hand to the files in
  `neutrino/config/` are replaced.

- **xeRAbora is no longer used.** If you had it on a PC, sign in from the PHONE tab and close it.

## Known issues

- **Games on a home server have no achievements** in this version: an unlock is saved on the game's own drive.
- **Restart from the in-game menu can fail in some games** (seen in Tekken 5): the screen changes color for a few
  seconds and the console powers off instead. Save before you use it.

## Updating

With the network cable in, START at the update notice, then restart NULD: its first start puts the new Neutrino in
place. Otherwise copy `launcher.elf` and the whole `neutrino/` folder from the zip over the ones on your drive. Do not
mix the new `launcher.elf` with an older `neutrino/`.
