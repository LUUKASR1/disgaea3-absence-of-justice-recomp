/* Tela de carregamento da abertura: a imagem dados/loading.jpg (ou .png) da pessoa, da criacao da janela ate o titulo ou o video do jogo.
 * Antes ficavam a janela vazia e o "Now Loading". Sem o arquivo, tudo segue como era. Incluido por d2_d3d12_options.inc, dentro de d2opt. */
static HWND ab_wnd = nullptr; static std::unique_ptr<Gdiplus::Bitmap> ab_img; static RECT ab_at = {}; static ULONGLONG ab_t0 = 0, ab_fim = 0; static std::atomic<int> ab_video{0};
static void ab_draw(BYTE alpha)
{
    using namespace Gdiplus;
    RECT c; GetClientRect(game, &c); POINT o = {0, 0}; ClientToScreen(game, &o); const int w = c.right, h = c.bottom; if (w < 16 || h < 16) return;
    BLENDFUNCTION bf = {AC_SRC_OVER, 0, alpha, 0}; const RECT at = {o.x, o.y, o.x + w, o.y + h};
    if (EqualRect(&at, &ab_at)) { UpdateLayeredWindow(ab_wnd, nullptr, nullptr, nullptr, nullptr, nullptr, 0, &bf, ULW_ALPHA); return; }
    ab_at = at; BITMAPINFO bi = {}; bi.bmiHeader.biSize = sizeof bi.bmiHeader; bi.bmiHeader.biWidth = w; bi.bmiHeader.biHeight = -h; bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32;
    void* bits = nullptr; HDC mem = CreateCompatibleDC(nullptr); HBITMAP bmp = CreateDIBSection(mem, &bi, DIB_RGB_COLORS, &bits, nullptr, 0); if (!bmp) { DeleteDC(mem); return; }
    HGDIOBJ old = SelectObject(mem, bmp);
    { Bitmap b(w, h, w * 4, PixelFormat32bppRGB, (BYTE*)bits); Graphics g(&b); g.Clear(Color(255, 0, 0, 0)); g.SetInterpolationMode(InterpolationModeHighQualityBicubic); g.SetPixelOffsetMode(PixelOffsetModeHalf);
      const float iw = (float)ab_img->GetWidth(), ih = (float)ab_img->GetHeight(), k = std::min(w / iw, h / ih); ImageAttributes ia; ia.SetWrapMode(WrapModeTileFlipXY);
      g.DrawImage(ab_img.get(), RectF((w - iw * k) / 2, (h - ih * k) / 2, iw * k, ih * k), 0, 0, iw, ih, UnitPixel, &ia); }
    SIZE size = {w, h}; POINT zero = {0, 0}, pos = {o.x, o.y}; UpdateLayeredWindow(ab_wnd, nullptr, &pos, &size, mem, &zero, 0, &bf, ULW_ALPHA);
    SelectObject(mem, old); DeleteObject(bmp); DeleteDC(mem); ShowWindow(ab_wnd, SW_SHOWNOACTIVATE);
}
static void ab_open()
{
    const char* dir = getenv("D2_SETTINGS_DIR"); if (!game || ab_wnd || !d2glass::start()) return;
    for (const char* name : {"loading.jpg", "loading.png"}) {
        const std::wstring p = W(std::string(dir && *dir ? dir : ".") + "\\" + name); if (GetFileAttributesW(p.c_str()) == INVALID_FILE_ATTRIBUTES) continue;
        auto i = std::make_unique<Gdiplus::Bitmap>(p.c_str()); if (i->GetLastStatus() == Gdiplus::Ok && i->GetWidth() >= 64 && i->GetHeight() >= 64) { ab_img = std::move(i); break; } }
    if (!ab_img) return;
    WNDCLASSEXW wc = {sizeof(wc)}; wc.lpfnWndProc = DefWindowProcW; wc.hInstance = GetModuleHandleW(nullptr); wc.lpszClassName = L"d3_abertura"; RegisterClassExW(&wc);
    ab_wnd = CreateWindowExW(WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, L"d3_abertura", L"", WS_POPUP, 0, 0, 1, 1, game, nullptr, wc.hInstance, nullptr);
    if (ab_wnd) { ab_t0 = GetTickCount64(); ab_draw(255); }
}
/* A cada quadro. O carregamento desenha no maximo duas coisas; o titulo, mais de 40. */
static void ab_tick(unsigned draws)
{
    if (!ab_wnd) return;
    const ULONGLONG now = GetTickCount64(); if (!ab_fim && (draws >= 8 || ab_video.load() || now - ab_t0 > 30000)) ab_fim = now;
    const ULONGLONG gone = ab_fim ? now - ab_fim : 0;
    if (gone < 400 && IsWindowVisible(game) && !IsIconic(game)) { ab_draw((BYTE)(255 - gone * 255 / 400)); return; }
    if (ab_fim) { DestroyWindow(ab_wnd); ab_wnd = nullptr; ab_img.reset(); }
}
