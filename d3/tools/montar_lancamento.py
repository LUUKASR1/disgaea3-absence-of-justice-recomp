#!/usr/bin/env python3
"""Monta a pasta que vai para o GitHub: launcher, codigo-fonte e Python portatil. Sem nada do jogo.
Uso: montar_lancamento.py <Disgaea3.exe> <pasta com ptbr.d3t, ptbr300.d3t, ptbrusa.d3t e ptbrusa230.d3t> <LEIA-ME.md> <python-embed-amd64.zip> <saida>"""
import hashlib
import json
import re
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
rl = json.loads((leia.parent / "recomplauncher.json").read_text(encoding="utf-8"))
corpo = re.sub(r"/\*.*?\*/", "", (D3 / "padroes.h").read_text(encoding="utf-8")).split("kD3Defaults[] =")[1].split(";")[0]
padroes = dict(l.split("=") for l in "".join(re.findall(r'"(.*?)"', corpo)).split("\\n") if l)
if rl["config"][0]["new"] != padroes:                                              # o jogo comeca igual por qualquer um dos dois launchers
    sys.exit("recomplauncher.json e padroes.h comecam com opcoes diferentes")
saida.mkdir(parents=True)
fonte = saida / "preparo/fonte"
shutil.copytree(D3, fonte / "d3", ignore=shutil.ignore_patterns("__pycache__"))
h = hashlib.sha256()
for f in sorted((p for p in (fonte / "d3").rglob("*") if p.is_file()), key=lambda p: p.as_posix()):
    r = f.relative_to(fonte / "d3")
    if r.parts[0] not in NAO_MUDA_O_JOGO and f.name not in ("preparar.py", "iso.py", "hd.py", "ferramentas_hd.json", "ferramentas_disco.json", "testes_disco.py", "montar_lancamento.py", "empacotar_texturas.py", "achar_opcoes.py"):
        h.update(r.as_posix().encode() + b"\0" + hashlib.sha256(f.read_bytes()).digest())
(fonte / "ID").write_text(h.hexdigest()[:16])
with zipfile.ZipFile(py) as z:
    z.extractall(saida / "preparo/python")
next((saida / "preparo/python").glob("python*._pth")).unlink()                     # sem ele, os scripts enxergam os modulos vizinhos
(saida / "traducao").mkdir()
shutil.copyfile(exe, saida / "Disgaea3.exe")
for n in ("ptbr.d3t", "ptbr300.d3t", "ptbrusa.d3t", "ptbrusa230.d3t"):
    shutil.copyfile(d3t / n, saida / "traducao" / n)
(saida / "atualizacao").mkdir()
(saida / "atualizacao/LEIA - READ.txt").write_text("""Opcional: a atualizacao do SEU disco, com os arquivos ja abertos: 3.00 para o europeu (BLES00452) ou 2.30 para o
americano (BLUS30181). Ponha a pasta dela inteira aqui e use o botao do launcher. Sem ela, o jogo roda na versao 1.00.
Precisa de: EBOOT.elf, PARAM.SFO, START, ANM, BG e BU (na europeia, START_en, ANM_en e BG_en; comecam com NISPACK; se
comecarem com NPD, ainda estao protegidos) e SndPak_3 a SndPak_10. Nada disso acompanha o projeto.

Optional: the update of YOUR disc, with the files already opened: 3.00 for the European one (BLES00452) or 2.30 for the
American one (BLUS30181). Put its whole folder here and use the button in the launcher. Without it the game runs as 1.00.
It needs EBOOT.elf, PARAM.SFO, START, ANM, BG and BU (START_en, ANM_en and BG_en for the European one; they start with
NISPACK; if they start with NPD they are still protected) and SndPak_3 to SndPak_10. None of it is included.
""", encoding="utf-8")
for n in (leia.name, "LICENSE", "THIRD_PARTY_NOTICES.md", "recomplauncher.json"):      # os quatro ficam juntos na raiz do repositorio
    shutil.copyfile(leia.parent / n, saida / n)
print("ok", (fonte / "ID").read_text())
