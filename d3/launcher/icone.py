"""Icone proprio do port, em vidro (nada do jogo): cristal com chifres sobre uma placa translucida. python3 icone.py disgaea3.ico"""
import sys, io, math
import cairocffi as cairo
from PIL import Image, ImageFilter
N = 1024
def layer():
    s = cairo.ImageSurface(cairo.FORMAT_ARGB32, N, N); return s, cairo.Context(s)
def pil(s):
    b = io.BytesIO(); s.write_to_png(b); return Image.open(io.BytesIO(b.getvalue())).convert('RGBA')
def rr(c, x, y, w, h, r):
    c.new_sub_path(); c.arc(x + w - r, y + r, r, -math.pi / 2, 0); c.arc(x + w - r, y + h - r, r, 0, math.pi / 2); c.arc(x + r, y + h - r, r, math.pi / 2, math.pi); c.arc(x + r, y + r, r, math.pi, 1.5 * math.pi); c.close_path()
def lin(c, y0, y1, *stops, x0=0, x1=0):
    g = cairo.LinearGradient(x0, y0, x1, y1)
    for t, *k in stops: g.add_color_stop_rgba(t, *k)
    c.set_source(g)
def poly(c, *p):
    c.move_to(*p[0]); [c.line_to(*q) for q in p[1:]]; c.close_path()
def horns(c):
    for m in (1, -1):
        X = lambda x: 512 + m * x
        c.move_to(X(92), 330); c.curve_to(X(150), 300, X(214), 262, X(226), 118); c.curve_to(X(330), 236, X(330), 398, X(196), 470); c.curve_to(X(150), 492, X(96), 440, X(92), 330); c.close_path()

s, c = layer(); rr(c, 20, 20, 984, 984, 236); lin(c, 20, 1004, (0, 1, .42, .70, 1), (.5, .62, .22, .86, 1), (1, .16, .08, .42, 1), x0=120, x1=900); c.fill(); base = pil(s)
s, c = layer(); rr(c, 20, 20, 984, 984, 236); c.clip()                                    # manchas de luz
for x, y, r, k in ((250, 230, 420, (1, .75, .88, .75)), (850, 330, 380, (.45, .55, 1, .6)), (700, 930, 460, (1, .25, .62, .55))):
    g = cairo.RadialGradient(x, y, 0, x, y, r); g.add_color_stop_rgba(0, *k); g.add_color_stop_rgba(1, *k[:3], 0); c.set_source(g); c.paint()
base = Image.alpha_composite(base, pil(s))
s, c = layer(); horns(c); poly(c, (512, 300), (712, 530), (512, 872), (312, 530)); c.set_source_rgba(.10, .02, .22, .75); c.fill()       # sombra
base = Image.alpha_composite(base, Image.composite(pil(s).filter(ImageFilter.GaussianBlur(34)), Image.new('RGBA', (N, N)), base.getchannel('A')))
s, c = layer()
horns(c); lin(c, 110, 480, (0, 1, 1, 1, 1), (1, .93, .84, 1, .92)); c.fill()
T, R, B, L, M = (512, 292), (716, 520), (512, 880), (308, 520), (512, 560)                # cristal facetado
for f, k0, k1 in (((T, L, M), (1, .96, .72, 1), (1, .80, .30, 1)), ((T, R, M), (1, .88, .45, 1), (1, .62, .22, 1)), ((L, M, B), (1, .70, .26, 1), (.98, .38, .30, 1)), ((R, M, B), (.98, .48, .28, 1), (.80, .16, .38, 1))):
    poly(c, *f); lin(c, 292, 880, (0, *k0), (1, *k1)); c.fill_preserve(); c.set_line_width(2); c.stroke()
poly(c, T, R, B, L); c.set_line_join(cairo.LINE_JOIN_ROUND); c.set_line_width(20); c.set_source_rgba(1, 1, 1, .96); c.stroke()
poly(c, (478, 380), (380, 508), (470, 530)); c.set_source_rgba(1, 1, 1, .55); c.fill()
base = Image.alpha_composite(base, pil(s))
s, c = layer(); rr(c, 20, 20, 984, 984, 236); c.clip(); c.save(); c.translate(512, 90); c.scale(1, .52); c.arc(0, 0, 720, 0, 2 * math.pi); c.restore()      # brilho do vidro
lin(c, 20, 470, (0, 1, 1, 1, .42), (1, 1, 1, 1, .04)); c.fill(); c.reset_clip()
rr(c, 32, 32, 960, 960, 226); lin(c, 20, 1004, (0, 1, 1, 1, .95), (.5, 1, 1, 1, .25), (1, 1, 1, 1, .5)); c.set_line_width(22); c.stroke()
base = Image.alpha_composite(base, pil(s))
base.resize((256, 256), Image.LANCZOS).save(sys.argv[1], sizes=[(k, k) for k in (16, 20, 24, 32, 40, 48, 64, 128, 256)])
if len(sys.argv) > 2:
    o = Image.new('RGB', (620, 280), (60, 64, 74)); x = 10
    for k in (256, 128, 64, 48, 32, 16): i = base.resize((k, k), Image.LANCZOS); o.paste(i, (x, 12), i); x += k + 12
    o.save(sys.argv[2])
