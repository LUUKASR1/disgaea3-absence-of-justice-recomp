#!/usr/bin/env python3
"""Cria no PC do jogador os pacotes de imagens em HD (retratos, bustos e interface), a partir do disco dele: le as imagens, amplia com o
Real-ESRGAN (precisa de placa com Vulkan) e grava <texturas>/*.d3p. Um pacote que ja existe nao e refeito. Interrompido, continua.
Uso: hd.py <pasta Data do disco> <pasta texturas> <pasta de trabalho> <realesrgan-ncnn-vulkan.exe> [quantas imagens de cada, para teste]"""
import io
import os
import shutil
import struct
import subprocess
import sys
import threading
import time
from pathlib import Path

import cv2
import numpy as np
from PIL import Image

sys.path.insert(1, str(Path(__file__).resolve().parents[1] / "traducao"))
from nis import lzs_abrir, nispack_ler

DATA, TEXTURAS, TRABALHO, AMPLIADOR = (Path(os.path.abspath(a)) for a in sys.argv[1:5])
AMOSTRA = int(sys.argv[5]) if len(sys.argv) > 5 else None
BORDA = 12
RGBA = 0xA5                                             # formato da textura no console; entra na assinatura

def passo(pct):
    print(f"HD {pct:.1f}", flush=True)

def assinatura(cru, w, h):
    """a mesma de graphics/texture_pack.h: FNV-1a de 64 bits dos dados, do tamanho e do formato"""
    x = 1469598103934665603
    for b in cru + struct.pack("<III", w, h, RGBA):
        x = (x ^ b) * 1099511628211 & 0xFFFFFFFFFFFFFFFF
    return x

def pecas(nome, serve):
    d = (DATA / nome).read_bytes()
    for n, o, t, _ in nispack_ler(d):
        if serve(n):
            b = d[o:o + t]
            yield n, lzs_abrir(b)[0] if n.lower().endswith("lzs") else b

def imagem(b):
    if b[:4] != b"\0\1\1\1":
        return None
    w, h = struct.unpack(">HH", b[4:8])
    cru = b[16:16 + w * h * 4]
    return (cru, w, h) if len(cru) == w * h * 4 else None

def retratos():
    b = next(b for n, b in pecas(START, lambda n: n == "WF.lzs"))
    for i in range(struct.unpack("<I", b[:4])[0]):
        o, _ = struct.unpack("<II", b[4 + 8 * i:12 + 8 * i])
        yield imagem(b"\0\1\1\1" + b[o + 4:o + 16 + 4 * int.from_bytes(b[o + 4:o + 6], "big") * int.from_bytes(b[o + 6:o + 8], "big")])

def soltas(arq):
    return lambda: (imagem(b) for _, b in pecas(arq, lambda n: not n.startswith("cube") and n != "WF.lzs"))

START = "START_en.dat" if (Path(sys.argv[1]) / "START_en.dat").exists() else "START.dat"      # disco europeu ou americano
PACOTES = {"retratos": retratos, "hud": soltas(START), "bustos": soltas("BU.dat")}

def por_baixo(rgb, a):
    """cor dos vizinhos por baixo do transparente, para a borda nao puxar preto"""
    m = a > 0
    if a.min() == 255 or not m.any():
        return rgb
    _, lab = cv2.distanceTransformWithLabels((~m).astype(np.uint8), cv2.DIST_L2, 5, labelType=cv2.DIST_LABEL_PIXEL)
    ys, xs = np.where(m)
    idx = np.zeros(lab.max() + 1, np.int64)
    idx[lab[ys, xs]] = np.arange(len(ys))
    q = idx[lab]
    return rgb[ys[q], xs[q]]

def guardar(arr, destino):
    Image.fromarray(np.pad(arr, ((BORDA, BORDA), (BORDA, BORDA), (0, 0)), mode="edge")).save(destino, compress_level=1)

def ler_pronta(p):
    try:
        with Image.open(p) as im:
            return np.asarray(im.convert("RGB"))[BORDA * 4:-BORDA * 4, BORDA * 4:-BORDA * 4]
    except Exception:
        return None

def ampliar(ent, sai, faixa):
    """poe na fila so o que falta e acompanha pelos arquivos que aparecem"""
    for p in ent.glob("*.png"):
        if (sai / p.name).exists():
            p.unlink() if ler_pronta(sai / p.name) is not None else (sai / p.name).unlink()
    fila = {p.name: p.stat().st_size for p in ent.glob("*.png")}
    if not fila:
        return
    p = subprocess.Popen([str(AMPLIADOR), "-i", ent.name, "-o", sai.name, "-n", "realesrgan-x4plus-anime", "-s", "4", "-f", "png", "-m", str(AMPLIADOR.parent / "models")],
                         cwd=ent.parent, stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL, stderr=subprocess.PIPE, text=True, errors="replace")
    falas = []
    threading.Thread(target=lambda: [falas.append(l.rstrip()) for l in p.stderr if "%" not in l], daemon=True).start()
    antes, desde = -1, time.monotonic()
    while p.poll() is None:
        time.sleep(1)
        feito = sum(t for n, t in fila.items() if (sai / n).exists())
        if feito != antes:
            antes, desde = feito, time.monotonic()
            passo(faixa[0] + (faixa[1] - faixa[0]) * feito / sum(fila.values()))
        elif time.monotonic() - desde > 1200:
            p.kill()
    print("\n".join(falas[-12:]), flush=True)
    if any(not (sai / n).exists() for n in fila):
        sys.exit("o ampliador nao terminou (placa sem Vulkan?)")

def pacote(nome, itens, faixa):
    base = TRABALHO / nome
    ent, sai = base / "ent", base / "sai"
    ent.mkdir(parents=True, exist_ok=True)
    sai.mkdir(exist_ok=True)
    largura = faixa[1] - faixa[0]
    lista = {}
    for i, t in enumerate(itens()):
        if AMOSTRA and len(lista) >= AMOSTRA:
            break
        if not t:
            continue
        cru, w, h = t
        px = np.frombuffer(cru, np.uint8).reshape(h, w, 4)[:, :, [1, 2, 3, 0]]
        if nome == "retratos" and px[..., :3].std() < 3:
            continue
        k = assinatura(cru, w, h)
        if k in lista:
            continue
        a = px[..., 3] if nome != "retratos" else np.full((h, w), 255, np.uint8)
        lista[k] = a.copy()
        guardar(por_baixo(px[..., :3], a), ent / f"{k:016x}_c.png")
        if a.min() < 255:
            guardar(np.repeat(a[..., None], 3, 2), ent / f"{k:016x}_a.png")
        passo(faixa[0] + largura * 0.1 * min(1, i / {"retratos": 370, "hud": 40, "bustos": 90}[nome]))
    ampliar(ent, sai, (faixa[0] + largura * 0.1, faixa[0] + largura * 0.95))

    dados = []
    for k, a in sorted(lista.items()):
        h, w = a.shape
        z = 4 if nome == "retratos" else 3 if w * h <= 300000 else 2
        tam = (w * z, h * z)
        cabe = lambda im: im if z == 4 else cv2.resize(im, tam, interpolation=cv2.INTER_AREA)
        cor = cabe(ler_pronta(sai / f"{k:016x}_c.png"))
        b = io.BytesIO()
        if a.min() == 255:
            Image.fromarray(cor).save(b, "JPEG", quality=95, subsampling=0)
        else:
            g = cabe(ler_pronta(sai / f"{k:016x}_a.png")[..., 1])
            perto = cv2.resize(a, tam, interpolation=cv2.INTER_NEAREST)
            nucleo = np.ones((2 * z + 1, 2 * z + 1), np.uint8)
            g = np.where(cv2.dilate(perto, nucleo) == 0, 0, g)
            g = np.where(cv2.erode(perto, nucleo) == 255, 255, g).astype(np.uint8)
            Image.fromarray(np.dstack([cor, g])).save(b, "PNG")
        dados.append((k, b.getvalue()))
    if not dados:
        sys.exit("nenhuma imagem encontrada em " + nome)
    pos, tmp = 8 + 16 * len(dados), TEXTURAS / (nome + ".parte")
    with open(tmp, "wb") as f:
        f.write(b"D3P1" + struct.pack("<I", len(dados)))
        for k, d in dados:
            f.write(struct.pack("<QII", k, pos, len(d)))
            pos += len(d)
        for _, d in dados:
            f.write(d)
    os.replace(tmp, TEXTURAS / (nome + ".d3p"))
    shutil.rmtree(base, ignore_errors=True)
    print(nome, len(dados), "imagens", pos, "bytes", flush=True)

if __name__ == "__main__":
    TEXTURAS.mkdir(parents=True, exist_ok=True)
    peso = {"retratos": 8, "hud": 42, "bustos": 50}      # quanto cada um demora
    faltam = [n for n in PACOTES if not (TEXTURAS / (n + ".d3p")).exists()]
    total, ja = sum(peso[n] for n in faltam), 0
    for n in faltam:
        pacote(n, PACOTES[n], (100 * ja / total, 100 * (ja + peso[n]) / total))
        ja += peso[n]
    passo(100)
