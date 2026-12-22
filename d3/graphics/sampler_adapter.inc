/* Disgaea 3: guest texture filter/wrap as static samplers s4..s15 (ps_5_0 stops at s15, so the common pairs only).
 * s4..s11: bit0 linear, bit1 U clamps (else repeats), bit2 V clamps. s12/13 mirrored, s14/15 transparent border;
 * bit0 is again linear. The register of each unit is part of the pipeline key. */
static u32 d3_sampler_id(const rsx_state* st, u32 u)
{
    if (!st || u >= 4) return 4;
    const rsx_texture_state* t = &st->textures[u];
    const u32 mag = (t->filter >> 24) & 7u, wu = t->address & 0xFu, wv = (t->address >> 8) & 0xFu;
    const u32 linear = mag == 2u;
    if (wu == 2u || wv == 2u) return 12u + linear;
    if (wu == 4u || wv == 4u) return 14u + linear;
    return 4u + linear + (wu != 1u ? 2u : 0u) + (wv != 1u ? 4u : 0u);
}

static u32 dr_sampler_key(const D3D12DrawRecord* dr)
{
    u32 k = 0;
    for (u32 u = 0; u < 4; u++) k |= (dr->tex[u].set ? (dr->tex[u].samp & 0xFu) : 4u) << (8u + 4u * u);
    return k;
}

static void d3_apply_samplers(char* hlsl, size_t cap, u32 key)
{
    for (u32 u = 0; u < 4; u++) {
        const u32 id = (key >> (8u + 4u * u)) & 0xFu;
        char from[24], to[24];
        if (id < 4u) continue;
        snprintf(from, sizeof from, "rsx_samp[%u]", u);
        snprintf(to, sizeof to, "rsx_samp[%u]", id);
        hlsl_replace_all(hlsl, cap, from, to);
    }
}

/* s0..s3 stay as the renderer set them, for its own built-in shaders. */
static void d3_guest_samplers(D3D12_STATIC_SAMPLER_DESC* samp)
{
    for (u32 i = 4; i < 16; i++) {
        D3D12_TEXTURE_ADDRESS_MODE u, v;
        memset(&samp[i], 0, sizeof samp[i]);
        if (i >= 14)      u = v = D3D12_TEXTURE_ADDRESS_MODE_BORDER;
        else if (i >= 12) u = v = D3D12_TEXTURE_ADDRESS_MODE_MIRROR;
        else {
            u = ((i - 4u) & 2u) ? D3D12_TEXTURE_ADDRESS_MODE_CLAMP : D3D12_TEXTURE_ADDRESS_MODE_WRAP;
            v = ((i - 4u) & 4u) ? D3D12_TEXTURE_ADDRESS_MODE_CLAMP : D3D12_TEXTURE_ADDRESS_MODE_WRAP;
        }
        samp[i].Filter = (i & 1u) ? D3D12_FILTER_MIN_MAG_MIP_LINEAR : D3D12_FILTER_MIN_MAG_MIP_POINT;
        samp[i].AddressU = u; samp[i].AddressV = v; samp[i].AddressW = v;
        samp[i].BorderColor = D3D12_STATIC_BORDER_COLOR_TRANSPARENT_BLACK;
        samp[i].MaxLOD = D3D12_FLOAT32_MAX;
        samp[i].ShaderRegister = i;
        samp[i].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
    }
}
