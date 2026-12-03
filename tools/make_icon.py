#!/usr/bin/env python3
"""Home-screen icon built from the game's own title art, zoomed in (few characters, big stacked FNAF / WORLD logo)
so it stays readable at 57 px. Writes art/icon_1024.png and ios/resources/Icon*.png (iPhone 57/114, iPad 72/144)."""
from PIL import Image
S = 1024
L = lambda h: Image.open(f'extracted/images/{h:05d}.png').convert('RGBA')
bg, title, glow, chars = L(4573), L(4597), L(4570), L(4571)
px = chars.load()          # erase the little mask logo in the corner of the art (feathered edge)
for yy in range(338, 480):
    for xx in range(622, 725):
        r_, g_, b_, a_ = px[xx, yy]; f = 0.0 if xx >= 631 else (631 - xx) / 9.0
        px[xx, yy] = (r_, g_, b_, int(a_ * f))
cv = Image.new('RGBA', (S, S), (0, 0, 0, 255))
k = S / 480.0; w = int(800 * k); cv.alpha_composite(bg.resize((w, S), Image.LANCZOS), (-(w - S) // 2, 0))
g = glow.resize((int(695 * 1.6), int(676 * 1.6)), Image.LANCZOS); cv.alpha_composite(g, ((S - g.width) // 2, S // 2 - g.height // 2 + 120))
sc = 3.8; ch = chars.resize((int(725 * sc), int(480 * sc)), Image.LANCZOS); cv.alpha_composite(ch, (-748, -520))   # matches the reference crop
fnaf, world = title.crop((8, 0, 238, 98)), title.crop((239, 0, 538, 98))
ts = 2.8
for part, cx, y in ((fnaf, 384, 618), (world, 445, 640)):
    p = part.resize((int(part.width * ts), int(part.height * ts)), Image.LANCZOS); cv.alpha_composite(p, (cx - p.width // 2, y))
icon = cv.convert('RGB'); icon.save('art/icon_1024.png')
for name, px_ in (('Icon.png', 57), ('Icon@2x.png', 114), ('Icon-72.png', 72), ('Icon-72@2x.png', 144)):
    icon.resize((px_, px_), Image.LANCZOS).save(f'ios/resources/{name}')
print('ok')
