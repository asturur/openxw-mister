"""Compare two 960x720 Pinedra model captures of the same training frame."""
import sys
from pathlib import Path

# Instrument interiors in the forward X-wing view. Include dark labels with
# diagonal strokes that the checkerboard filter used to mistake for shading.
FIELDS = {
    "training display": (390, 455, 575, 606),
    "eject": (286, 440, 348, 459),
    "power": (618, 505, 686, 528),
    "throttle and SPD": (391, 659, 565, 673),
    "speed": (520, 631, 572, 675),
    "range": (635, 600, 683, 625),
    "clock": (627, 627, 681, 665),
    "messages": (0, 684, 960, 720),
}


def read(path):
    # The model writes two pixels per word, low pixel first. Ignore the
    # framebuffer address, which can change between runs.
    pixels = bytearray()
    with Path(path).open() as stream:
        for line in stream:
            pixels.extend(int(line.split()[1], 16).to_bytes(8, "little"))
    if len(pixels) != 960 * 720 * 4:
        raise SystemExit(f"Unexpected capture size in {path}")
    return pixels


def main():
    if len(sys.argv) != 3:
        raise SystemExit("Pass the unfiltered and smoothed expect.txt paths")
    original, smooth = map(read, sys.argv[1:])
    if original == smooth:
        raise SystemExit("Smoothing did not change the cockpit")
    for field, (left, top, right, bottom) in FIELDS.items():
        for y in range(top, bottom):
            a, b = 4 * (960 * y + left), 4 * (960 * y + right)
            if original[a:b] != smooth[a:b]:
                raise SystemExit(f"Smoothing altered {field} at row {y}")
    print("Cockpit shading changed and all instrument text regions match")


if __name__ == "__main__":
    main()
