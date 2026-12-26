/* Trofeus do Disgaea 3. O SDK guarda o que o jogo libera em gamedata/trophies/<conjunto>.json; falta a ele o que o console fazia sozinho: dar
 * a platina quando todos os outros estao feitos e mostrar o aviso. Nada disso acompanha o port: nomes, descricoes e icones sao lidos do
 * TROPHY.TRP que veio com o jogo da pessoa. So as descricoes em portugues sao daqui. */
#include "ppu_recomp.h"
#include "d3_versoes.h"
#include "d3_trofeus.h"
#include <windows.h>
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <filesystem>
#include <fstream>
#include <mutex>
namespace fs = std::filesystem;
extern "C" int32_t sceNpTrophyUnlockTrophy(int32_t context, int32_t handle, int32_t id, int32_t* platinum);
extern "C" int32_t sceNpTrophyRegisterContext(int32_t context, int32_t handle, uint32_t callback, uint32_t arg, uint64_t options);
extern "C" void ps3_hle_register_ctx(uint32_t, const char*, void (*)(ppu_context*));

namespace {
/* Na ordem do jogo (0 a 50). Os nomes ficam no original: e por eles que os guias chamam cada um. */
const char* const kPt[51] = {
    "Conquiste todos os outros troféus.",
    "Passe pelos níveis 1 a 100 de um Mundo dos Itens sem sair.",
    "Consiga um troféu na Loja de Troféus do 90º nível.",
    "Passe pelos níveis 1 a 100 de um Mundo dos Itens da Terra da Carnificina sem sair.",
    "Derrote os Inocentes Sábios (Wise Innocents) no Mundo dos Itens.",
    "Derrote o UFO? no Mundo dos Itens.",
    "Derrote os Eryngi Pirates no Mundo dos Itens.", "Derrote os Donnax2 Pirates no Mundo dos Itens.", "Derrote os Lucky Pirates no Mundo dos Itens.",
    "Derrote os Cheerates no Mundo dos Itens.", "Derrote os Cowboy Pirates no Mundo dos Itens.", "Derrote os Asian Pirates no Mundo dos Itens.",
    "Derrote os Sports Pirates no Mundo dos Itens.", "Derrote os Pirate Cleaners no Mundo dos Itens.", "Derrote os Ghost Pirates no Mundo dos Itens.",
    "Derrote os Z Pirates no Mundo dos Itens.", "Derrote os Horizon Pirates no Mundo dos Itens.", "Derrote os UFO Pirates(?) no Mundo dos Itens.",
    "Derrote o Pirate Club no Mundo dos Itens.", "Derrote os Garden Pirates no Mundo dos Itens.", "Derrote os Boney Pirates no Mundo dos Itens.",
    "Derrote os Kit Cat Pirates no Mundo dos Itens.", "Derrote os Element Pirates no Mundo dos Itens.", "Derrote os Shinsengumi no Mundo dos Itens.",
    "Derrote os Red Pirates no Mundo dos Itens.", "Derrote os Prinny Pirates no Mundo dos Itens.", "Derrote os 10 Gents Pirates no Mundo dos Itens.",
    "Derrote os Baal Pirates no Mundo dos Itens.",
    "Pegue todos os baús da Sala do Tesouro no Mundo dos Itens.",
    "Fale com o Deus Gato no topo da Torre do Tesouro.",
    "Pegue todos os baús da Pirataria Reversa.",
    "Roube de todos os Inocentes durante a Pirataria Reversa.",
    "Roube de todos os Inocentes e pegue todos os baús na Pirataria Reversa.",
    "Cause mais de 1.000.000 de dano.", "Cause mais de 100.000.000 de dano.", "Cause mais de 10.000.000.000 de dano.",
    "Contra-ataque mais de 10 vezes.",
    "Limpe Painéis Geo com 5 trocas de cor seguidas.", "Limpe Blocos Geo com 10 trocas de cor seguidas.",
    "Jogue por mais de 10 horas sem parar.",
    "Seja atingido pelo ABC Gum.",
    "Derrote um inimigo com 10 combos ou mais.",
    "Pule 100 vezes dentro da Academia do Mal.",
    "Derrote um inimigo com uma torre de 10 andares.",
    "Encontre Axel no Mundo dos Itens.",
    "Force a Assembleia a aprovar o seu pedido.",
    "Passe de 255 combos em batalha.",
    "Capture um inimigo durante a batalha.",
    "Use Magichange 5 vezes em uma batalha.",
    "Receba 4 vezes e ande mais de 20 painéis.", "Receba 9 vezes e ande mais de 60 painéis."};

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
    const char* h = getenv("PS3_HDD0_ROOT"); std::error_code ec; if (!h || !*h) return;
    for (auto& e : fs::directory_iterator(fs::path(h) / "game" / D3_TITULO / "TROPDIR", ec)) {
        std::ifstream f(e.path() / "TROPHY.TRP", std::ios::binary); if (!f) continue;
        trp.d.assign(std::istreambuf_iterator<char>(f), {}); trp.nome = e.path().filename().string().substr(0, 9);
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
            t.texto_pt = t.id >= 0 && t.id < 51 ? kPt[t.id] : t.texto_en; trp.lista.push_back(t);
        }
        std::printf("[trofeus] %s: %zu\n", trp.nome.c_str(), trp.lista.size());
        if (!trp.lista.empty()) return;
    }
}
void conferir()                                          /* o que esta guardado (sceNpTrophy.c grava a cada conquista) */
{
    const char* r = getenv("PS3_GAMEDATA_ROOT");
    std::ifstream f(fs::path(r && *r ? r : "gamedata") / "trophies" / (trp.nome + ".json")); std::string l;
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
} // namespace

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
