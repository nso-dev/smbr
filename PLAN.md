# smbr: plan

Super Mario Bros. (NES) as a native NSO module, in C23, raylib as the only dependency.
Written 2026-12-05 for Jefferson. This is a design document: nothing here is built yet.

## 1. Goal and constraints

Replace `systems/nes/smb/smbcompat.c` (it forks the official SMB Vanilla binary, hooks SDL with
`LD_PRELOAD`, opens a hidden window and copies RGB24 over shared memory) with one module,
`libsmbrmod.so`, that NSO loads in-process.

| # | Constraint |
|---|---|
| C1 | **C23 only.** No C++, no Python, no Flex/Bison/Boost in the shipped code or the tools. |
| C2 | **raylib is the only dependency.** The module does not link raylib; it includes NSO's `raylib.h` and resolves to NSO's single instance (`docs/PORT_CONTRACT.md` section 1). The pure-C core needs libc only. |
| C3 | **100% fidelity**, defined in section 6: per-frame RAM, OAM, VRAM and framebuffer hashes equal to a reference emulator over recorded inputs, plus an accurate APU. |
| C4 | No window, no SDL, no raw GL, no `glReadPixels`. The picture goes to NSO through `nsomod_frame_texture`, aspect **4:3**. |
| C5 | Fixed NES step: **60.0988 fps** (1789772.7 Hz / 29780.5 cycles), exactly one NMI per `frame()`. No `nsomod_frame_dt`, no interpolation exports. |
| C6 | Input from `nsomod_input_pads`: players 1 and 2. Audio from `audio_pull`, mono, 48 kHz. |
| C7 | State is one plain struct with no pointers. `nsomod_snapshot` is a `memcpy`. 4 suspend slots through `state_save`/`state_load`, written to a temp file and renamed. |
| C8 | Every file the game writes goes in `saves/nes/smb/` (NSO creates it and passes it as `data_path`; it is also `stateDir`). The ROM is read in place from its own path and never copied, converted or modified. |
| C9 | No Nintendo assets in the repo: no ROM, tile, palette-from-ROM, audio or level bytes. `make check` enforces it (M1). |
| C10 | Builds with `-O3 -Wall -Wextra -Werror -std=c23`, no network at build time. Linux x86_64. |

Jefferson's rule for the whole project is simplicity: few moving parts, one way to do each thing.

## 2. What SuperMarioBros-C is (study of the upstream)

Repo: github.com/MitchellSternke/SuperMarioBros-C, default branch `master`, last push 2023-03-09, about 27.7k lines.

**How it works.** `codegen/` (C++, Flex + Bison + Boost) translates doppelganger's `smbdis.asm` into
`SMB.cpp` (17,975 lines: one `SMBEngine::code(mode)` function, labels as `goto` targets, `JSR` is a macro that pushes a
return index on a private stack and jumps) and `SMBData.cpp` (3,590 lines: every ROM data table, built from the
labels). `mode 0` = reset/init, `mode 1` = the NMI handler. One call of mode 1 is one game frame.
The rest is emulation glue around it: `SMBEngine` (A/X/Y/S, flags, 2 KB RAM, 32 KB "constant data"),
`PPU.cpp` (553 lines), `APU.cpp` (696), `Controller.cpp`, and `Main.cpp` (SDL window, keyboard, audio callback).

**What is C++-specific** (all of it has to be redone for C23):
- `MemoryAccess`: an operator-overloading wrapper so `a += x`, `++y`, `a.rol()` and `M(addr)` set the 6502 flags. C has no overloading, so the translator must emit explicit macros/functions.
- `SMBEngine`/`PPU`/`APU`/`Controller` classes, `new`/`delete`, `std::string`, `std::list`.
- `BOOST_BINARY(00010000)`: Boost is only used for this. C23 has `0b00010000`.
- The translator itself (Flex/Bison/C++).

**How it gets ROM data.** `fopen` of the `.nes` file; CHR is read from offset `16 + 2*16384`.
All other tables come from `SMBData.cpp`, i.e. they are **embedded in the source**. That breaks C9, so we do
not copy that approach: the 32 KB PRG window is loaded from the user's ROM instead (section 3).

**SDL usage.** Window/renderer/texture/keyboard/audio in `Main.cpp`; `SDL_Texture` scanlines in `Video.cpp`; `SDL_LockAudio` inside `APU.cpp`. Output is mono S8.

**Accuracy gaps that matter for C3** (the upstream plays well but is not exact):
- `PPU::readRegister($2002)` fakes vblank and sprite-0 hit by alternating `0xC0` / `0x00` on a `static` counter (so it is also hidden state a snapshot would miss).
- The renderer draws the whole frame at the end: no per-scanline scroll, the status bar is hard-coded as the top 4 tile rows, no 8-sprites-per-scanline limit, no left-column masking, 60 fps instead of 60.0988.
- The APU steps a fixed 3729 timer ticks per quarter frame and outputs 8-bit mono; there is no CPU-cycle timing for register writes and no non-linear mixer.
- The call stack is a private index stack, not the 6502 stack, so `JumpEngine` (which pulls a return address off the stack) only works through a special case.

**License.** No `LICENSE` file in the repo and GitHub reports none, so by default it is all rights reserved.
README credits doppelganger for the disassembly; the disassembly header says "provided for your own use as-is".
The game and its data are Nintendo's. **Consequence: no upstream code is copied.** We take the idea (translate the
disassembly mechanically) and write our own translator, PPU and APU in C23. The README of this repo credits both
upstreams. If the author of SuperMarioBros-C ever adds a license we can revisit, but nothing depends on it.

## 3. Architecture

```
smbr/
  Makefile
  core/                      pure C23, libc only, no raylib
    smb_logic.c              GENERATED game logic (from the disassembly), code only
    smb_syms.h               GENERATED label/variable addresses, no data bytes
    cpu.h                    6502 registers, flags, addressing/ALU macros used by smb_logic.c
    bus.c bus.h              2 KB RAM, PRG window, $2000-$401F I/O dispatch
    rom.c rom.h              open ROM, check size + SHA-1, load PRG (32 KB) and CHR (8 KB)
    ppu.c ppu.h              registers, VRAM, per-frame register-write log, scanline renderer
    apu.c apu.h              2A03 channels, frame counter, mixer, 48 kHz resampler
    pad.c pad.h              $4016/$4017 shift registers
    state.c state.h          SmbrState (plain struct), save/load, CRC32
    smbr.c smbr.h            the core API: init, reset, step_frame, pixels, audio_pull, state
  module/nsomod.c            NSO ABI glue (the only file that includes nsomod.h and raylib.h)
  frontend/main.c            standalone raylib player, for testing
  tools/
    asm2c.c                  disassembly -> core/smb_logic.c + smb_syms.h (C23)
    fetch-disasm.sh          download the pinned disassembly, verify its SHA-256
    leakcheck.c              fail if any 16-byte run of the user's ROM appears in the repo
    ref/                     Lua script(s) for the reference emulator (dev tool only)
    tracecmp.c               compare two trace files, print the first differing frame
  tests/                     unit tests, inputs/*.inp, golden/*.trace
```

**Data flow per `frame()`:**
1. `nsomod_input_pads` stored the latest pad state; `frame()` latches it into `pad`.
2. `smbr_step_frame()` runs the generated NMI handler once (about 29,780 CPU cycles of budget).
3. While it runs, writes to `$2000/$2001/$2005/$2006/$2007/$4014` update VRAM and append to the frame's register-write log, each stamped with the cycle count. Writes to `$4000-$4017` go to the APU with the same stamp.
4. The PPU renders 240 scanlines into a 256x240 buffer of 6-bit palette indexes, replaying the write log scanline by scanline, then converts to RGBA with the fixed NTSC palette.
5. The module uploads the RGBA into one `Texture2D` (point filter) with `UpdateTexture` and returns it from `nsomod_frame_texture` (`flip_y = false`).
6. The APU has produced about 798.7 samples (48000 / 60.0988, fractional remainder carried) that `audio_pull` hands to NSO.

**Logic (the translator).** `tools/asm2c.c` is a small C23 program: tokenizer + parser for the subset of x816 syntax
that `smbdis.asm` uses (labels, `.db`/`.dw` skipped as data, `=` equates, the 56 official opcodes, 13 addressing modes,
the two `.db $2c` skip-the-next-instruction tricks) and an emitter.
- Every instruction becomes one explicit macro call in one big function, e.g. `LDA_ABX(Label)`, `ADC_IMM(0x28)`, with flags as plain `bool`s and registers as `uint8_t` fields of `SmbrState` (so a snapshot taken at a frame boundary is complete).
- The generated code is **code only**. `.db`/`.dw` payloads are never emitted: the tables are read from the PRG window at the label addresses, so `smb_syms.h` holds addresses, not bytes.
- `JSR`/`RTS` use the real 6502 stack in RAM page 1 with real return addresses; the translator emits a `switch` over all return sites (and over all label addresses, for `JumpEngine`'s pointer tables read from ROM). That makes `JumpEngine`, stack RAM and `PHA/PLA` exact instead of special-cased.
- Every instruction adds its base cycle count (translator-emitted constants; page-crossing and taken-branch penalties computed in the macros). This gives the cycle stamps for the PPU and APU writes and the exact sprite-0 poll time.
- `$2002` reads: vblank flag set at the start of the NMI; sprite-0 hit flag set when the cycle counter passes the cycle at which the PPU renderer says the hit happens (the busy-wait loops in the NMI are then short-circuited by jumping the counter to that cycle, not by faking the value).

**PPU.** Own implementation from the nesdev wiki model: nametables with horizontal/vertical mirroring from the ROM header (SMB: vertical), 32-byte palette, 256-byte OAM, CHR from the ROM, `loopy`-style `v/t/x/w` scroll registers, background and sprite pipelines evaluated per scanline, 8 sprites per scanline with the overflow flag, sprite 0 hit, left-8 clipping from `$2001`, sprite priority. The register-write log is applied at the scanline whose cycle range contains the stamp, which is what makes the status-bar split (sprite-0 timed scroll change) exact without hard-coding the status bar.

**APU.** Own implementation: pulse x2 (envelope, sweep, length, duty), triangle (linear counter), noise, DMC reduced to the `$4011` DAC write and its register file (SMB does not play samples), 4-step frame counter, non-linear mixer from the nesdev lookup formulas, band-limited downsample from 1.789773 MHz to 48 kHz (box/FIR average over the cycles between output samples). Register writes are applied at their cycle stamp inside the frame.

**Why a Texture2D and not a RenderTexture2D.** The PPU is scanline-exact CPU code (61,440 pixels per frame, well under a
millisecond), so the natural output is an RGBA buffer. One `UpdateTexture` per frame is the whole GPU cost and keeps the core
raylib-free and testable headless. NSO's ABI supports it (`flip_y = false`). If Jefferson prefers a `RenderTexture2D` it is a one-function change in `module/nsomod.c`; fidelity does not change.

**State.** `SmbrState` holds: CPU regs and flags, 2 KB RAM, PPU registers + 2 KB nametable + OAM + palette + the open-bus/buffer latches, APU channel state + frame counter + resampler phase, pad shift registers, frame counter. About 5 KB, no pointers, no `static` hidden state anywhere (checked by a test that runs the same input twice, once straight and once with a save/load every frame, and compares traces). The audio ring buffer is not part of the state and is cleared on load.
Suspend file = 16-byte header (`"SMBR"`, version, size, CRC32) + the struct. `state_save` writes `*.tmp` in `saves/nes/smb/` then `rename()`s. `state_load` reads and validates into a scratch copy and only then commits, so a bad or truncated file never touches the running game.

**NSO ABI mapping.**

| NSO | smbr |
|---|---|
| `nsomod_get_api` | `version = 3`, `fb_w/fb_h = 256/240`, `fps = 60.0988`, `channels = 1`, `keep_loaded = true` |
| `init(cfg)` | `cfg->data_path` = `saves/nes/smb` (created by NSO). The ROM path comes from a new optional export (host item H2). Creates the texture, verifies ROM, resets the core. |
| `frame(p1)` | `NsomodFrame{ aspect_x=4, aspect_y=3 }`; `rgb24` unused once the texture exists |
| `nsomod_frame_texture` | the `Texture2D` id, 256x240, `flip_y = false` |
| `nsomod_input_pads` | P1, P2 -> `$4016/$4017` bits (A, B, Select, Start, Up, Down, Left, Right) |
| `audio_pull` | mono int16 at 48 kHz from the ring buffer |
| `nsomod_snapshot` | `{ sizeof(SmbrState), memcpy out, memcpy in }` |
| `state_save` / `state_load` | suspend slots as above |
| `nsomod_raylib_version` | `RAYLIB_VERSION` |
| not exported | `nsomod_frame_dt`, `present_fps`, `did_logic`, `will_logic`, `skip_interp` (fixed step, no interpolation) |

## 4. Host work in NSO (dependencies, not part of this repo)

| ID | Change in nso-dev/nso | Needed by |
|---|---|---|
| H1 | New rewind: 4 snapshots, one per second, each with a GPU copy of the frame; a tap steps back 1 s and stays paused on that frame, shown big, until Continue. Uses `nsomod_snapshot` + the frame texture; nothing extra from smbr. | M7 |
| H2 | ROM path separate from `data_path`: `data_path` = `saves/nes/smb`; new optional export `nsomod_set_rom(const char *path)` called before `init()`. | M6 |
| H3 | A module that exports a texture is currently switched to fill-window mode; NES must keep 4:3 placement from `aspect_x:aspect_y` and whole-number scaling. | M6 |
| H4 | `GameEntry` for SMB: `.binary = libsmbrmod.so`, `stateDir = saves/nes/smb`, `embedRomKey = nes.smb_rom` stays. Add the pinned `nso-dev/smbr` tag to `portget.h`/`portsrc.h`; delete the SMB Vanilla rows (`portget.h`, `repos.h`, `gamesel.h` `gs_pipelines`) and `systems/nes/smb/smbcompat.c`. | M8 |
| H5 | `docs/PORT_CONTRACT.md`: record that fixed-step consoles (NES) are exempt from the `frame_dt` rule, and that a module may hand a plain `Texture2D`. | M8 |

## 5. Milestones

Each milestone ends with a tag (`m0` ... `m9`) and a green `make check`. Sizes: S = a day or two, M = about a week, L = longer.

### M0. Repo, ROM check and reference traces (S)
- Deliverables: `Makefile` skeleton, `core/rom.c` (size 40,976 bytes, iNES header, mapper 0, vertical mirroring, SHA-1), `tools/ref/*.lua` + `tools/tracecmp.c`, `tests/inputs/*.inp` (one byte per frame per pad, recorded with our own harness), a `docs/TRACE.md` describing the trace line format.
- Accepted ROM: Super Mario Bros. (World), PRG0, SHA-1 `ea343f4e445a9050d4b4fbac2c77d0693b1d0922`. Any other dump is rejected with a clear message.
- Reference emulator: Mesen2 in test-runner mode with Lua (fallback: FCEUX under `xvfb-run`). Dev tool only, never a dependency. RAM power-on pattern is fixed to `0x00` in both the reference and smbr.
- Trace line per frame: `frame crcRAM(excluding stack page) crcOAM crcVRAM(nametables+palette) crcFramebuffer(palette indexes)`.
- Input set: (1) title + attract demo, (2) 1-1 to the flag, (3) every world's first level with a death in each, (4) a warp-zone run through 8-4 and the ending, (5) two-player alternation, (6) pause/unpause and game over, (7) 3 minutes of random pad input with a fixed seed.
- **Acceptance:** generating the reference traces twice gives byte-identical files; `tracecmp` on identical files exits 0 and on a one-bit change prints that frame number.

### M1. Translator and the no-assets guard (L)
- Deliverables: `tools/asm2c.c`, `tools/fetch-disasm.sh` (pinned URL + SHA-256, file lands in the git-ignored `third_party/`), `core/cpu.h`, generated `core/smb_logic.c` and `core/smb_syms.h`, `tools/leakcheck.c`.
- **Acceptance:**
  1. `make gen` is deterministic (running it twice gives identical output) and the output compiles with `-std=c23 -Wall -Wextra -Werror`.
  2. A unit test per official opcode/addressing mode checks result and flags in `cpu.h` against hand-written vectors (ADC/SBC carry and overflow, CMP, BIT, shifts/rotates through carry, INC/DEC wraparound, branches, stack ops).
  3. The generated code contains no `.db`/`.dw` payload (grep check on the output, run by `make check`), and `leakcheck` run with the user's ROM finds no 16-byte run of it anywhere in the tree.

### M2. Headless core: logic equals the reference (L)
- Deliverables: `bus.c`, `pad.c`, PPU register/VRAM model (no renderer yet), `smbr.c` (`init`, `reset`, `step_frame`), `tests/trace_main.c` that replays an `.inp` file and writes a trace.
- **Acceptance:** for every input in the set, RAM, OAM and VRAM crcs equal the reference for every frame (the framebuffer column is ignored until M3). The first mismatch is reported by frame and by the RAM address range that differs.

### M3. Scanline-exact renderer (L)
- Deliverables: PPU background/sprite pipelines, register-write log replay, sprite-0 hit timing feeding `$2002` (section 3), the fixed NTSC palette, RGBA conversion.
- **Acceptance:** the framebuffer crc (palette indexes) equals the reference for every frame of every input in the set, including the status-bar split, sprite flicker and the left-edge sprite clipping. On a mismatch the test dumps both frames as PPM for a visual diff. The conversion to RGBA is checked against the palette table separately.

### M4. Standalone player (S)
- Deliverables: `frontend/main.c`: raylib window, keyboard and gamepad, 4:3 scaled output, fixed 60.0988 fps pacing, `--record` to write `.inp` files, `--rom`.
- **Acceptance:** 1-1 is playable by hand on the notebook at a steady 60.0988 fps (measured over 60 s, within 0.05%), no tearing; ASan + UBSan run of 10 minutes of play is clean.

### M5. Accurate APU and audio (M)
- Deliverables: `apu.c` as in section 3, the resampler, audio in the frontend through a raylib `AudioStream`.
- **Acceptance:** (a) per-frame hash of all channel registers/counters (length, envelope, sweep, timer, linear counter) equals the reference's for every input in the set; (b) the 48 kHz output differs from the reference emulator's output (same inputs, resampled with the same method) by no more than -60 dB RMS error; (c) no clipping, no DC drift over 10 minutes, and the ring buffer never underruns at the fixed rate.

### M6. NSO module (M)
- Deliverables: `module/nsomod.c`, `make module` -> `build/libsmbrmod.so` (hidden visibility, only `nsomod_*` exported, raylib not linked, `-I$(NSO_DIR)/systems`), `nsomod_raylib_version`. Needs H2 and H3 in a branch of NSO.
- **Acceptance:** a branch of NSO (`NSO_DIR`) starts SMB through the grid: the texture is shown 4:3 with whole-number scaling, no bars drawn by the module, pad 1 and pad 2 work, audio plays, `nm -D` shows only `nsomod_*` symbols, `ldd` shows no raylib/SDL/GL, and `strace -f -e trace=openat,creat,rename` shows writes only under `saves/nes/smb/` (the ROM opened read-only).

### M7. State, suspend points and rewind (M)
- Deliverables: `state.c` with the file format of section 3, `nsomod_snapshot`, `state_save`/`state_load`, the "no hidden state" test.
- **Acceptance:** (1) save at frame N, run 600 frames, load, run the same 600 frames: traces are identical to the straight run; (2) a save/load every single frame gives the same trace as no save/load; (3) a truncated file, a wrong CRC and a wrong version are all rejected and the running game's next 60 frames still match the reference; (4) a kill -9 during a save leaves either the old file or the new one, never a partial one. With H1 in the NSO branch: 4 taps step back 4 seconds, each tap shows its frame, Continue resumes exactly there.

### M8. NSO integration and cleanup (S)
- Deliverables: NSO PR from the branch: H4 and H5, the old shim and SMB Vanilla rows removed, `systems/nes/smb/Makefile` + `nso-build.sh` that fetch the pinned smbr tag and build it, EN/PT strings, CHANGELOG entry.
- **Acceptance:** on a clean machine, the PC Ports tab installs SMB from the pinned tag, builds it, the tile lights up and plays; `rg -i smbvanilla` finds nothing in NSO; NSO's own tests still pass.

### M9. Hardening and release (S)
- Deliverables: a 2-hour soak, fuzzing of `state_load` and ROM headers, `README.md` finished, tag `v1.0.0`.
- **Acceptance:** the soak shows no memory growth and no crash under ASan/UBSan/Valgrind; the fuzzers run 1 million inputs without a finding; the whole M0 input set still matches the reference at the tag; NSO pins `v1.0.0`.

## 6. Fidelity definition

"100%" here means, for the input set of M0 and for any other recorded input we add later:
1. Per frame, the RAM (without the stack page), OAM, VRAM and framebuffer hashes equal those of the reference emulator.
2. Per frame, the APU register/counter hash equals the reference's, and the 48 kHz audio is within -60 dB RMS of it.
3. Any difference found later becomes a new recorded input in `tests/inputs/` and stays fixed.

Out of scope: PAL timing, PRG1 and other dumps, Lost Levels, the Famicom Disk System version, cycle-exact DMC, overscan cropping.

## 7. Licensing

| Piece | Status | What we do |
|---|---|---|
| SuperMarioBros-C (Mitchell Sternke) | no license file, so all rights reserved | study only, **no code copied**; credited in the README |
| `smbdis.asm` (doppelganger) | "provided for your own use as-is", no license; contains Nintendo's code and data | read by the translator at generation time, never committed (`third_party/` is git-ignored); only our generated code is committed |
| Super Mario Bros. (Nintendo) | copyrighted | no ROM, no tables, no tiles, no audio; the user's ROM is read in place; `leakcheck` enforces it |
| raylib | zlib | not linked by the module; NSO provides it |
| nesdev wiki documentation | public technical documentation | PPU/APU written from the behavior it describes |
| This repo's own code | MIT | `LICENSE` |

Note: the generated `core/smb_logic.c` is a mechanical translation of Nintendo's program logic. NSO already ships other
ports in the same position, but this is the one legal grey area of the plan.

## 8. Risks

| Risk | Impact | Mitigation |
|---|---|---|
| Translator bugs hide in rarely used code paths | wrong behavior only in some level | M2 input set covers every world; add a "coverage" build that logs which generated labels ran, and record inputs until every label is hit at least once |
| Sprite-0 timing and mid-scanline scroll writes | status bar jitter or off-by-pixel scroll | cycle-stamped writes (section 3); M3 compares the whole frame on every frame, so it fails loudly |
| Reference emulator inaccuracy | false failures | pick the one with the best test-ROM record (Mesen2), cross-check the first mismatch with FCEUX before changing anything |
| Hidden `static` state breaks snapshots/rewind | rewind restores a different game | all state in `SmbrState`; M7 save/load-every-frame test |
| Cycle counts are wrong | APU writes land in the wrong place | start from nesdev's cycle table; M5 compares register state per frame |
| Audio at the host's pace | clicks, drift | fixed fractional samples per frame, ring buffer sized for 4 frames, underrun counter in tests |
| Power-on RAM contents change warm-boot behavior | different first frame | fixed to `0x00` in both; documented |
| Opposing d-pad directions (Up+Down, Left+Right) can happen on modern pads but not on an NES pad | behavior no real hardware shows | open question: pass through (default) or drop both |
| Legal grey area of generated logic | takedown risk | section 7; fallback below |

**Fallback if the legal risk is not acceptable:** replace `smb_logic.c` with a 6502 interpreter in `core/` that executes the
PRG from the user's ROM. Then the repo contains no Nintendo code at all and fidelity is exact by construction. The rest
of the plan (PPU, APU, state, module) stays the same. It is closer to an emulator than to a reimplementation, which is why
it is not the main plan.

## 9. Open decisions

1. Commit the generated `smb_logic.c` (recommended, since NSO builds ports on the user's machine from a pinned tag and users should not have to find the disassembly), or generate it at build time from a user-supplied disassembly?
2. License: MIT is the default in this repo; change `LICENSE` if you want something else.
3. `Texture2D` + `UpdateTexture` (this plan) or `RenderTexture2D` for the picture.
