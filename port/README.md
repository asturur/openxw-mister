# Star Wars X-Wing on MiSTer

One OpenXW launcher runs the 1993 floppy edition with B-Wing, the 1994
Collector's CD-ROM and the 1998 Windows edition. Install any combination
from your own game files. This port includes no game data.

## Installation

In `pinedra/install/` create a folder for each edition you want to add.
Use copies of the game files because **Install game files** moves matching
files out of the staging area. Keep the year folders separate.

| Folder | Contents |
| --- | --- |
| `1993/` | Complete B-Wing installation with RESOURCE, CP, MISSION, XID files, fonts and VGA.PAC |
| `1994/` | GOG game.gog (89,526,528 bytes) or extracted CD files with RESOURCE, CP, MISSION, CLASSIC, fonts, XID files and VGA.PAC |
| `1998/` | IVFiles, X-Wing Data and XWINGCD from the installed game |

Select **Star Wars X-Wing → Install game files** in Collection. For a manual
installation, place the same year folders under `games/pinedra/openxw/`.
Keep pilots and settings in the shared `user/` folder there. Check detected
editions with `bash /media/fat/pinedra/openxw/run.sh --check-installation`.

## Controls and graphics

**Select/Back** or **F11** opens settings. Use L1/R1 or Tab for pages.
Esc or Select saves and closes. Start pauses flight. On **Pad** choose the
axes, inversion and dead zones, then scroll past Restore pad defaults to
rebind actions. Pitch inversion applies only in flight.

* **Game → Flight engine** cycles through installed editions. A selected
  mission retains its edition until the next mission selection.
* **Game → Flight renderer** saves Classic or Modern for all editions.
  **Video** also offers this setting. Tab toggles temporarily during flight.
* **Video → Flight renderer → Modern** unlocks six independent switches
  for cockpit smoothing, exhaust halos, weapon lighting, hull highlights,
  star halos and the hyperspace tunnel. They start off and save across
  all three editions. Classic bypasses them and keeps your choices.
  In 1998, estimated nozzle positions can leave some exhaust halos offset.
* **Classic** renders the original 320 × 200 DOS or 640 × 480 Windows scene.
  **Modern** draws 3D geometry at 960 × 720 using Pinedra fixed-function GL.
  Both use the edition's cockpit artwork and a fixed 960 × 720 display.
  DOS Modern retains the cockpit and uploads instrument changes in small
  patches. It keeps the original visibility pass and some VGA geometry.
  Small seams can occur. Desktop shader effects are unavailable.
* The 1998 engine defaults to unlocked flight timing. DOS defaults to
  native timing. For smoother DOS flight, choose the edition first, then
  **Game → Flight update rate → Unlocked** before selecting a mission.
  A DOS installation supplies adaptive AdLib music. Some floppy
  sound effects are missing. External MIDI is currently unavailable.

## Build and verification

From Collection run `PND_NO_COLLECTION=1 bash build.sh /tmp/xw-work openxw`.
The title goes in `/tmp/xw-work/openxw-mister/`. Config and the launcher
supply discovery and the single shortcut. The recipe exports the
[engine fork](https://github.com/asturur/OpenXW), Aeron, Landru, iMUSE and
SDL 3.4.0 at the commits in [versions.sh](versions.sh). The ARM build runs
offline. SDL3 supplies internal services with its symbols hidden from
the runtime SDL2 library. The port sends stereo audio at 48 kHz.

The [port repository](https://github.com/asturur/openxw-mister/tree/codex/openxw-gl98)
contains the standalone package, source backup, capture tests and board
measurements. The standalone install uses a separate openxw-gl98 folder.
