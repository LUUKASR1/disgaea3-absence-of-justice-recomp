/* Aba Trofeus: progresso, filtro e a lista com os icones do proprio jogo (src/d3_trofeus.cpp le tudo da copia da pessoa) ou, sem eles, os do port.
 * Incluido por d2_d3d12_options.inc, dentro de d2opt. */
#include "d3_trofeus_desenho.inc"
constexpr int kTrRows = 5;
static std::vector<D3Trofeu> trofeus; static std::vector<int> tr_list; static int tr_filter = 0, tr_top = 0;

/* a 1.00 nao tem codigo de trofeus: o port so reconhece alguns */
static const char* so_na_atualizacao() { return L("Só com a atualização 2.30 / 3.00", "Needs update 2.30 / 3.00"); }
static void trofeus_filtrar()
{
    tr_list.clear();
    for (int i = 0; i < (int)trofeus.size(); i++) if (tr_filter == 0 || (tr_filter == 2) == trofeus[i].tem) tr_list.push_back(i);
    tr_top = std::clamp(tr_top, 0, std::max(0, ((int)tr_list.size() + 1) / 2 - kTrRows));
}
static void trofeus_refresh() { trofeus = d3_trofeus(); trofeus_filtrar(); }
static void trofeus_rolar(int linhas) { tr_top += linhas; trofeus_filtrar(); }

/* icone do jogo no tamanho pedido; fica guardado */
static Gdiplus::Bitmap* trofeu_bitmap(int id, int px)
{
    using namespace Gdiplus;
    static std::vector<std::pair<int, std::unique_ptr<Bitmap>>> guardados;
    for (auto& g : guardados) if (g.first == id * 4096 + px) return g.second.get();
    std::unique_ptr<Bitmap> feito; const std::vector<uint8_t> png = d3_trofeu_icone(id);
    if (!png.empty() && d2glass::start()) if (HGLOBAL m = GlobalAlloc(GMEM_MOVEABLE, png.size())) {
        if (void* p = GlobalLock(m)) { memcpy(p, png.data(), png.size()); GlobalUnlock(m); }
        IStream* st = nullptr;
        if (CreateStreamOnHGlobal(m, TRUE, &st) == S_OK) {
            { Bitmap inteiro(st);
              if (inteiro.GetLastStatus() == Ok && inteiro.GetWidth() <= 1024 && inteiro.GetHeight() <= 1024) {
                  feito = std::make_unique<Bitmap>(px, px, PixelFormat32bppPARGB); Graphics g(feito.get()); g.SetInterpolationMode(InterpolationModeHighQualityBicubic); g.SetPixelOffsetMode(PixelOffsetModeHalf);
                  g.DrawImage(&inteiro, Rect(0, 0, px, px), 0, 0, (INT)inteiro.GetWidth(), (INT)inteiro.GetHeight(), UnitPixel); } }
            st->Release();
        } else GlobalFree(m);
    }
    if (!feito && d2glass::start()) feito = d3_trofeu_desenho(id, px);
    if (guardados.size() > 220) guardados.clear();
    guardados.emplace_back(id * 4096 + px, std::move(feito));
    return guardados.back().second.get();
}
static Gdiplus::Color trofeu_cor(char grau)
{
    using Gdiplus::Color;
    return grau == 'P' ? Color(255, 156, 214, 255) : grau == 'G' ? Color(255, 255, 206, 84) : grau == 'S' ? Color(255, 214, 218, 230) : Color(255, 226, 150, 98);
}
static void taca(Gdiplus::Graphics& g, float x, float y, float k, Gdiplus::Color c)       /* 16 x 16 vezes k */
{
    using namespace Gdiplus;
    SolidBrush b(c); Pen p(c, 1.6f * k);
    g.DrawArc(&p, x + 0.8f * k, y + 2 * k, 6 * k, 6 * k, 90, 180); g.DrawArc(&p, x + 9.2f * k, y + 2 * k, 6 * k, 6 * k, 270, 180);
    PointF q[4] = {{x + 3.4f * k, y + k}, {x + 12.6f * k, y + k}, {x + 11 * k, y + 8.6f * k}, {x + 5 * k, y + 8.6f * k}}; g.FillPolygon(&b, q, 4);
    g.FillEllipse(&b, x + 5 * k, y + 6 * k, 6 * k, 5 * k); g.FillRectangle(&b, x + 7 * k, y + 10 * k, 2 * k, 3 * k); g.FillRectangle(&b, x + 4.4f * k, y + 12.6f * k, 7.2f * k, 2 * k);
}

/* A selecao pelo teclado ou controle anda pelos cartoes e rola a lista. */
static void trofeus_nav(int dx, int dy)
{
    const int n = (int)tr_list.size(); int at = hover >= A_TR_CARD && hover < A_TR_CARD + n ? hover - A_TR_CARD : -1;
    if (at < 0) { if (hover == A_TR_FILTER && dx) activate(A_TR_FILTER, dx); else if (hover == A_TR_FILTER && dy > 0 && n) hover = A_TR_CARD + tr_top * 2; else hover = A_TR_FILTER; return; }
    if (dy < 0 && at < 2) { hover = A_TR_FILTER; return; }
    if (dx > 0 && !(at & 1) && at + 1 < n) at++; else if (dx < 0 && (at & 1)) at--; else if (dy) at = std::clamp(at + 2 * dy, 0, n - 1);
    if (at / 2 < tr_top) tr_top = at / 2; if (at / 2 >= tr_top + kTrRows) tr_top = at / 2 - kTrRows + 1;
    hover = A_TR_CARD + at;
}

static void trofeus_paint(Gdiplus::Graphics& g, float s, float cx, float cw)
{
    using namespace d2glass;
    auto R = [&](float x, float y, float w, float h) { return RectF(x * s, y * s, w * s, h * s); };
    if (trofeus.empty()) {
        text(g, W(L("Não deu para ler a lista de troféus.", "The trophy list could not be read.")), R(cx + 10, 80, cw - 20, 80), 17 * s, kSoft, StringAlignmentNear, false, true);
        return;
    }
    static const char ordem[4] = {'P', 'G', 'S', 'B'}; int tem[4] = {}, total[4] = {}, feitos = 0;
    for (const D3Trofeu& t : trofeus) for (int i = 0; i < 4; i++) if (t.grau == ordem[i]) { total[i]++; tem[i] += t.tem; feitos += t.tem; }
    const int pts = tem[1] * 90 + tem[2] * 30 + tem[3] * 15, todos = std::max(1, total[1] * 90 + total[2] * 30 + total[3] * 15), pct = pts * 100 / todos;  /* o mesmo peso da PSN */
    const bool platina = total[0] && tem[0] == total[0];

    const char* const filtros[3] = {L("Todos", "All"), L("Faltando", "Missing"), L("Conquistados", "Earned")};
    { const RectF r = R(cx + cw - 190, 26, 190, 34); add_hit(A_TR_FILTER, r);
      if (hover == A_TR_FILTER) highlight(g, r, s); else round(g, r, 11 * s, Color(44, 255, 255, 255), Color(22, 255, 255, 255));
      chevron(g, r.X + 14 * s, r.Y + r.Height / 2, s, -1, kAccent); chevron(g, r.X + r.Width - 14 * s, r.Y + r.Height / 2, s, 1, kAccent); text(g, W(filtros[tr_filter]), r, 15 * s, kAccent, StringAlignmentCenter); }

    { const RectF r = R(cx, 72, cw, 66); round(g, r, 13 * s, Color(40, 255, 255, 255), Color(20, 255, 255, 255)); taca(g, r.X + 14 * s, r.Y + 13 * s, 2.5f * s, platina ? trofeu_cor('P') : Color(110, 156, 214, 255)); }
    text(g, std::to_wstring(feitos) + L" / " + std::to_wstring(trofeus.size()), R(cx + 68, 76, 120, 28), 19 * s, kWhite);
    text(g, platina ? W(L("Platina conquistada", "Platinum earned")) : std::to_wstring(pct) + W(L("% até a platina", "% to the platinum")), R(cx + 160, 77, 220, 28), 14 * s, kSoft, StringAlignmentNear, false);
    for (int i = 0; i < 4; i++) { const float x = cx + cw - 274 + i * 68.f; taca(g, x * s, 82 * s, 1.1f * s, trofeu_cor(ordem[i])); text(g, std::to_wstring(tem[i]) + L"/" + std::to_wstring(total[i]), R(x + 20, 77, 50, 28), 13.5f * s, kWhite); }
    { const RectF r = R(cx + 68, 111, cw - 84, 12); round(g, r, 6 * s, Color(140, 20, 24, 34), Color(120, 14, 16, 24)); edge(g, r, 6 * s, Color(120, 62, 69, 84), Color(90, 62, 69, 84), s); const float w = r.Width * pct / 100; if (w > 12 * s) round(g, RectF(r.X, r.Y, w, r.Height), 6 * s, Color(255, 217, 166, 72), Color(255, 184, 42, 62)); }

    const float colw = (cw - 24) / 2, top = 146, passo = 82; const int px = (int)(58 * s);
    for (int k = tr_top * 2; k < (int)tr_list.size() && k < (tr_top + kTrRows) * 2; k++) {
        const D3Trofeu& t = trofeus[tr_list[k]]; const RectF r = R(cx + (k & 1) * (colw + 10), top + (k / 2 - tr_top) * passo, colw, passo - 7); add_hit(A_TR_CARD + k, r);
        if (hover == A_TR_CARD + k) highlight(g, r, s); else round(g, r, 11 * s, Color(t.tem ? 46 : 24, 255, 255, 255), Color(t.tem ? 26 : 12, 255, 255, 255));
        if (Bitmap* b = trofeu_bitmap(t.id, px)) {
            ImageAttributes ia; if (!t.tem) { const ColorMatrix m = {{{.21f, .21f, .21f, 0, 0}, {.50f, .50f, .50f, 0, 0}, {.08f, .08f, .08f, 0, 0}, {0, 0, 0, .55f, 0}, {0, 0, 0, 0, 1}}}; ia.SetColorMatrix(&m); }
            g.DrawImage(b, Rect((INT)(r.X + 8 * s), (INT)(r.Y + (r.Height - px) / 2), px, px), 0, 0, px, px, UnitPixel, &ia);
        }
        const float x = r.X + 76 * s; const Color c = trofeu_cor(t.grau); taca(g, x, r.Y + 9 * s, 0.95f * s, t.tem ? c : Color(150, c.GetR(), c.GetG(), c.GetB()));
        text(g, W(t.nome), RectF(x + 19 * s, r.Y + 5 * s, r.X + r.Width - x - 24 * s, 22 * s), 14.5f * s, t.tem ? kWhite : kSoft);
        text(g, W(cfg.lang ? t.texto_en : t.texto_pt), RectF(x, r.Y + 27 * s, r.X + r.Width - x - 6 * s, 32 * s), 11.5f * s, t.tem ? kSoft : Color(255, 184, 178, 206), StringAlignmentNear, false, true);
        if (!t.tem && !t.aqui) text(g, W(so_na_atualizacao()), RectF(x, r.Y + r.Height - 18 * s, r.X + r.Width - x - 8 * s, 15 * s), 10.5f * s, kSoft, StringAlignmentFar, false);
        if (t.tem && t.quando) {
            const time_t q = (time_t)t.quando; tm d = {}; wchar_t dia[32];
            if (!localtime_s(&d, &q) && wcsftime(dia, 32, cfg.lang ? L"%d %b %Y, %H:%M" : L"%d/%m/%Y %H:%M", &d)) text(g, dia, RectF(x, r.Y + r.Height - 18 * s, r.X + r.Width - x - 8 * s, 15 * s), 10.5f * s, kAccent, StringAlignmentFar, false);
        }
    }
    if (tr_list.empty()) text(g, W(tr_filter == 2 ? L("Nenhum troféu ainda. Bom jogo!", "No trophies yet. Have fun!") : L("Não falta nenhum. Parabéns!", "None missing. Congratulations!")), R(cx + 10, top + 10, cw - 20, 40), 17 * s, kSoft, StringAlignmentNear, false);
    if (const int linhas = ((int)tr_list.size() + 1) / 2; linhas > kTrRows) {                /* onde a lista esta */
        const float alt = kTrRows * passo - 7; round(g, R(cx + cw - 6, top, 5, alt), 2.5f * s, Color(40, 255, 255, 255), Color(40, 255, 255, 255));
        round(g, R(cx + cw - 6, top + alt * tr_top / linhas, 5, alt * kTrRows / linhas), 2.5f * s, kAccent, kAccent);
    }
    text(g, W(L("Roda do mouse, setas ou PgUp/PgDn rolam a lista. Os nomes ficam no original, como nos guias.", "The mouse wheel, the arrows or PgUp/PgDn scroll the list.")), R(cx + 10, kPanelH - 48, cw - 20, 20), 12.5f * s, kSoft, StringAlignmentNear, false);
}
