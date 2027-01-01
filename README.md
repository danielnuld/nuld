# NULD — a game launcher for the PlayStation 2

**English** · [Español](README.es.md) · [Português](README.pt-BR.md)

> **Support the project.** NULD is free and made in spare time. If you enjoy it, please consider a donation through
> [GitHub Sponsors](https://github.com/sponsors/danielnuld) or [Ko-fi](https://ko-fi.com/danielnuld): it helps keep the
> project going. Thank you to everyone who donates, tests, reports a problem or shares NULD.

NULD gives a real PS2 the menu of a modern console. It shows your games with their covers, starts them from almost any
drive or from a server at home, and stays with you while you play: a menu over the game, a virtual memory card for
each one, and **RetroAchievements without a PC**.

**[Download](https://github.com/danielnuld/nuld/releases/latest)** ·
[Website](https://danielnuld.github.io/nuld/) ·
[Setup video](https://youtu.be/eqTNBGMIEXo) ·
[Trailer](https://youtu.be/w4V8aKWTCJw) ·
[Wiki](https://github.com/danielnuld/nuld/wiki)

![Home screen](site/img/home-carousel.jpg)

## What it does

**Your library**
- Carousel, grid or list at 60 frames per second, with favorites and filters for PS2, PS1 and apps.
- Covers downloaded by the PS2 itself, and the 3D icon of each game's newest save.
- Twelve themes, and [your own](docs/themes.md) in a folder.
- In English, Spanish and Portuguese. On a CRT, **L2+R2** switches the menu to 480i, even with a black screen.

**Playing**
- **In-game menu:** hold L1+L2+R1+R2+START+SELECT to pause, restart or power off.
- **RetroAchievements:** what you earn shows a notice, is saved while you play, and reaches your account the next time
  NULD starts with the network cable in. Softcore only.
- **Virtual memory cards**, one per game or one for all, or your real ones.
- **Options for each game** (△): 480p or 1080i video, compatibility modes and memory card, all explained on screen.

**Around it**
- **Settings from your phone or PC:** scan the QR code in the PHONE tab.
- **Updates from the console:** NULD tells you what is new and installs it when you say so.
- **Moves by itself** to an MX4SIO card, the internal HDD or iLink, from the SYSTEM tab.
- Starts discs, PS1 games (in the console's own PS1 mode with an SCPH-75000 or 77000, with POPStarter on the others) and homebrew in `APPS/`, such as
  [NULD Jellyfin](https://github.com/danielnuld/nuld-jellyfin), your Jellyfin library on the PS2.

| Achievements | Options for each game |
|---|---|
| ![Achievements](site/img/achievements.jpg) | ![Options](site/img/options.jpg) |
| **Grid view** | **A theme of your own** |
| ![Grid](site/img/home-grid.jpg) | ![Theme](site/img/theme-ocaso.jpg) |

## What you need

- A PS2 that runs homebrew (FreeMcBoot or similar). NULD is tested on a slim SCPH-75001.
- A drive for NULD: USB, MX4SIO, internal HDD, iLink or MMCE. FAT32, or exFAT for games over 4 GB.
- Optional: a network **cable**, for covers, achievements, updates and the home server. Fat models need the network
  adapter.

## Quick start

1. **Copy** `launcher.elf` and the `neutrino/` folder from the release zip to the root of the drive.
2. **Add your games:** PS2 ISOs in `DVD/`, CD games in `CD/`. Compressed ZSO files work too.
3. **Start** `launcher.elf` from uLaunchELF or FreeMcBoot. The first time, a wizard asks for the language, the
   drives, the memory card, the video and the network, and can make FreeMcBoot start NULD. START opens it again.
4. **Play:** pick a game and press ✕.

| Button | On the home screen |
|---|---|
| ✕ | play |
| △ | the game's options and favorite |
| ○ | its achievements |
| □ | change the view |
| L1 / R1 | change the filter |
| START | NULD's settings |
| SELECT | where the games come from, and the network |

### RetroAchievements

With the cable in, press START, go to the **PHONE** tab, scan the code and sign in to your RetroAchievements account.
Your password is used once and is not saved. Then press ○ on a game to see its achievements.

### Updating

With the cable in, press START at the notice, then restart NULD so it can finish. By hand, copy `launcher.elf` **and**
the whole `neutrino/` folder over the old ones, always from the same version. Your settings and saves are kept.

## Where your games can be

| Source | Achievements | Good to know |
|---|---|---|
| USB | yes | the simplest; slow on every PS2 |
| MX4SIO | yes | an SD card in the memory card slot; not together with MMCE |
| Internal HDD | exFAT: yes · HD Loader: no | fat models |
| iLink | yes | models with the port |
| MMCE (SD2PSX, MemCard PRO 2) | yes | not together with MX4SIO |
| UDPBD | no | needs a fixed IP; NULD's own network (covers, updates) is off meanwhile |
| Home server (UDPFS) | not yet | instant list, with covers and saves; use a cable |
| PS1 games | no | SCPH-75000/77000: `.bin` in `PS1/`, on USB or MX4SIO · others: POPStarter, with NULD on a USB drive |

How to set each one up: [Game sources](https://github.com/danielnuld/nuld/wiki/Game-Sources) and
[Home server](https://github.com/danielnuld/nuld/wiki/Home-Server).

## Known issues

- Games on a home server have no achievements yet.
- Restart from the in-game menu fails in some games (seen in Tekken 5): the console powers off instead.
- NULD could freeze while it loaded achievements. v1.6 avoids it, but the cause is still unknown. If it happens to
  you, [open an issue](https://github.com/danielnuld/nuld/issues) with your `launcher.txt`, without the lines that have
  your user or token.

More help: [Troubleshooting](https://github.com/danielnuld/nuld/wiki/Troubleshooting).

## Coming from ORBIT

NULD was called ORBIT until v1.1. Updating keeps everything: the first start moves `orbit/` to `nuld/`, and keeps using
`BOOT/ORBIT.ELF` and the shared card `VMC/ORBIT.bin`.

## Building

With [ps2dev](https://github.com/ps2dev/ps2dev) v2.0.0, on Linux or WSL:

```sh
git clone --recurse-submodules https://github.com/danielnuld/nuld.git && cd nuld
./build.sh                  # launcher.elf
./build.sh RA=              # without the RetroAchievements add-on
./build.sh test             # tests, on the PC
tools/build_neutrino.sh     # the Neutrino fork, in its own container (see the script)
```

| Repository | What it is |
|---|---|
| this one | the launcher (`src/`), its memory card starter (`boot/`), the server and release scripts (`tools/`) and the website (`site/`) |
| [nuld-neutrino](https://github.com/danielnuld/nuld-neutrino) | the Neutrino fork that runs the games: in-game menu and achievements |
| [nuld-retroachievements](https://github.com/danielnuld/nuld-retroachievements) | the add-on that signs in, downloads the achievements and sends what you earn |
| [nuld-jellyfin](https://github.com/danielnuld/nuld-jellyfin) | the Jellyfin player |

To take part, read [CONTRIBUTING.md](CONTRIBUTING.md) and the [Code of Conduct](CODE_OF_CONDUCT.md).

## Credits

- [Neutrino](https://github.com/rickgaiser/neutrino), by Rick Gaiser (Maximus32) and its contributors: it runs the games.
- [rcheevos](https://github.com/RetroAchievements/rcheevos) and
  [RetroAchievements](https://retroachievements.org); [xeRAbora](https://github.com/hacan359/xerabora), whose PC client
  NULD used before v1.6.
- [Open PS2 Loader](https://github.com/ps2homebrew/Open-PS2-Loader): the In Game Reset technique.
- [ps2sdk](https://github.com/ps2dev/ps2sdk), wolfSSL and libjpeg.
- Covers from [xlenore/ps2-covers](https://github.com/xlenore/ps2-covers). Fonts: Archivo, Michroma and
  Fira Mono (SIL OFL).
- Everyone who has sent code, translations and reports.
- Developed with [Claude Code](https://claude.com/claude-code) (Anthropic) as the coding assistant, with the
  OpenSpec, Ponytail and CodeGraph plugins.

## License

[GPL-3.0](LICENSE). The Neutrino fork is AFL-3.0, as Neutrino.
