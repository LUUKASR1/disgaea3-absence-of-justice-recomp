/* Botoes de PlayStation ou de Xbox no launcher, conforme o controle ligado (ou a escolha em Video > Icones dos botoes). */
#include "../d3_controle_marca.inc"
enum { P_CROSS, P_CIRCLE, P_SQUARE, P_TRIANGLE, P_L1, P_R1, P_L2, P_R2, P_START, P_SELECT };
static bool pad_on = false;                                       /* um controle responde pelo XInput */
static int pad_brand()                                            /* 0 nenhum, 1 PlayStation, 2 Xbox */
{
    static const char* test = getenv("D3_CONTROLE"); if (test) { pad_on = true; return atoi(test); }      /* so para testes */
    const int k = num("icons", 0); const bool sony = d3_sony_pad();
    if (!pad_on && !sony) return 0;
    return k == 1 || k == 2 ? k : sony ? 1 : 2;
}
static float pad_glyph(Graphics& g, int b, int brand, float x, float cy)       /* devolve a largura */
{
    const float D = 23; const Color rim(255, 16, 16, 24), up(255, 84, 84, 98), down(255, 40, 40, 50);
    if (b <= P_TRIANGLE) {
        static const Color ps[4] = {Color(255, 128, 170, 236), Color(255, 240, 104, 100), Color(255, 232, 140, 200), Color(255, 92, 214, 170)};
        static const Color xb[4] = {Color(255, 122, 214, 96), Color(255, 244, 98, 88), Color(255, 92, 170, 250), Color(255, 250, 206, 72)};
        static const wchar_t* const xl[4] = {L"A", L"B", L"X", L"Y"}; const Color c = brand == 1 ? ps[b] : xb[b]; const RectF r(x, cy - D / 2, D, D);
        SolidBrush k(rim); g.FillEllipse(&k, r); LinearGradientBrush f(PointF(0, r.Y), PointF(0, r.Y + D), up, down); g.FillEllipse(&f, RectF(r.X + 1.5f, r.Y + 1.5f, D - 3, D - 3));
        if (brand == 2) { text(g, xl[b], RectF(x - 6, r.Y, D + 12, D), 14, c, StringAlignmentCenter); return D; }
        Pen p(c, 2.1f); p.SetLineJoin(LineJoinMiter); const float cx = x + D / 2;
        if (b == P_CROSS) { g.DrawLine(&p, cx - 4.6f, cy - 4.6f, cx + 4.6f, cy + 4.6f); g.DrawLine(&p, cx - 4.6f, cy + 4.6f, cx + 4.6f, cy - 4.6f); }
        else if (b == P_CIRCLE) g.DrawEllipse(&p, cx - 5.4f, cy - 5.4f, 10.8f, 10.8f);
        else if (b == P_SQUARE) g.DrawRectangle(&p, cx - 4.8f, cy - 4.8f, 9.6f, 9.6f);
        else { PointF q[] = {{cx, cy - 6.2f}, {cx + 5.8f, cy + 3.8f}, {cx - 5.8f, cy + 3.8f}}; g.DrawPolygon(&p, q, 3); }
        return D;
    }
    static const wchar_t* const name[2][6] = {{L"L1", L"R1", L"L2", L"R2", L"OPTIONS", L"SHARE"}, {L"LB", L"RB", L"LT", L"RT", L"MENU", L"VIEW"}};
    const float w = b >= P_START ? (brand == 1 && b == P_START ? 58.f : 46.f) : 32.f; const RectF r(x, cy - 10, w, 20);
    d2glass::round(g, r, 6, rim, rim); d2glass::round(g, RectF(r.X + 1.5f, r.Y + 1.5f, w - 3, 17), 5, up, down);
    text(g, name[brand - 1][b - P_L1], RectF(r.X - 6, r.Y, w + 12, 20), b >= P_START ? 10.5f : 12.5f, Color(255, 240, 238, 246), StringAlignmentCenter); return w;
}
static const T4 tPadPick{{L"Escolher", L"Select", L"決定", L"Elegir"}}, tPadBack{{L"Voltar", L"Back", L"戻る", L"Volver"}}, tPadTabs{{L"Abas", L"Tabs", L"タブ", L"Pestañas"}}, tPadPlay{{L"Jogar", L"Play", L"プレイ", L"Jugar"}};
/* A legenda no rodape, encostada na direita. */
static void pad_legend(Graphics& g, float right, float cy)
{
    const int brand = pad_brand(); if (!brand || !pad_on) return;
    const struct { int a, b; const T4* t; float w; } k[4] = {{P_START, -1, &tPadPlay, 48}, {P_L1, P_R1, &tPadTabs, 62}, {P_CIRCLE, -1, &tPadBack, 50}, {P_CROSS, -1, &tPadPick, 60}};
    float x = right;
    for (const auto& i : k) { x -= i.w; text(g, i.t->get(), RectF(x, cy - 11, i.w, 22), 13, ink2(), StringAlignmentNear, FontStyleRegular);
        const float one = i.a >= P_START ? (brand == 1 ? 58.f : 46.f) : i.a >= P_L1 ? 32.f : 23.f; x -= one + 5 + (i.b >= 0 ? 35 : 0);
        const float w = pad_glyph(g, i.a, brand, x, cy); if (i.b >= 0) pad_glyph(g, i.b, brand, x + w + 3, cy); x -= 12; }
}
