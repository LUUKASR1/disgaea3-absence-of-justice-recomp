/* As mesmas opcoes do painel, linha por linha, para as paginas desenhadas pelo proprio jogo (src/d3_opcoes_nativas.cpp).
 * Incluido por d2_d3d12_options.inc, dentro de d2opt; roda na thread da janela, no relogio dos avisos. */
constexpr int A_NT_PASSO = 299;
static int nt_act[D3_LINHAS], nt_n = 0;
static bool nt_acentos = false;                         /* a letra do jogo so tem acentos com a traducao, escolhida ao abrir */
static ULONGLONG nt_escuta = 0;
static HWND nt_icone = nullptr; static int nt_trofeu = -1;

static const char* nt_ajuda(int act)
{
    if (act >= A_KEY0 && act < A_KEY0 + kKeys) return L("Confirme e aperte a nova tecla. Esc cancela.", "Confirm, then press the new key. Esc cancels.");
    if (act >= A_CH_GEN0) return L("Segure para mudar mais rápido.", "Hold to change it faster.");
    switch (act) {
    case A_LANG: return L("Vale na próxima vez que o jogo abrir.", "Applies the next time the game opens.");
    case A_SPEED: return L("Acelera o jogo; a música continua no ritmo normal.", "Speeds up the game; the music keeps its own pace.");
    case A_FPS: return L("Quadros por segundo, no canto da tela.", "Frames per second, in a corner of the screen.");
    case A_FPSPOS: return L("O canto da tela onde o FPS aparece.", "The corner where the FPS shows.");
    case A_PAUSE: return L("O jogo pausa quando você troca de janela.", "The game pauses when you switch windows.");
    case A_MOVIE: return L("O vídeo que passa ao abrir o jogo.", "The movie shown when the game opens.");
    case A_RESTART: return L("O que não foi salvo se perde.", "Anything not saved is lost.");
    case A_QUIT: return L("Fecha o jogo. O que não foi salvo se perde.", "Closes the game. Anything not saved is lost.");
    case A_MODE: return L("Tela cheia sem bordas ou janela. F11 também troca.", "Borderless full screen or window. F11 also switches.");
    case A_WINSIZE: return L("O tamanho da janela do jogo.", "The size of the game window.");
    case A_OUTRES: case A_SCALE: case A_WIDE: return L("Vale ao sair das opções.", "Applies when you leave the options.");
    case A_UPSCALER: return L("FSR 1.0 com resolução interna até 100%. Vale ao sair.", "FSR 1.0 works up to 100% internal resolution. Applies on leaving.");
    case A_VSYNC: return cfg.vsync == 2 ? L("O monitor segue o jogo. Ligue o G-Sync ou FreeSync no Windows.", "The screen follows the game. Turn G-Sync or FreeSync on in Windows.") : L("Evita cortes na imagem.", "Avoids tearing.");
    case A_PACK: return L("Personagens, cenários e fundos em HD do seu pack do Vita.", "HD characters, scenery and backgrounds from your Vita pack.");
    case A_INTERP: return L("Cria quadros entre os do jogo: movimento mais suave.", "Adds frames between the game's own: smoother motion.");
    case A_RESET: return L("Volta esta página ao padrão.", "Sets this page back to its defaults.");
    case A_SHARPEN: return L("Realça os detalhes.", "Brings out details.");
    case A_SCAN: return L("Linhas de TV antiga.", "The lines of an old TV.");
    case A_MASK: return L("A grade de cores de uma TV antiga.", "The color grid of an old TV.");
    case A_VIGNETTE: return L("Escurece os cantos da tela.", "Darkens the corners of the screen.");
    case A_VIVID: return L("Mais cor e contraste.", "More color and contrast.");
    case A_AA: return L("Suaviza as bordas da imagem.", "Smooths the edges of the image.");
    case A_HD: return L("Como os desenhos são ampliados.", "How the art is enlarged.");
    case A_HDR: return L("Precisa de monitor HDR ligado no Windows. Vale ao sair.", "Needs HDR turned on in Windows. Applies on leaving.");
    case A_MOUSE: return L("Esquerdo confirma, direito volta, roda percorre as listas.", "Left confirms, right goes back, the wheel runs through lists.");
    case A_FINGER: return L("Com o mouse em uso, só o ponteiro aparece.", "While the mouse is in use only the pointer shows.");
    case A_CAM: return L("Arraste com o botão direito ou do meio para girar o mapa.", "Drag with the right or middle button to turn the map.");
    case A_CAM_KEEP: return L("Cada batalha começa como você deixou a última.", "Each battle starts the way you left the last one.");
    case A_ICONS: return L("Automático segue o que você está usando.", "Automatic follows what you are using.");
    case A_KEYS_RESET: return L("Troca todas as teclas de uma vez.", "Changes every key at once.");
    case A_CH_EXP: return L("A EXP ganha em batalha.", "The EXP earned in battle.");
    case A_CH_UNIT: return L("De quem são os valores abaixo.", "Whose values are below.");
    }
    return "";
}

static const char* key_action(int i)
{
    const char* names[kKeys] = {L("Cima", "Up"), L("Baixo", "Down"), L("Esquerda", "Left"), L("Direita", "Right"), L("Cruz", "Cross"), L("Círculo", "Circle"),
                                L("Quadrado", "Square"), L("Triângulo", "Triangle"), "L1", "R1", "L2", "R2", "Start", "Select", L("Captura de tela", "Screenshot"), L("Acelerar (segurar)", "Speed up (hold)")};
    return names[i];
}

static void nt_letras(char* para, size_t cabe, const std::string& s) { d3_letras(s.c_str(), para, (unsigned)cabe, nt_acentos); }

static void nt_monta(D3Pagina& p, int aba)
{
    static const char* const passos[3] = {"1", "10", "100"};
    memset(&p, 0, sizeof p); p.id = aba; nt_n = 0; nt_trofeu = -1;
    const char* const nomes[kTabCount + 1] = {L("Opções do jogo", "Game settings"), L("Jogo", "Game"), L("Vídeo", "Video"), L("Filtros", "Filters"), L("Controles", "Controls"), L("Teclas", "Keys"), L("Troféus", "Trophies"), "Cheats", L("Personagens", "Characters")};
    nt_letras(p.titulo, sizeof p.titulo, nomes[aba]);
    if (!aba) return;
    page = aba - 1; p.espera = listening >= 0;
    auto poe = [&](int act, const std::string& nome, const std::string& valor, bool ligada, bool botao, bool repete, const std::string& ajuda) {
        if (nt_n >= D3_LINHAS) return;
        std::string v; const bool escolha = split_value(valor, v); D3Linha& l = p.linha[nt_n];
        nt_letras(l.nome, sizeof l.nome, nome); nt_letras(l.valor, sizeof l.valor, v); nt_letras(l.ajuda, sizeof l.ajuda, ajuda);
        l.ligada = ligada; l.muda = !botao && (escolha || repete); l.repete = repete; nt_act[nt_n++] = act;
    };
    if (page == P_TROPHIES) {
        int feitos = 0, pts = 0, todos = 0; for (const D3Trofeu& t : trofeus) { const int k = t.grau == 'G' ? 90 : t.grau == 'S' ? 30 : t.grau == 'B' ? 15 : 0; todos += k; if (t.tem) { feitos++; pts += k; } }
        for (int i : tr_list) { const D3Trofeu& t = trofeus[i];
            poe(A_NONE, std::string(t.tem ? "★ " : "☆ ") + t.nome, t.grau == 'P' ? L("Platina", "Platinum") : t.grau == 'G' ? L("Ouro", "Gold") : t.grau == 'S' ? L("Prata", "Silver") : "Bronze", t.tem, true, false, cfg.lang || t.texto_pt.empty() ? t.texto_en : t.texto_pt); }
        const char* const filtros[3] = {L("Todos", "All"), L("Faltando", "Missing"), L("Conquistados", "Earned")};
        if (!trofeus.empty()) {
            nt_letras(p.extra, sizeof p.extra, std::string("□ ") + filtros[tr_filter]);
            nt_letras(p.lado[1], sizeof p.lado[1], std::to_string(feitos) + " / " + std::to_string(trofeus.size()));
            nt_letras(p.lado[2], sizeof p.lado[2], std::to_string(pts * 100 / std::max(1, todos)) + L("% da platina", "% to platinum"));
            const int em = d3_nativas_linha();
            if (em >= 0 && em < (int)tr_list.size()) {
                const D3Trofeu& t = trofeus[tr_list[em]]; nt_trofeu = t.id;
                const char* gr = t.grau == 'P' ? L("Platina", "Platinum") : t.grau == 'G' ? L("Ouro", "Gold") : t.grau == 'S' ? L("Prata", "Silver") : "Bronze";
                std::string st = std::string(gr) + "  -  " + (t.tem ? L("Conquistado", "Earned") : L("Bloqueado", "Locked"));
                nt_letras(p.lado[0], sizeof p.lado[0], st);
            }
            else nt_letras(p.lado[0], sizeof p.lado[0], " ");
        }
        p.n = nt_n; return;
    }
    if (page == P_KEYS) for (int i = 0; i < kKeys; i++) poe(A_KEY0 + i, key_action(i), listening == i ? std::string(L("Aperte a tecla", "Press a key")) : key_name(cfg.keys[i]), true, true, false, nt_ajuda(A_KEY0 + i));
    Row rows[kRows]; std::string hint; layout_rows(rows, hint);
    if (page == P_CHEATS || page == P_CHARS) {
        Cell c[kCells]; const int n = layout_cells(c); const bool pronto = csnap_ok && csnap.ready;
        for (int i = 0; i < n; i++) poe(c[i].act, c[i].label, c[i].value, c[i].enabled, c[i].act == A_CH_OFF, c[i].act >= A_CH_GEN0, pronto ? nt_ajuda(c[i].act) : L("Carregue um save para usar.", "Load a save to use this."));
        nt_letras(p.extra, sizeof p.extra, std::string("□ ") + L("Passo x", "Step x") + passos[nt_passo]);
    }
    for (const Row& r : rows) if (r.act != A_NONE && r.act != A_ORIGINAL) poe(r.act, r.label, r.value, r.enabled, r.button, false, nt_ajuda(r.act));
    p.n = nt_n;
}

/* O icone do trofeu escolhido, estilo cartao D2: fundo obsidian, borda na cor do grau (ouro/prata/bronze/platina), diamantes nos cantos e escala de cinza se bloqueado. */
static LRESULT CALLBACK nt_icone_proc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    if (m == WM_ERASEBKGND) return 1;
    if (m == WM_NCHITTEST) return HTTRANSPARENT;
    if (m != WM_PAINT) return DefWindowProcW(h, m, w, l);
    PAINTSTRUCT ps; HDC dc = BeginPaint(h, &ps); RECT r; GetClientRect(h, &r);
    if (d2glass::start() && r.right > 0) {
        using namespace Gdiplus;
        Bitmap b(r.right, r.bottom, PixelFormat32bppRGB); Graphics g(&b);
        g.SetSmoothingMode(SmoothingModeAntiAlias); g.SetInterpolationMode(InterpolationModeHighQualityBicubic);
        g.Clear(Color(255, 10, 12, 18));
        bool tem = false; char grau = 'B';
        for (const D3Trofeu& t : trofeus) if (t.id == nt_trofeu) { tem = t.tem; grau = t.grau; break; }
        const Color rim = tem ? (grau == 'P' ? Color(255, 156, 214, 255) : grau == 'G' ? Color(255, 240, 195, 94) : grau == 'S' ? Color(255, 191, 200, 214) : Color(255, 205, 143, 90)) : Color(255, 79, 87, 105);
        const INT pad = 5, iw = std::max(1, (INT)r.right - pad * 2), ih = std::max(1, (INT)r.bottom - pad * 2);
        if (Bitmap* a = trofeu_bitmap(nt_trofeu, iw)) {
            ImageAttributes ia;
            if (!tem) {
                const ColorMatrix cm = {{{0.21f, 0.21f, 0.21f, 0, 0}, {0.50f, 0.50f, 0.50f, 0, 0}, {0.08f, 0.08f, 0.08f, 0, 0}, {0, 0, 0, 0.62f, 0}, {0, 0, 0, 0, 1}}};
                ia.SetColorMatrix(&cm);
            }
            g.DrawImage(a, Rect(pad, pad, iw, ih), 0, 0, iw, ih, UnitPixel, &ia);
        }
        Pen bp(rim, tem ? 2.4f : 1.5f);
        g.DrawRectangle(&bp, 1.5f, 1.5f, (REAL)r.right - 3.f, (REAL)r.bottom - 3.f);
        if (tem) {
            SolidBrush db(Color(255, 217, 166, 72));
            const float d = 4.5f, w2 = (float)r.right, h2 = (float)r.bottom;
            PointF c[4][4] = {
                {{d, 0}, {d * 2, d}, {d, d * 2}, {0, d}},
                {{w2 - d, 0}, {w2, d}, {w2 - d, d * 2}, {w2 - d * 2, d}},
                {{d, h2 - d * 2}, {d * 2, h2 - d}, {d, h2}, {0, h2 - d}},
                {{w2 - d, h2 - d * 2}, {w2, h2 - d}, {w2 - d, h2}, {w2 - d * 2, h2 - d}}
            };
            for (int k = 0; k < 4; k++) g.FillPolygon(&db, c[k], 4);
        }
        Graphics o(dc); o.DrawImage(&b, 0, 0);
    }
    EndPaint(h, &ps); return 0;
}
static void nt_icone_mostra(int id)
{
    static int antes = -1; static RECT onde = {};
    if (id < 0 || !game || IsIconic(game) || is_open || (dlg && IsWindowVisible(dlg))) { if (nt_icone && IsWindowVisible(nt_icone)) ShowWindow(nt_icone, SW_HIDE); antes = -1; return; }
    if (!nt_icone) {
        WNDCLASSEXW wc = {sizeof wc}; wc.lpfnWndProc = nt_icone_proc; wc.hInstance = GetModuleHandleW(nullptr); wc.lpszClassName = L"d3_trofeu"; RegisterClassExW(&wc);
        nt_icone = CreateWindowExW(WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, L"d3_trofeu", L"", WS_POPUP, 0, 0, 10, 10, game, nullptr, wc.hInstance, nullptr);
        if (!nt_icone) return;
        SetLayeredWindowAttributes(nt_icone, 0, 255, LWA_ALPHA);
    }
    RECT c; GetClientRect(game, &c); POINT o = {0, 0}; ClientToScreen(game, &o);
    const float k = d3_mouse_parte(), s = c.bottom / 720.f, cx = c.right * (0.5f + (1002.f - 640) / 1280 * k); const int px = (int)(160 * std::min(s, c.right * k / 1280.f));
    const RECT r = {o.x + (LONG)(cx - px / 2.f), o.y + (LONG)(82 * s), px, px};
    if (memcmp(&r, &onde, sizeof r) || !IsWindowVisible(nt_icone)) { onde = r; SetWindowPos(nt_icone, HWND_TOP, r.left, r.top, px, px, SWP_NOACTIVATE | SWP_SHOWWINDOW); antes = -1; }
    if (antes != id) { antes = id; InvalidateRect(nt_icone, nullptr, FALSE); }
}

static void nt_tick()
{
    if (!d3_nativas_tem() || !attached) return;
    static bool feito = false; static int antes = -1; static D3Pagina p; char a[64], b[64], c[64];
    if (!feito) { feito = true; nt_acentos = !cfg.lang;
        nt_letras(a, sizeof a, L("Anterior", "Previous")); nt_letras(b, sizeof b, L("Próxima", "Next")); nt_letras(c, sizeof c, L("✗ Voltar", "✗ Back")); d3_nativas_guia(a, b, c); }
    if (is_open) { nt_icone_mostra(-1); return; }
    const int aba = d3_nativas_aba();
    D3Escolha e;
    while (d3_nativas_escolha(&e)) {
        if (e.pagina != aba || aba < 1) continue;
        page = aba - 1;
        if (e.linha < 0) { if (page == P_TROPHIES) trofeus_filtro(1); else nt_passo = (nt_passo + 1) % 3; continue; }
        if (e.linha >= nt_n || nt_act[e.linha] == A_NONE) continue;
        nt_dentro = true; activate(nt_act[e.linha], e.sentido); nt_dentro = false;
        if (listening >= 0) nt_escuta = GetTickCount64() + 8000;
    }
    if (listening >= 0 && (aba != P_KEYS + 1 || GetTickCount64() > nt_escuta)) listening = -1;
    if (aba != antes) {
        restart_armed_until = quit_armed_until = 0;
        if (aba < 0) apply_video();                             /* saiu das opcoes: resolucao, FSR, HDR e formato entram agora */
        if (aba == P_CHARS + 1) { cheats_refresh(); d2_cheats_select_unit(cunit); }
        if (aba == P_TROPHIES + 1) trofeus_refresh();
        antes = aba;
    }
    if (aba < 0) { nt_icone_mostra(-1); return; }
    nt_monta(p, aba); d3_nativas_publicar(&p);
    nt_icone_mostra(aba == P_TROPHIES + 1 ? nt_trofeu : -1);
}

/* A proxima tecla vai para a acao que espera por ela. */
static bool nt_tecla(UINT m, WPARAM w, LPARAM l)
{
    if (listening < 0 || is_open || !d3_nativas_tem()) return false;
    if (m == WM_KEYDOWN || m == WM_SYSKEYDOWN) {
        if (l & (1 << 30)) return true;
        if (w == VK_ESCAPE) listening = -1;
        else if (key_bindable((int)w)) { assign_key(listening, (int)w); listening = -1; save_config(); }
        return true;
    }
    if (m == WM_LBUTTONDOWN || m == WM_RBUTTONDOWN) { listening = -1; return true; }
    return false;
}
