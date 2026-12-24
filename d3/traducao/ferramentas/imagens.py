"""Desenha em portugues os textos que no jogo sao imagens e grava ptbr_imagens.d3i, so com as diferencas para o disco.
Uso: python3 imagens.py <pasta Data do disco> <saida.d3i> [pasta para conferir]
Os arquivos tambem podem vir um a um, como na atualizacao americana: "<ANM>|<BG>" no lugar da pasta.
Precisa de Pillow, numpy e opencv. As fontes livres ficam em ../fontes."""
import sys, os, struct, zlib, re
import numpy as np, cv2
from PIL import Image, ImageDraw, ImageFont
AQUI = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, AQUI + '/..')
from nis import nispack_ler
def fonte(n, p, t): return ImageFont.truetype(f'{AQUI}/../fontes/{n}-latin-{p}-normal.woff', t)
DATA, SAIDA = sys.argv[1], sys.argv[2]; SOLTOS = dict(zip(('ANM.dat', 'BG.dat'), DATA.split('|'))) if '|' in DATA else {}
VER = sys.argv[3] if len(sys.argv) > 3 else None

T = {}; k = None
for l in open(AQUI + '/../pt/imagens.txt', encoding='utf8').read().split('\n'):
    if l.startswith('#') or not l: continue
    m = re.fullmatch(r'\[(\w+)\]', l)
    if m and (m[1].isdigit() or m[1] in ('quadrinhos', 'titulos', 'votos')): k = m[1]; T[k] = []; continue
    m = re.match(r'(\d+)>(.*)', l)
    T[k].append((int(m[1]) if m else None, m[2] if m else l))

class Pac:                                                   # um arquivo do disco e a copia que recebe as mudancas
    def __init__(s, nome):
        s.nome = nome; s.a = np.fromfile(SOLTOS.get(nome) or f'{DATA}/{nome}', np.uint8); s.b = s.a.copy(); s.e = {n: (o, t) for n, o, t, _ in nispack_ler(s.a.tobytes())}
class Anim:
    def __init__(s, pac, arq, ident):
        o, t = pac.e[arq]; n = int.from_bytes(pac.b[o:o + 4].tobytes(), 'big'); p = o + 16
        for _ in range(n):
            z, i = struct.unpack('>IH', pac.b[p:p + 6].tobytes())
            if i == ident: break
            p += z
        s.b = pac.b[p:p + z]; s.ler()
    def ler(s):
        g = lambda f, p: struct.unpack(f, s.b[p:p + struct.calcsize(f)].tobytes()); s.o = o = g('>9I', 24)
        s.pal = [g('>IHH', p) for p in range(o[3], o[4] - 7, 8)]; s.tex = [g('>IHHHH', p) for p in range(o[4], o[5] - 11, 12)]
        s.reg = [g('>8H', p) for p in range(o[5], o[6] - 15, 16)]; s.pos = [g('>8h', p) for p in range(o[6], o[7] - 15, 16)]
    def cores(s, i): a = s.pal[i][0]; return s.b[a:a + 1024].reshape(256, 4)
    def folha(s, i): a, w, h, _, _ = s.tex[i]; return s.b[a:a + w * h].reshape(h, w)
    def recorte(s, i): r = s.reg[i]; return s.folha(r[0])[r[5]:r[5] + r[7], r[4]:r[4] + r[6]]

def indexar(rgba, cores):
    """cor da paleta mais proxima, comparada sobre preto e sobre branco"""
    def pm(c): c = c.astype(np.float32); a = c[..., 3:] / 255; return np.concatenate([c[..., :3] * a, c[..., :3] * a + 255 * (1 - a)], -1)
    u, inv = np.unique(rgba.reshape(-1, 4), axis=0, return_inverse=True); P = pm(cores); q = pm(u); out = np.empty(len(u), np.uint8)
    for i in range(0, len(u), 4096): out[i:i + 4096] = ((q[i:i + 4096, None] - P[None]) ** 2).sum(2).argmin(1)
    return out[inv.reshape(-1)].reshape(rgba.shape[:2])

def mascara(txt, f, contorno=0.0, larg=1.0, esp=0):
    """texto como cobertura 0..1, desenhado em 4x"""
    f4 = f.font_variant(size=f.size * 4); d = ImageDraw.Draw(Image.new('L', (8, 8))); w = int(sum(f4.getlength(c) for c in txt) if esp else f4.getlength(txt)) + esp * 4 * len(txt) + 160
    im = Image.new('L', (w, f.size * 8), 0); d = ImageDraw.Draw(im); x = 80; sw = int(round(contorno * 4))
    if esp:
        for c in txt: d.text((x, f.size * 6), c, font=f4, fill=255, anchor='ls', stroke_width=sw); x += f4.getlength(c) + esp * 4
    else: d.text((x, f.size * 6), txt, font=f4, fill=255, anchor='ls', stroke_width=sw)
    a = np.asarray(im); c = np.flatnonzero(a.any(0)); a = a[:, max(0, c[0] - 8):c[-1] + 9]
    return cv2.resize(a, (max(1, round(a.shape[1] / 4 * larg)), f.size * 2), interpolation=cv2.INTER_AREA).astype(np.float32) / 255   # linha de base em 1.5*size

def narracao(txt, h, tam, maxw):
    m = mascara(txt, fonte('marcellus', 400, tam), 0.55); larg = min(1.0, (maxw - 16) / m.shape[1])
    if larg < 1: m = mascara(txt, fonte('marcellus', 400, tam), 0.55, larg)
    w = (m.shape[1] + 16 + 7) // 8 * 8; c = np.zeros((h, w), np.float32); x = (w - m.shape[1]) // 2
    base = round(h * 0.75); y = base - round(tam * 1.5); ys = max(0, y); c[ys:min(h, y + m.shape[0]), x:x + m.shape[1]] = m[ys - y:min(h, y + m.shape[0]) - y]
    g = np.clip(cv2.GaussianBlur(cv2.dilate(c, np.ones((3, 3))), (0, 0), 2.6) * 1.35, 0, 1)
    c[[0, -1]] = 0; g[[0, -1]] = 0; g[[1, -2]] *= .5                          # nada encosta no recorte vizinho
    a = c + (1 - c) * g; L = np.where(a > 0, (1 - c) * g / np.maximum(a, 1e-6), 1)
    return np.dstack([L * 255] * 3 + [a * 255]).round().astype(np.uint8)

LINGUA = '_en' if os.path.exists(f'{DATA}/ANM_en.dat') else ''                  # o disco americano so tem um idioma: ANM.dat e BG.dat
anm, bg = Pac(f'ANM{LINGUA}.dat'), Pac(f'BG{LINGUA}.dat')
prova = {}
MAXW = 1184
for ident, arq in ((8201, '0102'), (8202, '0202'), (8203, '0302'), (8204, '0402'), (8205, '0502'), (8206, '0602'), (8208, '0802'), (8209, '0902'), (8210, '1002'), (8211, '1200')):
    A = Anim(anm, f'anm{arq}.dat', ident); L = T[str(ident)]; n = 0; W = {}; img = {}
    for i, t in L: n = i or n + 1; img[n] = t
    alt = A.reg[1][7]; tam = 44 if alt == 56 else 51
    esperado = {8203: 13, 8209: 38}.get(ident, len(A.reg) - 1); assert len(img) == esperado, (ident, len(img), esperado)
    for t in {A.reg[i][0] for i in img}: A.folha(t)[:] = indexar(np.array([[[255, 255, 255, 0]]], np.uint8), A.cores(A.reg[1][1]))[0, 0]
    pinta = {i: narracao(t, alt, tam, MAXW) for i, t in img.items()}
    for i, p in pinta.items(): W[i] = p.shape[1]
    if ident == 8203: W[5] = W[11] = max(W[5], W[11])                        # as duas linhas dividem a mesma posicao na tela
    poss = {i: i for i in img}
    if ident == 8203: poss.update({11: 5, 12: 11, 13: 12})
    for i, p in pinta.items():
        w = W[i]; q = np.zeros((alt, w, 4), np.uint8); q[..., :3] = 255; x = (w - p.shape[1]) // 2; q[:, x:x + p.shape[1]] = p
        r = list(A.reg[i]); assert r[4] == 0 and r[7] == alt; A.folha(r[0])[r[5]:r[5] + alt, :w] = indexar(q, A.cores(r[1]))
        r[6] = w; a = A.o[5] + i * 16; A.b[a:a + 16] = np.frombuffer(struct.pack('>8H', *r), np.uint8)
        v = list(A.pos[poss[i]]); assert v[3] == alt // 2, (ident, i, v); v[2] = w // 2; a = A.o[6] + poss[i] * 16; A.b[a:a + 16] = np.frombuffer(struct.pack('>8h', *v), np.uint8)
    A.ler(); prova[ident] = A
    larg = [i for i in img if W[i] >= MAXW - 8]
    if larg: print(ident, 'espremidas', larg)

# ---- quadrinhos: apaga as letras de dentro do balao e escreve no mesmo lugar
A = Anim(anm, 'anm0101.dat', 8000)
FINAS = {9, 10, 21, 22, 28, 37, 1, 55, 56}
for i, t in T['quadrinhos']:
    r = A.reg[i]; pal = A.cores(r[1]); S = A.recorte(i); rgba = pal[S].astype(int)
    if t.strip('.') == '': continue
    escuro = ((rgba[..., :3].max(2) < 150) & (rgba[..., 3] > 60)).astype(np.uint8); claro = ((rgba[..., :3].min(2) > 200) & (rgba[..., 3] > 200)).astype(np.uint8)
    if i in (57, 58, 59): continue
    n, lab, st, _ = cv2.connectedComponentsWithStats(escuro, connectivity=8)
    fora = cv2.dilate((rgba[..., 3] < 40).astype(np.uint8), np.ones((5, 5)))
    borda = {b for b in np.unique(lab[fora > 0]) if b} | {b for b in range(1, n) if st[b][0] == 0 or st[b][1] == 0 or st[b][0] + st[b][2] >= S.shape[1] or st[b][1] + st[b][3] >= S.shape[0]}
    if i in (55, 56): borda = {b for b in range(1, n) if st[b][2] > 200}
    if i == 1: borda = set()
    letras = np.isin(lab, [b for b in range(1, n) if b not in borda]); ys, xs = np.nonzero(letras); cx, cy = (xs.min() + xs.max()) / 2, (ys.min() + ys.max()) / 2
    bra = int(np.bincount(S[claro > 0]).argmax()); S[cv2.dilate(letras.astype(np.uint8), np.ones((5, 5))) > 0] = bra
    livre = pal[S].astype(int); livre = ((livre[..., :3].min(2) > 200) & (livre[..., 3] > 200)).astype(np.uint8); livre = cv2.erode(cv2.copyMakeBorder(livre, 1, 1, 1, 1, cv2.BORDER_CONSTANT, value=0), np.ones((9, 9)))[1:-1, 1:-1]
    if i == 1: cx, cy = 128, 20
    lin = t.split('|'); achou = False
    for tam in range(60, 11, -1):
        f = fonte('gothic-a1', 600 if i in FINAS else 900, tam); ms = [mascara(x, f) for x in lin]; pas = round(tam * 1.02); H = pas * (len(lin) - 1); W0 = max(m.shape[1] for m in ms)
        if tam > (46 if i in (17, 32, 48) else 30 if i not in FINAS else 21): continue
        for dy in (0, -4, 4, -8, 8, -12, 12, -18, 18):
            for dx in (0, -4, 4, -8, 8, -14, 14, -20, 20):
                C = np.zeros(S.shape, np.float32); ok = True
                for j, m in enumerate(ms):
                    x = round(cx + dx - m.shape[1] / 2); y = round(cy + dy - H / 2 + j * pas + tam * .36 - tam * 1.5)
                    yy = np.flatnonzero(m.any(1)); a, b = yy[0], yy[-1] + 1
                    if x < 0 or x + m.shape[1] > S.shape[1] or y + a < 0 or y + b > S.shape[0]: ok = False; break
                    C[y + a:y + b, x:x + m.shape[1]] = np.maximum(C[y + a:y + b, x:x + m.shape[1]], m[a:b])
                if ok and not (livre[C > .1] == 0).any(): achou = True; break
            if achou: break
        if achou: break
    if not achou: print('nao coube', i, t); continue
    m = C > 0; S[m] = indexar(np.dstack([(1 - C) * 255] * 3 + [np.full(C.shape, 255.)]).round().astype(np.uint8), pal)[m]
    if tam < 15: print('quadrinho', i, t, 'tamanho', tam)
for i, t in T['quadrinhos']:
    if i == 59:
        r = A.reg[i]; pal = A.cores(r[1]); S = A.recorte(i); m = mascara(t, fonte('gothic-a1', 900, 30)); C = np.zeros(S.shape, np.float32); y = 27 - 45; x = (S.shape[1] - m.shape[1]) // 2; h = min(S.shape[0], m.shape[0] + y); C[:h, x:x + m.shape[1]] = m[-y:-y + h]
        S[:] = indexar(np.dstack([np.full(C.shape, 255.)] * 3 + [C * 255]).round().astype(np.uint8), pal)
    if i in (57, 58):                                        # texto inclinado, cinza com contorno
        r = A.reg[i]; pal = A.cores(r[1]); S = A.recorte(i); rg = pal[S]; op = rg[rg[..., 3] > 200]; q, n = np.unique(op, axis=0, return_counts=True); lum = q[:, :3].sum(1)
        miolo = q[np.where(lum > np.median(op[:, :3].sum(1)) * .5, n, 0).argmax()]; borda = q[np.where(lum < 200, n, 0).argmax()]
        ang = 14 if i == 57 else -14; z = 3; h, w = S.shape; best = None
        for tam in range(40, 14, -1):
            f = fonte('gothic-a1', 900, tam * z); im = Image.new('L', (w * z, h * z)); im2 = im.copy(); lin = t.split('|')
            for k2, (I, sw) in enumerate(((im, 0), (im2, 5 * z))):
                d = ImageDraw.Draw(I)
                for j, x in enumerate(lin): d.text((w * z / 2, h * z / 2 + (j - (len(lin) - 1) / 2) * tam * z * 1.12), x, font=f, fill=255, anchor='mm', stroke_width=sw)
            a = np.asarray(im2.rotate(ang, Image.BICUBIC))
            if not (a[0].any() or a[-1].any() or a[:, 0].any() or a[:, -1].any()) and max(ImageDraw.Draw(im2).textlength(x, font=f) for x in lin) < w * z * .98: best = (np.asarray(im.rotate(ang, Image.BICUBIC)), a); break
        M, B = (cv2.resize(v, (w, h), interpolation=cv2.INTER_AREA).astype(np.float32)[..., None] / 255 for v in best)
        cor = np.concatenate([miolo[:3] * M + borda[:3] * (1 - M), B * 255], 2); S[:] = indexar(cor.round().astype(np.uint8), pal)
prova['quadrinhos'] = A

# ---- votos: a palavra "Denied" e montada letra a letra; a estrutura do disco frances tem cinco letras, a conta de "Veto!"
F = Pac('ANM_fr.dat') if os.path.exists(f'{DATA}/ANM_fr.dat') else None
if F is not None:
    A = Anim(anm, 'anm0000.dat', 9003); fr = Anim(F, 'anm0000.dat', 9003); z = len(A.b); assert len(fr.b) <= z
    ident = A.b[4:6].copy(); A.b[:] = 0; A.b[4:len(fr.b)] = fr.b[4:]; A.b[:4] = np.frombuffer(struct.pack('>I', z), np.uint8); A.ler()
    for i, t in T['votos']:
        r = A.reg[i]; pal = A.cores(r[1]); S = A.recorte(i); h, w = S.shape
        if i < 9:
            serif = i in (3, 7); f = fonte('pt-serif', 700, 31) if serif else fonte('gothic-a1', 900, 26); m = mascara(t, f); C = np.zeros((h, w), np.float32); y = (31 if serif else 25) - round(f.size * 1.5); x = (w - 2 - m.shape[1]) // 2
            y0 = max(0, y); C[y0:min(h, y + m.shape[0]), x:x + m.shape[1]] = m[y0 - y:min(h, y + m.shape[0]) - y]; D = np.zeros_like(C); D[1:, 1:] = C[:-1, :-1]; D[2:, 2:] = np.maximum(D[2:, 2:], C[:-2, :-2])
            a = C + (1 - C) * D; L = C / np.maximum(a, 1e-6); q = np.dstack([238 * L + 14 * (1 - L), 238 * L + 18 * (1 - L), 240 * L + 36 * (1 - L), a * 255])
        else:
            z = 4; azul = i == 9; hh, ww = h * z, w * z; f0 = 'gothic-a1'; tam = 130 * z
            im = Image.new('L', (3000, tam * 2)); ImageDraw.Draw(im).text((200, int(tam * 1.4)), t, font=fonte(f0, 900, tam), fill=255, anchor='ls'); a = np.asarray(im); ys, xs = np.nonzero(a); a = a[ys.min():ys.max() + 1, xs.min():xs.max() + 1]
            mg = 10 * z
            if azul: alvo = (ww - 2 * mg, hh - 2 * mg)
            else: cw = min(ww - 2 * mg, 34 * z if t != '!' else 16 * z); alvo = (cw, {'V': 82, 'e': 62, 't': 78, 'o': 62, '!': 82}[t] * z)
            a = cv2.resize(a, alvo, interpolation=cv2.INTER_AREA); G = np.zeros((hh, ww), np.uint8); x = (ww - alvo[0]) // 2; y = hh - mg - alvo[1]; G[y:y + alvo[1], x:x + alvo[0]] = a
            el = lambda n: cv2.getStructuringElement(cv2.MORPH_ELLIPSE, (2 * n * z + 1, 2 * n * z + 1)); B1, B2, B3 = cv2.dilate(G, el(3)), cv2.dilate(G, el(6)), cv2.dilate(G, el(9))
            yy = np.clip((np.arange(hh) - y) / alvo[1], 0, 1)[:, None, None]; topo, pe = ((16, 60, 255), (140, 160, 255)) if azul else ((168, 6, 6), (226, 120, 120))
            c = np.array(topo) * (1 - yy) + np.array(pe) * yy; u = lambda m: (m / 255.)[..., None]; q = np.zeros((hh, ww, 3)); q = q * (1 - u(B2)) + 255 * u(B2); q = q * (1 - u(B1)) + 24 * u(B1); q = q * (1 - u(G)) + c * u(G)
            q = cv2.resize(np.dstack([q, B3]).astype(np.float32), (w, h), interpolation=cv2.INTER_AREA)
        S[:] = indexar(q.round().clip(0, 255).astype(np.uint8), pal)
    prova['votos'] = A

# ---- titulos dos capitulos: o fundo e o mesmo nos 8; junto as versoes para achar o que ha atras das letras
B = [p for p in (bg, Pac('BG_fr.dat') if os.path.exists(f'{DATA}/BG_fr.dat') else None) if p]
def tela(p, i): o, t = p.e[f'bg0{i}00.txf']; return p.b[o + 16:o + 16 + 1280 * 360 * 4].reshape(360, 1280, 4)
S = np.stack([tela(p, i)[..., 1:].copy() for p in B for i in range(1, 9)]).astype(np.int16); med = np.median(S, 0); mex = (np.abs(S - med).max(3) > 6).any(0)
mex = cv2.dilate(mex.astype(np.uint8), np.ones((5, 9)))
# atras das letras: vale o valor que aparece igual nas duas linguas (cada uma escreve num lugar); o resto e preenchido pela vizinhanca
ao_redor = cv2.inpaint(med.round().astype(np.uint8), mex, 5, cv2.INPAINT_TELEA).astype(np.int16)
letra = (S[..., 0] - S[..., 1] > 24) & (S[..., 1] - S[..., 2] < 12); brilho = S.sum(3) - ao_redor.sum(2)[None] > 54
serve = ~cv2.dilate((letra | brilho).transpose(1, 2, 0).astype(np.uint8), np.ones((3, 5))).transpose(2, 0, 1).astype(bool); meio = len(S) // 2; votos = np.zeros(S.shape[:3], np.int16)
for a in range(len(S)):
    ig = (np.abs(S - S[a]).max(3) <= 3) & serve & serve[a]; en, fr = ig[:meio].sum(0), ig[meio:].sum(0); votos[a] = np.where(en + fr >= 2, en + fr, 0)
qual = votos.argmax(0); certo = np.take_along_axis(S, qual[None, ..., None], 0)[0].astype(np.uint8); falta = ((votos.max(0) == 0) & (mex > 0)).astype(np.uint8)
falta = cv2.dilate(cv2.morphologyEx(falta, cv2.MORPH_CLOSE, np.ones((3, 5))), np.ones((3, 3)))
base = np.where(mex[..., None] > 0, certo, med.round().astype(np.uint8)).astype(np.uint8); fundo = cv2.inpaint(base, falta, 5, cv2.INPAINT_TELEA).astype(np.float32)
for i, (_, t) in enumerate(T['titulos'], 1):
    c2 = cv2.resize(fundo.astype(np.float32), (1280, 720), interpolation=cv2.INTER_CUBIC); C = np.zeros((720, 1280), np.float32)
    for x, by in zip(t.split('|'), (346, 432)):
        m = mascara(x, fonte('gothic-a1', 600, 66), .5, 1.22, 2)
        if m.shape[1] > 830: m = mascara(x, fonte('gothic-a1', 600, 66), .5, 1.22 * 830 / m.shape[1], 2)
        y = by - 99; xx = 640 - m.shape[1] // 2; C[y:y + m.shape[0], xx:xx + m.shape[1]] = np.maximum(C[y:y + m.shape[0], xx:xx + m.shape[1]], m)
    g = np.clip(cv2.GaussianBlur(cv2.dilate(C, np.ones((5, 5))), (0, 0), 7) * 1.25, 0, 1)[..., None]; c2 = c2 * (1 - g * .85) + np.array([232, 214, 178]) * g * .85
    al = cv2.GaussianBlur(C, (0, 0), 1.2); rel = np.clip(al - np.roll(al, (2, 2), (0, 1)), 0, 1)[..., None]; cor = np.array([92, 36, 38]) + rel * 60; c2 = c2 * (1 - C[..., None]) + cor * C[..., None]
    novo = cv2.resize(c2.astype(np.float32), (1280, 360), interpolation=cv2.INTER_AREA); toca = cv2.dilate((cv2.resize(g[..., 0], (1280, 360), interpolation=cv2.INTER_AREA) > .004).astype(np.uint8), np.ones((3, 3)))[..., None]
    alvo = tela(bg, i)[..., 1:]; alvo[:] = np.where(toca > 0, novo, np.where(mex[..., None] > 0, fundo, alvo)).round().clip(0, 255).astype(np.uint8)
if VER: Image.fromarray(cv2.resize(fundo.clip(0, 255).astype(np.uint8), (1280, 720))).save('/tmp/fundo.png')

# ---- diferencas
out = bytearray(); n = 0
for k, p in enumerate((anm, bg)):
    d = np.flatnonzero(p.a != p.b); cort = np.flatnonzero(np.diff(d) > 16); ini = np.r_[d[0], d[cort + 1]]; fim = np.r_[d[cort], d[-1]] + 1
    for a, b in zip(ini, fim): out += struct.pack('<BII', k, a, b - a) + p.b[a:b].tobytes(); n += 1
z = zlib.compress(bytes(out), 9); open(SAIDA, 'wb').write(b'D3IM' + struct.pack('<IIIII', n, len(out), len(z), len(anm.a), len(bg.a)) + z); print(n, 'trechos', len(out), 'bytes,', len(z), 'comprimidos')
if VER:
    os.makedirs(VER, exist_ok=True)
    for k, A in prova.items():
        for t in range(len(A.tex)):
            if A.tex[t][3] != 0x810: continue
            c = Image.new('RGBA', (A.tex[t][1], A.tex[t][2]), (70, 60, 90, 255))
            for r in A.reg:
                if r[0] == t and r[6] and r[5] + r[7] <= A.tex[t][2]: c.paste(Image.alpha_composite(Image.new('RGBA', (r[6], r[7]), (120, 105, 80, 255)), Image.fromarray(A.cores(r[1])[A.folha(t)[r[5]:r[5] + r[7], r[4]:r[4] + r[6]]].copy(), 'RGBA')), (r[4], r[5]))
            c.convert('RGB').save(f'{VER}/{k}_{t}.png')
    Image.fromarray(np.vstack([np.hstack([cv2.resize(tela(bg, i + j)[..., 1:].copy(), (800, 450)) for j in range(2)]) for i in range(1, 9, 2)])).save(f'{VER}/titulos.png')
