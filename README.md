# OpenXW on MiSTer

An experimental ARMv7 port of [OpenXW](https://github.com/elyosh/OpenXW)
for [Pinedra Collection](https://github.com/pinedra-collection/collection).
Launch **OpenXW** once and use **F11 → Game → Flight engine** to choose
1993, 1994 or 1998. All three engines use the same pilots, controls and settings.
Bring your own game files. Each edition works on its own.

## Build

Use Bash, Git, GitHub CLI, tar, shasum and Docker with ARMv7 emulation.

```sh
gh repo clone asturur/openxw-mister
cd openxw-mister
bash scripts/setup.sh
JOBS=6 bash scripts/package.sh
```

Setup retrieves [the engine fork](https://github.com/asturur/OpenXW),
Aeron, Landru, iMUSE and SDL3 at [pinned revisions](port/versions.sh)
and verifies the Pinedra 0.5.83 development runtime. It builds the
`pinedra-arm` toolchain image if needed. The compiler runs offline.
Use `bash scripts/setup.sh --snapshot` instead on a fresh checkout to
recover the engine inputs from the [source backup](upstream/README.md).

## Installation

The default build creates `build/openxw-gl98-mister.tar.gz`. On an existing
Pinedra Collection installation, copy the contents of the unpacked title
folder to `/media/fat/pinedra/openxw-gl98/`. Copy `shortcuts/openxw-gl98.txt`
to `/media/fat/pinedra/cores.d/` and `shortcuts/OpenXW.mgl` to
`/media/fat/_Pinedra Collection/`. When upgrading, move the two old dated
shortcuts out of the Collection folder and replace the old registration file.

Install any combination of editions under `/media/fat/games/pinedra/openxw-gl98/`.
The default game framebuffer is 960 × 720.

| Flight engine | Artwork and flight | Extracted files |
| --- | --- | --- |
| 1993 | Original VGA cockpit, flat-shaded ships | B-Wing installation in `1993/` |
| 1994 | VGA cockpit, Gouraud shading and CD speech | GOG disc image in `1994/game.gog` or full extracted CD under `1994/` |
| 1998 | 640 × 480 cockpit and textured 3D | `IVFiles`, `X-Wing Data` and `XWINGCD` at the root or together under `1998/` |

Run `bash /media/fat/pinedra/openxw-gl98/run.sh --check-installation` to
list detected installations. A standalone floppy installation also works
at the root. The DOS frontend and AdLib music use the CD when installed. Otherwise
they use the floppy adapter when the 1993 data is available.
Music in flight requires the 1993 or 1994 edition, even with the 1998 engine.
Some floppy sound effects are missing because the banks differ.

All engines use `user/` under the game data folder. Back up `user/` and
`user93/` before upgrading. Copy any unique pilots you want to keep from
`user93/` without overwriting existing names. The launcher leaves the old
folder alone. Use the same flight engine to resume a saved mission or replay.

### Settings and controls

You need a keyboard to register your first pilot. A pad covers the common
flight controls. Keep the keyboard handy for extra commands.

Press **F11** or **Select/Back** to open settings. **Esc** also works in
ordinary menus and live flight. Dialogs, text entry and the recorder keep
their own Esc behavior. **Start** pauses and resumes flight with the
default mapping. It leaves settings alone.

Choose an installed edition under **Game → Flight engine**. Choose **Renderer**
and **Output resolution** under **Video**. Modern draws 3D at the selected
resolution. Classic scales the original scene to the same output.

The 4:3 choices are 640 × 480, 720 × 540, 800 × 600, 960 × 720 (default),
1280 × 960 and 1440 × 1080 (experimental). Close settings to apply a new size
immediately, including during a mission. The game framebuffer size is
independent of HDMI timing. With aspect preservation, 720 × 540 scales exactly 2× to a
1440 × 1080 picture on a 1920 × 1080 screen, leaving 240 pixels on each
side. This port keeps the flight view and cockpit at 4:3.
If a display cannot show a mode, remove the `output_height` entry under
`pinedra` in `user/config.yaml` to restore the default.

| Flight engine | Classic | Modern (default) | Cockpit artwork |
| --- | --- | --- | --- |
| 1993 Floppy | 320 × 200 | Selected output | 1993 |
| 1994 CD | 320 × 200 | Selected output | 1994 |
| 1998 Windows | 640 × 480 | Selected output | 1998 |

* **Flight engine** applies at the next mission selection. A mission
  already selected keeps its engine and clock. **Flight update rate**
  defaults to Unlocked and stays the same when you switch editions.
* **Renderer** applies when you close settings and saves one preference
  across editions. Classic shows the active edition's native resolution.
  Press **Tab** during flight to toggle temporarily
  without changing the saved preference. In settings, Tab changes pages.
* **Menus and cutscenes** takes effect on the next launch. **In-flight
  menus** follows that choice by default and can be set independently.
* **Tab** or **L1/R1** changes pages. Use arrows, D-pad or mouse to navigate.
  Page Up/Down and the wheel scroll. **Esc**, **Select** or **Save and
  return** saves to `user/config.yaml` and resumes the game.
* On **Pad**, set the stick axes, inversion and dead zones. Scroll down
  past **Restore pad defaults** for the action list. Choose an action with
  **Enter/A**, release the button, then press the desired control. Confirm
  to move a binding from another action. **Delete/X** clears the selected
  action. **Keys** works similarly for keyboard shortcuts. Menu navigation
  stays available when flight commands change. Invert pitch affects
  flight only. The stick-driven menu pointer follows the stick direction.
* **C** records and **V** opens the flight recorder. **Esc** in the recorder
  returns to the cockpit. **Game → Exit game** asks for confirmation.

The [Collection recipe](port/README.md) in
[PR #126](https://github.com/pinedra-collection/collection/pull/126)
uses `games/pinedra/openxw/` with year folders. It also accepts the 1998
GOG Windows setup and 1994 `game.gog` directly. Its installer moves files
from staging. Use copies. See [reproduction notes](release/README.md).
The earlier DOS-only build remains available with `bash scripts/package.sh dos`
and `bash scripts/test.sh`.

### Rendering

Fresh installs use **Modern** with all seven effects enabled, including
**Cool** lasers. OpenXW picks 1998 when installed, then 1994 or 1993.
Existing profiles keep their settings. Open **Select/Back or F11 → Video**
to adjust the effects. Close settings with **Select** or **Esc** to save.
Your choices apply to 1993, 1994 and 1998.
Switching to Classic bypasses these effects and keeps the choices for next time.

| Effect | What changes in Modern |
| --- | --- |
| Cockpit smoothing | Blends low-contrast checkerboard shading on cockpit art. Instrument updates remain separate. |
| Exhaust halos | Adds a soft glow to visible engine nozzles. |
| Weapon lighting | Nearby lasers, ion shots, warheads and explosions cast colored light on hulls. |
| Hull highlights | Adds highlights that move as a ship turns relative to the sun and camera. |
| Star halos | Adds a faint glow around selected bright stars. |
| Hyperspace tunnel | Draws a moving blue tunnel during jumps. |
| Lasers | Normal keeps the original shots. Cool adds white cores and tapered red, green or blue ion trails. Weapon lighting is independent. |

Lighting is calculated at triangle vertices. DOS exhaust follows the
original engine materials. In 1998 the port estimates nozzle positions
from the ship model, so some glows can be offset.

**Video → 3D mipmaps** applies to Modern 1998 flight. Fast (default)
samples the nearest mip level for distant surfaces. Smooth blends adjacent
levels. Pinedra follows the system setting. The selection applies on close
and is independent of 2D filtering and output resolution.

Modern on MiSTer uses Pinedra fixed-function GL. The cockpit, instruments
and menus retain the source artwork. Desktop shader effects, HDR, MSAA
and temporal upscaling are unavailable.

**Video → Filter on 2D assets** uses bilinear scaling for the 320 × 200
DOS and 640 × 480 Windows rooms and cockpits. It defaults to On and reads
the earlier menu filter preference if present. Turn it off for nearest
sampling. Modern keeps the 3D geometry separate. Classic upscales the
combined flight image, so the filter also affects the world in that mode.
OpenXW Settings and the pointers always use nearest sampling.

Pinedra draws the pointer as a separate textured quad. The port skips
unchanged interactive frames and wakes early on SDL input. Interactive
rooms and Settings request swap interval zero so the display can use
the latest completed frame. The interval returns to one outside the UI.
Pinedra's own frame rate and VSync overrides still apply. The pointer
shares presentation with the image below it. There is no independent
cursor plane in this SDL backend.

* **1993 and 1994** share the DOS renderer. Classic presents its indexed
  320 × 200 image. Modern reprojects the original mesh vertices in eye
  space before VGA rounding. It uses OpenXW Modern's layout code and
  polygon triangulation and draws the resulting triangles at the selected output size.
  The ARM handles the cockpit mask, markings and sprites. Empty rows
  skip object ordering. On rows with a single visible face at a time,
  a shared edge closes one face and opens its neighbour. Clipping,
  overlapping objects, trench cover and rows with more than 64 events
  use the original ordering algorithm. Only active meshes need face lists.
  GPU hulls skip DOS pixel fills and Gouraud
  shading. The port retains their span parameters for Classic switches and
  screenshot readback. Unsupported faces still use VGA rasterization.
  Small seams can occur where the two resolutions meet.

  Modern caches the DOS panel by viewport and palette. VGA writes to text,
  radar blips, sprites and restored backgrounds flag 16 × 4 patches for
  upload. Adjacent patches are merged. Stars, lasers, brackets and fallback
  spans draw separately in batches. Dense overlays use a transparent VGA
  texture to bound the number of submitted triangles. Smoothing requires
  a repeating 4 × 3 checkerboard to preserve diagonal font strokes.
* **1998** uses Aeron's Direct3D execute-buffer interpreter. Modern scales
  projected positions before rasterization and renders color and depth at
  the selected size. Classic uses 640 × 480. Pinedra draws the textured triangles
  with depth, alpha testing and blending.

The 1998 port retains the cockpit and its aperture for the current
view. The remaster's glyph, fill, sprite and radar events plus the original
restore and throttle writes identify the instrument regions to refresh.
The game already checks speed changes before printing its digits.
Small separate textures avoid a full driver-side texture copy after a
sub-image write. Changing the view or exhausting the bounded region list
rebuilds the base. The 1998 cockpit uses instrument events to avoid scanning for differences.
With the filter on, instrument uploads include neighboring pixels and
the GPU clips the extra border when drawing. With it off, the base and
patch textures share a nearest-neighbor sampling offset at 1.5× scale.
Instrument edges align to whole output pixels at every supported scale.

All editions start with Unlocked timing on a fresh profile. **Native**
waits for four 4.237 ms ticks in 1993, four 4 ms ticks in 1994 or eight
4 ms ticks in 1998. The 1993 interval is slightly longer than one refresh
at 60 Hz. If an earlier profile saved Native, select **Game → Flight
update rate → Unlocked** once before choosing a mission. Changing the
renderer or edition preserves the selected timing.
The 1998 renderer records stars as the game plots
them on the cleared back buffer and submits a batch of one-pixel GL points.
Other CPU writes still take the full DirectDraw upload path.

In 1998 Modern, the sky pass replaces a redundant clear and the scene
draws directly into the game window. The port retains the draw commands
for repeated frames and reconstructs the DirectDraw texture on demand for
readback, copies and overlays.

### Resolution measurements

These MiSTer Proving Grounds runs used Modern, unlocked timing, audio on
and all six optional effects off. Each range covers three consecutive
three-second samples of fresh frames after the first startup sample.
At 1440 × 1080 the GPU fills 2.25 times as many pixels as at 960 × 720.
Keep 960 × 720 for more headroom at 60 Hz.

| Game framebuffer | 1993, VSync off | 1998, VSync off | 1998, VSync on |
| --- | ---: | ---: | ---: |
| 720 × 540 | 112.9–136.2 | 100.3–104.5 | 58.6–59.9 |
| 960 × 720 | — | 92.1–97.0 | — |
| 1440 × 1080 | 54.6–59.6 | 50.5–54.4 | 32.2–43.6 |

A hardware screenshot was taken during the 1440 × 1080 VSync run, which
may have affected timing. These short runs do not cover heavy missions.

### Earlier performance measurements

On MiSTer core 1.6.3, the 1998 Proving Grounds with unlocked timing, cockpit
and 48 kHz audio reached about 49 new frames/s uncapped before these changes,
61–62 with the clear deferred and 94.8–99.1 with direct rendering. With
VSync enabled, seven consecutive three-second samples each measured 60.0 new
frames/s and zero reported stream underruns. These short steady-flight tests
exclude startup and do not predict performance in heavier missions or DOS.

With the retained DOS cockpit and all six effects enabled, three final
three-second samples in 960 × 720 Proving Grounds flight measured the
following rates on MiSTer with unlocked timing, VSync off and audio on.
The earlier DOS counter measured presentations including repeats. The new
counter counts only fresh DOS sweeps. The Windows path counts new 3D
submissions. Ranges cover short runs and vary with the scene.

| Flight engine | Previous presentations/s | New frames/s |
| --- | ---: | ---: |
| 1993 | 84.2–86.9 | 122.6–125.4 |
| 1994 | 86.0–87.3 | 126.8–128.9 |
| 1998 | 90.7–91.6 | 95.1–96.2 |

The DOS cockpit submitted about 65–72 pixels of texture updates per
presentation in these samples. The previous overlay sent 64,000 pixels.
This measures what the game submitted to GL. The driver may copy more
data internally. The 1998 rendering path serves as a control.

Short 640 × 480 Proving Grounds tests used core 1.6.3 and driver 0.5.81.
In steady flight the native build submitted 29–30 new 3D frames per second.
Unlocked timing reached 51–52 with the full starfield upload. Drawing
the stars as points reached 60 with VSync, or about 90 with PND_VSYNC=0.
These rates count frames with new 3D submissions, excluding loading.
Flight requests VSync. For a one-run throughput test, set
`PND_VSYNC=0` after sourcing Pinedra settings and enable `XW_STATS=1`
and `PND_STATS=45` before starting the game.

The first training mission was entered directly with a temporary pilot.
Normal registration was checked separately. Campaigns, other ships,
saves and longer sessions need more testing. Aeron logs some unrecognized
Direct3D state tokens. Texture handles can retain GPU memory until shutdown.

The desktop remaster shader pipeline, external CD music and MT32-pi output
are outside this build. For future MT32-pi work the iMUSE backend
interface exposes channel events and Roland instrument data. The physical
transport and audio return still need to be established.

### Audio timing

The dual-edition build runs the iMUSE output bus and SDL device at 48 kHz
stereo. Digital effects still consume 22,050 source frames per second.
The NEON renderer combines the original SB16 filter with fractional
rate conversion. It skips silent blocks after the filter tail decays.
When the filter is disabled the held waveform has one extra 44.1 kHz
sample of delay. AdLib uses the first nine channels of the OPL emulator.
At 48 kHz it interpolates just the two outputs the game uses. A constant
divisor avoids software division on Cortex-A9. Other rates use the original
resampler. FM4 retains both banks. The standalone 1994 package is unchanged.

Run `bash scripts/test-audio48.sh` after setup to test synthetic stereo
samples, input consumption, silence, queue wrap and nine-channel OPL
output against the original chip at 48 and 44.1 kHz. This needs no game data.

For on-board profiling, configure the GL build with `-DXW_DIAGNOSTIC=ON`
and run with `XW_STATS=1`. The reference build also sets
`-DXW_REFERENCE_AUDIO=ON`. In diagnostics only, `XW_NO_OUTPUT=1` leaves
the device paused while the game's audio events continue. The wave time
is included in the render time. Add advance, render and callback to get
the measured CPU milliseconds per second across the three threads.

| Proving Grounds, VSync off | Original audio | 48 kHz audio |
| --- | ---: | ---: |
| 1998 | 113 ms/s | 47 ms/s |
| 1993 with AdLib | 367 ms/s | 274 ms/s |

These flight measurements predate the stereo resampler change. Each value
averages five three-second samples after startup and the first flight interval.
The mixer reported zero stream underruns in the optimized tests. SDL
occasionally reported another MrAudio writer during startup.
These counters measure the game and mixer, excluding downstream device work.

A standalone DE10-Nano test of the stereo resampler used three runs of
three seconds each at 48 kHz with synthetic AdLib notes. With three voices,
synthesis fell from 139 to 127 ms/s of CPU time. With nine voices it fell
from 221 to 206 ms/s. All stereo samples matched. These results cover only
the synthesizer. OpenXW renders the music on the `xw-imuse` worker and SDL
consumes the queued audio on a separate thread. Pinedra's `PND_AUDIO_CORE`
setting applies to the SDL thread.

### Offline capture

Use Python 3 and a local Pinedra GPU checkout with its model and driver
(tested with 0.5.81 and production link headers from runtime 0.5.83).
Place each game under `game-data/1993`, `game-data/1994` or `game-data/1998`,
or set `XW_DATA` to an absolute path for one edition. The capture harness
checks the packaged binary, then runs a separate ARM executable with an
emulated device, read-only data and a temporary pilot.

```sh
export PINEDRA_DRIVER=/absolute/path/to/pinedra-gpu/driver
bash scripts/capture-gl98.sh switch
bash scripts/capture-gl98.sh timing
bash scripts/capture-gl98.sh shortcuts
bash scripts/capture-gl98.sh pointer
bash scripts/capture-gl98.sh filter
bash scripts/capture-gl98.sh nearest
bash scripts/capture-gl98.sh settings
bash scripts/capture-gl98.sh pilot
bash scripts/capture-gl98.sh savefail
bash scripts/capture-gl98.sh pad
bash scripts/capture-gl98.sh bindings
bash scripts/capture-gl98.sh axes
bash scripts/capture-gl98.sh renderer
bash scripts/capture-gl98.sh resolution
bash scripts/capture-gl98.sh roomsize
XW_HEIGHT=540 bash scripts/capture-gl98.sh flight
XW_HEIGHT=1080 XW_MODE=320 bash scripts/capture-gl98.sh flight
XW_HEIGHT=720 bash scripts/capture-gl98.sh lasers
bash scripts/capture-gl98.sh effectsmenu
bash scripts/capture-gl98.sh effects
XW_MODE=320 bash scripts/capture-gl98.sh effects
XW_MODE=1994 bash scripts/capture-gl98.sh effects
# Force the jump phase in a training capture to inspect the tunnel.
XW_TEST_TUNNEL=1 XW_FX_TEST=32 bash scripts/capture-gl98.sh flight
XW_RETAIN_TEST=repeat XW_FRAME=4 bash scripts/capture-gl98.sh flight
XW_RETAIN_TEST=copy XW_FRAME=4 bash scripts/capture-gl98.sh flight
XW_MODE=1994 bash scripts/capture-gl98.sh flight
XW_MODE=1994 bash scripts/capture-gl98.sh toggle
XW_MODE=320 bash scripts/capture-gl98.sh classic
XW_MODE=320 bash scripts/capture-gl98.sh menu
XW_MODE=320 bash scripts/capture-gl98.sh flight
XW_MODE=320 bash scripts/capture-gl98.sh replay
XW_MODE=640 bash scripts/capture-gl98.sh replay
bash scripts/capture-gl98.sh menu
XW_THROTTLE_TEST=1 XW_FRAME=152 bash scripts/capture-gl98.sh flight
```

Compare cockpit smoothing in the fixed training view. Repeat with
`XW_MODE=1994` and `build/glshot94`, or `XW_MODE=640` and `build/glshot`.

```sh
XW_MODE=320 XW_FX_TEST=0 bash scripts/capture-gl98.sh flight
cp build/glshot93/expect.txt build/unsmoothed.txt
XW_MODE=320 XW_FX_TEST=1 bash scripts/capture-gl98.sh flight
python3 scripts/check-cockpit.py build/unsmoothed.txt build/glshot93/expect.txt
```

For DOS, set `XW_DOS_READBACK=1` to write the reconstructed indexed frame
to `vga.bin` next to the PNG. Compare that file byte for byte with another
capture at the same tick using both `XW_DOS_READBACK=1` and
`XW_DOS_REFERENCE=1` to enable the full software sweep. To compare only
the visibility changes, set `XW_DOS_ORDERED=1` instead of the reference
flag. Compare `ring.txt`, `mem.txt` and `vga.bin` between runs. The DOS
visibility log reports sky, simple and ordered row counts and total
sweep time. The release build prints it with `XW_STATS=1`. Set
`XW_DOS_DENSE=1` to exercise the dense overlay fallback. These options
apply only to the capture build.

Check 1998 speed, clock and center-display updates against a full redraw.
The two PNGs should match exactly. Use frame 700 to check the stopped ship.

```sh
XW_THROTTLE_TEST=1 XW_FRAME=380 bash scripts/capture-gl98.sh flight
cp build/glshot/result.png build/patches.png
XW_FULL_COCKPIT=1 XW_THROTTLE_TEST=1 XW_FRAME=380 bash scripts/capture-gl98.sh flight
cmp build/patches.png build/glshot/result.png
```

The pointer test moves through a room, opens settings, moves across two
rows and clicks Video. It checks texture reuse and verifies that the room
stops drawing behind the panel. The screenshot shows the final cursor position.

The filter and nearest tests save the 2D asset preference, reopen Video and
capture the same room tick with filtering on and off, respectively. Use
`XW_MODE=320` or `XW_MODE=1994` for DOS rooms. Set `XW_ASSET_FILTER=0` on a flight
capture for unfiltered cockpit art. The pointer capture should produce
the same image with either filter setting.

The switch test needs at least two edition folders. With all three it
flies 1998 → 1993 → 1994 → 1998 in one process and checks that the active
mission stays pinned until exit. The test runner bypasses the pilot picker
and debrief. The bindings test moves a gamepad button and checks the
saved profile. The settings and pad captures show the menu pages.

The model writes the selected frame to `result.png` in `build/glmenu`,
`build/glshot` or `build/glreplay` (add `93` or `94` for DOS).
The axes test flips pitch through the Pad page and checks the sign of both
flight and menu input. The renderer test saves Classic and verifies that a
temporary Tab toggle survives an unrelated save without changing that
preference. Compare the repeat and copy PNGs with a normal frame 4 capture
to check retained commands and texture reconstruction.
The toggle test switches to Classic and back during live flight.
The replay test sends C, V and Esc via SDL. It checks that the recorder
opened and that control returned to the pilot in the same flight.
The capture build checks the updated cockpit against the complete CPU
image on every frame. The throttle test also checks that the speed digits
changed. To verify the starfield, run the same 1998 flight capture with
`XW_REFERENCE_SKY=1` and compare the PNGs. Direct training uses a fixed
backdrop seed for this comparison. The reference capture uploads the full
sky. The harness rejects blank output, unsupported Pinedra calls,
dropped vertices and bin overflow. Keep captures local as they contain
game artwork.

## Development

Edit the host in [port/](port/). The engine checkouts stay separate.
The Collection build exports the pinned Git commits before compiling.
Keep [the Collection patch](release/pinedra-collection.patch) in sync with
these files. See [the reproduction notes](release/README.md).

OpenXW, Aeron, Landru and iMUSE are by elyosh and contributors. The port
follows their [GNU GPLv3](LICENSE). Third-party libraries retain their own
licences. No original X-Wing data or Pinedra binaries are distributed here.
