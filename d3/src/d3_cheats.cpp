/* Disgaea 3 (BLES00452 1.00): cheats do F1. Estruturas achadas por comparacao do save com a memoria e conferidas no jogo.
 *
 * Tudo e estatico: o bloco do save fica em ROOT e e igual ao SAVEDATA.DAT. Cada unidade tem 0x24D8 bytes; o grupo comeca em
 * PARTY e as unidades do mapa (inimigos, caixas, convidados) em FIELD. A tela F1 le e escreve com o jogo parado; as travas
 * e o que precisa de codigo do jogo rodam em tick(), na thread principal, uma vez por quadro (cellSysutilCheckCallback). */
#include "ppu_recomp.h"
#include "d3_versao.h"
extern "C" void d3_sound_install(void);   /* d3_som.c */
#include "d2_cheats.h"
#include <windows.h>
#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <string>

extern "C" uint64_t ppu_guest_call_ct(uint32_t, uint32_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t);
extern "C" int32_t cellSysutilCheckCallback(void);

int d3_menu_english();   /* d2_d3d12_options.inc */

namespace {
#if D3_VERSAO == 300
constexpr uint32_t ROOT = 0xEABB28, FIELD = 0xD21DB0;           /* tudo andou 0xC9378 em relacao a 1.00 */
#else
constexpr uint32_t ROOT = 0xDE27B0, FIELD = 0xC58A38;
#endif
constexpr uint32_t HL = ROOT + 0x3A0, PARTY = ROOT + 0xCC8, UNIT = 0x24D8;
constexpr unsigned kParty = 49, kField = 128;                    /* 49.. em diante sao modelos dos convidados */
constexpr uint32_t EXP = 0, NAME = 0x568, HP = 0x9C0, SP = 0x9C8, TOTAL = 0x9D0, BASE = 0xA10, MANA = 0xA70, LEVEL = 0xAAC, CLASS = 0xAB4,
                   SIDE = 0xAE0, ACTIVE = 0x24CA;                /* TOTAL/BASE: HP SP ATK DEF INT RES HIT SPD, 64 bits cada */
constexpr uint32_t FN_NEED = D3_VERSAO == 300 ? 0xAC3B0 : 0x9A214, FN_LEVEL = D3_VERSAO == 300 ? 0x86CF4 : 0x796F0;        /* EXP total para um nivel; sobe de nivel com a EXP atual */
constexpr uint64_t kMaxStat = 99999999ull, kMaxMana = 9999999ull, kMaxHL = 9999999999999999ull;

std::atomic<int> hp_lock{0}, sp_lock{0}, one_hit{0}, hl_lock{0};
std::atomic<unsigned> exp_mult{1};
std::atomic<unsigned> want_level[kParty];
std::atomic<int> selected{0};
std::mutex note_lock; std::string note;
struct Seen { bool on; uint64_t exp; } seen[kParty];             /* so a thread do jogo usa */
uint64_t seen_hl; bool seen_ok;

bool pt() { return !d3_menu_english(); }
void say(const char* p, const char* e) { std::lock_guard<std::mutex> l(note_lock); note = pt() ? p : e; }

const D2CheatsField kGeneral[] = {{"hl", "HL", 0, kMaxHL, 8, 0}};
const D2CheatsField kChar[] = {
    {"level", "Level", 1, 9999, 2, 0}, {"mana", "Mana", 0, kMaxMana, 4, 0},
    {"b0", "Base HP", 1, kMaxStat, 8, 0}, {"b1", "Base SP", 1, kMaxStat, 8, 0}, {"b2", "Base ATK", 1, kMaxStat, 8, 0}, {"b3", "Base DEF", 1, kMaxStat, 8, 0},
    {"b4", "Base INT", 1, kMaxStat, 8, 0}, {"b5", "Base RES", 1, kMaxStat, 8, 0}, {"b6", "Base HIT", 1, kMaxStat, 8, 0}, {"b7", "Base SPD", 1, kMaxStat, 8, 0}};
constexpr unsigned kChars = sizeof kChar / sizeof kChar[0];

uint32_t unit(unsigned i) { return PARTY + i * UNIT; }
bool valid(uint32_t u)
{
    const unsigned c = vm_read8(u + NAME), lv = vm_read16(u + LEVEL);
    return c >= 0x81 && c <= 0x9F && lv >= 1 && lv <= 9999 && vm_read64(u + TOTAL) >= 1 && vm_read64(u + TOTAL) <= 999999999999ull;
}
bool member(unsigned i) { return vm_read8(unit(i) + ACTIVE) != 0 && valid(unit(i)); }
bool ready() { return vm_base && member(0); }

/* Nomes em Shift-JIS de largura dupla -> texto comum. */
void unit_name(uint32_t u, char* out, int size)
{
    char raw[33] = {}; for (int i = 0; i < 32; i++) raw[i] = (char)vm_read8(u + NAME + i);
    wchar_t w[33] = {}; MultiByteToWideChar(932, 0, raw, -1, w, 33); w[32] = 0;
    for (wchar_t* p = w; *p; p++) { if (*p >= 0xFF01 && *p <= 0xFF5E) *p = (wchar_t)(*p - 0xFEE0); else if (*p == 0x3000) *p = L' '; }
    if (!WideCharToMultiByte(CP_UTF8, 0, w, -1, out, size, nullptr, nullptr)) out[0] = 0;
    out[size - 1] = 0;
}
/* i-esimo membro do grupo -> posicao na memoria */
int slot_of(unsigned index) { for (unsigned i = 0; i < kParty; i++) if (member(i) && index-- == 0) return (int)i; return -1; }

void tick(ppu_context* ctx)
{
    if (!ready()) { seen_ok = false; for (auto& s : seen) s.on = false; return; }
    const uint32_t toc = (uint32_t)ctx->gpr[2];
    bool other_save = !seen_ok;
    for (unsigned i = 0; i < kParty; i++) {
        const bool m = member(i); const uint32_t u = unit(i);
        if (seen_ok && seen[i].on && (!m || vm_read64(u + EXP) < seen[i].exp)) other_save = true;
        seen[i].on = m;
        if (!m) { want_level[i] = 0; continue; }
        if (const unsigned lv = want_level[i].exchange(0); lv > vm_read16(u + LEVEL)) {
            const uint64_t need = ppu_guest_call_ct(FN_NEED, toc, (uint64_t)(int64_t)(int16_t)vm_read16(u + CLASS), lv, 0, 0, 0, 0, 0, 0);
            if (need > vm_read64(u + EXP)) { vm_write64(u + EXP, need); seen[i].exp = need; ppu_guest_call_ct(FN_LEVEL, toc, u, 0, 0, 0, 0, 0, 0, 0); }
        }
        seen[i].exp = vm_read64(u + EXP);
        if (hp_lock && vm_read64(u + HP) < vm_read64(u + TOTAL)) vm_write64(u + HP, vm_read64(u + TOTAL));
        if (sp_lock && vm_read64(u + SP) < vm_read64(u + TOTAL + 8)) vm_write64(u + SP, vm_read64(u + TOTAL + 8));
    }
    const uint64_t hl = vm_read64(HL);
    if (hl_lock && !other_save && hl < seen_hl) vm_write64(HL, seen_hl); else seen_hl = hl;
    seen_ok = true;
    if (one_hit) for (unsigned i = 0; i < kField; i++) {
        const uint32_t u = FIELD + i * UNIT;
        if (vm_read8(u + SIDE) == 1 && valid(u) && vm_read64(u + HP) > 1) vm_write64(u + HP, 1);     /* 0 = ja derrotado: nao mexe */
    }
}
void check_callback(ppu_context* ctx) {
    d3_sound_install(); tick(ctx); ctx->gpr[3] = (uint64_t)(int64_t)cellSysutilCheckCallback(); }
}

/* Chamado no comeco da rotina que sobe de nivel (func_000796F0), logo depois de o jogo somar a EXP ganha. */
void d3_cheat_exp(uint32_t u)
{
    const unsigned m = exp_mult; if (m <= 1 || u < PARTY || (u - PARTY) % UNIT || (u - PARTY) / UNIT >= kParty) return;
    Seen& s = seen[(u - PARTY) / UNIT]; const uint64_t now = vm_read64(u + EXP);
    if (!s.on || now <= s.exp) return;
    const uint64_t gain = now - s.exp, room = 0x7FFFFFFFFFFFFFFull - s.exp;
    s.exp += gain > room / m ? room : gain * m; vm_write64(u + EXP, s.exp);
}

extern "C" void ps3_hle_register_ctx(uint32_t, const char*, void (*)(ppu_context*));
void d3_cheats_register() { ps3_hle_register_ctx(0x189A74DAu, "cellSysutilCheckCallback", check_callback); }

extern "C" {
unsigned d2_cheats_fields(int scope, const D2CheatsField** out)
{
    const D2CheatsField* f = scope == D2_CHEATS_GENERAL ? kGeneral : scope == D2_CHEATS_CHARACTER ? kChar : nullptr;
    if (out) *out = f;
    return scope == D2_CHEATS_GENERAL ? 1u : scope == D2_CHEATS_CHARACTER ? kChars : 0u;
}
int d2_cheats_snapshot(D2CheatsSnapshot* o)
{
    o->supported = o->verified = 1; o->ready = ready(); std::snprintf(o->version, sizeof o->version, "1.00");
    { std::lock_guard<std::mutex> l(note_lock); std::snprintf(o->status, sizeof o->status, "%s", o->ready ? note.c_str() : ""); }
    o->hp_lock = hp_lock; o->sp_lock = sp_lock; o->one_hit = one_hit; o->free_shop = hl_lock; o->exp_multiplier = exp_mult; o->unit = -1;
    if (!o->ready) return 1;
    o->general[0] = vm_read64(HL);
    for (unsigned i = 0; i < kParty && o->party_count < D2_CHEATS_MAX_PARTY; i++) if (member(i)) {
        auto& p = o->party[o->party_count++]; unit_name(unit(i), p.name, sizeof p.name); p.level = vm_read16(unit(i) + LEVEL); p.class_id = vm_read16(unit(i) + CLASS);
    }
    const int sel = selected, at = slot_of((unsigned)std::max(0, sel)); if (at < 0) return 1;
    const uint32_t u = unit((unsigned)at); const unsigned lv = want_level[at];
    o->unit = sel; o->character[0] = std::max<unsigned>(lv, vm_read16(u + LEVEL)); o->character[1] = vm_read32(u + MANA);
    for (int k = 0; k < 8; k++) o->character[2 + k] = vm_read64(u + BASE + 8 * k);
    return 1;
}
void d2_cheats_select_unit(int i) { selected = i; }
int d2_cheats_set_general(const char*, uint64_t v, uint64_t)
{
    if (!ready()) return -1;
    vm_write64(HL, std::min(v, kMaxHL)); seen_hl = std::min(v, kMaxHL); return 0;
}
int d2_cheats_set_character(unsigned index, const char* key, uint64_t v, uint64_t)
{
    const int at = ready() ? slot_of(index) : -1; if (at < 0) return -1;
    const uint32_t u = unit((unsigned)at);
    if (!std::strcmp(key, "level")) {
        const unsigned now = vm_read16(u + LEVEL), lv = (unsigned)std::clamp<uint64_t>(v, 1, 9999);
        want_level[at] = lv > now ? lv : 0;
        if (lv > now) say("O nível novo entra ao fechar este menu.", "The new level is applied when this menu closes.");
        else say("O nível só pode subir.", "The level can only go up.");
    } else if (!std::strcmp(key, "mana")) vm_write32(u + MANA, (uint32_t)std::min(v, kMaxMana));
    else if (key[0] == 'b' && key[1] >= '0' && key[1] <= '7' && !key[2]) {
        const uint32_t b = u + BASE + 8 * (uint32_t)(key[1] - '0'), t = u + TOTAL + 8 * (uint32_t)(key[1] - '0');
        const int64_t d = (int64_t)std::clamp<uint64_t>(v, 1, kMaxStat) - (int64_t)vm_read64(b);
        vm_write64(b, vm_read64(b) + (uint64_t)d); vm_write64(t, (uint64_t)std::max<int64_t>(1, (int64_t)vm_read64(t) + d));
    } else return -1;
    return 0;
}
int d2_cheats_set_toggle(const char* n, int on)
{
    (!std::strcmp(n, "hp_lock") ? hp_lock : !std::strcmp(n, "sp_lock") ? sp_lock : !std::strcmp(n, "one_hit") ? one_hit : hl_lock) = on ? 1 : 0;
    std::printf("[cheats] %s=%d\n", n, on ? 1 : 0); return 0;
}
int d2_cheats_set_exp_multiplier(unsigned m) { exp_mult = std::clamp(m, 1u, 1024u); return 0; }
int d2_cheats_disable_all(void) { hp_lock = sp_lock = one_hit = hl_lock = 0; exp_mult = 1; for (auto& w : want_level) w = 0; return 0; }
int d2_cheats_preset(int, unsigned) { return -1; }
void d2_trophy_test_event(int, int) {}
void d2_trophy_lock_set(int) {}
}
