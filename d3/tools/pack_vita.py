#!/usr/bin/env python3
"""Leva para o jogo um pacote de texturas feito para a versao de PS Vita no Vita3K (Disgaea 3: Absence of Detention, PCSB00098).

O pacote e de quem o fez e nao vem com o port: o jogador aponta o .zip, o .rar ou a pasta que ele mesmo baixou. Cada imagem do Vita3K tem
no nome a assinatura da textura da Vita; vita3k.tab diz a qual folha de sprites e paleta, cenario ou fundo do PS3 ela corresponde. As
imagens nao sao alteradas, so reunidas em texturas/vita.d3p; os cenarios do PS3 ficam de cabeca para baixo, e o bit 31 do tamanho avisa.
Uso: pack_vita.py <pacote.zip | pacote.rar | pasta> <pasta texturas do jogo>"""
import os
import re
import shutil
import struct
import subprocess
import sys
import tempfile
import zipfile
from pathlib import Path

AQUI = Path(__file__).resolve().parent

def falha(motivo):
    print("@! " + motivo, flush=True); raise SystemExit(1)

def tabela():
    b = (AQUI / "vita3k.tab").read_bytes(); n = struct.unpack("<I", b[4:8])[0]; t = {}
    assert b[:4] == b"D3V2"
    for i in range(n):
        v, k, virar = struct.unpack("<QQI", b[8 + 20 * i:28 + 20 * i]); t.setdefault(v, []).append((k, virar << 31))
    return t

def imagens(origem, trabalho):
    """(assinatura, como ler) de cada PNG do pacote"""
    nome = re.compile(r"(?:^|[/\\])([0-9A-Fa-f]{16})\.png$")
    if origem.is_file() and origem.suffix.lower() == ".zip":
        z = zipfile.ZipFile(origem)
        for i in z.infolist():
            m = nome.search(i.filename)
            if m: yield int(m[1], 16), (lambda i=i: z.read(i))
        return
    if origem.is_file():                                     # .rar e .7z: o tar do Windows 10/11 abre
        tar = Path(os.environ.get("SystemRoot", "C:/Windows")) / "System32/tar.exe"
        tar = str(tar) if tar.exists() else shutil.which("bsdtar") or "tar"
        if subprocess.run([tar, "-xf", str(origem), "-C", str(trabalho)]).returncode:
            falha("pacote")
        origem = trabalho
    for p in origem.rglob("*.png"):
        m = nome.search(p.name)
        if m: yield int(m[1], 16), p.read_bytes

def main():
    print("@@ 2 pack", flush=True)
    origem, destino = Path(sys.argv[1]), Path(sys.argv[2]); t = tabela(); destino.mkdir(parents=True, exist_ok=True)
    novo = destino / "vita.parte"; vistos = set(); indice = []
    with tempfile.TemporaryDirectory(dir=destino) as d:
        lista = [(v, f) for v, f in imagens(origem, Path(d)) if v in t]
        total = sum(len(t[v]) for v in {v for v, _ in lista})
        if not total:
            falha("pacotevazio")
        with open(novo, "wb") as s:
            s.write(b"\0" * (8 + 16 * total))
            for n, (v, ler) in enumerate(lista):
                if v in vistos: continue
                vistos.add(v); b = ler(); o = s.tell(); s.write(b); indice += [(k, o, len(b) | virar) for k, virar in t[v]]
                if n % 40 == 0: print(f"@@ {20 + 78 * n / len(lista):.0f} pack {n}/{len(lista)}", flush=True)
            s.seek(0); s.write(b"D3P1" + struct.pack("<I", len(indice)) + b"".join(struct.pack("<QII", *x) for x in indice))
    os.replace(novo, destino / "vita.d3p"); print(f"@@ 100 pack {len(vistos)}", flush=True)

if __name__ == "__main__":
    main()
