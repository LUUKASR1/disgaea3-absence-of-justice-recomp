"""Formatos de dados do Disgaea 3 (PS3): NISPACK e LZS."""
import struct

def nispack_ler(b):
    assert b[:8] == b'NISPACK\0'
    n = struct.unpack('>I', b[12:16])[0]
    out = []
    for i in range(n):
        e = b[16 + i * 44:60 + i * 44]
        nome = e[:32].split(b'\0')[0].decode('latin1')
        off, tam, ts = struct.unpack('>III', e[32:])
        out.append([nome, off, tam, ts])
    return out

def lzs_abrir(b):
    """ext[4], tamanho aberto, tamanho comprimido (contado a partir daqui), byte de escape."""
    usize, csize, esc = struct.unpack('<III', b[4:16])
    out = bytearray(); p = 16; fim = min(len(b), 4 + csize) if csize else len(b)
    esc &= 0xFF
    while len(out) < usize and p < len(b):
        c = b[p]; p += 1
        if c != esc: out.append(c); continue
        d = b[p]; p += 1
        if d == esc: out.append(esc); continue
        if d > esc: d -= 1
        n = b[p]; p += 1
        s = len(out) - d
        for k in range(n): out.append(out[s + k])
    return bytes(out), p
