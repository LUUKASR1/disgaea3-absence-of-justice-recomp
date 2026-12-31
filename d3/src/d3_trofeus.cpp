/* Trofeus do Disgaea 3. O SDK guarda o que o jogo libera em gamedata/trophies/<conjunto>.json; falta a ele o que o console fazia sozinho: dar
 * a platina quando todos os outros estao feitos e mostrar o aviso. Os icones do jogo nao acompanham o port: sao lidos, com os textos, do
 * TROPHY.TRP da pessoa. Os discos 1.00 sairam antes dos trofeus e nao tem nem o arquivo nem o codigo: a lista vem de d3_trofeus_lista.h (ou do
 * TROPHY.TRP da atualizacao da pessoa, se estiver por perto) e o port reconhece sozinho os que da para ver na memoria do jogo. */
#include "ppu_recomp.h"
#include "d3_versoes.h"
#include "d3_trofeus.h"
#include "../d3_trofeus_lista.h"
#include <windows.h>
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <filesystem>
#include <ctime>
#include <fstream>
#include <mutex>
namespace fs = std::filesystem;
extern "C" int32_t sceNpTrophyUnlockTrophy(int32_t context, int32_t handle, int32_t id, int32_t* platinum);
extern "C" int32_t sceNpTrophyRegisterContext(int32_t context, int32_t handle, uint32_t callback, uint32_t arg, uint64_t options);
extern "C" void ps3_hle_register_ctx(uint32_t, const char*, void (*)(ppu_context*));

namespace {

struct Conjunto { std::vector<uint8_t> d; std::string nome; std::vector<D3Trofeu> lista; bool lido = false; };
Conjunto trp; std::mutex mu; std::deque<int> novos;

uint64_t be(const uint8_t* p, int n) { uint64_t v = 0; while (n--) v = v << 8 | *p++; return v; }
/* um arquivo de dentro do TROPHY.TRP */
bool peca(const char* nome, const uint8_t** p, size_t* n)
{
    const std::vector<uint8_t>& d = trp.d;
    if (d.size() < 64 || be(d.data(), 4) != 0xDCA24D00u) return false;
    const uint64_t total = be(&d[16], 4), passo = be(&d[20], 4);
    if (passo < 48 || passo > 4096) return false;
    for (uint64_t i = 0; i < total && 64 + (i + 1) * passo <= d.size(); i++) {
        const uint8_t* e = &d[64 + i * passo];
        if (strnlen((const char*)e, 32) == 32 || _stricmp((const char*)e, nome)) continue;
        const uint64_t o = be(e + 32, 8), t = be(e + 40, 8);
        if (o > d.size() || t > d.size() - o) return false;
        *p = d.data() + o; *n = (size_t)t; return true;
    }
    return false;
}
std::string trecho(const std::string& t, size_t de, size_t ate, const char* abre, const char* fecha)
{
    size_t a = t.find(abre, de); if (a == std::string::npos || a >= ate) return "";
    a += strlen(abre); const size_t b = t.find(fecha, a); if (b == std::string::npos || b > ate) return "";
    std::string s = t.substr(a, b - a);
    static const char* const sim[5][2] = {{"&lt;", "<"}, {"&gt;", ">"}, {"&quot;", "\""}, {"&apos;", "'"}, {"&amp;", "&"}};
    for (const auto& c : sim) for (size_t p = 0; (p = s.find(c[0], p)) != std::string::npos; p += strlen(c[1])) s.replace(p, strlen(c[0]), c[1]);
    return s;
}
void abrir()
{
    if (trp.lido) return;
    trp.lido = true;
    std::error_code ec; std::vector<fs::path> onde;
    auto pastas = [&](const fs::path& hdd, const char* titulo) { for (auto& e : fs::directory_iterator(hdd / "game" / titulo / "TROPDIR", ec)) onde.push_back(e.path() / "TROPHY.TRP"); ec.clear(); };
    if (const char* h = getenv("PS3_HDD0_ROOT"); h && *h) {
        pastas(h, D3_TITULO);
        if (!D3_ATUALIZADO) for (const char* t : {"BLUS30181", "BLES00452"}) pastas(fs::path(h).parent_path() / "hdd0-300", t);
    }
    if (!D3_ATUALIZADO) {                                /* so pelos icones e textos: a pasta da atualizacao, ao lado do programa */
        wchar_t exe[MAX_PATH * 2] = {}; GetModuleFileNameW(nullptr, exe, MAX_PATH * 2 - 1);
        for (auto it = fs::recursive_directory_iterator(fs::path(exe).parent_path() / L"atualizacao", fs::directory_options::skip_permission_denied, ec); !ec && it != fs::recursive_directory_iterator(); it.increment(ec))
            if (!_wcsicmp(it->path().filename().c_str(), L"TROPHY.TRP")) onde.push_back(it->path());
        ec.clear();
    }
    for (const fs::path& arq : onde) {
        std::ifstream f(arq, std::ios::binary); if (!f || fs::file_size(arq, ec) > (64u << 20)) continue;
        trp.d.assign(std::istreambuf_iterator<char>(f), {}); trp.nome = D3_ATUALIZADO ? arq.parent_path().filename().string().substr(0, 9) : D3_TROFEUS_100;
        const uint8_t* p; size_t n; if (!peca("TROPCONF.SFM", &p, &n)) { trp.d.clear(); continue; }
        const std::string conf((const char*)p, n); std::string sfm; if (peca("TROP.SFM", &p, &n)) sfm.assign((const char*)p, n);
        for (size_t a = 0; (a = conf.find("<trophy id=\"", a)) != std::string::npos; a++) {
            const size_t b = std::min(conf.find('>', a), conf.size()); const std::string id = conf.substr(a + 12, 3);
            D3Trofeu t; t.id = atoi(id.c_str()); const std::string g = trecho(conf, a, b, "ttype=\"", "\""); if (!g.empty()) t.grau = g[0];
            if (const size_t s = sfm.find("<trophy id=\"" + id + "\""); s != std::string::npos) {
                const size_t fim = std::min(sfm.find("</trophy>", s), sfm.size());
                t.nome = trecho(sfm, s, fim, "<name>", "</name>"); t.texto_en = trecho(sfm, s, fim, "<detail>", "</detail>");
            }
            if (t.nome.empty()) t.nome = "#" + id;
            t.texto_pt = t.id >= 0 && t.id < 51 ? kD3Trofeus[t.id].pt : t.texto_en; t.aqui = D3_ATUALIZADO || d3_trofeu_na_100(t.id); trp.lista.push_back(t);
        }
        std::printf("[trofeus] %s: %zu\n", trp.nome.c_str(), trp.lista.size());
        if (!trp.lista.empty()) return;
    }
    trp.d.clear(); trp.nome = D3_ATUALIZADO ? "" : D3_TROFEUS_100;
    for (int i = 0; i < 51; i++) { const D3TrofeuFixo& x = kD3Trofeus[i]; D3Trofeu t; t.id = i; t.grau = x.grau; t.nome = x.nome; t.texto_en = x.en; t.texto_pt = x.pt; t.aqui = D3_ATUALIZADO || d3_trofeu_na_100(i); trp.lista.push_back(t); }
    std::printf("[trofeus] lista do port, sem o TROPHY.TRP\n");
}
fs::path guardados() { const char* r = getenv("PS3_GAMEDATA_ROOT"); return fs::path(r && *r ? r : "gamedata") / "trophies"; }
void conferir()                                          /* o que esta guardado (sceNpTrophy.c grava a cada conquista) */
{
    if (trp.nome.empty()) {                              /* sem o TROPHY.TRP: o conjunto e o que o jogo registrou */
        std::error_code ec; for (auto& e : fs::directory_iterator(guardados(), ec)) if (e.path().extension() == ".json" && e.path().stem() != D3_TROFEUS_100) { trp.nome = e.path().stem().string(); break; }
    }
    std::ifstream f(guardados() / (trp.nome + ".json")); std::string l;
    for (auto& t : trp.lista) { t.tem = false; t.quando = 0; }
    while (std::getline(f, l)) {
        const size_t a = l.find("\"id\":"), b = l.find("\"timestamp\":"); if (a == std::string::npos) continue;
        for (auto& t : trp.lista) if (t.id == atoi(l.c_str() + a + 5)) { t.tem = true; if (b != std::string::npos) t.quando = strtoull(l.c_str() + b + 12, nullptr, 10); }
    }
}
/* A platina e do sistema, nao do jogo: vem quando o ultimo dos outros sai. */
void platina(int32_t ctx, int32_t handle, uint32_t saida)
{
    int id = -1;
    { std::lock_guard<std::mutex> l(mu); abrir(); conferir(); bool tudo = trp.lista.size() > 1;
      for (const auto& t : trp.lista) if (t.grau == 'P') id = t.tem ? -2 : t.id; else tudo = tudo && t.tem;
      if (!tudo) return; }
    if (id < 0 || sceNpTrophyUnlockTrophy(ctx, handle, id, nullptr) != 0) return;
    if (saida) vm_write32(saida, (uint32_t)id);
    std::lock_guard<std::mutex> l(mu); novos.push_back(id);
}
void liberar(ppu_context* c)
{
    const int32_t ctx = (int32_t)c->gpr[3], handle = (int32_t)c->gpr[4], id = (int32_t)c->gpr[5]; const uint32_t saida = (uint32_t)c->gpr[6];
    const int32_t r = sceNpTrophyUnlockTrophy(ctx, handle, id, (int32_t*)(uintptr_t)saida);
    if (r == 0) { { std::lock_guard<std::mutex> l(mu); novos.push_back(id); } platina(ctx, handle, saida); }
    c->gpr[3] = (uint64_t)(int64_t)r;
}
void registrar(ppu_context* c)
{
    const int32_t ctx = (int32_t)c->gpr[3], handle = (int32_t)c->gpr[4];
    const int32_t r = sceNpTrophyRegisterContext(ctx, handle, (uint32_t)c->gpr[5], (uint32_t)c->gpr[6], c->gpr[7]);
    if (r == 0) {
        if (const char* e = getenv("D3_TROFEU_TESTE")) if (const int id = atoi(e); sceNpTrophyUnlockTrophy(ctx, handle, id, nullptr) == 0) { std::lock_guard<std::mutex> l(mu); novos.push_back(id); }   /* so para testes */
        platina(ctx, handle, 0);                         /* quem ja tinha todos antes de o port saber dar a platina */
    }
    c->gpr[3] = (uint64_t)(int64_t)r;
}
#if !D3_ATUALIZADO
/* Na 1.00 nao ha sceNpTrophy: o port guarda do mesmo jeito que ele. */
void conceder(int id)
{
    std::lock_guard<std::mutex> l(mu); abrir(); conferir();
    D3Trofeu* este = nullptr; for (auto& t : trp.lista) if (t.id == id) este = &t;
    if (!este || este->tem) return;
    este->tem = true; este->quando = (uint64_t)time(nullptr);
    std::error_code ec; fs::create_directories(guardados(), ec);
    const fs::path fim = guardados() / (trp.nome + ".json"), novo = guardados() / (trp.nome + ".tmp");
    { std::ofstream f(novo); f << "{\n  \"trophies\": ["; bool mais = false;
      for (const auto& t : trp.lista) if (t.tem) { f << (mais ? ",\n" : "\n") << "    { \"id\": " << t.id << ", \"timestamp\": " << t.quando << " }"; mais = true; }
      f << "\n  ]\n}\n"; f.close(); if (!f) ec = std::make_error_code(std::errc::io_error); }
    if (!ec) fs::rename(novo, fim, ec);
    std::printf("[trofeus] %d: %s%s\n", id, este->nome.c_str(), ec ? " (nao deu para guardar)" : ""); novos.push_back(id);
}
/* Unidade do mapa (d3_cheats.cpp): nome, HP atual, HP total, nivel e classe; lado 1 = inimigo. */
struct Alvo { uint8_t quem[36]; uint64_t total, hp, dano; bool vale; } alvos[128];
#endif
} // namespace

/* Dano: a vida de um inimigo que caiu de um quadro para o outro, sendo ele o mesmo no quadro seguinte tambem (uma troca de mapa muda o nome, o
 * nivel ou o total). O que passa da vida que restava nao aparece, entao nunca conta a mais. sem_dano: o cheat de um golpe esta ligado. */
void d3_trofeus_quadro(bool pronto, bool sem_dano)
{
#if D3_ATUALIZADO
    (void)pronto; (void)sem_dano;
#else
    static ULONGLONG antes = 0, jogado = 0; const ULONGLONG agora = GetTickCount64();
    static bool testado = false; if (!testado) { testado = true; if (const char* e = getenv("D3_TROFEU_TESTE")) conceder(atoi(e)); }     /* so para testes */
    if (!pronto) { antes = 0; for (Alvo& a : alvos) a.vale = false; return; }
    if (antes) { const ULONGLONG ja = jogado; jogado += std::min<ULONGLONG>(agora - antes, 1000); constexpr ULONGLONG k10h = 36000000; if (ja <= k10h && jogado > k10h) conceder(39); }
    antes = agora; uint64_t maior = 0;
    for (unsigned i = 0; i < 128; i++) {
        const uint32_t u = D3_FIELD + i * 0x24D8; Alvo& a = alvos[i], n = {};
        const unsigned c = vm_read8(u + 0x568); n.total = vm_read64(u + 0x9D0); n.hp = vm_read64(u + 0x9C0);
        n.vale = !sem_dano && vm_read8(u + 0xAE0) == 1 && c >= 0x81 && c <= 0x9F && n.total >= 1 && n.total <= 999999999999ull && n.hp <= n.total;
        if (!n.vale) { a.vale = false; continue; }
        for (int k = 0; k < 32; k += 8) { const uint64_t v = vm_read64(u + 0x568 + k); memcpy(n.quem + k, &v, 8); }
        const uint16_t nv = vm_read16(u + 0xAAC), cl = vm_read16(u + 0xAB4); memcpy(n.quem + 32, &nv, 2); memcpy(n.quem + 34, &cl, 2);
        if (a.vale && a.total == n.total && !memcmp(a.quem, n.quem, sizeof a.quem) && n.hp <= a.hp) { maior = std::max(maior, a.dano); n.dano = a.hp - n.hp; }
        a = n;
    }
    static uint64_t recorde = 0;
    if (maior > recorde) { for (const auto& [id, quanto] : {std::pair<int, uint64_t>{33, 1000000ull}, {34, 100000000ull}, {35, 10000000000ull}}) if (maior > quanto && recorde <= quanto) conceder(id); recorde = maior; }
#endif
}
const std::vector<D3Trofeu>& d3_trofeus() { std::lock_guard<std::mutex> l(mu); abrir(); if (!trp.lista.empty()) conferir(); static std::vector<D3Trofeu> copia; copia = trp.lista; return copia; }
std::vector<uint8_t> d3_trofeu_icone(int id)
{
    std::lock_guard<std::mutex> l(mu); abrir(); char nome[16]; snprintf(nome, sizeof nome, "TROP%03d.PNG", id);
    const uint8_t* p; size_t n; if (!peca(nome, &p, &n)) return {};
    return {p, p + n};
}
bool d3_trofeu_novo(int* id) { std::lock_guard<std::mutex> l(mu); if (novos.empty()) return false; *id = novos.front(); novos.pop_front(); return true; }
void d3_trofeus_register()
{
    ps3_hle_register_ctx(0x8CEEDD21u, "sceNpTrophyUnlockTrophy", liberar);
    ps3_hle_register_ctx(0x1197B52Cu, "sceNpTrophyRegisterContext", registrar);
}
