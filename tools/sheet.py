"""sheet.py OUTDIR - put cubetest's 130x130 .rgb frames side by side (2x) into OUTDIR/sheet.png"""
import os
import sys
from PIL import Image

out = sys.argv[1]
names = ["cube%d" % i for i in range(8)] + ["card4k", "card64k"]
scale, gap, cols = 2, 6, 5
w = 130 * scale
rows = (len(names) + cols - 1) // cols
sheet = Image.new("RGB", (cols * (w + gap) + gap, rows * (w + gap) + gap), (255, 255, 255))
for i, n in enumerate(names):
    img = Image.frombytes("RGB", (130, 130), open(os.path.join(out, n + ".rgb"), "rb").read())
    img = img.resize((w, w), Image.NEAREST)
    sheet.paste(img, (gap + (i % cols) * (w + gap), gap + (i // cols) * (w + gap)))
sheet.save(os.path.join(out, "sheet.png"))
print("wrote", os.path.join(out, "sheet.png"))
