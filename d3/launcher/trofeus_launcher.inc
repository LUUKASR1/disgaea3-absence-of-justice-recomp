/* Galeria de Trofeus no launcher (lida em tempo de execucao do TROPHY.TRP da copia do jogador + gamedata/trophies).
 * Nada do jogo vai dentro do Disgaea3.exe. Estilo obsidian/prata/ouro/carmesim inspirado no launcher do D2. */
struct LTr {
    int id = 0; char grau = 'B'; bool tem = false; uint64_t quando = 0;
    std::wstring nome, texto_en, texto_pt;
    std::unique_ptr<Bitmap> icon;
};
static std::vector<LTr> g_tr;
static std::vector<int> g_tr_view;
static std::vector<uint8_t> g_tr_trp;
static std::string g_tr_comm;
static int g_tr_filter = 0, g_tr_scroll = 0;   /* 0=All, 1=Earned, 2=Missing */

static uint64_t tr_be(const uint8_t* p, int n) { uint64_t v = 0; while (n--) v = v << 8 | *p++; return v; }
static bool tr_peca(const char* nome, const uint8_t** p, size_t* n)
{
    const auto& d = g_tr_trp;
    if (d.size() < 64 || tr_be(d.data(), 4) != 0xDCA24D00u) return false;
    const uint64_t total = tr_be(&d[16], 4), passo = tr_be(&d[20], 4);
    if (passo < 48 || passo > 4096) return false;
    for (uint64_t i = 0; i < total && 64 + (i + 1) * passo <= d.size(); i++) {
        const uint8_t* e = &d[64 + i * passo];
        if (strnlen((const char*)e, 32) == 32 || _stricmp((const char*)e, nome)) continue;
        const uint64_t o = tr_be(e + 32, 8), t = tr_be(e + 40, 8);
        if (o > d.size() || t > d.size() - o) return false;
        *p = d.data() + o; *n = (size_t)t; return true;
    }
    return false;
}
static std::string tr_tag(const std::string& t, size_t de, size_t ate, const char* a0, const char* b0)
{
    size_t a = t.find(a0, de); if (a == std::string::npos || a >= ate) return {};
    a += strlen(a0); const size_t b = t.find(b0, a); if (b == std::string::npos || b > ate) return {};
    std::string s = t.substr(a, b - a);
    static const char* const sim[5][2] = {{"&lt;", "<"}, {"&gt;", ">"}, {"&quot;", "\""}, {"&apos;", "'"}, {"&amp;", "&"}};
    for (const auto& c : sim) for (size_t p = 0; (p = s.find(c[0], p)) != std::string::npos; p += strlen(c[1])) s.replace(p, strlen(c[0]), c[1]);
    return s;
}
static std::unique_ptr<Bitmap> tr_load_png(int id)
{
    char nome[16]; snprintf(nome, sizeof nome, "TROP%03d.PNG", id);
    const uint8_t* p; size_t n; if (!tr_peca(nome, &p, &n)) return nullptr;
    IStream* st = SHCreateMemStream(p, (UINT)n); if (!st) return nullptr;
    std::unique_ptr<Bitmap> out;
    { Bitmap full(st); if (full.GetLastStatus() == Ok && full.GetWidth() <= 512 && full.GetHeight() <= 512) {
        out = std::make_unique<Bitmap>(144, 144, PixelFormat32bppPARGB);
        Graphics g(out.get()); g.SetInterpolationMode(InterpolationModeHighQualityBicubic);
        g.DrawImage(&full, Rect(0, 0, 144, 144), 0, 0, (INT)full.GetWidth(), (INT)full.GetHeight(), UnitPixel); } }
    st->Release(); return out;
}
static void filter_trophies()
{
    g_tr_view.clear();
    for (int i = 0; i < (int)g_tr.size(); i++)
        if (g_tr_filter == 0 || (g_tr_filter == 1 && g_tr[i].tem) || (g_tr_filter == 2 && !g_tr[i].tem)) g_tr_view.push_back(i);
    const int rows = ((int)g_tr_view.size() + 1) / 2;
    g_tr_scroll = std::clamp(g_tr_scroll, 0, std::max(0, rows - 5));
}
static void refresh_trophies()
{
    static const char* const kPt[51] = {
        "Conquiste todos os outros troféus.", "Passe pelos níveis 1 a 100 de um Mundo dos Itens sem sair.",
        "Consiga um troféu na Loja de Troféus do 90º nível.", "Passe pelos níveis 1 a 100 de um Mundo dos Itens da Terra da Carnificina sem sair.",
        "Derrote os Inocentes Sábios no Mundo dos Itens.", "Derrote o UFO? no Mundo dos Itens.",
        "Derrote os Eryngi Pirates no Mundo dos Itens.", "Derrote os Donnax2 Pirates no Mundo dos Itens.", "Derrote os Lucky Pirates no Mundo dos Itens.",
        "Derrote os Cheerates no Mundo dos Itens.", "Derrote os Cowboy Pirates no Mundo dos Itens.", "Derrote os Asian Pirates no Mundo dos Itens.",
        "Derrote os Sports Pirates no Mundo dos Itens.", "Derrote os Pirate Cleaners no Mundo dos Itens.", "Derrote os Ghost Pirates no Mundo dos Itens.",
        "Derrote os Z Pirates no Mundo dos Itens.", "Derrote os Horizon Pirates no Mundo dos Itens.", "Derrote os UFO Pirates(?) no Mundo dos Itens.",
        "Derrote o Pirate Club no Mundo dos Itens.", "Derrote os Garden Pirates no Mundo dos Itens.", "Derrote os Boney Pirates no Mundo dos Itens.",
        "Derrote os Kit Cat Pirates no Mundo dos Itens.", "Derrote os Element Pirates no Mundo dos Itens.", "Derrote os Shinsengumi no Mundo dos Itens.",
        "Derrote os Red Pirates no Mundo dos Itens.", "Derrote os Prinny Pirates no Mundo dos Itens.", "Derrote os 10 Gents Pirates no Mundo dos Itens.",
        "Derrote os Baal Pirates no Mundo dos Itens.", "Pegue todos os baús da Sala do Tesouro no Mundo dos Itens.",
        "Fale com o Deus Gato no topo da Torre do Tesouro.", "Pegue todos os baús da Pirataria Reversa.",
        "Roube de todos os Inocentes durante a Pirataria Reversa.", "Roube de todos os Inocentes e pegue todos os baús na Pirataria Reversa.",
        "Cause mais de 1.000.000 de dano.", "Cause mais de 100.000.000 de dano.", "Cause mais de 10.000.000.000 de dano.",
        "Contra-ataque mais de 10 vezes.", "Limpe Painéis Geo com 5 trocas de cor seguidas.", "Limpe Blocos Geo com 10 trocas de cor seguidas.",
        "Jogue por mais de 10 horas sem parar.", "Seja atingido pelo ABC Gum.", "Derrote um inimigo com 10 combos ou mais.",
        "Pule 100 vezes dentro da Academia do Mal.", "Derrote um inimigo com uma torre de 10 andares.", "Encontre Axel no Mundo dos Itens.",
        "Force a Assembleia a aprovar o seu pedido.", "Passe de 255 combos em batalha.", "Capture um inimigo durante a batalha.",
        "Use Magichange 5 vezes em uma batalha.", "Receba 4 vezes e ande mais de 20 painéis.", "Receba 9 vezes e ande mais de 60 painéis."};
    std::error_code ec;
    /* a lista e os icones sao os da edicao em uso (europeia NPWR00827, americana NPWR00416); a outra so serve se ela nao tiver os seus */
    static int de = -1; if (const int us = american(); us != de) { de = us; g_tr.clear(); g_tr_view.clear(); g_tr_trp.clear(); g_tr_comm.clear(); }
    if (g_tr.empty()) {
        std::vector<fs::path> roots;
        for (const wchar_t* id : {de ? L"BLUS30181" : L"BLES00452", de ? L"BLES00452" : L"BLUS30181"}) {
            for (const wchar_t* sub : {hdd(), L"hdd0-300", L"hdd0"}) roots.push_back(data_dir / sub / L"game" / id / L"TROPDIR");
            if (roots.size() == 3 && !eboot.empty()) roots.push_back(eboot.parent_path().parent_path() / L"TROPDIR"); }
        for (const auto& root : roots) {
            if (!fs::is_directory(root, ec)) continue;
            for (auto& e : fs::directory_iterator(root, ec)) {
                const fs::path trp = e.path() / L"TROPHY.TRP";
                if (!fs::exists(trp, ec)) continue;
                std::ifstream f(trp, std::ios::binary); if (!f) continue;
                g_tr_trp.assign(std::istreambuf_iterator<char>(f), {});
                g_tr_comm = e.path().filename().string().substr(0, 9);
                const uint8_t* p; size_t n; if (!tr_peca("TROPCONF.SFM", &p, &n)) { g_tr_trp.clear(); continue; }
                const std::string conf((const char*)p, n); std::string sfm; if (tr_peca("TROP.SFM", &p, &n)) sfm.assign((const char*)p, n);
                for (size_t a = 0; (a = conf.find("<trophy id=\"", a)) != std::string::npos; a++) {
                    const size_t b = std::min(conf.find('>', a), conf.size()); const std::string id = conf.substr(a + 12, 3);
                    LTr t; t.id = atoi(id.c_str()); const std::string gr = tr_tag(conf, a, b, "ttype=\"", "\""); if (!gr.empty()) t.grau = gr[0];
                    std::string nome = "#" + id, en;
                    if (const size_t s = sfm.find("<trophy id=\"" + id + "\""); s != std::string::npos) {
                        const size_t fim = std::min(sfm.find("</trophy>", s), sfm.size());
                        const std::string nm = tr_tag(sfm, s, fim, "<name>", "</name>"); if (!nm.empty()) nome = nm;
                        en = tr_tag(sfm, s, fim, "<detail>", "</detail>");
                    }
                    t.nome = widen(nome); t.texto_en = widen(en);
                    t.texto_pt = t.id >= 0 && t.id < 51 ? widen(kPt[t.id]) : t.texto_en;
                    t.icon = tr_load_png(t.id);
                    g_tr.push_back(std::move(t));
                }
                if (!g_tr.empty()) break;
            }
            if (!g_tr.empty()) break;
        }
    }
    if (!g_tr.empty() && !g_tr_comm.empty()) {
        for (auto& t : g_tr) { t.tem = false; t.quando = 0; }
        std::ifstream f(data_dir / L"gamedata" / L"trophies" / widen(g_tr_comm + ".json")); std::string l;
        while (std::getline(f, l)) {
            const size_t a = l.find("\"id\":"), b = l.find("\"timestamp\":"); if (a == std::string::npos) continue;
            const int id = atoi(l.c_str() + a + 5);
            for (auto& t : g_tr) if (t.id == id) { t.tem = true; if (b != std::string::npos) t.quando = strtoull(l.c_str() + b + 12, nullptr, 10); }
        }
    }
    filter_trophies();
}
static Color tr_grade_col(char g)
{
    return g == 'P' ? Color(255, 156, 214, 255) : g == 'G' ? Color(255, 240, 195, 94) : g == 'S' ? Color(255, 191, 200, 214) : Color(255, 205, 143, 90);
}
static void draw_tr_icon(Graphics& g, const LTr& t, RectF r)
{
    const Color rim = t.tem ? tr_grade_col(t.grau) : Color(255, 62, 69, 84);
    d2glass::round(g, r, 6, Color(255, 18, 21, 30), Color(255, 10, 12, 18));
    if (t.icon) {
        ImageAttributes ia;
        if (!t.tem) {
            ia.SetColorMatrix(&d2glass::kFalta);
        }
        GraphicsPath p; d2glass::shape(p, RectF(r.X + 2, r.Y + 2, r.Width - 4, r.Height - 4), 4);
        Region k; g.GetClip(&k); g.SetClip(&p, CombineModeIntersect);
        g.DrawImage(t.icon.get(), RectF(r.X + 2, r.Y + 2, r.Width - 4, r.Height - 4), 0, 0, (REAL)t.icon->GetWidth(), (REAL)t.icon->GetHeight(), UnitPixel, &ia);
        g.SetClip(&k);
        if (!t.tem) d2glass::cadeado(g, r.X + r.Width - 14, r.Y + r.Height - 14, 10);
    }
    Pen bp(rim, t.tem ? 1.8f : 1.1f); GraphicsPath ep; d2glass::shape(ep, r, 6); g.DrawPath(&bp, &ep);
}
static void paint_trophy_strip(Graphics& g, float x, float y)
{
    if (g_tr.empty()) return;
    int got = 0; for (const auto& t : g_tr) got += t.tem;
    const float w = 5 * 44.f + 132.f; RectF box(x, y, w, 54);
    const bool h = add(B_TR_STRIP, box);
    d2glass::round(g, box, 12, Color(h ? 235 : 210, 20, 24, 36), Color(h ? 240 : 225, 11, 13, 20));
    Pen bp(h ? Color(255, 217, 166, 72) : Color(255, 62, 69, 84), h ? 1.6f : 1.1f);
    GraphicsPath ep; d2glass::shape(ep, box, 12); g.DrawPath(&bp, &ep);
    text(g, std::to_wstring(got) + L" / " + std::to_wstring(g_tr.size()), RectF(x + 14, y + 6, 108, 22), 16, Color(255, 240, 195, 94));
    text(g, tTrophies.get(), RectF(x + 14, y + 27, 108, 20), 11.5f, ink2(), StringAlignmentNear, FontStyleRegular);
    int shown = 0;
    for (int pass = 0; pass < 2 && shown < 5; pass++)
        for (const auto& t : g_tr) if (shown < 5 && (pass == 0 ? t.tem : !t.tem)) {
            draw_tr_icon(g, t, RectF(x + 124 + shown * 44.f, y + 8, 38, 38)); shown++;
        }
}
static void paint_trophies_page(Graphics& g)
{
    if (g_tr.empty()) {
        text(g, tNoTrophies.get(), RectF(CX + 28, 120, CW - 56, 80), 16, ink2(), StringAlignmentCenter, FontStyleRegular, true);
        return;
    }
    static const char ord[4] = {'P', 'G', 'S', 'B'};
    int tem[4] = {}, tot[4] = {}, feitos = 0;
    for (const auto& t : g_tr) for (int i = 0; i < 4; i++) if (t.grau == ord[i]) { tot[i]++; tem[i] += t.tem; feitos += t.tem; }
    const int pts = tem[1] * 90 + tem[2] * 30 + tem[3] * 15, todos = std::max(1, tot[1] * 90 + tot[2] * 30 + tot[3] * 15), pct = pts * 100 / todos;
    /* summary card */
    RectF card(CX + 18, 78, CW - 36, 68);
    d2glass::round(g, card, 12, Color(255, 20, 24, 36), Color(255, 11, 13, 20));
    Pen cp(Color(255, 62, 69, 84), 1.1f); GraphicsPath cpa; d2glass::shape(cpa, card, 12); g.DrawPath(&cp, &cpa);
    text(g, std::to_wstring(feitos) + L" / " + std::to_wstring(g_tr.size()), RectF(card.X + 18, card.Y + 8, 110, 26), 20, Color(255, 240, 195, 94));
    text(g, std::to_wstring(pct) + L"% " + tToPlat.get(), RectF(card.X + 122, card.Y + 11, 190, 22), 13, ink2(), StringAlignmentNear, FontStyleRegular);
    for (int i = 0; i < 4; i++) {
        const float gx = card.X + card.Width - 290 + i * 70.f;
        SolidBrush gb(tr_grade_col(ord[i])); g.FillEllipse(&gb, gx, card.Y + 15, 11.f, 11.f);
        text(g, std::to_wstring(tem[i]) + L"/" + std::to_wstring(tot[i]), RectF(gx + 15, card.Y + 8, 52, 24), 12.5f, ink());
    }
    RectF bar(card.X + 18, card.Y + 44, card.Width - 36, 10);
    d2glass::round(g, bar, 5, Color(255, 10, 12, 18), Color(255, 18, 21, 30));
    if (pct > 0) {
        const float fw = std::max(10.f, bar.Width * pct / 100.f);
        GraphicsPath bp; d2glass::shape(bp, RectF(bar.X, bar.Y, fw, bar.Height), 5);
        LinearGradientBrush lg(PointF(bar.X, bar.Y), PointF(bar.X + bar.Width, bar.Y), Color(255, 200, 50, 70), Color(255, 245, 212, 122));
        g.FillPath(&lg, &bp);
    }
    /* filters */
    const T4* fl[3] = {&tTrAll, &tTrGot, &tTrMiss};
    for (int i = 0; i < 3; i++) {
        RectF r(CX + 18 + i * 138.f, 156, 130, 30); const bool h = add(B_TR_FLT + i, r), on = g_tr_filter == i;
        if (on) d2glass::round(g, r, 8, Color(255, 163, 38, 56), Color(255, 95, 19, 32));
        else soft_box(g, r, 8, h);
        Pen fp(on ? Color(255, 217, 166, 72) : Color(h ? 180 : 90, 168, 176, 188), 1.1f);
        GraphicsPath fpa; d2glass::shape(fpa, r, 8); g.DrawPath(&fp, &fpa);
        text(g, fl[i]->get(), r, 12.5f, on ? Color(255, 255, 245, 220) : ink2(), StringAlignmentCenter);
    }
    /* 2-column grid (5 rows visible) */
    const float colw = (CW - 36 - 10) / 2.f, top = 196.f, rowh = 68.f;
    for (int k = g_tr_scroll * 2; k < (int)g_tr_view.size() && k < (g_tr_scroll + 5) * 2; k++) {
        const auto& t = g_tr[(size_t)g_tr_view[(size_t)k]];
        RectF r(CX + 18 + (k & 1) * (colw + 10), top + (k / 2 - g_tr_scroll) * rowh, colw, rowh - 6);
        d2glass::round(g, r, 10, Color(t.tem ? 245 : 210, t.tem ? 24 : 15, t.tem ? 28 : 18, t.tem ? 42 : 26), Color(245, 11, 13, 20));
        Pen rp(t.tem ? tr_grade_col(t.grau) : Color(255, 50, 56, 70), t.tem ? 1.4f : 1.0f);
        GraphicsPath rpa; d2glass::shape(rpa, r, 10); g.DrawPath(&rp, &rpa);
        draw_tr_icon(g, t, RectF(r.X + 7, r.Y + 7, 48, 48));
        const float tx = r.X + 63, tw = r.Width - 70;
        text(g, t.nome, RectF(tx, r.Y + 6, tw, 20), 13.5f, t.tem ? Color(255, 245, 238, 222) : ink2());
        text(g, lang == PT ? t.texto_pt : t.texto_en, RectF(tx, r.Y + 26, tw, 30), 11.2f, Color(255, 170, 178, 194), StringAlignmentNear, FontStyleRegular, true);
    }
    const int rows = ((int)g_tr_view.size() + 1) / 2;
    if (rows > 5) {
        const float h = 334.f, th = std::max(24.f, h * 5 / rows);
        SolidBrush sb(Color(150, 217, 166, 72)); GraphicsPath sp;
        d2glass::shape(sp, RectF(CX + CW - 10, top + (h - th) * g_tr_scroll / (rows - 5), 4, th), 2);
        g.FillPath(&sb, &sp);
    }
}
