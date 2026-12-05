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

That compiles the core, the tests, and `build/libsmbrmod.so`, then runs
every check that does not need a ROM. `./nobuild player` also builds
`build/smbr` when `raylib.h` is installed; without it, the player is skipped
and the rest still passes.

`NSO_DIR` points at an NSO checkout so the module is compiled against that
tree's `systems/nsomod.h`.

## ROM

Accepted file: Super Mario Bros. (World), PRG0, 40976 bytes, SHA-1
`ea343f4e445a9050d4b4fbac2c77d0693b1d0922`. Any other dump is rejected.

```
SMBR_ROM=/path/to/your.nes ./nobuild check
./build/smbr --rom "$SMBR_ROM"
```

Without `SMBR_ROM`, `test_run` and `leakcheck` print `skip` and exit 0.
`SMBR_FUZZ=1000000 ./build/fuzz` runs the longer header and suspend fuzz
(the default check uses 2000).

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
