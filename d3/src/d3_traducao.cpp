/* Traducao dos textos do jogo. O arquivo START_en.dat do dono nao e alterado: na primeira vez (ou quando a traducao
 * muda) uma copia traduzida e montada em <dados>/traducao/START_pt.dat e o jogo passa a abrir essa copia.
 * traducao.d3t: "D3TR" + registros {u8 tipo, u8 n, nome[n], u16 indice, u16 desloc, u16 limite, u16 tam, bytes}:
 *   T campo fixo de tabela; P texto do programa (InProgramTxtDB); D fala (indice = roteiro, desloc = grupo). */
#include "d3_versao.h"
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <algorithm>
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
    Bytes out(in.begin(), in.begin() + L[0].off);
    for (const E& e : L) {
        Bytes d(in.begin() + e.off, in.begin() + e.off + e.tam);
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
    { std::ofstream f(tmp, std::ios::binary); f.write((const char*)out.data(), (std::streamsize)out.size()); if (!f) return 0; }
    fs::remove(dst, ec); fs::rename(tmp, dst, ec);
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
/* Textos que sao imagens (narracao, quadrinhos, titulos dos capitulos). ptbr_imagens.d3i: "D3IM", u32 trechos, bruto, comprimido, tamanho de
 * ANM_en.dat e de BG_en.dat no disco, zlib de {u8 arquivo, u32 desloc, u32 tam, bytes}. Os trechos entram por cima do que o jogo acabou de ler. */
#define STB_IMAGE_STATIC
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#define STBI_NO_STDIO
#include "../../ps3recomp/libs/codec/stb_image.h"
struct Trecho { uint32_t off, tam; const uint8_t* b; };
static Bytes g_img; static std::vector<Trecho> g_img_t[2]; static bool g_img_vale[2];
/* A 3.00 le os dados da atualizacao (.edat); a traducao dela tem outras posicoes e fica em arquivos proprios. */
#if D3_VERSAO == 300
#define D3_EXT ".edat"
#define D3_PTBR "ptbr300"
#else
#define D3_EXT ".dat"
#define D3_PTBR "ptbr"
#endif
static const char* const kImg[2] = {"/Data/ANM_en" D3_EXT, "/Data/BG_en" D3_EXT};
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
    if (!strstr(guest, "/Data/START_en" D3_EXT)) return 0;
    const char* s = getenv("D2_SETTINGS_DIR");
    if (!s || !*s) return 0;
    const fs::path dir(s), tr = dir.parent_path() / "traducao" / D3_PTBR ".d3t", dst = dir / "traducao" / (D3_VERSAO == 300 ? "START_pt300.dat" : "START_pt.dat"), sel = dir / "traducao" / (D3_VERSAO == 300 ? "origem300.txt" : "origem.txt");
    std::error_code ec;
    if (!portugues(dir) || !fs::exists(tr, ec)) { printf("[d3] textos originais\n"); return 0; }
    const std::string marca = std::to_string(fs::file_size(tr, ec)) + " " + std::to_string((long long)fs::last_write_time(tr, ec).time_since_epoch().count())
                            + " " + std::to_string(fs::file_size(host, ec)) + " v1";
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
