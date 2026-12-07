"""Render the add-in menu glyph from a four-node network diagram."""
from PIL import Image, ImageDraw

for selected, name in enumerate(("icon.png", "selected.png")):
    bg, ink = ("#103555", "white") if selected else ("white", "#103555")
    im = Image.new("RGB", (92, 64), bg)
    pen = ImageDraw.Draw(im)
    nodes = [(17, 32), (46, 11), (46, 53), (75, 32)]
    for a, b in [(0, 1), (0, 2), (1, 2), (1, 3), (2, 3)]:
        pen.line((nodes[a], nodes[b]), ink, 4)
    for i, (x, y) in enumerate(nodes):
        pen.ellipse((x-9, y-9, x+9, y+9), "#ffa834" if i==3 else "#17b4ab", ink, 3)
    im.save(name)
