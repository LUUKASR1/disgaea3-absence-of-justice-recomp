#!/usr/bin/env python3
"""Gera gen/ a partir do EBOOT.elf e do NisGraphics.spu.elf do SEU disco (BLES00452 1.00). Nada disso acompanha o projeto.
Uso, na pasta que tem d3/ e ps3recomp/:  python3 d3/tools/gerar_codigo.py <PS3_GAME/USRDIR>"""
import hashlib
import shutil
import subprocess
import sys
from pathlib import Path

RAIZ = Path(__file__).resolve().parents[2]
SDK, GEN = RAIZ / "ps3recomp" / "tools", RAIZ / "gen"

def rodar(script, *args):
    subprocess.run([sys.executable, str(script), *map(str, args)], check=True)

def main(usrdir):
    elf, spu = usrdir / "EBOOT.elf", usrdir / "NisGraphics.spu.elf"
    for f in (elf, spu):
        if not f.is_file():
            sys.exit(f"Falta {f}. O projeto nao decifra arquivos do disco.")
    if GEN.exists():
        sys.exit(f"{GEN} ja existe. Mova a pasta para gerar de novo.")
    if hashlib.sha256(elf.read_bytes()).hexdigest() != "eb35e6164e23dbc049ecf311c1fa0e3e4bef80a2431947ec9178224b729b3f39":
        print("Aviso: este EBOOT.elf nao e o BLES00452 1.00 testado; as correcoes podem nao encaixar.")
    rodar(SDK / "ppu_loader.py", elf, "-o", GEN / "out")
    rodar(SDK / "ppu_lifter.py", elf, "--functions", GEN / "out/EBOOT.functions.json", "--hle-stubs", GEN / "out/EBOOT.imports.json",
          "--chunk-lines", 50000, "-o", GEN / "recomp")
    rodar(RAIZ / "d3/tools/corrigir_lift.py", GEN / "recomp")
    rodar(SDK / "extract_spu_images.py", elf, "--output", GEN / "spu/images")
    shutil.copyfile(spu, GEN / "spu/images/spu_0001_NisGraphics.elf")
    rodar(SDK / "build_spu_workloads.py", "--images", GEN / "spu/images", "--lifted", GEN / "spu", "--out", GEN / "spu/spu_workloads.c",
          "--register-fn", "d2_spu_register_all", "--title", "Disgaea 3 BLES00452", "--constructor")
    print("Pronto:", GEN)

if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    main(Path(sys.argv[1]))
