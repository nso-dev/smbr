# smbr: plan

Super Mario Bros. (NES) as a native NSO module, in C23, raylib as the only
dependency. The game logic is a direct port of
[SuperMarioBros-C](https://github.com/MitchellSternke/SuperMarioBros-C)
(Mitchell Sternke, no license). The owner asked for that port and accepts
the risk. It is credited in the README and at the top of the ported files.

This replaces the earlier plan to translate `smbdis.asm` with our own tool.
There is no `asm2c`. Build with nobuild, not make.

## Rules

| # | Rule |
|---|---|
| C1 | C23 only. No C++. |
| C2 | raylib is the only dependency. `libsmbrmod.so` does not link it; NSO's copy resolves the calls (`docs/PORT_CONTRACT.md`). The core needs libc only. |
| C3 | The frame logic matches SuperMarioBros-C: one call is reset, the next calls are the NMI. The PPU and APU are that engine's, not a cycle-stepped NES. |
| C4 | The module opens no window. The picture is one `Texture2D` (256x240, point filter, aspect 4:3). |
| C5 | 60 fps, one `frame()` per game frame. Players 1 and 2 come from `nsomod_input_pads`. Audio is mono 16-bit at 48 kHz. |
| C6 | `nsomod_snapshot` copies one plain `SmbState` (no pointers). Suspend files are `SMBR` + version + size + CRC32, written to `path.tmp` and renamed. |
| C7 | Writes stay in the directory NSO passes as `data_path` (`saves/nes/smb/`). The ROM is read in place and never copied into the repo. |
| C8 | No Nintendo bytes in the tree. Data tables are the PRG and CHR from the user's ROM. `SMBR_ROM` gates anything that needs the file. Accepted dump: World, PRG0, 40976 bytes, SHA-1 `ea343f4e445a9050d4b4fbac2c77d0693b1d0922`. |
| C9 | `-O3 -Wall -Wextra -Werror -std=c23`. Linux x86_64. No network at build time. |

## Layout

```
nobuild.c            cc -o nobuild nobuild.c && ./nobuild
core/                engine, PPU, APU, ported frame logic, ROM load, suspend
module/nsomod.c      NSO ABI. The only raylib calls in the module.
frontend/main.c      optional window, built only when raylib.h is installed
include/nsomod.h     ABI v3 used when NSO_DIR is unset
tests/               unit tests; ROM steps skip unless SMBR_ROM is set
tools/leakcheck.c    16-byte ROM-window scan, skip unless SMBR_ROM is set
```

`core/smb_code.c` is the C23 form of upstream `SMB.cpp`. `MemoryAccess`
operators are explicit calls with the same flag effects. `core/smb_const.h`
holds addresses and zero-page names, not table bytes. On reset the 32KB PRG
is already in the $8000 window, so upstream `loadConstantData()` is not used.

## Milestones

### M0. Tree, nobuild, ROM check

`cc -o nobuild nobuild.c` once. The first `./nobuild /path/to/game.nes`
remembers that path and bakes the ROM into `./smbr` and the NSO module.
After that,
`./nobuild` rebuilds itself when `nobuild.c` changes and builds
`build/libsmbrmod.so` and `./smbr`, and `./smbr` starts with no arguments.
`./nobuild check` builds those first, then runs the tests; a test failure
does not discard the binaries. `smb_load_bytes` accepts only the dump in C8.
`tools/leakcheck.c` scans the tree when `SMBR_ROM` is set.

### M1. Engine and game logic

Reset and each frame run the ported logic. Registers, RAM, the return-index
stack, and `M()` / `W()` follow the C++ engine. PRG and CHR come from the ROM.
Symbol addresses are the real PRG locations (`VRAM_AddrTable_Low` is `$805a`),
not the packed addresses the C++ codegen used for its embedded tables.

### M2. Picture and sound

The PPU draws the status bar, the scrolled playfield, and sprites the way
`PPU.cpp` does, including the alternating `$2002` read. The APU steps four
quarter-frames per frame and mixes with the same formula as `APU.cpp`.

### M3. Standalone player

`./nobuild` builds `./smbr`. It is the only program that opens a window, and
it does not take a ROM path. Keys: X A, Z B, Backspace Select, Enter Start,
arrows, R reset, Esc quit. raylib paces the window at 60 fps and keeps
polling it. Each frame queues 798 or 799 samples and a raylib audio
callback copies out exactly the number of frames the device asks for.

### M4. NSO module

`./nobuild` writes `build/libsmbrmod.so`. Defined dynamic symbols are
`nsomod_*` only. `ldd` shows no raylib, SDL, or GL. The accepted ROM is
embedded in the module; `data_path` is the save directory and no runtime ROM
path is required. `nsomod_frame_texture` returns the 256x240 texture, `flip_y` false.
`fps` is 60.0988, one channel, `keep_loaded` true. Each frame produces 798
or 799 samples at 48 kHz so the host pull does not drift.

### M5. Suspend

Save and load round-trip `SmbState`. A truncated file, a bad CRC, a bad
version, and a path outside `data_path` are rejected and the live game is
left as it was. The audio buffer is cleared on load.

### M6. NSO host follow-up (not this repo)

H2: point the SMB entry at the self-contained module and pass
`saves/nes/smb` as `data_path`. H3: keep 4:3 whole-number scaling when the module exports a
texture. H4: point the SMB entry at `libsmbrmod.so` and retire
`systems/nes/smb/smbcompat.c`.

## What the owner runs

```
cc -o nobuild nobuild.c
./nobuild /path/to/Super\ Mario\ Bros.\ \(World\).nes
./smbr
SMBR_ROM=/path/to/Super\ Mario\ Bros.\ \(World\).nes ./nobuild check
```

`./nobuild check` without `SMBR_ROM` still exits 0. The ROM steps print
`skip`. With `SMBR_ROM` set to something else, the ROM check fails on purpose.
`test_picture` loads the ROM, runs 90 frames, and requires rendering on, a
loaded background color, and a frame that is not one flat color.
`SMBR_FUZZ=1000000 ./build/fuzz` lengthens the header and suspend fuzz
(the default check runs 2000).
