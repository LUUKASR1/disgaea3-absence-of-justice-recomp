/* Visual "vidro" do menu F1, das caixas de salvar/carregar e dos avisos. O fundo e a propria imagem do jogo, copiada da tela
 * quando a janela abre e desfocada aqui; os cantos usam a copia nitida, entao nao ha serrilhado. Tudo em GDI+. */
#include <objidl.h>
namespace Gdiplus { using std::max; using std::min; }
#include <gdiplus.h>
namespace d2glass {
using namespace Gdiplus;

static bool start()
{
    static const bool ok = [] { GdiplusStartupInput in; static ULONG_PTR token; return GdiplusStartup(&token, &in, nullptr) == Ok; }();
    return ok;
}

struct Backdrop {
    std::unique_ptr<Bitmap> sharp, blur; POINT origin = {0, 0}; SIZE shown = {0, 0};
    void place(HWND game) { RECT c; if (GetClientRect(game, &c) && c.right > 0) shown = SIZE{c.right, c.bottom}; origin = POINT{0, 0}; ClientToScreen(game, &origin); }   /* the window changed: the same picture, stretched */
    /* client area of the game, taken while our own window is still hidden */
    void take(HWND game)
    {
        sharp.reset(); blur.reset();
        RECT c; if (!start() || !GetClientRect(game, &c) || c.right < 16 || c.bottom < 16) return;
        place(game);
        HDC screen = GetDC(nullptr), mem = CreateCompatibleDC(screen); HBITMAP bmp = CreateCompatibleBitmap(screen, c.right, c.bottom); HGDIOBJ old = SelectObject(mem, bmp);
        const BOOL copied = BitBlt(mem, 0, 0, c.right, c.bottom, screen, origin.x, origin.y, SRCCOPY); SelectObject(mem, old);
        if (copied) sharp.reset(Bitmap::FromHBITMAP(bmp, nullptr));
        DeleteObject(bmp); DeleteDC(mem); ReleaseDC(nullptr, screen);
        if (!sharp || sharp->GetLastStatus() != Ok) { sharp.reset(); return; }
        soften();
    }
    void soften()
    {
        const struct { int right, bottom; } c = {(int)sharp->GetWidth(), (int)sharp->GetHeight()};
        const int k = std::max(4, (int)(c.bottom / 135)), w = c.right / k, h = c.bottom / k;
        auto small = std::make_unique<Bitmap>(w, h, PixelFormat32bppRGB);
        { Graphics g(small.get()); g.SetInterpolationMode(InterpolationModeHighQualityBilinear); g.SetPixelOffsetMode(PixelOffsetModeHalf); g.DrawImage(sharp.get(), Rect(0, 0, w, h), 0, 0, (INT)c.right, (INT)c.bottom, UnitPixel); }
        BitmapData d; Rect all(0, 0, w, h);
        if (small->LockBits(&all, ImageLockModeRead | ImageLockModeWrite, PixelFormat32bppRGB, &d) == Ok) {
            std::vector<BYTE> tmp((size_t)w * h * 4);
            auto pass = [&](BYTE* src, int ss, BYTE* dst, int ds, int n, int lines, int step, int line, int dstep, int dline) {
                (void)ss; (void)ds; const int r = 4;
                for (int y = 0; y < lines; y++) for (int ch = 0; ch < 3; ch++) {
                    const BYTE* s = src + y * line + ch; BYTE* o = dst + y * dline + ch; int sum = 0;
                    for (int i = -r; i <= r; i++) sum += s[std::clamp(i, 0, n - 1) * step];
                    for (int x = 0; x < n; x++) { o[x * dstep] = (BYTE)(sum / (2 * r + 1)); sum += s[std::min(x + r + 1, n - 1) * step] - s[std::max(x - r, 0) * step]; }
                }
            };
            BYTE* p = (BYTE*)d.Scan0;
            for (int i = 0; i < 3; i++) { pass(p, 0, tmp.data(), 0, w, h, 4, d.Stride, 4, w * 4); pass(tmp.data(), 0, p, 0, h, w, w * 4, 4, d.Stride, 4); }
            small->UnlockBits(&d);
        }
        blur = std::move(small);
    }
};

static void shape(GraphicsPath& p, RectF r, float a)
{
    a = std::min(a * 2, std::min(r.Width, r.Height));
    p.AddArc(r.X, r.Y, a, a, 180, 90); p.AddArc(r.X + r.Width - a, r.Y, a, a, 270, 90);
    p.AddArc(r.X + r.Width - a, r.Y + r.Height - a, a, a, 0, 90); p.AddArc(r.X, r.Y + r.Height - a, a, a, 90, 90); p.CloseFigure();
}
static void round(Graphics& g, RectF r, float a, Color top, Color bottom)
{
    GraphicsPath p; shape(p, r, a);
    LinearGradientBrush b(PointF(0, r.Y - 1), PointF(0, r.Y + r.Height + 1), top, bottom); g.FillPath(&b, &p);
}
/* Cadeado do trofeu que falta; s = altura. O icone continua com as cores do jogo (bronze, prata, ouro), so mais escuro. */
static const ColorMatrix kFalta = {{{.50f, 0, 0, 0, 0}, {0, .50f, 0, 0, 0}, {0, 0, .52f, 0, 0}, {0, 0, 0, 1, 0}, {0, 0, 0, 0, 1}}};
static void cadeado(Graphics& g, float x, float y, float s)
{
    SolidBrush fundo(Color(215, 14, 16, 24)), corpo(Color(255, 214, 218, 230)); g.FillEllipse(&fundo, x - s * .32f, y - s * .22f, s * 1.44f, s * 1.44f);
    Pen arco(Color(255, 214, 218, 230), s * .13f); g.DrawArc(&arco, x + s * .19f, y, s * .42f, s * .62f, 180, 180); g.FillRectangle(&corpo, x + s * .06f, y + s * .36f, s * .68f, s * .52f);
}
static void edge(Graphics& g, RectF r, float a, Color top, Color bottom, float w)
{
    GraphicsPath p; shape(p, RectF(r.X + w / 2, r.Y + w / 2, r.Width - w, r.Height - w), a);
    LinearGradientBrush b(PointF(0, r.Y - 1), PointF(0, r.Y + r.Height + 1), top, bottom); Pen pen(&b, w); g.DrawPath(&pen, &p);
}

/* The sheet of glass itself. win: the window's top-left corner on the screen. */
static void sheet(Graphics& g, const Backdrop& bd, POINT win, int w, int h, float s, float radius)
{
    g.SetSmoothingMode(SmoothingModeAntiAlias); g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit); g.SetPixelOffsetMode(PixelOffsetModeHalf);
    const float ox = (float)(bd.origin.x - win.x), oy = (float)(bd.origin.y - win.y); const RectF all(0, 0, (float)w, (float)h);
    if (bd.sharp) g.DrawImage(bd.sharp.get(), RectF(ox, oy, (float)bd.shown.cx, (float)bd.shown.cy), 0, 0, (float)bd.sharp->GetWidth(), (float)bd.sharp->GetHeight(), UnitPixel);
    else g.Clear(Color(255, 10, 12, 18));
    GraphicsPath p; shape(p, all, radius * s);
    if (bd.sharp && bd.blur) {
        g.SetInterpolationMode(InterpolationModeHighQualityBicubic);
        TextureBrush t(bd.blur.get(), WrapModeClamp); const float k = (float)bd.shown.cx / bd.blur->GetWidth(), v = (float)bd.shown.cy / bd.blur->GetHeight();
        Matrix m(k, 0, 0, v, ox, oy); t.SetTransform(&m); g.FillPath(&t, &p);
    }
    LinearGradientBrush tint(PointF(0, -1), PointF(0, (float)h + 1), Color(206, 16, 20, 30), Color(232, 10, 12, 18)); g.FillPath(&tint, &p);
    { Region keep; g.GetClip(&keep); g.SetClip(&p, CombineModeIntersect);                   /* subtle sheen on upper obsidian edge */
      LinearGradientBrush sh(PointF(0, 0), PointF(0, h * 0.36f + 1), Color(24, 240, 228, 204), Color(0, 240, 228, 204)); g.FillRectangle(&sh, 0.f, 0.f, (float)w, h * 0.36f); g.SetClip(&keep); }
    edge(g, all, radius * s, Color(235, 217, 166, 72), Color(135, 200, 50, 70), std::max(1.2f, 1.5f * s));
    { SolidBrush dm(Color(220, 217, 166, 72)); const float d = 2.6f * s, ins = 11.f * s;
      const PointF pts[4] = {{ins, ins}, {w - ins, ins}, {ins, h - ins}, {w - ins, h - ins}};
      for (auto& pt : pts) { PointF q[4] = {{pt.X, pt.Y - d}, {pt.X + d, pt.Y}, {pt.X, pt.Y + d}, {pt.X - d, pt.Y}}; g.FillPolygon(&dm, q, 4); } }
}

static void text(Graphics& g, const std::wstring& t, RectF r, float px, Color c, StringAlignment al = StringAlignmentNear, bool bold = true, bool wrap = false)
{
    if (t.empty()) return;
    static const wchar_t* const names[] = {L"Segoe UI", L"Tahoma", L"Arial"};
    std::unique_ptr<FontFamily> fam; const INT st = bold ? FontStyleBold : FontStyleRegular;
    for (auto n : names) { fam = std::make_unique<FontFamily>(n); if (fam->IsAvailable() && fam->IsStyleAvailable(st)) break; fam.reset(); }
    Font f(fam ? fam.get() : FontFamily::GenericSansSerif(), px, st, UnitPixel);
    StringFormat sf(wrap ? 0 : StringFormatFlagsNoWrap); sf.SetAlignment(al); sf.SetLineAlignment(wrap ? StringAlignmentNear : StringAlignmentCenter);
    sf.SetTrimming(StringTrimmingEllipsisCharacter);
    SolidBrush sh(Color((BYTE)(c.GetA() * 110 / 255), 0, 0, 0)), b(c); RectF o(r.X, r.Y + std::max(1.f, px / 18), r.Width, r.Height);
    g.DrawString(t.c_str(), -1, &f, o, &sf, &sh); g.DrawString(t.c_str(), -1, &f, r, &sf, &b);
}
static float width(Graphics& g, const std::wstring& t, float px, bool bold = true)
{
    FontFamily seg(L"Segoe UI"); const FontFamily* fam = seg.IsAvailable() ? &seg : FontFamily::GenericSansSerif();
    Font f(fam, px, bold ? FontStyleBold : FontStyleRegular, UnitPixel); RectF b; g.MeasureString(t.c_str(), -1, &f, PointF(0, 0), &b); return b.Width;
}
static void chevron(Graphics& g, float x, float y, float s, int dir, Color c)
{
    Pen p(c, 2.f * s); p.SetStartCap(LineCapRound); p.SetEndCap(LineCapRound); p.SetLineJoin(LineJoinRound);
    PointF q[3] = {{x - 3 * s * dir, y - 5 * s}, {x + 3 * s * dir, y}, {x - 3 * s * dir, y + 5 * s}}; g.DrawLines(&p, q, 3);
}
static void toggle(Graphics& g, float right, float cy, float s, bool on, bool enabled)
{
    const RectF r(right - 46 * s, cy - 12 * s, 46 * s, 24 * s); const BYTE a = enabled ? 255 : 90;
    if (on) round(g, r, 12 * s, Color(a, 200, 50, 70), Color(a, 124, 24, 40)); else round(g, r, 12 * s, Color(110, 26, 30, 42), Color(90, 16, 19, 28));
    edge(g, r, 12 * s, on ? Color(a, 217, 166, 72) : Color(110, 62, 69, 84), on ? Color(a, 160, 40, 58) : Color(70, 62, 69, 84), s);
    SolidBrush k(Color(a, 242, 238, 228)); g.FillEllipse(&k, (on ? r.X + r.Width - 21 * s : r.X + 3 * s), cy - 9 * s, 18 * s, 18 * s);
}
const Color kWhite(255, 242, 238, 228), kSoft(255, 181, 189, 203), kDim(255, 126, 134, 150), kAccent(255, 240, 195, 94);
static void highlight(Graphics& g, RectF r, float s) { round(g, r, 11 * s, Color(175, 42, 48, 66), Color(165, 24, 28, 38)); edge(g, r, 11 * s, Color(195, 217, 166, 72), Color(95, 200, 50, 70), s); }
static void active(Graphics& g, RectF r, float s) { round(g, r, 11 * s, Color(238, 184, 42, 62), Color(228, 108, 20, 34)); edge(g, r, 11 * s, Color(235, 240, 195, 94), Color(165, 200, 50, 70), std::max(1.f, 1.3f * s)); }
} // namespace d2glass
