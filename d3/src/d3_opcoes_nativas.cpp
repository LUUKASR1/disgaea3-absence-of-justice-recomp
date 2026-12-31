/* As opcoes do port dentro da tela de opcoes do Disgaea 3, com as janelas, a letra, a maozinha e os sons do jogo.
 *
 * D3_F_TELA e a tela inteira: le o controle, muda as opcoes e desenha, uma vez por quadro, e devolve 1 para sair. O titulo e o menu
 * principal usam a mesma. L1 e R1 passam das opcoes do jogo para as paginas do port, desenhadas aqui com as mesmas funcoes. O que cada
 * linha e e faz fica em d2_d3d12_options.inc. O mouse le a maozinha e as linhas da imagem, entao vale aqui como nos outros menus.
 * Os enderecos de cada versao ficam em d3_versoes.h. Sem D3_NATIVAS (corrigir_lift.py nao achou a tela) o port compila sem as paginas e usa
 * o painel. */
#include "ppu_recomp.h"
#include "d3_versoes.h"
#include "d3_opcoes_nativas.h"
#include <windows.h>
#include <atomic>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <mutex>

/* UTF-8 -> Shift-JIS de largura inteira, como os textos do jogo; as acentuadas ficam em F042.. e so existem com a traducao */
void d3_letras(const char* s, char* para, unsigned cabe, bool acentos)
{
    static const char lisas[] = "AAAAAAACEEEEIIIIDNOOOOOxOUUUUYTsaaaaaaaceeeeiiiidnooooo/ouuuuyty";
    wchar_t w[400]; const int n = MultiByteToWideChar(CP_UTF8, 0, s, -1, w, 400);
    unsigned o = 0;
    auto put = [&](unsigned c) { if (o + 3 <= cabe) { para[o++] = (char)(c >> 8); para[o++] = (char)c; } };
    for (int i = 0; i < n && w[i]; i++) {
        wchar_t c = w[i];
        if (c == 0xD7) c = 'x';                                  /* o jogo desenha o sinal de vezes, a bola, o quadrado e o triangulo como botoes */
        if (c == 0x2717) { put(0x817E); continue; }
        if (c >= 0xC0 && c <= 0xFF) { if (acentos) { put(0xF042 + (c - 0xC0)); continue; } c = (wchar_t)lisas[c - 0xC0]; }
        switch (c) {
        case ' ': case '\n': case '\t': case 0xA0: put(0x8140); continue;
        case '-': case 0x2212: case 0x2013: case 0x2014: put(0x817C); continue;
        case '"': case 0x201C: case 0x201D: put(0x8168); continue;
        case '\'': case 0x2019: case 0x2018: put(0x8166); continue;
        case '~': put(0x8160); continue;
        case 0xB7: put(0x8145); continue;
        case 0xBA: c = 'o'; break; case 0xAA: c = 'a'; break;
        case 0xA1: put(acentos ? 0xF040 : 0x8149); continue; case 0xBF: put(acentos ? 0xF041 : 0x8148); continue;
        }
        if (c >= 0x21 && c <= 0x7E) c = (wchar_t)(c + 0xFEE0);
        char b[4]; BOOL falta = FALSE; const int k = WideCharToMultiByte(932, 0, &c, 1, b, 4, nullptr, &falta);
        if (k == 2 && !falta) put((unsigned)(unsigned char)b[0] << 8 | (unsigned char)b[1]);
    }
    para[o] = 0;
}

#if D3_NATIVAS
void d3_opcoes_original(ppu_context*);
void D3_F_TELA(ppu_context*);
void D3_F_JANELA(ppu_context*);     /* janela: x, y, z, largura, altura, 5 */
void D3_F_LINHA(ppu_context*);      /* linha: x, y, z, largura, cor, nome, valor a direita */
void D3_F_TEXTO(ppu_context*);      /* texto: x, y, z, cor, texto */
void D3_F_LARGURA(ppu_context*);    /* largura de um texto */
void D3_F_MAOZINHA(ppu_context*);
void D3_F_AJUDA(ppu_context*);      /* barra de ajuda */
void D3_F_BOTAO(ppu_context*);      /* botao: 2 apertado agora, 1 repetindo */
void D3_F_USADO(ppu_context*);      /* o toque foi usado */
void D3_F_SOM(ppu_context*);
extern "C" PPU_THREAD_LOCAL void (*g_trampoline_fn)(void*);

namespace {
enum Botao { ESQUERDA = 0, BAIXO = 1, DIREITA = 2, CIMA = 3, QUADRADO = 6, L1 = 10, R1 = 13 };
enum Som { MUDA = 1, VOLTA = 2, ANDA = 3 };
constexpr int ABAS = 9, VISTA = 16, X = 0x80, Y = 0x42, LARGO = 0x2C0, PASSO = 0x22;
constexpr int TX = 0xA8, TW = 0x240, TY = 0x0E;                 /* titulo */
constexpr int GX = 0x354, GW = 0x12C, GB = 0x270;               /* quadro dos botoes; GB: onde termina */
std::mutex tranca; D3Pagina recebida;
std::atomic<int> aba{0}, escolhida{0}; std::atomic<uint64_t> vista{0}; std::atomic<bool> sair{false};
std::atomic<uint32_t> fila[8]; std::atomic<unsigned> poe{0}, tira{0};   /* 1 << 31 | pagina << 16 | linha + 1 << 1 | sentido */
int cursor = 0, topo = 0, mostrada = -1; uint64_t quieto = 0;

/* O codigo gerado deixa o desvio final para quem chamou. */
void roda(void (*f)(ppu_context*), ppu_context* c)
{
    f(c);
    while (g_trampoline_fn) { void (*p)(void*) = g_trampoline_fn; g_trampoline_fn = 0; p(c); }
}

struct Quadro {                                                /* pilha do jogo para as chamadas daqui */
    ppu_context* c; uint64_t pilha, lr; int vez = 0;
    explicit Quadro(ppu_context* x) : c(x), pilha(x->gpr[1]), lr(x->lr) { c->gpr[1] = (uint32_t)pilha - 0x500u; vm_write64(c->gpr[1], pilha); }
    ~Quadro() { c->gpr[1] = pilha; c->lr = lr; }
    int64_t texto(const char* s)                                 /* dois ficam vivos ao mesmo tempo */
    {
        const uint32_t em = (uint32_t)c->gpr[1] + 0x80 + 0x200 * (vez++ & 1);
        uint32_t i = 0; for (; i < 0x1FE && s[i]; i++) vm_write8(em + i, (uint8_t)s[i]);
        vm_write8(em + i, 0); return em;
    }
    int64_t chama(void (*f)(ppu_context*), std::initializer_list<int64_t> a) { int i = 3; for (int64_t v : a) c->gpr[i++] = (uint64_t)v; c->lr = D3_OPC_LR; roda(f, c); return (int32_t)c->gpr[3]; }
    uint32_t toc(int32_t d) { return vm_read32((uint32_t)c->gpr[2] + (uint32_t)d); }
    int64_t cor(bool ligada) { return (int64_t)toc(ligada ? D3_OPC_COR : D3_OPC_COR_APAGADA); }
    void janela(int x, int y, int w, int h) { chama(D3_F_JANELA, {x, y, 0x23, w, h, 5}); }
    void escreve(int x, int y, const char* s, bool ligada = true)
    {
        const int64_t t = texto(s); vm_write64(c->gpr[1] + 0x70, 0); c->fpr[1] = c->fpr[2] = 1.0; c->gpr[10] = 5;
        chama(D3_F_TEXTO, {x, y, 0x14, cor(ligada), t});
    }
    int largura(const char* s) { return (int)chama(D3_F_LARGURA, {texto(s)}); }
    int botao(int b) { return (int)chama(D3_F_BOTAO, {b, 0}); }
    void usou(int som) { chama(D3_F_USADO, {}); chama(D3_F_SOM, {som}); }
};

void escolhe(int linha, int sentido)
{
    const unsigned em = poe.load(std::memory_order_relaxed); std::atomic<uint32_t>& v = fila[em % 8];
    if (v.load(std::memory_order_acquire)) return;             /* a janela esta atrasada: o toque se perde */
    v.store(1u << 31 | (uint32_t)aba.load() << 16 | (uint32_t)(linha + 1) << 1 | (sentido > 0 ? 1u : 0u), std::memory_order_release);
    poe.store(em + 1, std::memory_order_relaxed);
}

const char* const kL1 = "\x84\x8C", * const kR1 = "\x84\x8F";             /* na letra do jogo, o desenho dos botoes L1 e R1 */

void titulo(Quadro& q, const char* s)
{
    char t[128]; std::snprintf(t, sizeof t, "\x81\x83\x81\x40%s\x81\x40\x81\x84", s);        /* ＜　s　＞ */
    q.janela(TX, TY, TW, 0x30); q.escreve(TX + (TW - q.largura(t)) / 2, TY + 7, t);
}
void guia(Quadro& q, int fim, const char* const* t, int n)
{
    const int h = n * PASSO + 0xE, y = fim - h;
    q.janela(GX, y, GW, h); for (int i = 0; i < n; i++) q.escreve(GX + 0xA, y + 7 + i * PASSO, t[i]);
}
bool escolhendo([[maybe_unused]] Quadro& q)                     /* uma musica ou um valor numa janela: o controle e dela; so existe com a atualizacao */
{
#if D3_ATUALIZADO
    return vm_read32(q.toc(D3_OPC_ESCOLHENDO)) != 0;
#else
    return false;
#endif
}
void troca(Quadro& q, int d) { q.usou(MUDA); aba = (aba + d + ABAS) % ABAS; mostrada = -1; }
int deixa([[maybe_unused]] Quadro& q)                                            /* o mesmo que a tela faz ao sair */
{
#if D3_ATUALIZADO
    vm_write32(q.toc(D3_OPC_ESCOLHENDO), 0); vm_write32(q.toc(D3_OPC_ESTADO2), 0); vm_write32(q.toc(D3_OPC_ESTADO3), 0);
#endif
    aba = 0; vista = 0; return 1;
}
char g_ant[64], g_prox[64], g_voltar[64]; std::atomic<bool> textos{false};

int pagina(Quadro& q)
{
    static D3Pagina p; { std::lock_guard<std::mutex> l(tranca); p = recebida; }
    const uint64_t agora = GetTickCount64(); const bool pronta = p.id == aba; if (!pronta) p.n = 0;
    if (pronta && mostrada != p.id) { mostrada = p.id; cursor = topo = 0; }
    const int n = p.n, linhas = n < VISTA ? n : VISTA;
    if (cursor >= n) cursor = n ? n - 1 : 0;
    if (p.espera && pronta) quieto = agora + 350;
    auto valor = [&](const D3Linha& l, char* t, size_t k) { std::snprintf(t, k, l.muda && l.ligada && l.valor[0] ? "\x81\x83%s\x81\x84" : "%s", l.valor); };
    char v[160];
    if (agora >= quieto) {
        if (sair.exchange(false) || q.botao((int32_t)vm_read32(q.toc(D3_OPC_VOLTA))) == 2) { q.usou(VOLTA); return deixa(q); }
        if (q.botao(L1) == 2) { troca(q, -1); return 0; }
        if (q.botao(R1) == 2) { troca(q, 1); return 0; }
        if (p.extra[0] && q.botao(QUADRADO) == 2) { q.usou(MUDA); escolhe(-1, 1); }
        else if (n && q.botao(CIMA) > 0) { q.usou(ANDA); cursor = (cursor + n - 1) % n; }
        else if (n && q.botao(BAIXO) > 0) { q.usou(ANDA); cursor = (cursor + 1) % n; }
        else if (n && p.linha[cursor].ligada) {
            const D3Linha& l = p.linha[cursor]; const int minimo = l.repete ? 1 : 2; int d = 0; float mx, my;
            if (l.muda && q.botao(ESQUERDA) >= minimo) d = -1;
            else if (l.muda && q.botao(DIREITA) >= minimo) d = 1;
            else if (q.botao((int32_t)vm_read32(q.toc(D3_OPC_CONFIRMA))) == 2) {
                d = 1; valor(l, v, sizeof v); const int w = q.largura(v), fim = X + LARGO - 0xA;       /* clique na metade esquerda do valor: volta um */
                if (l.muda && d3_mouse_onde(&mx, &my) && mx > fim - w - 12 && mx < fim - w / 2) d = -1;
            }
            if (d) { q.usou(MUDA); escolhe(cursor, d); }
        }
    } else sair = false;
    if (cursor < topo) topo = cursor;
    if (cursor >= topo + VISTA) topo = cursor - VISTA + 1;
    if (topo > n - linhas) topo = n - linhas;
    escolhida = cursor;

    titulo(q, pronta ? p.titulo : "");
    q.janela(X, Y, LARGO, 0x22E);
    for (int i = 0; i < linhas; i++) {
        const D3Linha& l = p.linha[topo + i]; valor(l, v, sizeof v);
        const int64_t a = q.texto(l.nome), b = q.texto(v);
        q.chama(D3_F_LINHA, {X + 0xA, Y + 7 + i * PASSO, 0x14, LARGO - 0x14, q.cor(l.ligada), a, b});
    }
    if (n) q.chama(D3_F_MAOZINHA, {X + 0xA, Y + 7 + (cursor - topo) * PASSO, 0xA, 1});
    if (p.lado[0][0]) { q.janela(GX, Y, GW, 0x126); for (int i = 0; i < 3; i++) if (p.lado[i][0]) q.escreve(GX + (GW - q.largura(p.lado[i])) / 2, Y + 0xBA + i * PASSO, p.lado[i]); }
    char conta[64], pt[32]; const char* t[5]; int k = 0;
    if (n > linhas) { std::snprintf(pt, sizeof pt, "%d / %d", cursor + 1, n); d3_letras(pt, conta, sizeof conta, false); t[k++] = conta; }
    if (p.extra[0]) t[k++] = p.extra;
    t[k++] = g_ant; t[k++] = g_prox; t[k++] = g_voltar;
    guia(q, GB, t, k);
    q.chama(D3_F_AJUDA, {q.texto(n ? p.linha[cursor].ajuda : ""), q.cor(true)});
    return 0;
}

} // namespace

void D3_F_TELA(ppu_context* c)
{
    const uint64_t agora = GetTickCount64();
    if (agora - vista.load() > 400) { aba = 0; mostrada = -1; sair = false; }
    vista = agora;
    if (aba) { int r; { Quadro q(c); r = pagina(q); } c->gpr[3] = (uint64_t)r; return; }
    {
        Quadro q(c);
        if (!escolhendo(q)) {
            if (sair.exchange(false)) { q.usou(VOLTA); const int r = deixa(q); c->gpr[3] = (uint64_t)r; return; }
            if (q.botao(L1) == 2) troca(q, -1); else if (q.botao(R1) == 2) troca(q, 1);
        } else sair = false;
    }
    if (aba) { c->gpr[3] = 0; return; }
    roda(d3_opcoes_original, c);
    const uint64_t r = c->gpr[3];
    if ((uint32_t)r) { vista = 0; aba = 0; }
    else if (textos) {
        Quadro q(c); D3Pagina* p = &recebida; char t[96]; { std::lock_guard<std::mutex> l(tranca); std::memcpy(t, p->titulo, sizeof t); if (p->id) t[0] = 0; }
        titulo(q, t); const char* const g[2] = {g_ant, g_prox}; if (!escolhendo(q)) guia(q, 0x21E, g, 2);
    }
    c->gpr[3] = r;
}

extern "C" {
int d3_nativas_tem(void) { return 1; }
int d3_nativas_aba(void) { return GetTickCount64() - vista.load() < 250 ? aba.load() : -1; }
int d3_nativas_linha(void) { return escolhida; }
void d3_nativas_voltar(void) { sair = true; }
void d3_nativas_publicar(const D3Pagina* p)
{
    std::lock_guard<std::mutex> l(tranca); recebida = *p;
    if (recebida.n > D3_LINHAS) recebida.n = D3_LINHAS;
}
int d3_nativas_escolha(D3Escolha* e)
{
    const unsigned em = tira.load(std::memory_order_relaxed); const uint32_t v = fila[em % 8].exchange(0, std::memory_order_acq_rel);
    if (!v) return 0;
    tira.store(em + 1, std::memory_order_relaxed); *e = {(int)(v >> 16 & 0xFF), (int)(v >> 1 & 0x7FFF) - 1, v & 1 ? 1 : -1}; return 1;
}
unsigned d3_nativas_botao(float x, float y)
{
    if (d3_nativas_aba() < 0 || y < TY || y > TY + 0x30 || x < TX || x > TX + TW) return 0;
    return x < TX + TW / 2 ? 0x400u : 0x800u;
}
}
void d3_nativas_guia(const char* ant, const char* prox, const char* volta)
{
    if (textos) return;
    std::snprintf(g_ant, sizeof g_ant, "%s\x81\x40%s", kL1, ant); std::snprintf(g_prox, sizeof g_prox, "%s\x81\x40%s", kR1, prox); std::snprintf(g_voltar, sizeof g_voltar, "%s", volta);
    textos = true;
}
#else
extern "C" {
int d3_nativas_tem(void) { return 0; }
int d3_nativas_aba(void) { return -1; }
int d3_nativas_linha(void) { return 0; }
void d3_nativas_voltar(void) {}
void d3_nativas_publicar(const D3Pagina*) {}
int d3_nativas_escolha(D3Escolha*) { return 0; }
unsigned d3_nativas_botao(float, float) { return 0; }
}
void d3_nativas_guia(const char*, const char*, const char*) {}
#endif
