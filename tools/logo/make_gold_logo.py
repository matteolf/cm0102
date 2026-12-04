#!/usr/bin/env python3
"""Draw the Gold Edition artwork. Usage: make_gold_logo.py <output.png>."""
import math
import sys

from PIL import Image, ImageDraw, ImageFont

WIDTH, HEIGHT = 1200, 620
GOLD = "#e8c572"


def make_logo():
    image = Image.new("RGB", (WIDTH, HEIGHT))
    image.putdata([
        (12 + int(22 * glow), 14 + int(15 * glow), 17 + int(6 * glow))
        for y in range(HEIGHT)
        for x in range(WIDTH)
        for glow in (max(0, 1 - math.hypot((x - 600) / 760, (y - 230) / 460)),)
    ])
    draw = ImageDraw.Draw(image)
    draw.rounded_rectangle((24, 24, 1175, 595), radius=27, outline="#705a35", width=2)
    draw.rounded_rectangle((34, 34, 1165, 585), radius=21, outline="#3d3426", width=2)
    draw.line((600, 68, 600, 218), fill="#705a35", width=2)

    # A pitch seen from above forms the centre of the emblem.
    draw.rounded_rectangle((484, 68, 716, 218), radius=13, outline=GOLD, width=3)
    draw.ellipse((570, 113, 630, 173), outline=GOLD, width=3)
    draw.ellipse((595, 138, 605, 148), fill=GOLD)
    for left, right in ((484, 518), (682, 716)):
        draw.rectangle((left, 107, right, 179), outline=GOLD, width=2)

    def title(label, y, size, face, colour, spacing=0):
        font = ImageFont.truetype(face, size)
        widths = [font.getlength(char) for char in label]
        left = (WIDTH - sum(widths) - spacing * (len(label) - 1)) / 2
        for char, width in zip(label, widths):
            draw.text((left, y), char, anchor="lt", font=font, fill=colour)
            left += width + spacing

    sans = "DejaVuSans-Bold.ttf"
    title("CHAMPIONSHIP MANAGER", 258, 37, sans, "#eee5d4", 5)
    title("01/02", 313, 137, "DejaVuSerif-Bold.ttf", "#f7e5af")
    draw.line((225, 497, 365, 497), fill="#705a35", width=2)
    draw.line((835, 497, 975, 497), fill="#705a35", width=2)
    title("GOLD EDITION", 474, 45, sans, GOLD, 8)
    return image


if __name__ == "__main__":
    if len(sys.argv) != 2:
        raise SystemExit(__doc__)
    make_logo().save(sys.argv[1], optimize=True)
