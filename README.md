# smbr

Super Mario Bros. (NES) in **C23**, with **raylib** as the only dependency,
built as an in-process module for [NSO](https://github.com/nso-dev/nso).

The frame logic, picture unit and audio unit are a port of
[SuperMarioBros-C](https://github.com/MitchellSternke/SuperMarioBros-C)
by Mitchell Sternke. That project has no license. The port was requested
for this repo. Tables, tiles and level bytes are not in the source: they
are read from your ROM at runtime.

The module does not open a window and does not link raylib. NSO supplies
the raylib calls. Files are written only under the data directory NSO
passes (`saves/nes/smb/`).

## Build

```
cc -o nobuild nobuild.c
./nobuild
```

`./nobuild` rebuilds itself when `nobuild.c` is newer, then builds
`build/libsmbrmod.so` and `build/smbr`. raylib headers and the library have
to be installed; the player is not a separate step.

```
./nobuild check
```

builds those two binaries first, then compiles and runs the tests. A failing
test leaves `build/libsmbrmod.so` and `build/smbr` in place. `./nobuild clean`
removes `build/`.

`NSO_DIR` points at an NSO checkout so the module is compiled against that
tree's `systems/nsomod.h`.

## ROM

Accepted file: Super Mario Bros. (World), PRG0, 40976 bytes, SHA-1
`ea343f4e445a9050d4b4fbac2c77d0693b1d0922`. Any other dump is rejected.

```
./nobuild
SMBR_ROM=/path/to/your.nes ./nobuild check
./build/smbr --rom "$SMBR_ROM"
```

The player runs at 60.0988 fps. A raylib audio callback drains a ring the
game fills at that rate, so the stream is not updated before a buffer is
free. Without `SMBR_ROM`, `test_run`, `test_picture` and
`leakcheck` print `skip` and exit 0. `SMBR_FUZZ=1000000 ./build/fuzz` runs
the longer header and suspend fuzz (the default check uses 2000).

NSO should call `nsomod_set_rom` before `init`. Until that host change
exists, the module also reads `SMBR_ROM`.

## Keys (standalone player)

X A, Z B, Backspace Select, Enter Start, arrows, R reset, Esc quit.
Same keyboard as SuperMarioBros-C.

## Layout

See [PLAN.md](PLAN.md) for the milestones and the NSO host follow-up.

## License

MIT for the code written in this repo ([LICENSE](LICENSE)). Super Mario
Bros. is (c) Nintendo and is not included. SuperMarioBros-C has no license;
the port is here because the owner asked for it.
