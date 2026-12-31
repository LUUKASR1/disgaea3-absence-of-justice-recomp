#!/usr/bin/env python3
"""Le a copia do disco em .iso (ISO 9660, com ou sem Joliet) e extrai a pasta PS3_GAME. Uma copia crua do disco, ainda cifrada, e decifrada
durante a leitura com a chave do proprio disco (.dkey ou .key), que vem da pessoa: nenhuma chave acompanha o projeto.
Uso: iso.py <arquivo.iso> <destino> [chave.dkey]"""
import ctypes
import os
import re
import sys
from pathlib import Path

SETOR = 2048

class IsoInvalida(Exception):
    pass

# ---- copia cifrada do disco ------------------------------------------------------------------------------------------
def ler_chave(arquivo):
    """.dkey: 32 digitos hexadecimais em texto; .key: os 16 bytes. None se nao for uma chave"""
    try:
        with open(arquivo, "rb") as f:
            d = f.read(256)
    except OSError:
        return None
    if len(d) == 16:
        return d
    t = d.removeprefix(b"\xef\xbb\xbf").strip()
    return bytes.fromhex(t.decode()) if re.fullmatch(rb"[0-9A-Fa-f]{32}", t) else None

def chaves_perto(iso):
    """as chaves na pasta da ISO, a de mesmo nome primeiro. A certa e a que abre o disco"""
    perto = [p for p in iso.parent.iterdir() if p.suffix.lower() in (".dkey", ".key") and p.is_file()]
    return sorted(perto, key=lambda p: (p.stem.lower() != iso.stem.lower(), p.name.lower()))[:50]

class Aes:
    """AES-128-CBC do proprio Windows (bcrypt.dll). Em outro sistema, para testes, o pycryptodome"""
    def __init__(self, chave):
        self.chave = chave
        if os.name == "nt":
            self.b, self.alg, self.k = ctypes.WinDLL("bcrypt"), ctypes.c_void_p(), ctypes.c_void_p()
            self.certo(self.b.BCryptOpenAlgorithmProvider(ctypes.byref(self.alg), ctypes.c_wchar_p("AES"), None, 0))
            modo = ctypes.create_unicode_buffer("ChainingModeCBC")
            self.certo(self.b.BCryptSetProperty(self.alg, ctypes.c_wchar_p("ChainingMode"), modo, ctypes.sizeof(modo), 0))
            self.certo(self.b.BCryptGenerateSymmetricKey(self.alg, ctypes.byref(self.k), None, 0, chave, 16, 0))

    @staticmethod
    def certo(r):
        if r:
            raise OSError(f"bcrypt {r & 0xFFFFFFFF:08x}")

    def cbc(self, dados, iv):
        if os.name != "nt":
            from Crypto.Cipher import AES
            return bytearray(AES.new(self.chave, AES.MODE_CBC, iv).decrypt(dados))
        n, fora, usados = len(dados), bytearray(len(dados)), ctypes.c_ulong()
        self.certo(self.b.BCryptDecrypt(self.k, bytes(dados), n, None, ctypes.create_string_buffer(iv, 16), 16, (ctypes.c_char * n).from_buffer(fora), n, ctypes.byref(usados), 0))
        return fora

class Decifrada:
    """o arquivo da ISO, com os setores cifrados ja abertos. Cada setor comeca com o proprio numero como vetor inicial"""
    def __init__(self, f, tamanho, cifradas, chave):
        self.f, self.tamanho, self.cifradas, self.aes, self.pos = f, tamanho, cifradas, Aes(chave), 0

    def seek(self, pos):
        self.pos = pos

    def close(self):
        self.f.close()

    def read(self, n):
        fim = min(self.pos + n, self.tamanho)
        a, b = self.pos // SETOR, (max(self.pos, fim) + SETOR - 1) // SETOR
        self.f.seek(a * SETOR)
        d = bytearray(self.f.read((b - a) * SETOR))
        b = a + len(d) // SETOR                           # um setor pela metade so existe em ISO cortada
        for i, j in self.cifradas:
            i, j = max(i, a), min(j, b)
            if i < j:
                d[(i - a) * SETOR:(j - a) * SETOR] = self.abrir(bytes(d[(i - a) * SETOR:(j - a) * SETOR]), i)
        r = bytes(d[self.pos - a * SETOR:fim - a * SETOR])
        self.pos += len(r)
        return r

    def abrir(self, c, setor):
        """tudo de uma vez, como se fosse uma corrente so; depois o comeco de cada setor troca o vetor pelo dele"""
        d = self.aes.cbc(c, setor.to_bytes(16, "big"))
        for p in range(SETOR, len(c), SETOR):
            setor += 1
            d[p:p + 16] = (int.from_bytes(d[p:p + 16], "big") ^ int.from_bytes(c[p - 16:p], "big") ^ setor).to_bytes(16, "big")
        return d

class Iso:
    def __init__(self, caminho):
        self.f = open(caminho, "rb")
        self.tamanho = self.f.seek(0, 2)
        raiz = None
        for s in range(16, 48):
            d = self.ler(s * SETOR, SETOR)
            if d[1:6] != b"CD001" or d[0] == 255:
                break
            joliet = d[0] == 2 and d[88:91] in (b"%/@", b"%/C", b"%/E")
            if d[0] == 1 and raiz is None or joliet:
                raiz, self.joliet = (int.from_bytes(d[158:162], "little"), int.from_bytes(d[166:170], "little")), joliet
        if raiz is None:
            raise IsoInvalida("sem ISO 9660")
        self.raiz = raiz

    def cifradas(self):
        """[(primeiro setor, setor seguinte ao ultimo)]. O setor 0 lista os trechos abertos do disco; o que fica entre eles e cifrado"""
        self.f.seek(0)
        d = self.f.read(SETOR)
        n = int.from_bytes(d[:4], "big")
        if not 2 <= n <= 64:
            return []
        abertos = [(int.from_bytes(d[8 + 8 * i:12 + 8 * i], "big"), int.from_bytes(d[12 + 8 * i:16 + 8 * i], "big")) for i in range(n)]
        r = [(a[1] + 1, b[0]) for a, b in zip(abertos, abertos[1:])]
        return r if all(i < j for i, j in r) else []

    def usar_chave(self, chave, arqs):
        """passa a ler pela chave. False, e tudo como antes, se ela nao for a deste disco"""
        antes, onde = self.f, self.cifradas()
        if not onde:
            return False
        self.f = Decifrada(antes, self.tamanho, onde, chave)
        if self.cifrada(arqs):
            self.f = antes
            return False
        return True

    def __enter__(self):
        return self

    def __exit__(self, *_):
        self.f.close()

    def ler(self, pos, n):
        self.f.seek(pos)
        return self.f.read(n)

    def pasta(self, onde):
        """nome -> (e_pasta, [(setor, bytes), ...]); arquivos de mais de 4 GB vem em varios pedacos"""
        dados, itens, p = self.ler(onde[0] * SETOR, onde[1]), {}, 0
        while p < len(dados):
            n = dados[p]
            if n == 0:                                  # o resto do setor e enchimento
                p = (p // SETOR + 1) * SETOR
                continue
            r = dados[p:p + n]
            p += n
            nome = r[33:33 + r[32]]
            if len(r) < 34 or nome in (b"\0", b"\1"):
                continue
            nome = nome.decode("utf-16-be" if self.joliet else "latin-1").split(";")[0].rstrip(".")
            if not nome or nome == ".." or any(c in nome for c in '/\\:*?"<>|\0'):
                raise IsoInvalida("nome invalido")
            itens.setdefault(nome, (bool(r[25] & 2), []))[1].append((int.from_bytes(r[2:6], "little"), int.from_bytes(r[10:14], "little")))
        return itens

    def arvore(self, pasta, antes="", nivel=0):
        if nivel > 16:
            raise IsoInvalida("pastas demais")
        for nome, (e_pasta, partes) in self.pasta(pasta).items():
            if e_pasta:
                yield from self.arvore(partes[0], antes + nome + "/", nivel + 1)
            else:
                yield antes + nome, partes

    def jogo(self):
        achado = next((v for n, v in self.pasta(self.raiz).items() if n.upper() == "PS3_GAME" and v[0]), None)
        if not achado:
            raise IsoInvalida("sem PS3_GAME")
        arqs = dict(self.arvore(achado[1][0]))
        if any(s * SETOR + n > self.tamanho for partes in arqs.values() for s, n in partes):
            raise IsoInvalida("incompleta")
        return arqs

    def comeco(self, partes, n=4096):
        return self.ler(partes[0][0] * SETOR, min(n, partes[0][1]))

    def cifrada(self, arqs):
        """uma copia crua do disco tem os setores do jogo cifrados: os arquivos nao comecam como deveriam"""
        espera = {"PARAM.SFO": (b"\0PSF",), "USRDIR/EBOOT.BIN": (b"SCE\0", b"\x7fELF"), "USRDIR/Data/BG_en.dat": (b"NISPACK\0",), "USRDIR/Data/ANM_en.dat": (b"NISPACK\0",),
                  "USRDIR/Data/BG.dat": (b"NISPACK\0",), "USRDIR/Data/ANM.dat": (b"NISPACK\0",)}
        return any(n in arqs and not self.comeco(arqs[n]).startswith(m) for n, m in espera.items())

    def extrair(self, arqs, destino, aviso=lambda feito, total: None):
        """um arquivo que ja esta la com o tamanho certo nao e copiado de novo"""
        total, feito = sum(n for p in arqs.values() for _, n in p) or 1, 0
        for nome, partes in sorted(arqs.items(), key=lambda a: a[1][0][0]):
            alvo, tam = destino / nome, sum(n for _, n in partes)
            if alvo.is_file() and alvo.stat().st_size == tam:
                feito += tam
                continue
            alvo.parent.mkdir(parents=True, exist_ok=True)
            tmp = alvo.with_name(alvo.name + ".parte")
            with open(tmp, "wb") as g:
                for setor, falta in partes:
                    self.f.seek(setor * SETOR)
                    while falta:
                        b = self.f.read(min(falta, 4 << 20))
                        if not b:
                            raise IsoInvalida("incompleta")
                        g.write(b)
                        falta -= len(b)
                        feito += len(b)
                        aviso(feito, total)
            os.replace(tmp, alvo)
            aviso(feito, total)

if __name__ == "__main__":
    with Iso(sys.argv[1]) as iso:
        a = iso.jogo()
        if iso.cifrada(a):
            chaves = [Path(sys.argv[3])] if len(sys.argv) > 3 else chaves_perto(Path(sys.argv[1]))
            if not any((c := ler_chave(k)) and iso.usar_chave(c, a) for k in chaves):
                sys.exit("esta ISO esta cifrada e nenhuma chave (.dkey) a abre")
        iso.extrair(a, Path(sys.argv[2]))
        print(len(a), "arquivos")
