/* Menos trabalho por desenho (incluido no rsx_d3d12_backend.c adaptado).
 *
 * Um mapa 3D manda ~2300 desenhos por quadro. Os blocos usam as mesmas constantes, menos a matriz c256..c259; copiar o banco inteiro (8 KB)
 * para cada um era boa parte do quadro. A matriz vai como constante de raiz (b2, depois de d3_fix) e o banco e compartilhado.
 * D3_LENTO=1 volta ao caminho antigo, para comparar. */
#include <immintrin.h>
static int d3_slow(void) { static int v = -1; if (v < 0) v = getenv("D3_LENTO") != NULL; return v; }
extern int d3_pack_sprites(void);
static u32 s_d3_frame;                                               /* grows when the halves of the per-frame buffers swap */
static float (*s_d3_mats)[16]; static u8* s_d3_own;                  /* [2 halves][MAX_DRAWS] */

/* The shader reads its matrix by fixed numbers only: it can live outside the bank. */
static int d3_own_matrix(const char* hlsl)
{
    if (d3_slow() || !strstr(hlsl, "vp_c[256]")) return 0;
    for (const char* p = strstr(hlsl, "vp_c["); p; p = strstr(p + 5, "vp_c[")) if (p[5] < '0' || p[5] > '9') return 0;
    return 1;
}
static void d3_upload_constants(u32 slot, int vs_idx, const rsx_state* st, const float* tail, const float* fp)
{
    const float (*vp)[4] = st->vertex_constants;
    enum { BANK = RSX_MAX_VERTEX_CONSTANTS * 16u, FP = (20 + 64 * 4) * 4 };
    static u8 vp_copy[BANK + 32], fp_copy[FP]; static u32 owner, last, frame = ~0u; static u32 lo = 0, hi = RSX_MAX_VERTEX_CONSTANTS - 1; /* registers written since the bank was last known to match the owner's */
    if (!s_d3_mats) { s_d3_mats = (float(*)[16])calloc(2 * MAX_DRAWS, 64); s_d3_own = (u8*)calloc(2, MAX_DRAWS); if (!s_d3_mats || !s_d3_own) exit(1); }
    const u32 at = (u32)(s_d3d.vp_parity & 1) * MAX_DRAWS + slot;
    const int own = vs_idx >= 0 && vs_idx < s_d3d.vp_vs_n && s_d3d.vp_vs[vs_idx].d3_own;
    s_d3_own[at] = (u8)own; if (own) memcpy(s_d3_mats[at], vp[256], 64);
    if (st->vertex_constants_dirty) { if (st->vertex_constants_lo < lo) lo = st->vertex_constants_lo; if (st->vertex_constants_hi > hi) hi = st->vertex_constants_hi;
        ((rsx_state*)st)->vertex_constants_dirty = 0; }
    /* A sprite may get the picture of a texture pack when the frame is built, and that is written in its constants (d3_pack_mode). Shared, the
     * neighbours without a picture took theirs for one: characters vanished or came out in wrong colours. With a pack, each sprite has its own. */
    const int solo = (s_d3d.draws[slot].tex[0].fmt & 0x9Fu) == 0x81u && d3_pack_sprites();
    int same = !solo && frame == s_d3_frame && slot > last && owner < slot && !memcmp(vp_copy + BANK, tail, 32) && !memcmp(fp_copy, fp, FP);
    if (same && lo <= hi) for (u32 i = lo; same && i <= hi; i++) { if (own && i == 256) { i = 259; continue; }
        same = _mm_movemask_epi8(_mm_cmpeq_epi32(_mm_loadu_si128((const __m128i*)(vp_copy + i * 16)), _mm_loadu_si128((const __m128i*)vp[i]))) == 0xFFFF; }
    if (same) { s_d3d.draws[slot].cb_slot = owner; last = slot; if (own && lo <= 259 && hi >= 256) { lo = 256; hi = 259; } else { lo = RSX_MAX_VERTEX_CONSTANTS; hi = 0; } return; }
    s_d3d.draws[slot].cb_slot = slot; owner = last = slot; frame = s_d3_frame; lo = RSX_MAX_VERTEX_CONSTANTS; hi = 0;
    memcpy(vp_copy, vp, BANK); memcpy(vp_copy + BANK, tail, 32); memcpy(fp_copy, fp, FP);
    if (solo) frame = ~0u;                                            /* and nobody after it uses these */
    if (s_d3d.vp_fpcb_mapped) memcpy((char*)s_d3d.vp_fpcb_mapped + (u64)at * VP_FPCB_STRIDE, fp, FP);
    memcpy((char*)s_d3d.vp_cb_mapped + (u64)at * VP_CB_STRIDE, vp_copy, BANK + 32);
}
static void d3_matrix_draw(u32 d)
{
    const u32 at = (u32)(s_d3d.vp_parity & 1) * MAX_DRAWS + d;
    if (s_d3_own && s_d3_own[at]) s_d3d.cmd_list->lpVtbl->SetGraphicsRoot32BitConstants(s_d3d.cmd_list, 3, 16, s_d3_mats[at], 16);
}

/* Vertices: what does not change inside one upload is worked out once. */
static struct { __m128 base[16]; const rsx_state* st; int n, ok; struct { int slot, type, count; u32 off, stride; int local; u32 page; const u8* at; } a[16]; } s_d3_vtx;
static void d3_vertex_prepare(const rsx_state* st)
{
    s_d3_vtx.ok = 0; extern uint8_t* vm_base; if (!st || !vm_base || d3_slow()) return;
    memcpy(s_d3_vtx.base, st->vertex_data4f, 256); s_d3_vtx.st = st; s_d3_vtx.n = 0;
    for (int i = 0; i < 16; i++) { const rsx_vertex_attrib* a = &st->vertex_attribs[i]; if (!a->enabled || !a->stride) continue;
        const u32 op = (st->frequency_divider_op >> i) & 1u; const int k = s_d3_vtx.n++; const u32 n = a->size ? a->size : 4;
        s_d3_vtx.a[k].slot = i; s_d3_vtx.a[k].count = n > 4 ? 4 : (int)n; s_d3_vtx.a[k].off = a->offset & 0x7FFFFFFFu; s_d3_vtx.a[k].stride = a->stride;
        s_d3_vtx.a[k].local = !(a->offset & 0x80000000u); s_d3_vtx.a[k].page = ~0u; s_d3_vtx.a[k].at = NULL;
        s_d3_vtx.a[k].type = (a->frequency == 0 || (a->frequency == 1 && !op)) && (a->type == 2 || a->type == 4) ? (int)a->type : 0; }      /* 0: the general reader */
    s_d3_vtx.ok = 1;
}
/* 256 bytes, spelled out: the compiler turned the built-in copy into "rep movsb", which takes longer to start than to copy this little. */
static inline __attribute__((always_inline)) void d3_copy_vertex(void* to, const void* from)
{
    float* t = (float*)to; const float* f = (const float*)from;
    for (int i = 0; i < 64; i += 16) {
        const __m128 a = _mm_loadu_ps(f + i), b = _mm_loadu_ps(f + i + 4), c = _mm_loadu_ps(f + i + 8), d = _mm_loadu_ps(f + i + 12);
        _mm_storeu_ps(t + i, a); _mm_storeu_ps(t + i + 4, b); _mm_storeu_ps(t + i + 8, c); _mm_storeu_ps(t + i + 12, d); }
}
static int d3_vertex_read(const rsx_state* st, u32 vi, void* out)
{
    extern uint8_t* vm_base; extern u32 cellGcmResolveLocated(int, u32);
    if (!s_d3_vtx.ok || st != s_d3_vtx.st) return 0;
    union { __m128 v[16]; float f[16][4]; u32 u[16][4]; } c; d3_copy_vertex(&c, s_d3_vtx.base);
    for (int k = 0; k < s_d3_vtx.n; k++) {
        const int i = s_d3_vtx.a[k].slot, n = s_d3_vtx.a[k].count;
        if (!s_d3_vtx.a[k].type) { rsx_fetch_attrib(st, i, vi, c.f[i]); continue; }
        const u32 off = s_d3_vtx.a[k].off + vi * s_d3_vtx.a[k].stride, page = off >> 20;
        if (page != s_d3_vtx.a[k].page) {                                                  /* the map is linear inside 1 MB */
            const u32 ea = cellGcmResolveLocated(s_d3_vtx.a[k].local, off); if (ea < (off & 0xFFFFFu)) { rsx_fetch_attrib(st, i, vi, c.f[i]); continue; }
            s_d3_vtx.a[k].page = page; s_d3_vtx.a[k].at = vm_base + (ea - (off & 0xFFFFFu)); }
        const u8* p = s_d3_vtx.a[k].at + (off & 0xFFFFFu);
        if (s_d3_vtx.a[k].type == 2) for (int j = 0; j < n; j++) { u32 w; memcpy(&w, p + j * 4, 4); c.u[i][j] = __builtin_bswap32(w); }
        else for (int j = 0; j < n; j++) c.f[i][j] = p[j] / 255.0f;
    }
    d3_copy_vertex(out, &c);
    return 1;
}
