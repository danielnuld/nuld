# Contributing

**English** · [Español](CONTRIBUTING.es.md) · [Português](CONTRIBUTING.pt-BR.md)

Thanks for your interest in NULD! Bug reports, fixes, translations and new features are all welcome.

## Getting set up

You need [ps2dev](https://github.com/ps2dev/ps2dev) v2.0 with the wolfSSL and libjpeg ports, on Linux or WSL. The
`ps2dev/ps2dev:v2.0.0` Docker image is what CI uses. Check that everything works with:

    ./build.sh          # launcher.elf
    ./build.sh test     # host self-tests

The [wiki](https://github.com/danielnuld/nuld/wiki) covers the architecture, building, testing and the release
process.

## Making a change

1. Fork the repo and create a branch from `master`.
2. Make your change. Keep it focused: one topic per pull request.
3. Run `./build.sh` and `./build.sh test`.
4. Open a pull request describing what changed and how you tested it.

`master` is protected: every change goes through a pull request, CI must pass, and review conversations must be
resolved. PRs are squash-merged.

## Testing on hardware

PCSX2 is not a perfect PS2. If your change touches the screen, timing, memory cards, USB, the network or launching
games, say in the PR whether you tested it in PCSX2, on a real console, or both. The console test is the one that
counts: several bugs in NULD's history only ever showed on real hardware (`docs/image-quality.md`).

## Text and translations

Every text on screen exists in Spanish, English and Portuguese (Brazil). Write it in English as `_("English")`, run
`python3 tools/po.py update` and fill in the new entries of `po/es.po` and `po/pt_BR.po` (any PO editor, such as
Poedit, works). `./build.sh test` fails if one is missing.

## Documentation languages

English is the project's language (code, comments, issues, PRs). The README, the user guides and the wiki also
exist in Spanish (`.es.md`, wiki `-es`) and Portuguese (`.pt-BR.md`, wiki `-pt`). English is the source: when you
change it, update the other two, or say in the PR that they still need it.

## Reporting bugs

Open an issue with:
- your NULD version;
- your console model, or your PCSX2 version;
- where the games are (USB, HDD, MMCE, network...);
- what you did, what you expected, and what happened.

A photo of the screen helps a lot.

## Code of conduct and license

This project follows the [Code of Conduct](CODE_OF_CONDUCT.md). By contributing, you agree that your
contributions are licensed under the [GPL-3.0](LICENSE). The Neutrino fork in [danielnuld/nuld-neutrino](https://github.com/danielnuld/nuld-neutrino) is AFL-3.0.
