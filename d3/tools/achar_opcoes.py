#!/usr/bin/env python3
"""Acha nas outras versoes do jogo as funcoes que as opcoes nativas usam (src/d3_opcoes_nativas.cpp), a partir da europeia 3.00. Os enderecos conhecidos ficam em src/d3_versoes.h.

Compara dois EBOOT.elf do proprio usuario: duas funcoes sao a mesma quando as instrucoes sao iguais fora os enderecos. A partir das iguais, segue
as chamadas na mesma ordem. O que nao for igual sai como "parecida", com a medida, e tem de ser conferido por uma pessoa: nada aqui muda o jogo.
O relatorio so tem enderecos e contagens, nenhum codigo do jogo.
Uso: achar_opcoes.py <relatorio.txt> <pastas ou EBOOT.elf...>"""
import bisect
import difflib
import os
import sys
from collections import Counter, defaultdict
from pathlib import Path

VERSOES = {(0x250410, 0x25EF68): "europeia 1.00", (0x2A0528, 0x2B04B8): "europeia 3.00", (0x2603F8, 0x26EEC0): "americana 1.00", (0x2B0510, 0x2C0420): "americana 2.30"}
REFERENCIA = "europeia 3.00"
FUNCOES = {"tela": 0xF6458, "janela": 0x2A29C, "linha": 0x120058, "texto": 0x2C5FC, "largura": 0x11F864, "maozinha": 0x29958, "ajuda": 0xC59B0, "botao": 0x11D958,
           "usado": 0x11D424, "som": 0xA4818}
VOLTA = 0xF7DFC                                                      # lugar dentro da tela
TOC = {"cor": -0x5968, "cor_apagada": -0x589C, "estado1": -0x58C8, "estado2": -0x58B0, "estado3": -0x58AC, "botao_volta": -0x5998, "botao_confirma": -0x4B90}

s16 = lambda v: v - 0x10000 if v & 0x8000 else v
CARGA = set(range(32, 56)) | {58, 62}                                # leituras e escritas com deslocamento

class Programa:
    def __init__(self, caminho):
        d = Path(caminho).read_bytes(); be = lambda p, n: int.from_bytes(d[p:p + n], "big")
        if d[:4] != b"\x7fELF" or d[4] != 2 or d[5] != 2 or be(18, 2) != 21:
            raise ValueError("nao e um EBOOT.elf aberto")
        self.partes = []
        for i in range(be(56, 2)):
            p = be(32, 8) + i * be(54, 2)
            if be(p, 4) == 1:
                o, v, z = be(p + 8, 8), be(p + 16, 8), be(p + 32, 8); self.partes.append((v, d[o:o + z], be(p + 4, 4) & 1))
        self.entrada = be(24, 8); passo, n = 8, 4
        if not self.executavel(self.ler(self.entrada, 4)):           # Linux: descritores de 24 bytes (testes)
            passo, n = 24, 8
        self.toc = self.ler(self.entrada + n, n); vale = lambda e: self.ler(e + n, n) == self.toc and self.executavel(self.ler(e, n))
        a = b = self.entrada
        while vale(a - passo): a -= passo
        while vale(b + passo): b += passo
        inicios = {self.ler(e, n) for e in range(a, b + 1, passo)}
        self.base, dados, _ = next(p for p in self.partes if p[0] <= min(inicios) < p[0] + len(p[1]))
        self.w = memoryview(b"".join(dados[i:i + 4][::-1] for i in range(0, len(dados) & ~3, 4)) if sys.byteorder == "little" else dados[:len(dados) & ~3]).cast("I")
        de, ate = min(inicios), max(inicios) + 0x4000
        for i in range((de - self.base) // 4, min((ate - self.base) // 4, len(self.w))):
            x = self.w[i]
            if x >> 26 == 18 and x & 3 == 1:
                t = self.base + i * 4 + self.salto(x)
                if de <= t < ate: inicios.add(t)
        self.inicios = sorted(inicios); self.f = {}

    def ler(self, e, n):
        for v, b, _ in self.partes:
            if v <= e and e + n <= v + len(b): return int.from_bytes(b[e - v:e - v + n], "big")
        return -1

    def executavel(self, e): return e > 0 and not e & 3 and any(x and v <= e < v + len(b) for v, b, x in self.partes)

    @staticmethod
    def salto(x): return (x & 0x3FFFFFC) - (0x4000000 if x & 0x2000000 else 0)

    def funcao(self, a):
        """(estrita, frouxa, chamadas [(posicao, alvo)], toc [(posicao, deslocamento)])"""
        if a in self.f: return self.f[a]
        k = bisect.bisect_right(self.inicios, a); fim = self.inicios[k] if k < len(self.inicios) else a + 0x4000
        i, j = (a - self.base) // 4, min((fim - self.base) // 4, len(self.w))
        while j > i and self.w[j - 1] in (0, 0x60000000): j -= 1
        rija, solta, cham, toc = [], [], [], []
        for p in range(i, j):
            x = self.w[p]; op = x >> 26
            if op == 18:
                t = self.base + p * 4 + self.salto(x)
                if x & 1 or not a <= t < fim:
                    cham.append((p - i, t)); x = 0x48000000 | (x & 1)
                rija.append(x); solta.append(18 << 8 | (x & 1)); continue
            if op in CARGA or op in (14, 15):
                if x >> 16 & 31 == 2:
                    if op != 15: toc.append((p - i, s16(x & 0xFFFC if op in (58, 62) else x & 0xFFFF)))
                    x &= 0xFFFF0000
            rija.append(x)
            solta.append(op << 11 | (x >> 1 & 0x3FF) if op in (31, 19, 59, 63) else op << 11)
        self.f[a] = (tuple(rija), tuple(solta), cham, toc); return self.f[a]

def casar(R, A):
    """{endereco na referencia: (endereco no alvo, 1.0 se igual, senao a semelhanca)} e os votos dos deslocamentos do TOC"""
    par, usado = {}, {}
    def junta(r, a, nota):
        if r in par or a in usado: return False
        par[r] = (a, nota); usado[a] = r; return True
    def unicas(P):
        d = defaultdict(list)
        for f in P.inicios:
            q = P.funcao(f)[0]
            if len(q) >= 10: d[q].append(f)
        return d
    ur, ua = unicas(R), unicas(A); fila = []
    for q, l in ur.items():
        if len(l) == 1 and len(ua.get(q, ())) == 1 and junta(l[0], ua[q][0], 1.0): fila.append(l[0])
    votos = defaultdict(Counter)
    def segue(r):
        fr, fa = R.funcao(r), A.funcao(par[r][0])
        if len(fr[0]) == len(fa[0]) and par[r][1] == 1.0: onde = None
        else:
            onde = {}
            for i, j, n in difflib.SequenceMatcher(None, fr[1], fa[1], False).get_matching_blocks():
                for k in range(n if n >= (4 if par[r][1] >= 0.8 else 12) else 0): onde[i + k] = j + k
        ca, ta = dict(fa[2]), dict(fa[3]); em = (lambda p: p) if onde is None else onde.get
        for p, d in fr[3]:
            if em(p) in ta: votos[d][ta[em(p)]] += 1
        for p, t in fr[2]:
            u = ca.get(em(p))
            if u is None or t in par or u in usado or t not in inir or u not in inia: continue
            x, y = R.funcao(t), A.funcao(u)
            if x[0] == y[0]: nota = 1.0
            else:
                nota = difflib.SequenceMatcher(None, x[1], y[1], False).ratio() if len(x[1]) + len(y[1]) < 6000 else 0
                if nota < 0.8: continue
                nota = min(nota, 0.999)
            if junta(t, u, nota): fila.append(t)
    inir, inia = set(R.inicios), set(A.inicios)
    while fila: segue(fila.pop(0))
    return par, votos, segue, fila, junta, usado

def procurar(R, A, funcoes, toc, volta=None, dona=None):
    par, votos, segue, fila, junta, usado = casar(R, A); linhas, faltam = [], 0
    ordem = sorted((r, a) for r, (a, n) in par.items() if n == 1.0)
    for _, f in funcoes.items():                                      # as que mudaram: a mais parecida entre as vizinhas ja achadas
        if f in par or f not in R.inicios: continue
        k = bisect.bisect(ordem, (f, 0)); de = ordem[max(0, k - 6)][1] if ordem else 0; ate = ordem[min(len(ordem) - 1, k + 5)][1] if ordem else 1 << 32
        x = R.funcao(f)[1]; melhor = []
        for a in A.inicios:
            if a in usado or not min(de, ate) <= a <= max(de, ate): continue
            y = A.funcao(a)[1]
            if len(y) * 3 > len(x) and len(x) * 3 > len(y): melhor.append((difflib.SequenceMatcher(None, x, y, False).ratio(), a))
        melhor.sort(reverse=True)
        if melhor and melhor[0][0] >= 0.6 and (len(melhor) < 2 or melhor[0][0] - melhor[1][0] > 0.1) and junta(f, melhor[0][1], min(melhor[0][0], 0.999)): fila.append(f)
        else:                                                         # muito mudada: so quando nao ha outra do mesmo tamanho entre as duas vizinhas
            de, ate = ordem[k - 1][1] if k else 0, ordem[k][1] if k < len(ordem) else 0
            y = [(difflib.SequenceMatcher(None, x, q, False), a) for a in A.inicios if de < a < ate and a not in usado for q in [A.funcao(a)[1]] if len(x) * 0.6 < len(q) < len(x) * 1.7]
            if len(y) == 1 and y[0][0].quick_ratio() >= 0.85 and junta(f, y[0][1], min(y[0][0].ratio(), 0.79)): fila.append(f)
        while fila: segue(fila.pop(0))
    achado = {}
    for nome, f in funcoes.items():
        if f not in par: linhas.append(f"  {nome:15} {f:08X} -> nao achada" + ("" if f in R.inicios else " (nao comeca uma funcao na referencia)")); faltam += 1; continue
        a, n = par[f]; achado[nome] = a; faltam += n < 1.0
        linhas.append(f"  {nome:15} {f:08X} -> {a:08X}  {'igual' if n == 1.0 else ('parecida' if n >= 0.8 else 'pela posicao') + ' %.3f' % n}  {len(R.funcao(f)[0])}/{len(A.funcao(a)[0])} instrucoes")
    if volta and dona in par:
        a, n = par[dona]; p = (volta - dona) // 4; x, y = R.funcao(dona)[1], A.funcao(a)[1]
        q = p if n == 1.0 else next((j + p - i for i, j, k in difflib.SequenceMatcher(None, x, y, False).get_matching_blocks() if i <= p < i + k), None)
        linhas.append(f"  {'volta':15} {volta:08X} -> " + ("nao achada" if q is None else f"{a + q * 4:08X}"))
    for nome, d in toc.items():
        v = votos[d].most_common(3); faltam += not v or (len(v) > 1 and v[1][1] * 4 > v[0][1])
        linhas.append(f"  {nome:15} {d:+#x} -> " + (", ".join(f"{t:+#x} ({n} votos)" for t, n in v) or "nao achado"))
        if v: achado[nome] = v[0][0]
    linhas.append(f"  funcoes iguais: {sum(n == 1.0 for _, n in par.values())} de {len(R.inicios)}/{len(A.inicios)}; a conferir: {faltam}")
    return achado, linhas

def arquivos(lugares):
    for l in map(Path, lugares):
        if l.is_file(): yield l; continue
        for pasta, _, nomes in os.walk(l):
            for n in nomes:
                p = Path(pasta, n)
                if n.lower().startswith("eboot") and not n.lower().endswith((".bin", ".edat")) and p.stat().st_size > 1 << 20: yield p

def main(relatorio, *lugares):
    tem, saida = {}, ["Opcoes nativas: enderecos por versao"]
    for p in arquivos(lugares):
        try: P = Programa(p)
        except Exception: continue
        v = VERSOES.get((P.entrada, P.toc))
        if v and v not in tem: tem[v] = P; print("achei:", v, flush=True)
    saida.append("versoes encontradas: " + (", ".join(sorted(tem)) or "nenhuma"))
    if REFERENCIA not in tem: saida.append("falta o EBOOT.elf da europeia 3.00: e com ele que as outras sao comparadas")
    elif len(tem) < 2: saida.append("falta o EBOOT.elf de outra versao, como a americana 1.00")
    else:
        for v in sorted(tem):
            if v != REFERENCIA:
                print("comparando com a", v, flush=True); saida += ["", v]
                try: saida += procurar(tem[REFERENCIA], tem[v], FUNCOES, TOC, VOLTA, FUNCOES["tela"])[1]
                except Exception as e: saida.append(f"  erro: {type(e).__name__} {e} (linha {e.__traceback__.tb_next.tb_lineno if e.__traceback__.tb_next else e.__traceback__.tb_lineno})")
    t = "\n".join(saida) + "\n"; Path(relatorio).write_text(t, encoding="utf-8"); print("\n" + t)
    return 0 if len(tem) > 1 and REFERENCIA in tem else 1

if __name__ == "__main__":
    if len(sys.argv) < 3: sys.exit(__doc__)
    sys.exit(main(*sys.argv[1:]))
