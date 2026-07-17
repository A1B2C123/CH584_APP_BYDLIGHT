#!/usr/bin/env python3
"""
Assemble an OTA image by prefixing a fixed-size zero-filled region.

Usage:
    python make_ota_image.py <input_bin_tmp> <output_bin> [--prefix-size 0x4000]

The output layout matches the previous dd-based flow:
    output[0:prefix_size]      = 0x00
    output[prefix_size:...]    = input_bin_tmp contents
"""

import argparse
import os
import sys


def assemble_ota_image(input_path: str, output_path: str, prefix_size: int) -> None:
    if prefix_size < 0:
        raise ValueError("prefix_size must be non-negative")
    if not os.path.isfile(input_path):
        raise FileNotFoundError(f"input file not found: {input_path}")

    with open(input_path, "rb") as src:
        payload = src.read()

    with open(output_path, "wb") as dst:
        dst.write(b"\x00" * prefix_size)
        dst.write(payload)


def main() -> int:
    parser = argparse.ArgumentParser(
        description="Create OTA image by prefixing zero bytes before a raw firmware image."
    )
    parser.add_argument("input_bin_tmp", help="raw firmware image (.bin.tmp)")
    parser.add_argument("output_bin", help="OTA image output path (.bin)")
    parser.add_argument(
        "--prefix-size",
        default="0x4000",
        help="zero prefix size in bytes, supports decimal or 0x-prefixed hex (default: 0x4000)",
    )
    args = parser.parse_args()

    try:
        prefix_size = int(args.prefix_size, 0)
        assemble_ota_image(args.input_bin_tmp, args.output_bin, prefix_size)
    except Exception as exc:
        print(f"ERROR: {exc}", file=sys.stderr)
        return 1

    return 0


if __name__ == "__main__":
    sys.exit(main())
