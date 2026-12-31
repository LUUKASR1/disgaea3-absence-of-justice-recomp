/* Redrawn sprites from a texture pack (included into the adapted rsx_d3d12_backend.c).
 *
 * The sprites of the game are sheets of colour numbers drawn through a palette of 16 colours. A pack has the finished picture of a sheet
 * in one palette, so its key is the hash of the numbers followed by the 16 colours in use (tools/pack_vita.py writes the same key). When
 * a draw has a picture, its texture unit 0 gets the picture instead of the numbers and the pixel program takes mode 4: colours as they
 * come. The game's own data is not touched, and a sheet without a picture is drawn as always.
 *
 * A sprite must not change from the drawn picture to the original and back, so: the pictures are brought to the card ahead of time, in the
 * frames with nothing else to load (d3_pack_ahead), as many as the card has room for; and a sheet that is known in one palette and shows up
 * in a lighter, darker or tinted version of it (a hit, a fade) keeps its picture, recoloured the same way (d3_pack_tinted). */
extern int d3_pack_sprites(void);
extern int d3_pack_has(uint64_t key);
extern uint8_t* d3_pack_get(uint64_t key, uint32_t* w, uint32_t* h);
extern uint8_t* d3_pack_get_later(uint64_t key, uint32_t* w, uint32_t* h);
extern uint64_t d3_pack_sprite_key(unsigned i);           /* i-th sprite of the pack, 0 after the last */
extern unsigned d3_vram_mb(void* device);
#define D3_PACK_MAX 1536                                  /* pictures kept on the video card: 768x768, about 2.3 MB each */
#define D3_PACK_HASH 4096u
static struct { u64 key, bytes; VPTexSlot t; u32 used; int next; } s_d3_pack[D3_PACK_MAX];
static int s_d3_pack_head[D3_PACK_HASH], s_d3_pack_n;     /* chains hold index + 1 */
static u64 s_d3_pack_room, s_d3_pack_bytes;
static float s_d3_pack_tint[8];                           /* of the sprite just resolved: rgb x scale + bias */
static struct { u32 hit, wait, tint, none; } s_d3_pack_log;

static u64 d3_pack_fnv(u64 x, const u8* p, u32 n) { for (u32 i = 0; i < n; i++) { x ^= p[i]; x *= 1099511628211ull; } return x; }

/* A card with 10 GB or more keeps the whole pack, smaller ones up to a sixth of their memory. */
static u64 d3_pack_room(void)
{
    if (!s_d3_pack_room) {
        const unsigned mb = d3_vram_mb(s_d3d.device), sixth = mb / 6u, room = mb >= 9500u ? 4096u : sixth < 400u ? 400u : sixth;
        s_d3_pack_room = (u64)room << 20;
        fprintf(stderr, "[pack] video memory %u MB: up to %u MB of pictures on the card\n", mb, room);
    }
    return s_d3_pack_room;
}
static int d3_pack_find(u64 key)
{
    for (int i = s_d3_pack_head[key & (D3_PACK_HASH - 1u)]; i; i = s_d3_pack[i - 1].next) if (s_d3_pack[i - 1].key == key) return i - 1;
    return -1;
}
/* Takes the picture unused for longest off the card. The list stays without holes. */
static int d3_pack_drop(void)
{
    int at = -1;
    for (int i = 0; i < s_d3_pack_n; i++) if (s_d3_built - s_d3_pack[i].used >= 2u && (at < 0 || s_d3_pack[i].used < s_d3_pack[at].used)) at = i;
    if (at < 0) return 0;                                                                        /* all of them on the screen */
    int* p = &s_d3_pack_head[s_d3_pack[at].key & (D3_PACK_HASH - 1u)];
    while (*p != at + 1) p = &s_d3_pack[*p - 1].next;
    *p = s_d3_pack[at].next;
    s_d3_pack_bytes -= s_d3_pack[at].bytes; d2_rep_free(&s_d3_pack[at].t);
    const int last = --s_d3_pack_n;
    if (at != last) {
        p = &s_d3_pack_head[s_d3_pack[last].key & (D3_PACK_HASH - 1u)];
        while (*p != last + 1) p = &s_d3_pack[*p - 1].next;
        s_d3_pack[at] = s_d3_pack[last]; *p = at + 1;
    }
    memset(&s_d3_pack[last], 0, sizeof s_d3_pack[last]);
    return 1;
}
static int d3_pack_put(u64 key, const uint8_t* px, u32 w, u32 h)
{
    const u64 bytes = (u64)w * h * 4u;
    while (s_d3_pack_n == D3_PACK_MAX || (s_d3_pack_n && s_d3_pack_bytes + bytes > d3_pack_room())) if (!d3_pack_drop()) return -1;
    const int at = s_d3_pack_n;
    const double t0 = perf_now();
    const int ok = d2_rep_make(&s_d3_pack[at].t, px, w, h);
    s_d3_pack_spent += perf_now() - t0; d3_cost[D3_COST_PACK] += perf_now() - t0;
    if (!ok) return -1;
    s_d3_pack[at].key = key; s_d3_pack[at].bytes = bytes; s_d3_pack[at].used = s_d3_built; s_d3_pack_bytes += bytes;
    s_d3_pack[at].next = s_d3_pack_head[key & (D3_PACK_HASH - 1u)]; s_d3_pack_head[key & (D3_PACK_HASH - 1u)] = at + 1;
    s_d3_pack_n = at + 1;
    return at;
}

/* Once per frame, after its own pictures: one more of the pack, if this frame had nothing to open. */
static void d3_pack_ahead(void)
{
    static u64 asked[8]; static unsigned next = 0; static int said = 0;
    if (!d3_pack_sprites() || s_d3_pack_spent > 0.0005 || s_d3_pack_n >= D3_PACK_MAX - 32 || s_d3_pack_bytes + (48u << 20) > d3_pack_room()) return;
    int open = 0, put = 0;
    for (int i = 0; i < 8; i++) {
        if (!asked[i]) { const u64 k = d3_pack_sprite_key(next); if (!k) continue; next++; if (d3_pack_find(k) >= 0) continue; asked[i] = k; }
        open++;
        if (d3_pack_find(asked[i]) >= 0) { asked[i] = 0; continue; }
        if (put) continue;
        uint32_t w = 0, h = 0; uint8_t* px = d3_pack_get_later(asked[i], &w, &h);
        if (px) { d3_pack_put(asked[i], px, w, h); d2_texture_free(px); asked[i] = 0; put = 1; }
        else if (!w) asked[i] = 0;                                                               /* unusable */
    }
    if (!open && !said) { said = 1; fprintf(stderr, "[pack] %d pictures on the card ahead of time\n", s_d3_pack_n); }
}

/* The palettes in which a sheet has a picture, learned while playing. */
typedef struct { u64 sheet, key; u8 pal[64]; } D3PackKnown;
static D3PackKnown s_d3_known[2048];
static void d3_pack_learn(u64 sheet, u64 key, const u8* pal)
{
    for (u32 i = 0; i < 8; i++) {
        D3PackKnown* k = &s_d3_known[(sheet + i) & 2047u];
        if (k->key == key) return;
        if (!k->key || i == 7) { k->sheet = sheet; k->key = key; memcpy(k->pal, pal, 64); return; }
    }
}
/* now = known x scale + bias, channel by channel over the 16 colours. Only a close fit counts: another colour set of the same character
 * (the ranks of a monster) is not a tint of the first one, and stays with the game's own art. */
static int d3_pack_fit(const u8* known, const u8* now, float* out, float* error)
{
    float worst = 0.0f;
    for (int c = 0; c < 3; c++) {
        float n = 0, sx = 0, sy = 0, sxx = 0, sxy = 0;
        for (int i = 0; i < 16; i++) {
            const int a = known[i * 4 + 3], b = now[i * 4 + 3];
            if (abs(a - b) > 8) return 0;
            if (a < 16) continue;
            const float x = known[i * 4 + c] / 255.0f, y = now[i * 4 + c] / 255.0f; n++; sx += x; sy += y; sxx += x * x; sxy += x * y;
        }
        if (n < 3) return 0;
        const float d = n * sxx - sx * sx; float s = d > 0.0005f * n * n ? (n * sxy - sx * sy) / d : 1.0f;
        if (s < 0.0f) s = 0.0f;
        if (s > 4.0f) s = 4.0f;
        const float b = (sy - s * sx) / n;
        for (int i = 0; i < 16; i++) if (known[i * 4 + 3] >= 16) {
            float e = known[i * 4 + c] / 255.0f * s + b; e = e < 0 ? 0 : e > 1 ? 1 : e; e = fabsf(e - now[i * 4 + c] / 255.0f); if (e > worst) worst = e;
        }
        out[c] = s; out[4 + c] = b;
    }
    *error = worst;
    return worst < 0.045f;
}
/* The picture on the card, brought now if it is ready. -1: still being opened by the other threads. A frame gives 6 ms and 24 MB at most. */
static int d3_pack_bring(u64 key)
{
    int at = d3_pack_find(key);
    if (at < 0) {
        uint32_t w = 0, h = 0; uint8_t* px = s_d3_pack_spent < 0.006 && d3_rep_room() ? d3_pack_get(key, &w, &h) : NULL;
        if (px) { at = d3_pack_put(key, px, w, h); d2_texture_free(px); }
    }
    if (at >= 0) s_d3_pack[at].used = s_d3_built;
    return at;
}
static ID3D12Resource* d3_pack_tinted(u64 sheet, const u8* now)
{
    u64 best = 0; float least = 1.0f, fit[8] = {0};
    for (u32 i = 0; i < 8; i++) {
        const D3PackKnown* k = &s_d3_known[(sheet + i) & 2047u]; float e = 1.0f;
        if (!k->key || k->sheet != sheet || !d3_pack_fit(k->pal, now, fit, &e) || e >= least) continue;
        best = k->key; least = e; memcpy(s_d3_pack_tint, fit, sizeof fit);
    }
    const int at = best ? d3_pack_bring(best) : -1;
    return at < 0 ? NULL : s_d3_pack[at].t.d2_rep;
}

/* A sheet without a picture in the palette in use, looked at once: the other palettes next to it may have one. Those are learned, so a
 * character that was only seen lighter, darker or tinted gets its picture too, and the log says what was found. */
static void d3_pack_look(u64 sheet, const u8* now, const D3D12DrawRecord* dr, u32 w, u32 h)
{
    static u64 seen[1024]; static u32 told; extern uint8_t* vm_base;
    const u64 id = d3_pack_fnv(sheet, now, 64) | 1u; u32 at = (u32)(id >> 20) & 1023u;
    for (int i = 0; i < 8; i++, at = (at + 1u) & 1023u) { if (seen[at] == id) return; if (!seen[at]) break; }
    seen[at] = id;
    if (dr->tex[1].w != 256u || (dr->tex[1].src_pitch && dr->tex[1].src_pitch != 1024u)) return;
    const u32 rows = dr->tex[1].h < 64u ? dr->tex[1].h : 64u; u32 found = 0; float least = 9.0f; const u8* p = vm_base + dr->tex[1].off;
    for (u32 k = 0; k < rows * 16u; k++, p += 64) {
        u8 q[64]; for (int i = 0; i < 16; i++) { q[i * 4] = p[i * 4 + 1]; q[i * 4 + 1] = p[i * 4 + 2]; q[i * 4 + 2] = p[i * 4 + 3]; q[i * 4 + 3] = p[i * 4]; }
        const u64 key = d3_pack_fnv(sheet, q, 64); if (!d3_pack_has(key)) continue;
        float fit[8], e = 9.0f; d3_pack_fit(q, now, fit, &e); if (e < least) least = e;
        found++; d3_pack_learn(sheet, key, q);
    }
    if (told < 150u) { told++; fprintf(stderr, "[pack] sem imagem: folha=%016llx paleta=%016llx %ux%u, linha %u de %u, outras paletas com imagem=%u diferenca=%.3f\n", (unsigned long long)sheet,
            (unsigned long long)(d3_pack_fnv(1469598103934665603ull, now, 64)), w, h, (dr->d3_pal - 1u) / 1024u, dr->tex[1].h, found, found ? least : 0.0f); }
}

static ID3D12Resource* d3_pack_sprite(D3D12DrawRecord* dr, VPTexSlot* t)
{
    static const float same[8] = {1, 1, 1, 0, 0, 0, 0, 0};
    extern uint8_t* vm_base;
    if (!d3_pack_sprites() || !dr->d3_pal || !dr->tex[1].set || !dr->tex[1].off || !vm_base) return NULL;
    const u32 w = dr->tex[0].w, h = dr->tex[0].h;
    if (w < 16u || h < 16u || w > 1024u || h > 1024u) return NULL;
    if (!d3_slot_raw(t, vm_base + t->off, w, h, dr->tex[0].src_pitch > w ? dr->tex[0].src_pitch : w)) { s_d3_pack_log.wait++; return NULL; }
    u8 rgba[64]; const u8* p = vm_base + dr->tex[1].off + (dr->d3_pal - 1u);
    for (int i = 0; i < 16; i++) { rgba[i * 4] = p[i * 4 + 1]; rgba[i * 4 + 1] = p[i * 4 + 2]; rgba[i * 4 + 2] = p[i * 4 + 3]; rgba[i * 4 + 3] = p[i * 4]; }
    const u64 key = d3_pack_fnv(t->d3_raw, rgba, 64);
    { static int say = -1; static u64 told[512]; static int n = 0; if (say < 0) say = getenv("D3_PACK_LOG") ? 1 : 0;
      if (say && n < 512) { int k = 0; while (k < n && told[k] != key) k++; if (k == n) { told[n++] = key; printf("[pack] %016llx sheet %016llx %ux%u %s\n", (unsigned long long)key, (unsigned long long)t->d3_raw, w, h, d3_pack_has(key) ? "yes" : "no"); } } }
    memcpy(s_d3_pack_tint, same, sizeof same);
    if (!d3_pack_has(key)) {
        d3_pack_look(t->d3_raw, rgba, dr, w, h);
        ID3D12Resource* const art = d3_pack_tinted(t->d3_raw, rgba);
        if (art) s_d3_pack_log.tint++; else s_d3_pack_log.none++;
        return art;
    }
    d3_pack_learn(t->d3_raw, key, rgba);
    const int at = d3_pack_bring(key);
    if (at < 0) { s_d3_pack_log.wait++; return NULL; }
    s_d3_pack_log.hit++;
    return s_d3_pack[at].t.d2_rep;
}

/* The filter of this draw becomes "picture": see d3_direct in hd_filter_adapter.inc. */
static void d3_pack_mode(const D3D12DrawRecord* dr)
{
    if (!s_d3d.vp_fpcb_mapped) return;
    float* const k = (float*)((char*)s_d3d.vp_fpcb_mapped + ((u64)s_d3d.vp_parity * MAX_DRAWS + dr->cb_slot) * VP_FPCB_STRIDE);
    k[19] = 4.0f; memcpy(k + 20, s_d3_pack_tint, sizeof s_d3_pack_tint);       /* constants 0 and 1: the palette arithmetic, unused by a picture */
}
