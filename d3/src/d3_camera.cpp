/* Camera na batalha (Opcoes > Controles): guarda o zoom (e o giro, quando escolhido) deixado em uma batalha e aplica de volta ao
 * entrar na proxima. Enderecos conferidos nas quatro versoes do PS3 (EU 1.00/3.00, US 1.00/2.30):
 *   CAM (D3_CAM): +0xCC inclinacao (copias +0x118, +0x154, +0x178), +0xD0 giro (+0x11C, +0x158, +0x17C),
 *                 +0xD8 distancia (+0x148 final, +0x14C passo, +0x150 tempo), +0x190 tempo de giro
 *   D3_ROOT + 0xD67EC: distancia do nivel de zoom que o botao L2 usa (u16) */
#include "ppu_recomp.h"
#include "d3_versoes.h"
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

extern "C" int d3_cam_keep_mode(void);
extern "C" void d3_cam_saved_get(int* dist, int* incl, int* giro, int* nivel);
extern "C" void d3_cam_saved_set(int dist, int incl, int giro, int nivel);
extern "C" void d3_cam_flush(void);

namespace {
constexpr uint32_t CAM = D3_CAM, NIVEL = D3_ROOT + 0xD67ECu;
constexpr uint32_t FIELD = D3_FIELD, UNIT = 0x24D8u, kField = 128u;
constexpr uint32_t NAME = 0x568u, TOTAL = 0x9D0u, LEVEL = 0xAACu, SIDE = 0xAE0u;
constexpr uint32_t OFF_INCL = 0xCCu, OFF_INCL1 = 0x118u, OFF_INCL2 = 0x154u, OFF_INCL3 = 0x178u;
constexpr uint32_t OFF_GIRO = 0xD0u, OFF_GIRO1 = 0x11Cu, OFF_GIRO2 = 0x158u, OFF_GIRO3 = 0x17Cu;
constexpr uint32_t OFF_DIST = 0xD8u, OFF_DIST_T = 0x148u, OFF_DIST_STEP = 0x14Cu, OFF_DIST_TM = 0x150u, OFF_ROT_TM = 0x190u;

enum { DIST, INCL, GIRO, NCAM };
float g_de[NCAM], g_vi[NCAM], g_fica[NCAM];
int g_nivel = 0, g_tem = -1, g_mudou = 0, g_anda = 0, g_vivo = 0, g_salva = 0;

float rf(uint32_t a) { const uint32_t u = vm_read32(a); float f; std::memcpy(&f, &u, 4); return f; }
void wf(uint32_t a, float f) { uint32_t u; std::memcpy(&u, &f, 4); vm_write32(a, u); }
void le(float v[NCAM]) { v[DIST] = rf(CAM + OFF_DIST); v[INCL] = rf(CAM + OFF_INCL); v[GIRO] = rf(CAM + OFF_GIRO); }

bool batalha()
{
    for (unsigned i = 0; i < kField; i++) {
        const uint32_t u = FIELD + i * UNIT;
        if (vm_read8(u + SIDE) != 1) continue;
        const unsigned c = vm_read8(u + NAME), lv = vm_read16(u + LEVEL);
        if (c >= 0x81 && c <= 0x9F && lv >= 1 && lv <= 9999 && vm_read64(u + TOTAL) >= 1 && vm_read64(u + TOTAL) <= 999999999999ull)
            return true;
    }
    return false;
}
}

void d3_camera_tick(void)
{
    if (!vm_base) return;
    const bool voltou = g_vivo <= 0;
    g_vivo = 6;
    const int modo = d3_cam_keep_mode();
    float v[NCAM];
    le(v);
    if (g_tem < 0) {
        int d = 0, inc = 0, gi = 0, nv = 0;
        d3_cam_saved_get(&d, &inc, &gi, &nv);
        g_fica[DIST] = (float)d; g_fica[INCL] = inc / 1000.0f; g_fica[GIRO] = gi / 1000.0f; g_nivel = nv;
        g_tem = (g_fica[DIST] >= 300.0f && g_fica[DIST] <= 3000.0f && g_fica[INCL] > 0.1f && g_fica[INCL] < 1.5f) ? 1 : 0;
    }
    const bool parada = rf(CAM + OFF_DIST_TM) <= 0.0f && rf(CAM + OFF_ROT_TM) <= 0.0f;
    if (!batalha()) {
        g_anda = 0;
        std::memcpy(g_vi, v, sizeof v);
        if (g_salva) { g_salva = 0; d3_cam_flush(); }
        return;
    }
    if (voltou) {
        std::memcpy(g_vi, v, sizeof v);
        if (modo && g_tem) g_anda = 10;
    }
    if (g_anda > 0) {
        if (!parada) return;
        if (g_anda == 10) {
            std::memcpy(g_de, v, sizeof v);
            const float g = g_fica[GIRO] - v[GIRO];
            if (std::fabs(g_fica[DIST] - v[DIST]) < 1.0f && std::fabs(g_fica[INCL] - v[INCL]) < 0.002f &&
                (modo < 2 || std::fabs(std::remainder(g, 6.2831853f)) < 0.002f)) {
                g_anda = 0;
                return;
            }
        }
        const float k = 1.0f - (float)(--g_anda) / 10.0f;
        const float d = g_de[DIST] + (g_fica[DIST] - g_de[DIST]) * k;
        const float inc = g_de[INCL] + (g_fica[INCL] - g_de[INCL]) * k;
        wf(CAM + OFF_DIST, d); wf(CAM + OFF_DIST_T, d); wf(CAM + OFF_DIST_STEP, 0.0f);
        wf(CAM + OFF_INCL, inc); wf(CAM + OFF_INCL1, inc); wf(CAM + OFF_INCL2, inc); wf(CAM + OFF_INCL3, inc);
        if (modo == 2) {
            const float g = std::remainder(g_de[GIRO] + std::remainder(g_fica[GIRO] - g_de[GIRO], 6.2831853f) * k, 6.2831853f);
            wf(CAM + OFF_GIRO, g); wf(CAM + OFF_GIRO1, g); wf(CAM + OFF_GIRO2, g); wf(CAM + OFF_GIRO3, g);
        }
        if (!g_anda && g_nivel >= 300 && g_nivel <= 3000) vm_write16(NIVEL, (uint16_t)g_nivel);
        le(g_vi);
        return;
    }
    if (!parada) { g_mudou = 1; return; }
    if (g_mudou || std::memcmp(v, g_vi, sizeof v)) {
        g_mudou = 0;
        std::memcpy(g_vi, v, sizeof v);
        std::memcpy(g_fica, v, sizeof v);
        g_nivel = (int)vm_read16(NIVEL);
        g_tem = 1;
        d3_cam_saved_set((int)std::lround(v[DIST]), (int)std::lround(v[INCL] * 1000.0f), (int)std::lround(v[GIRO] * 1000.0f), g_nivel);
        g_salva = 1;
        if (std::getenv("D3_CAM_LOG"))
            std::fprintf(stderr, "[camera] batalha dist=%.0f incl=%.3f giro=%.3f nivel=%d\n", v[DIST], v[INCL], v[GIRO], g_nivel);
    }
}

void d3_camera_frame(void)
{
    if (g_vivo > 0 && !--g_vivo && g_salva) { g_salva = 0; d3_cam_flush(); }
}
