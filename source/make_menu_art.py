# Menu art: icon = the game's cover, banner = its title logo as a solid sign.
# usage: make_menu_art.py <cover.png> <extracted sprites dir> <out dir>
# (sprites: the decomp's tools/libhm64, titleSprites + dog + player, from your ROM)
import sys, glob
from PIL import Image, ImageEnhance, ImageFilter, ImageChops
cover, spr, out = sys.argv[1:4]
def get(l, n): return Image.open(glob.glob(f'{spr}/**/{l}/textures/{n:03d}.png', recursive=True)[0]).convert('RGBA')
def trim(m): return m.crop(m.getchannel('A').getbbox())
def pre(m, size):                       # resize without dark fringes
    return m.convert('RGBa').resize(size, Image.LANCZOS).convert('RGBA')
c = Image.open(cover).convert('RGB'); h = c.height
c.crop((8, 0, 214, h)).resize((48, 48), Image.LANCZOS).save(out + '/icon.png')
S = 4; W, H = 256 * S, 128 * S
art = Image.new('RGBA', (W, H), (0, 0, 0, 0))
def solid(m, x, y, depth, dx, dy, dark):   # m with a side of `depth` layers behind it
    side = Image.new('RGBA', m.size, dark); side.putalpha(m.getchannel('A'))
    back = ImageEnhance.Brightness(side).enhance(0.6)
    for i in range(depth, 0, -1): art.alpha_composite(back if i > depth - S else side, (x + int(i * dx), y + int(i * dy)))
    art.alpha_composite(m, (x, y))
# ground: the title screen's crop rows, as a rounded slab
g = get('titleSprites', 13); g = pre(g.crop((0, 0, 236, 40)), (236 * S, 34 * S))
m = Image.new('L', g.size, 0); w, hh = g.size
from PIL import ImageDraw
ImageDraw.Draw(m).rounded_rectangle((0, 0, w - 1, hh - 1 ), 14 * S, fill=255)
g.putalpha(ImageChops.multiply(g.getchannel('A'), m))
soil = Image.new('RGBA', g.size, (104, 66, 28, 255)); soil.putalpha(m)
for i in range(7 * S, 0, -1): art.alpha_composite(soil if i > 2 * S else ImageEnhance.Brightness(soil).enhance(1.25), (10 * S, 86 * S + i))
art.alpha_composite(g, (10 * S, 86 * S))
logo = trim(get('titleSprites', 0)); f = 1.06
logo = pre(logo, (int(logo.width * f * S), int(logo.height * f * S)))
sh = Image.new('RGBA', (W, H), (0, 0, 0, 0)); d = ImageDraw.Draw(sh)
d.ellipse((44 * S, 94 * S, 216 * S, 112 * S), fill=(20, 40, 0, 130)); art.alpha_composite(sh.filter(ImageFilter.GaussianBlur(3 * S)))
solid(logo, (W - logo.width) // 2 - 2 * S, 1 * S, 6 * S, 0.9, 0.45, (122, 74, 16, 255))
def stand(m, x, foot, k):
    m = trim(m); m = pre(m, (int(m.width * k * S), int(m.height * k * S)))
    s = Image.new('RGBA', (W, H), (0, 0, 0, 0)); cx = x * S + m.width // 2
    ImageDraw.Draw(s).ellipse((cx - m.width // 2, foot * S - 4 * S, cx + m.width // 2, foot * S + 3 * S), fill=(20, 40, 0, 150))
    art.alpha_composite(s.filter(ImageFilter.GaussianBlur(S))); art.alpha_composite(m, (x * S, foot * S - m.height))
stand(get('player', int(sys.argv[4]) if len(sys.argv) > 4 else 0), 206, 117, 1.2)
r, g_, b_, a_ = get('dog', int(sys.argv[5]) if len(sys.argv) > 5 else 2).split()   # the farm dog's browner coat
stand(Image.merge('RGBA', (r.point(lambda v: min(255, int(v * 1.25))), g_, b_, a_)), 16, 117, 1.25)
pre(art, (256, 128)).save(out + '/banner.png')
