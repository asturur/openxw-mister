# OpenXW on MiSTer

An experimental ARMv7 port of [OpenXW](https://github.com/elyosh/OpenXW)
for [Pinedra Collection](https://github.com/pinedra-collection/collection).
This first build targets the **1994 X-Wing Collector's CD-ROM**. It uses
the software flight renderer and Landru menus at 320 × 200 with output
at 640 × 480. Bring your own game files.

The ARM title builds and passes synthetic input, framebuffer, audio and
installation tests. **Gameplay on MiSTer is unverified.** The 1998 edition
and desktop remaster are outside this first build.
See [installation and controls](port/README.md), [Collection PR #126](https://github.com/pinedra-collection/collection/pull/126)
and [reproduction notes](release/README.md).

## Build

Use Bash, Git, GitHub CLI, tar, shasum and Docker with ARMv7 emulation.

```sh
gh repo clone asturur/openxw-mister
cd openxw-mister
bash scripts/setup.sh
JOBS=6 bash scripts/package.sh
bash scripts/test.sh
```

Setup retrieves [the engine fork](https://github.com/asturur/OpenXW),
Aeron, Landru, iMUSE and SDL3 at [pinned revisions](port/versions.sh)
and verifies the Pinedra 0.5.83 development runtime. It builds the
`pinedra-arm` toolchain image if needed. The compiler runs offline.
Use `bash scripts/setup.sh --snapshot` instead on a fresh checkout to
recover the engine inputs from the [source backup](upstream/README.md).

`build/openxw-mister.tar.gz` holds the Collection title. The shared runtime,
Config and launcher come from Collection. This archive alone does not install
the catalogue entry. For tests on an existing Collection installation, copy
the contents of `build/openxw-mister/` into `/media/fat/pinedra/openxw/`.
With the 1994 files under `/media/fat/games/pinedra/openxw/` and Pinedra
running, use `bash /media/fat/pinedra/openxw/run.sh --check-installation`
to check the data. A local `game-data/` folder is ignored by Git.

## Development

Edit the host in [port/](port/). The engine checkouts stay separate.
The Collection build exports the pinned Git commits before compiling.
Keep [the Collection patch](release/pinedra-collection.patch) in sync with
these files. See [the reproduction notes](release/README.md).

OpenXW, Aeron, Landru and iMUSE are by elyosh and contributors. The port
follows their [GNU GPLv3](LICENSE). Third-party libraries retain their own
licences. No original X-Wing data or Pinedra binaries are distributed here.
