#!/usr/bin/env python3
"""Sanity-check a frame saved with `engine3d --capture`.

Fails if the image is missing, has the wrong size, or is (almost) a single
color, which is what a window that rendered nothing looks like.

Usage: check_capture.py frame.ppm [min_distinct_colors]
"""

import sys


def main() -> int:
    path = sys.argv[1]
    min_colors = int(sys.argv[2]) if len(sys.argv) > 2 else 8

    with open(path, "rb") as f:
        data = f.read()

    # Binary PPM header: "P6\n<width> <height>\n255\n"
    parts = data.split(b"\n", 3)
    if len(parts) < 4 or parts[0] != b"P6":
        print(f"{path}: not a binary PPM")
        return 1
    width, height = map(int, parts[1].split())
    pixels = parts[3]
    expected = width * height * 3
    if len(pixels) != expected:
        print(f"{path}: {len(pixels)} bytes of pixels, expected {expected}")
        return 1

    colors = {pixels[i : i + 3] for i in range(0, expected, 3)}
    print(f"{path}: {width}x{height}, {len(colors)} distinct colors")
    if len(colors) < min_colors:
        print(f"FAIL: fewer than {min_colors} colors - nothing was drawn")
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
