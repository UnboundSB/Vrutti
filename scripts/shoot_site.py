"""Slices the long picture of the site into the pieces that are read one by one.

    python scripts/shoot_site.py <picture> <slice-height>

The pieces are for a reader that looks at one picture at a time. Read ONE
piece into the prompt, and only one in the whole session: a session that
takes many pictures at once stalls and has to be started again.
"""

import sys

from PIL import Image

source = sys.argv[1] if len(sys.argv) > 1 else "site.png"
piece = int(sys.argv[2]) if len(sys.argv) > 2 else 1400

image = Image.open(source)
width, height = image.size
print(f"{source}: {width}x{height}")

index = 0
top = 0
while top < height:
    bottom = min(top + piece, height)
    crop = image.crop((0, top, width, bottom))
    name = f"{source[:-4]}_{index:02d}.png"
    crop.save(name)
    print(f"  {name}  {top}..{bottom}")
    index += 1
    top = bottom
