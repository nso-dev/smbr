# smbr

Super Mario Bros. (NES) reimplemented in **C23** with **raylib** as the only
dependency, built as an in-process module for [NSO](https://github.com/nso-dev/nso).

Goals: 100% game fidelity, no window of its own, no Nintendo assets in this repo.
You supply your own legal ROM; it is read in place and never copied.

Status: planning. No code yet. See [PLAN.md](PLAN.md) for the architecture,
milestones and acceptance tests.

## How it will work

- The game logic is a mechanical C23 translation of the SMB 6502 disassembly
  (the approach of [SuperMarioBros-C](https://github.com/MitchellSternke/SuperMarioBros-C),
  redone in C23). Tables, tiles and level data are read from your ROM at runtime.
- A scanline-exact PPU and an accurate APU are written from scratch.
- NSO loads `libsmbrmod.so` through `systems/nsomod.h` (API v3). A standalone
  raylib build is there for testing.
- All files the game writes live in `saves/nes/smb/`.

## Licensing

MIT for the code in this repo (see [LICENSE](LICENSE)). Super Mario Bros. is
(c) Nintendo and is not included. SuperMarioBros-C has no license, so none of its
code is used; details in PLAN.md.
