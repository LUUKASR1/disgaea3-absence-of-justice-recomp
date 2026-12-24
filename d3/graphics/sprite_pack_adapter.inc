/* Redrawn sprites from a texture pack (included into the adapted rsx_d3d12_backend.c).
 *
 * The sprites of the game are sheets of colour numbers drawn through a palette of 16 colours. A pack has the finished picture of a sheet
 * in one palette, so its key is the hash of the numbers followed by the 16 colours in use (tools/pack_vita.py writes the same key). When
 * a draw has a picture, its texture unit 0 gets the picture instead of the numbers and the pixel program takes mode 4: colours as they
 * come. The game's own data is not touched, and a sheet without a picture is drawn as always. */
extern int d3_pack_sprites(void);
extern int d3_pack_has(uint64_t key);
extern uint8_t* d3_pack_get(uint64_t key, uint32_t* w, uint32_t* h);
#define D3_PACK_MAX 224                                   /* pictures kept on the video card: 768x768, about 2.3 MB each */
static struct { u64 key; VPTexSlot t; u32 used; } s_d3_pack[D3_PACK_MAX];
static u32 s_d3_pack_frame;

static u64 d3_pack_fnv(u64 x, const u8* p, u32 n) { for (u32 i = 0; i < n; i++) { x ^= p[i]; x *= 1099511628211ull; } return x; }

static ID3D12Resource* d3_pack_sprite(D3D12DrawRecord* dr, VPTexSlot* t)
{
    extern uint8_t* vm_base;
    if (!d3_pack_sprites() || !dr->d3_pal || !dr->tex[1].set || !dr->tex[1].off || !vm_base) return NULL;
    const u32 w = dr->tex[0].w, h = dr->tex[0].h;
    if (w < 16u || h < 16u || w > 1024u || h > 1024u) return NULL;
    if (!t->d3_sheet || t->d3_sheet_csum != t->csum || t->d3_sheet_key != t->key) {
        const u32 pitch = dr->tex[0].src_pitch > w ? dr->tex[0].src_pitch : w; const u8* p = vm_base + t->off; u64 x = 1469598103934665603ull;
        for (u32 y = 0; y < h; y++) x = d3_pack_fnv(x, p + (u64)y * pitch, w);
        t->d3_sheet = x; t->d3_sheet_csum = t->csum; t->d3_sheet_key = t->key;
    }
    u8 rgba[64]; const u8* p = vm_base + dr->tex[1].off + (dr->d3_pal - 1u);
    for (int i = 0; i < 16; i++) { rgba[i * 4] = p[i * 4 + 1]; rgba[i * 4 + 1] = p[i * 4 + 2]; rgba[i * 4 + 2] = p[i * 4 + 3]; rgba[i * 4 + 3] = p[i * 4]; }
    const u64 key = d3_pack_fnv(t->d3_sheet, rgba, 64);
    { static int say = -1; static u64 told[512]; static int n = 0; if (say < 0) say = getenv("D3_PACK_LOG") ? 1 : 0;
      if (say && n < 512) { int k = 0; while (k < n && told[k] != key) k++; if (k == n) { told[n++] = key; printf("[pack] %016llx sheet %016llx %ux%u %s\n", (unsigned long long)key, (unsigned long long)t->d3_sheet, w, h, d3_pack_has(key) ? "yes" : "no"); } } }
    if (!d3_pack_has(key)) return NULL;
    int old = 0;
    for (int i = 0; i < D3_PACK_MAX; i++) {
        if (s_d3_pack[i].key == key && s_d3_pack[i].t.d2_rep) { s_d3_pack[i].used = s_d3_pack_frame; return s_d3_pack[i].t.d2_rep; }
        if (!s_d3_pack[i].t.d2_rep) { if (s_d3_pack[old].t.d2_rep) old = i; } else if (s_d3_pack[old].t.d2_rep && s_d3_pack[i].used < s_d3_pack[old].used) old = i;
    }
    if (s_d3_pack[old].t.d2_rep && s_d3_pack_frame - s_d3_pack[old].used < 2u) return NULL;      /* all of them on the screen */
    uint32_t pw = 0, ph = 0; uint8_t* px = d3_pack_get(key, &pw, &ph);
    if (!px) return NULL;                                                                        /* being opened by the other thread */
    if (s_d3_pack[old].t.d2_rep) d2_rep_free(&s_d3_pack[old].t);
    s_d3_pack[old].key = 0;
    if (d2_rep_make(&s_d3_pack[old].t, px, pw, ph)) { s_d3_pack[old].key = key; s_d3_pack[old].used = s_d3_pack_frame; }
    d2_texture_free(px);
    return s_d3_pack[old].t.d2_rep;
}

/* The filter of this draw becomes "picture": see d3_direct in hd_filter_adapter.inc. */
static void d3_pack_mode(const D3D12DrawRecord* dr)
{
    if (s_d3d.vp_fpcb_mapped) *(float*)((char*)s_d3d.vp_fpcb_mapped + ((u64)s_d3d.vp_parity * MAX_DRAWS + dr->cb_slot) * VP_FPCB_STRIDE + 19 * 4) = 4.0f;
}
