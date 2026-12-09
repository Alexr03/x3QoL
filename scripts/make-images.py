# make-images.py X3BRAND_PY: draws the README's pictures into docs/.
#   docs/x3qol-menu.png   the menu, laid out as menu.cpp's paint() draws it, in Segoe UI
#   docs/x3qol-title.png  the banner, and docs/x3qol-cover.png the 16:9 cover with the menu as its
#                         picture, both by the x3-brand skill's x3brand.py (its path is the argument)
# Needs Pillow. Run again after changing the menu's rows or colours: ROWS below is the menu as it
# ships (label, value, whether the value is "on").
import os, subprocess, sys
from PIL import Image, ImageDraw, ImageFont

TAGLINE = 'The small things, fixed'
VERSION = '0.1.0'
ROWS = [
    ('No vignette (aiming, speed)', 'OFF', False),
    ('Radio station keys', 'ON', True),
    ('Fitness lasts longer', "‹ 1x (the game's own) ›", True),
    ('Go to the waypoint (Enter)', '›', True),
    ('Quiet partner', 'OFF', False),
    ('No forced braking', 'OFF', False),
    ('Weapons for both', 'OFF', False),
    ('Registration fees', "‹ the game's own ›", True),
    ('Money chooser step', "‹ $1 (the game's own) ›", True),
    ('First person', 'OFF', False),
    ('Nap until (Enter)', '‹ Morning 07:00 ›', True),
]
docs = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), 'docs')
BACK, ACCENT, TEXT, DIM = (8, 10, 14), (0, 140, 255), (235, 240, 248), (130, 142, 160)

# --- the menu, at twice its size on a 1080-line screen ---
S = 2
WIDTH, HEADER, ROW, FOOTER = 460, 46, 34, 30
win = os.path.join(os.environ['WINDIR'], 'Fonts')
row_font = ImageFont.truetype(os.path.join(win, 'seguisb.ttf'), 17 * S)
head_font = ImageFont.truetype(os.path.join(win, 'segoeuiz.ttf'), 22 * S)
height = HEADER + len(ROWS) * ROW + FOOTER
menu = Image.new('RGB', (WIDTH * S, height * S), BACK)
d = ImageDraw.Draw(menu)
px = lambda v: v * S
d.rectangle([0, 0, px(4) - 1, px(height)], fill=ACCENT)
d.rectangle([px(4), px(HEADER) - px(2), px(WIDTH), px(HEADER) - 1], fill=ACCENT)
def middle(text, font, top, bottom, left=None, right=None, fill=TEXT):
    box = d.textbbox((0, 0), text, font=font)
    y = (top + bottom) / 2 - (box[1] + box[3]) / 2
    d.text((left if left is not None else right - box[2], y), text, font=font, fill=fill)
middle('x3QoL', head_font, 0, px(HEADER - 2), left=px(18), fill=ACCENT)
middle(VERSION, row_font, 0, px(HEADER - 2), right=px(WIDTH - 14), fill=DIM)
for i, (label, value, on) in enumerate(ROWS):
    top, bottom = px(HEADER + i * ROW), px(HEADER + (i + 1) * ROW)
    if i == 0:
        d.rectangle([px(4), top, px(WIDTH), bottom - 1], fill=ACCENT)
    middle(label, row_font, top, bottom, left=px(18), fill=(0, 0, 0) if i == 0 else TEXT)
    middle(value, row_font, top, bottom, right=px(WIDTH - 14), fill=(0, 0, 0) if i == 0 else ACCENT if on else DIM)
middle('↑↓ move    ←→ change    Enter do    END close', row_font, px(height - FOOTER), px(height), left=px(18), fill=DIM)
menu_png = os.path.join(docs, 'x3qol-menu.png')
menu.save(menu_png)

brand = [sys.executable, sys.argv[1]]
subprocess.check_call(brand + ['title', 'x3QoL', TAGLINE, os.path.join(docs, 'x3qol-title.png')])
# The cover: the menu as a panel on the black, clear of the slanted edge (its blue left edge
# stretched into a wedge when the cover command padded it).
import tempfile
card = Image.new('RGB', (1700, 1440), BACK)
k = min(1180 / menu.width, 1240 / menu.height)
small = menu.resize((round(menu.width * k), round(menu.height * k)), Image.LANCZOS)
x, y = 400 + (1240 - small.width) // 2, (1440 - small.height) // 2
ImageDraw.Draw(card).rectangle([x - 4, y - 4, x + small.width + 3, y + small.height + 3], fill=ACCENT)
card.paste(small, (x, y))
card_png = os.path.join(tempfile.gettempdir(), 'x3qol-cover-card.png')
card.save(card_png)
subprocess.check_call(brand + ['cover', 'x3QoL', TAGLINE, os.path.join(docs, 'x3qol-cover.png'), '--image', card_png])
print('wrote', docs)
