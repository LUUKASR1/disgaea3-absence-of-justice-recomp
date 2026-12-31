/* Disgaea 3 HD texture filters (included into the adapted rsx_d3d12_backend.c).
 *
 * The game draws every image with two fragment programs: one for palette-indexed sprites (8-bit index + 256-colour
 * palette, 43 constants, its own four-tap bilinear) and one for everything else (one texture times the vertex colour).
 * Both get an early exit, chosen per draw through the unused fp_alpha.w, so F1 switches it live:
 *   1  HD: edge directed reconstruction (xBR level 2, Hyllian's algorithm, MIT) with colour-aware smoothing
 *   2  pixel perfect: hard texels with one antialiased screen pixel between them
 *   3  bicubic (Catmull-Rom without ringing), for painted textures: scenery, backgrounds, interface, glows
 * Colours are filtered premultiplied, so transparent texels never darken an outline. */
static const char* const d3_hd_source_sprite =
    "float4 d3_tx(float2 p, float2 size) {\n"
    "    int2 q = int2(clamp(p, float2(0, 0), size - 1.0));\n"
    "    uint w, h; rsx_tex[1].GetDimensions(w, h);\n"
    "    float i = rsx_tex[0].Load(int3(q, 0)).x + fp_constants[0].z * fp_constants[3].x;\n"   /* 16-colour palette number */
    "    i = floor(abs((i - i * fp_constants[4].x) * fp_constants[6].x)) * fp_constants[10].x;\n"
    "    int2 at = clamp(int2(i * w + 0.01, fp_constants[11].x * h), int2(0, 0), int2(w, h) - 1);\n"
    "    float4 c = rsx_tex[1].Load(int3(at, 0));\n"
    "    return float4(c.rgb * c.a, c.a);\n"
    "}\n";
/* A picture of a texture pack in the place of the sheet: four bilinear taps, colours weighed by their opacity. */
static const char* const d3_hd_direct =
    "float4 d3_direct(float2 uv, float2 gx, float2 gy) {\n"
    "    uint w, h; rsx_tex[0].GetDimensions(w, h); float2 size = float2(w, h); float4 sum = 0.0;\n"
    "    [unroll] for (int k = 0; k < 4; k++) {\n"
    "        float2 t = (uv + gx * ((k & 1) * 0.5 - 0.25) + gy * ((k >> 1) * 0.5 - 0.25)) * size - 0.5, b = floor(t), f = t - b;\n"
    "        [unroll] for (int j = 0; j < 4; j++) {\n"
    "            float2 o = float2(j & 1, j >> 1), m = o * f + (1.0 - o) * (1.0 - f);\n"
    "            float4 c = rsx_tex[0].Load(int3(int2(clamp(b + o, float2(0, 0), size - 1.0)), 0));\n"
    "            sum += float4(c.rgb * c.a, c.a) * (m.x * m.y * 0.25);\n"
    "        }\n"
    "    }\n"
    "    return sum.a > 0.002 ? float4(saturate(sum.rgb / sum.a * fp_constants[0].rgb + fp_constants[1].rgb), sum.a) : 0.0;\n"   /* d3_pack_mode */
    "}\n";
/* Not magnified: the game's own bilinear. */
static const char* const d3_hd_small_sprite =
    "float4 d3_small(float2 uv, float2 gx, float2 gy, float2 t, float2 size) { return d3_pixel(t, size, 1.0); }\n";
static const char* const d3_hd_small_image =
    "float4 d3_small(float2 uv, float2 gx, float2 gy, float2 t, float2 size) {\n"
    "    float4 c = 0.0;\n"                                      /* four taps: HD replacements have no mipmaps */
    "    [unroll] for (int k = 0; k < 4; k++)\n"
    "        c += 0.25 * rsx_tex[0].SampleGrad(rsx_samp[0], uv + gx * ((k & 1) * 0.5 - 0.25) + gy * ((k >> 1) * 0.5 - 0.25), gx * 0.5, gy * 0.5);\n"
    "    return float4(c.rgb * c.a, c.a);\n"
    "}\n";
static const char* const d3_hd_source_image =
    "float4 d3_tx(float2 p, float2 size) {\n"
    "    float4 c = rsx_tex[0].SampleLevel(rsx_samp[D3_POINT], (p + 0.5) / size, 0);\n"
    "    return float4(c.rgb * c.a, c.a);\n"
    "}\n";
static const char* const d3_hd_common =
    "float d3_lum(float4 c) { return c.a > 0.25 ? 255.0 * dot(c.rgb / c.a, float3(0.299, 0.587, 0.114)) : -220.0; }\n"
    "float4 d3_df(float4 a, float4 b) { return abs(a - b); }\n"
    "float4 d3_eq(float4 a, float4 b) { return 1.0 - step(15.0, abs(a - b)); }\n"
    "float4 d3_ne(float4 a, float4 b) { return step(0.001, abs(a - b)); }\n"
    "float4 d3_smooth(float2 t, float2 size, float4 e) {\n"
    "    float2 b = floor(t - 0.5); float2 f = t - 0.5 - b;\n"
    "    float4 sum = 0.0; float ws = 0.0;\n"
    "    [unroll] for (int k = 0; k < 4; k++) {\n"
    "        float2 o = float2(k & 1, k >> 1);\n"
    "        float4 c = d3_tx(b + o, size);\n"
    "        float2 m = o * f + (1.0 - o) * (1.0 - f);\n"
    "        float4 d = abs(c - e);\n"
    "        float w = m.x * m.y * saturate(2.0 - ((d.r + d.g + d.b) * 255.0 + step(0.1, d.a) * 999.0) / 60.0);\n"
    "        sum += c * w; ws += w;\n"
    "    }\n"
    "    return ws > 0.001 ? sum / ws : e;\n"
    "}\n"
    "float4 d3_pixel(float2 t, float2 size, float scale) {\n"
    "    float2 b = floor(t - 0.5); float2 f = saturate((t - 1.0 - b) * scale + 0.5);\n"
    "    return lerp(lerp(d3_tx(b, size), d3_tx(b + float2(1, 0), size), f.x),\n"
    "                lerp(d3_tx(b + float2(0, 1), size), d3_tx(b + float2(1, 1), size), f.x), f.y);\n"
    "}\n"
    "float4 d3_cubic(float2 t, float2 size) {\n"
    "    float2 b = floor(t - 0.5); float2 f = t - 0.5 - b;\n"
    "    float4 x = float4(1.0 + f.x, f.x, 1.0 - f.x, 2.0 - f.x), y = float4(1.0 + f.y, f.y, 1.0 - f.y, 2.0 - f.y);\n"
    "    float4 wx = float4(((-0.5 * x.x + 2.5) * x.x - 4.0) * x.x + 2.0, (1.5 * x.y - 2.5) * x.y * x.y + 1.0,\n"
    "                       (1.5 * x.z - 2.5) * x.z * x.z + 1.0, ((-0.5 * x.w + 2.5) * x.w - 4.0) * x.w + 2.0);\n"
    "    float4 wy = float4(((-0.5 * y.x + 2.5) * y.x - 4.0) * y.x + 2.0, (1.5 * y.y - 2.5) * y.y * y.y + 1.0,\n"
    "                       (1.5 * y.z - 2.5) * y.z * y.z + 1.0, ((-0.5 * y.w + 2.5) * y.w - 4.0) * y.w + 2.0);\n"
    "    float4 sum = 0.0;\n"
    "    [unroll] for (int j = 0; j < 4; j++) {\n"
    "        float4 r = d3_tx(b + float2(-1, j - 1), size) * wx.x + d3_tx(b + float2(0, j - 1), size) * wx.y\n"
    "                 + d3_tx(b + float2(1, j - 1), size) * wx.z + d3_tx(b + float2(2, j - 1), size) * wx.w;\n"
    "        sum += r * (j == 0 ? wy.x : j == 1 ? wy.y : j == 2 ? wy.z : wy.w);\n"
    "    }\n"
    "    float4 a = d3_tx(b, size), c = d3_tx(b + float2(1, 0), size), d = d3_tx(b + float2(0, 1), size), e = d3_tx(b + 1.0, size);\n"
    "    return clamp(sum, min(min(a, c), min(d, e)), max(max(a, c), max(d, e)));\n"
    "}\n"
    "float4 d3_xbr(float2 t, float2 size, float scale) {\n"
    "    float2 p = floor(t); float2 fp = t - p;\n"
    "#define D3P(x, y) d3_tx(p + float2(x, y), size)\n"
    "#define D3L(x, y) d3_lum(D3P(x, y))\n"
    "    float4 B = D3P(0, -1), D = D3P(-1, 0), E = D3P(0, 0), F = D3P(1, 0), H = D3P(0, 1);\n"
    "    float4 b = float4(d3_lum(B), d3_lum(D), d3_lum(H), d3_lum(F));\n"
    "    float4 c = float4(D3L(1, -1), D3L(-1, -1), D3L(-1, 1), D3L(1, 1));\n"
    "    float4 e = d3_lum(E).xxxx, d = b.yzwx, f = b.wxyz, g = c.zwxy, h = b.zwxy, i = c.wxyz;\n"
    "    float4 i4 = float4(D3L(2, 1), D3L(1, -2), D3L(-2, -1), D3L(-1, 2));\n"
    "    float4 i5 = float4(D3L(1, 2), D3L(2, -1), D3L(-1, -2), D3L(-2, 1));\n"
    "    float4 h5 = float4(D3L(0, 2), D3L(2, 0), D3L(0, -2), D3L(-2, 0));\n"
    "    float4 f4 = h5.yzwx;\n"
    "    float4 fx = float4(1, -1, -1, 1) * fp.y + float4(1, 1, -1, -1) * fp.x;\n"
    "    float4 fl = float4(1, -1, -1, 1) * fp.y + float4(0.5, 2, -0.5, -2) * fp.x;\n"
    "    float4 fu = float4(1, -1, -1, 1) * fp.y + float4(2, 0.5, -2, -0.5) * fp.x;\n"
    "    float4 r0 = d3_ne(e, f) * d3_ne(e, h);\n"
    "    float4 k1 = (1.0 - d3_eq(f, b)) * (1.0 - d3_eq(f, c));\n"
    "    float4 k2 = (1.0 - d3_eq(h, d)) * (1.0 - d3_eq(h, g));\n"
    "    float4 k3 = d3_eq(e, i) * max((1.0 - d3_eq(f, f4)) * (1.0 - d3_eq(f, i4)), (1.0 - d3_eq(h, h5)) * (1.0 - d3_eq(h, i5)));\n"
    "    float4 r1 = r0 * max(max(max(k1, k2), k3), max(d3_eq(e, g), d3_eq(e, c)));\n"
    "    float4 q = (1.0 / scale).xxxx;\n"
    "    float4 ql = float4(0.5, 1, 0.5, 1) / scale, qu = float4(1, 0.5, 1, 0.5) / scale;\n"
    "    float4 co = float4(1.5, 0.5, -0.5, 0.5);\n"
    "    float4 s45i = saturate((fx + q - co - 0.25) / (2.0 * q));\n"
    "    float4 s45 = saturate((fx + q - co) / (2.0 * q));\n"
    "    float4 s30 = saturate((fl + ql - float4(1, 1, -0.5, 0)) / (2.0 * ql));\n"
    "    float4 s60 = saturate((fu + qu - float4(2, 0, -1, 0.5)) / (2.0 * qu));\n"
    "    float4 w1 = d3_df(e, c) + d3_df(e, g) + d3_df(i, h5) + d3_df(i, f4) + 4.0 * d3_df(h, f);\n"
    "    float4 w2 = d3_df(h, d) + d3_df(h, i5) + d3_df(f, i4) + d3_df(f, b) + 4.0 * d3_df(e, i);\n"
    "    float4 ei = step(w1, w2) * r0;\n"
    "    float4 ed = (1.0 - step(w2, w1)) * r1;\n"
    "    float4 el = step(2.0 * d3_df(f, g), d3_df(h, c)) * d3_ne(e, g) * d3_ne(d, g) * ed;\n"
    "    float4 eu = step(2.0 * d3_df(h, c), d3_df(f, g)) * d3_ne(e, c) * d3_ne(b, c) * ed;\n"
    "    float4 m = max(max(el * s30, eu * s60), max(ed * s45, ei * s45i));\n"
    "    float4 px = step(d3_df(e, f), d3_df(e, h));\n"
    "    float4 o = d3_smooth(t, size, E);\n"
    "    float4 z1 = lerp(o, lerp(H, F, px.x), m.x); z1 = lerp(z1, lerp(B, D, px.z), m.z);\n"
    "    float4 z2 = lerp(o, lerp(F, B, px.y), m.y); z2 = lerp(z2, lerp(D, H, px.w), m.w);\n"
    "    float n1 = dot(abs(z1 - E), 1.0), n2 = dot(abs(z2 - E), 1.0);\n"
    "    return n2 >= n1 ? z2 : z1;\n"
    "}\n";
static const char* const d3_hd_entry =
    "float4 d3_hd(float2 uv, float2 gx, float2 gy, float mode) {\n"
    "    uint w, h; rsx_tex[0].GetDimensions(w, h);\n"
    "    float2 size = float2(w, h); float2 t = uv * size;\n"
    "    float scale = 1.0 / max(max(length(gx * size), length(gy * size)), 0.0001);\n"
    "    float4 c;\n"
    "    if (scale < 1.05) c = d3_small(uv, gx, gy, t, size);\n"
    "    else if (mode > 2.5) c = d3_cubic(t, size);\n"
    "    else if (mode > 1.5) c = d3_pixel(t, size, clamp(scale, 1.0, 64.0));\n"
    "    else c = d3_xbr(t, size, clamp(scale, 1.0, 64.0));\n"
    "    if (c.a > 0.002) return float4(c.rgb / c.a, c.a);\n"
    "    return float4(d3_tx(floor(t), size).rgb, 0.0);\n"
    "}\n";

/* Adds the filter to the two known programs. Anything else keeps its shader untouched. */
static void d3_hd_patch(char* hlsl, size_t cap, u32 constants, u32 key)
{
    static char block[16384]; char num[16];
    const char* mainfn; const char* anchor = "    float4 r[48]; float4 h[48];\n";
    const int sprite = constants == 43u && strstr(hlsl, "rsx_tex[1].Sample(") && strstr(hlsl, "PSOutput main(");
    const int image = constants == 1u && !strstr(hlsl, "rsx_tex[1].") && strstr(hlsl, "float4 main(") &&
                      strstr(hlsl, "rsx_tex[0].Sample(rsx_samp[0], ((input.tc0).xyzw).xy)");
    if (!sprite && !image) return;
    mainfn = sprite ? "PSOutput main(" : "float4 main(";
    snprintf(block, sizeof block, "%s%s%s%s%s%s", sprite ? d3_hd_source_sprite : d3_hd_source_image, sprite ? d3_hd_direct : "", d3_hd_common,
             sprite ? d3_hd_small_sprite : d3_hd_small_image, d3_hd_entry, mainfn);
    if (strlen(hlsl) + strlen(block) + 1600 > cap) return;
    hlsl_replace_all(hlsl, cap, mainfn, block);
    snprintf(num, sizeof num, "%u", ((key >> 8) & 0xFu) & ~1u);          /* same wrap mode, nearest filter */
    hlsl_replace_all(hlsl, cap, "D3_POINT", num);
    snprintf(block, sizeof block,
        "    float2 d3_gx = ddx(input.tc0.xy), d3_gy = ddy(input.tc0.xy);\n"
        "    if (fp_alpha.w > 0.5) {\n"
        "        float4 d3_c = %sd3_hd(input.tc0.xy, d3_gx, d3_gy, fp_alpha.w)%s * saturate(input.col0) * fp_constants[%u].x;\n"
        "%s"
        "    }\n%s", sprite ? "(fp_alpha.w > 3.5 ? d3_direct(input.tc0.xy, d3_gx, d3_gy) : " : "", sprite ? ")" : "", sprite ? 42u : 0u,
        sprite ? "        PSOutput _out; _out.t0 = d3_c; _out.t1 = d3_c; _out.t2 = d3_c; _out.t3 = d3_c;\n        return _out;\n"
               : "        float4 _o = d3_c;\n        return (_o == _o) ? _o : (float4)0;\n", anchor);
    hlsl_replace_all(hlsl, cap, anchor, block);
}

/* Glows and shadows are 16-colour ramps of transparency: the edge filter would cut them into steps, bicubic keeps them soft. */
static int d3_soft_palette(const D3D12DrawRecord* dr, const float* k)
{
    const float first = floorf(fabsf(k[2] * k[3 * 4] * (1.0f - k[4 * 4]) * k[6 * 4])) * k[10 * 4] * 256.0f;
    const u8* p = vm_base + dr->tex[1].off; int i, soft = 0;
    if (!(first >= 0.0f && first <= 240.0f) || !dr->tex[1].off) return 0;
    p += 4 * (int)(first + 0.5f);
    for (i = 0; i < 16; i++) soft += p[4 * i] > 8 && p[4 * i] < 247;
    return soft >= 5;
}

/* Filter of this draw, stored in fp_alpha.w. k: the fragment constants. */
static float d3_hd_mode(const rsx_state* st, const D3D12DrawRecord* dr, const float* k)
{
    if (!st || !dr || !dr->tex[0].set) return 0.0f;
    const u32 f = dr->tex[0].fmt & 0x9Fu, w = dr->tex[0].w, h = dr->tex[0].h;
    if (f == 0x81u) {
        const float first = floorf(fabsf(k[2] * k[3 * 4] * (1.0f - k[4 * 4]) * k[6 * 4])) * k[10 * 4] * 256.0f, row = floorf(k[11 * 4] * (float)dr->tex[1].h);
        ((D3D12DrawRecord*)dr)->d3_pal = k[10 * 4] != 0.0f && first >= 0.0f && first <= 240.0f && row >= 0.0f && row < 64.0f ? 1u + 4u * ((u32)(first + 0.5f) + 256u * (u32)row) : 0u;
        const int mode = d2_graphics_hd();                    /* d3_pal: only the program of the sprites has constant 10, and only it knows a picture */
        if (!dr->tex[1].set || dr->tex[1].w != 256u) return 0.0f;
        return mode == 1 && d3_soft_palette(dr, k) ? 3.0f : (float)mode;
    }
    if (!d2_graphics_hd() || w < 32u || h < 32u) return 0.0f; /* flat fills and fades */
    if (!(dr->tex[0].samp & 1u)) return 0.0f;                             /* the game asked for hard texels */
    return w == 96u && h == 96u ? 1.0f : 3.0f;                            /* 96x96: dialogue portraits */
}
