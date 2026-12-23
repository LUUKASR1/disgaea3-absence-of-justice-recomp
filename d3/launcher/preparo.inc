/* Building the game on the player's PC (included by launcher.cpp). preparo\fonte holds this version's source and preparo\python a portable
 * Python; preparar.py downloads the compiler, converts the player's own EBOOT.elf and compiles. This side only starts it and shows how it goes. */
static const T4
    tPrep{{L"PREPARAR", L"PREPARE", L"準備する", L"PREPARAR"}},
    tPrepUpdate{{L"Atualizar o jogo para a ", L"Update the game to ", L"ゲームを更新：", L"Actualizar el juego a la "}},
    tPrepTitle{{L"Preparando o jogo", L"Preparing the game", L"ゲームを準備中", L"Preparando el juego"}},
    tPrepWhat{{L"Primeira vez: o jogo é montado neste PC a partir do seu disco. Baixa cerca de 300 MB e leva alguns minutos.",
               L"First time: the game is built on this PC from your own disc. It downloads about 300 MB and takes a few minutes.",
               L"初回のみ：お手持ちのディスクからこのPC上でゲームを構築します。約300MBをダウンロードし、数分かかります。",
               L"Primera vez: el juego se crea en este PC a partir de tu disco. Descarga unos 300 MB y tarda unos minutos."}},
    tPrepCancel{{L"Cancelar", L"Cancel", L"キャンセル", L"Cancelar"}},
    tPrepStopped{{L"Preparação interrompida. Ela continua de onde parou.", L"Preparation stopped. It resumes where it left off.", L"準備を中断しました。次回は続きから再開します。", L"Preparación detenida. Continuará donde quedó."}},
    tPrepDone{{L"Tudo pronto. Bom jogo!", L"All set. Have fun!", L"準備完了。お楽しみください！", L"Todo listo. ¡A jugar!"}},
    tPrepQuit{{L"O jogo ainda está sendo preparado. Fechar mesmo assim?\nA preparação continua de onde parou na próxima vez.",
               L"The game is still being prepared. Close anyway?\nIt resumes where it left off next time.",
               L"ゲームの準備中です。終了しますか？\n次回は続きから再開します。",
               L"El juego aún se está preparando. ¿Cerrar de todos modos?\nLa próxima vez continuará donde quedó."}},
    tPrepElf{{L"Essa pasta tem o EBOOT.BIN do disco, mas falta o EBOOT.elf decifrado da sua cópia.", L"That folder has the disc's EBOOT.BIN, but the decrypted EBOOT.elf of your copy is missing.",
              L"EBOOT.BINはありますが、復号済みのEBOOT.elfがありません。", L"Esa carpeta tiene el EBOOT.BIN del disco, pero falta el EBOOT.elf descifrado de tu copia."}};
struct PrepName { const char* id; T4 t; };
static const PrepName kPrepStep[] = {
    {"conferir", {{L"Conferindo o jogo", L"Checking the game", L"ゲームを確認中", L"Comprobando el juego"}}},
    {"baixar", {{L"Baixando o compilador", L"Downloading the compiler", L"コンパイラをダウンロード中", L"Descargando el compilador"}}},
    {"extrair", {{L"Extraindo as ferramentas", L"Extracting the tools", L"ツールを展開中", L"Extrayendo las herramientas"}}},
    {"sdk", {{L"Montando o SDK", L"Setting up the SDK", L"SDKを準備中", L"Montando el SDK"}}},
    {"gerar", {{L"Convertendo o código do seu disco", L"Converting the code from your disc", L"ディスクのコードを変換中", L"Convirtiendo el código de tu disco"}}},
    {"configurar", {{L"Configurando", L"Configuring", L"設定中", L"Configurando"}}},
    {"compilar", {{L"Compilando. É a parte mais demorada", L"Compiling. This is the longest part", L"コンパイル中（最も時間がかかります）", L"Compilando. Es la parte más larga"}}},
    {"imagens", {{L"Desenhando os textos em português", L"Drawing the Portuguese texts", L"ポルトガル語の画像を作成中", L"Dibujando los textos en portugués"}}},
    {"instalar", {{L"Finalizando", L"Finishing", L"仕上げ中", L"Finalizando"}}}};
static const PrepName kPrepFail[] = {
    {"internet", {{L"O download falhou. Confira a internet e tente de novo.", L"The download failed. Check the internet and try again.", L"ダウンロードに失敗しました。接続を確認して再試行してください。", L"La descarga falló. Comprueba internet e inténtalo de nuevo."}}},
    {"espaco", {{L"Falta espaço no disco. São necessários ", L"Not enough disk space. Needed: ", L"ディスクの空き容量が不足しています。必要：", L"Falta espacio en el disco. Se necesitan "}}},
    {"disco", {{L"Falta na pasta USRDIR do jogo: ", L"Missing from the game's USRDIR folder: ", L"USRDIRに見つかりません：", L"Falta en la carpeta USRDIR del juego: "}}},
    {"versao", {{L"Este EBOOT.elf não é o da versão BLES00452 1.00, a única que funciona hoje.", L"This EBOOT.elf is not from BLES00452 1.00, the only version that works today.", L"このEBOOT.elfはBLES00452 1.00のものではありません。現在はこの版のみ対応です。", L"Este EBOOT.elf no es de BLES00452 1.00, la única versión que funciona hoy."}}},
    {"aberto", {{L"Feche o jogo e tente de novo: ", L"Close the game and try again: ", L"ゲームを終了して再試行してください：", L"Cierra el juego e inténtalo de nuevo: "}}},
    {"pasta", {{L"Não consegui criar a pasta de trabalho.", L"Could not create the working folder.", L"作業フォルダーを作成できませんでした。", L"No se pudo crear la carpeta de trabajo."}}},
    {"", {{L"A preparação falhou. O motivo está em Extras > Relatórios.", L"The preparation failed. The reason is in Extras > Logs.", L"準備に失敗しました。原因は「その他」>「ログ」にあります。", L"La preparación falló. El motivo está en Extras > Registros."}}}};
enum { B_PREP = 54, B_PREPCANCEL };

static struct { bool on = false, stopped = false; float pct = 0; std::string step, detail, fail; HANDLE job = nullptr; ULONGLONG since = 0; } prep;

static std::string first_line(const fs::path& p) { auto l = read_lines(p); return l.empty() ? std::string() : l[0]; }
static bool can_prepare() { std::error_code ec; return fs::exists(home / L"preparo" / L"fonte" / L"ID", ec) && fs::exists(home / L"preparo" / L"python" / L"python.exe", ec); }
static bool game_built() { std::error_code ec; return fs::exists(home / L"Disgaea3Recomp.exe", ec); }
/* A game built here by an older version. One that came ready made has no pronto.txt and is left alone. */
static bool game_outdated()
{
    if (!game_built() || !can_prepare()) return false;
    const std::string made = first_line(home / L"preparo" / L"pronto.txt");
    return !made.empty() && made != first_line(home / L"preparo" / L"fonte" / L"ID");
}
static bool need_prepare() { return !game_built() && can_prepare(); }

struct PrepLine { bool end; DWORD code; std::string text; };
static DWORD WINAPI prep_reader(LPVOID arg)
{
    HANDLE* h = (HANDLE*)arg; std::string l; char b[4096]; DWORD n = 0;
    while (ReadFile(h[0], b, sizeof b, &n, nullptr) && n)
        for (DWORD i = 0; i < n; i++) { if (b[i] != '\n') { if (b[i] != '\r') l += b[i]; continue; }
            if (l.rfind("@", 0) == 0) PostMessageW(wnd, WM_APP + 2, 0, (LPARAM)new PrepLine{false, 0, l}); l.clear(); }
    DWORD code = 1; WaitForSingleObject(h[1], INFINITE); GetExitCodeProcess(h[1], &code);
    CloseHandle(h[0]); CloseHandle(h[1]); delete[] h;
    PostMessageW(wnd, WM_APP + 2, 0, (LPARAM)new PrepLine{true, code, {}}); return 0;
}
static void prepare()
{
    if (prep.on || running) return;
    if (eboot.empty()) { pick_folder(); if (eboot.empty()) return; }
    SECURITY_ATTRIBUTES sa{sizeof sa, nullptr, TRUE}; HANDLE r = nullptr, w = nullptr, nul = CreateFileW(L"NUL", GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, &sa, OPEN_EXISTING, 0, nullptr);
    if (!CreatePipe(&r, &w, &sa, 0)) { CloseHandle(nul); say(tFail.get()); return; }
    SetHandleInformation(r, HANDLE_FLAG_INHERIT, 0);
    for (auto v : {L"PYTHONHOME", L"PYTHONPATH", L"PYTHONSTARTUP"}) SetEnvironmentVariableW(v, nullptr);
    STARTUPINFOW si{}; si.cb = sizeof si; si.dwFlags = STARTF_USESTDHANDLES; si.hStdInput = nul; si.hStdOutput = si.hStdError = w; PROCESS_INFORMATION pi{};
    const fs::path py = home / L"preparo" / L"python" / L"python.exe", script = home / L"preparo" / L"fonte" / L"d3" / L"tools" / L"preparar.py";
    std::wstring cmd = L"\"" + py.wstring() + L"\" -X utf8 \"" + script.wstring() + L"\" . \"" + eboot.wstring() + L"\"";
    HANDLE job = CreateJobObjectW(nullptr, nullptr); JOBOBJECT_EXTENDED_LIMIT_INFORMATION li{}; li.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
    SetInformationJobObject(job, JobObjectExtendedLimitInformation, &li, sizeof li);
    const BOOL ok = CreateProcessW(py.c_str(), &cmd[0], nullptr, nullptr, TRUE, CREATE_NO_WINDOW | CREATE_SUSPENDED | BELOW_NORMAL_PRIORITY_CLASS, nullptr, home.c_str(), &si, &pi);
    const DWORD error = GetLastError(); CloseHandle(w); CloseHandle(nul);
    if (!ok) { CloseHandle(r); CloseHandle(job); say(tFail.get() + std::to_wstring(error)); return; }
    AssignProcessToJobObject(job, pi.hProcess); ResumeThread(pi.hThread); CloseHandle(pi.hThread);
    prep = {}; prep.on = true; prep.step = "conferir"; prep.job = job; prep.since = GetTickCount64(); status_until = 0;
    SetThreadExecutionState(ES_CONTINUOUS | ES_SYSTEM_REQUIRED);                    /* the PC does not go to sleep half way */
    CloseHandle(CreateThread(nullptr, 0, prep_reader, new HANDLE[2]{r, pi.hProcess}, 0, nullptr));
    page = 0; hot = -1; repaint();
}
static void stop_prepare() { if (prep.on) { prep.stopped = true; TerminateJobObject(prep.job, 1); } }
static std::wstring prep_text(const PrepName* t, size_t n, const std::string& id)
{ for (size_t i = 0; i < n; i++) if (id == t[i].id || i + 1 == n) return t[i].t.get(); return {}; }
static void prep_event(const PrepLine& l)
{
    if (l.end) {
        prep.on = false; CloseHandle(prep.job); prep.job = nullptr; SetThreadExecutionState(ES_CONTINUOUS); FLASHWINFO f{sizeof f, wnd, FLASHW_ALL | FLASHW_TIMERNOFG, 0, 0}; FlashWindowEx(&f);
        if (prep.stopped) { prep.fail.clear(); say(tPrepStopped.get()); }
        else if (l.code == 0 && game_built()) { prep.fail.clear(); refresh_saves(); say(tPrepDone.get()); }
        else if (prep.fail.empty()) prep.fail = "interno";
        repaint(); return;
    }
    std::istringstream in(l.text); std::string tag, a, b, rest; in >> tag;
    if (tag == "@@") { in >> a >> b; std::getline(in >> std::ws, rest); prep.pct = std::clamp((float)atof(a.c_str()), 0.f, 100.f); prep.step = b; prep.detail = rest; }
    else if (tag == "@!") { in >> a; std::getline(in >> std::ws, rest); prep.fail = a; prep.detail = rest; }
    repaint();
}
/* The card at the bottom of Home while the game is not built yet. True: it was drawn. */
static bool paint_prepare(Graphics& g)
{
    const RectF go(W - 16 - 22 - 236, H - 146, 236, 66); const float x = CX + 22, y = H - 160, w = CW - 300;
    if (prep.on) {
        text(g, tPrepTitle.get(), RectF(x, y, w, 20), 13, accent());
        text(g, prep_text(kPrepStep, std::size(kPrepStep), prep.step), RectF(x, y + 24, w, 28), 18, ink());
        const RectF bar(x, y + 64, w, 14); d2glass::round(g, bar, 7, Color(light ? 70 : 60, light ? 90 : 255, light ? 60 : 255, light ? 120 : 255), Color(light ? 40 : 30, light ? 90 : 255, light ? 60 : 255, light ? 120 : 255));
        RectF fill = bar; fill.Width = std::max(14.f, bar.Width * prep.pct / 100); d2glass::round(g, fill, 7, Color(255, 255, 104, 176), Color(255, 158, 66, 236)); d2glass::edge(g, bar, 7, Color(90, 255, 255, 255), Color(40, 255, 255, 255), 1);
        wchar_t b[64]; const ULONGLONG s = (GetTickCount64() - prep.since) / 1000; swprintf(b, 64, L"%d%%   •   %llu:%02llu", (int)prep.pct, s / 60, s % 60);
        text(g, b + (prep.detail.empty() ? std::wstring() : L"   •   " + widen(prep.detail)), RectF(x, y + 84, w, 24), 14, ink2(), StringAlignmentNear, FontStyleRegular);
        pill(g, B_PREPCANCEL, go, tPrepCancel.get(), 18, false); return true;
    }
    if (!need_prepare() && prep.fail.empty()) return false;
    text(g, L"Disgaea 3", RectF(x, y, w, 20), 13, accent());
    std::wstring m = tPrepWhat.get(); if (!prep.fail.empty()) { m = prep_text(kPrepFail, std::size(kPrepFail), prep.fail); if (prep.fail == "espaco" || prep.fail == "disco" || prep.fail == "aberto") m += widen(prep.detail); }
    { FontFamily fam(lang == JA ? L"Yu Gothic UI" : L"Segoe UI"); Font f(fam.IsAvailable() ? &fam : FontFamily::GenericSansSerif(), 16, FontStyleRegular, UnitPixel); SolidBrush c(ink()); g.DrawString(m.c_str(), -1, &f, RectF(x, y + 26, w, 84), nullptr, &c); }
    pill(g, B_PREP, go, tPrep.get(), 24, true, !running); return true;
}
