# smbr

Super Mario Bros. (NES) in **C23**, with **raylib** as the only dependency,
built as an in-process module for [NSO](https://github.com/nso-dev/nso).

The frame logic, picture unit and audio unit are a port of
[SuperMarioBros-C](https://github.com/MitchellSternke/SuperMarioBros-C)
by Mitchell Sternke. That project has no license. The port was requested
for this repo. Tables, tiles and level bytes are not in the source: they
come from your own ROM, which the build bakes into the binaries.

The module does not open a window and does not link raylib. NSO supplies
the raylib calls. Files are written only under the data directory NSO
passes (`saves/nes/smbr/`).

## No binary releases

smbr has no public binary releases and never will. Every binary it builds
(`build/libsmbrmod.so` and `./smbr`) contains the ROM, so it must stay on
the machine that built it and must not be uploaded or shared. NSO builds the
module locally from the user's own ROM in its PC Ports tab; `./smbr` is only
a local test player.

## Build

```
cc -o nobuild nobuild.c
./nobuild /path/to/Super\ Mario\ Bros.\ \(World\).nes
./smbr
```

The ROM path is only for that first build. nobuild remembers it in
`.smbr-rom` and bakes the bytes into both `./smbr` and
`build/libsmbrmod.so`. Later `./nobuild` rebuilds both binaries with no ROM
path. NSO does not need a ROM file at runtime. `./nobuild` also rebuilds
itself when `nobuild.c` is newer. raylib headers and the library have to be
installed.

```
./nobuild check
```

builds those binaries first, then compiles and runs the tests. A failing
test leaves `build/libsmbrmod.so` and `./smbr` in place. `./nobuild clean`
removes `build/` and keeps the remembered ROM path.

`NSO_DIR` points at an NSO checkout so the module is compiled against that
tree's `systems/nsomod.h`.

## ROM

Accepted file: Super Mario Bros. (World), PRG0, 40976 bytes, SHA-1
`ea343f4e445a9050d4b4fbac2c77d0693b1d0922`. Any other dump is rejected.

```
./nobuild /path/to/your.nes
./smbr
SMBR_ROM=/path/to/your.nes ./nobuild check
```

`./smbr` does not take a ROM argument. The window is paced by raylib at 60
fps, and the audio generator queues 800 samples per frame to match that rate.
The NSO module runs at 60.0988 fps and queues 798 or 799 samples per frame.
In both cases, a raylib audio callback copies out exactly as many frames as
the device asks for. Without `SMBR_ROM`, `test_run`, `test_picture` and
`leakcheck` print `skip` and exit 0. `SMBR_FUZZ=1000000 ./build/fuzz` runs the
longer header and suspend fuzz (the default check uses 2000).

The NSO module carries the accepted ROM bytes. NSO passes its save directory
as `data_path`; no ROM path or `SMBR_ROM` environment variable is needed at
runtime.

## Keys (standalone player)

X A, Z B, Backspace Select, Enter Start, arrows, R reset, Esc quit.
Same keyboard as SuperMarioBros-C.

## Layout

See [PLAN.md](PLAN.md) for the milestones and the NSO host follow-up.

## License

MIT for the code written in this repo ([LICENSE](LICENSE)). Super Mario
Bros. is (c) Nintendo and is not included. SuperMarioBros-C has no license;
the port is here because the owner asked for it.
