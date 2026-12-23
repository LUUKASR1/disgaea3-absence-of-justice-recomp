#!/usr/bin/env python3
"""Monta a pasta que vai para o GitHub: launcher, codigo-fonte e Python portatil. Sem nada do jogo.
Uso: montar_lancamento.py <Disgaea3.exe> <ptbr.d3t> <LEIA-ME.md> <python-embed-amd64.zip> <saida>"""
import hashlib
import shutil
import sys
import zipfile
from pathlib import Path

D3 = Path(__file__).resolve().parents[1]
PYTHON = "9e35319bffedab8b36ad44d8f377cb4f1733bcec257a0b6d04d94f01486ddb38"      # 3.13.17, python.org
NAO_MUDA_O_JOGO = {"launcher", "traducao", "sdk"}                                 # mudar so isso nao pede para compilar de novo

exe, d3t, leia, py, saida = map(Path, sys.argv[1:])
if hashlib.sha256(py.read_bytes()).hexdigest() != PYTHON:
    sys.exit("python diferente do esperado")
saida.mkdir(parents=True)
fonte = saida / "preparo/fonte"
shutil.copytree(D3, fonte / "d3", ignore=shutil.ignore_patterns("__pycache__"))
h = hashlib.sha256()
for f in sorted((p for p in (fonte / "d3").rglob("*") if p.is_file()), key=lambda p: p.as_posix()):
    r = f.relative_to(fonte / "d3")
    if r.parts[0] not in NAO_MUDA_O_JOGO and f.name not in ("preparar.py", "iso.py", "hd.py", "ferramentas_hd.json", "montar_lancamento.py", "empacotar_texturas.py"):
        h.update(r.as_posix().encode() + b"\0" + hashlib.sha256(f.read_bytes()).digest())
(fonte / "ID").write_text(h.hexdigest()[:16])
with zipfile.ZipFile(py) as z:
    z.extractall(saida / "preparo/python")
next((saida / "preparo/python").glob("python*._pth")).unlink()                     # sem ele, os scripts enxergam os modulos vizinhos
(saida / "traducao").mkdir()
shutil.copyfile(exe, saida / "Disgaea3.exe")
shutil.copyfile(d3t, saida / "traducao/ptbr.d3t")
for n in (leia.name, "LICENSE", "THIRD_PARTY_NOTICES.md"):                             # os tres ficam juntos na raiz do repositorio
    shutil.copyfile(leia.parent / n, saida / n)
print("ok", (fonte / "ID").read_text())
