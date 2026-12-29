/* Quadros intermediarios (incluido no rsx_d3d12_backend.c adaptado).
 *
 * O jogo desenha 60 quadros por segundo. Para 120, 144 ou 180 Hz, cada quadro e desenhado mais vezes, com a camera e os sprites no
 * ponto certo entre o quadro anterior e o atual. Nada e adivinhado pela imagem: a posicao vem dos proprios dados do jogo, entao os
 * contornos e os textos nao borram. Custa ate 1 quadro de atraso (16 ms).
 *
 * Cada desenho recebe uma correcao 4x4 no espaco de recorte (constantes b2 do vertex shader):
 *   mundo      M(t) * inv(M atual), com M = matriz da camera em c256..c259
 *   sprites    a mesma correcao (o jogo ja os projeta na CPU) mais o movimento proprio, medido entre os dois quadros
 *   interface  fica na posicao atual: as janelas sao montadas em pedacos, e mover so alguns abre a moldura
 * O que nao tem par fica na posicao atual. Cortes de camera nao sao interpolados. */
typedef struct {
    float m[16];                                /* world: rows c256..c259 */
    float x0, x1, y0, y1, z, u, v;              /* screen space */
    float p[12];                                /* its first corners */
    u32 tex, n; u8 turned; u8 kind;                        /* 0 other, 1 world, 2 sprite in the world, 3 interface */
} D3Snap;
typedef struct { float dx, dy, ex, ey, px, py; int mat; u8 on; } D3Move;      /* mat: index in s_ip_cam, -1 none; e, p: see d3_ip_hold */
#define D3_IP_CAMS 32
#define D3_IP_PASSES 8
static D3Snap* s_snap[2]; static u32 s_snap_n[2]; static double s_snap_at[2];
static D3Move* s_move; static float* s_hold[2];     /* what d3_ip_hold gave each draw of the two frames */
static struct { float cur[16], prev[16]; double inv[16]; float fix[16]; u32 draws, first, order; u8 ok; } s_ip_cam[D3_IP_CAMS];
static u32 s_ip_cams, s_ip_main, s_ip_world_n;
static float s_ip_t[D3_IP_PASSES]; static double s_ip_phase, s_ip_start, s_ip_med = 1.0 / 60.0, s_ip_room = 1.0; static const double s_ip_T = 1.0 / 60.0; static float s_ip_now = 1.0f; static int s_ip_active;
static double d3_ip_ms;                          /* time spent building and handing over the frames */
static unsigned long long d3_ip_out;            /* frames shown, for the log and the FPS counter */
int d2_graphics_interp(void);
unsigned long long d3_interp_shown(void) { return d3_ip_out; }

static double d3_ip_hz(void)
{
    static double hz; static ULONGLONG at; const ULONGLONG now = GetTickCount64();
    const int mode = d2_graphics_interp();
    if (mode > 1) return mode;
    if (!hz || now - at > 2000) {
        MONITORINFOEXA mi; memset(&mi, 0, sizeof mi); mi.cbSize = sizeof mi; DEVMODEA dm; memset(&dm, 0, sizeof dm); dm.dmSize = sizeof dm; at = now; hz = 60;
        if (GetMonitorInfoA(MonitorFromWindow(s_d3d.hwnd, MONITOR_DEFAULTTONEAREST), (MONITORINFO*)&mi) &&
            EnumDisplaySettingsA(mi.szDevice, ENUM_CURRENT_SETTINGS, &dm) && dm.dmDisplayFrequency > 1) hz = dm.dmDisplayFrequency;
    }
    return hz;
}

/* While the guest records a draw. */
static void d3_interp_record(u32 slot, int vs_idx, const rsx_state* st, const D3D12DrawRecord* dr)
{
    if (!d2_graphics_interp()) return;
    if (!s_move) {
        s_move = (D3Move*)calloc(MAX_DRAWS, sizeof *s_move);
        for (int i = 0; i < 2; i++) { s_snap[i] = (D3Snap*)calloc(MAX_DRAWS, sizeof **s_snap); s_hold[i] = (float*)calloc(MAX_DRAWS, 2 * sizeof(float)); }
    }
    if (!s_move || !s_hold[0] || !s_hold[1] || !s_snap[0] || !s_snap[1]) return;
    D3Snap* s = &s_snap[s_d3d.vp_parity & 1][slot]; s->kind = 0; s->tex = dr->tex[0].raw; s->n = dr->vertex_count; s->turned = 0;
    if (dr->rt_off || vs_idx < 0 || vs_idx >= s_d3d.vp_vs_n || !dr->vertex_count) return;
    if (!s_d3d.vp_vs[vs_idx].d3_screen) { memcpy(s->m, &st->vertex_constants[256][0], sizeof s->m);
        for (int i = 4; i < 8; i++) s->m[i] = -s->m[i];                        /* the game's program ends with y = -y */
        s->kind = 1; return; }
    if (!s_d3d.vp_vb_mapped) return;
    const float* v = (const float*)((const char*)s_d3d.vp_vb_mapped + (u64)s_d3d.vp_parity * MAX_VERTICES * 256u + dr->vb_byte_offset);
    s->x0 = s->x1 = v[0]; s->y0 = s->y1 = v[1]; s->z = v[2]; s->u = v[32]; s->v = v[33];
    for (u32 i = 1; i < dr->vertex_count && i < 6; i++) { const float a = v[i * 64], b = v[i * 64 + 1];
        if (a < s->x0) s->x0 = a; if (a > s->x1) s->x1 = a; if (b < s->y0) s->y0 = b; if (b > s->y1) s->y1 = b; }
    /* slanted pieces (shadows on the floor, slices of a turning disc): their box does not say whether they moved or turned */
    for (u32 i = 0; i < 6; i++) { const u32 q = i < dr->vertex_count ? i : 0; s->p[i * 2] = v[q * 64]; s->p[i * 2 + 1] = v[q * 64 + 1]; }
    const float ex = (s->x1 - s->x0) * 0.02f + 1e-5f, ey = (s->y1 - s->y0) * 0.02f + 1e-5f;
    for (u32 i = 0; i < dr->vertex_count && i < 6; i++) { const float a = v[i * 64], b = v[i * 64 + 1];
        if ((a - s->x0 > ex && s->x1 - a > ex) || (b - s->y0 > ey && s->y1 - b > ey)) { s->turned = 1; break; } }
    if (dr->vertex_count < 4) s->turned = 1;
    s->kind = s->z >= 0.99f && s->z < 1.0f ? 2 : 3;
}

static int d3_ip_invert(const float* a, double* o)
{
    double m[4][8];
    for (int r = 0; r < 4; r++) for (int c = 0; c < 8; c++) m[r][c] = c < 4 ? a[r * 4 + c] : c - 4 == r;
    for (int c = 0; c < 4; c++) {
        int p = c; for (int r = c + 1; r < 4; r++) if (fabs(m[r][c]) > fabs(m[p][c])) p = r;
        if (fabs(m[p][c]) < 1e-12) return 0;
        for (int k = 0; k < 8; k++) { const double t = m[c][k]; m[c][k] = m[p][k]; m[p][k] = t; }
        const double d = 1.0 / m[c][c]; for (int k = 0; k < 8; k++) m[c][k] *= d;
        for (int r = 0; r < 4; r++) if (r != c) { const double f = m[r][c]; if (f != 0.0) for (int k = 0; k < 8; k++) m[r][k] -= f * m[c][k]; }
    }
    for (int r = 0; r < 4; r++) for (int c = 0; c < 4; c++) o[r * 4 + c] = m[r][c + 4];
    return 1;
}
/* fix = lerp(prev, cur, t) * inv(cur) */
static void d3_ip_fix(int k, float t)
{
    double m[16]; for (int i = 0; i < 16; i++) m[i] = s_ip_cam[k].prev[i] + ((double)s_ip_cam[k].cur[i] - s_ip_cam[k].prev[i]) * t;
    for (int r = 0; r < 4; r++) for (int c = 0; c < 4; c++) { double v = 0; for (int i = 0; i < 4; i++) v += m[r * 4 + i] * s_ip_cam[k].inv[i * 4 + c]; s_ip_cam[k].fix[r * 4 + c] = (float)v; }
}
static void d3_ip_apply(const float* f, float x, float y, float z, float* ox, float* oy)
{
    const float w = f[12] * x + f[13] * y + f[14] * z + f[15];
    *ox = (f[0] * x + f[1] * y + f[2] * z + f[3]) / w; *oy = (f[4] * x + f[5] * y + f[6] * z + f[7]) / w;
}

static int d3_ip_same(const float* a, const float* b) { return !memcmp(a, b, 16 * sizeof *a); }
/* Entry k from one draw in both frames; its fix is left at the previous frame. */
static int d3_ip_camera(int k, const D3Snap* c, const D3Snap* p)
{
    memset(&s_ip_cam[k], 0, sizeof s_ip_cam[k]); memcpy(s_ip_cam[k].cur, c->m, sizeof c->m); memcpy(s_ip_cam[k].prev, p->m, sizeof p->m);
    if (!d3_ip_invert(c->m, s_ip_cam[k].inv)) return 0;
    d3_ip_fix(k, 0.0f); return 1;
}
/* Does this draw's origin move only because entry 0 (the camera) moved? */
static int d3_ip_follows(const D3Snap* c, const D3Snap* p)
{
    const float w = c->m[15], q = p->m[15]; float x, y; if (fabsf(w) < 1e-6f || fabsf(q) < 1e-6f) return 1;
    d3_ip_apply(s_ip_cam[0].fix, c->m[3] / w, c->m[7] / w, c->m[11] / w, &x, &y);
    return fabsf(x - p->m[3] / q) < 0.0015f && fabsf(y - p->m[7] / q) < 0.0015f;
}

/* Is draw i the only one of its kind in the list? Effects are made of many equal pieces in an order that changes, and pairing one
 * piece with another tears them apart. */
static int d3_ip_only(const D3Snap* l, u32 n, const D3Snap* c)
{
    u32 k = 0; for (u32 i = 0; i < n; i++) if (l[i].kind == 1 && l[i].tex == c->tex && l[i].n == c->n && ++k > 1) return 0;
    return k == 1;
}

/* The game puts its sprites on whole pixels of its 1280x720 picture, while the map moves by fractions: with the camera moving, everybody
 * trembles against the floor. A sprite that only moved by such a rounding stays where the map carries it, never more than one of those
 * pixels away from where the game put it; one that walks goes back to the game's place. */
static void d3_ip_hold(u32 cur_i, u32 i, u32 j, int cam)
{
    D3Move* m = &s_move[i]; const float* p = &s_hold[cur_i ^ 1][j * 2]; float* e = &s_hold[cur_i][i * 2];
    const float ux = 2.0f / 1280.0f, uy = 2.0f / 720.0f;
    m->px = p[0]; m->py = p[1];
    if (cam >= 0 && fabsf(m->dx) < ux * 1.5f && fabsf(m->dy) < uy * 1.5f) {
        e[0] = p[0] + m->dx; e[1] = p[1] + m->dy;
        e[0] = e[0] > ux ? ux : e[0] < -ux ? -ux : e[0]; e[1] = e[1] > uy ? uy : e[1] < -uy ? -uy : e[1];
    } else if (cam < 0 && m->dx == 0.0f && m->dy == 0.0f) { e[0] = p[0]; e[1] = p[1]; }
    else { e[0] = p[0] * 0.75f; e[1] = p[1] * 0.75f; }
    m->ex = e[0]; m->ey = e[1];
}

/* Pairs this frame's draws with the previous frame's. */
static void d3_ip_match(u32 cur_i, u32 n, u32 pn)
{
    const D3Snap *C = s_snap[cur_i], *P = s_snap[cur_i ^ 1];
    static u32 plist[MAX_DRAWS]; static u8 used[MAX_DRAWS]; u32 np = 0;
    static int pair[MAX_DRAWS]; static u32 pw[MAX_DRAWS]; u32 npw = 0, at_w = 0; int skew_w = 0;
    s_ip_cams = 0; s_ip_main = 0; s_ip_world_n = 0;
    for (u32 i = 0; i < pn; i++) if (P[i].kind == 1) pw[npw++] = i;
    for (u32 i = 0; i < n; i++) { s_move[i].on = 0; s_move[i].mat = -1; s_move[i].ex = s_move[i].ey = s_move[i].px = s_move[i].py = 0; pair[i] = -1;
        if (C[i].kind != 1) continue;
        for (int k = 0; k < 33; k++) { const int j = (int)at_w + skew_w + ((k & 1) ? (k + 1) / 2 : -(k / 2)); if (j < 0 || j >= (int)npw || P[pw[j]].tex != C[i].tex || P[pw[j]].n != C[i].n) continue; pair[i] = (int)pw[j]; skew_w = j - (int)at_w; break; }
        at_w++; }
    s_ip_world_n = at_w;
    /* The camera. Every block of the map has its own matrix (camera * place), but prev * inv(cur) is the same for all that stands
     * still: the reference is the draw most others agree with. */
    static int look[48]; u32 nl = 0; const u32 step = at_w / 48 + 1; u32 seen = 0; int ref = -1; u32 votes = 0;
    for (u32 i = 0; i < n && nl < 48; i++) if (C[i].kind == 1 && seen++ % step == 0 && pair[i] >= 0) look[nl++] = (int)i;
    for (u32 q = 0; q < nl && q < 12; q++) { s_ip_cams = 1; if (!d3_ip_camera(0, &C[look[q]], &P[pair[look[q]]])) continue; u32 v = 0;
        for (u32 w = 0; w < nl; w++) v += d3_ip_follows(&C[look[w]], &P[pair[look[w]]]); if (v > votes) { votes = v; ref = look[q]; if (v == nl) break; } }
    s_ip_cams = 0;
    if (ref >= 0 && d3_ip_camera(0, &C[ref], &P[pair[ref]])) { s_ip_cams = 1;
        static const float pt[5][2] = {{0, 0}, {-0.7f, -0.7f}, {0.7f, -0.7f}, {-0.7f, 0.7f}, {0.7f, 0.7f}}; int near_ = 1;      /* a jump of the picture is a cut */
        for (int q = 0; q < 5; q++) { float x, y; d3_ip_apply(s_ip_cam[0].fix, pt[q][0], pt[q][1], 0.9987f, &x, &y); if (!(fabsf(x - pt[q][0]) < 0.35f && fabsf(y - pt[q][1]) < 0.35f)) near_ = 0; }
        s_ip_cam[0].ok = (u8)(near_ && memcmp(s_ip_cam[0].prev, s_ip_cam[0].cur, 64));
        for (u32 i = 0; i < n; i++) if (C[i].kind == 1) { s_move[i].mat = 0;
            if (!near_ || pair[i] < 0 || s_ip_cams == D3_IP_CAMS || d3_ip_follows(&C[i], &P[pair[i]]) || !d3_ip_only(C, n, &C[i]) || !d3_ip_only(P, pn, &C[i])) continue;
            const int k = (int)s_ip_cams; if (!d3_ip_camera(k, &C[i], &P[pair[i]])) continue;                                        /* a moving object */
            float x, y; const float w = C[i].m[15]; if (fabsf(w) < 1e-6f) continue; const float cx = C[i].m[3] / w, cy = C[i].m[7] / w; d3_ip_apply(s_ip_cam[k].fix, cx, cy, C[i].m[11] / w, &x, &y);
            if (!(fabsf(x - cx) < 0.25f && fabsf(y - cy) < 0.25f)) continue; s_ip_cam[k].ok = 1; s_ip_cams++; s_move[i].mat = k; } }
    const int cam = s_ip_cams && s_ip_cam[s_ip_main].ok ? (int)s_ip_main : -1;
    const int still = s_ip_cams && d3_ip_same(s_ip_cam[0].prev, s_ip_cam[0].cur);
    /* sprites of the world: nearest one with a similar size, same image first */
    memset(used, 0, pn); for (u32 i = 0; i < pn; i++) if (P[i].kind == 2) plist[np++] = i;
    if (cam >= 0) d3_ip_fix(cam, 0.0f);
    for (int same = 1; same >= 0; same--) for (u32 i = 0; i < n; i++) { const D3Snap* c = &C[i];
        if (c->kind != 2 || (!same && s_move[i].on)) continue;
        if (same) s_move[i].mat = cam;
        if (cam < 0 && !still) continue;                                                    /* a cut */
        const float cx = (c->x0 + c->x1) * 0.5f, cy = c->y0, ch = c->y1 - c->y0; float qx = cx, qy = cy;
        if (cam >= 0) d3_ip_apply(s_ip_cam[cam].fix, cx, cy, c->z, &qx, &qy);
        float best = same ? 0.10f : 0.05f; int b = -1;
        for (u32 j = 0; j < np; j++) { const D3Snap* p = &P[plist[j]]; if (used[plist[j]] || p->turned != c->turned || ((same || c->turned) && (p->tex != c->tex || p->n != c->n))) continue;
            const float ph = p->y1 - p->y0; if (ph > ch * 1.5f + 0.01f || ch > ph * 1.5f + 0.01f) continue;
            const float dx = (p->x0 + p->x1) * 0.5f - qx, dy = p->y0 - qy, d = fabsf(dx) + fabsf(dy); if (d < best) { best = d; b = (int)plist[j]; if (d < 1e-6f) break; } }
        if (b >= 0 && c->turned) {                                                          /* all corners moved alike? else it turned: only the camera */
            float rx[6], ry[6], mx = 0, my = 0; int alike = 1;
            for (int q = 0; q < 6; q++) { float x = c->p[q * 2], y = c->p[q * 2 + 1]; if (cam >= 0) d3_ip_apply(s_ip_cam[cam].fix, x, y, c->z, &x, &y);
                rx[q] = P[b].p[q * 2] - x; ry[q] = P[b].p[q * 2 + 1] - y; mx += rx[q] / 6; my += ry[q] / 6; }
            const float tol = 0.15f * (fabsf(mx) + fabsf(my)) + 0.0004f;
            for (int q = 0; q < 6; q++) if (fabsf(rx[q] - mx) + fabsf(ry[q] - my) > tol) alike = 0;
            if (!alike) b = -1; }
        if (b >= 0) { used[b] = 1; s_move[i].on = 1; s_move[i].dx = (P[b].x0 + P[b].x1) * 0.5f - qx; s_move[i].dy = P[b].y0 - qy; d3_ip_hold(cur_i, i, (u32)b, cam); } }
    /* The interface stays where the game put it: windows are made of corners, edges and a middle that only stretches, and moving some
     * of the pieces opens the frame for an instant whenever a window grows. */
}

/* How many times this frame is drawn, and where between the two frames. */
static u32 d3_interp_begin(void)
{
    static int test = -1; if (test < 0) test = getenv("D3_INTERP_TESTE") ? 1 : 0;        /* slow test machines: judge the picture, not the rate */
    const double now = perf_now(); const u32 cur = (u32)(s_d3d.vp_parity & 1), n = s_d3d.draw_count; const double dt = now - s_snap_at[cur ^ 1];
    s_ip_start = now; s_ip_active = 0; s_ip_t[0] = 1.0f; s_snap_n[cur] = n; s_snap_at[cur] = now; if (s_hold[cur]) memset(s_hold[cur], 0, n * 2 * sizeof(float));
    if (!d2_graphics_interp() || !s_move || !s_present_this_frame || n < 2 || d2_game_speed() > 1.0) { s_ip_phase = 0; return 1; }
    /* The game always runs at 60. Measuring its rate here closed a circle: one slow moment asked for a 4th frame, showing it held the game,
     * and the slower game kept asking for it (42 fps until something broke the circle). The measure now only shortens our own wait. */
    if (dt > 0.008 && dt < 0.05) s_ip_med += (dt - s_ip_med) * 0.05;
    s_ip_room = s_ip_med > s_ip_T * 1.006 ? (s_ip_room > 0.27 ? s_ip_room - 0.02 : 0.25) : (s_ip_room < 0.996 ? s_ip_room + 0.004 : 1.0);
    /* With G-Sync or FreeSync the screen shows each frame when it arrives, so what counts is an even step: a whole number of frames for each one
     * of the game, and two at most, since holding a third one long enough would hold the game too. */
    extern int d2_display_vrr(void); const double top = d3_ip_hz(); const int vrr = d2_display_vrr();
    /* a little under the monitor's rate: the queue never fills, so showing frames never holds the game */
    const double hz = vrr ? (top >= 124 ? 120 : 60) : top * 0.996, r = 1.0 / (hz * s_ip_T);
    if (vrr) { s_ip_room = 1.0; s_ip_phase = r; }
    if (hz * s_ip_T < 1.08 || (dt > 0.1 && !test) || s_snap_n[cur ^ 1] < 2) { s_ip_phase = 0; return 1; }
    d3_ip_match(cur, n, s_snap_n[cur ^ 1]);
    u32 m = 0; if (s_ip_phase <= 0 || s_ip_phase > r + 1) s_ip_phase = r;
    while (s_ip_phase <= 1.0001 && m < 4) { s_ip_t[m++] = (float)(s_ip_phase > 1 ? 1 : s_ip_phase); s_ip_phase += r; }
    s_ip_phase -= 1.0; if (!m) { s_ip_t[m++] = 1.0f; s_ip_phase = r; }
    s_ip_active = 1; return m;
}
static void d3_interp_pass(u32 pass)
{
    s_ip_now = s_ip_t[pass]; d3_ip_out++;
    { extern float d3_probe_t; extern unsigned d3_probe_pass, d3_probe_draws; d3_probe_t = s_ip_now; d3_probe_pass = pass; d3_probe_draws = s_d3d.draw_count; }      /* flicker_probe.inc */
    /* tests only: D3_FOTOS=n in the environment, then a file called ip.on takes n pictures in a row, one for each frame shown */
    { static int max = -1, left; if (max < 0) { const char* e = getenv("D3_FOTOS"); max = e ? atoi(e) : 0; }
      if (max && GetFileAttributesA("ip.180") != INVALID_FILE_ATTRIBUTES) { extern void d2_graphics_set_interp(int); d2_graphics_set_interp(180); remove("ip.180"); }
      if (max) { if (!left && !pass && GetFileAttributesA("ip.on") != INVALID_FILE_ATTRIBUTES) { remove("ip.on"); left = max; }
          if (left) { left--; extern void d2_screenshot_request(void); d2_screenshot_request();
              fprintf(stderr, "[ip] foto %d pass=%u t=%.3f cams=%u ok=%d draws=%u\n", max - left, pass, s_ip_now, s_ip_cams, s_ip_active && s_ip_cams ? s_ip_cam[0].ok : -1, s_d3d.draw_count); } } }
    if (s_ip_active) for (u32 k = 0; k < s_ip_cams; k++) if (s_ip_cam[k].ok) d3_ip_fix((int)k, s_ip_now);
}
static int s_ip_bound;                           /* what the root constants hold: -1 nothing, 0 identity, else changing */
static void d3_interp_reset(void)
{
    static const float id[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
    s_d3d.cmd_list->lpVtbl->SetGraphicsRoot32BitConstants(s_d3d.cmd_list, 3, 16, id, 0); s_ip_bound = -1000;
}
static void d3_interp_draw(u32 d)
{
    const D3Move* v = s_ip_active && d < s_snap_n[s_d3d.vp_parity & 1] ? &s_move[d] : NULL;
    const int cam = v && s_ip_now < 0.9999f && v->mat >= 0 && s_ip_cam[v->mat].ok ? v->mat : -1;
    if (!v || (cam < 0 && !v->on)) { if (s_ip_bound != -1000) d3_interp_reset(); return; }
    if (!v->on) { if (s_ip_bound != cam) { s_d3d.cmd_list->lpVtbl->SetGraphicsRoot32BitConstants(s_d3d.cmd_list, 3, 16, s_ip_cam[cam].fix, 0); s_ip_bound = cam; } return; }
    float f[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1}; const float k = 1.0f - s_ip_now;
    if (cam >= 0) memcpy(f, s_ip_cam[cam].fix, sizeof f);
    const float mx = v->dx * k + v->px * k + v->ex * s_ip_now, my = v->dy * k + v->py * k + v->ey * s_ip_now;
    for (int c = 0; c < 4; c++) { f[c] += mx * f[12 + c]; f[4 + c] += my * f[12 + c]; }
    s_d3d.cmd_list->lpVtbl->SetGraphicsRoot32BitConstants(s_d3d.cmd_list, 3, 16, f, 0); s_ip_bound = -1;
}
/* The last frame of a batch may still be waiting for its moment (d2_display_defer): the swap chain only moves on after it. */
static int s_ip_later;
static void move_to_next_frame(void);
static void d3_interp_settle(void)
{
    extern int d2_display_join(void); if (!s_ip_later) return;
    s_ip_later = 0; if (d2_display_join() != 0) { s_d3d.window_closed = 1; return; }
    move_to_next_frame();
}
/* Without V-Sync the extra frames are spread over the game's frame here. */
static void d3_interp_pace(u32 pass, u32 passes, int vsync)
{
    extern int d2_display_vrr(void); extern void d2_display_defer(double seconds);
    if (vsync || !s_ip_active || !pass) return;
    const double at = s_ip_start + (s_ip_t[pass] - s_ip_t[0]) * s_ip_T * s_ip_room;    /* room: what is left after reading the next frame's commands */
    if (pass + 1 == passes && d2_display_vrr()) { const double left = at - perf_now(); if (left > 0.0002) { s_ip_later = 1; d2_display_defer(left); } return; }
    for (;;) { const double left = at - perf_now(); if (left <= 0) return; if (left > 0.002) Sleep(1); else SwitchToThread(); }
}
static void d3_interp_shader(char* hlsl, size_t cap)
{
    if (!strstr(hlsl, "    Out.pos = float4(_p.xyz * vp_posscale.xyz")) return;
    hlsl_replace_all(hlsl, cap, "cbuffer VPConst : register(b0) {\n", "cbuffer D3Fix : register(b2) { row_major float4x4 d3_fix; float4 d3_mat[4]; };\ncbuffer VPConst : register(b0) {\n");
    if (d3_own_matrix(hlsl)) for (int i = 0; i < 4; i++) { char a[16], b[16]; snprintf(a, sizeof a, "vp_c[%d]", 256 + i); snprintf(b, sizeof b, "d3_mat[%d]", i); hlsl_replace_all(hlsl, cap, a, b); }
    hlsl_replace_all(hlsl, cap, "    Out.pos = float4(_p.xyz * vp_posscale.xyz", /* depth and w stay the game's: surfaces that touch keep their order */
        "    { float4 d3_q = mul(d3_fix, _p); _p.xy = d3_q.xy * (_p.w / d3_q.w); }\n    Out.pos = float4(_p.xyz * vp_posscale.xyz");
}
