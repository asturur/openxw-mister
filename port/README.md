# 1994 Collection recipe

For the unified **1993, 1994 and 1998** release, see the [OpenXW installation and controls](../README.md#installation).

This initial port targets the **1994 Collector's CD-ROM**. It uses
[OpenXW](https://github.com/elyosh/OpenXW)'s original-resolution software
flight renderer, Landru menus and iMUSE with FM synthesis. Pinedra SDL2
displays the 320 × 200 indexed picture at 640 × 480 and handles keyboard,
mouse, player-one gamepad and 48 kHz stereo output.

## Installation

Use Config's **Install game files** with the extracted 1994 CD folder under
`pinedra/install/`. Include the complete `RESOURCE`, `CP`, `MISSION` and
`CLASSIC` directories, `TINY.FNT`, `MICRO.FNT`, `VGA.PAC` and the XID files.
Keep the directories together. You can also put your complete extracted
installation in `games/pinedra/openxw/` yourself. Settings and pilots go
under `user/` there. The engine can also probe a manually installed
`game.gog` image. Disc image support needs verification.

Use a keyboard and mouse for menus and pilot names. During flight the default
pad mapping uses the left stick for yaw and pitch, right stick for roll,
A or RT to fire, X for the next target, Y for the nearest fighter and Start
to pause. P pauses on the keyboard. Alt+F4 exits. Pass `--skip-intro` to
skip the intro or `--check-installation` to check the files without opening a window.

## Build and status

From the Collection root run `PND_NO_COLLECTION=1 bash build.sh /tmp/xw-work openxw`.
The title goes in `/tmp/xw-work/openxw-mister/`. Config and the launcher need
the accompanying changes for discovery. The recipe exports the
[engine fork](https://github.com/asturur/OpenXW), Aeron, Landru, iMUSE and
SDL 3.4.0 at the commits in [versions.sh](versions.sh). The ARM build runs
offline. SDL3 supplies internal services such as filesystem access and audio
streams. Its symbols stay private to the executable. The small shared library
`libxw_io.so` uses the Collection runtime's SDL2 for device access.

The ARM dummy-driver test (`--self-test`) covers indexed presentation,
keyboard edges and the audio callback. The 1998 renderer, desktop settings
overlay, catalogue art and music previews are outside this first version.
Retail startup, pilot saves, flight, pad mapping, audio quality and HDMI/CRT
output still need testing on MiSTer. No LucasArts data is included.

OpenXW, Aeron, Landru, iMUSE and the linked port code are GPLv3.
The package includes the SDL3, libyaml and Nuked OPL3 notices.
