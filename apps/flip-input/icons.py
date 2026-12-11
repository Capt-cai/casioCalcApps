"""Draw the add-in's two calculator launcher icons."""
import sys

from PIL import Image, ImageDraw

for path, background, ink in (
    (sys.argv[1], "#ffffff", "#122638"),
    (sys.argv[2], "#122638", "#f9d784"),
):
    image = Image.new("RGB", (92, 64), background)
    draw = ImageDraw.Draw(image)
    draw.rectangle((24, 10, 67, 53), outline=ink, width=3)
    for y in (22, 41):
        draw.line((14, y, 24, y), fill=ink, width=3)
    draw.line((67, 22, 77, 22), fill=ink, width=3)
    draw.line((24, 35, 34, 41, 24, 47), fill=ink, width=2)
    draw.text((45, 30), "FF", fill=ink, anchor="mm")
    image.save(path)
