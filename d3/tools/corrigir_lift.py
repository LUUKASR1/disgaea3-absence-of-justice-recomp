#!/usr/bin/env python3
"""Correcoes do Disgaea 3 (BLES00452 1.00 e 3.00, BLUS30181 1.00 e 2.30) sobre o codigo gerado. Cada trecho precisa existir exatamente uma vez.
Uso: corrigir_lift.py <gen/recomp> [100|300|usa100|usa230]"""
import re
import sys
from pathlib import Path

# rotulos e funcoes que mudam de lugar em cada executavel; os textos abaixo usam os da 1.00
LUGARES = {"100": {"CAM_ZOOM": "00086288"},
           "300": {"001EBD94": "0022F210", "001EBE08": "0022F284", "001EBA98": "0022EF14", "000796F0": "00086CF4", "CAM_ZOOM": "000946AC"},
           "usa100": {"001EBD94": "001F8B94", "001EBE08": "001F8C08", "001EBA98": "001F8898", "000796F0": "0007A390", "LARGURA": "001071FC", "CAM_ZOOM": "00086F68"},
           "usa230": {"001EBD94": "0023CDC0", "001EBE08": "0023CE34", "001EBA98": "0023CAC4", "000796F0": "00087C00", "LARGURA": "00123044", "CAM_ZOOM": "0009541C"}}

CORRECOES = [
    # func_001EB7AC (envio direto) e func_001EBC20 (fila de tarefas da SPU): o jogo marca status=1 ANTES de copiar os parametros e conta com a
    # latencia do PS3. No PC a SPU le a ficha pela metade, perde a area de controle e para. Libera depois da copia.
    ("SPU: libera a tarefa depois de copiar os parametros", [
        ("loc_001EBD94:\n        ctx->gpr[0] = (int64_t)(int32_t)(1);\n        vm_write32(ctx->gpr[11] + 0x0, ctx->gpr[0]);\n",
         "loc_001EBD94:\n        ctx->gpr[0] = (int64_t)(int32_t)(1);   /* status liberado em loc_001EBE08 */\n"),
        ("loc_001EBE08:\n",
         "loc_001EBE08:\n        PPU_FENCE(release);\n        vm_write32((uint32_t)ctx->gpr[7], 1);\n"),
        ("        vm_write32(ctx->gpr[4] + 0x4, ctx->gpr[15]);\n",
         "        /* status liberado em loc_001EBA98 */;\n"),
        ("loc_001EBA98:\n",
         "loc_001EBA98:\n        PPU_FENCE(release);\n        vm_write32((uint32_t)ctx->gpr[4] + 0x4, 1);\n"),
    ]),
    # Multiplicador de EXP do menu F1: age antes de o jogo conferir se a unidade subiu de nivel.
    ("Cheats: aviso ao subir de nivel", [
        ("void func_000796F0(ppu_context* ctx) {\n",
         "void d3_cheat_exp(uint32_t);\nvoid func_000796F0(ppu_context* ctx) {\n    d3_cheat_exp((uint32_t)ctx->gpr[3]);\n"),
    ]),
    # Camera na batalha (Opcoes > Controles): chamada enquanto o mapa pertence ao jogador.
    ("Camera: manter zoom/giro na batalha", [
        ("void func_CAM_ZOOM(ppu_context* ctx) {\n",
         "void d3_camera_tick(void);\nvoid func_CAM_ZOOM(ppu_context* ctx) {\n    d3_camera_tick();\n"),
    ]),
]
# A americana nao conhece as letras acentuadas (F042 a F07E, desenhadas por d3_traducao.cpp): elas ocupam a largura da letra sem o sinal.
CORRECOES_USA = [
    ("Texto: largura das letras acentuadas", [
        ("void func_LARGURA(ppu_context* ctx) {\n",
         "unsigned d3_letra_base(unsigned);\nvoid func_LARGURA(ppu_context* ctx) {\n    ctx->gpr[3] = d3_letra_base((unsigned)ctx->gpr[3]);\n"),
    ]),
]

# A tela de opcoes da europeia 3.00 ganha as paginas do port (src/d3_opcoes_nativas.cpp).
CORRECOES_300 = [
    ("Opcoes: paginas do port na tela do jogo", [
        ("void func_000F6458(ppu_context* ctx) {\n", "void d3_opcoes_original(ppu_context* ctx) {\n"),
    ]),
]

def cabecalho(pasta):
    """ppu_recomp.h: leituras e escritas embutidas de verdade. A area de controle e os rotulos do GCM ficam no caminho completo, que acorda
    o leitor de comandos."""
    p = Path(pasta) / "ppu_recomp.h"
    t = p.read_text(encoding="utf-8")
    if "d3_embutido" not in t:
        antes = "    const unsigned char* bits = g_spu_coh_bits;\n"
        if t.count(antes) != 1:
            sys.exit("ppu_recomp.h mudou")
        t = t.replace(antes, "    if (__builtin_expect((uint32_t)(ea - (m->put - 0x2000u)) < 0x2008u, 0)) return 0;   /* d3_embutido: GCM labels and control */\n" + antes)
        for nome in ("vm_mm_in", "vm_mm_ok", "vm_mm_st_ok", "ppu_mm_take", "vm_(?:read|write)(?:8|16|32|64)_(?:mm|inl)"):
            t = re.sub(r"static inline (\w+) +(" + nome + r") ?\(", r"static inline __attribute__((always_inline)) \1 \2(", t)
        p.write_text(t, encoding="utf-8")
    print("ok: acesso a memoria embutido")

def main(pasta, versao="100"):
    cabecalho(pasta)
    def lugar(t):
        for a, b in LUGARES[versao].items():
            t = t.replace(a, b)
        return t
    arquivos = {p: p.read_text(encoding="utf-8") for p in sorted(Path(pasta).glob("ppu_recomp_*.cpp"))}
    mudou = set()
    for nome, trocas in CORRECOES + (CORRECOES_USA if versao.startswith("usa") else CORRECOES_300 if versao == "300" else []):
        for antes, depois in trocas:
            antes, depois = lugar(antes), lugar(depois)
            if sum(t.count(depois) for t in arquivos.values()) == 1:
                continue  # ja aplicada
            donos = [p for p, t in arquivos.items() if antes in t]
            if len(donos) != 1 or arquivos[donos[0]].count(antes) != 1:
                sys.exit(f"Correcao nao encaixa neste codigo gerado: {nome}")
            arquivos[donos[0]] = arquivos[donos[0]].replace(antes, depois)
            mudou.add(donos[0])
        print("ok:", nome)
    for p in mudou:
        p.write_text(arquivos[p], encoding="utf-8")

if __name__ == "__main__":
    main(*sys.argv[1:])
