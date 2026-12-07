---
name: pcsx2
description: Boot a NULD build (launcher.elf or any test ELF) in PCSX2 headless and read its log, e.g. to check it reaches the home screen, to compare two builds, or to read printf output. Use after build when a change affects boot, loading, threads or anything logged.
---

# Run an ELF in PCSX2

PCSX2 is a quick check, not the reference. GS output, timing, memory cards, USB and the network can differ from a
console (`docs/image-quality.md`). For anything in that list, also use the `console-test` skill.

## Windows (PCSX2 Qt installed)

1. Take the shared lock: create the directory `D:\tmp\pcsx2.lock`. Only one emulator runs at a time. If the
   directory exists, someone else holds it: wait and retry every 30 s.
2. Delete the old log, `%USERPROFILE%\Documents\PCSX2\logs\emulog.txt`.
3. Start PCSX2 detached from PowerShell:
   `Start-Process "C:\Program Files\PCSX2\pcsx2-qt.exe" -ArgumentList '-nogui','-elf','<full path to ELF>'`
4. Poll the log until a marker shows up, or a timeout. About 40 s is enough for the launcher.
   - `games loaded in`: the home was reached.
   - `window 2:`: the frame timing is running.
   - Test ELFs: their own final line.
5. Finish:
   1. Copy the log.
   2. Close PCSX2: `taskkill /F /IM pcsx2-qt.exe`.
   3. Remove the lock directory, also when the run failed.

## Linux (tools/pcsx2)

Xvfb + Vulkan lavapipe harness with pad input and recording: see `tools/pcsx2/README.md` (`setup.sh`, `mkimg.sh`,
`run.sh`, `key.sh`).

## Reading the log

- What the launcher prints:
  - `N games loaded in M ms, neutrino 1 (nuld igr 1)`
  - `disc: state ...`
  - `ra: worker up`
  - `boot stub to mc0:/BOOT/NULD.ELF: ok`
  - `window k: median X us max Y us missed Z`: the frame time. Over 16,700 us means missed vsyncs.
- To compare two builds, first mask timings, the ELF name, the CRC and the entry point, then diff.
- The load time depends on whether the run rewrote the boot stub first: about 1.1 s after a rewrite, about 3.4 s
  without one. Compare runs under the same condition.
- Builds with different boot stubs rewrite `mc0:/BOOT/NULD.ELF` each time you alternate between them; that is
  expected.
