"""talk.dat: separa cada roteiro em comandos crus e linhas de texto (01 <Shift-JIS> 00)."""
import struct
def ler(d):
    n = struct.unpack('>I', d[:4])[0]; base = 8 + n * 32
    off = [struct.unpack('>I', d[8 + i * 32:12 + i * 32])[0] for i in range(n)]
    ids = [struct.unpack('>I', d[12 + i * 32:16 + i * 32])[0] for i in range(n)]
    ini = sorted(set(off)) + [len(d) - base]
    fim = dict(zip(ini, ini[1:]))
    return n, base, off, ids, [d[base + o:base + fim[o]] if o in fim else b'' for o in off]
def lead(x): return 0x81 <= x <= 0x9f or 0xe0 <= x <= 0xfc
def linha(t, p):
    """Fim da linha de texto que comeca em t[p]==1, ou 0 se nao for texto."""
    if t[p] != 1 or p + 2 >= len(t): return 0
    q = p + 1
    if not lead(t[q]) and t[q] != 0: return 0
    while q < len(t) and t[q]:
        if lead(t[q]) and q + 1 < len(t): q += 2
        else: return 0
    return q + 1 if q > p + 1 else 0
def partes(t):
    """[(tipo, bytes)] com tipo 'c' (comando) ou 't' (texto sem o 01 e o 00)."""
    out = []; p = 0; c = bytearray()
    while p < len(t):
        q = linha(t, p)
        if q:
            if c: out.append(('c', bytes(c))); c = bytearray()
            out.append(('t', t[p + 1:q - 1])); p = q
        else: c.append(t[p]); p += 1
    if c: out.append(('c', bytes(c)))
    return out
