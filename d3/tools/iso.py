#!/usr/bin/env python3
"""Le a copia do disco em .iso (ISO 9660, com ou sem Joliet) e extrai a pasta PS3_GAME. So copia: nao decifra nada.
Uso: iso.py <arquivo.iso> <destino>"""
import os
import sys
from pathlib import Path

SETOR = 2048

class IsoInvalida(Exception):
    pass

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
            sys.exit("esta ISO ainda esta cifrada")
        iso.extrair(a, Path(sys.argv[2]))
        print(len(a), "arquivos")
