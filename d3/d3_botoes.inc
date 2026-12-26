/* Icones de controle Xbox para a folha de botoes do jogo (button.txf, 256x256). So os botoes sao redesenhados; o resto da folha
 * e a imagem do proprio jogo, ampliada. O resultado e devolvido em RGBA, 2x maior. */
namespace d2glass {
static std::vector<std::wstring> caps;                     /* teclas de X, circulo, quadrado, triangulo, L1, R1, L2, R2, Start, Select */
static uint8_t* buttons(const uint8_t* argb, uint32_t w, uint32_t h, uint32_t* ow, uint32_t* oh, bool keys)
{
    if (!start() || w != 256 || h != 256) return nullptr;
    const int N = 512; Bitmap src(256, 256, PixelFormat32bppARGB), out(N, N, PixelFormat32bppARGB); BitmapData d; Rect a(0, 0, 256, 256);
    if (src.LockBits(&a, ImageLockModeWrite, PixelFormat32bppARGB, &d) != Ok) return nullptr;
    for (int y = 0; y < 256; y++) for (int x = 0; x < 256; x++) { const uint8_t* s = argb + (y * 256 + x) * 4; BYTE* o = (BYTE*)d.Scan0 + y * d.Stride + x * 4; o[0] = s[3]; o[1] = s[2]; o[2] = s[1]; o[3] = s[0]; }
    src.UnlockBits(&d);
    {
        Graphics g(&out); g.Clear(Color(0, 0, 0, 0)); g.SetInterpolationMode(InterpolationModeHighQualityBicubic); g.SetPixelOffsetMode(PixelOffsetModeHalf);
        g.DrawImage(&src, Rect(0, 0, N, N), 0, 0, 256, 256, UnitPixel);
        auto erase = [&](float x, float y, float cw, float ch) { g.SetCompositingMode(CompositingModeSourceCopy); SolidBrush b(Color(0, 0, 0, 0)); g.SetSmoothingMode(SmoothingModeNone); g.FillRectangle(&b, x * 2, y * 2, cw * 2, ch * 2);
            g.SetCompositingMode(CompositingModeSourceOver); g.SetSmoothingMode(SmoothingModeAntiAlias); };
        g.SetTextRenderingHint(TextRenderingHintAntiAlias);
        const Color ink(255, 24, 22, 38), up(255, 92, 92, 104), down(255, 44, 44, 54);
        auto letter = [&](const wchar_t* t, RectF r, float px, Color c) { FontFamily seg(L"Segoe UI"); Font f(seg.IsAvailable() ? &seg : FontFamily::GenericSansSerif(), px, FontStyleBold, UnitPixel); StringFormat sf; sf.SetAlignment(StringAlignmentCenter); sf.SetLineAlignment(StringAlignmentCenter); sf.SetFormatFlags(StringFormatFlagsNoWrap); SolidBrush b(c); g.DrawString(t, -1, &f, r, &sf, &b); };
        auto disc = [&](float x, float y, const wchar_t* t, Color c) {                    /* 30x26 cell of the sheet */
            const RectF r(x * 2 + 5, y * 2, 50, 50); SolidBrush k(ink); g.FillEllipse(&k, r);
            const RectF in(r.X + 3.5f, r.Y + 3.5f, 43, 43); LinearGradientBrush b(PointF(0, in.Y), PointF(0, in.Y + 43), up, down); g.FillEllipse(&b, in);
            Pen p(c, 3); g.DrawEllipse(&p, RectF(in.X + 1, in.Y + 1, 41, 41)); letter(t, RectF(r.X, r.Y + 1, 50, 50), 31, c); };
        auto key = [&](float x, float y, float cw, float ch, const wchar_t* t, bool trigger, float px) {
            const RectF r(x * 2, y * 2, cw * 2, ch * 2); round(g, r, trigger ? 20 : 12, ink, ink); round(g, RectF(r.X + 3.5f, r.Y + 3.5f, r.Width - 7, r.Height - 7), trigger ? 17 : 9, up, down); letter(t, r, px, Color(255, 240, 238, 246)); };
        const Color A(255, 122, 214, 96), B(255, 244, 98, 88), X(255, 92, 170, 250), Y(255, 250, 206, 72);
        erase(0, 0, 128, 62); erase(0, 62, 128, 60);
        /* tecla: a base mais escura e a face clara, com a letra */
        auto cap = [&](float x, float y, float cw, float ch, const std::wstring& t) {
            const RectF r(x * 2 + 1, y * 2 + 1, cw * 2 - 2, ch * 2 - 2); round(g, r, 11, ink, ink); round(g, RectF(r.X + 3, r.Y + 3, r.Width - 6, r.Height - 6), 8, Color(255, 176, 172, 192), Color(255, 128, 124, 146));
            const RectF f(r.X + 6, r.Y + 4, r.Width - 12, r.Height - 14); round(g, f, 6, Color(255, 252, 251, 255), Color(255, 222, 219, 234));
            float px = std::min(34.f, f.Height * 0.98f); const float has = width(g, t, px); if (has > f.Width + 6) px *= (f.Width + 6) / has; letter(t.c_str(), RectF(f.X - 12, f.Y, f.Width + 24, f.Height + 1), px, Color(255, 40, 34, 66)); };
        if (keys && caps.size() == 10) {
            cap(5, 3, 30, 26, caps[2]); cap(45, 3, 30, 26, caps[3]); cap(85, 3, 30, 26, caps[1]); cap(5, 67, 30, 26, caps[0]);
            cap(6, 33, 36, 24, caps[5]); cap(48, 33, 36, 24, caps[7]); cap(46, 69, 36, 24, caps[4]); cap(88, 69, 36, 24, caps[6]);
            cap(1, 98, 68, 22, caps[9]); erase(8, 190, 40, 23); cap(12, 190, 28, 23, caps[3]);
        } else {
        disc(5, 3, L"X", X); disc(45, 3, L"Y", Y); disc(85, 3, L"B", B); disc(5, 67, L"A", A);
        key(6, 33, 36, 24, L"RB", false, 27); key(48, 33, 36, 24, L"RT", true, 27); key(46, 69, 36, 24, L"LB", false, 27); key(88, 69, 36, 24, L"LT", true, 27);
        key(1, 99, 68, 20, L"VIEW", false, 25);
        erase(8, 190, 40, 23); { const GraphicsState st = g.Save(); g.SetClip(RectF(0, 380, 100, 46)); disc(11, 194, L"Y", Y); g.Restore(st); }
        }
    }
    uint8_t* o = (uint8_t*)std::malloc((size_t)N * N * 4); Rect all(0, 0, N, N);
    if (!o || out.LockBits(&all, ImageLockModeRead, PixelFormat32bppARGB, &d) != Ok) { std::free(o); return nullptr; }
    for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) { const BYTE* s = (BYTE*)d.Scan0 + y * d.Stride + x * 4; uint8_t* q = o + (y * N + x) * 4; q[0] = s[2]; q[1] = s[1]; q[2] = s[0]; q[3] = s[3]; }
    out.UnlockBits(&d); *ow = *oh = N; return o;
}
static uint8_t* xbox_buttons(const uint8_t* p, uint32_t w, uint32_t h, uint32_t* ow, uint32_t* oh) { return buttons(p, w, h, ow, oh, false); }
static uint8_t* key_buttons(const uint8_t* p, uint32_t w, uint32_t h, uint32_t* ow, uint32_t* oh) { return buttons(p, w, h, ow, oh, true); }
}
