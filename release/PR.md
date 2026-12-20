## Scope

This draft adds Star Wars: X-Wing through [OpenXW](https://github.com/elyosh/OpenXW).
It targets the **1994 Collector's CD-ROM**. Landru and DOS flight produce
320 × 200 indexed frames. Pinedra SDL2 presents them at 640 × 480, handles
input and feeds the stereo mixer. SDL3 is statically linked for internal
engine services with its symbols hidden from SDL2.

The title recipe exports [the fork at f9c98bdc](https://github.com/asturur/OpenXW/tree/f9c98bdc05ca688f3736db24e59bfae4b717dac1)
and its pinned dependencies. Config imports an extracted 1994 CD and
the shared launcher starts the game. The [backup](https://github.com/asturur/openxw-mister)
is separate. No retail files, engine trees or runtime binaries are included.

## Local checks

- Built the title through the top-level recipe with runtime 0.5.83 and cached sources. Cross-linked Config.
- All 21 Linux host tests passed, including a mixed-case install and a missing cockpit file.
- ARMv7 emulation with dummy drivers verified palette expansion, scaling, keyboard edges and mixer consumption.
- Synthetic data checks covered missing files, the 1994 layout and rejection of the 1998 layout.
- Confirmed the source backup reproduces both ARM binaries byte for byte.

## Before review

- [ ] Verify a retail installation and check for additional required files.
- [ ] Test pilot saves, mission flight, controls, sound, HDMI and CRT on a MiSTer with Pinedra.
- [ ] Check Collection launch, exit and relaunch. Assess local artwork and music previews.

This first version omits the desktop settings overlay and the 1998 renderer.
