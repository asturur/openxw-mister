# Collection integration

[PR #291](https://github.com/pinedra-collection/collection/pull/291)
tracks the OpenXW 0.2.1 installer and frontend follow-up on
`asturur/collection:codex/openxw-install-recovery`. The unified port
merged in [PR #126](https://github.com/pinedra-collection/collection/pull/126).
The [Collection change](pinedra-collection.patch) applies to
[main at bfe39fd](https://github.com/pinedra-collection/collection/tree/bfe39fd493ebe839e2249425fd51a98a10378117).
The recipe builds only the title. Collection generates the catalogue,
installer rules and launcher entry from `port/port.toml`. Config checks
each installed edition and reads the saved 4:3 height from OpenXW’s YAML
settings. The launcher maps `p_X-Wing|openxw|run`.
The engine source backup stays in this repository.

## Reproduce

Build the standalone package first with `bash scripts/package.sh`.
Use a fresh destination and a host with Docker, Python 3.11 or newer, GNU sha256sum and Git.

```sh
gh repo clone pinedra-collection/collection build/review
git -C build/review switch -c codex/openxw-install-recovery bfe39fd493ebe839e2249425fd51a98a10378117
git -C build/review apply --index "$PWD/release/pinedra-collection.patch"
git -C build/review diff --cached --check
diff -qr -x mister port build/review/ports/openxw
git -C build/review diff --cached --name-only | bash build/review/tools/ci_plan.sh
PND_NO_COLLECTION=1 bash build/review/build.sh "$PWD/build/check" openxw
cmp build/openxw-gl98-mister/openxw build/check/openxw-mister/openxw
```

On Linux run `bash ports/config/tests/run.sh` inside the Collection checkout.
After changes, commit the Collection branch and regenerate the patch from the
backup root with `git -C build/collection diff --binary --full-index bfe39fd493ebe839e2249425fd51a98a10378117 HEAD > release/pinedra-collection.patch`.

## Verification

The 0.2.1 Collection build used runtime 0.5.88 and produced an executable
identical to the standalone build. All 84 Linux host tests passed. In ARM
emulation the installer recovered a 1998 copy stopped after 585 of 2,155
files. The engine rejected the partial copy and accepted the remaining
1,570 files on retry. Adding both DOS editions then passed validation.

With a fixed 60 Hz simulation the DOS rooms uploaded 12 backgrounds per
60 idle ticks. The 1998 room and combat briefing each uploaded 8. The
cursor moved on all 24 movement ticks in each replay. Physical USB
interruption and live input latency still need hardware testing.

## Earlier verification

The standalone build uses runtime 0.5.83. The updated Collection recipe
built with its pinned 0.5.86 runtime, with a 640 × 480 first start for CRTs. The Collection
build used pre-fetched Git repositories and the verified runtime archive.
Config cross-linked for ARM. All 64 Linux host tests passed, including
the installer test for all three editions. In ARM emulation, Config's installer
and innoextract unpacked the 1998 GOG setup, added the 1993 B-Wing folder
and then imported the 1994 game.gog. OpenXW validated the installed editions
after each step. The packaged launcher enabled the FPS overlay variable,
started at 640 × 480 by default and honored a 720 × 540 choice. Config
reset a saved 1440 × 1080 mode to 640 × 480 before relaunch.

Offline ARM tests covered keeping the previous pilot after a short write,
replacing it on a successful save, and leaving settings or exiting the
game with a read-only user folder. Check the exFAT shortcut and on-screen FPS
counter on MiSTer during hardware testing.

Offline ARM captures of both DOS editions matched the previous build byte
for byte in command streams, texture memory and VGA readback at 640 × 480,
960 × 720 and 1440 × 1080. In the 245-frame Proving Grounds test at 960 × 720,
1993 skipped full ordering on 26,573 of 31,347 visible rows and 1994 on
25,464. The median sweep time across three emulated runs dropped from
162 to 78 ms for 1993 and from 164 to 79 ms for 1994 over the whole capture.
Hardware frame rates still need a separate measurement. The timing and
switch tests checked unlocked defaults and preservation of explicit Native timing.

The 2D asset option covers rooms and cockpits. The OpenXW settings panel
always uses nearest sampling. Offline ARM captures check room and settings
texture reuse and cursor movement. Physical mouse latency still needs
verification.
Offline ARM captures exercise live resizing through all six 4:3 sizes
in one flight and changing resolution from a room. MiSTer tests covered 720 × 540 and
1440 × 1080 training flights with the 1993 and 1998 engines and
960 × 720 with 1998. The 1440 × 1080 option remains experimental.
The instrumented build reached 60 new frames/s with VSync in steady 1998
Proving Grounds flight on core 1.6.3. See the [rendering notes](../README.md#rendering)
for test conditions and limits. End-to-end installation through the rebuilt
Collection UI and full campaign play still need hardware testing.
