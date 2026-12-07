---
name: console-test
description: Put a NULD test build on the home game server so the user can launch it on the real PS2 from NULD's catalog, and write the checklist to run on the console. Use when a change must be confirmed on hardware (GS, timing, IOP, memory cards, network, launching games) or before a release.
---

# Test on the real console

The console reads test builds from the game server's catalog (`<root>/APPS/<folder>/`), where NULD lists them as
apps.

1. Build (`build` skill). When testing what a release will ship, use the CI artifact instead.
2. Upload to a folder of its own, never over another test's:
   ```
   ssh nuld 'mkdir -p /srv/data/ps2/APPS/<folder>'
   scp launcher.elf nuld:/srv/data/ps2/APPS/<folder>/launcher.elf
   printf 'title=<what this build is>\nboot=launcher.elf\n' | ssh nuld 'cat > /srv/data/ps2/APPS/<folder>/title.cfg'
   ```
   If the LAN address does not answer, use the Tailscale alias `nuld-ts` instead of `nuld`.
3. On the server, touch only the `APPS/` test folders. Never delete anything else: other folders there are
   backups.
4. Give the user a short checklist for what the change touches, saying what to look at and what passes. Usually:
   - it boots from the catalog;
   - the home shows all games;
   - the changed screen or feature works;
   - a game launches and you can come back from it with the in-game menu (IGR);
   - frame timing, if per-frame code changed.

   The first launch from the catalog once came up without games, so ask for a second try before calling that a
   bug.
5. Record the result in the PR or the commit message as "console: ..." or "PCSX2 only".
