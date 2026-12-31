#!/usr/bin/env python3
"""Gera gen/ a partir do EBOOT.elf e do NisGraphics.spu.elf do SEU disco (BLES00452 ou BLUS30181 1.00), ou do EBOOT.elf da atualizacao (3.00 ou 2.30). Nada disso acompanha o projeto.
Uso, na pasta que tem d3/ e ps3recomp/:  python3 d3/tools/gerar_codigo.py <pasta com o EBOOT.elf> [pasta de saida, normalmente gen]"""
import shutil
import subprocess
import sys
from pathlib import Path

VERSOES = {0x250410: "100", 0x2A0528: "300", 0x2603F8: "usa100", 0x2B0510: "usa230"}   # ponto de entrada de cada executavel
RAIZ = Path(__file__).resolve().parents[2]
SDK, GEN = RAIZ / "ps3recomp" / "tools", RAIZ / "gen"

def rodar(script, *args):
    subprocess.run([sys.executable, str(script), *map(str, args)], check=True)

def main(usrdir, GEN=GEN):
    elf, spu = usrdir / "EBOOT.elf", usrdir / "NisGraphics.spu.elf"
    if not elf.is_file():
        sys.exit(f"Falta {elf}. O projeto nao decifra arquivos do disco.")
    versao = VERSOES.get(int.from_bytes(elf.read_bytes()[24:32], "big"))
    if not versao:
        sys.exit("Este EBOOT.elf nao e de uma versao conhecida (BLES00452 1.00 ou 3.00, BLUS30181 1.00 ou 2.30).")
    if versao.endswith("100") and not spu.is_file():         # as atualizacoes trazem esse programa dentro do EBOOT
        sys.exit(f"Falta {spu}. O projeto nao decifra arquivos do disco.")
    if GEN.exists():
        sys.exit(f"{GEN} ja existe. Mova a pasta para gerar de novo.")
    rodar(SDK / "ppu_loader.py", elf, "-o", GEN / "out")
    rodar(SDK / "ppu_lifter.py", elf, "--functions", GEN / "out/EBOOT.functions.json", "--hle-stubs", GEN / "out/EBOOT.imports.json",
          "--chunk-lines", 50000, "-o", GEN / "recomp")
    rodar(RAIZ / "d3/tools/corrigir_lift.py", GEN / "recomp", versao)
    nativas = any("void d3_opcoes_original(ppu_context* ctx) {" in f.read_text(encoding="utf-8") for f in (GEN / "recomp").glob("ppu_recomp_*.cpp"))
    (GEN / "recomp/d3_versao.h").write_text(f"#define D3_VERSAO {versao[-3:]}\n" + ("#define D3_EUA 1\n" if versao.startswith("usa") else "") + ("#define D3_NATIVAS 1\n" if nativas else ""))
    pesados = [f.stem for f in sorted((GEN / "recomp").glob("ppu_recomp_*.cpp"))
               if any(len(c) > 2_000_000 and c.count("goto ") > 2000 for c in f.read_text(encoding="utf-8").split("\nvoid func_"))]
    (GEN / "recomp/pesados.txt").write_text("\n".join(pesados) + "\n")
    rodar(SDK / "extract_spu_images.py", elf, "--output", GEN / "spu/images")
    if versao.endswith("100"):
        shutil.copyfile(spu, GEN / "spu/images/spu_0001_NisGraphics.elf")
    rodar(SDK / "build_spu_workloads.py", "--images", GEN / "spu/images", "--lifted", GEN / "spu", "--out", GEN / "spu/spu_workloads.c",
          "--register-fn", "d2_spu_register_all", "--title", "Disgaea 3", "--constructor")
    print("Pronto:", GEN)

if __name__ == "__main__":
    if len(sys.argv) not in (2, 3):
        sys.exit(__doc__)
    main(*map(Path, sys.argv[1:]))
