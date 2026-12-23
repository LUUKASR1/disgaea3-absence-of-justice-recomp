/* Versao 3.00: o jogo roda com o disco e com a pasta da atualizacao (/dev_hdd0/game/BLES00452). A pessoa poe os arquivos da atualizacao dela em
 * "atualizacao", ao lado do programa, com qualquer nome que comece igual (START_en.edat, START_en_edat.unedat...); aqui eles sao conferidos e
 * ligados no lugar que o jogo espera. Nada e decifrado: um arquivo ainda protegido (NPD) e recusado com aviso. */
#include "d3_versao.h"
#if D3_VERSAO == 300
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
    {"EBOOT", "USRDIR/EBOOT.elf", 0}, {"PARAM", "PARAM.SFO", 2}, {"START_en", "USRDIR/Data/START_en.edat", 1}, {"ANM_en", "USRDIR/Data/ANM_en.edat", 1},
    {"BG_en", "USRDIR/Data/BG_en.edat", 1}, {"BU", "USRDIR/Data/BU.edat", 1}, {"SndPak_3", "USRDIR/Data/SOUND/SndPak_3.pak", 3},
    {"SndPak_4", "USRDIR/Data/SOUND/SndPak_4.pak", 3}, {"SndPak_5", "USRDIR/Data/SOUND/SndPak_5.pak", 3}, {"SndPak_6", "USRDIR/Data/SOUND/SndPak_6.pak", 3},
    {"SndPak_7", "USRDIR/Data/SOUND/SndPak_7.pak", 3}, {"SndPak_8", "USRDIR/Data/SOUND/SndPak_8.pak", 3}, {"SndPak_9", "USRDIR/Data/SOUND/SndPak_9.pak", 3},
    {"SndPak_10", "USRDIR/Data/SOUND/SndPak_10.pak", 3}};

static Estado conferir(const fs::path& p, int tipo)
{
    unsigned char b[32] = {}; std::ifstream f(p, std::ios::binary); if (!f) return FALTA;
    f.read((char*)b, sizeof b); if (f.gcount() < 16) return ERRADO;
    if (!memcmp(b, "NPD\0", 4) || !memcmp(b, "SCE\0", 4)) return PROTEGIDO;
    if (tipo == 0) return !memcmp(b, "\x7f" "ELF", 4) && b[28] == 0x00 && b[29] == 0x2A && b[30] == 0x05 && b[31] == 0x28 ? BOM : ERRADO;
    if (tipo == 1) return !memcmp(b, "NISPACK\0", 8) ? BOM : ERRADO;
    if (tipo == 2) return !memcmp(b, "\0PSF", 4) ? BOM : ERRADO;
    return BOM;
}
static bool serve(const std::string& arquivo, const char* nome)
{
    const size_t n = strlen(nome);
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
/* elf: recebe o EBOOT.elf da atualizacao. false: falta algo (a pessoa ja foi avisada). */
bool d3_atualizacao(std::string& elf)
{
    const char* h = getenv("PS3_HDD0_ROOT"); if (!h || !*h) return true;
    char exe[MAX_PATH * 2] = {}; GetModuleFileNameA(nullptr, exe, sizeof exe);
    const char* onde = getenv("D3_ATUALIZACAO"); const char* hd = getenv("D3_TEXTURAS");      /* pastas de outra instalacao */
    const fs::path origem = onde && *onde ? fs::path(onde) : fs::path(exe).parent_path() / "atualizacao", destino = fs::path(h) / "game" / "BLES00452"; std::error_code ec;
    /* Primeira vez na 3.00: comeca com uma copia dos saves da 1.00. Os originais ficam onde estao. */
    if (const fs::path novo = fs::path(h) / "home", velho = fs::path(h).parent_path() / "hdd0" / "home"; novo != velho && !fs::exists(novo, ec) && fs::exists(velho, ec)) {
        fs::copy(velho, novo, fs::copy_options::recursive, ec); printf("[d3] saves da 1.00 copiados%s\n", ec ? ": falhou" : ""); ec.clear();
    }
    std::vector<fs::path> achados;
    for (auto& e : fs::recursive_directory_iterator(origem, fs::directory_options::skip_permission_denied, ec)) if (e.is_regular_file(ec)) achados.push_back(e.path());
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
    std::string m = "Disgaea 3 3.00: ponha os arquivos da sua atualiza\xC3\xA7\xC3\xA3o em\n" + origem.string() + "\n";
    if (!falta.empty()) m += "\nFaltam / Missing:\n" + falta;
    if (!protegido.empty()) m += "\nAinda protegidos / Still protected:\n" + protegido;
    if (!errado.empty()) m += "\nN\xC3\xA3o servem / Not valid:\n" + errado;
    fprintf(stderr, "ERROR: %s\n", m.c_str());
    wchar_t w[4096] = {}; MultiByteToWideChar(CP_UTF8, 0, m.c_str(), -1, w, 4095); MessageBoxW(nullptr, w, L"Disgaea 3", MB_OK | MB_ICONINFORMATION | MB_SETFOREGROUND);
    return false;
}
#endif
