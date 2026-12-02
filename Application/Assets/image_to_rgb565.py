#!/usr/bin/env python3
"""
Convert an image into an 800x480 RGB565 C header for an STM32 framebuffer.

Usage:
    python image_to_rgb565.py "road_background.jpg"

Optional:
    python image_to_rgb565.py "road_background.jpg" --output road_background.h
    python image_to_rgb565.py "road_background.jpg" --width 800 --height 480

Requires:
    python -m pip install pillow
"""

import argparse
from pathlib import Path
from PIL import Image


def rgb888_to_rgb565(r, g, b):
    """Convert 8-bit RGB channels to a 16-bit RGB565 value."""
    return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)


def main():
    parser = argparse.ArgumentParser(
        description="Convert an image to an STM32 RGB565 C header."
    )
    parser.add_argument("image", help="Input image file (PNG, JPG, BMP, etc.)")
    parser.add_argument(
        "--output",
        default="road_background.h",
        help="Output C header filename (default: road_background.h)",
    )
    parser.add_argument("--width", type=int, default=800)
    parser.add_argument("--height", type=int, default=480)
    args = parser.parse_args()

    source = Path(args.image)
    output = Path(args.output)

    if not source.is_file():
        raise SystemExit(f"Input image not found: {source}")

    if args.width <= 0 or args.height <= 0:
        raise SystemExit("Width and height must be positive.")

    # Cover the full display while preserving the image aspect ratio.
    image = Image.open(source).convert("RGB")
    src_w, src_h = image.size
    scale = max(args.width / src_w, args.height / src_h)
    resized_w = max(args.width, round(src_w * scale))
    resized_h = max(args.height, round(src_h * scale))
    image = image.resize((resized_w, resized_h), Image.Resampling.LANCZOS)

    # Center-crop to the exact display dimensions.
    left = (resized_w - args.width) // 2
    top = (resized_h - args.height) // 2
    image = image.crop((left, top, left + args.width, top + args.height))

    pixels = [rgb888_to_rgb565(r, g, b) for r, g, b in image.getdata()]

    # Use a guarded header and a const array stored in program flash.
    guard = "ROAD_BACKGROUND_H"
    lines = [
        f"#ifndef {guard}",
        f"#define {guard}",
        "",
        "#include <stdint.h>",
        "",
        f"#define ROAD_BACKGROUND_WIDTH  {args.width}U",
        f"#define ROAD_BACKGROUND_HEIGHT {args.height}U",
        "",
        f"static const uint16_t road_background[{args.width * args.height}] =",
        "{",
    ]

    values_per_line = 12
    for start in range(0, len(pixels), values_per_line):
        chunk = pixels[start:start + values_per_line]
        lines.append("    " + ", ".join(f"0x{value:04X}" for value in chunk) + ",")

    lines += [
        "};",
        "",
        f"#endif /* {guard} */",
        "",
    ]

    output.write_text("\n".join(lines), encoding="ascii")

    print("Conversion successful.")
    print(f"Input:      {source} ({src_w}x{src_h})")
    print(f"Output:     {output.resolve()}")
    print(f"Dimensions: {args.width}x{args.height}")
    print(f"Pixels:     {len(pixels):,}")
    print(f"Raw size:   {len(pixels) * 2:,} bytes (RGB565)")
    print("Color:      RGB565")


if __name__ == "__main__":
    main()
