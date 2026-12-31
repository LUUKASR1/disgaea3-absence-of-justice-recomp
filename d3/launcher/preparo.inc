/* Building the game on the player's PC (included by launcher.cpp). preparo\fonte holds this version's source and preparo\python a portable
 * Python; preparar.py downloads the compiler, converts the player's own EBOOT.elf and compiles. This side only starts it and shows how it goes. */
static const T4
    tPrep{{L"PREPARAR", L"PREPARE", L"準備する", L"PREPARAR"}},
    tPrepUpdate{{L"Atualizar o jogo para a ", L"Update the game to ", L"ゲームを更新：", L"Actualizar el juego a la "}},
    tPrepTitle{{L"Preparando o jogo", L"Preparing the game", L"ゲームを準備中", L"Preparando el juego"}},
    tPrepWhat{{L"Primeira vez: o jogo é montado neste PC a partir do seu disco. Baixa cerca de 340 MB e leva alguns minutos.",
               L"First time: the game is built on this PC from your own disc. It downloads about 340 MB and takes a few minutes.",
               L"初回のみ：お手持ちのディスクからこのPC上でゲームを構築します。約340MBをダウンロードし、数分かかります。",
               L"Primera vez: el juego se crea en este PC a partir de tu disco. Descarga unos 340 MB y tarda unos minutos."}},
    tPrepCancel{{L"Cancelar", L"Cancel", L"キャンセル", L"Cancelar"}},
    tPrepStopped{{L"Preparação interrompida. Ela continua de onde parou.", L"Preparation stopped. It resumes where it left off.", L"準備を中断しました。次回は続きから再開します。", L"Preparación detenida. Continuará donde quedó."}},
    tPrepDone{{L"Tudo pronto. Bom jogo!", L"All set. Have fun!", L"準備完了。お楽しみください！", L"Todo listo. ¡A jugar!"}},
    tPrepQuit{{L"O jogo ainda está sendo preparado. Fechar mesmo assim?\nA preparação continua de onde parou na próxima vez.",
               L"The game is still being prepared. Close anyway?\nIt resumes where it left off next time.",
               L"ゲームの準備中です。終了しますか？\n次回は続きから再開します。",
               L"El juego aún se está preparando. ¿Cerrar de todos modos?\nLa próxima vez continuará donde quedó."}},
    tKeyPick{{L"Escolha a chave do seu disco (.dkey)", L"Choose your disc's key (.dkey)", L"ディスクのキー（.dkey）を選択", L"Elige la clave de tu disco (.dkey)"}},
    tKeyOk{{L"Chave recebida. Clique em PREPARAR.", L"Key received. Click PREPARE.", L"キーを受け取りました。「準備する」を押してください。", L"Clave recibida. Pulsa PREPARAR."}},
    tKeyBad{{L"Esse arquivo não é uma chave de disco (.dkey ou .key).", L"That file is not a disc key (.dkey or .key).", L"ディスクキー（.dkeyまたは.key）ではありません。", L"Ese archivo no es una clave de disco (.dkey o .key)."}};
static const T4
    tVer300{{L"Instalar a sua atualização", L"Install your update", L"お持ちの更新を適用：", L"Instalar tu actualización"}},
    tVer100{{L"Voltar para a versão 1.00", L"Go back to version 1.00", L"バージョン1.00に戻す", L"Volver a la versión 1.00"}},
    tHd{{L"Retratos e interface em HD", L"HD portraits and interface", L"HDの顔グラフィックとUI", L"Retratos e interfaz en HD"}},
    tHdAdd{{L"Opcional: criar neste PC, a partir do disco", L"Optional: made on this PC, from your disc", L"任意：ディスクからこのPCで作成", L"Opcional: se crean en este PC, desde tu disco"}},
    tHdDone{{L"Prontos. Troque em Opções > Vídeo", L"Ready. Switch in Options > Video", L"準備済み（オプション > 映像で切替）", L"Listos. Cambia en Opciones > Vídeo"}},
    tHdWant{{L"Incluir imagens em HD (opcional)", L"Include HD pictures (optional)", L"HD画像も作成する（任意）", L"Incluir imágenes en HD (opcional)"}},
    tHdCost{{L"Mais 45 MB e alguns minutos. Pede placa com Vulkan", L"45 MB more and a few minutes. Needs a Vulkan GPU", L"追加45MBと数分。Vulkan対応GPUが必要", L"45 MB más y unos minutos. Requiere GPU con Vulkan"}},
    tHdFail{{L"Não deu para criar as imagens em HD (a placa precisa de Vulkan). O jogo funciona com as originais.", L"The HD pictures could not be made (the GPU needs Vulkan). The game works with the original ones.",
             L"HD画像を作成できませんでした（Vulkan対応GPUが必要）。元の画像で遊べます。", L"No se pudieron crear las imágenes en HD (la GPU necesita Vulkan). El juego funciona con las originales."}},
    tHdPack{{L"Para criar as imagens, use a pasta PORT do pacote do GitHub.", L"To make the pictures, use the PORT folder of the GitHub package.", L"画像の作成にはGitHubパッケージのPORTフォルダーが必要です。", L"Para crear las imágenes, usa la carpeta PORT del paquete de GitHub."}},
    tPack{{L"Pack HD do Vita (Vita3K)", L"Vita HD pack (Vita3K)", L"VitaのHDパック（Vita3K）", L"Pack HD de Vita (Vita3K)"}},
    tPackAdd{{L"Opcional: escolha o .zip ou .rar (PCSB00098)", L"Optional: choose the .zip or .rar (PCSB00098)", L"任意：.zipまたは.rarを選択（PCSB00098）", L"Opcional: elige el .zip o .rar (PCSB00098)"}},
    tPackDone{{L"Pronto. Ligue ou desligue em Opções > Vídeo", L"Ready. Switch it in Options > Video", L"準備済み（オプション > 映像で切替）", L"Listo. Actívalo en Opciones > Vídeo"}},
    tPackPick{{L"Escolha o pack de texturas do Disgaea 3 para o Vita3K", L"Choose the Disgaea 3 texture pack for Vita3K", L"Vita3K用ディスガイア3テクスチャパックを選択", L"Elige el pack de texturas de Disgaea 3 para Vita3K"}},
    tPackBad{{L"Não consegui abrir esse arquivo. Se for .rar, extraia e compacte a pasta em .zip.", L"That file could not be opened. If it is a .rar, extract it and pack the folder as a .zip.", L"ファイルを開けませんでした。.rarの場合は展開して.zipにしてください。", L"No se pudo abrir ese archivo. Si es un .rar, extráelo y comprime la carpeta en .zip."}},
    tPackNone{{L"Esse pack não tem sprites do Disgaea 3 para o Vita3K (PCSB00098).", L"That pack has no Disgaea 3 sprites for Vita3K (PCSB00098).", L"このパックにはディスガイア3（PCSB00098）のスプライトがありません。", L"Ese pack no tiene sprites de Disgaea 3 para Vita3K (PCSB00098)."}},
    tPrepFile{{L"Escolha a ISO do seu disco ou o EBOOT.BIN", L"Choose your disc's ISO or EBOOT.BIN", L"ディスクのISOまたはEBOOT.BINを選択", L"Elige la ISO de tu disco o el EBOOT.BIN"}},
    tPrepIso{{L"Encontrei a ISO do jogo. Ela é extraída aqui (cerca de 3 GB) e o jogo é montado neste PC. Baixa cerca de 340 MB.",
              L"Found the game's ISO. It is extracted here (about 3 GB) and the game is built on this PC. It downloads about 340 MB.",
              L"ゲームのISOが見つかりました。ここに展開し（約3GB）、このPC上でゲームを構築します。約340MBをダウンロードします。",
              L"Encontré la ISO del juego. Se extrae aquí (unos 3 GB) y el juego se crea en este PC. Descarga unos 340 MB."}},
    tPrepDrop{{L"Clique em PREPARAR para escolher a ISO, ou arraste-a para cá.", L"Click PREPARE to choose the ISO, or drag it here.", L"「準備する」でISOを選択するか、ここにドラッグしてください。", L"Pulsa PREPARAR para elegir la ISO, o arrástrala aquí."}},
    tNoFile{{L"Use a ISO do Disgaea 3 ou o EBOOT.BIN.", L"Use the Disgaea 3 ISO or EBOOT.BIN.", L"Disgaea 3のISOまたはEBOOT.BINを使ってください。", L"Usa la ISO de Disgaea 3 o el EBOOT.BIN."}};
struct PrepName { const char* id; T4 t; };
static const PrepName kPrepStep[] = {
    {"conferir", {{L"Conferindo o jogo", L"Checking the game", L"ゲームを確認中", L"Comprobando el juego"}}},
    {"iso", {{L"Extraindo o jogo da ISO", L"Extracting the game from the ISO", L"ISOからゲームを展開中", L"Extrayendo el juego de la ISO"}}},
    {"copiar", {{L"Copiando o jogo", L"Copying the game", L"ゲームをコピー中", L"Copiando el juego"}}},
    {"abrir", {{L"Abrindo os programas do seu disco", L"Opening the programs of your disc", L"ディスクのプログラムを開いています", L"Abriendo los programas de tu disco"}}},
    {"baixar", {{L"Baixando as ferramentas", L"Downloading the tools", L"ツールをダウンロード中", L"Descargando las herramientas"}}},
    {"extrair", {{L"Extraindo as ferramentas", L"Extracting the tools", L"ツールを展開中", L"Extrayendo las herramientas"}}},
    {"sdk", {{L"Montando o SDK", L"Setting up the SDK", L"SDKを準備中", L"Montando el SDK"}}},
    {"gerar", {{L"Convertendo o código do seu disco", L"Converting the code from your disc", L"ディスクのコードを変換中", L"Convirtiendo el código de tu disco"}}},
    {"configurar", {{L"Configurando", L"Configuring", L"設定中", L"Configurando"}}},
    {"compilar", {{L"Compilando. É a parte mais demorada", L"Compiling. This is the longest part", L"コンパイル中（最も時間がかかります）", L"Compilando. Es la parte más larga"}}},
    {"imagens", {{L"Desenhando os textos em português", L"Drawing the Portuguese texts", L"ポルトガル語の画像を作成中", L"Dibujando los textos en portugués"}}},
    {"pack", {{L"Preparando o pack HD do Vita", L"Preparing the Vita HD pack", L"VitaのHDパックを準備中", L"Preparando el pack HD de Vita"}}},
    {"hd", {{L"Ampliando as imagens em HD com a sua placa", L"Enlarging the HD pictures with your GPU", L"GPUでHD画像を作成中", L"Ampliando las imágenes en HD con tu GPU"}}},
    {"instalar", {{L"Finalizando", L"Finishing", L"仕上げ中", L"Finalizando"}}}};
static const PrepName kPrepFail[] = {
    {"internet", {{L"O download falhou. Confira a internet e tente de novo.", L"The download failed. Check the internet and try again.", L"ダウンロードに失敗しました。接続を確認して再試行してください。", L"La descarga falló. Comprueba internet e inténtalo de nuevo."}}},
    {"espaco", {{L"Falta espaço no disco. São necessários ", L"Not enough disk space. Needed: ", L"ディスクの空き容量が不足しています。必要：", L"Falta espacio en el disco. Se necesitan "}}},
    {"disco", {{L"Falta na pasta USRDIR do jogo: ", L"Missing from the game's USRDIR folder: ", L"USRDIRに見つかりません：", L"Falta en la carpeta USRDIR del juego: "}}},
    {"versao", {{L"Este EBOOT.elf não é o do disco 1.00 europeu (BLES00452) nem do americano (BLUS30181).", L"This EBOOT.elf is not from the European (BLES00452) or American (BLUS30181) 1.00 disc.", L"このEBOOT.elfは欧州版（BLES00452）または北米版（BLUS30181）1.00のものではありません。", L"Este EBOOT.elf no es del disco 1.00 europeo (BLES00452) ni del americano (BLUS30181)."}}},
    {"iso", {{L"Não consegui ler essa ISO. Ela está incompleta ou não é um disco de PS3.", L"Could not read that ISO. It is incomplete or not a PS3 disc.", L"このISOを読み込めません。不完全か、PS3のディスクではありません。", L"No se pudo leer esa ISO. Está incompleta o no es un disco de PS3."}}},
    {"atualizacao", {{L"Na pasta atualizacao faltam, ou ainda estão protegidos: ", L"In the atualizacao folder, missing or still protected: ", L"atualizacaoフォルダーにないか、保護されたままです：", L"En la carpeta atualizacao faltan, o siguen protegidos: "}}},
    {"versao300", {{L"O EBOOT.elf da pasta atualizacao não é o da atualização 3.00 (europeia) ou 2.30 (americana).", L"The EBOOT.elf in the atualizacao folder is not from the 3.00 (European) or 2.30 (American) update.", L"atualizacaoのEBOOT.elfは更新3.00（欧州版）または2.30（北米版）のものではありません。", L"El EBOOT.elf de la carpeta atualizacao no es de la actualización 3.00 (europea) o 2.30 (americana)."}}},
    {"isocifrada", {{L"Essa ISO está cifrada. Falta a chave do seu disco (.dkey): clique em PREPARAR para escolhê-la, ou arraste-a para cá.", L"That ISO is encrypted. It needs your disc's key (.dkey): click PREPARE to choose it, or drag it here.", L"このISOは暗号化されています。ディスクのキー（.dkey）が必要です。「準備する」で選択するか、ここにドラッグしてください。", L"Esa ISO está cifrada. Falta la clave de tu disco (.dkey): pulsa PREPARAR para elegirla, o arrástrala aquí."}}},
    {"chave", {{L"Essa chave não abre esta ISO. Use a chave (.dkey) feita do mesmo disco.", L"That key does not open this ISO. Use the key (.dkey) made from the same disc.", L"このキーではISOを開けません。同じディスクから作成したキー（.dkey）を使ってください。", L"Esa clave no abre esta ISO. Usa la clave (.dkey) hecha del mismo disco."}}},
    {"isoversao", {{L"Essa ISO não é do disco europeu (BLES00452) nem do americano (BLUS30181).", L"That ISO is not the European (BLES00452) or American (BLUS30181) disc.", L"このISOは欧州版（BLES00452）でも北米版（BLUS30181）でもありません。", L"Esa ISO no es del disco europeo (BLES00452) ni del americano (BLUS30181)."}}},
    {"abrir", {{L"Não consegui abrir os programas do disco. Instale o Microsoft Visual C++ 2015-2022 (x64) e tente de novo, ou ponha ao lado da ISO, já abertos: ", L"Could not open the disc's programs. Install Microsoft Visual C++ 2015-2022 (x64) and try again, or put these next to the ISO, already decrypted: ", L"ディスクのプログラムを開けませんでした。Microsoft Visual C++ 2015-2022（x64）をインストールして再試行するか、復号済みの次のファイルをISOの隣に置いてください：", L"No se pudieron abrir los programas del disco. Instala Microsoft Visual C++ 2015-2022 (x64) e inténtalo de nuevo, o pon junto a la ISO, ya descifrados: "}}},
    {"aberto", {{L"Feche o jogo e tente de novo: ", L"Close the game and try again: ", L"ゲームを終了して再試行してください：", L"Cierra el juego e inténtalo de nuevo: "}}},
    {"pasta", {{L"Não consegui criar a pasta de trabalho.", L"Could not create the working folder.", L"作業フォルダーを作成できませんでした。", L"No se pudo crear la carpeta de trabajo."}}},
    {"", {{L"A preparação falhou. O motivo está em Extras > Relatórios.", L"The preparation failed. The reason is in Extras > Logs.", L"準備に失敗しました。原因は「その他」>「ログ」にあります。", L"La preparación falló. El motivo está en Extras > Registros."}}}};
enum { B_PREP = 54, B_PREPCANCEL, B_HD, B_HDWANT, B_PACK };

static struct { bool on = false, stopped = false; float pct = 0; std::string step, detail, fail; HANDLE job = nullptr; ULONGLONG since = 0; } prep;

static std::string first_line(const fs::path& p) { auto l = read_lines(p); return l.empty() ? std::string() : l[0]; }
static bool can_prepare() { std::error_code ec; return fs::exists(home / L"preparo" / L"fonte" / L"ID", ec) && fs::exists(home / L"preparo" / L"python" / L"python.exe", ec); }
static bool game_built() { std::error_code ec; return fs::exists(home / L"Disgaea3Recomp.exe", ec); }
static fs::path iso, iso_bad;                                             /* iso_bad: refused, so the next click asks for another */
static fs::path disc;                                                     /* USRDIR of a disc folder whose EBOOT.elf is still to be made from EBOOT.BIN */
static fs::path disc_key; static bool want_key = false;                   /* the player's .dkey for an encrypted ISO; want_key: the next click asks for it */
/* The entry point of a decrypted EBOOT.elf tells which game it is. 0: not one. */
static uint32_t elf_entry(const fs::path& p)
{
    unsigned char b[32] = {}; std::ifstream f(p, std::ios::binary); f.read((char*)b, sizeof b);
    return f && !memcmp(b, "\x7f" "ELF", 4) ? (uint32_t)b[28] << 24 | (uint32_t)b[29] << 16 | (uint32_t)b[30] << 8 | b[31] : 0;
}
/* 1 European disc (BLES00452), 2 American disc (BLUS30181), 0 something else. Sector 1 of a PS3 disc names the game. */
static int iso_region(const fs::path& p)
{
    char b[48] = {}; std::ifstream f(p, std::ios::binary); f.seekg(2048); f.read(b, sizeof b);
    if (!f || memcmp(b, "PlayStation3", 12)) return 0;
    return !memcmp(b + 16, "BLES-00452", 10) ? 1 : !memcmp(b + 16, "BLUS-30181", 10) ? 2 : 0;
}
/* The same for an extracted game: its PS3_GAME folder. */
static int folder_region(const fs::path& ps3_game)
{
    std::ifstream f(ps3_game / L"PARAM.SFO", std::ios::binary); const std::string s{std::istreambuf_iterator<char>(f), {}};
    return s.find("BLES00452") != std::string::npos ? 1 : s.find("BLUS30181") != std::string::npos ? 2 : 0;
}
static bool find_disc(const fs::path& base)
{
    std::error_code ec;
    for (const fs::path& p : {base / L"PS3_GAME" / L"USRDIR", base / L"USRDIR", base})
        if (fs::exists(p / L"EBOOT.BIN", ec) && fs::is_directory(p / L"Data", ec) && folder_region(p.parent_path())) { disc = fs::absolute(p, ec).lexically_normal(); return true; }
    return false;
}
static bool american() { return !eboot.empty() ? elf_entry(eboot) == 0x2603F8 : !disc.empty() ? folder_region(disc.parent_path()) == 2 : iso_region(iso) == 2; }
/* The player's own update for this disc, in "atualizacao" next to the launcher: its decrypted EBOOT.elf tells. Looked up again at most every 3 seconds. */
static bool has_update()
{
    static ULONGLONG when = 0; static bool found = false;
    if (when && GetTickCount64() - when < 3000) return found;
    when = GetTickCount64(); found = false; std::error_code ec; const uint32_t want = american() ? 0x2B0510 : 0x2A0528;
    for (auto it = fs::recursive_directory_iterator(home / L"atualizacao", fs::directory_options::skip_permission_denied, ec); !ec && it != fs::recursive_directory_iterator(); it.increment(ec))
        if (!_wcsnicmp(it->path().filename().c_str(), L"EBOOT", 5) && it->is_regular_file(ec) && elf_entry(it->path()) == want) return found = true;
    return found;
}
static std::string wanted_build()
{
    const char* kind = american() ? has_update() ? " usa230" : " usa" : has_update() ? " 300" : "";
    return first_line(home / L"preparo" / L"fonte" / L"ID") + kind;
}
/* A game built here by an older version. One that came ready made has no pronto.txt and is left alone. */
static bool game_outdated()
{
    if (!game_built() || !can_prepare()) return false;
    const std::string made = first_line(home / L"preparo" / L"pronto.txt");
    return !made.empty() && made != wanted_build();
}
static std::wstring update_label()
{
    if (has_update() && !built_update()) return tVer300.get() + std::wstring(american() ? L" 2.30" : L" 3.00");
    if (!has_update() && built_update()) return tVer100.get();
    return tPrepUpdate.get() + widen(D3_PORT_VERSION);
}
static bool have_hd() { std::error_code ec; for (auto n : {L"retratos.d3p", L"hud.d3p", L"bustos.d3p"}) if (!fs::exists(home / L"texturas" / n, ec)) return false; return true; }
static bool need_prepare() { return !game_built() && can_prepare(); }

/* The player's disc image: one lying next to the launcher is found by itself. */
static bool is_iso(const fs::path& p) { return _wcsicmp(p.extension().c_str(), L".iso") == 0; }
static void find_iso()
{
    std::error_code ec; if (!iso.empty() && fs::exists(iso, ec)) return;
    iso.clear();
    for (const fs::path& d : {home, home.parent_path()})
        for (auto& e : fs::directory_iterator(d, fs::directory_options::skip_permission_denied, ec))
            if (is_iso(e.path()) && e.path() != iso_bad && iso_region(e.path())) { iso = e.path(); return; }
}
static bool is_key(const fs::path& p) { return _wcsicmp(p.extension().c_str(), L".dkey") == 0 || _wcsicmp(p.extension().c_str(), L".key") == 0; }
static bool use_file(const fs::path& p)
{
    std::error_code ec; const bool file = fs::is_regular_file(p, ec);
    if (file && is_key(p)) { disc_key = p; want_key = false; prep.fail.clear(); say(tKeyOk.get()); return true; }
    if (file && is_iso(p)) { iso = p; eboot.clear(); disc.clear(); disc_key.clear(); want_key = false; prep.fail.clear(); return true; }
    const bool program = file && (_wcsicmp(p.filename().c_str(), L"EBOOT.elf") == 0 || _wcsicmp(p.filename().c_str(), L"EBOOT.BIN") == 0);
    if (file && !program) return false;
    const fs::path base = file ? p.parent_path() : p;
    if (find_game(base)) { iso.clear(); disc.clear(); write_paths(); load_art(); prep.fail.clear(); return true; }
    if (find_disc(base)) { iso.clear(); eboot.clear(); prep.fail.clear(); return true; }
    return false;
}
static bool pick_key()
{
    IFileOpenDialog* d = nullptr; bool ok = false;
    if (FAILED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&d)))) return false;
    const COMDLG_FILTERSPEC types[] = {{L"Disc key (*.dkey, *.key)", L"*.dkey;*.key"}};
    DWORD o = 0; d->GetOptions(&o); d->SetOptions(o | FOS_FORCEFILESYSTEM | FOS_FILEMUSTEXIST); d->SetTitle(tKeyPick.get()); d->SetFileTypes(1, types);
    IShellItem* it = nullptr; PWSTR p = nullptr;
    if (SUCCEEDED(d->Show(wnd)) && SUCCEEDED(d->GetResult(&it))) {
        if (SUCCEEDED(it->GetDisplayName(SIGDN_FILESYSPATH, &p))) { if (is_key(p)) ok = use_file(p); else say(tKeyBad.get()); CoTaskMemFree(p); }
        it->Release(); }
    d->Release(); return ok;
}
static bool pick_file()
{
    IFileOpenDialog* d = nullptr; bool ok = false;
    if (FAILED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&d)))) return false;
    const COMDLG_FILTERSPEC types[] = {{L"Disgaea 3 (*.iso, EBOOT.BIN, EBOOT.elf)", L"*.iso;EBOOT.BIN;EBOOT.elf"}};
    DWORD o = 0; d->GetOptions(&o); d->SetOptions(o | FOS_FORCEFILESYSTEM | FOS_FILEMUSTEXIST); d->SetTitle(tPrepFile.get()); d->SetFileTypes(1, types);
    IShellItem* it = nullptr;
    if (SUCCEEDED(d->Show(wnd)) && SUCCEEDED(d->GetResult(&it))) {
        PWSTR p = nullptr;
        if (SUCCEEDED(it->GetDisplayName(SIGDN_FILESYSPATH, &p))) { ok = use_file(p); if (!ok) say(tNoFile.get()); CoTaskMemFree(p); }
        it->Release();
    }
    d->Release(); return ok;
}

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
static void run_python(const wchar_t* script, const std::wstring& args, const char* step);
/* What preparar.py is asked for. disc_copy: the ISO or folder to take the game from, or nothing when PS3_GAME is in place already. */
static std::wstring prepare_args(const fs::path& elf, const fs::path& disc_copy, const wchar_t* more)
{
    auto quoted = [](const fs::path& p) { std::wstring w = p.wstring(); while (!w.empty() && w.back() == L'\\') w.pop_back(); return L" \"" + w + L"\""; };
    std::wstring a = L"." + quoted(elf); if (!disc_copy.empty()) a += quoted(disc_copy);
    if (!disc_copy.empty() && !disc_key.empty()) a += L" \"--chave=" + disc_key.wstring() + L"\"";
    return a + more;
}
static void prepare(bool only_hd = false)
{
    if (prep.on || running) return;
    std::error_code ec;
    if (!eboot.empty() && !fs::exists(eboot, ec)) eboot.clear();
    if (eboot.empty() && !find_game(home)) find_game(home.parent_path());
    if (eboot.empty() && iso.empty() && disc.empty() && !find_disc(home)) find_disc(home.parent_path());
    if (eboot.empty() && disc.empty()) { find_iso(); if (iso.empty() && !pick_file()) return; }
    if (eboot.empty() && disc.empty() && want_key && !pick_key()) return;
    const bool from_iso = eboot.empty() && disc.empty(); const fs::path elf = !eboot.empty() ? eboot : (from_iso ? home / L"PS3_GAME" / L"USRDIR" : disc) / L"EBOOT.elf";
    run_python(L"preparar.py", prepare_args(elf, from_iso ? iso : fs::path(), only_hd ? L" --so-hd" : num("launcher_hd", 0) ? L" --hd" : L""), "conferir");
}
/* Starts one of the Python tools with its output in a pipe. 0, or the Windows error. Closing the job ends everything it started. */
static DWORD start_python(const wchar_t* tool, const std::wstring& args, HANDLE& r, HANDLE& job, HANDLE& process)
{
    SECURITY_ATTRIBUTES sa{sizeof sa, nullptr, TRUE}; HANDLE w = nullptr, nul = CreateFileW(L"NUL", GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, &sa, OPEN_EXISTING, 0, nullptr);
    if (!CreatePipe(&r, &w, &sa, 0)) { const DWORD e = GetLastError(); CloseHandle(nul); return e; }
    SetHandleInformation(r, HANDLE_FLAG_INHERIT, 0);
    for (auto v : {L"PYTHONHOME", L"PYTHONPATH", L"PYTHONSTARTUP"}) SetEnvironmentVariableW(v, nullptr);
    STARTUPINFOW si{}; si.cb = sizeof si; si.dwFlags = STARTF_USESTDHANDLES; si.hStdInput = nul; si.hStdOutput = si.hStdError = w; PROCESS_INFORMATION pi{};
    const fs::path py = home / L"preparo" / L"python" / L"python.exe", script = home / L"preparo" / L"fonte" / L"d3" / L"tools" / tool;
    std::wstring cmd = L"\"" + py.wstring() + L"\" -X utf8 \"" + script.wstring() + L"\" " + args;
    job = CreateJobObjectW(nullptr, nullptr); JOBOBJECT_EXTENDED_LIMIT_INFORMATION li{}; li.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
    SetInformationJobObject(job, JobObjectExtendedLimitInformation, &li, sizeof li);
    const BOOL ok = CreateProcessW(py.c_str(), &cmd[0], nullptr, nullptr, TRUE, CREATE_NO_WINDOW | CREATE_SUSPENDED | BELOW_NORMAL_PRIORITY_CLASS, nullptr, home.c_str(), &si, &pi);
    const DWORD error = GetLastError(); CloseHandle(w); CloseHandle(nul);
    if (!ok) { CloseHandle(r); CloseHandle(job); return error; }
    AssignProcessToJobObject(job, pi.hProcess); ResumeThread(pi.hThread); CloseHandle(pi.hThread); process = pi.hProcess;
    return 0;
}
static void run_python(const wchar_t* tool, const std::wstring& args, const char* step)
{
    HANDLE r = nullptr, job = nullptr, process = nullptr;
    if (const DWORD e = start_python(tool, args, r, job, process)) { say(tFail.get() + std::to_wstring(e)); return; }
    prep = {}; prep.on = true; prep.step = step; prep.job = job; prep.since = GetTickCount64(); status_until = 0;
    SetThreadExecutionState(ES_CONTINUOUS | ES_SYSTEM_REQUIRED);                    /* the PC does not go to sleep half way */
    CloseHandle(CreateThread(nullptr, 0, prep_reader, new HANDLE[2]{r, process}, 0, nullptr));
    page = 0; hot = -1; repaint();
}
static void make_hd()
{
    if (prep.on || running) return;
    if (have_hd()) say(tHdDone.get()); else if (!can_prepare() || eboot.empty() || !game_built()) say(!can_prepare() ? tHdPack.get() : tPick.get()); else prepare(true);
}
static bool have_pack() { std::error_code ec; return fs::exists(home / L"texturas" / L"vita.d3p", ec); }
/* A texture pack made for the Vita game: it is not ours and does not come with the port, so the player picks the file. */
static void make_pack(fs::path p = {})
{
    if (prep.on || running) return;
    if (!can_prepare()) { say(tHdPack.get()); return; }
    if (p.empty()) {
        IFileOpenDialog* d = nullptr;
        if (FAILED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&d)))) return;
        const COMDLG_FILTERSPEC types[] = {{L"PCSB00098 (*.zip, *.rar, *.7z)", L"*.zip;*.rar;*.7z"}};
        DWORD o = 0; d->GetOptions(&o); d->SetOptions(o | FOS_FORCEFILESYSTEM | FOS_FILEMUSTEXIST); d->SetTitle(tPackPick.get()); d->SetFileTypes(1, types);
        IShellItem* it = nullptr; PWSTR w = nullptr;
        if (SUCCEEDED(d->Show(wnd)) && SUCCEEDED(d->GetResult(&it))) { if (SUCCEEDED(it->GetDisplayName(SIGDN_FILESYSPATH, &w))) { p = w; CoTaskMemFree(w); } it->Release(); }
        d->Release(); if (p.empty()) return;
    }
    run_python(L"pack_vita.py", L"\"" + p.wstring() + L"\" texturas", "pack");
}
static bool is_pack(const fs::path& p)
{
    std::wstring n = p.filename().wstring(), e = p.extension().wstring(); for (auto& c : n) c = (wchar_t)towupper(c); for (auto& c : e) c = (wchar_t)towlower(c);
    return (e == L".zip" || e == L".rar" || e == L".7z") && n.find(L"PCS") != std::wstring::npos;
}
static void stop_prepare() { if (prep.on) { prep.stopped = true; TerminateJobObject(prep.job, 1); } }
static std::wstring prep_text(const PrepName* t, size_t n, const std::string& id)
{ for (size_t i = 0; i < n; i++) if (id == t[i].id || i + 1 == n) return t[i].t.get(); return {}; }
static std::wstring fail_text()
{
    std::wstring m = prep_text(kPrepFail, std::size(kPrepFail), prep.fail);
    if (prep.fail == "espaco" || prep.fail == "disco" || prep.fail == "abrir" || prep.fail == "atualizacao" || prep.fail == "aberto") m += widen(prep.detail);
    return m;
}
static void prep_event(const PrepLine& l)
{
    if (l.end) {
        if (eboot.empty() && ((!disc.empty() && find_game(disc)) || find_game(home))) { disc.clear(); load_art(); }
        if (!eboot.empty()) write_paths();                               /* the build may have changed which saves folder is used */
        prep.on = false; CloseHandle(prep.job); prep.job = nullptr; SetThreadExecutionState(ES_CONTINUOUS); FLASHWINFO f{sizeof f, wnd, FLASHW_ALL | FLASHW_TIMERNOFG, 0, 0}; FlashWindowEx(&f);
        if (prep.stopped) { prep.fail.clear(); say(tPrepStopped.get()); }
        else if (prep.step == "pack") { say(l.code == 0 ? tPackDone.get() : prep.fail == "pacotevazio" ? tPackNone.get() : tPackBad.get()); if (l.code) status_until += 12000; prep.fail.clear(); }
        else if (prep.fail == "hd") { prep.fail.clear(); refresh_saves(); say(tHdFail.get()); status_until += 20000; }
        else if (l.code == 0 && game_built()) { write_paths(); prep.fail.clear(); refresh_saves(); say(tPrepDone.get()); }
        else if (prep.fail.empty()) prep.fail = "interno";
        want_key = prep.fail == "isocifrada" || prep.fail == "chave"; if (want_key) disc_key.clear();
        if (prep.fail == "iso" || prep.fail == "isoversao") { iso_bad = iso; iso.clear(); }
        if (!prep.fail.empty() && game_built()) { const std::wstring m = fail_text(); prep.fail.clear(); say(m); status_until += 24000; }      /* the game that was there still plays */
        repaint(); return;
    }
    std::istringstream in(l.text); std::string tag, a, b, rest; in >> tag;
    if (tag == "@@") { in >> a >> b; std::getline(in >> std::ws, rest); prep.pct = std::clamp((float)atof(a.c_str()), 0.f, 100.f); prep.step = b; prep.detail = rest; }
    else if (tag == "@!") { in >> a; std::getline(in >> std::ws, rest); prep.fail = a; prep.detail = rest; }
    repaint();
}
/* Above the card, before the first preparation: whether to make the HD pictures too. */
static void paint_hd_choice(Graphics& g)
{
    if (have_hd()) return;
    const RectF r(CX, H - 176 - 58, 394, 50); const bool on = num("launcher_hd", 0) != 0, h = add(B_HDWANT, r); soft_box(g, r, 14, h);
    const RectF b(r.X + 14, r.Y + 14, 22, 22); if (on) d2glass::round(g, b, 6, Color(255, 200, 50, 70), Color(255, 124, 24, 40)); d2glass::edge(g, b, 6, on ? Color(235, 240, 195, 94) : Color(140, 90, 98, 114), on ? Color(180, 200, 50, 70) : Color(90, 62, 69, 84), 1.4f);
    if (on) { Pen p(Color(255, 255, 255, 255), 2.6f); p.SetStartCap(LineCapRound); p.SetEndCap(LineCapRound); PointF q[] = {{b.X + 5, b.Y + 11}, {b.X + 9.5f, b.Y + 15.5f}, {b.X + 17, b.Y + 7}}; g.DrawLines(&p, q, 3); }
    text(g, tHdWant.get(), RectF(r.X + 48, r.Y + 5, r.Width - 56, 22), 14, ink()); text(g, tHdCost.get(), RectF(r.X + 48, r.Y + 25, r.Width - 56, 20), 12, ink2(), StringAlignmentNear, FontStyleRegular);
}
/* The card at the bottom of Home while the game is not built yet. True: it was drawn. */
static bool paint_prepare(Graphics& g)
{
    const RectF go(W - 16 - 22 - 236, H - 146, 236, 66); const float x = CX + 22, y = H - 160, w = CW - 300;
    if (prep.on) {
        text(g, tPrepTitle.get(), RectF(x, y, w, 20), 13, accent());
        text(g, prep_text(kPrepStep, std::size(kPrepStep), prep.step), RectF(x, y + 24, w, 28), 18, ink());
        const RectF bar(x, y + 64, w, 14); d2glass::round(g, bar, 7, Color(light ? 70 : 60, light ? 90 : 255, light ? 60 : 255, light ? 120 : 255), Color(light ? 40 : 30, light ? 90 : 255, light ? 60 : 255, light ? 120 : 255));
        RectF fill = bar; fill.Width = std::max(14.f, bar.Width * prep.pct / 100); d2glass::round(g, fill, 7, Color(255, 217, 166, 72), Color(255, 184, 42, 62)); d2glass::edge(g, bar, 7, Color(120, 62, 69, 84), Color(80, 62, 69, 84), 1);
        wchar_t b[64]; const ULONGLONG s = (GetTickCount64() - prep.since) / 1000; swprintf(b, 64, L"%d%%   •   %llu:%02llu", (int)prep.pct, s / 60, s % 60);
        text(g, b + (prep.detail.empty() ? std::wstring() : L"   •   " + widen(prep.detail)), RectF(x, y + 84, w, 24), 14, ink2(), StringAlignmentNear, FontStyleRegular);
        pill(g, B_PREPCANCEL, go, tPrepCancel.get(), 18, false); return true;
    }
    if (!need_prepare() && prep.fail.empty()) return false;
    text(g, L"Disgaea 3", RectF(x, y, w, 20), 13, accent());
    std::wstring m = (eboot.empty() && disc.empty() && !iso.empty() ? tPrepIso : tPrepWhat).get(); if (!prep.fail.empty()) m = fail_text();
    { FontFamily fam(lang == JA ? L"Yu Gothic UI" : L"Segoe UI"); Font f(fam.IsAvailable() ? &fam : FontFamily::GenericSansSerif(), 16, FontStyleRegular, UnitPixel); SolidBrush c(ink()); g.DrawString(m.c_str(), -1, &f, RectF(x, y + 26, w, 84), nullptr, &c); }
    pill(g, B_PREP, go, tPrep.get(), 24, true, !running); return true;
}
