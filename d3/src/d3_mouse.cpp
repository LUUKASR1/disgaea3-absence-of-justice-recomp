/* Mouse de verdade para o Disgaea 3 (todas as versoes).
 *
 * O jogo so entende o controle. A imagem que ele acabou de montar diz onde estao a maozinha dos menus, as linhas de texto, as janelas, o
 * cursor do mapa, os personagens e a camera (d3/graphics/mouse_adapter.inc). Aqui isso vira o que o mouse aponta, e o caminho ate la vira
 * toques do direcional, conferidos no quadro seguinte. Em lugar nenhum se le ou escreve a memoria do jogo.
 *
 *   menus     a maozinha segue o ponteiro; clique confirma
 *   mapa      clique leva o cursor ate a casa ou o personagem; clique onde ele ja esta confirma (duplo clique faz os dois)
 *   base      segurar anda na direcao do ponteiro; clicar num lugar anda ate la; clicar num personagem anda e conversa
 *   dialogos  clique avanca
 *   camera    arrastar com o direito ou o meio (d2_d3d12_options.inc): para os lados gira um quarto de volta, para cima ou baixo muda o
 *             zoom. O jogo nao usa o analogico direito: a camera dele so tem L1, R1 e L2
 *   direito = circulo (na base, abre o menu), meio = triangulo, laterais = quadrado e R2, roda = lista ou girar o mapa */
#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <string>
#include <vector>
#include <windows.h>
#include "d3_opcoes_nativas.h"

namespace {
enum : unsigned { UP = 0x10, RIGHT = 0x20, DOWN = 0x40, LEFT = 0x80, TRIANGLE = 0x1000, CIRCLE = 0x2000, CROSS = 0x4000, SQUARE = 0x8000, L1 = 0x400, R1 = 0x800, L2 = 0x100, R2 = 0x200 };
constexpr float kTile = 12.0f;                 /* side of a map tile in the units of the map */
struct Box { float x0, y0, x1, y1, z; int order; char ch = 0; float cx() const { return (x0 + x1) / 2; } float cy() const { return (y0 + y1) / 2; }
             bool has(float x, float y, float m = 0) const { return x >= x0 - m && x <= x1 + m && y >= y0 - m && y <= y1 + m; } };
struct Row { float x0, x1, y; std::string text; };
struct Vec { float x, y, z; };
struct Scene {
    bool hand = false, cursor = false, camera = false, talk = false;
    Box h{}, c{}; float m[16]{};
    std::vector<Box> glyphs, panels, rules, sprites, shadows, icons; std::vector<unsigned> icon;
    std::vector<Row> rows;
    void clear() { hand = cursor = camera = talk = false; glyphs.clear(); panels.clear(); rules.clear(); sprites.clear(); shadows.clear(); icons.clear(); icon.clear(); rows.clear(); }
};
std::mutex mu;
Scene work, now; int order_ = 0;
unsigned frame = 0; bool fresh = false;
bool enabled = true; int logging = -1;
float share = 1.0f, nx = 0.5f, ny = 0.5f;      /* pointer, 0..1 of the window */
ULONGLONG last_use = 0; constexpr ULONGLONG kRest = 1500;   /* the mouse has nothing left to do after this */
bool held = false; ULONGLONG held_since = 0;
struct { bool on, click, fresh; int tries, last; bool side; } menu;
std::vector<std::pair<float, float>> dead;       /* lines the hand cannot reach (titles), learned by trying */
struct { int stage; bool confirm; Vec at; int tries; float best; float px, py; ULONGLONG t; unsigned hold, since; } map_;   /* stage 0 nothing, 1 waiting for the ray, 2 going */
struct { int stage; bool talk; Vec at; float px, py; Vec last; unsigned since; } walk;
bool click = false; int wheel = 0; unsigned taps[8]; int ntaps = 0;
struct { unsigned mask; int n, phase; } play; unsigned settle = 0, seen = 0;
bool ray = false; float rx, ry;

void say(const char* f, ...) { if (logging < 0) logging = getenv("D3_MOUSE_LOG") ? 1 : 0; if (!logging) return; va_list a; va_start(a, f); printf("[mouse] "); vprintf(f, a); printf("\n"); va_end(a); fflush(stdout); }
float mx() { return 640 + (nx - 0.5f) * 1280 / share; }
float my() { return ny * 720; }
void press(unsigned mask, int n = 1) { play = {mask, n, 0}; }
bool near_(float a, float b) { return std::fabs(a - b) < 0.004f; }
bool uv_is(const float* u, float a, float b, float c, float d) { return near_(u[0], a) && near_(u[1], b) && near_(u[2], c) && near_(u[3], d); }

/* The game's font sheet: cells of 28 pixels, 36 in a row, in the order of the alphabet. The rest only says that something is there. */
char letter(const float* uv)
{
    const int i = (int)std::lround(uv[1] * 256 / 28) * 36 + (int)std::lround(uv[0] * 1024 / 28);
    return i >= 91 && i < 117 ? (char)('A' + i - 91) : i >= 117 && i < 143 ? (char)('a' + i - 117) : '?';
}

/* screen point and camera distance -> place of the map */
Vec place(const float* m, float sx, float sy, float w)
{
    const float a[3][4] = {{m[0], m[1], m[2], (sx / 640 - 1) * w - m[3]}, {m[4], m[5], m[6], (sy / 360 - 1) * w - m[7]}, {m[12], m[13], m[14], w - m[15]}};
    auto det = [&](int i, int j, int k) { return a[0][i] * (a[1][j] * a[2][k] - a[1][k] * a[2][j]) - a[0][j] * (a[1][i] * a[2][k] - a[1][k] * a[2][i]) + a[0][k] * (a[1][i] * a[2][j] - a[1][j] * a[2][i]); };
    const float d = det(0, 1, 2);
    if (std::fabs(d) < 1e-9f) return {0, 0, 0};
    return {det(3, 1, 2) / d, det(0, 3, 2) / d, det(0, 1, 3) / d};
}
void screen(const float* m, const Vec& p, float* x, float* y)
{
    const float w = m[12] * p.x + m[13] * p.y + m[14] * p.z + m[15];
    *x = 640 * (1 + (m[0] * p.x + m[1] * p.y + m[2] * p.z + m[3]) / w); *y = 360 * (1 + (m[4] * p.x + m[5] * p.y + m[6] * p.z + m[7]) / w);
}
float distance(const Box& b) { return b.z < 1.0f ? 1.0f / (1.0f - b.z) : 1e9f; }

/* the character under a point: where it stands */
const Box* figure(const Scene& s, float x, float y, Vec* at)
{
    const Box* best = nullptr;
    for (const Box& b : s.sprites) if (b.has(x, y) && (!best || b.z < best->z)) best = &b;
    if (!best) return nullptr;
    const Box* foot = nullptr; float far_ = 45;
    for (const Box& b : s.shadows) { const float d = std::hypot(b.cx() - best->cx(), (b.cy() - best->y1) * 1.5f); if (d < far_) { far_ = d; foot = &b; } }
    *at = foot ? place(s.m, foot->cx(), foot->cy(), distance(*foot)) : place(s.m, best->cx(), best->y1 - 6, distance(*best));
    return best;
}
const Box* panel_at(const Scene& s, float x, float y, float left = 0)
{
    const Box* best = nullptr;
    for (const Box& p : s.panels) if (x >= p.x0 - left && x <= p.x1 && y >= p.y0 && y <= p.y1 && (!best || p.order > best->order)) best = &p;
    return best;
}
/* A button drawn beside a text ("(triangle) Main Menu"): a click on it presses that button. */
unsigned hint_at(const Scene& s, float x, float y)
{
    const Box* p = panel_at(s, x, y);
    if (!p) return 0;
    for (size_t i = 0; i < s.icons.size(); i++) if (std::fabs(s.icons[i].cy() - y) < 17 && p->has(s.icons[i].cx(), s.icons[i].cy()) && x > s.icons[i].x0 - 12) return s.icon[i];
    return 0;
}

/* Walking around: the hero stands in the middle, with no conversation or message open. The card of who is near does not count. */
const Box* hero(const Scene& s)
{
    if (s.hand || s.cursor || s.talk || !s.camera || !s.panels.empty()) return nullptr;
    const Box* me = nullptr; float d = 40;
    for (const Box& b : s.shadows) { const float e = std::hypot(b.cx() - 640, b.cy() - 353); if (e < d) { d = e; me = &b; } }
    return me;
}

void build_rows(Scene& s)
{
    std::vector<Box>& g = s.glyphs;
    std::sort(g.begin(), g.end(), [](const Box& a, const Box& b) { return a.cy() < b.cy(); });
    for (size_t i = 0; i < g.size();) {
        size_t j = i; while (j < g.size() && g[j].cy() - g[i].cy() < 9) j++;
        std::sort(g.begin() + i, g.begin() + j, [](const Box& a, const Box& b) { return a.x0 < b.x0; });
        for (size_t k = i; k < j;) { Row r{g[k].x0, g[k].x1, g[k].cy(), std::string(1, g[k].ch)}; while (++k < j && g[k].x0 - r.x1 < 26) { r.x1 = std::max(r.x1, g[k].x1); r.text += g[k].ch; } s.rows.push_back(std::move(r)); }
        i = j;
    }
}

/* The hand is on "Settings" of the title or of the main menu: the port's options open from there (d3_pad_filter). */
bool on_settings(const Scene& s)
{
    if (!s.hand) return false;
    for (const Row& r : s.rows)
        if (std::fabs(r.y - (s.h.cy() - 2)) < 13 && r.x0 > s.h.x1 - 40 && r.x0 < s.h.x1 + 40) return r.text == "Settings" || r.text == "Op??es" || r.text == "Options";
    return false;
}

/* The hand of the menus and the pointer say the same thing: with the mouse in use only the pointer stays, as in Disgaea 5. The wheel moves the
 * hand away from the pointer, so there it comes back until the mouse moves. */
bool using_mouse = false, hide_hand = true, wheeled = false;
/* What the game reads from the controller, last of all (d3_controle.cpp). */
struct { bool settings = false, wait_up = false, pass = false; int inject = 0; unsigned prev = 0, held = 0; } gate;
void (*open_options)() = nullptr;

void menu_step(const Scene& s)
{
    const float x = mx(), y = my(), hy = s.h.cy() - 2;
    Box whole{s.h.x0 - 10, 0, 1280, 720, 0, 0};
    if (menu.click) if (const unsigned b = d3_nativas_botao(x, y)) { press(b); menu.on = menu.click = false; return; }     /* the arrows of the title */
    const Box* p = panel_at(s, s.h.x1 - 4, hy, 40); if (!p) p = &whole;
    Box all = *p;                                                                                                 /* a menu in stacked boxes is one menu */
    for (bool more = p != &whole; more;) { more = false; for (const Box& q : s.panels) if (std::fabs(q.x0 - all.x0) < 5 && std::fabs(q.x1 - all.x1) < 5 && ((q.y0 < all.y0 && q.y1 > all.y0 - 14) || (q.y1 > all.y1 && q.y0 < all.y1 + 14))) { all.y0 = std::min(all.y0, q.y0); all.y1 = std::max(all.y1, q.y1); more = true; } }
    p = &all;
    if (menu.click && !p->has(x, y, 30)) {
        const Box* q = panel_at(s, x, y);
        if (const unsigned b = hint_at(s, x, y)) { say("hint %X", b); press(b); menu.on = menu.click = false; return; }
        if (q && q->order > s.h.order) { say("popup"); press(CROSS); }                                           /* a message above the menu */
        else if (q && !menu.side && std::fabs(q->y0 - p->y0) < 3 && std::fabs(q->y1 - p->y1) < 3) { say("other list"); menu.side = true; press(q->x0 > p->x0 ? R1 : L1); return; }
        menu.on = menu.click = false; return;
    }
    float top = p->y0; for (const Box& r : s.rules) if (r.x0 >= p->x0 - 6 && r.x1 <= p->x1 + 6 && r.y1 < hy && r.y1 > top) top = r.y1;
    if (!p->has(x, y, 30) || y < top) { menu.on = menu.click = false; return; }
    std::vector<float> rows;
    for (const Row& r : s.rows) if (r.x0 > p->x0 - 4 && r.x0 < p->x1 && r.y > top && r.y < p->y1 && (rows.empty() || r.y - rows.back() > 9)) rows.push_back(r.y);
    int at = -1, to = -1;
    for (int i = 0; i < (int)rows.size(); i++) {
        if (std::fabs(rows[i] - hy) < 20 && (at < 0 || std::fabs(rows[i] - hy) < std::fabs(rows[at] - hy))) at = i;
        if (std::fabs(rows[i] - y) < 20 && (to < 0 || std::fabs(rows[i] - y) < std::fabs(rows[to] - y))) to = i;
    }
    if (at < 0 || to < 0) { menu.on = menu.click = false; return; }
    const int n = to - at; const std::pair<float, float> line{p->x0, rows[to]};
    auto known = [&] { for (const auto& d : dead) if (std::fabs(d.first - line.first) < 5 && std::fabs(d.second - line.second) < 5) return true; return false; };
    if (n && known()) { menu.on = menu.click = false; return; }
    if (!n) {
        if (rows.size() == 1 && menu.click && !menu.side) {                                                      /* "Yes   No" on one line */
            float mine = 1e9f, want = -1; for (const Row& r : s.rows) if (std::fabs(r.y - rows[0]) < 9 && r.x0 > p->x0 - 4 && r.x0 < p->x1) { if (r.x0 > s.h.x1 - 34) mine = std::min(mine, r.x0); if (r.x0 - 34 <= x) want = std::max(want, r.x0); }
            if (want >= 0 && mine < 1e9f && std::fabs(want - mine) > 20) { menu.side = true; press(want > mine ? RIGHT : LEFT); return; }
        }
        if (menu.click) { say("row %d ok", to); press(CROSS); }
        menu.on = menu.click = false; return;
    }
    if (menu.tries && (std::abs(n) > menu.last || (std::abs(n) == menu.last && ++menu.tries > 3))) {               /* it went round: that line is a title */
        say("row %d: no way", to); if (dead.size() > 40) dead.clear(); dead.push_back(line);
        if (std::abs(n) > menu.last) press(n > 0 ? UP : DOWN);
        menu.on = menu.click = false; return;
    }
    if (!menu.tries) menu.tries = 1;
    menu.last = std::abs(n);
    say("row %d -> %d", at, to);
    press(n > 0 ? DOWN : UP, std::abs(n));
}

void map_step(const Scene& s)
{
    if (map_.stage != 2 || !s.camera) return;
    const Vec c = place(s.m, s.c.cx(), s.c.cy(), distance(s.c));
    const int dx = (int)std::lround((map_.at.x - c.x) / kTile), dz = (int)std::lround((map_.at.z - c.z) / kTile);
    if (!dx && !dz) { say("tile reached%s", map_.confirm || map_.best > 1e8f ? ", ok" : ""); if (map_.confirm || map_.best > 1e8f) press(CROSS); map_.stage = 0; map_.hold = 0; return; }
    const float left = (float)(std::abs(dx) + std::abs(dz));
    if (left < map_.best) { map_.best = left; map_.tries = 0; map_.since = frame; }
    else if (frame - map_.since > 24) { map_.since = frame; map_.hold = 0; if (++map_.tries > 2) { say("tile: no way (%d,%d)", dx, dz); map_.stage = 0; return; } }     /* a border: try the other side first */
    /* right goes down-right on the screen and up goes up-right, whatever the side of the camera */
    static const int ax[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}}; int r = 0, u = 0; float br = -1e9f, bu = -1e9f;
    for (int i = 0; i < 4; i++) {
        const float sx = s.m[0] * ax[i][0] + s.m[2] * ax[i][1], sy = s.m[4] * ax[i][0] + s.m[6] * ax[i][1];
        if (sx + sy > br) { br = sx + sy; r = i; } if (sx - sy > bu) { bu = sx - sy; u = i; }
    }
    const int nr = dx * ax[r][0] + dz * ax[r][1], nu = dx * ax[u][0] + dz * ax[u][1];
    /* held down, the cursor of the game walks a tile every ten frames */
    const unsigned br_ = nr > 0 ? RIGHT : LEFT, bu_ = nu > 0 ? UP : DOWN;
    const bool go_on = (map_.hold == br_ && nr) || (map_.hold == bu_ && nu);
    if (!go_on) { const bool side = !nu || (nr && (std::abs(nr) >= std::abs(nu)) != (map_.tries % 2 == 1)); map_.hold = side ? br_ : bu_; say("tile (%.1f %.1f) -> (%.1f %.1f): right %d up %d", c.x, c.z, map_.at.x, map_.at.z, nr, nu); }
}

void on_click(const Scene& s)
{
    const float x = mx(), y = my();
    if (s.hand) { menu = {true, true, false, 0, 0, false}; return; }
    if (const unsigned b = hint_at(s, x, y)) { say("hint %X", b); press(b); return; }
    if (s.cursor) {
        if (panel_at(s, x, y)) return;
        if (!map_.stage && s.camera) {                                                                            /* on the tile of the cursor */
            const Vec c = place(s.m, s.c.cx(), s.c.cy(), distance(s.c)); float ex, ey; screen(s.m, {c.x + kTile, c.y, c.z}, &ex, &ey);
            if (std::fabs(x - s.c.cx()) / (std::fabs(ex - s.c.cx()) + 1) + std::fabs(y - s.c.cy()) / (std::fabs(ey - s.c.cy()) + 1) < 1) { say("on the cursor: ok"); press(CROSS); return; }
        }
        const ULONGLONG t = GetTickCount64();
        if (map_.stage && t - map_.t < 700 && std::hypot(x - map_.px, y - map_.py) < 12) { map_.confirm = true; return; }        /* double click */
        map_ = {1, false, {}, 0, 1e9f, x, y, t, 0, 0}; Vec at;
        if (s.camera && figure(s, x, y, &at)) { map_.at = at; map_.stage = 2; }
        else { ray = true; rx = x; ry = y; }
        return;
    }
    if (!hero(s)) { say("next"); press(CROSS); return; }
    Vec at; walk = {1, false, {}, x, y, {1e9f, 0, 0}, frame};
    if (figure(s, x, y, &at)) { walk.at = at; walk.talk = true; walk.stage = 2; }
    else { ray = true; rx = x; ry = y; }
}

/* stick for the base; 0 when it stands still */
bool walk_step(const Scene& s, float* sx, float* sy)
{
    const Box* b = hero(s);
    if (!b) { walk.stage = 0; return false; }
    const float px = b->cx(), py = b->cy(); const Vec me = place(s.m, px, py, distance(*b));
    const bool drag = held && GetTickCount64() - held_since > 280;
    float tx = mx(), ty = my();
    if (drag) { walk.stage = 3; walk.talk = false; }
    else if (walk.stage == 3) { walk.stage = 0; return false; }
    else if (walk.stage == 2) screen(s.m, walk.at, &tx, &ty);
    else return false;
    const float dx = tx - px, dy = (ty - py) * 2, len = std::hypot(dx, dy);
    if (!drag) {
        if (std::hypot(me.x - walk.last.x, me.z - walk.last.z) > 0.6f) { walk.last = me; walk.since = frame; }
        const bool stuck = frame - walk.since > 10;
        if (len < (walk.talk ? 78 : 24) || stuck) { say("%s at %.0f", stuck ? "stopped" : "arrived", len); if (walk.talk && len < 170) press(CROSS); walk.stage = 0; return false; }
    } else if (len < 30) return false;
    *sx = dx / len; *sy = dy / len; return true;
}
} // namespace

extern "C" {
void d3_mouse_enable(int on) { std::lock_guard<std::mutex> l(mu); enabled = on != 0; if (!enabled) { play = {}; menu = {}; map_ = {}; walk = {}; click = held = false; ntaps = wheel = 0; } }

/* From the window. kind: 0 move, 1 left down, 2 left up, 3 right, 4 middle, 5 first side, 6 second side, 7 wheel (v: notches), 8 leaves, 9 turns the camera (v: 1 right, -1 left, 0 zoom) */
void d3_mouse_event(int kind, float x, float y, int v)
{
    std::lock_guard<std::mutex> l(mu);
    if (!enabled) return;
    const ULONGLONG t = GetTickCount64();
    if (t - last_use > kRest) fresh = false;
    last_use = t;
    if (kind < 7) { nx = x; ny = y; }
    auto tap = [&](unsigned b) { if (ntaps < 8) taps[ntaps++] = b; menu.on = menu.click = click = false; map_.stage = walk.stage = 0; map_.hold = 0; };
    switch (kind) {
    case 0: wheeled = false; if (!menu.click) menu = {true, false, false, 0, 0, false}; break;
    case 1: held = true; held_since = t; click = true; break;
    case 2: held = false; break;
    case 3: tap(CIRCLE); break;
    case 4: tap(TRIANGLE); break;
    case 5: tap(SQUARE); break;
    case 6: tap(R2); break;
    case 7: wheeled = true; wheel = std::max(-6, std::min(6, wheel + v)); break;
    case 8: held = false; menu.on = false; break;
    case 9: if (ntaps < 2) tap(v > 0 ? L1 : v < 0 ? R1 : L2); break;          /* dragged to the right, the front of the map goes to the right */
    }
}

/* A list with the hand is open: there is no camera to turn, so the right button answers at once. */
int d3_mouse_in_menu(void) { std::lock_guard<std::mutex> l(mu); return now.hand; }
/* What to read from this frame. 1: everything, while the mouse moves or something it asked for is on the way. 2: only the hand, to hide it.
 * 3: the hand and the texts, to know whether it is on "Settings": one frame in three. 0: nothing. */
int d3_mouse_wants(void)
{
    static unsigned n = 0;
    std::lock_guard<std::mutex> l(mu);
    if (enabled && last_use && (GetTickCount64() - last_use < kRest || held || click || wheel || ntaps || play.n || menu.on || walk.stage || map_.stage)) return 1;
    if (n++ % 3 == 0) return d3_nativas_tem() ? 2 : 3;                      /* the game's own options have the pages: nothing to look for in the texts */
    return enabled && using_mouse && hide_hand ? 2 : 0;
}
int d3_mouse_onde(float* x, float* y) { std::lock_guard<std::mutex> l(mu); *x = mx(); *y = my(); return enabled && using_mouse && !wheeled; }
float d3_mouse_parte(void) { std::lock_guard<std::mutex> l(mu); return share; }
void d3_mouse_in_use(int on) { std::lock_guard<std::mutex> l(mu); using_mouse = on != 0; if (on) wheeled = false; }
void d3_mouse_hide_hand(int on) { std::lock_guard<std::mutex> l(mu); hide_hand = on != 0; }
int d3_mouse_hand_hidden(void) { std::lock_guard<std::mutex> l(mu); return enabled && using_mouse && hide_hand && !wheeled; }
void d3_options_hook(void (*open)()) { open_options = open; }
/* The menu closed: what is still held closed it, and is not for the game. original: the game's own settings are asked for. */
void d3_pad_release(int original) { std::lock_guard<std::mutex> l(mu); gate.wait_up = true; gate.held = 0; gate.pass = original != 0; gate.inject = original ? 4 : 0; }
/* buttons as the game would read them -> as it reads them */
unsigned d3_pad_filter(unsigned b, int fresh_report)
{
    std::unique_lock<std::mutex> l(mu);
    if (gate.wait_up) { if (b) return 0; gate.wait_up = false; gate.prev = 0; }
    if (gate.inject > 0) { if (fresh_report) gate.inject--; b |= CROSS; }
    const unsigned pressed = b & ~gate.prev; gate.prev = b;
    bool open = false;
    if (pressed & CROSS) { if (gate.pass) gate.pass = false; else if (gate.settings && open_options) { gate.held = CROSS; open = true; say("settings: the port's options"); } }
    gate.held &= b; b &= ~gate.held;
    l.unlock();
    if (open) open_options();
    return b;
}
void d3_mouse_begin(void) { work.clear(); order_ = 0; }
void d3_mouse_quad(uint32_t tex, uint32_t w, uint32_t h, const float* b, float z, const float* uv)
{
    (void)tex; Box q{b[0], b[1], b[2], b[3], z, order_++}; const float bw = q.x1 - q.x0, bh = q.y1 - q.y0;
    if (bw <= 0 || bh <= 0) return;
    if (w == 256 && h == 256 && uv_is(uv, 0.3789f, 0.3438f, 0.5273f, 0.4844f) && z < 0.99f) { work.hand = true; work.h = q; return; }
    if (z >= 0.99f && z < 1.0f) {
        if (w == 256 && h == 256 && uv_is(uv, 0.7812f, 0.25f, 1.0f, 0.4688f)) { if (!work.cursor || std::fabs(q.cx() - 640) < std::fabs(work.c.cx() - 640)) work.c = q; work.cursor = true; }
        else if (w == 32 && h == 32) work.shadows.push_back(q);
        else if (w >= 256 && h >= 256 && bh > bw * 0.9f && bh > 55 && bh < 330) work.sprites.push_back(q);
        return;
    }
    if (z < 0.9f || z >= 0.99f) return;
    if (w == 1024 && h == 256) { work.glyphs.push_back(q); work.glyphs.back().ch = letter(uv); return; }
    if (w == 1288 && h == 936 && bw > 700) work.talk = true;           /* the box of the conversations */
    if (w == 256 && h == 256 && bh > 24 && bh < 32 && bw > 24 && bw < 32 && uv[3] - uv[1] < 0.13f && uv[3] - uv[1] > 0.1f) {         /* the sheet with the buttons of the controller */
        static const struct { float u, v; unsigned b; } key[8] = {{4, 0, SQUARE}, {44, 0, TRIANGLE}, {84, 0, CIRCLE}, {4, 64, CROSS}, {4, 32, R1}, {46, 32, R2}, {44, 68, L1}, {86, 68, L2}};
        for (const auto& k : key) if (std::fabs(uv[0] * 256 - k.u) < 3 && std::fabs(uv[1] * 256 - k.v) < 3) { work.icons.push_back(q); work.icon.push_back(k.b); break; }
        return;
    }
    if (w == 256 && h == 128) {
        if (uv_is(uv, 0, 0, 0.0625f, 0.125f)) { work.panels.push_back(q); work.panels.back().x1 = -1; }
        else if (uv_is(uv, 0.125f, 0.25f, 0.1875f, 0.375f)) { if (!work.panels.empty() && work.panels.back().x1 < 0) { work.panels.back().x1 = q.x1; work.panels.back().y1 = q.y1; } }
        else if (near_(uv[0], 0.3984f) && near_(uv[1], 0.0625f)) work.rules.push_back(q);
    }
}
void d3_mouse_camera(const float* m) { memcpy(work.m, m, sizeof work.m); work.camera = true; }
int d3_mouse_ray(float* x, float* y) { std::lock_guard<std::mutex> l(mu); if (!ray) return 0; *x = rx; *y = ry; return 1; }
void d3_mouse_hit(float w)
{
    std::lock_guard<std::mutex> l(mu); ray = false;
    const bool m = map_.stage == 1, k = walk.stage == 1;
    if (w <= 0) { if (m) map_.stage = 0; if (k) walk.stage = 0; say("nothing there"); return; }
    const Vec at = place(work.m, rx, ry, w + (m ? 1.0f : 0.0f));        /* a little inside, so that a side belongs to its block */
    if (m) { map_.at = at; map_.stage = 2; } else if (k) { walk.at = at; walk.stage = 2; }
}
void d3_mouse_end_light(int texts)
{
    if (texts) build_rows(work);
    std::lock_guard<std::mutex> l(mu);
    now.hand = work.hand; now.h = work.h;                    /* the rest of what is known stays as old as it was */
    if (texts || !work.hand) gate.settings = on_settings(work);
}
void d3_mouse_end(float part)
{
    build_rows(work);
    std::lock_guard<std::mutex> l(mu);
    std::swap(work, now); share = part; frame++; fresh = true; gate.settings = on_settings(now);
    if (getenv("D3_MOUSE_TRACE") && now.cursor && now.camera) { const Vec c = place(now.m, now.c.cx(), now.c.cy(), distance(now.c)); printf("[pos] %u %.1f %.1f\n", frame, c.x, c.z); }
}

/* From cellPad, once per reading of controller 1: buttons to add, and the left stick. */
void d3_mouse_pad(unsigned* buttons, unsigned char* lx, unsigned char* ly)
{
    std::lock_guard<std::mutex> l(mu);
    if (!enabled || !last_use) return;
    static float sx, sy; static bool moving;
    if (play.n > 0) {                                                     /* one reading pressed, one released */
        if (!play.phase) { *buttons |= play.mask; play.phase = 1; } else { play.phase = 0; if (!--play.n) settle = frame + 3; }
        return;
    }
    if (ntaps) { unsigned b = taps[0]; if (b == CIRCLE && fresh && hero(now)) b = TRIANGLE; press(b, 1); ntaps--; memmove(taps, taps + 1, sizeof taps - sizeof taps[0]); return; }
    if (!fresh) return;
    if (seen != frame) {
        seen = frame;
        if ((int)(frame - settle) >= 0) {
            if (click) { click = false; on_click(now); }
            else if (wheel) { const int up = wheel > 0; wheel += up ? -1 : 1; press(now.hand ? (up ? UP : DOWN) : (up ? L1 : R1)); menu.on = false; }
            else if (menu.on && now.hand) menu_step(now);
            else if (!now.hand && now.cursor) map_step(now);
        }
        if (now.hand || !now.cursor) map_.stage = map_.hold = 0;
        moving = walk_step(now, &sx, &sy);
    }
    if (map_.stage == 2 && !play.n) *buttons |= map_.hold;
    if (moving && !play.n) { *lx = (unsigned char)(128 + sx * 127); *ly = (unsigned char)(128 + sy * 127); }
}
}
