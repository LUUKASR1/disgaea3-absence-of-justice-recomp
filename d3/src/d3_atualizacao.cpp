/* Versao 3.00: o jogo roda com o disco e com a pasta da atualizacao (/dev_hdd0/game/BLES00452). A pessoa poe os arquivos da atualizacao dela em
 * "atualizacao", ao lado do programa, com qualquer nome que comece igual (START_en.edat, START_en_edat.unedat...); aqui eles sao conferidos e
 * ligados no lugar que o jogo espera. Nada e decifrado: um arquivo ainda protegido (NPD) e recusado com aviso. */
#include "d3_versoes.h"
#if D3_ATUALIZADO
#include <windows.h>
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>
namespace fs = std::filesystem;

enum Estado { FALTA, PROTEGIDO, ERRADO, BOM };
struct Item { const char* nome; const char* destino; int tipo; };       /* tipo 0 EBOOT.elf, 1 NISPACK, 2 PARAM.SFO, 3 som */
static const Item kItens[] = {
    {"EBOOT", "USRDIR/EBOOT.elf", 0}, {"PARAM", "PARAM.SFO", 2}, {"START" D3_LINGUA, "USRDIR/Data/START" D3_LINGUA ".edat", 1}, {"ANM" D3_LINGUA, "USRDIR/Data/ANM" D3_LINGUA ".edat", 1},
    {"BG" D3_LINGUA, "USRDIR/Data/BG" D3_LINGUA ".edat", 1}, {"BU", "USRDIR/Data/BU.edat", 1}, {"SndPak_3", "USRDIR/Data/SOUND/SndPak_3.pak", 3},
    {"SndPak_4", "USRDIR/Data/SOUND/SndPak_4.pak", 3}, {"SndPak_5", "USRDIR/Data/SOUND/SndPak_5.pak", 3}, {"SndPak_6", "USRDIR/Data/SOUND/SndPak_6.pak", 3},
    {"SndPak_7", "USRDIR/Data/SOUND/SndPak_7.pak", 3}, {"SndPak_8", "USRDIR/Data/SOUND/SndPak_8.pak", 3}, {"SndPak_9", "USRDIR/Data/SOUND/SndPak_9.pak", 3},
    {"SndPak_10", "USRDIR/Data/SOUND/SndPak_10.pak", 3}};

static Estado conferir(const fs::path& p, int tipo)
{
    unsigned char b[32] = {}; std::ifstream f(p, std::ios::binary); if (!f) return FALTA;
    f.read((char*)b, sizeof b); if (f.gcount() < 16) return ERRADO;
    if (!memcmp(b, "NPD\0", 4) || !memcmp(b, "SCE\0", 4)) return PROTEGIDO;
    if (tipo == 0) return !memcmp(b, "\x7f" "ELF", 4) && ((uint32_t)b[28] << 24 | (uint32_t)b[29] << 16 | (uint32_t)b[30] << 8 | b[31]) == D3_ENTRADA ? BOM : ERRADO;
    if (tipo == 1) return !memcmp(b, "NISPACK\0", 8) ? BOM : ERRADO;
    if (tipo == 2) return !memcmp(b, "\0PSF", 4) ? BOM : ERRADO;
    return BOM;
}
static bool serve(const std::string& arquivo, const char* nome)
{
    const size_t n = strlen(nome);
#if D3_EUA
    if (arquivo.size() > n + 3 && (!_strnicmp(arquivo.c_str() + n, "_en.", 4) || !_strnicmp(arquivo.c_str() + n, "_fr.", 4) || !_strnicmp(arquivo.c_str() + n, "_en_", 4) || !_strnicmp(arquivo.c_str() + n, "_fr_", 4))
        && _strnicmp(nome, "BG", 2)) return false;       /* textos da europeia; os cenarios (BG) sao os mesmos */
#endif
    return arquivo.size() > n && !_strnicmp(arquivo.c_str(), nome, n) && (arquivo[n] == '.' || arquivo[n] == '_' || arquivo[n] == ' ' || arquivo[n] == '(');
}
/* Sem copiar de novo quando da: um segundo nome para o mesmo arquivo. */
static bool ligar(const fs::path& de, const fs::path& para)
{
    std::error_code ec; fs::create_directories(para.parent_path(), ec); fs::remove(para, ec); ec.clear();
    fs::create_hard_link(de, para, ec); if (ec) { ec.clear(); fs::copy_file(de, para, ec); }
    return !ec;
}
/* Mapas, icones dos saves, trofeus: o resto da pasta da atualizacao, com os mesmos nomes. Licencas de DLC (Data/flag) nao entram sozinhas. */
static void resto(const fs::path& raiz, const fs::path& destino)
{
    std::error_code ec; unsigned n = 0;
    for (const char* pasta : {"USRDIR/Data/MAP", "USRDIR/Data/savedata", "TROPDIR"})
        for (auto& e : fs::recursive_directory_iterator(raiz / pasta, fs::directory_options::skip_permission_denied, ec)) {
            if (!e.is_regular_file(ec)) continue;
            const fs::path d = destino / e.path().lexically_relative(raiz);
            if (fs::exists(d, ec) && fs::file_size(d, ec) == e.file_size(ec)) continue;
            n += ligar(e.path(), d);
        }
    if (n) printf("[d3] atualizacao: mais %u arquivos\n", n);
}
/* Primeira vez na 3.00: comeca com uma copia dos saves da 1.00. Os originais ficam onde estao. A copia e feita em "home.copiando" e so entao
 * muda de nome; se essa pasta ainda existe, a copia parou no meio e e feita de novo, sem mexer no que o jogo ja gravou aqui. */
static void saves_da_1(const fs::path& hdd)
{
    const fs::path novo = hdd / "home", velho = hdd.parent_path() / "hdd0" / "home", copia = hdd / "home.copiando"; std::error_code ec;
    if (novo == velho || !fs::exists(velho, ec) || (fs::exists(novo, ec) && !fs::exists(copia, ec))) return;
    fs::remove_all(copia, ec); ec.clear(); fs::create_directories(copia, ec);
    if (!ec) fs::copy(velho, copia, fs::copy_options::recursive, ec);
    if (!ec && !fs::exists(novo, ec)) { ec.clear(); fs::rename(copia, novo, ec); }
    else if (!ec) {
        const fs::path sv = fs::path("00000001") / "savedata"; std::error_code e2; fs::create_directories(novo / sv, e2);
        for (auto& e : fs::directory_iterator(copia / sv, e2)) if (!fs::exists(novo / sv / e.path().filename(), e2)) { fs::rename(e.path(), novo / sv / e.path().filename(), ec); if (ec) break; }
        if (!ec) fs::remove_all(copia, ec);
    }
    printf("[d3] saves da 1.00 copiados%s\n", ec ? ": falhou" : ""); if (!ec) return;
    fs::create_directories(copia, ec);                      /* fica a marca: tenta de novo na proxima vez */
    MessageBoxW(nullptr, L"N\u00E3o consegui copiar os seus saves da vers\u00E3o 1.00 (falta espa\u00E7o no disco?). Eles continuam guardados, e o jogo tenta de novo na pr\u00F3xima vez que abrir.\n\n"
        L"Your saves from version 1.00 could not be copied (is the disk full?). They are still there, and the game tries again the next time it starts.", L"Disgaea 3", MB_OK | MB_ICONWARNING | MB_SETFOREGROUND);
}
/* elf: recebe o EBOOT.elf da atualizacao. false: falta algo (a pessoa ja foi avisada). */
bool d3_atualizacao(std::string& elf)
{
    const char* h = getenv("PS3_HDD0_ROOT"); if (!h || !*h) return true;
    char exe[MAX_PATH * 2] = {}; GetModuleFileNameA(nullptr, exe, sizeof exe);
    const char* onde = getenv("D3_ATUALIZACAO"); const char* hd = getenv("D3_TEXTURAS");      /* pastas de outra instalacao */
    const fs::path origem = onde && *onde ? fs::path(onde) : fs::path(exe).parent_path() / "atualizacao", destino = fs::path(h) / "game" / D3_TITULO; std::error_code ec;
    saves_da_1(h);
    std::vector<fs::path> achados;                          /* D3_ATUALIZACAO aceita mais de uma pasta, separadas por ; */
    const std::string pastas = origem.string();
    for (size_t p = 0; p <= pastas.size();) {
        const size_t q = onde && *onde ? std::min(pastas.find(';', p), pastas.size()) : pastas.size();      /* a pasta de sempre pode ter ; no caminho */
        if (q > p) for (auto& e : fs::recursive_directory_iterator(fs::path(pastas.substr(p, q - p)), fs::directory_options::skip_permission_denied, ec)) if (e.is_regular_file(ec)) achados.push_back(e.path());
        ec.clear(); p = q + 1;
    }
    /* So da edicao certa: com as pastas das duas (a BG aberta da europeia serve na americana), os trofeus e o PARAM da outra nao entram. */
    auto da_edicao = [](const fs::path& p) { std::ifstream f(p, std::ios::binary); const std::string t((std::istreambuf_iterator<char>(f)), {}); return t.find(D3_TITULO) != std::string::npos; };
    std::erase_if(achados, [&](const fs::path& p) { return p.filename() == "PARAM.SFO" && !da_edicao(p); });
    for (auto& p : achados) if (p.filename() == "PARAM.SFO" && fs::is_directory(p.parent_path() / "USRDIR", ec)) resto(p.parent_path(), destino);
    if (hd && *hd) for (auto& e : fs::directory_iterator(hd, ec)) {
        const fs::path d = fs::path(exe).parent_path() / "texturas" / e.path().filename();
        if (e.path().extension() == ".d3p" && !fs::exists(d, ec)) ligar(e.path(), d);
    }
    std::string falta, protegido, errado;
    for (const Item& i : kItens) {
        const fs::path d = destino / i.destino; if (conferir(d, i.tipo) == BOM) continue;
        Estado melhor = FALTA; fs::path fonte;
        for (auto& p : achados) if (serve(p.filename().string(), i.nome)) { const Estado s = conferir(p, i.tipo); if (s > melhor) { melhor = s; fonte = p; } }
        if (melhor == BOM) {
            if (!ligar(fonte, d)) errado += std::string("  ") + i.nome + "\n"; else printf("[d3] atualizacao: %s\n", i.destino);
        } else (melhor == PROTEGIDO ? protegido : melhor == ERRADO ? errado : falta) += std::string("  ") + i.nome + "\n";
    }
    if (falta.empty() && protegido.empty() && errado.empty()) { elf = (destino / "USRDIR/EBOOT.elf").string(); return true; }
    char versao[8]; snprintf(versao, sizeof versao, "%d.%02d", D3_VERSAO / 100, D3_VERSAO % 100);
    std::string m = std::string("Disgaea 3 ") + versao + ": ponha os arquivos da sua atualiza\xC3\xA7\xC3\xA3o em\n" + origem.string() + "\n";
    if (!falta.empty()) m += "\nFaltam / Missing:\n" + falta;
    if (!protegido.empty()) m += "\nAinda protegidos / Still protected:\n" + protegido;
    if (!errado.empty()) m += "\nN\xC3\xA3o servem / Not valid:\n" + errado;
    fprintf(stderr, "ERROR: %s\n", m.c_str());
    wchar_t w[4096] = {}; MultiByteToWideChar(CP_UTF8, 0, m.c_str(), -1, w, 4095); MessageBoxW(nullptr, w, L"Disgaea 3", MB_OK | MB_ICONINFORMATION | MB_SETFOREGROUND);
    return false;
}
#endif
