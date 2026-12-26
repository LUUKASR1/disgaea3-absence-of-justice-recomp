/* A ultima palavra sobre o que o jogo le do controle 1 (teclado, controle e mouse ja somados): a linha "Opcoes" dos menus do jogo abre as
 * opcoes do port, e o botao que fechou um menu do port nao chega ao jogo. A decisao fica em d3_mouse.cpp, que sabe onde esta a maozinha. */
#include "ppu_recomp.h"
extern "C" int32_t cellPadGetData(uint32_t port, void* data);
extern "C" unsigned d3_pad_filter(unsigned buttons, int fresh_report);
extern "C" void d3_input_seen(unsigned buttons);                             /* d2_d3d12_options.inc: teclado ou controle? */
extern "C" void ps3_hle_register_ctx(uint32_t, const char*, void (*)(ppu_context*));

static void ler(ppu_context* c)
{
    const uint32_t porta = (uint32_t)c->gpr[3], ea = (uint32_t)c->gpr[4];
    const int32_t r = cellPadGetData(porta, (void*)(uintptr_t)ea);
    if (r == 0 && porta == 0 && ea) {
        const uint32_t d1 = ea + 4 + 2 * 2, d2 = d1 + 2;                     /* CellPadData: s32 len, u16 button[64]; 2 e 3 sao os botoes */
        const unsigned tem = (vm_read16(d1) & 0xFFu) | (vm_read16(d2) & 0xFFu) << 8, fica = d3_pad_filter(tem, vm_read32(ea) != 0);
        d3_input_seen(tem);
        if (fica != tem) {
            vm_write16(d1, (uint16_t)(fica & 0xFF)); vm_write16(d2, (uint16_t)(fica >> 8 & 0xFF));
            static const struct { unsigned b; unsigned at; } forca[12] = {{0x20, 8}, {0x80, 9}, {0x10, 10}, {0x40, 11}, {0x1000, 12}, {0x2000, 13}, {0x4000, 14}, {0x8000, 15}, {0x400, 16}, {0x800, 17}, {0x100, 18}, {0x200, 19}};
            for (const auto& f : forca) if ((tem ^ fica) & f.b) vm_write16(ea + 4 + f.at * 2, fica & f.b ? 255 : 0);
        }
    }
    c->gpr[3] = (uint64_t)(int64_t)r;
}
void d3_controle_register() { ps3_hle_register_ctx(0x8B72CDA1u, "cellPadGetData", ler); }
