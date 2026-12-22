/* Telas mais largas que 16:9 (incluido no rsx_d3d12_backend.c adaptado).
 *
 * O alvo de desenho tem a proporcao da tela. O mundo (mapa 3D pela matriz c256..c259, e os sprites que o jogo ja projeta na CPU com
 * a profundidade da camera) ocupa toda a largura: o x encolhe na proporcao certa e aparece mais mapa dos lados. Janelas, retratos,
 * textos e ilustracoes ficam no centro 16:9, recortados como no original. Fundos lisos e escurecimentos de tela cheia esticam. */
enum { D3_CENTER = 0, D3_WORLD = 1, D3_STRETCH = 2 };
static int d3_wide_on(void)
{
    return (u64)s_d3d.width * d2_graphics_guest_height() * 100 > (u64)s_d3d.height * d2_graphics_guest_width() * 101;
}
static float d3_wide_width(void) { return (float)s_d3d.height * d2_graphics_guest_width() / d2_graphics_guest_height(); }

/* Classifies the draw being recorded and returns the factor for clip x. */
static float d3_wide_record(u32 slot, int vs_idx, const D3D12DrawRecord* dr)
{
    D3D12DrawRecord* r = &s_d3d.draws[slot];
    r->d3_wide = D3_CENTER; r->d3_side = 0;
    if (!d3_wide_on() || dr->rt_off || dr->vp_x || dr->vp_w != d2_graphics_guest_width() || vs_idx < 0 || vs_idx >= s_d3d.vp_vs_n) return 1.0f;
    if (s_d3d.vp_vs[vs_idx].d3_screen && s_d3d.vp_vb_mapped && dr->vertex_count) {
        const float* v = (const float*)((const char*)s_d3d.vp_vb_mapped + (u64)s_d3d.vp_parity * MAX_VERTICES * 256u + dr->vb_byte_offset);
        const float x = v[0], y = v[1], z = v[2];
        if (dr->vertex_count == 6 && (x <= -0.99f || x >= 0.99f) && (y <= -0.99f || y >= 0.99f)) {
            float x0 = x, x1 = x, y0 = y, y1 = y;
            for (u32 i = 1; i < 6; i++) { const float a = v[i * 64], b = v[i * 64 + 1]; if (a < x0) x0 = a; if (a > x1) x1 = a; if (b < y0) y0 = b; if (b > y1) y1 = b; }
            if (x0 <= -0.99f && x1 >= 0.99f && y0 <= -0.99f && y1 >= 0.99f) {
                if (!dr->tex[0].set || (dr->tex[0].w <= 64 && dr->tex[0].h <= 64)) r->d3_wide = D3_STRETCH;      /* backdrop colour, fade */
                else r->d3_side = 1;                                                                              /* illustration */
                return 1.0f;
            }
        }
        if (z < 0.99f || z >= 1.0f) return 1.0f;                 /* interface: fixed depth, 0.95 to 0.98; the world stays above 0.99 */
    }
    r->d3_wide = D3_WORLD;
    return d3_wide_width() / (float)s_d3d.width;
}
/* Centre 16:9 for everything that is not the world. */
static void d3_wide_viewport(const D3D12DrawRecord* dr, D3D12_VIEWPORT* vp)
{
    if (!d3_wide_on() || dr->d3_wide != D3_CENTER) return;
    const float w = d3_wide_width(), k = w / (float)s_d3d.width;
    vp->TopLeftX = ((float)s_d3d.width - w) * 0.5f + vp->TopLeftX * k;
    vp->Width *= k;
}
/* An illustration covers the map in the original: the map must not show beside it. */
static void d3_wide_sides(const D3D12DrawRecord* dr, D3D12_CPU_DESCRIPTOR_HANDLE target)
{
    if (!dr->d3_side || !d3_wide_on()) return;
    static const float black[4] = {0.0f, 0.0f, 0.0f, 1.0f};
    const LONG w = (LONG)s_d3d.width, h = (LONG)s_d3d.height, bar = (LONG)(((float)w - d3_wide_width()) * 0.5f + 0.5f);
    const D3D12_RECT r[2] = {{0, 0, bar, h}, {w - bar, 0, w, h}};
    s_d3d.cmd_list->lpVtbl->ClearRenderTargetView(s_d3d.cmd_list, target, black, 2, r);
}
