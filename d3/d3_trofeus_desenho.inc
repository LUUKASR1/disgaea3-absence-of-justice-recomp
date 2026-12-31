/* Icone de trofeu desenhado pelo port, para quando nao ha o do jogo (TROPHY.TRP): cor do grau, caveira nos piratas, marca curta nos outros.
 * Usado pelo jogo (d3_trofeus_aba.inc) e pelo launcher (trofeus_launcher.inc). GDI+ ja ligado. */
#include "d3_trofeus_lista.h"
static std::unique_ptr<Gdiplus::Bitmap> d3_trofeu_desenho(int id, int px)
{
    using namespace Gdiplus;
    if (id < 0 || id > 50 || px < 8) return nullptr;
    const D3TrofeuFixo& t = kD3Trofeus[id]; const float k = px / 64.f;
    const Color cor = t.grau == 'P' ? Color(255, 156, 214, 255) : t.grau == 'G' ? Color(255, 255, 206, 84) : t.grau == 'S' ? Color(255, 214, 218, 230) : Color(255, 226, 150, 98);
    auto b = std::make_unique<Bitmap>(px, px, PixelFormat32bppPARGB); Graphics g(b.get());
    g.SetSmoothingMode(SmoothingModeAntiAlias); g.SetTextRenderingHint(TextRenderingHintAntiAlias); g.ScaleTransform(k, k);
    LinearGradientBrush fundo(PointF(0, 0), PointF(64, 64), Color(255, 74, 20, 36), Color(255, 16, 14, 26)); g.FillRectangle(&fundo, 0.f, 0.f, 64.f, 64.f);
    { Pen raio(Color(26, 255, 255, 255), 3); for (int i = -64; i < 64; i += 12) g.DrawLine(&raio, (float)i, 64.f, i + 64.f, 0.f); }
    SolidBrush c(cor), escuro(Color(255, 24, 16, 28)); Pen traco(cor, 3.2f);
    if (!*t.marca) {                                     /* piratas: caveira e ossos */
        Pen osso(cor, 5); osso.SetStartCap(LineCapRound); osso.SetEndCap(LineCapRound);
        g.DrawLine(&osso, 12.f, 44.f, 52.f, 56.f); g.DrawLine(&osso, 52.f, 44.f, 12.f, 56.f);
        g.FillEllipse(&c, 14.f, 8.f, 36.f, 32.f); g.FillRectangle(&c, 22.f, 32.f, 20.f, 13.f);
        g.FillEllipse(&escuro, 20.f, 19.f, 10.f, 11.f); g.FillEllipse(&escuro, 34.f, 19.f, 10.f, 11.f);
        const PointF nariz[3] = {{32, 30}, {29, 35}, {35, 35}}; g.FillPolygon(&escuro, nariz, 3);
        for (float x : {27.f, 31.f, 35.f}) g.FillRectangle(&escuro, x, 39.f, 1.8f, 6.f);
    } else if (*t.marca == '*') {                        /* platina: estrela */
        PointF e[10]; for (int i = 0; i < 10; i++) { const float a = (float)i * 0.6283185f - 1.5707963f, r = i & 1 ? 10.5f : 25.f; e[i] = {32 + r * cosf(a), 33 + r * sinf(a)}; }
        g.FillPolygon(&c, e, 10);
    } else {                                             /* taca com a marca embaixo */
        g.DrawArc(&traco, 13.f, 9.f, 12.f, 13.f, 90, 180); g.DrawArc(&traco, 39.f, 9.f, 12.f, 13.f, 270, 180);
        const PointF q[4] = {{19, 6}, {45, 6}, {40, 26}, {24, 26}}; g.FillPolygon(&c, q, 4);
        g.FillRectangle(&c, 29.5f, 25.f, 5.f, 6.f); g.FillRectangle(&c, 22.f, 30.f, 20.f, 4.f);
        wchar_t m[16] = {}; for (int i = 0; i < 15 && t.marca[i]; i++) m[i] = (unsigned char)t.marca[i];
        const size_t n = wcslen(m); FontFamily fam(L"Segoe UI"); StringFormat f; f.SetAlignment(StringAlignmentCenter); f.SetLineAlignment(StringAlignmentCenter); f.SetFormatFlags(StringFormatFlagsNoWrap);
        Font letra(fam.IsAvailable() && fam.IsStyleAvailable(FontStyleBold) ? &fam : FontFamily::GenericSansSerif(), n <= 2 ? 25.f : n <= 3 ? 23.f : n == 4 ? 20.f : 17.f, FontStyleBold, UnitPixel); SolidBrush branco(Color(255, 250, 244, 232));
        g.DrawString(m, -1, &letra, RectF(-8, 34, 80, 30), &f, &branco);
    }
    return b;
}
