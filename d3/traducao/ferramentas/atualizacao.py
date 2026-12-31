"""Poe em um .d3t os textos que so existem nas atualizacoes (pt/prog_atualizacao.txt): python atualizacao.py <entrada.d3t> <EBOOT.elf ou START_en.edat> <saida.d3t>
Europeia 3.00: textos do programa (InProgramTxtDB), registros P. Americana 2.30: ficam no EBOOT.elf, registros X (FNV-1a do original)."""
import re, struct, sys
from pathlib import Path

def enc(s):
    o = b""
    for c in s:
        n = ord(c)
        if 0xC0 <= n <= 0xFF: o += bytes([0xF0, 0x42 + n - 0xC0])
        elif c == " ": o += b"\x81\x40"
        else: o += (chr(n + 0xFEE0) if 0x21 <= n <= 0x7E else c).encode("cp932")
    return o

def fnv(b):
    h = 0xCBF29CE484222325
    for c in b: h = (h ^ c) * 0x100000001B3 & 0xFFFFFFFFFFFFFFFF
    return h

def programa(d):
    """textos do InProgramTxtDB.dat, em ordem"""
    for i in range(struct.unpack_from(">I", d, 12)[0]):
        nome, off, tam = struct.unpack_from(">32sII", d, 16 + 44 * i)
        if nome.split(b"\0")[0] == b"InProgramTxtDB.dat": break
    b, p, out = d[off:off + tam], 8, []
    while p < len(b):
        q = p
        while q < len(b) and b[q]: q += 2 if 0x81 <= b[q] <= 0x9F or 0xE0 <= b[q] <= 0xFC else 1
        out.append(b[p:q]); p = q + 2
    return out

def reg(t, i, b): return t + b"\0" + struct.pack(">4H", i, 0, 0, len(b)) + b

entrada, jogo = Path(sys.argv[1]).read_bytes(), Path(sys.argv[2]).read_bytes()
T = [l.split("|") for l in (Path(__file__).parent.parent / "pt/prog_atualizacao.txt").read_text("utf8").splitlines() if l]
novo = b""
if jogo[:7] == b"NISPACK":
    L = programa(jogo)
    for en, pt in T: novo += reg(b"P", L.index(enc(en)), enc(pt))
else:
    for en, pt in T:
        o = enc(en); assert re.search(b"\0" + re.escape(o) + b"\0", jogo), en
        novo += reg(b"X", 0, struct.pack(">Q", fnv(o)) + enc(pt))
if novo in entrada: sys.exit("ja estava")
Path(sys.argv[3]).write_bytes(entrada + novo); print(len(T), "textos")
