/* Mouse (incluido no rsx_d3d12_backend.c adaptado): conta a d3_mouse.cpp o que o quadro que vai ser desenhado tem na tela, em pixels da
 * tela 1280x720 do jogo: os retangulos 2D (a maozinha, os textos, as janelas, os personagens) e a camera do mapa. Nada e lido da memoria
 * do jogo, por isso vale para todas as versoes. So trabalha enquanto o mouse esta em uso. */
extern int  d3_mouse_wants(void);
extern void d3_mouse_begin(void);
extern void d3_mouse_quad(u32 tex, u32 tw, u32 th, const float* box, float z, const float* uv);
extern void d3_mouse_camera(const float* rows);
extern int  d3_mouse_ray(float* x, float* y);
extern void d3_mouse_hit(float w);
extern void d3_mouse_end(float share);
extern void d3_mouse_end_light(int texts);
extern int  d3_mouse_hand_hidden(void);
extern int  d3_mouse_art_wants(void);
extern void d3_mouse_art(const unsigned char* argb, u32 pitch, int w, int h);

/* Nearest map triangle under a point of the screen: its camera distance, or 0. */
static float d3_mouse_cast(float px, float py)
{
    float best = 0.0f;
    const float sx = px / 640.0f - 1.0f, sy = py / 360.0f - 1.0f;
    for (u32 d = 0; d < s_d3d.draw_count; d++) {
        const D3D12DrawRecord* r = &s_d3d.draws[d];
        if (!r->is_vp || r->is_clear || r->rt_off || r->vs_idx < 0 || r->vs_idx >= s_d3d.vp_vs_n || r->cb_slot >= MAX_DRAWS ||
            !s_d3d.vp_vs[r->vs_idx].d3_own || r->topology != RSX_TOPOLOGY_TRIANGLES || r->vb_byte_offset / 256u + r->vertex_count > MAX_VERTICES) continue;
        const float* m = s_d3_mats[(u64)s_d3d.vp_parity * MAX_DRAWS + r->cb_slot];
        const float* v = (const float*)((const char*)s_d3d.vp_vb_mapped + (u64)s_d3d.vp_parity * MAX_VERTICES * 256u + r->vb_byte_offset);
        for (u32 i = 0; i + 3 <= r->vertex_count; i += 3) {
            float x[3], y[3], q[3]; int ok = 1;
            for (int k = 0; k < 3; k++) {
                const float* p = v + (i + k) * 64; const float a = p[0], b = p[1], c = p[2];
                const float w = m[12] * a + m[13] * b + m[14] * c + m[15];
                if (w < 1.0f) { ok = 0; break; }
                q[k] = 1.0f / w;
                x[k] = (m[0] * a + m[1] * b + m[2] * c + m[3]) * q[k] - sx; y[k] = (m[4] * a + m[5] * b + m[6] * c + m[7]) * q[k] - sy;
            }
            if (!ok) continue;
            const float e0 = x[1] * y[2] - x[2] * y[1], e1 = x[2] * y[0] - x[0] * y[2], e2 = x[0] * y[1] - x[1] * y[0], area = e0 + e1 + e2;
            if (area > -1e-9f && area < 1e-9f) continue;
            if (!((e0 >= 0 && e1 >= 0 && e2 >= 0) || (e0 <= 0 && e1 <= 0 && e2 <= 0))) continue;
            const float w = area / (e0 * q[0] + e1 * q[1] + e2 * q[2]);
            if (best == 0.0f || w < best) best = w;
        }
    }
    return best;
}

/* The pointer is the little hand of the game: it is copied from the sheet that is in memory the first time the game draws it. */
static void d3_mouse_find_art(void)
{
    extern uint8_t* vm_base;
    if (!vm_base || !s_d3d.vp_vb_mapped || !d3_mouse_art_wants()) return;
    for (u32 d = 0; d < s_d3d.draw_count; d++) {
        const D3D12DrawRecord* r = &s_d3d.draws[d];
        if (!r->is_vp || r->is_clear || r->vs_idx < 0 || r->vs_idx >= s_d3d.vp_vs_n || !s_d3d.vp_vs[r->vs_idx].d3_screen || !r->tex[0].set || !r->tex[0].off ||
            r->tex[0].w != 256u || r->tex[0].h != 256u || (r->tex[0].fmt & 0xBFu) != 0xA5u || r->vb_byte_offset % 256u ||
            r->vb_byte_offset / 256u + r->vertex_count > MAX_VERTICES || r->vertex_count % 6u) continue;
        const float* v = (const float*)((const char*)s_d3d.vp_vb_mapped + (u64)s_d3d.vp_parity * MAX_VERTICES * 256u + r->vb_byte_offset);
        for (u32 i = 0; i < r->vertex_count; i += 6) {
            float a[2] = {9, 9}, b[2] = {-9, -9};
            for (u32 k = 0; k < 3; k++) for (int c = 0; c < 2; c++) { const float t = v[(i + k) * 64 + 32 + c]; if (t < a[c]) a[c] = t; if (t > b[c]) b[c] = t; }
            const int x0 = (int)(a[0] * 256 + .5f), y0 = (int)(a[1] * 256 + .5f), x1 = (int)(b[0] * 256 + .5f), y1 = (int)(b[1] * 256 + .5f);
            if (x0 != 97 || y0 != 88 || x1 != 135 || y1 != 124) continue;
            const u32 pitch = r->tex[0].src_pitch > 1024u ? r->tex[0].src_pitch : 1024u;
            d3_mouse_art(vm_base + r->tex[0].off + 88u * pitch + 97u * 4u, pitch, 38, 36);
            return;
        }
    }
}

static void d3_mouse_scan(void)
{
    d3_mouse_find_art();
    if (!s_d3d.vp_vb_mapped || !s_d3d.vp_cb_mapped) return;
    /* 2 and 3: the mouse is resting. Only the hand is looked for and, with 3, the texts when there is one: this memory is slow to read. */
    const int wants = d3_mouse_wants(); if (!wants) return;
    d3_mouse_begin();
    float* hand[4]; int hands = 0;
    struct { const float* m; u32 n; } cam[8]; int cams = 0;
    for (int pass = 0; pass < (wants == 3 ? 2 : 1) && (!pass || hands); pass++) for (u32 d = 0; d < s_d3d.draw_count; d++) {
        const D3D12DrawRecord* r = &s_d3d.draws[d];
        if (wants > 1 && !(r->tex[0].h == 256u && r->tex[0].w == (pass ? 1024u : 256u))) continue;
        if (!r->is_vp || r->is_clear || r->rt_off || r->vs_idx < 0 || r->vs_idx >= s_d3d.vp_vs_n || r->cb_slot >= MAX_DRAWS || !r->vertex_count) continue;
        if (s_d3d.vp_vs[r->vs_idx].d3_own) {                      /* the map: the camera is the matrix most of it uses */
            const float* m = s_d3_mats[(u64)s_d3d.vp_parity * MAX_DRAWS + r->cb_slot]; int i = 0;
            while (i < cams && memcmp(cam[i].m, m, 64)) i++;
            if (i < cams) cam[i].n += r->vertex_count; else if (cams < 8) { cam[cams].m = m; cam[cams++].n = r->vertex_count; }
            continue;
        }
        if (!s_d3d.vp_vs[r->vs_idx].d3_screen || r->vb_byte_offset % 256u || r->vb_byte_offset / 256u + r->vertex_count > MAX_VERTICES || r->vertex_count % 6u) continue;
        const float* v = (const float*)((const char*)s_d3d.vp_vb_mapped + (u64)s_d3d.vp_parity * MAX_VERTICES * 256u + r->vb_byte_offset);
        for (u32 i = 0; i < r->vertex_count; i += 6) {            /* the first triangle already has the whole rectangle */
            float box[4], uv[4], z = v[i * 64 + 2];
            for (u32 k = 0; k < 3; k++) {
                float p[2], c[2]; memcpy(p, v + (i + k) * 64, 8); memcpy(c, v + (i + k) * 64 + 32, 8);
                const float x = (p[0] + 1) * 640, y = (1 - p[1]) * 360;
                if (!k) { box[0] = box[2] = x; box[1] = box[3] = y; uv[0] = uv[2] = c[0]; uv[1] = uv[3] = c[1]; continue; }
                if (x < box[0]) box[0] = x; if (x > box[2]) box[2] = x; if (y < box[1]) box[1] = y; if (y > box[3]) box[3] = y;
                if (c[0] < uv[0]) uv[0] = c[0]; if (c[0] > uv[2]) uv[2] = c[0]; if (c[1] < uv[1]) uv[1] = c[1]; if (c[1] > uv[3]) uv[3] = c[1];
            }
            if (r->tex[0].w == 256u && r->tex[0].h == 256u && z < 0.99f && hands < 4 && fabsf(uv[0] * 256 - 97) < 1 && fabsf(uv[1] * 256 - 88) < 1 &&
                fabsf(uv[2] * 256 - 135) < 1 && fabsf(uv[3] * 256 - 124) < 1) hand[hands++] = (float*)v + i * 64;
            d3_mouse_quad(r->tex[0].set ? r->tex[0].raw : 0, r->tex[0].w, r->tex[0].h, box, z, uv);
        }
    }
    int best = -1;
    if (wants == 1) {
    for (int i = 0; i < cams; i++) if (best < 0 || cam[i].n > cam[best].n) best = i;
    if (best >= 0) d3_mouse_camera(cam[best].m);
    float x, y;
    if (d3_mouse_ray(&x, &y)) d3_mouse_hit(best >= 0 ? d3_mouse_cast(x, y) : 0.0f);
    }
    if (hands && d3_mouse_hand_hidden())                          /* its corners go to one point: it is there and is not seen */
        for (int q = 0; q < hands; q++) for (int k = 1; k < 6; k++) { hand[q][k * 64] = hand[q][0]; hand[q][k * 64 + 1] = hand[q][1]; }
    if (wants > 1) { d3_mouse_end_light(wants == 3); return; }
    d3_mouse_end(d3_wide_on() ? d3_wide_width() / (float)s_d3d.width : 1.0f);
}
