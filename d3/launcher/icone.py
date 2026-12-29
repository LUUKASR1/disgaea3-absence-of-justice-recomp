"""Icone proprio do port, desenhado aqui (nada do jogo): o 3 vermelho e dourado com chifres e asas de demonio diante da lua do Submundo.
python3 icone.py disgaea3.ico [previa.png]   (so Pillow)"""
import math, sys
from PIL import Image, ImageChops, ImageDraw, ImageFilter
N = 2048
def bez(p, n=40):                                 # p: ponto inicial e trechos cubicos (c1, c2, fim) ou retas (fim,)
    o = [p[0]]
    for t in p[1:]:
        a = o[-1]
        if len(t) == 1: o.append(t[0]); continue
        for i in range(1, n + 1): u = i / n; v = 1 - u; o.append(tuple(v**3 * a[k] + 3 * v * v * u * t[0][k] + 3 * v * u * u * t[1][k] + u**3 * t[2][k] for k in (0, 1)))
    return o
def forma(*ps):
    m = Image.new('L', (N, N)); d = ImageDraw.Draw(m)
    for p in ps: d.polygon([(x * 2, y * 2) for x, y in p], fill=255)
    return m
def engorda(m, r):
    m = m.resize((N // 4, N // 4), Image.LANCZOS); k = max(1, round(r / 4)); q = m
    for _ in range(k): q = q.filter(ImageFilter.MaxFilter(3))
    return q.filter(ImageFilter.GaussianBlur(1.2)).resize((N, N), Image.BICUBIC).point(lambda v: max(0, min(255, (v - 96) * 4)))
def grad(*c):
    g = Image.new('RGB', (1, 256))
    for y in range(256):
        t = y / 255; i = max([k for k in range(len(c)) if c[k][0] <= t] or [0]); a, b = c[i], c[min(i + 1, len(c) - 1)]; f = (t - a[0]) / (b[0] - a[0]) if b[0] > a[0] and t > a[0] else 0
        g.putpixel((0, y), tuple(round(a[1][k] + (b[1][k] - a[1][k]) * f) for k in range(3)))
    return g.resize((N, N), Image.BICUBIC)
def poe(im, m, cor): im.paste(cor, (0, 0), m)
def espelha(p): return [(1024 - x, y) for x, y in p]
# o 3: laminas em cima e embaixo, como uma foice
TRES = bez([(262, 330), ((300, 196), (440, 150), (560, 158)), ((730, 170), (792, 270), (762, 372)), ((742, 440), (690, 484), (628, 508)), ((734, 530), (806, 612), (790, 728)),
            ((770, 878), (610, 950), (446, 926)), ((330, 908), (246, 838), (226, 726)), ((352, 670),), ((372, 758), (424, 806), (500, 806)), ((590, 804), (640, 752), (634, 684)),
            ((628, 606), (556, 572), (414, 584)), ((540, 470),), ((590, 432), (616, 392), (606, 348)), ((592, 286), (516, 268), (452, 292)), ((410, 308), (384, 336), (376, 372))])
CHIFRE = bez([(398, 214), ((300, 214), (214, 150), (212, 26)), ((262, 100), (350, 118), (470, 132))])
ASA = bez([(330, 420), ((240, 300), (130, 250), (18, 262)), ((70, 320), (84, 372), (66, 440)), ((112, 432), (150, 452), (164, 512)), ((206, 484), (250, 494), (276, 540)), ((300, 520), (330, 500), (360, 500))])
def desenha(pequeno):                              # 0 inteiro, 1 sem asas, 2 so chifres e o 3
    placa = Image.new('L', (N, N)); ImageDraw.Draw(placa).rounded_rectangle((24, 24, N - 24, N - 24), 430, fill=255)
    im = Image.new('RGBA', (N, N)); poe(im, placa, grad((0, (58, 30, 104)), (.55, (30, 16, 62)), (1, (12, 8, 30))))
    if pequeno < 2:
        lua = Image.new('L', (N, N))
        ImageDraw.Draw(lua).ellipse((330, 250, 1718, 1638), fill=255)
        halo = lua.filter(ImageFilter.GaussianBlur(110)).point(lambda v: v * 6 // 10); poe(im, ImageChops.multiply(halo, placa), (214, 96, 190)); poe(im, lua, grad((0, (255, 226, 236)), (.5, (246, 160, 190)), (1, (190, 92, 160))))
    if not pequeno:
        c = Image.new('L', (N, N)); d = ImageDraw.Draw(c)
        for x, y, r in ((560, 520, 90), (1400, 620, 120), (1330, 1330, 80), (610, 1290, 110), (930, 380, 60)): d.ellipse((x - r, y - r, x + r, y + r), fill=70)
        poe(im, c.filter(ImageFilter.GaussianBlur(10)), (206, 104, 150))
        asas = forma(ASA, espelha(ASA)); poe(im, ImageChops.multiply(engorda(asas, 22), placa), (214, 60, 92)); poe(im, asas, grad((.0, (60, 20, 60)), (.3, (44, 14, 50)), (1, (16, 6, 26))))
    f = forma(TRES); chif = forma(CHIFRE, espelha(CHIFRE)); tudo = ImageChops.lighter(f, chif); b = 60 if pequeno else 44
    sombra = engorda(tudo, b + 26); poe(im, ImageChops.multiply(sombra.filter(ImageFilter.GaussianBlur(18)), placa), (16, 6, 24)); poe(im, ImageChops.multiply(engorda(tudo, b + 10), placa), (26, 8, 26))
    poe(im, engorda(chif, b // 3), (240, 190, 90)); poe(im, chif, grad((0, (250, 236, 214)), (.12, (150, 40, 60)), (.3, (52, 12, 34))))
    poe(im, engorda(f, b - 6), grad((.05, (255, 238, 160)), (.4, (232, 172, 62)), (.75, (190, 112, 34)), (1, (255, 216, 120)))); poe(im, engorda(f, 8), (92, 10, 22)); poe(im, f, grad((.12, (255, 104, 88)), (.45, (226, 28, 44)), (.95, (140, 6, 30))))
    if not pequeno:
        luz = ImageChops.subtract(f, ImageChops.offset(f, 16, 20)).filter(ImageFilter.GaussianBlur(5)); poe(im, ImageChops.multiply(luz, f).point(lambda v: v * 7 // 10), (255, 214, 200))
    if pequeno < 2: ImageDraw.Draw(im).rounded_rectangle((34, 34, N - 34, N - 34), 420, outline=(232, 180, 84, 255), width=44 if pequeno else 26)
    im.putalpha(placa); return im
G, P, M = desenha(0), desenha(1), desenha(2); T = (16, 20, 24, 32, 40, 48, 64, 128, 256); I = [(M if k <= 24 else P if k <= 40 else G).resize((k, k), Image.LANCZOS) for k in T]
I = [i.filter(ImageFilter.UnsharpMask(.6, 60, 0)) if i.width <= 48 else i for i in I]; I[-1].save(sys.argv[1], sizes=[(k, k) for k in T], append_images=I[:-1])
if len(sys.argv) > 2:
    o = Image.new('RGB', (1120, 560)); o.paste((32, 32, 36), (0, 0, 1120, 280)); o.paste((236, 236, 240), (0, 280, 1120, 560))
    for y in (10, 290):
        x = 10
        for k in (256, 48, 32, 16): i = I[T.index(k)]; o.paste(i, (x, y), i); x += k + 14
        for k in (48, 32, 16): i = I[T.index(k)].resize((k * (192 // k), k * (192 // k)), 0); o.paste(i, (x, y), i); x += i.width + 10
    o.save(sys.argv[2])
