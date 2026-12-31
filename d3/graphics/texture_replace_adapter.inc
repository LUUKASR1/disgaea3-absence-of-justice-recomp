/* Texture pack for the DirectX 12 renderer (included into the adapted rsx_d3d12_backend.c).
 *
 * vp_upload_tex_slot_orig is the SDK's upload. The wrapper below runs after it: when the texture's bytes match a PNG
 * in the texture pack, the slot's resource is swapped for an RGBA8 copy of that PNG (any size). The draw path reads
 * s_d3d.vp_tex[slot].res, so the swap is visible to it. Before every upload the swap is undone, because the SDK reuses
 * t->res and assumes it still has the guest texture's size and format. A slot already used by this frame keeps its picture: the SDK
 * gives it back as it is. */
static u32 s_d3_built = 0;                                /* frames built so far. Not s_d3_frame (fast_adapter.inc), which also grows once per frame */
static double s_d3_pack_spent;                            /* seconds this frame gave to new sprite pictures */
static u32 d3_tex_full;                                   /* draws left without texture because every slot was in use */

/* The frame being recorded and the ones still on the video card may use a texture that is let go: it is released four frames later. */
static void d2_rep_later(ID3D12Resource* r)
{
    static struct { ID3D12Resource* r; u32 at; } bin[4096]; static u32 first = 0, n = 0;
    while (n && s_d3_built - bin[first].at > 4u) { bin[first].r->lpVtbl->Release(bin[first].r); first = (first + 1u) & 4095u; n--; }
    if (!r || n == 4096u) return;                         /* full: leak rather than free something in use */
    bin[(first + n) & 4095u].r = r; bin[(first + n) & 4095u].at = s_d3_built; n++;
}

/* A new map brings dozens of redrawn pictures at once: about 24 MB of them reach the card per frame, the others on the next ones. */
static u32 s_d3_rep_bytes;
static int d3_rep_room(void) { return s_d3_rep_bytes < (24u << 20); }

/* Hash of what the slot holds, the same one the packs use. Reading 4 MB for it takes about 4 ms: each frame works out up to 2 MB itself, so
 * a new character has its picture at once, and a background thread does the rest. 0: not known yet, ask again on the next frame. */
extern int d3_content_fnv(const uint8_t* p, uint32_t row, uint32_t rows, uint32_t pitch, int now, uint64_t* tag, uint64_t* raw);
static u32 s_d3_hash_bytes;
static int d3_slot_raw(VPTexSlot* t, const u8* p, u32 row, u32 rows, u32 pitch)
{
    if (!t->d3_tag || t->d3_raw_csum != t->csum || t->d3_raw_key != t->key) { t->d3_tag = 0; t->d3_raw_ok = 0; t->d3_raw_csum = t->csum; t->d3_raw_key = t->key; }
    if (t->d3_raw_ok) return 1;
    const u32 bytes = row * rows; const int now = s_d3_hash_bytes + bytes <= (2u << 20);
    const int got = d3_content_fnv(p, row, rows, pitch, now, &t->d3_tag, &t->d3_raw);
    if (got == 2) s_d3_hash_bytes += bytes;                   /* read here, not remembered */
    return t->d3_raw_ok = got != 0;
}

static int d2_rep_make(VPTexSlot* t, const uint8_t* px, u32 rw, u32 rh)
{
    s_d3_rep_bytes += rw * rh * 4u;
    D3D12_HEAP_PROPERTIES hp = {0}; hp.Type = D3D12_HEAP_TYPE_DEFAULT;
    D3D12_RESOURCE_DESC td = {0};
    td.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
    td.Width = rw; td.Height = rh; td.DepthOrArraySize = 1; td.MipLevels = 1;
    td.Format = DXGI_FORMAT_R8G8B8A8_UNORM; td.SampleDesc.Count = 1;
    td.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;
    if (FAILED(s_d3d.device->lpVtbl->CreateCommittedResource(s_d3d.device, &hp, D3D12_HEAP_FLAG_NONE, &td,
            D3D12_RESOURCE_STATE_COPY_DEST, NULL, &IID_ID3D12Resource, (void**)&t->d2_rep)))
        return 0;
    u32 pitch = (rw * 4 + 255) & ~255u;
    D3D12_HEAP_PROPERTIES hu = {0}; hu.Type = D3D12_HEAP_TYPE_UPLOAD;
    D3D12_RESOURCE_DESC bd = {0};
    bd.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
    bd.Width = (u64)pitch * rh; bd.Height = 1; bd.DepthOrArraySize = 1; bd.MipLevels = 1;
    bd.SampleDesc.Count = 1; bd.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    if (FAILED(s_d3d.device->lpVtbl->CreateCommittedResource(s_d3d.device, &hu, D3D12_HEAP_FLAG_NONE, &bd,
            D3D12_RESOURCE_STATE_GENERIC_READ, NULL, &IID_ID3D12Resource, (void**)&t->d2_rep_up))) {
        t->d2_rep->lpVtbl->Release(t->d2_rep); t->d2_rep = NULL; return 0;
    }
    void* mapped = NULL; D3D12_RANGE nr = {0, 0};
    if (FAILED(t->d2_rep_up->lpVtbl->Map(t->d2_rep_up, 0, &nr, &mapped)) || !mapped) {
        t->d2_rep_up->lpVtbl->Release(t->d2_rep_up); t->d2_rep_up = NULL;
        t->d2_rep->lpVtbl->Release(t->d2_rep); t->d2_rep = NULL; return 0;
    }
    for (u32 y = 0; y < rh; y++) memcpy((u8*)mapped + (u64)y * pitch, px + (u64)y * rw * 4, (size_t)rw * 4);
    t->d2_rep_up->lpVtbl->Unmap(t->d2_rep_up, 0, NULL);
    D3D12_TEXTURE_COPY_LOCATION dst = {0}, src = {0};
    dst.pResource = t->d2_rep; dst.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
    src.pResource = t->d2_rep_up; src.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
    src.PlacedFootprint.Footprint.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    src.PlacedFootprint.Footprint.Width = rw; src.PlacedFootprint.Footprint.Height = rh;
    src.PlacedFootprint.Footprint.Depth = 1; src.PlacedFootprint.Footprint.RowPitch = pitch;
    s_d3d.cmd_list->lpVtbl->CopyTextureRegion(s_d3d.cmd_list, &dst, 0, 0, 0, &src, NULL);
    D3D12_RESOURCE_BARRIER b = {0};
    b.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    b.Transition.pResource = t->d2_rep;
    b.Transition.StateBefore = D3D12_RESOURCE_STATE_COPY_DEST;
    b.Transition.StateAfter = D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE;
    b.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
    s_d3d.cmd_list->lpVtbl->ResourceBarrier(s_d3d.cmd_list, 1, &b);
    d2_rep_later(t->d2_rep_up); t->d2_rep_up = NULL;      /* the copy needs it only once */
    return 1;
}

static void d2_rep_free(VPTexSlot* t)
{
    if (t->d2_rep) { d2_rep_later(t->d2_rep); t->d2_rep = NULL; }
    if (t->d2_rep_up) { d2_rep_later(t->d2_rep_up); t->d2_rep_up = NULL; }
    t->d2_valid = 0;
}

static int d3_tex_slot(u32 off, u32 w, u32 h, u32 fmt, int cube, u32 mips, u32 src_pitch)
{
    extern uint8_t* vm_base;
    for (int i = 0; i < VP_TEX_SLOTS; i++) {          /* undo the swap before the SDK looks at the slot */
        VPTexSlot* s = &s_d3d.vp_tex[i];
        if (s->d2_swapped && !s->used) { s->res = s->d2_orig; s->d2_orig = NULL; s->d2_swapped = 0; }
    }
    int slot = vp_upload_tex_slot_orig(off, w, h, fmt, cube, mips, src_pitch);
    if (slot < 0 || cube || !vm_base) return slot;
    VPTexSlot* t = &s_d3d.vp_tex[slot];
    if (!t->res || t->d2_swapped) return slot;
    if (t->d2_valid && t->d2_key == t->key && t->d2_w == w && t->d2_h == h && t->d2_fmt == fmt &&
        t->d2_csum == (t->csum ^ d2_texture_epoch() ^ d2_texture_button_epoch(w, h))) {
        if (t->d2_rep) { t->d2_orig = t->res; t->res = t->d2_rep; t->d2_swapped = 1; }
        return slot;
    }
    d2_rep_free(t);
    t->d2_valid = 1; t->d2_key = t->key; t->d2_w = w; t->d2_h = h; t->d2_fmt = fmt; t->d2_csum = t->csum ^ d2_texture_epoch() ^ d2_texture_button_epoch(w, h);
    rsx_tex_layout tl;
    rsx_texture_layout_pitched(fmt, w, h, src_pitch, &tl);
    u32 basef = fmt & 0x9F;
    int rgba = (tl.fmt == RSX_TEXFMT_R8G8B8A8);
    int bc = tl.compressed;
    if (basef == 0x81 || basef == 0x8B || (!rgba && !bc)) return slot;   /* palette index / 2-channel: left alone */
    u32 rw = 0, rh = 0;
    if (!d3_slot_raw(t, vm_base + t->off, tl.face_bytes, 1, tl.face_bytes)) { t->d2_valid = 0; return slot; }
    static u32 frame; static double spent; if (frame != s_d3_built) { frame = s_d3_built; spent = 0.0; }
    if (spent > 0.006 || !d3_rep_room()) { t->d2_valid = 0; return slot; }         /* a new map brings dozens of pictures: some per frame, so the game does not stop */
    const double t0 = perf_now();
    uint8_t* px = d2_texture_replacement(vm_base + t->off, t->d3_raw, w, h, fmt & 0xFFu, &rw, &rh);
    if (!px) { if (rw == 1) t->d2_valid = 0; return slot; }      /* being opened: ask again next time */
    int ok = d2_rep_make(t, px, rw, rh);
    d2_texture_free(px); spent += perf_now() - t0;
    if (!ok) return slot;
    t->d2_rgba = 1;
    {
        D3D12_SHADER_RESOURCE_VIEW_DESC sv = {0};
        sv.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        sv.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
        sv.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
        sv.Texture2D.MipLevels = 1;
        D3D12_CPU_DESCRIPTOR_HANDLE sh;
        s_d3d.srv_heap->lpVtbl->GetCPUDescriptorHandleForHeapStart(s_d3d.srv_heap, &sh);
        sh.ptr += (u64)(1 + slot) * s_d3d.srv_inc;
        s_d3d.device->lpVtbl->CreateShaderResourceView(s_d3d.device, t->d2_rep, &sv, sh);
    }
    t->d2_orig = t->res; t->res = t->d2_rep; t->d2_swapped = 1;
    return slot;
}

/* ~5500 texture units are resolved per frame, nearly all of them already seen in it: those come from this table, without a walk over the
 * slots. The rest takes the long way once per frame. */
static int vp_upload_tex_slot(u32 off, u32 w, u32 h, u32 fmt, int cube, u32 mips, u32 src_pitch)
{
    static u16 seen[8192];                                /* slot + 1 */
    const u32 at = ((off >> 4) * 0x9E3779B1u ^ (w * 0x85EBCA6Bu + h * 0xC2B2AE35u) ^ fmt * 0x27D4EB2Fu ^ src_pitch) >> 19;
    if (seen[at]) {
        const VPTexSlot* c = &s_d3d.vp_tex[seen[at] - 1];
        if (c->used && c->res && c->key == off && c->w == w && c->h == h && c->fmt == fmt && c->cube == cube && c->src_pitch == src_pitch) return seen[at] - 1;
    }
    const double t0 = perf_now();
    const int slot = d3_tex_slot(off, w, h, fmt, cube, mips, src_pitch);
    d3_cost[D3_COST_TEX] += perf_now() - t0;
    if (slot >= 0) seen[at] = (u16)(slot + 1); else d3_tex_full++;
    return slot;
}

/* Start of a frame: no slot is in use yet. Remembers when each one was, so a full table gives away the one unused for longest, and lets go
 * of a replaced picture nobody has drawn for a minute. */
static u32 d3_tex_most;                                   /* most slots used by one frame, for the log */
static void d3_tex_frame(void)
{
    u32 n = 0;
    for (int i = 0; i < VP_TEX_SLOTS; i++) {
        VPTexSlot* t = &s_d3d.vp_tex[i];
        if (t->used) { t->used = 0; t->d3_seen = s_d3_built; n++; }
        else if (t->d2_rep && s_d3_built - t->d3_seen > 3600u) {
            if (t->d2_swapped) { t->res = t->d2_orig; t->d2_orig = NULL; t->d2_swapped = 0; }
            d2_rep_free(t);
        }
    }
    if (n > d3_tex_most) d3_tex_most = n;
    s_d3_built++; s_d3_pack_spent = 0.0; s_d3_rep_bytes = s_d3_hash_bytes = 0; d2_rep_later(NULL);
}
