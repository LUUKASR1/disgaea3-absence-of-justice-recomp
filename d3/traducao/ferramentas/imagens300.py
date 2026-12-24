"""Leva ptbr_imagens.d3i, feito com o disco, para os dados da atualizacao (3.00 ou, na americana, 2.30): cada trecho segue a peca (e o bloco de animacao) a que pertence.
Uso: python3 imagens300.py <Data do disco> <ANM_en aberto da 3.00> <BG_en aberto da 3.00> <ptbr_imagens.d3i> <saida.d3i>"""
import bisect, collections, os, struct, sys, zlib
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
from nis import nispack_ler
DATA, ANM, BG, ENTRADA, SAIDA = sys.argv[1:6]
ler = lambda p: open(p, 'rb').read()
LINGUA = '_en' if os.path.exists(f'{DATA}/ANM_en.dat') else ''                  # disco americano: ANM.dat e BG.dat
par = [(ler(f'{DATA}/ANM{LINGUA}.dat'), ler(ANM)), (ler(f'{DATA}/BG{LINGUA}.dat'), ler(BG))]

def blocos(b):
    n = struct.unpack('>I', b[:4])[0]; p = 16; r = []
    if n > 5000: return []
    for _ in range(n):
        if p + 6 > len(b): return []
        s, i = struct.unpack('>IH', b[p:p + 6])
        if s < 16 or p + s > len(b): return []
        r.append((i, p, s)); p += s
    return r

mapa = []                                                # por arquivo: (inicio, fim, quanto andou, nome)
for a, b in par:
    M = []; N = {n: (x, z) for n, x, z, _ in nispack_ler(b)}
    for n, x, z, _ in nispack_ler(a):
        if n not in N: continue
        y, w = N[n]; pa, pb = a[x:x + z], b[y:y + w]
        if pa == pb: M.append((x, x + z, y - x, n)); continue
        igual, por_id = {}, collections.defaultdict(list)
        for i, p, s in blocos(pb): igual.setdefault((i, pb[p:p + s]), p); por_id[i].append((p, s))
        for i, p, s in blocos(pa):
            q = igual.get((i, pa[p:p + s]))
            if q is None and len(por_id[i]) == 1 and por_id[i][0][1] == s: q = por_id[i][0][0]
            if q is not None: M.append((x + p, x + p + s, y + q - x - p, f'{n}~{i}'))
    mapa.append(sorted(M))

o = ler(ENTRADA); d = zlib.decompress(o[24:]); p = 0; sai = []
if o[:4] != b'D3IM' or struct.unpack('<2I', o[16:24]) != (len(par[0][0]), len(par[1][0])): sys.exit('o .d3i nao e deste disco')
while p < len(d):
    k = d[p]; de, t = struct.unpack('<2I', d[p + 1:p + 9]); x = d[p + 9:p + 9 + t]; p += 9 + t
    M = mapa[k]; i = bisect.bisect_right(M, (de, 1 << 62)) - 1
    if i < 0 or de + t > M[i][1]: sys.exit(f'trecho sem lugar na 3.00: {k} {de}')
    a, b = par[k]; ini, fim, dif, nome = M[i]
    if a[de:de + t] != b[de + dif:de + dif + t]:           # um bloco refeito nao pode ir pela metade: so passa se a arte quase nao mudou
        mudou = sum(q != w for q, w in zip(a[ini:fim], b[ini + dif:fim + dif]))
        if mudou > 64: sys.exit(f'{nome}: a arte mudou na 3.00 ({mudou} bytes)')
    sai.append((k, de + dif, x))
sai.sort(key=lambda e: e[:2])
z = b''.join(bytes([k]) + struct.pack('<2I', n, len(x)) + x for k, n, x in sai); c = zlib.compress(z, 9)
with open(SAIDA, 'wb') as f: f.write(struct.pack('<4s5I', b'D3IM', len(sai), len(z), len(c), len(par[0][1]), len(par[1][1])) + c)
print(len(sai), 'trechos levados para a 3.00')
