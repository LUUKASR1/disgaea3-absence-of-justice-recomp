/* Disgaea 3 launcher (Windows): one small native window. It edits the same settings.ini as the menu of the game, keeps the
 * paths in Disgaea3.ini right when the folder moves, backs the saves up and starts Disgaea3Recomp.exe.
 * The picture of Home is promotional art of the game (home.jpg, see THIRD_PARTY_NOTICES.md); the icon comes from the player's own disc (ICON0.PNG). */
#define UNICODE
#define NOMINMAX
#include <windows.h>
#include <shlobj.h>
#include <shellapi.h>
#include <shlwapi.h>
#include <tlhelp32.h>
#include <xinput.h>
#include <winhttp.h>
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iterator>
#include <map>
#include <set>
#include <memory>
#include <string>
#include <sstream>
#include <iterator>
#include <thread>
#include <vector>
#include "../d3_vidro.inc"
#include "../padroes.h"
#ifndef D3_PORT_VERSION
#define D3_PORT_VERSION "1.9.0"
#endif
namespace fs = std::filesystem;
using namespace Gdiplus;

/* ---- texts: Portuguese, English, Japanese, Spanish ---------------------------------------------------------- */
enum Lang { PT, EN, JA, ES };
static int lang = EN;
static const wchar_t* const kLangName[4] = {L"Português", L"English", L"日本語", L"Español"};
struct T4 { const wchar_t* s[4]; const wchar_t* get() const { return s[lang]; } };
static const T4
    tPlay{{L"JOGAR", L"PLAY", L"ゲーム開始", L"JUGAR"}},
    tRunning{{L"JOGO ABERTO", L"GAME RUNNING", L"起動中", L"JUEGO ABIERTO"}},
    tBackup{{L"Fazer backup agora", L"Back up now", L"今すぐバックアップ", L"Hacer copia ahora"}},
    tSaves{{L"Pasta dos saves", L"Saves folder", L"セーブフォルダー", L"Carpeta de partidas"}},
    tImport{{L"Importar (.zip)", L"Import (.zip)", L"読込 (.zip)", L"Importar (.zip)"}},
    tExport{{L"Exportar (.zip)", L"Export (.zip)", L"書出 (.zip)", L"Exportar (.zip)"}},
    tImportPick{{L"Escolha o ZIP de saves do Disgaea 3 (PS3)", L"Choose a Disgaea 3 (PS3) saves ZIP", L"Disgaea 3 (PS3) のセーブZIPを選択", L"Elige el ZIP de partidas de Disgaea 3 (PS3)"}},
    tExportPick{{L"Salvar backup dos saves (.zip)", L"Save saves backup (.zip)", L"セーブのバックアップを保存 (.zip)", L"Guardar copia de partidas (.zip)"}},
    tImportAsk{{L"Você já tem saves aqui. Como deseja importar?\n\nSim = Mesclar (adiciona/atualiza só os slots do ZIP)\nNão = Substituir tudo (faz backup antes)\nCancelar = Não fazer nada",
                L"You already have saves here. How should they be imported?\n\nYes = Merge (add/update only slots in the ZIP)\nNo = Replace all (backs up current saves first)\nCancel = Do nothing",
                L"すでにセーブデータがあります。どう読み込みますか？\n\nはい = 統合（ZIP内のスロットのみ追加・更新）\nいいえ = すべて置換（先にバックアップを作成）\nキャンセル = 中止",
                L"Ya tienes partidas aquí. ¿Cómo quieres importar?\n\nSí = Combinar (añade/actualiza solo los espacios del ZIP)\nNo = Reemplazar todo (guarda copia antes)\nCancelar = No hacer nada"}},
    tImportNone{{L"Nenhum save (SAVEDATA.DAT) encontrado nesse ZIP.", L"No save (SAVEDATA.DAT) found in that ZIP.", L"そのZIPにセーブ（SAVEDATA.DAT）がありません。", L"No se encontró ninguna partida (SAVEDATA.DAT) en ese ZIP."}},
    tImportFew{{L"\nO jogo não usa estes, e eles ficaram de fora (são de outra edição ou estão incompletos): ", L"\nThe game cannot use these, so they were left out (another edition, or incomplete): ", L"\n使用できないため除外（別の版、または不完全）：", L"\nEl juego no puede usar estas y quedaron fuera (otra edición o incompletas): "}},
    tImportOther{{L"Nada foi importado: os saves desse ZIP são de outra edição do jogo ou estão incompletos.", L"Nothing was imported: the saves in that ZIP are from another edition of the game, or incomplete.", L"読み込みませんでした：ZIP内のセーブは別の版のもの、または不完全です。", L"No se importó nada: las partidas de ese ZIP son de otra edición o están incompletas."}},
    tBackupFail{{L"Não consegui guardar a cópia dos seus saves antes de abrir o jogo:\n", L"Could not back up your saves before starting the game:\n", L"ゲーム開始前のセーブのバックアップに失敗しました：\n", L"No se pudo guardar la copia de tus partidas antes de abrir el juego:\n"}},
    tPlayAnyway{{L"\n\nAbrir o jogo assim mesmo?", L"\n\nStart the game anyway?", L"\n\nこのまま開始しますか？", L"\n\n¿Abrir el juego de todos modos?"}},
    tImportOk{{L"Saves importados: ", L"Saves imported: ", L"読み込み完了：", L"Partidas importadas: "}},
    tExportOk{{L"Saves exportados em ZIP.", L"Saves exported to ZIP.", L"セーブをZIPに書き出しました。", L"Partidas exportadas en ZIP."}},
    tZipBad{{L"Não consegui abrir esse arquivo .zip.", L"Could not open that .zip file.", L"その.zipファイルを開けませんでした。", L"No se pudo abrir ese archivo .zip."}},
    tShortcut{{L"Atalho na área de trabalho", L"Desktop shortcut", L"デスクトップに作成", L"Acceso directo"}},
    tFolder{{L"Trocar a pasta do jogo", L"Change game folder", L"ゲームフォルダー変更", L"Cambiar carpeta"}},
    tGameLang{{L"Idioma do jogo", L"Game language", L"ゲームの言語", L"Idioma del juego"}},
    tScreen{{L"Tela", L"Display", L"画面モード", L"Pantalla"}},
    tWindow{{L"Janela", L"Windowed", L"ウィンドウ", L"Ventana"}},
    tFull{{L"Tela cheia", L"Fullscreen", L"フルスクリーン", L"Pantalla completa"}},
    tRes{{L"Resolução", L"Resolution", L"解像度", L"Resolución"}},
    tAuto{{L"Do monitor", L"Match monitor", L"モニターに合わせる", L"La del monitor"}},
    tShape{{L"Formato da tela", L"Screen shape", L"画面の比率", L"Formato de pantalla"}},
    tSmooth{{L"Quadros extras (fluidez)", L"Extra frames (smooth)", L"フレーム補間", L"Fotogramas extra"}},
    tInner{{L"Resolução interna", L"Internal resolution", L"内部解像度", L"Resolución interna"}},
    tUp{{L"Ampliação", L"Upscaler", L"アップスケール", L"Escalado"}},
    tSprites{{L"Personagens e texturas", L"Sprites and textures", L"キャラとテクスチャ", L"Personajes y texturas"}},
    tPixel{{L"Pixel perfeito", L"Pixel perfect", L"ドット表示", L"Píxel perfecto"}},
    tFilter{{L"Filtro de tela", L"Screen filter", L"画面フィルター", L"Filtro de pantalla"}},
    tNone{{L"Nenhum", L"None", L"なし", L"Ninguno"}},
    tSoft{{L"Scanlines leves", L"Light scanlines", L"走査線（弱）", L"Scanlines suaves"}},
    tScan{{L"Scanlines fortes", L"Strong scanlines", L"走査線（強）", L"Scanlines fuertes"}},
    tCrt{{L"TV de tubo (CRT)", L"CRT television", L"ブラウン管", L"Televisor CRT"}},
    tCustom{{L"Personalizado", L"Custom", L"カスタム", L"Personalizado"}},
    tVsync{{L"V-Sync", L"V-Sync", L"垂直同期", L"V-Sync"}},
    tFps{{L"Mostrar FPS", L"Show FPS", L"FPS表示", L"Mostrar FPS"}},
    tOn{{L"Ligado", L"On", L"オン", L"Activado"}},
    tOff{{L"Desligado", L"Off", L"オフ", L"Desactivado"}},
    tHint{{L"No jogo, Opções, Esc ou Start+Select abre tudo.", L"In game, Settings, Esc or Start+Select opens it all.",
           L"ゲーム中はEsc（またはStart+Select）で全設定を開けます。", L"En el juego, Settings, Esc o Start+Select abre todo."}},
    tHome{{L"Início", L"Home", L"ホーム", L"Inicio"}},
    tVideo{{L"Vídeo", L"Video", L"映像", L"Vídeo"}},
    tKeys{{L"Controles", L"Controls", L"操作", L"Controles"}},
    tSavesTab{{L"Saves", L"Saves", L"セーブ", L"Partidas"}},
    tExtras{{L"Extras", L"Extras", L"その他", L"Extras"}},
    tTrophies{{L"Troféus", L"Trophies", L"トロフィー", L"Trofeos"}},
    tNoTrophies{{L"Não deu para ler a lista de troféus.", L"The trophy list could not be read.", L"トロフィー一覧を読めませんでした。", L"No se pudo leer la lista de trofeos."}},
    tTrUpd{{L"Só com a atualização 2.30 / 3.00", L"Needs update 2.30 / 3.00", L"更新版2.30／3.00のみ", L"Solo con la actualización 2.30 / 3.00"}},
    tToPlat{{L"até a platina", L"to platinum", L"プラチナまで", L"para platino"}},
    tTrAll{{L"Todos", L"All", L"すべて", L"Todos"}},
    tTrGot{{L"Conquistados", L"Earned", L"獲得済み", L"Conseguidos"}},
    tTrMiss{{L"Faltando", L"Missing", L"未獲得", L"Pendientes"}},
    tLight{{L"Claro", L"Light", L"ライト", L"Claro"}},
    tDark{{L"Escuro", L"Dark", L"ダーク", L"Oscuro"}},
    tContinue{{L"Último save", L"Latest save", L"最新のセーブ", L"Última partida"}},
    tFirst{{L"Nenhum save ainda. Bom jogo!", L"No saves yet. Have fun!", L"セーブはまだありません。", L"Aún no hay partidas. ¡A jugar!"}},
    tPlaytime{{L"Tempo de jogo", L"Playtime", L"プレイ時間", L"Tiempo de juego"}},
    tParty{{L"personagens", L"characters", L"人", L"personajes"}},
    tPreset{{L"Predefinição", L"Preset", L"プリセット", L"Preajuste"}},
    tP1{{L"Leve", L"Light", L"軽い", L"Ligero"}},
    tP2{{L"Recomendado", L"Recommended", L"おすすめ", L"Recomendado"}},
    tP3{{L"Máximo", L"Maximum", L"最高", L"Máximo"}},
    tP4{{L"Personalizado", L"Custom", L"カスタム", L"Personalizado"}},
    tMouse{{L"Mouse no jogo (F10)", L"Mouse in the game (F10)", L"マウス操作 (F10)", L"Ratón en el juego (F10)"}},
    tIcons{{L"Ícones dos botões", L"Button icons", L"ボタン表示", L"Iconos de botones"}},
    tKeyIcons{{L"Teclado", L"Keyboard", L"キーボード", L"Teclado"}},
    tDetail{{L"Detalhado", L"Detailed", L"詳細", L"Detallado"}},
    tAutoIcons{{L"Automático", L"Automatic", L"自動", L"Automático"}},
    tKeyHead{{L"Clique em um botão e aperte a tecla nova. No controle, tudo já funciona sem configurar.",
              L"Click a button and press the new key. Controllers work without any setup.",
              L"ボタンをクリックして新しいキーを押してください。コントローラーは設定不要です。",
              L"Haz clic en un botón y pulsa la tecla nueva. El mando funciona sin configurar."}},
    tPress{{L"Aperte uma tecla…", L"Press a key…", L"キーを押す…", L"Pulsa una tecla…"}},
    tWasd{{L"Usar WASD + Espaço", L"Use WASD + Space", L"WASD＋スペース", L"Usar WASD + Espacio"}},
    tReset{{L"Voltar ao padrão", L"Restore defaults", L"初期設定に戻す", L"Restaurar valores"}},
    tNowSave{{L"Save atual", L"Current save", L"現在のセーブ", L"Partida actual"}},
    tBackups{{L"Backups", L"Backups", L"バックアップ", L"Copias"}},
    tBackupInfo{{L"Uma cópia é feita sozinha antes de cada partida, quando algo mudou. As 20 últimas ficam guardadas.",
                 L"A copy is made before every session when something changed. The newest 20 are kept.",
                 L"変更があれば、起動のたびに自動でコピーします。最新の20個を保存します。",
                 L"Se hace una copia antes de cada sesión si algo cambió. Se guardan las 20 últimas."}},
    tUse{{L"Restaurar", L"Restore", L"復元", L"Restaurar"}},
    tShots{{L"Capturas de tela", L"Screenshots", L"スクリーンショット", L"Capturas"}},
    tShotsD{{L"Abre a pasta das fotos tiradas com F12", L"Opens the pictures taken with F12", L"F12で撮った画像のフォルダーを開く", L"Abre las fotos hechas con F12"}},
    tSavesD{{L"Abre a pasta dos saves no Explorador", L"Opens the saves in Explorer", L"セーブのフォルダーを開く", L"Abre la carpeta de partidas"}},
    tShortcutD{{L"Cria um atalho para este launcher", L"Creates a shortcut to this launcher", L"ランチャーのショートカットを作成", L"Crea un acceso a este launcher"}},
    tFolderD{{L"Use quando mover os arquivos do disco", L"Use it after moving the disc files", L"ディスクのファイルを移動したとき", L"Úsalo si mueves los archivos del disco"}},
    tLogs{{L"Relatórios", L"Logs", L"ログ", L"Registros"}},
    tLogsD{{L"Abre os registros para investigar problemas", L"Opens the logs used to look into problems", L"問題調査用のログを開く", L"Abre los registros para ver problemas"}},
    tShader{{L"Limpar cache de vídeo", L"Clear video cache", L"映像キャッシュを消去", L"Vaciar caché de vídeo"}},
    tShaderD{{L"Resolve imagem estranha após trocar a placa ou o driver", L"Fixes odd pictures after a new card or driver", L"GPUやドライバー変更後の乱れを解消", L"Arregla la imagen tras cambiar tarjeta o driver"}},
    tShaderOk{{L"Cache de vídeo limpo.", L"Video cache cleared.", L"キャッシュを消去しました。", L"Caché de vídeo vaciada."}},
    tGuide{{L"Leia-me", L"Read me", L"説明書", L"Léeme"}},
    tGuideD{{L"Novidades e instruções desta versão", L"News and instructions for this version", L"このバージョンの説明", L"Novedades e instrucciones"}},
    tCheck{{L"Instalação", L"Installation", L"インストール状況", L"Instalación"}},
    tDisc{{L"Jogo", L"Game", L"ゲーム本体", L"Juego"}},
    tTr{{L"Tradução PT-BR", L"PT-BR translation", L"ポルトガル語訳", L"Traducción PT-BR"}},
    tFaces{{L"Retratos HD", L"HD portraits", L"HD顔グラフィック", L"Retratos HD"}},
    tDone{{L"Backup feito: ", L"Backup saved: ", L"バックアップ完了：", L"Copia guardada: "}},
    tSame{{L"Nada mudou desde o último backup.", L"Nothing changed since the last backup.", L"前回のバックアップから変更はありません。", L"Nada cambió desde la última copia."}},
    tNoSave{{L"Ainda não há saves.", L"There are no saves yet.", L"セーブデータがありません。", L"Todavía no hay partidas."}},
    tNoBackup{{L"Ainda não há backups.", L"There are no backups yet.", L"バックアップがありません。", L"Todavía no hay copias."}},
    tAsk{{L"Trocar os saves atuais por este backup?\nOs atuais são guardados em outro backup antes.\n\n",
          L"Replace the current saves with this backup?\nThe current ones are backed up first.\n\n",
          L"現在のセーブをこのバックアップで置き換えますか？\n現在のセーブは先にバックアップされます。\n\n",
          L"¿Reemplazar las partidas actuales por esta copia?\nLas actuales se guardan antes en otra copia.\n\n"}},
    tRestored{{L"Saves restaurados.", L"Saves restored.", L"セーブを復元しました。", L"Partidas restauradas."}},
    tFail{{L"Não deu certo: ", L"It did not work: ", L"失敗しました：", L"No funcionó: "}},
    tShortcutOk{{L"Atalho criado.", L"Shortcut created.", L"ショートカットを作成しました。", L"Acceso directo creado."}},
    tPick{{L"Escolha a pasta que contém PS3_GAME (com o EBOOT.elf em USRDIR)", L"Choose the folder that contains PS3_GAME (with EBOOT.elf in USRDIR)",
           L"PS3_GAMEのあるフォルダーを選択（USRDIRにEBOOT.elfが必要）", L"Elige la carpeta que contiene PS3_GAME (con EBOOT.elf en USRDIR)"}},
    tNoGame{{L"Não encontrei PS3_GAME\\USRDIR\\EBOOT.elf nessa pasta.", L"PS3_GAME\\USRDIR\\EBOOT.elf is not in that folder.",
             L"そのフォルダーにPS3_GAME\\USRDIR\\EBOOT.elfがありません。", L"No encontré PS3_GAME\\USRDIR\\EBOOT.elf en esa carpeta."}},
    tFolderOk{{L"Pasta do jogo atualizada.", L"Game folder updated.", L"ゲームフォルダーを更新しました。", L"Carpeta del juego actualizada."}},
    tNoExe{{L"Disgaea3Recomp.exe não está ao lado do launcher.", L"Disgaea3Recomp.exe is not next to the launcher.",
            L"Disgaea3Recomp.exeがランチャーと同じ場所にありません。", L"Disgaea3Recomp.exe no está junto al launcher."}};

/* ---- files ------------------------------------------------------------------------------------------------------ */
static fs::path home, data_dir, eboot;                /* launcher folder, dados, EBOOT.elf */
static bool hosted = false;                           /* data_dir is the folder RecompLauncher keeps for this game, not "dados" */
static fs::path shader_dir() { return hosted ? data_dir / L"cache" / L"shaders" : data_dir / L"shaders"; }      /* its save copies leave "cache" out */
static bool in_recomplauncher() { wchar_t v[4]; return GetEnvironmentVariableW(L"RECOMPLAUNCHER", v, 4) != 0; }
static std::map<std::string, std::string> opt;        /* settings.ini */
static std::vector<std::string> opt_order;

static std::string narrow(const std::wstring& w)
{
    if (w.empty()) return {};
    std::string s((size_t)WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), nullptr, 0, nullptr, nullptr), 0);
    WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), &s[0], (int)s.size(), nullptr, nullptr);
    return s;
}
static std::wstring widen(const std::string& s)
{
    if (s.empty()) return {};
    std::wstring w((size_t)MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0), 0);
    MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), &w[0], (int)w.size());
    return w;
}
static std::vector<std::string> read_lines(const fs::path& p)
{
    std::vector<std::string> out; std::ifstream in(p, std::ios::binary); std::string l;
    while (std::getline(in, l)) { while (!l.empty() && (l.back() == '\r' || l.back() == ' ')) l.pop_back(); out.push_back(l); }
    return out;
}
static bool write_lines(const fs::path& p, const std::vector<std::string>& lines)
{
    const fs::path t = fs::path(p).concat(L".tmp");
    { std::ofstream o(t, std::ios::binary | std::ios::trunc); for (auto& l : lines) o << l << "\r\n"; if (!o.flush()) return false; }
    std::error_code ec; fs::rename(t, p, ec); return !ec;
}
static int num(const char* k, int fallback) { auto i = opt.find(k); return i == opt.end() ? fallback : atoi(i->second.c_str()); }
static void load_options()
{
    opt.clear(); opt_order.clear();
    for (auto& l : read_lines(data_dir / L"settings.ini")) {
        const size_t e = l.find('='); if (e == std::string::npos) continue;
        const std::string k = l.substr(0, e); if (!opt.count(k)) opt_order.push_back(k); opt[k] = l.substr(e + 1);
    }
}
static void save_options()
{
    std::error_code ec; fs::create_directories(data_dir, ec);
    std::vector<std::string> out;
    for (auto& k : opt_order) if (opt.count(k)) out.push_back(k + "=" + opt[k]);
    write_lines(data_dir / L"settings.ini", out);
}
static void set_num(const char* k, int v)
{
    if (!opt.count(k) && std::find(opt_order.begin(), opt_order.end(), k) == opt_order.end()) opt_order.push_back(k);
    opt[k] = std::to_string(v);
}

static const char* const kDefaultIni[] = {
    "env.PS3_TITLE=Disgaea 3", "env.D2_GRAPHICS_API=d3d12", "env.D3_MOVIE_SKIP=1", "env.D2_WINDOWS_GRAPHICS_IDLE=1", "env.D2_PRESENT_INTERVAL=1",
    "env.D2_GCM_IMMEDIATE=1", "env.D2_VERTEX_STAGING=1", "env.D2_VP_PACKETS=1", "env.D2_CONSTANT_PACKETS=1", "env.D2_VS_HASH_CACHE=1",
    "env.D2_PALETTE_POINT=1", "env.D2_DEPTH_STENCIL_FIX=1", "env.D2_FP_CONST_CACHE=1", "env.D2_CONSTANT_PAIR=1", "env.D2_CB_ENV_FAST=1", "env.SCREEN_AS_TEX=0"};

/* Disgaea3.ini: only the paths change, everything else the player wrote stays. */
/* pronto.txt: "<source ID>" and what was built: nothing for the European disc (1.00), "300" with its update, "usa" for the American disc and
 * "usa230" with its update. */
static std::string built_kind() { const auto l = read_lines(home / L"preparo" / L"pronto.txt"); const size_t p = l.empty() ? std::string::npos : l[0].find(' '); return p == std::string::npos ? std::string() : l[0].substr(p + 1); }
static bool built_update() { const std::string k = built_kind(); return k == "300" || k == "usa230"; }
/* Saves made with the update do not load in 1.00, so each keeps its own. */
static const wchar_t* hdd() { return built_update() ? L"hdd0-300" : L"hdd0"; }
static bool write_paths()
{
    const fs::path ini = home / L"Disgaea3.ini";
    std::vector<std::string> lines = read_lines(ini);
    if (lines.empty()) for (auto l : kDefaultIni) lines.push_back(l);
    const std::pair<const char*, fs::path> want[] = {
        {"eboot", eboot}, {"cwd", data_dir}, {"env.PS3_HDD0_ROOT", data_dir / hdd()}, {"env.PS3_HDD1_ROOT", data_dir / L"hdd1"},
        {"env.D2_SETTINGS_DIR", data_dir}, {"env.D2_SHADER_CACHE_DIR", shader_dir()}};
    bool changed = !fs::exists(ini);
    for (auto& w : want) {
        const std::string line = std::string(w.first) + "=" + narrow(w.second.wstring()); bool found = false;
        for (auto& l : lines) if (l.rfind(std::string(w.first) + "=", 0) == 0) { found = true; if (l != line) { l = line; changed = true; } }
        if (!found) { lines.push_back(line); changed = true; }
    }
    std::error_code ec;
    for (auto d : {hdd(), L"hdd1", L"logs"}) fs::create_directories(data_dir / d, ec);
    fs::create_directories(shader_dir(), ec);
    return !changed || write_lines(ini, lines);
}
static bool has_translation()
{
    std::error_code ec; for (auto n : {L"ptbr.d3t", L"ptbr300.d3t", L"ptbrusa.d3t", L"ptbrusa230.d3t"}) if (fs::exists(home / L"traducao" / n, ec)) return true;
    return false;
}
static bool find_game(const fs::path& base)
{
    std::error_code ec;
    for (const fs::path& p : {base / L"PS3_GAME" / L"USRDIR" / L"EBOOT.elf", base / L"USRDIR" / L"EBOOT.elf", base / L"EBOOT.elf"})
        if (fs::exists(p, ec) && fs::is_directory(p.parent_path() / L"Data", ec)) { eboot = fs::absolute(p, ec).lexically_normal(); return true; }
    return false;
}
static void heal_saves();
static void load_paths()
{
    std::error_code ec; wchar_t given[MAX_PATH * 2] = L"";
    const DWORD n = GetEnvironmentVariableW(L"RECOMPLAUNCHER_DATA", given, MAX_PATH * 2);
    if (n && n < MAX_PATH * 2) data_dir = fs::path(given).make_preferred();                       /* opened on its own later, a game set up there still finds its saves */
    else data_dir = home / (fs::exists(home / L"recompdata" / L"settings.ini", ec) && !fs::exists(home / L"dados", ec) ? L"recompdata" : L"dados");
    hosted = data_dir != home / L"dados";
    for (auto& l : read_lines(home / L"Disgaea3.ini")) if (l.rfind("eboot=", 0) == 0) eboot = widen(l.substr(6));
    if (eboot.empty() || !fs::exists(eboot, ec)) { eboot.clear(); if (!find_game(home)) find_game(home.parent_path()); }
    if (!eboot.empty()) write_paths();
    heal_saves();
}

/* ---- saves ------------------------------------------------------------------------------------------------------ */
static fs::path saves_dir() { return data_dir / hdd() / L"home" / L"00000001" / L"savedata"; }
static std::vector<fs::path> backups()
{
    std::vector<fs::path> v; std::error_code ec;
    for (auto& e : fs::directory_iterator(data_dir / L"backup", ec))
        if (e.is_directory(ec) && e.path().filename().wstring().rfind(L"saves-", 0) == 0) v.push_back(e.path());
    std::sort(v.rbegin(), v.rend()); return v;
}
static std::map<std::wstring, std::string> tree(const fs::path& root)
{
    std::map<std::wstring, std::string> m; std::error_code ec;
    for (auto& e : fs::recursive_directory_iterator(root, ec)) if (e.is_regular_file(ec)) {
        std::ifstream f(e.path(), std::ios::binary);
        m[fs::relative(e.path(), root, ec).wstring()] = std::string(std::istreambuf_iterator<char>(f), {});
    }
    return m;
}
/* A swap of the saves folder cut in the middle (power, crash) leaves the saves under the temporary name: they come back. */
static void heal_saves()
{
    std::error_code ec; if (fs::exists(saves_dir(), ec)) return;
    for (const wchar_t* n : {L".antigo", L".imp_antigo"}) { const fs::path old = fs::path(saves_dir()).concat(n); if (fs::exists(old, ec)) { fs::rename(old, saves_dir(), ec); if (!ec) return; } }
}
/* 0 saved, 1 nothing to save, 2 same as the newest one, 3 error */
static int backup_saves(std::wstring& text)
{
    heal_saves(); std::error_code ec; const auto now = tree(saves_dir());
    if (now.empty()) return 1;
    const auto old = backups();
    if (!old.empty() && tree(old[0]) == now) return 2;
    SYSTEMTIME t; GetLocalTime(&t); wchar_t n[64];
    swprintf(n, 64, L"saves-%04d%02d%02d-%02d%02d%02d", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond);
    const fs::path to = data_dir / L"backup" / n, part = data_dir / L"backup" / L"incompleto";       /* only a whole copy gets the name of a backup */
    fs::remove_all(part, ec); ec.clear(); fs::create_directories(part, ec);
    if (!ec) fs::copy(saves_dir(), part, fs::copy_options::recursive | fs::copy_options::overwrite_existing, ec);
    const bool whole = !ec && tree(part) == now;
    if (whole) fs::rename(part, to, ec);
    if (!whole || ec) { text = ec ? widen(ec.message()) : to.wstring(); std::error_code e2; fs::remove_all(part, e2); return 3; }
    text = n;
    for (size_t i = 19; i < old.size(); i++) fs::remove_all(old[i], ec);          /* the newest 20 stay */
    return 0;
}
static bool restore_saves(const fs::path& from, std::wstring& text)
{
    if (backup_saves(text) == 3) return false;
    std::error_code ec; const fs::path fresh = fs::path(saves_dir()).concat(L".novo"), old = fs::path(saves_dir()).concat(L".antigo");
    fs::remove_all(fresh, ec); fs::remove_all(old, ec); ec.clear();
    fs::create_directories(fresh.parent_path(), ec);
    fs::copy(from, fresh, fs::copy_options::recursive, ec);
    if (ec || tree(fresh) != tree(from)) { text = widen(ec.message()); return false; }
    if (fs::exists(saves_dir())) { fs::rename(saves_dir(), old, ec); if (ec) { text = widen(ec.message()); return false; } }
    fs::rename(fresh, saves_dir(), ec);
    if (ec) { text = widen(ec.message()); std::error_code e2; fs::rename(old, saves_dir(), e2); return false; }
    fs::remove_all(old, ec); return true;
}
static DWORD run_hidden(std::wstring cmd, const fs::path& cwd = {}, std::string* capture = nullptr)
{
    HANDLE rd = nullptr, wr = nullptr;
    SECURITY_ATTRIBUTES sa{sizeof sa, nullptr, TRUE};
    if (capture) CreatePipe(&rd, &wr, &sa, 0), SetHandleInformation(rd, HANDLE_FLAG_INHERIT, 0);
    STARTUPINFOW si{}; si.cb = sizeof si; si.dwFlags = STARTF_USESHOWWINDOW | (capture ? STARTF_USESTDHANDLES : 0);
    si.wShowWindow = SW_HIDE; si.hStdOutput = wr; si.hStdError = wr;
    PROCESS_INFORMATION pi{};
    if (!CreateProcessW(nullptr, cmd.data(), nullptr, nullptr, capture ? TRUE : FALSE, CREATE_NO_WINDOW, nullptr, cwd.empty() ? nullptr : cwd.c_str(), &si, &pi)) {
        if (rd) CloseHandle(rd); if (wr) CloseHandle(wr); return 1;
    }
    if (wr) CloseHandle(wr);
    if (capture) {
        char buf[4096]; DWORD n = 0;
        while (ReadFile(rd, buf, sizeof buf, &n, nullptr) && n) capture->append(buf, n);
        CloseHandle(rd);
    }
    WaitForSingleObject(pi.hProcess, 120000);
    DWORD code = 1; GetExitCodeProcess(pi.hProcess, &code);
    CloseHandle(pi.hThread); CloseHandle(pi.hProcess);
    return code;
}
static std::wstring ps_quote(const std::wstring& s) { std::wstring o = L"'"; for (wchar_t c : s) { o += c; if (c == L'\'') o += L'\''; } return o + L"'"; }
static bool zip_has_savedata(const fs::path& zip)
{
    std::string out;
    if (run_hidden(L"tar.exe -tf \"" + zip.wstring() + L"\"", {}, &out) != 0) return false;
    std::string low = out; for (char& c : low) c = (char)tolower((unsigned char)c);
    return low.find("savedata.dat") != std::string::npos;
}
static bool has_any_save(const fs::path& dir)
{
    std::error_code ec;
    for (auto& e : fs::recursive_directory_iterator(dir, ec))
        if (e.is_regular_file(ec) && !_wcsicmp(e.path().filename().c_str(), L"SAVEDATA.DAT")) return true;
    return false;
}
static std::vector<fs::path> find_save_slots(const fs::path& root)
{
    std::vector<fs::path> slots; std::error_code ec;
    for (auto& e : fs::recursive_directory_iterator(root, ec)) {
        if (!e.is_regular_file(ec) || _wcsicmp(e.path().filename().c_str(), L"SAVEDATA.DAT")) continue;
        const std::wstring p = e.path().wstring();
        if (p.find(L"__MACOSX") != std::wstring::npos) continue;
        const fs::path dir = e.path().parent_path();
        if (std::find(slots.begin(), slots.end(), dir) == slots.end()) slots.push_back(dir);
    }
    return slots;
}
static bool extract_zip(const fs::path& zip, const fs::path& dst)
{
    std::error_code ec; fs::remove_all(dst, ec); fs::create_directories(dst, ec);
    if (run_hidden(L"tar.exe -xf \"" + zip.wstring() + L"\" -C \"" + dst.wstring() + L"\"") == 0) return true;
    fs::remove_all(dst, ec); fs::create_directories(dst, ec);
    return run_hidden(L"powershell.exe -NoProfile -NonInteractive -Command \"Expand-Archive -LiteralPath " + ps_quote(zip.wstring()) + L" -DestinationPath " + ps_quote(dst.wstring()) + L" -Force\"") == 0;
}
/* The game lists only folders that start with its own number and have a PARAM.SFO. */
static std::wstring sfo_text(const std::string& d, const char* key);
static std::string file_bytes(const fs::path& p);
static bool is_title(const std::wstring& n) { if (n.size() < 9) return false; for (int i = 0; i < 9; i++) if (i < 4 ? !iswalpha(n[i]) : !iswdigit(n[i])) return false; return true; }
/* Folder this save must have here, or nothing when this edition of the game cannot use it. */
static std::wstring slot_name(const fs::path& s, bool root)
{
    std::error_code ec; const std::wstring mine = built_kind().rfind("usa", 0) == 0 ? L"BLUS30181" : L"BLES00452";
    if (!fs::exists(s / L"PARAM.SFO", ec)) return {};
    for (const std::wstring& n : {sfo_text(file_bytes(s / L"PARAM.SFO"), "SAVEDATA_DIRECTORY"), root ? std::wstring() : s.filename().wstring()})
        if (is_title(n)) return n.rfind(mine, 0) == 0 && n.size() < 32 && n.find_first_of(L"/\\:*?\"<>|") == std::wstring::npos ? n : std::wstring();
    return mine + L"_00";
}
/* 0 ok, 1 cancelled, 2 bad zip, 3 no saves in zip, 4 error, 5 none for this edition; left: the ones that stay out */
static int import_saves_zip(const fs::path& zip, HWND parent, int& count, std::wstring& err, std::wstring& left)
{
    count = 0; std::error_code ec;
    const fs::path tmp = fs::temp_directory_path(ec) / (L"d3_ps3_imp_" + std::to_wstring(GetTickCount64()));
    if (!extract_zip(zip, tmp)) { fs::remove_all(tmp, ec); return 2; }
    auto slots = find_save_slots(tmp);
    if (slots.empty()) { fs::remove_all(tmp, ec); return 3; }
    std::vector<std::pair<fs::path, std::wstring>> good; std::set<std::wstring> taken;
    for (const auto& s : slots) {
        std::wstring n = slot_name(s, s == tmp);
        if (n.empty()) { left += (left.empty() ? L"" : L", ") + (s == tmp ? zip.filename() : s.filename()).wstring(); continue; }
        good.push_back({s, n}); taken.insert(n);
    }
    if (good.empty()) { fs::remove_all(tmp, ec); return 5; }
    bool merge = true;
    if (has_any_save(saves_dir())) {
        const int r = MessageBoxW(parent, tImportAsk.get(), L"Disgaea 3", MB_YESNOCANCEL | MB_ICONQUESTION | MB_DEFBUTTON1);
        if (r == IDCANCEL) { fs::remove_all(tmp, ec); return 1; }
        merge = (r == IDYES);
    }
    if (backup_saves(err) == 3) { fs::remove_all(tmp, ec); return 4; }
    const fs::path fresh = fs::path(saves_dir()).concat(L".imp_novo"), old = fs::path(saves_dir()).concat(L".imp_antigo");
    fs::remove_all(fresh, ec); fs::remove_all(old, ec); ec.clear();
    fs::create_directories(fresh, ec);
    if (merge && fs::exists(saves_dir(), ec)) fs::copy(saves_dir(), fresh, fs::copy_options::recursive | fs::copy_options::overwrite_existing, ec);
    if (ec) { err = widen(ec.message()); fs::remove_all(fresh, ec); fs::remove_all(tmp, ec); return 4; }
    std::set<std::wstring> done;
    for (const auto& [s, want] : good) {
        std::wstring name = want;                            /* two saves of the ZIP with the same name: the second gets a free number */
        for (int i = 0; done.count(name) && i < 100; i++) { wchar_t n[16]; swprintf(n, 16, L"%.9ls_%02d", want.c_str(), i); if (!taken.count(n) && !fs::exists(fresh / n, ec)) { name = n; taken.insert(n); } }
        ec.clear(); if (!done.insert(name).second) { left += (left.empty() ? L"" : L", ") + s.filename().wstring(); continue; }
        fs::path to = fresh / name;
        std::error_code e2; fs::remove_all(to, e2); fs::create_directories(to, e2);
        fs::copy(s, to, fs::copy_options::recursive | fs::copy_options::overwrite_existing, ec);
        if (ec) { err = widen(ec.message()); fs::remove_all(fresh, e2); fs::remove_all(tmp, e2); return 4; }
        count++;
    }
    if (fs::exists(saves_dir(), ec)) { fs::rename(saves_dir(), old, ec); if (ec) { err = widen(ec.message()); fs::remove_all(fresh, ec); fs::remove_all(tmp, ec); return 4; } }
    fs::rename(fresh, saves_dir(), ec);
    if (ec) { err = widen(ec.message()); std::error_code e2; fs::rename(old, saves_dir(), e2); fs::remove_all(fresh, e2); fs::remove_all(tmp, e2); return 4; }
    fs::remove_all(old, ec); fs::remove_all(tmp, ec);
    return 0;
}
static bool export_saves_zip(const fs::path& dst, std::wstring& err)
{
    if (!has_any_save(saves_dir())) return false;
    std::error_code ec; const fs::path part = dst.parent_path() / (dst.stem().wstring() + L".incompleto.zip");       /* the ZIP that was there goes only when the new one is ready */
    auto ready = [&] { if (!fs::exists(part, ec) || !zip_has_savedata(part)) return false; fs::rename(part, dst, ec); return !ec; };
    fs::remove(part, ec);
    if (run_hidden(L"tar.exe -a -cf \"" + part.wstring() + L"\" -C \"" + saves_dir().wstring() + L"\" .") == 0 && ready()) return true;
    fs::remove(part, ec);
    const std::wstring cmd = L"powershell.exe -NoProfile -NonInteractive -Command \"Compress-Archive -Path " + ps_quote((saves_dir() / L"*").wstring()) + L" -DestinationPath " + ps_quote(part.wstring()) + L" -Force\"";
    if (run_hidden(cmd) == 0 && ready()) return true;
    fs::remove(part, ec);
    err = dst.filename().wstring(); return false;
}

/* ---- what a save holds: PARAM.SFO (texts the game wrote) and SAVEDATA.DAT ------------------------------------------ */
struct SaveInfo { bool ok = false; std::wstring chapter, playtime, leader, when; uint64_t hl = 0; int level = 0, people = 0; std::unique_ptr<Bitmap> icon; };
static std::string file_bytes(const fs::path& p) { std::ifstream f(p, std::ios::binary); return std::string(std::istreambuf_iterator<char>(f), {}); }
static uint64_t big(const std::string& d, size_t at, int n) { uint64_t v = 0; for (int i = 0; i < n && at + i < d.size(); i++) v = v << 8 | (uint8_t)d[at + i]; return v; }
/* The game writes these texts in UTF-8, or in Shift-JIS with wide letters when the translation is on. */
static std::wstring save_text(const std::string& v)
{
    wchar_t w[1024] = L""; if (!MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, v.c_str(), -1, w, 1024)) MultiByteToWideChar(932, 0, v.c_str(), -1, w, 1024);
    w[1023] = 0; for (wchar_t* c = w; *c; c++) if (*c >= 0xFF01 && *c <= 0xFF5E) *c = (wchar_t)(*c - 0xFEE0); else if (*c == 0x3000) *c = L' ';
    return w;
}
static std::wstring sfo_text(const std::string& d, const char* key)
{
    auto le = [&](size_t a, int n) { uint32_t v = 0; for (int i = 0; i < n && a + i < d.size(); i++) v |= (uint32_t)(uint8_t)d[a + i] << (8 * i); return v; };
    if (d.size() < 20 || d.compare(0, 4, std::string("\0PSF", 4))) return {};
    const uint32_t keys = le(8, 4), data = le(12, 4), n = le(16, 4);
    for (uint32_t i = 0; i < n && i < 64; i++) {
        const size_t e = 20 + i * 16, k = keys + le(e, 2), at = data + le(e + 12, 4), len = le(e + 4, 4);
        if (k < d.size() && !strcmp(d.c_str() + k, key) && at < d.size()) { std::string v = d.substr(at, len); v.resize(strlen(v.c_str())); return save_text(v); }
    }
    return {};
}
static SaveInfo read_save(const fs::path& folder)
{
    SaveInfo s; std::error_code ec; fs::path best; fs::file_time_type newest{};
    for (auto& e : fs::directory_iterator(folder, ec)) { const auto p = e.path() / L"SAVEDATA.DAT"; std::error_code e2;
        if (fs::exists(p, e2)) { const auto t = fs::last_write_time(p, e2); if (best.empty() || t > newest) { best = e.path(); newest = t; } } }
    if (best.empty()) return s;
    const std::string d = file_bytes(best / L"SAVEDATA.DAT"), sfo = file_bytes(best / L"PARAM.SFO");
    if (d.size() < 0xCC8 + 0x24D8) return s;
    s.ok = true; s.hl = big(d, 0x3A0, 8); s.level = (int)big(d, 0xCC8 + 0xAAC, 2);
    { const std::string n(d.c_str() + 0xCC8 + 0x568); wchar_t w[64] = L""; if (n.size() < 40) MultiByteToWideChar(932, 0, n.c_str(), -1, w, 64); s.leader = w; for (auto& c : s.leader) if (c >= 0xFF01 && c <= 0xFF5E) c -= 0xFEE0; else if (c == 0x3000) c = L' '; }
    for (int i = 0; i < 49; i++) { const size_t u = 0xCC8 + (size_t)i * 0x24D8; if (u + 0x24D8 <= d.size() && d[u + 0x24CA]) s.people++; }
    std::wstring sub = sfo_text(sfo, "SUB_TITLE"), det = sfo_text(sfo, "DETAIL");
    auto clock = [](const std::wstring& t) { return t.size() > 8 && t[t.size() - 3] == L':' && t[t.size() - 6] == L':'; };     /* "... 00:09:24" */
    if (!clock(sub) && clock(det)) std::swap(sub, det);
    if (clock(sub)) s.playtime = sub.substr(sub.find_last_of(L' ') + 1);
    s.chapter = det; for (const wchar_t* t : {L" LV ", L" Lv ", L" Nv "}) { const size_t lv = s.chapter.find(t); if (lv != std::wstring::npos) s.chapter.resize(lv); }
    while (!s.chapter.empty() && wcschr(L". 。．", s.chapter.back())) s.chapter.pop_back();
    WIN32_FILE_ATTRIBUTE_DATA a{}; SYSTEMTIME t{}; FILETIME l{};
    if (GetFileAttributesExW((best / L"SAVEDATA.DAT").c_str(), GetFileExInfoStandard, &a) && FileTimeToLocalFileTime(&a.ftLastWriteTime, &l) && FileTimeToSystemTime(&l, &t)) {
        wchar_t b[32]; swprintf(b, 32, L"%02d/%02d/%04d  %02d:%02d", t.wDay, t.wMonth, t.wYear, t.wHour, t.wMinute); s.when = b; }
    /* From memory: GDI+ keeps the file of a bitmap open, and a held icon stopped the game from saving over the slot. */
    { const std::string png = file_bytes(best / L"ICON0.PNG"); IStream* in = png.empty() ? nullptr : SHCreateMemStream((const BYTE*)png.data(), (UINT)png.size());
      if (in) { { Bitmap f(in); if (f.GetLastStatus() == Ok) { auto copy = std::make_unique<Bitmap>((INT)f.GetWidth(), (INT)f.GetHeight(), PixelFormat32bppARGB);
              { Graphics g(copy.get()); g.DrawImage(&f, 0, 0, (INT)f.GetWidth(), (INT)f.GetHeight()); } s.icon = std::move(copy); } } in->Release(); } }
    return s;
}
static std::wstring grouped(uint64_t v) { std::wstring s = std::to_wstring(v); for (int i = (int)s.size() - 3; i > 0; i -= 3) s.insert((size_t)i, 1, lang == EN || lang == JA ? L',' : L'.'); return s; }

/* ---- window ----------------------------------------------------------------------------------------------------- */
constexpr int W = 1080, H = 660, NAV = 236, CX = 268, CW = W - CX - 16;
static HWND wnd; static double S = 1; static int hot = -1, page = 0, listening = -1, scroll = 0; static bool running = false, light = false;
static std::wstring status; static ULONGLONG status_until = 0;
static std::unique_ptr<Image> art, game_icon;
static std::unique_ptr<Bitmap> back, veil;            /* the picture at window size: sharp and blurred */
static SaveInfo now_save; static std::vector<std::pair<fs::path, SaveInfo>> list;
constexpr int kPages = 7; static const int kNav[kPages] = {0, 6, 5, 1, 2, 3, 4};      /* 6 = trophies, 5 = what's new */
static int next_page(int step) { for (int i = 0; i < kPages; i++) if (kNav[i] == page) return kNav[(i + step + kPages) % kPages]; return 0; }
struct Item { int id; RectF r; };
static std::vector<Item> items;
enum { B_PLAY = 1, B_BACKUP, B_SAVES, B_IMPORT, B_EXPORT, B_SHORTCUT, B_FOLDER, B_SHOTS, B_LOGS, B_SHADER, B_GUIDE, B_KEYRESET, B_KEYWASD, B_TR_STRIP, B_TR_FLT = 16, B_LANG = 20, B_LIGHT = 26, B_DARK, B_MIN = 30, B_CLOSE, B_PAGE = 40, B_KEY = 60, B_ROW = 100, B_USE = 200 };
constexpr int kRows = 14, kKeys = 16;
static const int kResH[5] = {720, 900, 1080, 1440, 2160}, kResW[5] = {1280, 1600, 1920, 2560, 3840}, kPct[5] = {50, 75, 100, 150, 200};
static const int kDefaultKeys[kKeys] = {VK_UP, VK_DOWN, VK_LEFT, VK_RIGHT, 'Z', 'X', 'A', 'S', 'Q', 'W', '1', '2', VK_RETURN, VK_TAB, VK_F12, VK_SPACE};
static const int kWasdKeys[kKeys] = {'W', 'S', 'A', 'D', VK_SPACE, 'X', 'F', 'R', 'Q', 'E', 'C', 'V', VK_RETURN, VK_TAB, VK_F12, VK_CONTROL};

static void repaint() { InvalidateRect(wnd, nullptr, FALSE); }
static void say(const std::wstring& s) { status = s; status_until = GetTickCount64() + 6000; repaint(); }
#include "novidades.inc"
static void refresh_saves()
{
    now_save = read_save(saves_dir()); list.clear();
    for (auto& b : backups()) list.emplace_back(b, read_save(b));
    scroll = std::clamp(scroll, 0, std::max(0, (int)list.size() - 5));
}

static const int kFilters[4][3] = {{0, 0, 0}, {1, 0, 0}, {3, 0, 0}, {2, 2, 1}};       /* scanlines, crtmask, vignette */
static int filter_index()
{
    for (int i = 0; i < 4; i++) if (num("scanlines", 0) == kFilters[i][0] && num("crtmask", 0) == kFilters[i][1] && num("vignette", 0) == kFilters[i][2]) return i;
    return 4;
}
static const int kPresets[3][3] = {{75, 1, 1}, {100, 0, 1}, {200, 0, 1}};              /* d3_scale, d3_fsr, hd */
static int preset_index()
{
    for (int i = 0; i < 3; i++) if (num("d3_scale", 100) == kPresets[i][0] && num("d3_fsr", 0) == kPresets[i][1] && num("hd", 1) == kPresets[i][2]) return i;
    return 3;
}
/* What the game picks by itself while nothing is chosen: the language of Windows. */
static int game_language() { return 1; }     /* English until the player picks Portuguese */
static const int kOrder[kRows] = {0, 1, 2, 3, 10, 4, 5, 6, 7, 12, 8, 13, 9, 11};
static void row_text(int i, std::wstring& name, std::wstring& value)
{
    wchar_t b[64];
    switch (i) {
    case 0: { name = tPreset.get(); const T4* p[4] = {&tP1, &tP2, &tP3, &tP4}; value = p[preset_index()]->get(); break; }
    case 1: name = tGameLang.get(); value = num("lang", game_language()) ? L"English" : L"Português"; break;
    case 2: name = tScreen.get(); value = num("fullscreen", 0) ? tFull.get() : tWindow.get(); break;
    case 3: { name = tRes.get(); const int o = num("d3_out", -1); if (o < 0 || o > 4) value = tAuto.get(); else { swprintf(b, 64, L"%d × %d", num("wide", 0) == 2 ? kResH[o] * 64 / 27 / 2 * 2 : num("wide", 0) == 3 ? kResH[o] * 32 / 9 : kResW[o], kResH[o]); value = b; } break; }
    case 4: name = tInner.get(); swprintf(b, 64, L"%d%%", num("d3_scale", 100)); value = b; break;
    case 5: name = tUp.get(); value = num("d3_fsr", 0) ? L"AMD FSR 1.0" : L"Bilinear"; break;
    case 6: { name = tSprites.get(); const int h = num("hd", 1); value = h == 1 ? L"HD" : h == 2 ? tPixel.get() : L"Original"; break; }
    case 7: { name = tFilter.get(); const T4* f[5] = {&tNone, &tSoft, &tScan, &tCrt, &tCustom}; value = f[filter_index()]->get(); break; }
    case 8: { name = tIcons.get(); const int k = num("icons", 0); value = k == 1 ? L"PlayStation" : k == 2 ? L"Xbox" : k == 3 ? tKeyIcons.get() : tAutoIcons.get(); break; }
    case 13: name = tMouse.get(); value = num("mouse", 1) ? tOn.get() : tOff.get(); break;
    case 9: name = tVsync.get(); { const int k = num("vsync", 0); value = k == 2 ? L"G-Sync / FreeSync" : k ? tOn.get() : tOff.get(); } break;
    case 10: { name = tShape.get(); const int k = num("wide", 0); value = k == 1 ? L"16:9" : k == 2 ? L"21:9" : k == 3 ? L"32:9" : tAuto.get(); break; }
    case 12: { name = tSmooth.get(); const int k = num("interp", 1); if (k == 0) value = tOff.get(); else if (k == 1) value = tAuto.get(); else { swprintf(b, 64, L"%d fps", k); value = b; } break; }
    default: name = tFps.get(); value = num("showfps", 0) == 2 ? tDetail.get() : num("showfps", 0) ? tOn.get() : tOff.get(); break;
    }
}
static void row_change(int i, int d)
{
    if (running) return;                                     /* the game owns settings.ini while it runs */
    load_options();
    switch (i) {
    case 0: { const int n = preset_index(), k = n > 2 ? 1 : (n + d + 3) % 3; set_num("d3_scale", kPresets[k][0]); set_num("d3_fsr", kPresets[k][1]); set_num("hd", kPresets[k][2]); break; }
    case 1: set_num("lang", num("lang", game_language()) ? 0 : 1); break;
    case 2: set_num("fullscreen", !num("fullscreen", 0)); break;
    case 3: { int o = num("d3_out", -1); if (o > 4) o = -1; o = (o + 1 + d + 6) % 6 - 1; if (o < 0) opt.erase("d3_out"); else set_num("d3_out", o); break; }
    case 4: { int k = 0; for (int j = 0; j < 5; j++) if (kPct[j] <= num("d3_scale", 100)) k = j;
              const int n = num("d3_fsr", 0) ? 3 : 5; set_num("d3_scale", kPct[(std::min(k, n - 1) + d + n) % n]); break; }
    case 5: set_num("d3_fsr", !num("d3_fsr", 0)); if (num("d3_fsr", 0) && num("d3_scale", 100) > 100) set_num("d3_scale", 100); break;
    case 6: { static const int order[3] = {1, 2, 0}; int k = 0; for (int j = 0; j < 3; j++) if (order[j] == num("hd", 1)) k = j; set_num("hd", order[(k + d + 3) % 3]); break; }
    case 7: { const int n = filter_index(), k = n > 3 ? (d > 0 ? 0 : 3) : (n + d + 4) % 4;
              set_num("scanlines", kFilters[k][0]); set_num("crtmask", kFilters[k][1]); set_num("vignette", kFilters[k][2]); break; }
    case 8: set_num("icons", (num("icons", 0) + d + 4) % 4); break;
    case 13: set_num("mouse", !num("mouse", 1)); break;
    case 9: set_num("vsync", (num("vsync", 0) + 3 + d) % 3); break;
    case 10: set_num("wide", (num("wide", 0) + d + 4) % 4); break;
    case 12: { static const int rate[6] = {0, 1, 120, 144, 180, 240}; int k = 1; for (int j = 0; j < 6; j++) if (rate[j] == num("interp", 1)) k = j; set_num("interp", rate[(k + d + 6) % 6]); break; }
    default: set_num("showfps", (num("showfps", 0) + d + 3) % 3); break;
    }
    save_options(); repaint();
}

/* ---- keyboard page */
static int key_of(int i) { char k[8]; snprintf(k, sizeof k, "key%d", i); return num(k, kDefaultKeys[i]); }
static void put_key(int i, int vk) { char k[8]; snprintf(k, sizeof k, "key%d", i); set_num(k, vk); }
static std::wstring key_name(int vk)
{
    switch (vk) { case VK_UP: return L"↑"; case VK_DOWN: return L"↓"; case VK_LEFT: return L"←"; case VK_RIGHT: return L"→"; case VK_RETURN: return L"Enter"; case VK_TAB: return L"Tab"; case VK_BACK: return L"Backspace"; case VK_SHIFT: return L"Shift"; case VK_CONTROL: return L"Ctrl"; case VK_MENU: return L"Alt"; case VK_SNAPSHOT: return L"Print Screen"; case VK_SPACE: return lang == PT ? L"Espaço" : lang == ES ? L"Espacio" : L"Space"; }
    if ((vk >= '0' && vk <= '9') || (vk >= 'A' && vk <= 'Z')) return std::wstring(1, (wchar_t)vk);
    if (vk >= VK_F1 && vk <= VK_F12) return L"F" + std::to_wstring(vk - VK_F1 + 1);
    if (vk >= VK_NUMPAD0 && vk <= VK_NUMPAD9) return L"Num " + std::to_wstring(vk - VK_NUMPAD0);
    wchar_t n[48] = L""; LONG sc = (LONG)MapVirtualKeyW((UINT)vk, MAPVK_VK_TO_VSC) << 16; if (vk >= VK_PRIOR && vk <= VK_DELETE) sc |= 1 << 24;
    return GetKeyNameTextW(sc, n, 48) > 0 ? n : L"#" + std::to_wstring(vk);
}
static const T4 kButton[kKeys] = {
    {{L"Cima", L"Up", L"上", L"Arriba"}}, {{L"Baixo", L"Down", L"下", L"Abajo"}}, {{L"Esquerda", L"Left", L"左", L"Izquierda"}}, {{L"Direita", L"Right", L"右", L"Derecha"}},
    {{L"Cruz: confirmar", L"Cross: confirm", L"× 決定", L"Cruz: confirmar"}}, {{L"Círculo: voltar", L"Circle: back", L"○ 戻る", L"Círculo: volver"}},
    {{L"Quadrado", L"Square", L"□", L"Cuadrado"}}, {{L"Triângulo: menu, pular", L"Triangle: menu, skip", L"△ メニュー", L"Triángulo: menú, saltar"}},
    {{L"L1", L"L1", L"L1", L"L1"}}, {{L"R1", L"R1", L"R1", L"R1"}}, {{L"L2", L"L2", L"L2", L"L2"}}, {{L"R2", L"R2", L"R2", L"R2"}},
    {{L"Start", L"Start", L"スタート", L"Start"}}, {{L"Select", L"Select", L"セレクト", L"Select"}},
    {{L"Captura de tela", L"Screenshot", L"スクリーンショット", L"Captura"}}, {{L"Acelerar (segurar)", L"Speed up (hold)", L"早送り（長押し）", L"Acelerar (mantener)"}}};
static void take_key(int vk)
{
    const int i = listening; listening = -1;
    if (vk != VK_ESCAPE && vk > 0 && vk < 255 && vk != VK_F1 && vk != VK_F10 && vk != VK_F11 && vk != VK_LWIN && vk != VK_RWIN && vk != VK_APPS && !running) {
        load_options(); const int old = key_of(i);
        for (int j = 0; j < kKeys; j++) if (j != i && key_of(j) == vk) put_key(j, old);          /* two buttons never share a key: they swap */
        put_key(i, vk); save_options();
    }
    repaint();
}

/* ---- drawing: gothic obsidian, brushed silver, antique gold & crimson (Disgaea D2 style) over the picture */
static Color ink() { return light ? Color(255, 34, 24, 52) : Color(255, 242, 238, 228); }
static Color ink2() { return light ? Color(255, 88, 74, 112) : Color(255, 197, 204, 217); }
static Color accent() { return light ? Color(255, 168, 34, 54) : Color(255, 240, 195, 94); }
static void text(Graphics& g, const std::wstring& s, RectF r, float size, Color c, StringAlignment al = StringAlignmentNear, int style = FontStyleBold, bool wrap = false)
{
    if (s.empty()) return;
    static const wchar_t* const names[2][5] = {{L"Segoe UI", L"Tahoma", L"Arial", nullptr, nullptr}, {L"Yu Gothic UI", L"Meiryo UI", L"MS UI Gothic", L"Noto Sans CJK JP", nullptr}};
    std::unique_ptr<FontFamily> fam; bool ja = lang == JA; for (wchar_t ch : s) ja |= ch >= 0x3000;
    for (int i = 0; i < 5 && names[ja][i]; i++) { fam = std::make_unique<FontFamily>(names[ja][i]); if (fam->IsAvailable() && fam->IsStyleAvailable(style)) break; fam.reset(); }
    Font f(fam ? fam.get() : FontFamily::GenericSansSerif(), size, style, UnitPixel);
    StringFormat sf(wrap ? 0 : StringFormatFlagsNoWrap); sf.SetAlignment(al); sf.SetLineAlignment(StringAlignmentCenter); sf.SetTrimming(StringTrimmingEllipsisCharacter);
    if (!light || c.GetR() > 200) { SolidBrush sh(Color((BYTE)(c.GetA() * 90 / 255), 0, 0, 0)); RectF o(r.X, r.Y + 1, r.Width, r.Height); g.DrawString(s.c_str(), -1, &f, o, &sf, &sh); }
    SolidBrush b(c); g.DrawString(s.c_str(), -1, &f, r, &sf, &b);
}
static void make_back()
{
    const int w = (int)(W * S), h = (int)(H * S);
    d2glass::Backdrop d; d.sharp = std::make_unique<Bitmap>(w, h, PixelFormat32bppRGB);
    { Graphics g(d.sharp.get()); LinearGradientBrush bg(Point(0, 0), Point(w, h), Color(255, 20, 24, 36), Color(255, 10, 12, 18)); g.FillRectangle(&bg, 0, 0, w, h);
      g.SetInterpolationMode(InterpolationModeHighQualityBicubic); g.SetPixelOffsetMode(PixelOffsetModeHalf);
      if (art) {       /* home.jpg fades to this color on its left and at the bottom; half its size keeps Mao right of the news */
        SolidBrush dark(Color(255, 6, 6, 10)); g.FillRectangle(&dark, 0, 0, w, h);
        const float aw = (float)art->GetWidth(), ah = (float)art->GetHeight(), k = (float)S / 2; ImageAttributes ia; ia.SetWrapMode(WrapModeTileFlipXY);
        g.DrawImage(art.get(), RectF(w - aw * k, 0, aw * k, ah * k), 0, 0, aw, ah, UnitPixel, &ia); } }
    d.soften(); back = std::move(d.sharp); veil = std::make_unique<Bitmap>(w, h, PixelFormat32bppRGB);
    Graphics g(veil.get()); g.SetInterpolationMode(InterpolationModeHighQualityBicubic); g.SetPixelOffsetMode(PixelOffsetModeHalf);
    ImageAttributes ia; ia.SetWrapMode(WrapModeTileFlipXY); g.DrawImage(d.blur.get(), Rect(0, 0, w, h), 0, 0, (INT)d.blur->GetWidth(), (INT)d.blur->GetHeight(), UnitPixel, &ia);
}
static void gold_diamonds(Graphics& g, RectF r)
{
    SolidBrush db(Color(210, 217, 166, 72));
    const float d = 2.8f, ins = 10.f;
    PointF pts[4][4] = {
        {{r.X + ins, r.Y + ins - d}, {r.X + ins + d, r.Y + ins}, {r.X + ins, r.Y + ins + d}, {r.X + ins - d, r.Y + ins}},
        {{r.X + r.Width - ins, r.Y + ins - d}, {r.X + r.Width - ins + d, r.Y + ins}, {r.X + r.Width - ins, r.Y + ins + d}, {r.X + r.Width - ins - d, r.Y + ins}},
        {{r.X + ins, r.Y + r.Height - ins - d}, {r.X + ins + d, r.Y + r.Height - ins}, {r.X + ins, r.Y + r.Height - ins + d}, {r.X + ins - d, r.Y + r.Height - ins}},
        {{r.X + r.Width - ins, r.Y + r.Height - ins - d}, {r.X + r.Width - ins + d, r.Y + r.Height - ins}, {r.X + r.Width - ins, r.Y + r.Height - ins + d}, {r.X + r.Width - ins - d, r.Y + r.Height - ins}}
    };
    for (int i = 0; i < 4; i++) g.FillPolygon(&db, pts[i], 4);
}
static void pane(Graphics& g, RectF r, float radius)
{
    GraphicsPath p; d2glass::shape(p, r, radius);
    for (int i = 4; i > 0; i--) { GraphicsPath o; d2glass::shape(o, RectF(r.X - i, r.Y - i + 3, r.Width + 2 * i, r.Height + 2 * i), radius + i); SolidBrush b(Color(16, 0, 0, 0)); g.FillPath(&b, &o); }
    if (light) d2glass::round(g, r, radius, Color(215, 250, 248, 244), Color(200, 234, 230, 224));
    else d2glass::round(g, r, radius, Color(224, 16, 20, 30), Color(238, 10, 12, 18));
    d2glass::edge(g, r, radius, light ? Color(180, 130, 110, 90) : Color(210, 96, 104, 122), light ? Color(120, 90, 70, 60) : Color(160, 62, 69, 84), 1.3f);
    if (!light) gold_diamonds(g, r);
}
static void soft_box(Graphics& g, RectF r, float a, bool lit)
{
    if (light) { d2glass::round(g, r, a, lit ? Color(255, 255, 255, 255) : Color(145, 255, 255, 255), lit ? Color(240, 244, 232, 234) : Color(110, 245, 242, 238)); d2glass::edge(g, r, a, lit ? Color(210, 200, 50, 70) : Color(80, 100, 90, 100), lit ? Color(170, 163, 38, 56) : Color(50, 90, 80, 90), lit ? 1.4f : 1.0f); }
    else { d2glass::round(g, r, a, lit ? Color(255, 42, 46, 62) : Color(210, 26, 30, 42), lit ? Color(255, 26, 29, 40) : Color(215, 16, 18, 26)); d2glass::edge(g, r, a, lit ? Color(240, 217, 166, 72) : Color(160, 62, 69, 84), lit ? Color(200, 200, 50, 70) : Color(120, 44, 50, 62), lit ? 1.5f : 1.0f); }
}
static bool add(int id, RectF r) { items.push_back({id, r}); return hot == id; }
static void pill(Graphics& g, int id, RectF r, const std::wstring& s, float size, bool primary, bool enabled = true)
{
    const bool h = add(id, r) && enabled; const float a = std::min(12.f, r.Height / 2);
    if (primary) { d2glass::round(g, r, a, enabled ? (h ? Color(255, 224, 62, 84) : Color(255, 200, 50, 70)) : Color(170, 84, 54, 62), enabled ? (h ? Color(255, 148, 28, 46) : Color(255, 124, 24, 40)) : Color(170, 50, 32, 38));
                   d2glass::edge(g, r, a, enabled ? (h ? Color(255, 245, 212, 122) : Color(220, 217, 166, 72)) : Color(90, 120, 100, 105), Color(160, 95, 19, 32), h ? 1.8f : 1.3f); text(g, s, r, size, Color(enabled ? 255 : 170, 255, 248, 236), StringAlignmentCenter); }
    else { soft_box(g, r, a, h); text(g, s, r, size, enabled ? (h ? accent() : ink()) : Color(120, 140, 146, 160), StringAlignmentCenter); }
}
static void nav_icon(Graphics& g, int i, float x, float y, Color c)
{
    Pen p(c, 1.9f); p.SetStartCap(LineCapRound); p.SetEndCap(LineCapRound); p.SetLineJoin(LineJoinRound); SolidBrush b(c);
    switch (i) {
    case 0: { PointF q[] = {{x, y + 9}, {x + 9, y + 1}, {x + 18, y + 9}}; g.DrawLines(&p, q, 3); PointF w[] = {{x + 3, y + 8}, {x + 3, y + 17}, {x + 15, y + 17}, {x + 15, y + 8}}; g.DrawLines(&p, w, 4); break; }
    case 1: { GraphicsPath s; d2glass::shape(s, RectF(x, y + 2, 18, 12), 2.5f); g.DrawPath(&p, &s); g.DrawLine(&p, x + 5, y + 17.5f, x + 13, y + 17.5f); break; }
    case 2: { GraphicsPath s; d2glass::shape(s, RectF(x - 1, y + 4, 20, 11), 5.5f); g.DrawPath(&p, &s); g.DrawLine(&p, x + 3, y + 9.5f, x + 7, y + 9.5f); g.DrawLine(&p, x + 5, y + 7.5f, x + 5, y + 11.5f); g.FillEllipse(&b, x + 11.f, y + 9.5f, 2.6f, 2.6f); g.FillEllipse(&b, x + 14.f, y + 7.f, 2.6f, 2.6f); break; }
    case 3: { PointF q[] = {{x + 1, y + 1}, {x + 13, y + 1}, {x + 17, y + 5}, {x + 17, y + 17}, {x + 1, y + 17}}; g.DrawPolygon(&p, q, 5); g.DrawRectangle(&p, x + 5, y + 10, 8.f, 7.f); g.DrawLine(&p, x + 6, y + 1, x + 6, y + 5); g.DrawLine(&p, x + 6, y + 5, x + 11, y + 5); break; }
    case 5: { PointF q[] = {{x + 1, y + 6}, {x + 6, y + 6}, {x + 14, y + 1}, {x + 14, y + 17}, {x + 6, y + 12}, {x + 1, y + 12}}; g.DrawPolygon(&p, q, 6); g.DrawLine(&p, x + 17.5f, y + 7.f, x + 17.5f, y + 11.f); break; }
    case 6: { PointF q[] = {{x + 3, y + 2}, {x + 15, y + 2}, {x + 13, y + 10}, {x + 5, y + 10}}; g.DrawPolygon(&p, q, 4); g.DrawLine(&p, x + 9, y + 10, x + 9, y + 15); g.DrawLine(&p, x + 4.5f, y + 16, x + 13.5f, y + 16); break; }
    default: for (int k = 0; k < 4; k++) { GraphicsPath s; d2glass::shape(s, RectF(x + (k & 1) * 10.f, y + (k >> 1) * 10.f, 7.5f, 7.5f), 2); g.DrawPath(&p, &s); }
    }
}
static void save_card(Graphics& g, const SaveInfo& s, float x, float y, float w, const std::wstring& title)
{
    text(g, title, RectF(x, y, w, 20), 13, accent());
    if (!s.ok) { text(g, tFirst.get(), RectF(x, y + 22, w, 30), 17, ink()); return; }
    float tx = x;
    if (s.icon) { const float iw = 118, ih = iw * s.icon->GetHeight() / s.icon->GetWidth(); GraphicsPath p; d2glass::shape(p, RectF(x, y + 26, iw, ih), 8); Region k; g.GetClip(&k); g.SetClip(&p, CombineModeIntersect);
        g.DrawImage(s.icon.get(), RectF(x, y + 26, iw, ih), 0, 0, (REAL)s.icon->GetWidth(), (REAL)s.icon->GetHeight(), UnitPixel); g.SetClip(&k); d2glass::edge(g, RectF(x, y + 26, iw, ih), 8, Color(150, 255, 255, 255), Color(60, 255, 255, 255), 1); tx += iw + 16; }
    const float r = w - (tx - x);
    text(g, s.chapter, RectF(tx, y + 24, r, 24), 17, ink());
    text(g, s.leader + L"  Lv " + std::to_wstring(s.level) + (s.people ? L"   •   " + std::to_wstring(s.people) + L" " + tParty.get() : std::wstring()), RectF(tx, y + 48, r, 21), 14, ink2(), StringAlignmentNear, FontStyleRegular);
    text(g, grouped(s.hl) + L" HL   •   " + s.playtime + L"   •   " + s.when, RectF(tx, y + 69, r, 21), 14, ink2(), StringAlignmentNear, FontStyleRegular);
}
static std::wstring stamp_text(const std::wstring& n)              /* saves-YYYYMMDD-HHMMSS */
{ return n.size() == 21 ? n.substr(12, 2) + L"/" + n.substr(10, 2) + L"/" + n.substr(6, 4) + L"  " + n.substr(15, 2) + L":" + n.substr(17, 2) : n; }

static void pick_folder();
static void load_art();
#include "controle.inc"
#include "preparo.inc"
#include "home_novidades.inc"
#include "trofeus_launcher.inc"
static void paint(Graphics& g)
{
    items.clear(); if (!back) make_back();
    const int pw = (int)(W * S), ph = (int)(H * S);
    g.ResetTransform(); g.DrawImage(page ? veil.get() : back.get(), Rect(0, 0, pw, ph), 0, 0, pw, ph, UnitPixel); g.ScaleTransform((REAL)S, (REAL)S);
    g.SetSmoothingMode(SmoothingModeAntiAlias); g.SetInterpolationMode(InterpolationModeHighQualityBicubic); g.SetPixelOffsetMode(PixelOffsetModeHalf); g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
    if (page) { SolidBrush b(light ? Color(85, 245, 242, 238) : Color(120, 10, 12, 18)); g.FillRectangle(&b, 0, 0, W, H); }

    /* obsidian sidebar (D2 style) */
    pane(g, RectF(16, 16, NAV, H - 32), 16);
    { LinearGradientBrush div(PointF((REAL)(16 + NAV), 32.f), PointF((REAL)(16 + NAV), (REAL)(H - 32)), Color(0, 217, 166, 72), Color(200, 200, 50, 70));
      Pen dp(&div, 1.8f); g.DrawLine(&dp, (REAL)(16 + NAV), 36.f, (REAL)(16 + NAV), (REAL)(H - 36)); }
    if (game_icon) {
        const float iw = 54.f, ih = iw * game_icon->GetHeight() / std::max(1u, game_icon->GetWidth());
        GraphicsPath ip; d2glass::shape(ip, RectF(28, 28, iw, ih), 8);
        Region k; g.GetClip(&k); g.SetClip(&ip, CombineModeIntersect);
        g.DrawImage(game_icon.get(), RectF(28, 28, iw, ih), 0, 0, (REAL)game_icon->GetWidth(), (REAL)game_icon->GetHeight(), UnitPixel);
        g.SetClip(&k); d2glass::edge(g, RectF(28, 28, iw, ih), 8, Color(230, 217, 166, 72), Color(140, 200, 50, 70), 1.4f);
        text(g, L"DISGAEA 3", RectF(90, 28, NAV - 102, 28), 22, ink());
        text(g, L"Absence of Justice", RectF(90, 53, NAV - 102, 18), 11.5f, accent(), StringAlignmentNear, FontStyleRegular);
    } else {
        text(g, L"DISGAEA 3", RectF(34, 28, NAV - 36, 36), 28, ink());
        text(g, L"Absence of Justice", RectF(36, 62, NAV - 36, 20), 13, accent(), StringAlignmentNear, FontStyleRegular);
    }
    const T4* nav[kPages] = {&tHome, &tVideo, &tKeys, &tSavesTab, &tExtras, &tNews, &tTrophies};
    for (int k = 0; k < kPages; k++) { const int i = kNav[k]; RectF r(28, 96 + k * 42.0f, NAV - 24, 37); const bool h = add(B_PAGE + i, r);
        if (page == i) { d2glass::round(g, r, 9, Color(255, 163, 38, 56), Color(255, 95, 19, 32)); d2glass::edge(g, r, 9, Color(h ? 255 : 210, 217, 166, 72), Color(160, 200, 50, 70), h ? 1.6f : 1.1f); }
        else if (h) soft_box(g, r, 9, true);
        const Color c = page == i ? Color(255, 255, 248, 236) : h ? accent() : ink2(); nav_icon(g, i, 42, r.Y + 9, c); text(g, nav[i]->get(), RectF(72, r.Y, NAV - 78, r.Height), 15, c);
        if (i == 5 && (update_ready() || news_unseen())) { SolidBrush dot(Color(255, 240, 195, 94)); Pen rim(Color(255, 10, 12, 18), 1.4f); g.FillEllipse(&dot, r.X + r.Width - 22, r.Y + 13, 10.f, 10.f); g.DrawEllipse(&rim, r.X + r.Width - 22, r.Y + 13, 10.f, 10.f); } }
    for (int i = 0; i < 4; i++) { RectF r(28 + (i & 1) * 108.0f, H - 172 + (i >> 1) * 38.0f, 104, 32); const bool h = add(B_LANG + i, r);
        if (i == lang) { d2glass::round(g, r, 8, Color(255, 163, 38, 56), Color(255, 95, 19, 32)); d2glass::edge(g, r, 8, Color(210, 217, 166, 72), Color(140, 200, 50, 70), 1.1f); }
        else soft_box(g, r, 8, h); text(g, kLangName[i], r, 13, i == lang ? Color(255, 255, 248, 236) : ink2(), StringAlignmentCenter); }
    for (int i = 0; i < 2; i++) { RectF r(28 + i * 108.0f, H - 90.0f, 104, 32); const bool h = add(i ? B_DARK : B_LIGHT, r), on = (i == 0) == light;
        if (on) soft_box(g, r, 8, true); else if (h) soft_box(g, r, 8, false); text(g, (i ? tDark : tLight).get(), r, 13, on ? accent() : ink2(), StringAlignmentCenter); }
    text(g, L"PC  •  v" D3_PORT_VERSION, RectF(28, H - 52, NAV - 24, 20), 12, ink2(), StringAlignmentCenter, FontStyleRegular);

    /* window buttons */
    { RectF r(W - 92, 18, 76, 34); pane(g, r, 17); bool h = add(B_MIN, RectF(W - 88, 20, 34, 30)); Pen p(h ? accent() : ink(), 2); g.DrawLine(&p, W - 77.f, 37.f, W - 65.f, 37.f);
      h = add(B_CLOSE, RectF(W - 52, 20, 34, 30)); Pen q(h ? accent() : ink(), 2); g.DrawLine(&q, W - 41.f, 29.f, W - 29.f, 41.f); g.DrawLine(&q, W - 29.f, 29.f, W - 41.f, 41.f); }

    const bool note = GetTickCount64() < status_until;
    if (page == 0) {
        if (!eboot.empty()) {
            const std::wstring ed = american() ? (built_update() ? L"US  •  v2.30" : L"US  •  v1.00") : (built_update() ? L"EU  •  v3.00" : L"EU  •  v1.00");
            RectF eb(CX, 22, 126, 26); d2glass::round(g, eb, 8, Color(210, 10, 12, 18), Color(230, 16, 20, 30));
            d2glass::edge(g, eb, 8, Color(210, 217, 166, 72), Color(130, 200, 50, 70), 1.1f);
            text(g, ed, eb, 11.5f, Color(255, 240, 195, 94), StringAlignmentCenter);
        }
        if (game_outdated() && !prep.on) pill(g, B_PREP, RectF(W - 16 - 380, H - 176 - 54, 380, 42), update_label(), 15, true, !running);
        else if (update_ready()) pill(g, B_BANNER, RectF(W - 16 - 380, H - 176 - 54, 380, 42), tNewer.get() + release.tag, 15, true);
        paint_home_news(g);
        if (!prep.on && !need_prepare()) paint_trophy_strip(g, CX, H - 176 - 62);
        pane(g, RectF(CX, H - 176, CW, 160), 16);
        const bool building = paint_prepare(g); if (need_prepare() && !prep.on) paint_hd_choice(g);
        if (!building) save_card(g, now_save, CX + 22, H - 160, CW - 300, now_save.ok ? tContinue.get() : L"Disgaea 3");
        if (!building) pill(g, B_PLAY, RectF(W - 16 - 22 - 236, H - 146, 236, 66), running ? tRunning.get() : tPlay.get(), 25, true, !running && !eboot.empty());
        text(g, note ? status : eboot.empty() && !need_prepare() ? tPick.get() : eboot.empty() && iso.empty() ? tPrepDrop.get() : tHint.get(), RectF(CX + 22, H - 54, CW - 44, 30), 14, note || eboot.empty() ? accent() : ink2(), StringAlignmentNear, FontStyleRegular);
        if (!note && !eboot.empty()) pad_legend(g, W - 34.f, H - 39.f);
        return;
    }
    text(g, nav[page]->get(), RectF(CX + 6, 18, 500, 40), 28, light ? ink() : Color(255, 242, 238, 228));
    const RectF body(CX, 66, CW, H - 66 - 16); pane(g, body, 16);
    float bottom = H - 16 - 42; text(g, note ? status : tHint.get(), RectF(CX + 22, bottom, CW - 44, 34), 14, note ? accent() : ink2(), StringAlignmentNear, FontStyleRegular);
    if (!note) pad_legend(g, W - 34.f, bottom + 17);

    if (page == 6) { paint_trophies_page(g); return; }

    if (page == 1) for (int i = 0; i < kRows; i++) {
        RectF r(CX + 12, 74 + i * 37.4f, CW - 24, 35); const bool h = add(B_ROW + i, r); std::wstring n, v; row_text(kOrder[i], n, v);
        soft_box(g, r, 12, h && !running);
        text(g, n, RectF(r.X + 18, r.Y, 340, r.Height), 16, running ? ink2() : ink());
        text(g, v, RectF(r.X + r.Width - 340, r.Y, 280, r.Height), 16, running ? ink2() : accent(), StringAlignmentCenter);
        const float my = r.Y + r.Height / 2; d2glass::chevron(g, r.X + r.Width - 350, my, 1.1f, -1, ink2()); d2glass::chevron(g, r.X + r.Width - 48, my, 1.1f, 1, ink2());
    }
    else if (page == 2) {
        text(g, tKeyHead.get(), RectF(CX + 22, 74, CW - 44, 34), 14, ink2(), StringAlignmentNear, FontStyleRegular);
        const float w = (CW - 24 - 10) / 2;
        for (int i = 0; i < kKeys; i++) { RectF r(CX + 12 + (i / 8) * (w + 10), 112 + (i % 8) * 52.0f, w, 46); const bool h = add(B_KEY + i, r);
            soft_box(g, r, 12, h || listening == i); text(g, kButton[i].get(), RectF(r.X + 16, r.Y, 190, r.Height), 15, ink());
            if (i >= 4 && i < 14) { const int brand = pad_brand() ? pad_brand() : num("icons", 0) == 1 ? 1 : 2; const float gw = i < 8 ? 23.f : i < 12 ? 32.f : brand == 1 && i == 12 ? 58.f : 46.f; pad_glyph(g, i - 4, brand, r.X + 229 - gw / 2, r.Y + r.Height / 2); }
            text(g, listening == i ? tPress.get() : key_name(key_of(i)), RectF(r.X + 250, r.Y, w - 262, r.Height), 15, accent(), StringAlignmentCenter); }
        pill(g, B_KEYRESET, RectF(CX + CW - 12 - 200, 536, 200, 38), tReset.get(), 14, false, !running);
        pill(g, B_KEYWASD, RectF(CX + CW - 12 - 200 - 10 - 220, 536, 220, 38), tWasd.get(), 14, false, !running);
    }
    else if (page == 3) {
        save_card(g, now_save, CX + 22, 82, CW - 300, tNowSave.get());
        pill(g, B_BACKUP, RectF(CX + CW - 22 - 250, 82, 250, 34), tBackup.get(), 14, true, !running);
        pill(g, B_SAVES, RectF(CX + CW - 22 - 250, 121, 250, 32), tSaves.get(), 13, false);
        pill(g, B_IMPORT, RectF(CX + CW - 22 - 250, 158, 121, 32), tImport.get(), 13, false, !running);
        pill(g, B_EXPORT, RectF(CX + CW - 22 - 121, 158, 121, 32), tExport.get(), 13, false, !running);
        text(g, tBackups.get(), RectF(CX + 22, 200, 200, 26), 17, ink()); text(g, tBackupInfo.get(), RectF(CX + 22, 224, CW - 44, 22), 13, ink2(), StringAlignmentNear, FontStyleRegular);
        if (list.empty()) text(g, tNoBackup.get(), RectF(CX, 330, CW, 40), 16, ink2(), StringAlignmentCenter, FontStyleRegular);
        for (int i = 0; i < 5 && scroll + i < (int)list.size(); i++) { auto& b = list[(size_t)(scroll + i)]; RectF r(CX + 12, 254 + i * 66.0f, CW - 24, 60); soft_box(g, r, 12, false);
            text(g, stamp_text(b.first.filename().wstring()), RectF(r.X + 18, r.Y + 7, 300, 24), 16, ink());
            text(g, b.second.leader + L" Lv " + std::to_wstring(b.second.level) + L"   •   " + grouped(b.second.hl) + L" HL   •   " + b.second.playtime + L"   •   " + b.second.chapter, RectF(r.X + 18, r.Y + 31, r.Width - 190, 22), 13, ink2(), StringAlignmentNear, FontStyleRegular);
            pill(g, B_USE + scroll + i, RectF(r.X + r.Width - 146, r.Y + 12, 132, 36), tUse.get(), 14, false, !running); }
        if (list.size() > 5) { const float h = 324, th = h * 5 / list.size(); SolidBrush b(Color(light ? 120 : 110, light ? 90 : 255, light ? 60 : 255, light ? 120 : 255)); GraphicsPath p; d2glass::shape(p, RectF(CX + CW - 9, 254 + (h - th) * scroll / (list.size() - 5), 4, th), 2); g.FillPath(&b, &p); }
    }
    else if (page == 5) {
        const std::wstring st = release.state == 1 ? tChecking.get() : update_ready() ? tNewer.get() + release.tag : release.state == 2 ? tUpToDate.get() : release.state == 3 ? tNoRelease.get() : release.state == 4 ? tNoNet.get() : L"Disgaea 3 PC  •  v" D3_PORT_VERSION;
        text(g, st, RectF(CX + 22, 80, CW - 44 - 440, 38), 15, update_ready() ? accent() : ink());
        pill(g, B_ONSTART, RectF(CX + CW - 22 - 428, 80, 224, 38), std::wstring(tOnStart.get()) + (num("launcher_check", 1) ? tOn : tOff).get(), 13, false, !running);
        if (update_ready()) pill(g, B_GET, RectF(CX + CW - 22 - 194, 80, 194, 38), tGet.get(), 14, true); else pill(g, B_CHECK, RectF(CX + CW - 22 - 194, 80, 194, 38), tCheckNow.get(), 14, false, release.state != 1);
        auto lines = update_ready() ? news_lines(release.notes, kThisVersion) : std::vector<NewsLine>{}; { static const std::string own = bundled_news(); auto mine = news_lines(own, 0); lines.insert(lines.end(), mine.begin(), mine.end()); }
        const RectF area(CX + 22, 130, CW - 52, H - 16 - 42 - 130 - 6); Region keep; g.GetClip(&keep); g.SetClip(area, CombineModeIntersect);
        FontFamily fam(lang == JA ? L"Yu Gothic UI" : L"Segoe UI"); Font f(fam.IsAvailable() ? &fam : FontFamily::GenericSansSerif(), 15, FontStyleRegular, UnitPixel); float y = area.Y - news_scroll;
        for (auto& l : lines) { if (l.title) { y += 10; text(g, l.text, RectF(area.X, y, area.Width, 30), 18, accent()); y += 34; continue; }
            RectF m; g.MeasureString(l.text.c_str(), -1, &f, RectF(0, 0, area.Width - 4, 2000), &m); const float h = ceilf(m.Height) + 6; if (y + h > area.Y && y < area.Y + area.Height) text(g, l.text, RectF(area.X, y, area.Width, h), 15, ink(), StringAlignmentNear, FontStyleRegular, true); y += h; }
        g.SetClip(&keep); const float total = y + news_scroll - area.Y; news_max = std::max(0.f, total - area.Height); if (news_scroll > news_max) { news_scroll = news_max; repaint(); }
        if (news_max > 0) { const float th = area.Height * area.Height / total; SolidBrush b(Color(light ? 120 : 110, light ? 90 : 255, light ? 60 : 255, light ? 120 : 255)); GraphicsPath p; d2glass::shape(p, RectF(CX + CW - 13, area.Y + (area.Height - th) * news_scroll / news_max, 4, th), 2); g.FillPath(&b, &p); }
    }
    else {
        const struct { int id; const T4 *t, *d; } kTools[9] = {{B_SHORTCUT, &tShortcut, &tShortcutD}, {B_FOLDER, &tFolder, &tFolderD}, {B_SHOTS, &tShots, &tShotsD}, {B_SAVES, &tSaves, &tSavesD},
            {B_SHADER, &tShader, &tShaderD}, {B_LOGS, &tLogs, &tLogsD}, {B_GUIDE, &tGuide, &tGuideD}, {B_HD, &tHd, have_hd() ? &tHdDone : &tHdAdd}, {B_PACK, &tPack, have_pack() ? &tPackDone : &tPackAdd}};
        const float w = (CW - 24 - 10) / 2;
        for (int i = 0; i < 9; i++) { RectF r(CX + 12 + (i & 1) * (w + 10), 78 + (i >> 1) * 68.0f, w, 61); const bool h = add(kTools[i].id, r); soft_box(g, r, 14, h);
            text(g, kTools[i].t->get(), RectF(r.X + 18, r.Y + 6, w - 36, 26), 16, h ? accent() : ink()); text(g, kTools[i].d->get(), RectF(r.X + 18, r.Y + 31, w - 36, 24), 13, ink2(), StringAlignmentNear, FontStyleRegular); }
        std::error_code ec; text(g, tCheck.get(), RectF(CX + 22, 424, 300, 28), 17, ink());
        const std::pair<const T4*, bool> state[3] = {{&tDisc, !eboot.empty()}, {&tTr, has_translation()}, {&tFaces, fs::exists(home / L"texturas" / L"retratos.d3p", ec)}};
        for (int i = 0; i < 3; i++) { const float x = CX + 22 + i * 256.0f; Pen p(state[i].second ? Color(255, 88, 214, 141) : Color(255, 240, 150, 90), 2.6f); p.SetStartCap(LineCapRound); p.SetEndCap(LineCapRound);
            if (state[i].second) { PointF q[] = {{x, 474}, {x + 5, 479}, {x + 14, 468}}; g.DrawLines(&p, q, 3); } else { g.DrawLine(&p, x + 2, 468.f, x + 12, 479.f); g.DrawLine(&p, x + 12, 468.f, x + 2, 479.f); }
            text(g, state[i].first->get(), RectF(x + 22, 460, 220, 28), 15, ink()); }
        if (!eboot.empty()) text(g, eboot.wstring(), RectF(CX + 22, 500, CW - 44, 26), 13, ink2(), StringAlignmentNear, FontStyleRegular);
    }
}

/* ---- actions ---------------------------------------------------------------------------------------------------- */
static bool game_running()
{
    HANDLE s = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0); if (s == INVALID_HANDLE_VALUE) return false;
    PROCESSENTRY32W e{}; e.dwSize = sizeof e; bool found = false;
    for (BOOL ok = Process32FirstW(s, &e); ok && !found; ok = Process32NextW(s, &e)) found = !_wcsicmp(e.szExeFile, L"Disgaea3Recomp.exe");
    CloseHandle(s); return found;
}
static void load_art()
{
    if (!art) { HRSRC r = FindResourceW(nullptr, MAKEINTRESOURCEW(3), RT_RCDATA); HGLOBAL m = r ? LoadResource(nullptr, r) : nullptr; const void* p = m ? LockResource(m) : nullptr;
        if (IStream* in = p ? SHCreateMemStream((const BYTE*)p, SizeofResource(nullptr, r)) : nullptr) { auto i = std::make_unique<Image>(in); if (i->GetLastStatus() == Ok) art = std::move(i); in->Release(); } }
    game_icon.reset(); std::error_code ec; const fs::path ic = eboot.parent_path().parent_path() / L"ICON0.PNG";
    if (!eboot.empty() && fs::exists(ic, ec)) { auto i = std::make_unique<Image>(ic.c_str()); if (i->GetLastStatus() == Ok) game_icon = std::move(i); }
}
static void pick_folder()
{
    IFileOpenDialog* d = nullptr;
    if (FAILED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&d)))) return;
    DWORD o = 0; d->GetOptions(&o); d->SetOptions(o | FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM); d->SetTitle(tPick.get());
    IShellItem* it = nullptr;
    if (SUCCEEDED(d->Show(wnd)) && SUCCEEDED(d->GetResult(&it))) {
        PWSTR p = nullptr;
        if (SUCCEEDED(it->GetDisplayName(SIGDN_FILESYSPATH, &p))) {
            const fs::path before = eboot;
            if (!find_game(p)) { if (can_prepare() && find_disc(p)) { eboot.clear(); iso.clear(); prepare(); } else say(tNoGame.get()); }
            else if (!write_paths()) { eboot = before; say(std::wstring(tFail.get()) + L"Disgaea3.ini"); }
            else { load_art(); back.reset(); refresh_saves(); say(tFolderOk.get()); }
            CoTaskMemFree(p);
        }
        it->Release();
    }
    d->Release();
}
static void do_backup()
{
    std::wstring t; const int r = backup_saves(t);
    say(r == 0 ? tDone.get() + t : r == 1 ? tNoSave.get() : r == 2 ? tSame.get() : tFail.get() + t);
    refresh_saves();
}
static void do_restore(int i)
{
    if (i < 0 || i >= (int)list.size()) return;
    const fs::path from = list[(size_t)i].first;
    if (MessageBoxW(wnd, (std::wstring(tAsk.get()) + stamp_text(from.filename().wstring())).c_str(), L"Disgaea 3", MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2) != IDYES) return;
    std::wstring t; const bool ok = restore_saves(from, t); refresh_saves(); say(ok ? tRestored.get() : tFail.get() + t);
}
static void do_import_zip(fs::path p = {})
{
    if (running) return;
    if (p.empty()) {
        IFileOpenDialog* d = nullptr;
        if (FAILED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&d)))) return;
        const COMDLG_FILTERSPEC types[] = {{L"Saves ZIP (*.zip)", L"*.zip"}};
        DWORD o = 0; d->GetOptions(&o); d->SetOptions(o | FOS_FORCEFILESYSTEM | FOS_FILEMUSTEXIST); d->SetTitle(tImportPick.get()); d->SetFileTypes(1, types);
        IShellItem* it = nullptr; PWSTR w = nullptr;
        if (SUCCEEDED(d->Show(wnd)) && SUCCEEDED(d->GetResult(&it))) { if (SUCCEEDED(it->GetDisplayName(SIGDN_FILESYSPATH, &w))) { p = w; CoTaskMemFree(w); } it->Release(); }
        d->Release(); if (p.empty()) return;
    }
    int count = 0; std::wstring err, left;
    const int r = import_saves_zip(p, wnd, count, err, left);
    refresh_saves();
    if (r == 0) say(std::wstring(tImportOk.get()) + std::to_wstring(count));
    if (r == 0 && !left.empty()) MessageBoxW(wnd, (tImportOk.get() + std::to_wstring(count) + tImportFew.get() + left).c_str(), L"Disgaea 3", MB_OK | MB_ICONINFORMATION);
    else if (r == 5) MessageBoxW(wnd, (tImportOther.get() + (L"\n\n" + left)).c_str(), L"Disgaea 3", MB_OK | MB_ICONINFORMATION);
    else if (r == 2) say(tZipBad.get());
    else if (r == 3) say(tImportNone.get());
    else if (r == 4) say(std::wstring(tFail.get()) + err);
}
static void do_export_zip()
{
    if (running) return;
    if (!has_any_save(saves_dir())) { say(tNoSave.get()); return; }
    IFileSaveDialog* d = nullptr;
    if (FAILED(CoCreateInstance(CLSID_FileSaveDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&d)))) return;
    SYSTEMTIME st; GetLocalTime(&st); wchar_t def[64];
    swprintf(def, 64, L"disgaea3-ps3-saves-%04d%02d%02d.zip", st.wYear, st.wMonth, st.wDay);
    const COMDLG_FILTERSPEC types[] = {{L"ZIP (*.zip)", L"*.zip"}};
    d->SetTitle(tExportPick.get()); d->SetFileTypes(1, types); d->SetDefaultExtension(L"zip"); d->SetFileName(def);
    fs::path dst; IShellItem* it = nullptr; PWSTR w = nullptr;
    if (SUCCEEDED(d->Show(wnd)) && SUCCEEDED(d->GetResult(&it))) { if (SUCCEEDED(it->GetDisplayName(SIGDN_FILESYSPATH, &w))) { dst = w; CoTaskMemFree(w); } it->Release(); }
    d->Release(); if (dst.empty()) return;
    std::wstring err;
    say(export_saves_zip(dst, err) ? tExportOk.get() : std::wstring(tFail.get()) + err);
}
static void open_folder(const fs::path& p) { std::error_code ec; fs::create_directories(p, ec); ShellExecuteW(wnd, L"open", p.c_str(), nullptr, nullptr, SW_SHOW); }
static void open_shots()
{
    PWSTR p = nullptr; fs::path to = data_dir;
    const std::string own = opt.count("shots_dir") ? opt["shots_dir"] : "";
    if (hosted) to = data_dir / L"screenshots"; else if (!own.empty()) to = widen(own); else if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_Profile, 0, nullptr, &p))) { to = fs::path(p) / L"Pictures" / L"Disgaea 3"; CoTaskMemFree(p); }
    open_folder(to);
}
static void clear_shaders() { std::error_code ec; fs::remove_all(shader_dir(), ec); if (ec) { say(tFail.get() + widen(ec.message())); return; } fs::create_directories(shader_dir(), ec); say(tShaderOk.get()); }
static void do_shortcut()
{
    IShellLinkW* l = nullptr; IPersistFile* f = nullptr; bool ok = false; wchar_t desk[MAX_PATH] = L"", me[MAX_PATH * 2] = L"";
    GetModuleFileNameW(nullptr, me, MAX_PATH * 2);
    if (SUCCEEDED(CoCreateInstance(CLSID_ShellLink, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&l)))) {
        l->SetPath(me); l->SetWorkingDirectory(home.c_str()); l->SetIconLocation(me, 0);
        if (SUCCEEDED(l->QueryInterface(IID_PPV_ARGS(&f)))) {
            ok = SUCCEEDED(SHGetFolderPathW(nullptr, CSIDL_DESKTOPDIRECTORY, nullptr, 0, desk)) && SUCCEEDED(f->Save((std::wstring(desk) + L"\\Disgaea 3.lnk").c_str(), TRUE)); f->Release(); }
        l->Release();
    }
    say(ok ? tShortcutOk.get() : tFail.get());
}
/* 0, or the Windows error. Pictures go to RecompLauncher's folder too when it is the one that started us. */
static DWORD start_game(HANDLE& process)
{
    const fs::path exe = home / L"Disgaea3Recomp.exe"; STARTUPINFOW si{}; si.cb = sizeof si; PROCESS_INFORMATION pi{}; std::error_code ec;
    if (hosted) { const fs::path shots = data_dir / L"screenshots"; fs::create_directories(shots, ec); SetEnvironmentVariableW(L"D2_SCREENSHOT_DIR", shots.c_str()); }
    if (!CreateProcessW(exe.c_str(), nullptr, nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, home.c_str(), &si, &pi)) return GetLastError();
    CloseHandle(pi.hThread); process = pi.hProcess; return 0;
}
#include "recomplauncher.inc"
static void play()
{
    if (running) return;
    if (eboot.empty()) { if (need_prepare()) prepare(); else pick_folder(); return; }
    const fs::path exe = home / L"Disgaea3Recomp.exe"; std::error_code ec;
    if (prep.on) return;
    if (!fs::exists(exe, ec)) { if (can_prepare()) prepare(); else say(tNoExe.get()); return; }
    std::wstring t;                                                     /* a copy before every session, when something changed */
    if (backup_saves(t) == 3 && MessageBoxW(wnd, (tBackupFail.get() + t + tPlayAnyway.get()).c_str(), L"Disgaea 3", MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) != IDYES) return;
    HANDLE game = nullptr; if (const DWORD e = start_game(game)) { say(std::wstring(tFail.get()) + std::to_wstring(e)); return; }
    CloseHandle(game); running = true; ShowWindow(wnd, SW_MINIMIZE);
}
static void go(int p);
static void act(int id, int dir)
{
    if (id >= B_TR_FLT && id < B_TR_FLT + 3) { g_tr_filter = id - B_TR_FLT; g_tr_scroll = 0; filter_trophies(); repaint(); return; }
    if (id >= B_USE) { if (!running) do_restore(id - B_USE); return; }
    if (id >= B_ROW) { row_change(kOrder[id - B_ROW], dir); return; }
    if (id >= B_KEY && id < B_KEY + kKeys) { if (!running) listening = id - B_KEY; }
    else if (id >= B_PAGE && id < B_PAGE + kPages) { go(id - B_PAGE); return; }
    else if (id >= B_LANG && id < B_LANG + 4) { lang = id - B_LANG; if (!running) { load_options(); set_num("launcher_lang", lang); save_options(); } }
    else switch (id) {
    case B_PLAY: play(); break;
    case B_PREP: prepare(); break;
    case B_HD: make_hd(); break;
    case B_PACK: make_pack(); break;
    case B_HDWANT: if (!running) { load_options(); set_num("launcher_hd", !num("launcher_hd", 0)); save_options(); } break;
    case B_PREPCANCEL: stop_prepare(); break;
    case B_CHECK: if (!in_recomplauncher()) check_updates(); break;
    case B_GET: if (update_ready()) ShellExecuteW(wnd, L"open", (kReleasePage + release.tag).c_str(), nullptr, nullptr, SW_SHOW); break;
    case B_ONSTART: if (!running) { load_options(); set_num("launcher_check", !num("launcher_check", 1)); save_options(); } break;
    case B_BANNER: case B_HOMENEWS: go(5); return;
    case B_TR_STRIP: go(6); return;
    case B_BACKUP: if (!running) do_backup(); break;
    case B_SAVES: open_folder(saves_dir()); break;
    case B_IMPORT: if (!running) do_import_zip(); break;
    case B_EXPORT: if (!running) do_export_zip(); break;
    case B_SHORTCUT: do_shortcut(); break;
    case B_FOLDER: if (!running && !prep.on) pick_folder(); break;
    case B_SHOTS: open_shots(); break;
    case B_LOGS: open_folder(data_dir / L"logs"); break;
    case B_SHADER: if (!running) clear_shaders(); break;
    case B_GUIDE: ShellExecuteW(wnd, L"open", L"notepad.exe", (L"\"" + (home / L"LEIA-ME.md").wstring() + L"\"").c_str(), nullptr, SW_SHOW); break;
    case B_KEYRESET: case B_KEYWASD: if (!running) { load_options(); for (int i = 0; i < kKeys; i++) put_key(i, id == B_KEYWASD ? kWasdKeys[i] : kDefaultKeys[i]); save_options(); } break;
    case B_LIGHT: case B_DARK: light = id == B_LIGHT; if (!running) { load_options(); set_num("launcher_light", light); save_options(); } break;
    case B_MIN: ShowWindow(wnd, SW_MINIMIZE); break;
    case B_CLOSE: SendMessageW(wnd, WM_CLOSE, 0, 0); return;
    }
    repaint();
}

/* ---- keyboard and controller: the nearest item in that direction ------------------------------------------------ */
static void go(int p)
{
    page = p; listening = -1; news_scroll = 0;
    if (p == 5 && news_unseen() && !running) { load_options(); set_num("launcher_seen", kThisVersion); save_options(); }
    if (p == 0 || p == 3) refresh_saves();
    if (p == 0 || p == 6) refresh_trophies();
    repaint();
}
static void move(int dx, int dy)
{
    if (page == 5 && dy && news_max > 0 && !(hot >= B_PAGE && hot < B_PAGE + kPages) && ((dy > 0 && news_scroll < news_max) || (dy < 0 && news_scroll > 0))) { news_scroll = std::clamp(news_scroll + dy * 60.f, 0.f, news_max); repaint(); return; }
    const Item* cur = nullptr; for (auto& i : items) if (i.id == hot) cur = &i;
    if (!cur) { hot = page ? B_PAGE + page : B_PLAY; repaint(); return; }
    if (dx && cur->id >= B_ROW && cur->id < B_USE) { row_change(kOrder[cur->id - B_ROW], dx); return; }
    if (dy && cur->id >= B_USE) { const int n = cur->id - B_USE + dy; if (n >= 0 && n < (int)list.size()) { if (n < scroll) scroll = n; if (n > scroll + 4) scroll = n - 4; hot = B_USE + n; repaint(); return; } }
    const float cx = cur->r.X + cur->r.Width / 2, cy = cur->r.Y + cur->r.Height / 2; float best = 1e9f; int id = hot;
    for (auto& i : items) { const float ox = i.r.X + i.r.Width / 2 - cx, oy = i.r.Y + i.r.Height / 2 - cy, ahead = dx ? ox * dx : oy * dy, side = dx ? fabsf(oy) : fabsf(ox);
        if (ahead < 4) continue; const float d = ahead + side * 2; if (d < best) { best = d; id = i.id; } }
    hot = id; repaint();
}
static void back_to_menu() { if (listening >= 0) { listening = -1; } else if (hot >= B_PAGE && hot < B_PAGE + kPages) go(0); hot = B_PAGE + page; repaint(); }
static void poll_pad()
{
    typedef DWORD(WINAPI * Get)(DWORD, XINPUT_STATE*); static Get get = nullptr; static bool tried = false; static WORD last = 0xFFFF; static ULONGLONG next = 0;
    if (!tried) { tried = true; HMODULE m = LoadLibraryW(L"xinput1_4.dll"); if (!m) m = LoadLibraryW(L"xinput9_1_0.dll"); if (m) get = (Get)(void*)GetProcAddress(m, "XInputGetState"); }
    if (!get || GetForegroundWindow() != wnd || GetTickCount64() < next) return;
    XINPUT_STATE s{}; WORD b = 0; bool any = false;
    for (DWORD i = 0; i < 4 && !any; i++) if (get(i, &s) == ERROR_SUCCESS) { any = true; b = s.Gamepad.wButtons;
        if (s.Gamepad.sThumbLY > 16000) b |= XINPUT_GAMEPAD_DPAD_UP; if (s.Gamepad.sThumbLY < -16000) b |= XINPUT_GAMEPAD_DPAD_DOWN;
        if (s.Gamepad.sThumbLX > 16000) b |= XINPUT_GAMEPAD_DPAD_RIGHT; if (s.Gamepad.sThumbLX < -16000) b |= XINPUT_GAMEPAD_DPAD_LEFT; }
    { static int was = -1; if (!getenv("D3_CONTROLE")) pad_on = any; const int is = pad_brand() * 2 + pad_on; if (is != was) { was = is; repaint(); } }
    if (!any) { next = GetTickCount64() + 2000; last = 0xFFFF; return; }
    const WORD down = last == 0xFFFF ? 0 : (WORD)(b & ~last); last = b;
    if (down & XINPUT_GAMEPAD_DPAD_UP) move(0, -1); if (down & XINPUT_GAMEPAD_DPAD_DOWN) move(0, 1);
    if (down & XINPUT_GAMEPAD_DPAD_LEFT) move(-1, 0); if (down & XINPUT_GAMEPAD_DPAD_RIGHT) move(1, 0);
    if (down & XINPUT_GAMEPAD_LEFT_SHOULDER) go(next_page(-1)); if (down & XINPUT_GAMEPAD_RIGHT_SHOULDER) go(next_page(1));
    if (down & XINPUT_GAMEPAD_A) act(hot < 0 ? B_PLAY : hot, 1); if (down & XINPUT_GAMEPAD_B) back_to_menu(); if (down & XINPUT_GAMEPAD_START) act(B_PLAY, 1);
}

static int hit(LPARAM lp)
{
    const float x = (float)((short)LOWORD(lp) / S), y = (float)((short)HIWORD(lp) / S);
    for (auto& i : items) if (i.r.Contains(x, y)) return i.id;
    return -1;
}
static LRESULT CALLBACK proc(HWND w, UINT m, WPARAM wp, LPARAM lp)
{
    switch (m) {
    case WM_ERASEBKGND: return 1;
    case WM_PAINT: { PAINTSTRUCT ps; HDC dc = BeginPaint(w, &ps); RECT r; GetClientRect(w, &r);
        { Bitmap b(r.right, r.bottom, PixelFormat32bppRGB); { Graphics g(&b); paint(g); } Graphics o(dc); o.DrawImage(&b, 0, 0, r.right, r.bottom); }
        EndPaint(w, &ps); return 0; }
    case WM_MOUSEMOVE: { const int h = hit(lp); if (h != hot) { hot = h; repaint(); } TRACKMOUSEEVENT t{sizeof t, TME_LEAVE, w, 0}; TrackMouseEvent(&t); return 0; }
    case WM_MOUSELEAVE: hot = -1; repaint(); return 0;
    case WM_APP + 2: { std::unique_ptr<PrepLine> l((PrepLine*)lp); prep_event(*l); return 0; }
    case WM_APP + 1: { std::unique_ptr<Release> r((Release*)lp); release = *r; repaint(); return 0; }
    case WM_MOUSEWHEEL: if (page == 0) { const int to = std::clamp(home_first - (short)HIWORD(wp) / WHEEL_DELTA, 0, home_last); if (to != home_first) { home_first = to; repaint(); } return 0; }
        if (page == 5) { news_scroll = std::clamp(news_scroll - (short)HIWORD(wp) * 60.f / WHEEL_DELTA, 0.f, news_max); repaint(); return 0; }
        if (page == 6) { const int rows = ((int)g_tr_view.size() + 1) / 2; g_tr_scroll = std::clamp(g_tr_scroll - (short)HIWORD(wp) / WHEEL_DELTA, 0, std::max(0, rows - 5)); repaint(); return 0; }
        if (page == 3) { scroll = std::clamp(scroll - (short)HIWORD(wp) / WHEEL_DELTA, 0, std::max(0, (int)list.size() - 5)); repaint(); } return 0;
    case WM_LBUTTONDOWN: { const int h = hit(lp); if (listening >= 0) { listening = -1; repaint(); }
        if (h < 0) { ReleaseCapture(); SendMessageW(w, WM_NCLBUTTONDOWN, HTCAPTION, 0); }
        else act(h, h >= B_ROW && h < B_USE && (short)LOWORD(lp) / S < CX + CW - 12 - 200 && (short)LOWORD(lp) / S > CX + CW - 12 - 380 ? -1 : 1); return 0; }
    case WM_RBUTTONDOWN: { const int h = hit(lp); if (h >= B_ROW && h < B_USE) act(h, -1); return 0; }
    case WM_SYSKEYDOWN: if (listening >= 0 && !(lp & (1 << 30))) { take_key((int)wp); return 0; } break;
    case WM_KEYUP: if (wp == VK_SNAPSHOT && listening >= 0) { take_key(VK_SNAPSHOT); return 0; } break;
    case WM_KEYDOWN: if (listening >= 0) { if (!(lp & (1 << 30))) take_key((int)wp); return 0; }
        switch (wp) { case VK_UP: move(0, -1); break; case VK_DOWN: move(0, 1); break; case VK_LEFT: move(-1, 0); break; case VK_RIGHT: move(1, 0); break;
        case VK_TAB: go(next_page(GetKeyState(VK_SHIFT) & 0x8000 ? -1 : 1)); break;
        case VK_RETURN: case VK_SPACE: act(hot < 0 ? B_PLAY : hot, 1); break; case VK_ESCAPE: if (page) { go(0); } else SendMessageW(w, WM_CLOSE, 0, 0); break; } return 0;
    case WM_TIMER:
        if (wp == 1) { const bool r = game_running(); if (r != running) { running = r; if (!r) { load_options(); refresh_saves(); refresh_trophies(); ShowWindow(w, SW_RESTORE); SetForegroundWindow(w); } repaint(); }
            if (prep.on) repaint();
            if (status_until && GetTickCount64() > status_until) { status_until = 0; repaint(); } }
        else poll_pad();
        return 0;
    case WM_DROPFILES: { std::vector<fs::path> all(DragQueryFileW((HDROP)wp, 0xFFFFFFFF, nullptr, 0)); wchar_t f[1024];
        for (UINT i = 0; i < all.size(); i++) { f[0] = 0; DragQueryFileW((HDROP)wp, i, f, 1024); all[i] = f; }
        DragFinish((HDROP)wp); std::stable_partition(all.begin(), all.end(), [](const fs::path& p) { return !is_key(p); });      /* the key belongs to the ISO dropped with it */
        for (auto& p : all) {
            if (is_pack(p)) { if (game_built()) make_pack(p); }
            else if (!_wcsicmp(p.extension().c_str(), L".zip") && zip_has_savedata(p)) do_import_zip(p);
            else if (need_prepare() && !prep.on && !use_file(p)) say(tNoFile.get()); }
        repaint(); return 0; }
    case WM_CLOSE: if (prep.on && MessageBoxW(w, tPrepQuit.get(), L"Disgaea 3", MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2) != IDYES) return 0; DestroyWindow(w); return 0;
    case WM_DESTROY: PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(w, m, wp, lp);
}

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE, PWSTR, int)
{
    if (DWORD code = 0; without_window(code)) ExitProcess(code);
    if (HWND other = FindWindowW(L"Disgaea3Launcher", nullptr)) { ShowWindow(other, SW_RESTORE); SetForegroundWindow(other); return 0; }
    if (auto f = (BOOL(WINAPI*)(DPI_AWARENESS_CONTEXT))(void*)GetProcAddress(GetModuleHandleW(L"user32"), "SetProcessDpiAwarenessContext")) f(DPI_AWARENESS_CONTEXT_SYSTEM_AWARE);
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED); d2glass::start();
    load_paths(); if (need_prepare() && eboot.empty()) find_iso(); d3_write_defaults(data_dir / L"settings.ini"); load_options();
    lang = num("launcher_lang", EN); if (lang < 0 || lang > 3) lang = EN;
    light = num("launcher_light", 0) != 0; load_art(); running = game_running(); refresh_saves(); refresh_trophies();
    HDC dc = GetDC(nullptr); S = GetDeviceCaps(dc, LOGPIXELSX) / 96.0; ReleaseDC(nullptr, dc);
    const int sw = GetSystemMetrics(SM_CXSCREEN), sh = GetSystemMetrics(SM_CYSCREEN); if (sh >= 1400 && S < 1.5) S = 1.5;
    S = std::min({S, sw * 0.95 / W, sh * 0.9 / H});
    WNDCLASSW c{}; c.lpfnWndProc = proc; c.hInstance = inst; c.hCursor = LoadCursor(nullptr, IDC_ARROW); c.hIcon = LoadIconW(inst, MAKEINTRESOURCEW(1)); c.lpszClassName = L"Disgaea3Launcher"; RegisterClassW(&c);
    const int w = (int)(W * S), h = (int)(H * S);
    wnd = CreateWindowExW(WS_EX_APPWINDOW, c.lpszClassName, L"Disgaea 3", WS_POPUP | WS_MINIMIZEBOX | WS_SYSMENU, (sw - w) / 2, (sh - h) / 2, w, h, nullptr, nullptr, inst, nullptr);
    DragAcceptFiles(wnd, TRUE);
    if (HMODULE d = LoadLibraryW(L"dwmapi.dll")) if (auto f = (HRESULT(WINAPI*)(HWND, DWORD, LPCVOID, DWORD))(void*)GetProcAddress(d, "DwmSetWindowAttribute")) { const int round = 2; f(wnd, 33, &round, sizeof round); }
    ShowWindow(wnd, SW_SHOW); SetTimer(wnd, 1, 1000, nullptr); SetTimer(wnd, 2, 50, nullptr);
    if (num("launcher_check", 1) && !in_recomplauncher()) check_updates();                 /* there, RecompLauncher brings the new versions */
    MSG m; while (GetMessageW(&m, nullptr, 0, 0) > 0) { TranslateMessage(&m); DispatchMessageW(&m); }
    CoUninitialize(); ExitProcess(0);
}
