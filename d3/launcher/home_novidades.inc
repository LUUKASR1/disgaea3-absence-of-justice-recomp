/* The card of Home with the news of this version, from NOVIDADES.md (included by launcher.cpp). Whole items only: the wheel moves through those that do
 * not fit, and a click opens the page with everything. */
static const T4 tAllNews{{L"Ver tudo em Novidades", L"See everything in What's new", L"新着情報ですべて見る", L"Ver todo en Novedades"}};
enum { B_HOMENEWS = 59 };
static int home_first = 0, home_last = 0;                     /* first item shown, and the last value that still fills the card */
static void paint_home_news(Graphics& g)
{
    static int made_for = -1; static std::vector<NewsLine> lines;
    if (made_for != lang) { made_for = lang; home_first = 0; lines = news_lines(bundled_news(), 0);
        size_t end = lines.empty() ? 0 : 1; while (end < lines.size() && !lines[end].title) end++;
        lines.resize(end); }
    if (lines.size() < 2) return;
    const FontFamily own(lang == JA ? L"Yu Gothic UI" : L"Segoe UI"); const FontFamily* fam = own.IsAvailable() ? &own : FontFamily::GenericSansSerif();
    const Font head(fam, 14, FontStyleBold, UnitPixel), body(fam, 13, FontStyleRegular, UnitPixel);
    const RectF card(CX, 58, 372, 340); const float x = card.X + 18, w = card.Width - 46, top = card.Y + 48, room = card.Height - 48 - 38; const int n = (int)lines.size() - 1;
    struct Item { std::wstring subject, details; float hs, hd; }; std::vector<Item> it;
    auto height = [&](const std::wstring& s, const Font& f) { if (s.empty()) return 0.f; RectF m; g.MeasureString(s.c_str(), -1, &f, RectF(0, 0, w, 1000), &m); return ceilf(m.Height); };
    for (int i = 1; i <= n; i++) { std::wstring t = lines[(size_t)i].text; if (t.rfind(L"\u2022  ", 0) == 0) t = t.substr(3);      /* the bullet: here it is a diamond */
        const size_t b = std::min(lines[(size_t)i].bold, t.size()); std::wstring s = t.substr(0, b), d = t.substr(b); d.erase(0, std::min(d.find_first_not_of(L' '), d.size()));
        while (!s.empty() && (s.back() == L':' || s.back() == L'\uFF1A' || s.back() == L' ')) s.pop_back();
        it.push_back({s, d, height(s, head), height(d, body)}); }
    auto full = [&](int i) { return it[(size_t)i].hs + it[(size_t)i].hd + 9; };
    home_last = n - 1; for (float used = full(n - 1); home_last > 0 && used + full(home_last - 1) <= room; home_last--) used += full(home_last - 1);
    home_first = std::clamp(home_first, 0, home_last);
    int last = home_first; float used = 0; while (last < n && (last == home_first || used + full(last) <= room)) used += full(last++);

    const bool h = add(B_HOMENEWS, card); pane(g, card, 16); if (h) d2glass::edge(g, card, 16, Color(230, 217, 166, 72), Color(150, 200, 50, 70), 1.4f);
    text(g, lines[0].text, RectF(x, card.Y + 12, w, 28), 17, accent());
    const SolidBrush strong(ink()), soft(ink2()), gold(accent()); float y = top;
    for (int i = home_first; i < last; i++) { const Item& e = it[(size_t)i];
        const PointF d[4] = {{x + 3, y + 5}, {x + 7, y + 9}, {x + 3, y + 13}, {x - 1, y + 9}}; g.FillPolygon(&gold, d, 4);
        if (!e.subject.empty()) g.DrawString(e.subject.c_str(), -1, &head, RectF(x + 14, y, w, e.hs + 2), nullptr, &strong);
        if (!e.details.empty()) g.DrawString(e.details.c_str(), -1, &body, RectF(x + 14, y + e.hs, w, e.hd + 2), nullptr, &soft);
        y += full(i); }
    std::wstring more = tAllNews.get(); if (last - home_first < n) more += L"   \u2022   " + std::to_wstring(home_first + 1) + L"\u2013" + std::to_wstring(last) + L" / " + std::to_wstring(n);
    text(g, more, RectF(x, card.Y + card.Height - 34, w, 24), 12.5f, h ? accent() : ink2(), StringAlignmentNear, FontStyleRegular);
    if (home_last > 0) { const float th = room * (last - home_first) / n; SolidBrush b(Color(150, 217, 166, 72)); GraphicsPath p; d2glass::shape(p, RectF(card.X + card.Width - 11, top + (room - th) * home_first / home_last, 4, th), 2); g.FillPath(&b, &p); }
}
