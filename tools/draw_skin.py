"""Regenerate the native MPC page backgrounds. Requires Pillow and DejaVu Sans."""
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

ASSETS = Path(__file__).resolve().parents[1] / "plugin" / "assets"
FONT = "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"
HEADING = ImageFont.truetype(FONT, 19)
LEFT = (23, 343, 663, 983)
TOP = (45, 196, 346, 497)


def panel(draw, row, column, accent):
    x, y = LEFT[column], TOP[row]
    draw.rounded_rectangle((x, y, x + 277, y + 106), radius=12,
                           fill="#19282d", outline="#354b51", width=2)
    draw.rounded_rectangle((x + 14, y + 2, x + 57, y + 5),
                           radius=2, fill=accent)


def page(draw, sections, accent):
    for row, title, count in sections:
        draw.text((23, TOP[row] - 31), title, font=HEADING, fill=accent)
        for column in range(count):
            panel(draw, row, column, accent)


def main():
    ASSETS.mkdir(exist_ok=True)
    profiles = {
        "midi": ("#9eb1c1", [(0, "MIDI OUTPUT", 4), (1, "PLAYBACK", 4)]),
        "export": ("#76dec8", [(0, "EXPORT TO MPC PATTERN — STOP FIRST", 4)]),
        "pattern-a": ("#76dec8", [(0, "STEPS 1–4", 4), (1, "STEPS 5–8", 4), (2, "ROUTING AND LOOP", 4)]),
        "pattern-b": ("#f0bb80", [(0, "STEPS 1–4", 4), (1, "STEPS 5–8", 4), (2, "ROUTING AND LOOP", 4)]),
    }
    for name, (accent, sections) in profiles.items():
        image = Image.new("RGB", (1280, 628), "#10191d")
        page(ImageDraw.Draw(image), sections, accent)
        if name=="export":
            d=ImageDraw.Draw(image)
            d.text((25,210),"1. Choose A/B and bars. STOP transport. Switch Save Pattern ON.",font=HEADING,fill="#d0e7e2")
            d.text((25,250),"2. Wait for Saved. Switch OFF before another export.",font=HEADING,fill="#d0e7e2")
            d.text((25,290),"3. Browser > same drive > Jerzy Exports > Load into an empty track.",font=HEADING,fill="#d0e7e2")
        image.save(ASSETS / f"{name}.png", optimize=True)


if __name__ == "__main__":
    main()
