/* Traducao dos textos do jogo. O arquivo START_en.dat do dono nao e alterado: na primeira vez (ou quando a traducao
 * muda) uma copia traduzida e montada em <dados>/traducao/START_pt.dat e o jogo passa a abrir essa copia.
 * traducao.d3t: "D3TR" + registros {u8 tipo, u8 n, nome[n], u16 indice, u16 desloc, u16 limite, u16 tam, bytes}:
 *   T campo fixo de tabela; P texto do programa (InProgramTxtDB); D fala (indice = roteiro, desloc = grupo);
 *   X texto que na versao americana fica dentro do EBOOT (8 bytes: FNV-1a do original; o resto e a traducao). */
#include "d3_versoes.h"
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <map>
#include <string>
#include <vector>
namespace fs = std::filesystem;
using Bytes = std::vector<uint8_t>;

static uint32_t be32(const uint8_t* p) { return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3]; }
static void put32(uint8_t* p, uint32_t v) { p[0] = v >> 24; p[1] = v >> 16; p[2] = v >> 8; p[3] = v; }
static bool lead(uint8_t x) { return (x >= 0x81 && x <= 0x9f) || (x >= 0xe0 && x <= 0xfc); }
static Bytes ler(const fs::path& p)
{
    std::ifstream f(p, std::ios::binary | std::ios::ate);
    if (!f) return {};
    Bytes b((size_t)f.tellg());
    f.seekg(0); f.read((char*)b.data(), (std::streamsize)b.size());
    return f ? b : Bytes{};
}

struct Reg { char tipo; std::string nome; unsigned i, off, cap; Bytes b; };
static std::vector<Reg> ler_traducao(const Bytes& d)
{
    std::vector<Reg> out;
    if (d.size() < 4 || memcmp(d.data(), "D3TR", 4)) return out;
    size_t p = 4;
    auto u16 = [&](size_t q) { return (unsigned)d[q] << 8 | d[q + 1]; };
    while (p + 2 <= d.size()) {
        Reg r; r.tipo = (char)d[p]; size_t n = d[p + 1]; p += 2;
        if (p + n + 8 > d.size()) return {};
        r.nome.assign((const char*)&d[p], n); p += n;
        r.i = u16(p); r.off = u16(p + 2); r.cap = u16(p + 4); size_t t = u16(p + 6); p += 8;
        if (p + t > d.size()) return {};
        r.b.assign(d.begin() + (long)p, d.begin() + (long)(p + t)); p += t;
        out.push_back(std::move(r));
    }
    return out;
}

/* Fim da linha 01 <Shift-JIS> 00 que comeca em p, ou 0 se ali nao ha texto. */
static size_t linha(const uint8_t* t, size_t n, size_t p)
{
    if (t[p] != 1 || p + 2 >= n || !lead(t[p + 1])) return 0;
    size_t q = p + 1;
    while (q < n && t[q]) { if (!lead(t[q]) || q + 1 >= n) return 0; q += 2; }
    return q < n && q > p + 1 ? q + 1 : 0;
}

static Bytes falas(const Bytes& d, const std::map<std::pair<unsigned, unsigned>, const Reg*>& M)
{
    const uint32_t n = be32(d.data());
    uint32_t passo = 0, base = 0; std::vector<uint32_t> off(n);
    for (uint32_t z : {32u, 56u}) {                        /* registro da 1.00 e da 3.00: vale o que da deslocamentos em ordem */
        base = 8 + n * z; if (base > d.size()) break;
        for (uint32_t i = 0; i < n; i++) off[i] = be32(&d[8 + i * z]);
        if (std::is_sorted(off.begin(), off.end()) && (!n || off[n - 1] <= d.size() - base)) { passo = z; break; }
    }
    if (!passo) return d;
    std::vector<uint32_t> ord(off); std::sort(ord.begin(), ord.end()); ord.erase(std::unique(ord.begin(), ord.end()), ord.end());
    std::map<uint32_t, uint32_t> novo;
    Bytes out(d.begin(), d.begin() + base), txt;
    std::map<uint32_t, uint32_t> dono;                     /* roteiro que nomeia cada trecho */
    for (uint32_t i = 0; i < n; i++) dono.emplace(off[i], i);
    for (size_t k = 0; k < ord.size(); k++) {
        const uint32_t a = ord[k], b = k + 1 < ord.size() ? ord[k + 1] : (uint32_t)d.size() - base;
        novo[a] = (uint32_t)txt.size();
        if (base + b > d.size() || a > b) return d;
        const uint8_t* t = &d[base + a]; const size_t tn = b - a; const unsigned s = dono[a];
        unsigned g = 0; bool antes = false, pular = false;
        for (size_t p = 0; p < tn;) {
            size_t q = linha(t, tn, p);
            if (!q) { txt.push_back(t[p++]); antes = false; continue; }
            if (!antes) {
                auto it = M.find({s, g++});
                pular = it != M.end();
                if (pular) {                               /* linhas novas separadas por 00 */
                    const Bytes& r = it->second->b;
                    for (size_t x = 0; x < r.size();) {
                        txt.push_back(1);
                        while (x < r.size() && r[x]) txt.push_back(r[x++]);
                        txt.push_back(0); x++;
                    }
                }
                antes = true;
            }
            if (!pular) txt.insert(txt.end(), t + p, t + q);
            p = q;
        }
    }
    for (uint32_t i = 0; i < n; i++) put32(&out[8 + i * passo], novo[off[i]]);
    out.insert(out.end(), txt.begin(), txt.end());
    return out;
}

static Bytes programa(const Bytes& d, const std::map<unsigned, const Reg*>& M)
{
    Bytes out(d.begin(), d.begin() + 8);
    unsigned i = 0;
    for (size_t p = 8; p < d.size(); i++) {
        size_t q = p;
        while (q < d.size() && d[q]) q += lead(d[q]) ? 2 : 1;
        auto it = M.find(i);
        if (it != M.end()) out.insert(out.end(), it->second->b.begin(), it->second->b.end());
        else out.insert(out.end(), d.begin() + (long)p, d.begin() + (long)q);
        out.push_back(0); out.push_back(0);
        p = q + 2;
    }
    return out;
}

/* ---- A fonte da versao americana nao tem letras acentuadas. Elas sao desenhadas aqui, a partir das letras do proprio jogo, nos quadros
 * vazios da imagem (36 por linha, 28x28, o primeiro byte de cada ponto e a cobertura), e a tabela font.ffm passa a apontar para elas. */
static bool lzs_abrir(const Bytes& b, Bytes& out)
{
    auto le = [&](size_t q) { return (uint32_t)b[q] | (uint32_t)b[q + 1] << 8 | (uint32_t)b[q + 2] << 16 | (uint32_t)b[q + 3] << 24; };
    if (b.size() < 16 || le(4) > (8u << 20)) return false;
    const size_t n = le(4); const uint8_t esc = b[12]; out.clear(); out.reserve(n);
    for (size_t p = 16; out.size() < n;) {
        if (p >= b.size()) return false;
        const uint8_t c = b[p++]; if (c != esc) { out.push_back(c); continue; }
        if (p >= b.size()) return false;
        unsigned d = b[p++]; if (d == esc) { out.push_back(esc); continue; }
        if (d > esc) d--;
        if (p >= b.size() || !d || d > out.size()) return false;
        for (unsigned k = b[p++]; k; k--) out.push_back(out[out.size() - d]);
    }
    return true;
}
static Bytes lzs_fechar(const Bytes& d, const Bytes& modelo)
{
    size_t vezes[256] = {}; for (uint8_t c : d) vezes[c]++;
    const unsigned esc = (unsigned)(std::min_element(vezes, vezes + 256) - vezes);
    Bytes o(modelo.begin(), modelo.begin() + 16); o[12] = (uint8_t)esc;
    for (size_t p = 0; p < d.size();) {
        size_t melhor = 0, dist = 0; const size_t max = std::min<size_t>(255, d.size() - p);
        for (size_t k = 1; k <= 254 && k <= p && melhor < max; k++) {
            size_t n = 0; while (n < max && n < k && d[p + n] == d[p + n - k]) n++;      /* o jogo copia em bloco: o trecho nao pode alcancar a si mesmo */
            if (n > melhor) { melhor = n; dist = k; }
        }
        if (melhor >= 4) { o.push_back((uint8_t)esc); o.push_back((uint8_t)(dist < esc ? dist : dist + 1)); o.push_back((uint8_t)melhor); p += melhor; }
        else { o.push_back(d[p]); if (d[p] == esc) o.push_back((uint8_t)esc); p++; }
    }
    const uint32_t c = (uint32_t)o.size() - 4; for (int i = 0; i < 4; i++) o[8 + i] = (uint8_t)(c >> 8 * i);
    return o;
}
static size_t ffm_pos(unsigned c) { const unsigned a = c >> 8, b = c & 255; return 206 + ((a < 0xA0 ? a - 0x81 : a - 0xC1) * 192 + b - 0x40) * 2; }
static bool acentos(Bytes& ffm, Bytes& lzs)
{
    auto indice = [&](unsigned c) { const size_t p = ffm_pos(c); return p + 2 <= ffm.size() ? (unsigned)ffm[p] << 8 | ffm[p + 1] : 0u; };
    if (ffm.size() != 48746 || indice(0xF065)) return false;                      /* a europeia ja tem */
    Bytes t; if (!lzs_abrir(lzs, t) || t.size() < 16 + 1024 * 256 * 4) return false;
    unsigned livre = 0; for (size_t p = 206; p < 206 + 60 * 192 * 2; p += 2) livre = std::max(livre, (unsigned)ffm[p] << 8 | ffm[p + 1]);
    if (!livre || livre > 200) return false;
    auto ponto = [&](unsigned g, int x, int y) { return &t[16 + ((g / 36 * 28 + (unsigned)y) * 1024 + g % 36 * 28 + (unsigned)x) * 4]; };
    /* letra acentuada (Latin-1), letra base e sinal */
    static const struct { unsigned char c; char base, sinal; } L[] = {
        {0xC0, 'A', '`'}, {0xC1, 'A', '\''}, {0xC2, 'A', '^'}, {0xC3, 'A', '~'}, {0xC4, 'A', ':'}, {0xC7, 'C', ','}, {0xC8, 'E', '`'}, {0xC9, 'E', '\''}, {0xCA, 'E', '^'},
        {0xCD, 'I', '\''}, {0xD1, 'N', '~'}, {0xD3, 'O', '\''}, {0xD4, 'O', '^'}, {0xD5, 'O', '~'}, {0xD6, 'O', ':'}, {0xDA, 'U', '\''}, {0xDC, 'U', ':'},
        {0xE0, 'a', '`'}, {0xE1, 'a', '\''}, {0xE2, 'a', '^'}, {0xE3, 'a', '~'}, {0xE4, 'a', ':'}, {0xE7, 'c', ','}, {0xE8, 'e', '`'}, {0xE9, 'e', '\''}, {0xEA, 'e', '^'},
        {0xED, 'i', '\''}, {0xF1, 'n', '~'}, {0xF3, 'o', '\''}, {0xF4, 'o', '^'}, {0xF5, 'o', '~'}, {0xF6, 'o', ':'}, {0xFA, 'u', '\''}, {0xFC, 'u', ':'}};
    for (const auto& l : L) {
        const bool maior = l.base < 'a';
        const unsigned de = indice(maior ? 0x8260u + (unsigned)(l.base - 'A') : 0x8281u + (unsigned)(l.base - 'a')), g = ++livre;
        if (!de || g >= 9 * 36) return false;
        float m[28][28] = {}; int x0 = 28, x1 = 0;
        for (int y = 0; y < 28; y++) for (int x = 0; x < 28; x++) {
            m[y][x] = ponto(de, x, y)[0] / 255.f; if (m[y][x] > .3f) { x0 = std::min(x0, x); x1 = std::max(x1, x); }
        }
        if (l.base == 'i') for (int y = 0; y < 8; y++) for (int x = 0; x < 28; x++) m[y][x] = 0;
        if (maior && l.sinal != ',') {                                            /* maiuscula: 20 linhas em 17, para o sinal caber em cima */
            float n[28][28] = {};
            for (int y = 7; y < 24; y++) {
                const float a = 4 + (float)(y - 7) * 20 / 17, b = a + 20.f / 17;
                for (int k = (int)a; k < 24 && (float)k < b; k++) {
                    const float w = (std::min(b, (float)k + 1) - std::max(a, (float)k)) * 17 / 20; for (int x = 0; x < 28; x++) n[y][x] += m[k][x] * w;
                }
            }
            memcpy(m, n, sizeof m);
        }
        const float topo = maior ? 1.6f : 2.9f, cx = std::max(3.2f, (float)(x0 + x1 + 1) / 2); std::vector<std::pair<float, float>> P;
        auto S = [&](float x, float y) { P.push_back({cx + x, y}); };
        switch (l.sinal) {
        case '\'': S(-1.0f, topo + 3.6f); S(1.6f, topo); break;
        case '`': S(1.0f, topo + 3.6f); S(-1.6f, topo); break;
        case '^': S(-3.2f, topo + 3.4f); S(0, topo); S(3.2f, topo + 3.4f); break;
        case '~': for (int i = 0; i <= 8; i++) S(-4.0f + (float)i, topo + 1.9f + (float)(i == 0 || i == 4 || i == 8 ? 0 : i < 4 ? -1 : 1) * (i % 4 == 2 ? 1.2f : .9f)); break;
        case ',': S(.2f, 23.6f); S(.2f, 24.9f); S(1.7f, 25.6f); S(1.2f, 26.7f); S(-1.4f, 26.7f); break;
        }
        for (int y = 0; y < 28; y++) for (int x = 0; x < 28; x++) {
            const float px = (float)x + .5f, py = (float)y + .5f; float d = 99;
            if (l.sinal == ':') for (int k = -1; k <= 1; k += 2) d = std::min(d, std::max(std::abs(px - cx - 2.6f * (float)k), std::abs(py - topo - 2)) - .2f);
            for (size_t i = 0; i + 1 < P.size(); i++) {
                const float ax = P[i].first, ay = P[i].second, bx = P[i + 1].first - ax, by = P[i + 1].second - ay;
                const float k = std::clamp(((px - ax) * bx + (py - ay) * by) / (bx * bx + by * by), 0.f, 1.f), ex = px - ax - k * bx, ey = py - ay - k * by;
                d = std::min(d, std::sqrt(ex * ex + ey * ey));
            }
            m[y][x] = std::max(m[y][x], std::clamp((l.sinal == ',' ? 1.25f : 1.5f) - d, 0.f, 1.f));
            uint8_t* q = ponto(g, x, y); memcpy(q, ponto(de, 0, 0), 4); q[0] = (uint8_t)(m[y][x] * 255 + .5f);
        }
        const size_t p = ffm_pos(0xF042u + l.c - 0xC0u); ffm[p] = (uint8_t)(g >> 8); ffm[p + 1] = (uint8_t)g;
    }
    { const size_t p = ffm_pos(0xF059); const unsigned g = indice(0x817E); ffm[p] = (uint8_t)(g >> 8); ffm[p + 1] = (uint8_t)g; }        /* x de vezes */
    lzs = lzs_fechar(t, lzs);
    return true;
}

extern "C" int d3_traducao_montar(const char* origem, const char* traducao, const char* destino)
{
    const Bytes in = ler(fs::path(origem));
    const std::vector<Reg> R = ler_traducao(ler(fs::path(traducao)));
    if (in.size() < 0x1000 || memcmp(in.data(), "NISPACK", 8) || R.empty()) return 0;
    std::map<std::string, std::vector<const Reg*>> campos;
    std::map<unsigned, const Reg*> prog;
    std::map<std::pair<unsigned, unsigned>, const Reg*> fala;
    for (const Reg& r : R) {
        if (r.tipo == 'T') campos[r.nome].push_back(&r);
        else if (r.tipo == 'P') prog[r.i] = &r;
        else if (r.tipo == 'D') fala[{r.i, r.off}] = &r;
    }
    struct E { std::string nome; uint32_t off, tam; unsigned i; };
    const uint32_t n = be32(&in[12]);
    std::vector<E> L;
    for (uint32_t i = 0; i < n; i++) {
        const uint8_t* e = &in[16 + i * 44];
        L.push_back({std::string((const char*)e, strnlen((const char*)e, 32)), be32(e + 32), be32(e + 36), i});
        if ((uint64_t)L.back().off + L.back().tam > in.size()) return 0;
    }
    std::sort(L.begin(), L.end(), [](const E& a, const E& b) { return a.off < b.off; });
    Bytes out(in.begin(), in.begin() + L[0].off), fonte[2];                 /* font.ffm e font.lzs, com os acentos */
    for (const E& e : L) for (int k = 0; k < 2; k++) if (e.nome == (k ? "font.lzs" : "font.ffm")) fonte[k].assign(in.begin() + e.off, in.begin() + e.off + e.tam);
    if (fonte[0].empty() || fonte[1].empty() || !acentos(fonte[0], fonte[1])) fonte[0].clear();
    for (const E& e : L) {
        Bytes d(in.begin() + e.off, in.begin() + e.off + e.tam);
        if (!fonte[0].empty() && (e.nome == "font.ffm" || e.nome == "font.lzs")) d = fonte[e.nome == "font.lzs"];
        if (e.nome == "talk.dat") d = falas(d, fala);
        else if (e.nome == "InProgramTxtDB.dat") d = programa(d, prog);
        else if (e.nome.size() > 4) {
            auto it = campos.find(e.nome.substr(0, e.nome.size() - 4));
            if (it != campos.end()) {
                uint32_t c = be32(d.data()); size_t reg = 0, ini = 8;
                if (e.nome == "ge.dat") reg = 142; else if (c) reg = (d.size() - 8) / c;
                for (const Reg* r : it->second) {
                    size_t p = ini + r->i * reg + r->off;
                    if (!reg || p + r->cap + 1 > d.size() || r->b.size() > r->cap) continue;
                    std::fill(d.begin() + (long)p, d.begin() + (long)(p + r->cap), 0);
                    std::copy(r->b.begin(), r->b.end(), d.begin() + (long)p);
                }
            }
        }
        while (out.size() & 0x7FF) out.push_back(0);
        put32(&out[16 + e.i * 44 + 32], (uint32_t)out.size());
        put32(&out[16 + e.i * 44 + 36], (uint32_t)d.size());
        out.insert(out.end(), d.begin(), d.end());
    }
    while (out.size() & 0x7FF) out.push_back(0);
    const fs::path dst(destino), tmp = dst.string() + ".tmp";
    std::error_code ec; fs::create_directories(dst.parent_path(), ec);
    { std::ofstream f(tmp, std::ios::binary); f.write((const char*)out.data(), (std::streamsize)out.size()); f.close(); if (!f) { fs::remove(tmp, ec); return 0; } }
    fs::rename(tmp, dst, ec);
    return ec ? 0 : 1;
}

#ifndef D3_TRADUCAO_TESTE
/* Idioma do painel F1 (settings.ini: lang=0 portugues, 1 ingles). */
static bool portugues(const fs::path& dir)
{
    if (const char* e = getenv("D3_IDIOMA")) return !strcmp(e, "pt");
    std::ifstream f(dir / "settings.ini"); std::string l;
    while (std::getline(f, l)) if (l.rfind("lang=", 0) == 0) return l[5] == '0';
    return false;
}
#if D3_EUA
/* Chamada na rotina do jogo que da a largura de cada letra: a acentuada vale como a letra sem o sinal. */
unsigned d3_letra_base(unsigned c)
{
    static const char kBase[] = "AAAAAAACEEEEIIIIDNOOOOO*OUUUUYPsaaaaaaaceeeeiiiidnooooo-ouuuuyp";      /* de 0xC0 a 0xFE */
    const unsigned k = (c & 0xFFFF) - 0xF042u; if (k >= sizeof kBase - 1) return c;
    const char b = kBase[k];
    return b == '*' ? 0x817Eu : b >= 'a' ? 0x8281u + (unsigned)(b - 'a') : b >= 'A' ? 0x8260u + (unsigned)(b - 'A') : c;
}
/* Os textos de menu da americana ficam dentro do programa. Depois de carregar o EBOOT, cada um e achado pelo original: a traducao entra no
 * mesmo lugar quando cabe; se nao cabe, vai para uma area nova e as palavras que apontavam para o texto passam a apontar para la. */
#include "ppu_recomp.h"
#include "vm.h"
void d3_traducao_programa(const char* elf)
{
    const char* s = getenv("D2_SETTINGS_DIR"); if (!s || !*s) return;
    const fs::path dir(s); if (!portugues(dir)) return;
    const std::vector<Reg> R = ler_traducao(ler(dir.parent_path() / "traducao" / D3_PTBR ".d3t"));
    std::map<uint64_t, const Reg*> M;
    for (const Reg& r : R) if (r.tipo == 'X' && r.b.size() > 8) M[(uint64_t)be32(&r.b[0]) << 32 | be32(&r.b[4])] = &r;
    const Bytes e = ler(fs::path(elf)); if (M.empty() || e.size() < 64) return;
    struct Seg { uint32_t v, n; }; std::vector<Seg> G;
    for (uint32_t i = 0, ph = be32(&e[36]), n = (uint32_t)e[56] << 8 | e[57]; i < n && ph + 56 * i + 56 <= e.size(); i++) {
        const uint8_t* h = &e[ph + 56 * i]; if (be32(h) == 1 && be32(h + 36)) G.push_back({be32(h + 20), be32(h + 36)});
    }
    if (G.size() < 2) return;
    uint8_t* const mem = (uint8_t*)vm_base; const Seg dados = G.back();
    std::map<uint32_t, std::vector<uint32_t>> aponta;              /* endereco -> palavras da area de dados que o guardam */
    for (uint32_t a = dados.v; a + 4 <= dados.v + dados.n; a += 4) { const uint32_t w = be32(mem + a); if (w >= G[0].v && w < dados.v + dados.n) aponta[w].push_back(a); }
    constexpr uint32_t AREA = 0x78000000u, TAM = 0x40000u; uint32_t livre = AREA; unsigned no_lugar = 0, mudou = 0, nada = 0;
    if (vm_commit(AREA, TAM)) return;
    for (const Seg& g : G) for (uint32_t p = g.v, fim = g.v + g.n; p < fim;) {
        if (!mem[p]) { p++; continue; }
        uint32_t q = p; while (q < fim && mem[q]) q++;
        if (q >= fim) break;
        auto acha = [&](uint32_t de) { uint64_t h = 0xCBF29CE484222325ull; for (uint32_t k = de; k < q; k++) h = (h ^ mem[k]) * 0x100000001B3ull; return M.find(h); };
        auto levar = [&](uint32_t de, const uint8_t* t, uint32_t n) {                  /* para a area nova, com as palavras que apontam para ele */
            if (livre + n + 8 > AREA + TAM) return false;
            memcpy(mem + livre, t, n); mem[livre + n] = 0;
            for (uint32_t a : aponta[de]) put32(mem + a, livre);
            livre += (n + 8) & ~7u; return true;
        };
        const auto it = acha(p);
        /* o compilador do jogo junta textos com o mesmo final: "Settings" pode ser so um ponteiro para o meio de outro */
        for (auto w = aponta.upper_bound(p); w != aponta.end() && w->first < q; ++w) {
            if ((w->first - p) & 1) continue;
            const auto f = acha(w->first); const uint32_t de = w->first;
            if (f != M.end()) { if (levar(de, &f->second->b[8], (uint32_t)f->second->b.size() - 8)) mudou++; }
            else if (it != M.end()) { const Bytes c(mem + de, mem + q); levar(de, c.data(), q - de); }
        }
        if (it != M.end()) {
            const uint8_t* t = &it->second->b[8]; const uint32_t n = (uint32_t)it->second->b.size() - 8, justo = ((q + 8) & ~7u) - p;       /* o que vem depois e alinhado em 8 */
            uint32_t z = q; while (z < fim && !mem[z]) z++;
            const auto dentro = aponta.lower_bound(q);
            const bool tabela = z - p >= 32 && z - p >= justo + 8 && (dentro == aponta.end() || dentro->first >= z);
            if (n < justo || (n < z - p && tabela)) { memset(mem + p, 0, q - p); memcpy(mem + p, t, n); no_lugar++; }
            else if (aponta.count(p) && levar(p, t, n)) mudou++;
            else nada++;
        }
        p = q + 1;
    }
    printf("[d3] textos do programa em portugues: %u no lugar, %u em area nova, %u sem espaco\n", no_lugar, mudou, nada);
}
#endif
/* Textos que sao imagens (narracao, quadrinhos, titulos dos capitulos). ptbr_imagens.d3i: "D3IM", u32 trechos, bruto, comprimido, tamanho de
 * ANM_en.dat e de BG_en.dat no disco, zlib de {u8 arquivo, u32 desloc, u32 tam, bytes}. Os trechos entram por cima do que o jogo acabou de ler. */
#define STB_IMAGE_STATIC
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#define STBI_NO_STDIO
#include "../../ps3recomp/libs/codec/stb_image.h"
struct Trecho { uint32_t off, tam; const uint8_t* b; };
static Bytes g_img; static std::vector<Trecho> g_img_t[2]; static bool g_img_vale[2];
/* Cada versao tem os textos em outras posicoes: a traducao dela fica em arquivos proprios (D3_PTBR). */
static const char* const kImg[2] = {"/Data/ANM" D3_LINGUA D3_EXT, "/Data/BG" D3_LINGUA D3_EXT};
static void imagens_abrir(int k, const char* host)
{
    static bool lido; static uint32_t disco[2];
    g_img_vale[k] = false;
    const char* s = getenv("D2_SETTINGS_DIR"); if (!s || !*s) return;
    const fs::path dir(s); if (!portugues(dir)) return;
    if (!lido) {
        lido = true; const Bytes d = ler(dir.parent_path() / "traducao" / D3_PTBR "_imagens.d3i");
        auto le32 = [](const uint8_t* p) { return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; };
        if (d.size() < 24 || memcmp(d.data(), "D3IM", 4) || le32(&d[12]) != d.size() - 24 || le32(&d[8]) > (64u << 20)) return;
        const uint32_t bruto = le32(&d[8]); int n = 0;
        char* q = stbi_zlib_decode_malloc_guesssize((const char*)&d[24], (int)le32(&d[12]), (int)bruto + 16, &n);
        if (!q) return;
        g_img.assign(q, q + n); free(q); if (g_img.size() != bruto) return;
        for (size_t p = 0; p + 9 <= g_img.size();) {
            const unsigned a = g_img[p]; const Trecho t{le32(&g_img[p + 1]), le32(&g_img[p + 5]), &g_img[p + 9]}; p += 9;
            if (a > 1 || t.tam > g_img.size() - p) { g_img_t[0].clear(); g_img_t[1].clear(); return; }
            p += t.tam; g_img_t[a].push_back(t);
        }
        disco[0] = le32(&d[16]); disco[1] = le32(&d[20]);
    }
    std::error_code ec;
    g_img_vale[k] = !g_img_t[k].empty() && fs::file_size(host, ec) == disco[k] && !ec;     /* outro disco: fica como esta */
    printf("[d3] imagens em portugues (%s): %s\n", kImg[k] + 6, g_img_vale[k] ? "sim" : "nao");
}
extern "C" void d3_traducao_imagens(const char* guest, uint64_t pos, uint8_t* data, size_t n)
{
    const int k = g_img_vale[0] && strstr(guest, kImg[0]) ? 0 : g_img_vale[1] && strstr(guest, kImg[1]) ? 1 : -1;
    if (k < 0) return;
    const std::vector<Trecho>& L = g_img_t[k];               /* em ordem, sem sobreposicao */
    auto it = std::upper_bound(L.begin(), L.end(), pos, [](uint64_t v, const Trecho& t) { return v < (uint64_t)t.off + t.tam; });
    for (; it != L.end() && it->off < pos + n; ++it) {
        const uint64_t a = std::max<uint64_t>(pos, it->off), b = std::min<uint64_t>(pos + n, (uint64_t)it->off + it->tam);
        memcpy(data + (a - pos), it->b + (a - it->off), (size_t)(b - a));
    }
}
extern "C" int d3_traducao_abrir(const char* guest, char* host, size_t cap)
{
    for (int k = 0; k < 2; k++) if (strstr(guest, kImg[k])) { imagens_abrir(k, host); return 0; }
    if (!strstr(guest, "/Data/START" D3_LINGUA D3_EXT)) return 0;
    const char* s = getenv("D2_SETTINGS_DIR");
    if (!s || !*s) return 0;
    const fs::path dir(s), tr = dir.parent_path() / "traducao" / D3_PTBR ".d3t", dst = dir / "traducao" / "START_pt" D3_COPIA ".dat", sel = dir / "traducao" / "origem" D3_COPIA ".txt";
    std::error_code ec;
    if (!portugues(dir) || !fs::exists(tr, ec)) { printf("[d3] textos originais\n"); return 0; }
    const std::string marca = std::to_string(fs::file_size(tr, ec)) + " " + std::to_string((long long)fs::last_write_time(tr, ec).time_since_epoch().count())
                            + " " + std::to_string(fs::file_size(host, ec)) + " v2";
    std::string tem; { std::ifstream f(sel); std::getline(f, tem); }
    if (tem != marca || !fs::exists(dst, ec)) {
        if (!d3_traducao_montar(host, tr.string().c_str(), dst.string().c_str())) { printf("[d3] falha ao montar a traducao\n"); return 0; }
        std::ofstream(sel) << marca << "\n";
        printf("[d3] traducao montada\n");
    }
    const std::string d = dst.string();
    if (d.size() + 1 > cap) return 0;
    memcpy(host, d.c_str(), d.size() + 1);
    printf("[d3] textos em portugues\n");
    return 1;
}
#endif
