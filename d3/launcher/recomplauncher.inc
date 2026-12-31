/* RecompLauncher (recomplauncher.com): recomplauncher.json, next to this program, tells it how to prepare and start the game. Neither opens a window.
 *   Disgaea3.exe --prepare --game=<ISO or folder> [--key=<.dkey>] [--update=<folder>] [--hd]    prints "progress <0 to 1> <text>" lines
 *   Disgaea3.exe --play
 * Included by launcher.cpp. Without these arguments nothing here runs. */
static const T4
    tRlKey{{L"Essa ISO está cifrada. Escolha também a chave do seu disco (.dkey).", L"That ISO is encrypted. Choose your disc's key (.dkey) too.", L"このISOは暗号化されています。ディスクのキー（.dkey）も選択してください。", L"Esa ISO está cifrada. Elige también la clave de tu disco (.dkey)."}},
    tRlGame{{L"Escolha a ISO ou a pasta do Disgaea 3 europeu (BLES00452) ou americano (BLUS30181).", L"Choose the ISO or folder of the European (BLES00452) or American (BLUS30181) Disgaea 3.", L"欧州版（BLES00452）または北米版（BLUS30181）のDisgaea 3のISOかフォルダーを選択してください。", L"Elige la ISO o la carpeta del Disgaea 3 europeo (BLES00452) o americano (BLUS30181)."}},
    tRlUpdate{{L"Essa pasta não tem o EBOOT.elf, já aberto, da atualização do seu disco (3.00 europeia ou 2.30 americana).", L"That folder does not have the decrypted EBOOT.elf of your disc's update (3.00 European or 2.30 American).", L"このフォルダーには、お持ちのディスク用の更新（欧州版3.00または北米版2.30）の復号済みEBOOT.elfがありません。", L"Esa carpeta no tiene el EBOOT.elf, ya descifrado, de la actualización de tu disco (3.00 europea o 2.30 americana)."}},
    tRlFail{{L"A preparação falhou. O motivo está no relatório mais novo em recompdata\\logs.", L"The preparation failed. The reason is in the newest file in recompdata\\logs.", L"準備に失敗しました。原因はrecompdata\\logsの最新のファイルにあります。", L"La preparación falló. El motivo está en el archivo más reciente de recompdata\\logs."}},
    tRlNotReady{{L"O jogo ainda não foi preparado neste PC.", L"The game has not been set up on this PC yet.", L"このPCではまだゲームの準備ができていません。", L"El juego aún no se ha preparado en este PC."}};

static void print_line(const std::string& l) { const std::string s = l + "\n"; DWORD n = 0; WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), s.data(), (DWORD)s.size(), &n, nullptr); }
static int refuse(const char* input, const std::wstring& why) { print_line(std::string("wrong-input ") + input + " " + narrow(why)); return 1; }
static std::string progress_line(double share, const std::wstring& what) { char b[24]; snprintf(b, sizeof b, "progress %.3f ", share); return b + narrow(what); }

/* The PS3_GAME folder inside what the player picked: the disc's folder, PS3_GAME itself or USRDIR. */
static fs::path ps3_game_in(const fs::path& p)
{
    std::error_code ec; for (const fs::path& d : {p / L"PS3_GAME", p, p.parent_path()}) if (fs::exists(d / L"PARAM.SFO", ec) && fs::is_directory(d / L"USRDIR", ec)) return d;
    return {};
}
/* Another region was picked: the extracted game that was here waits under its own name, so going back does not extract it again. */
static bool set_region_aside(int want)
{
    static const wchar_t* const names[3] = {L"", L"PS3_GAME-BLES00452", L"PS3_GAME-BLUS30181"}; std::error_code ec;
    const fs::path here = home / L"PS3_GAME"; const int now = folder_region(here); if (!now || now == want) return true;
    fs::rename(here, home / names[now], ec); if (ec) return false;
    if (fs::exists(home / names[want], ec)) fs::rename(home / names[want], here, ec);
    return !ec;
}
/* The player's update goes to "atualizacao", where the game and the launcher look for it. Links when both are on the same drive. */
static bool bring_update(const fs::path& picked)
{
    std::error_code ec; const fs::path to = home / L"atualizacao"; if (fs::equivalent(picked, to, ec)) return true;
    const uint32_t want = american() ? 0x2B0510 : 0x2A0528; fs::path from; ec.clear();          /* nothing is copied before the right EBOOT.elf is found in there */
    for (auto it = fs::recursive_directory_iterator(picked, fs::directory_options::skip_permission_denied, ec); from.empty() && !ec && it != fs::recursive_directory_iterator(); it.increment(ec)) {
        std::error_code e; if (it.depth() >= 4) it.disable_recursion_pending();
        if (!_wcsnicmp(it->path().filename().c_str(), L"EBOOT", 5) && it->is_regular_file(e) && elf_entry(it->path()) == want) {
            const fs::path in = it->path().parent_path(); from = !_wcsicmp(in.filename().c_str(), L"USRDIR") && in != picked ? in.parent_path() : in; } }
    if (from.empty()) return false;
    ec.clear();
    for (auto it = fs::recursive_directory_iterator(from, fs::directory_options::skip_permission_denied, ec); !ec && it != fs::recursive_directory_iterator(); it.increment(ec)) {
        std::error_code e; if (!it->is_regular_file(e)) continue;
        const fs::path d = to / it->path().lexically_relative(from); fs::create_directories(d.parent_path(), e); if (fs::exists(d, e) && fs::file_size(d, e) == it->file_size(e)) continue;
        fs::remove(d, e); e.clear(); fs::create_hard_link(it->path(), d, e); if (e) { e.clear(); fs::copy_file(it->path(), d, e); if (e) return false; } }
    return !ec;
}
static int prepare_direct(const std::map<std::wstring, std::wstring>& arg)
{
    auto given = [&](const wchar_t* k) { const auto i = arg.find(k); return i == arg.end() ? fs::path() : fs::path(i->second); };
    const fs::path game = given(L"--game"), update = given(L"--update"); const bool hd = arg.count(L"--hd") != 0; std::error_code ec;
    print_line(progress_line(0, prep_text(kPrepStep, std::size(kPrepStep), "conferir")));
    if (!game.empty()) {
        const bool file = fs::is_regular_file(game, ec); const int region = file ? iso_region(game) : folder_region(ps3_game_in(game));
        if (!region) return refuse("game", tRlGame.get());
        if (!set_region_aside(region)) { print_line(narrow(prep_text(kPrepFail, std::size(kPrepFail), "aberto") + L"PS3_GAME")); return 1; }
        if (!eboot.empty() && folder_region(eboot.parent_path().parent_path()) != region) eboot.clear();
        if (eboot.empty()) find_game(home);
        iso = game; if (!file) { iso.clear(); disc = ps3_game_in(game) / L"USRDIR"; }               /* until EBOOT.elf exists, these tell the region */
    }
    if (eboot.empty() && game.empty() && !find_disc(home)) return refuse("game", tRlGame.get());
    disc_key = given(L"--key");
    if (!update.empty() && !(bring_update(update) && has_update())) return refuse("update", tRlUpdate.get());
    d3_write_defaults(data_dir / L"settings.ini");
    const bool built = game_built() && !eboot.empty() && !game_outdated();
    if (built && (!hd || have_hd())) { write_paths(); print_line("progress 1 Already built"); return 0; }

    const fs::path here = home / L"PS3_GAME" / L"USRDIR"; const bool in_place = !eboot.empty() || game.empty();
    const fs::path elf = !eboot.empty() ? eboot : (game.empty() ? disc : here) / L"EBOOT.elf";
    HANDLE r = nullptr, job = nullptr, process = nullptr;
    if (const DWORD e = start_python(L"preparar.py", prepare_args(elf, in_place ? fs::path() : game, built ? L" --so-hd" : hd ? L" --hd" : L""), r, job, process)) { print_line(narrow(tFail.get() + std::to_wstring(e))); return 1; }
    std::string l, fail, detail; char b[4096]; DWORD n = 0, code = 1;
    while (ReadFile(r, b, sizeof b, &n, nullptr) && n) for (DWORD i = 0; i < n; i++) {
        if (b[i] != '\n') { if (b[i] != '\r') l += b[i]; continue; }
        std::istringstream in(l); std::string tag, a, step, rest; in >> tag >> a;
        if (tag == "@@") { in >> step; std::getline(in >> std::ws, rest);
            if (step != "pronto") print_line(progress_line(std::clamp(atof(a.c_str()) / 100, 0.001, 0.999), prep_text(kPrepStep, std::size(kPrepStep), step) + (rest.empty() ? L"" : L"  " + widen(rest)))); }
        else if (tag == "@!") { fail = a; std::getline(in >> std::ws, detail); }
        l.clear(); }
    WaitForSingleObject(process, INFINITE); GetExitCodeProcess(process, &code); CloseHandle(r); CloseHandle(process); CloseHandle(job);
    if (code == 0 && game_built()) {
        if (eboot.empty() && !find_game(home) && !disc.empty()) find_game(disc);
        write_paths(); print_line(progress_line(1, tPrepDone.get())); if (fail == "hd") print_line(narrow(tHdFail.get())); return 0; }
    if (fail == "isocifrada") return refuse("key", tRlKey.get());
    prep.fail = fail; prep.detail = detail; const std::wstring why = fail_text();
    if (fail == "chave") return refuse("key", why);
    if (fail == "iso" || fail == "isoversao" || fail == "versao") return refuse("game", why);
    if (fail == "atualizacao" || fail == "versao300") return refuse("update", why);
    print_line(narrow(fail.empty() || fail == "interno" || fail == "gerar" || fail == "compilar" || fail == "sdk" ? tRlFail.get() : why)); return 1;
}
static DWORD play_direct()
{
    if (!game_built() || eboot.empty()) { print_line(narrow(tRlNotReady.get())); return 20; }         /* 20: explained in recomplauncher.json */
    std::wstring t; backup_saves(t); write_paths();
    HANDLE game = nullptr; if (const DWORD e = start_game(game)) { print_line(narrow(tFail.get() + std::to_wstring(e))); return 21; }
    DWORD code = 0; WaitForSingleObject(game, INFINITE); GetExitCodeProcess(game, &code); return code;
}
/* Whether the program was started for one of the two, and then its exit code. If not, the window opens as always. */
static bool without_window(DWORD& code)
{
    wchar_t me[MAX_PATH * 2] = L""; GetModuleFileNameW(nullptr, me, MAX_PATH * 2); home = fs::path(me).parent_path();
    std::map<std::wstring, std::wstring> arg; int n = 0; LPWSTR* v = CommandLineToArgvW(GetCommandLineW(), &n);
    for (int i = 1; i < n; i++) { const std::wstring a = v[i]; const size_t e = a.find(L'='); arg[a.substr(0, e)] = e == std::wstring::npos ? L"" : a.substr(e + 1); }
    LocalFree(v);
    const bool make = arg.count(L"--prepare") != 0; if (!make && !arg.count(L"--play")) return false;
    switch (PRIMARYLANGID(GetUserDefaultUILanguage())) { case LANG_PORTUGUESE: lang = PT; break; case LANG_JAPANESE: lang = JA; break; case LANG_SPANISH: lang = ES; break; default: lang = EN; }
    load_paths();
    code = make ? (DWORD)prepare_direct(arg) : play_direct(); return true;
}
