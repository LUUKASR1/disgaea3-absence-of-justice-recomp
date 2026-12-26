/* Contador de quadros: uma pilula com transparencia de verdade sobre a janela do jogo. Simples: quadros do jogo e, com os quadros extras, o que
 * chega a tela. Detalhado: tempo do quadro, 1% pior e o grafico dos ultimos quadros. Incluido por d2_d3d12_options.inc, dentro de d2opt. */
static HWND fps_wnd = nullptr;
constexpr unsigned kTicks = 600;                                          /* ~10 s a 60 quadros */
static struct { float ms[kTicks] = {}; unsigned n = 0; double last = 0; } ticks;
static unsigned fps_extra = 0;                                            /* quadros por segundo na tela, com os extras */

/* now: segundos. Uma pausa (menu, janela sem foco) nao e um quadro lento. */
static void fps_tick(double now)
{
    const double dt = ticks.last > 0 ? now - ticks.last : 0;
    ticks.last = now;
    if (dt > 0 && dt < 0.5) ticks.ms[ticks.n++ % kTicks] = (float)(dt * 1000);
}
struct FpsNow { unsigned fps = 0, low = 0; float ms = 0; };
static FpsNow fps_now(bool detail)
{
    FpsNow r; const unsigned have = std::min(ticks.n, kTicks); float sum = 0; unsigned k = 0;
    while (k < have && sum < 1000) sum += ticks.ms[(ticks.n - 1 - k++) % kTicks];
    if (!k || sum <= 0) return r;
    r.fps = (unsigned)(k * 1000 / sum + 0.5f); r.ms = sum / k;
    if (detail) {                                                         /* a media do 1% de quadros mais demorados */
        std::vector<float> v(ticks.ms, ticks.ms + have); const unsigned worst = std::max(1u, have / 100);
        std::partial_sort(v.begin(), v.begin() + worst, v.end(), std::greater<float>());
        float w = 0; for (unsigned i = 0; i < worst; i++) w += v[i];
        r.low = (unsigned)(1000 * worst / w + 0.5f);
    }
    return r;
}

static void fps_draw()
{
    using namespace d2glass;
    if (!game || !fps_wnd || !start()) return;
    if (!cfg.fps || !IsWindowVisible(game) || IsIconic(game)) { if (IsWindowVisible(fps_wnd)) ShowWindow(fps_wnd, SW_HIDE); return; }
    RECT c; GetClientRect(game, &c); POINT o = {0, 0}; ClientToScreen(game, &o);
    const float s = std::clamp(c.bottom / 720.f, 0.8f, 3.f); const bool detail = cfg.fps == 2;
    const FpsNow f = fps_now(detail);
    const std::wstring num = std::to_wstring(f.fps), extra = fps_extra > f.fps + f.fps / 8 ? L"→ " + std::to_wstring(fps_extra) : L"";
    static std::wstring seen; static HDC screen_dc = nullptr; if (!screen_dc) screen_dc = CreateCompatibleDC(nullptr);
    float wn, we; { Graphics m(screen_dc); wn = width(m, std::wstring(std::max<size_t>(2, num.size()), L'0'), 19 * s); we = extra.empty() ? 0 : width(m, extra, 14 * s); }
    const int w = (int)(std::max(detail ? 168 * s : 0.f, 24 * s + wn + 34 * s + we) + 8 * s), h = (int)((detail ? 80 : 30) * s), pad = (int)(10 * s);
    const POINT at = {(cfg.fpspos & 1) ? o.x + c.right - w - pad : o.x + pad, (cfg.fpspos & 2) ? o.y + c.bottom - h - pad : o.y + pad};
    const std::wstring key = num + extra + L"|" + std::to_wstring(at.x) + L"," + std::to_wstring(at.y) + L"," + std::to_wstring(w);
    if (!detail && key == seen && IsWindowVisible(fps_wnd)) return;       /* nada mudou: a janela fica como esta */
    seen = key;
    BITMAPINFO bi = {}; bi.bmiHeader.biSize = sizeof bi.bmiHeader; bi.bmiHeader.biWidth = w; bi.bmiHeader.biHeight = -h; bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32;
    void* bits = nullptr; HDC mem = CreateCompatibleDC(nullptr); HBITMAP bmp = CreateDIBSection(mem, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
    if (!bmp) { DeleteDC(mem); return; }
    HGDIOBJ old = SelectObject(mem, bmp);
    {
        Bitmap b(w, h, w * 4, PixelFormat32bppPARGB, (BYTE*)bits); Graphics g(&b); g.Clear(Color(0, 0, 0, 0));
        g.SetSmoothingMode(SmoothingModeAntiAlias); g.SetTextRenderingHint(TextRenderingHintAntiAlias); g.SetPixelOffsetMode(PixelOffsetModeHalf);
        const RectF all(0, 0, (float)w, (float)h); round(g, all, 11 * s, Color(168, 40, 30, 72), Color(176, 12, 11, 30)); edge(g, all, 11 * s, Color(110, 255, 255, 255), Color(36, 255, 255, 255), s);
        const Color good(255, 122, 224, 150), mid(255, 250, 206, 84), bad(255, 255, 108, 120), tone = f.fps >= 57 ? good : f.fps >= 45 ? mid : bad;
        SolidBrush dot(tone); g.FillEllipse(&dot, 10 * s, 11 * s, 8 * s, 8 * s);
        text(g, num, RectF(22 * s, 0, wn + 4 * s, 30 * s), 19 * s, kWhite);
        text(g, L"FPS", RectF(22 * s + wn, 2 * s, 34 * s, 28 * s), 11 * s, kSoft);
        if (!extra.empty()) text(g, extra, RectF(24 * s + wn + 28 * s, s, we + 8 * s, 29 * s), 14 * s, kAccent);
        if (detail) {
            wchar_t t[48]; swprintf(t, 48, L"%.1f ms", f.ms); text(g, t, RectF(10 * s, 29 * s, 70 * s, 16 * s), 11.5f * s, kSoft, StringAlignmentNear, false);
            swprintf(t, 48, L"1%%: %u", f.low); text(g, t, RectF(w - 90 * s, 29 * s, 80 * s, 16 * s), 11.5f * s, kSoft, StringAlignmentFar, false);
            const RectF box(10 * s, 48 * s, w - 20 * s, 24 * s); Pen base(Color(60, 255, 255, 255), s);  /* a linha e o quadro de 1/60 s */
            const auto y = [&](float ms) { return box.Y + box.Height - std::min(ms, 50.f) / 50 * box.Height; };
            g.DrawLine(&base, box.X, y(16.7f), box.X + box.Width, y(16.7f));
            const unsigned have = std::min(ticks.n, 120u); std::vector<PointF> p;
            for (unsigned i = 0; i < have; i++) p.push_back(PointF(box.X + box.Width - i * box.Width / 119, y(ticks.ms[(ticks.n - 1 - i) % kTicks])));
            if (p.size() > 1) { Pen line(tone, 1.4f * s); g.DrawLines(&line, p.data(), (INT)p.size()); }
        }
    }
    SIZE size = {w, h}; POINT zero = {0, 0}, pos = at; BLENDFUNCTION bf = {AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
    UpdateLayeredWindow(fps_wnd, nullptr, &pos, &size, mem, &zero, 0, &bf, ULW_ALPHA);
    SelectObject(mem, old); DeleteObject(bmp); DeleteDC(mem);
    if (!IsWindowVisible(fps_wnd)) ShowWindow(fps_wnd, SW_SHOWNOACTIVATE);
}

static LRESULT CALLBACK fps_proc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    if (m == WM_NCHITTEST) return HTTRANSPARENT;
    if (m == WM_TIMER) {
        static ULONGLONG t0 = 0; static unsigned long long out0 = 0;
        const ULONGLONG now = GetTickCount64(); const unsigned long long out = d3_interp_shown();
        if (!t0 || now - t0 >= 1000) { if (t0) fps_extra = (unsigned)((out - out0) * 1000ull / (now - t0)); t0 = now; out0 = out; }
        fps_draw();
        return 0;
    }
    return DefWindowProcW(h, m, w, l);
}

static void ensure_fps_window()
{
    if (fps_wnd || !game) return;
    WNDCLASSEXW wc = {sizeof(wc)};
    wc.lpfnWndProc = fps_proc;
    wc.hInstance = GetModuleHandleW(nullptr);
    wc.lpszClassName = L"d3_fps";
    RegisterClassExW(&wc);
    fps_wnd = CreateWindowExW(WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, L"d3_fps", L"", WS_POPUP, 0, 0, 1, 1, game, nullptr, wc.hInstance, nullptr);
    if (fps_wnd) SetTimer(fps_wnd, 1, 250, nullptr);
}
