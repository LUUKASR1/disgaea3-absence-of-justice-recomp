/* What's new, and the check for a newer version (included by launcher.cpp). Same rules as the Disgaea D2 launcher: it only asks GitHub which
 * release is the newest and shows its notes. Nothing is downloaded or run; the button opens the release page in the browser. */
#ifndef D3_UPDATE_HOST
#define D3_UPDATE_HOST L"api.github.com"
#define D3_UPDATE_PORT INTERNET_DEFAULT_HTTPS_PORT
#define D3_UPDATE_FLAGS WINHTTP_FLAG_SECURE
#endif
static const wchar_t* const kReleaseApi = L"/repos/LUUKASR1/disgaea3-absence-of-justice-recomp/releases/latest";
static const wchar_t* const kReleasePage = L"https://github.com/LUUKASR1/disgaea3-absence-of-justice-recomp/releases/tag/";
static const T4
    tNews{{L"Novidades", L"What's new", L"新着情報", L"Novedades"}},
    tCheckNow{{L"Verificar agora", L"Check now", L"今すぐ確認", L"Comprobar ahora"}},
    tOnStart{{L"Verificar ao abrir: ", L"Check on start: ", L"起動時に確認：", L"Comprobar al abrir: "}},
    tChecking{{L"Verificando…", L"Checking…", L"確認中…", L"Comprobando…"}},
    tUpToDate{{L"Você já tem a versão mais nova.", L"You have the newest version.", L"最新バージョンです。", L"Ya tienes la versión más reciente."}},
    tNoRelease{{L"Ainda não há versão publicada no GitHub.", L"No version has been published on GitHub yet.", L"GitHubにはまだ公開版がありません。", L"Aún no hay ninguna versión publicada en GitHub."}},
    tNoNet{{L"Não consegui verificar. Confira a internet.", L"Could not check. Is the internet working?", L"確認できませんでした。接続を確認してください。", L"No se pudo comprobar. Revisa la conexión."}},
    tNewer{{L"Nova versão disponível: ", L"New version available: ", L"新しいバージョン：", L"Nueva versión disponible: "}},
    tGet{{L"Abrir no GitHub", L"Open on GitHub", L"GitHubで開く", L"Abrir en GitHub"}},
    tSeeNews{{L"Veja o que mudou na ", L"See what changed in ", L"変更点を見る：", L"Mira qué cambió en la "}};
enum { B_CHECK = 50, B_GET, B_ONSTART, B_BANNER };

struct Release { int state = 0; int version = 0; std::wstring tag; std::string notes; };   /* state: 0 not asked, 1 asking, 2 answered, 3 none published, 4 failed */
static Release release; static float news_scroll = 0, news_max = 0;

static int version_number(const std::string& v)                    /* "v0.9", "0.10.1" -> comparable number; 0 = not a version */
{
    int p[3] = {0, 0, 0}, n = 0; size_t i = !v.empty() && v[0] == 'v' ? 1 : 0; bool digit = false;
    for (; i < v.size(); i++) { if (v[i] >= '0' && v[i] <= '9') { p[n] = p[n] * 10 + (v[i] - '0'); digit = true; if (p[n] > 999) return 0; }
        else if (v[i] == '.' && digit && n < 2) { n++; digit = false; } else return 0; }
    return digit && n ? p[0] * 1000000 + p[1] * 1000 + p[2] : 0;
}
/* "1.6.0-beta" comes just before 1.6.0, so whoever tests is told when the final one is out */
static const int kThisVersion = [] { const std::string v = D3_PORT_VERSION; const size_t t = v.find('-'); return version_number(v.substr(0, t)) - (t != std::string::npos ? 1 : 0); }();
static bool news_unseen() { return num("launcher_seen", 0) != kThisVersion; }

/* A top-level key of a JSON object: strings unescaped to UTF-8, anything else as written. */
static bool json_get(const std::string& j, const char* key, std::string& out)
{
    int depth = 0; bool want = false;
    for (size_t i = 0; i < j.size(); i++) {
        const char c = j[i];
        if (c == '"') { std::string s; size_t k = i + 1;
            for (; k < j.size() && j[k] != '"'; k++) { if (j[k] != '\\' || k + 1 >= j.size()) { s += j[k]; continue; }
                const char e = j[++k];
                if (e == 'n') s += '\n'; else if (e == 't') s += '\t'; else if (e == 'r') {} else if (e == 'b' || e == 'f') s += ' ';
                else if (e == 'u' && k + 4 < j.size()) { wchar_t w[3] = {(wchar_t)strtoul(j.substr(k + 1, 4).c_str(), nullptr, 16), 0, 0}; k += 4;
                    if (w[0] >= 0xD800 && w[0] < 0xDC00 && k + 6 < j.size() && j[k + 1] == '\\' && j[k + 2] == 'u') { w[1] = (wchar_t)strtoul(j.substr(k + 3, 4).c_str(), nullptr, 16); k += 6; }
                    s += narrow(w); }
                else s += e; }
            if (k >= j.size()) return false;
            size_t n = k + 1; while (n < j.size() && isspace((unsigned char)j[n])) n++;
            const bool is_key = n < j.size() && j[n] == ':';
            if (want && !is_key) { out = s; return true; }
            if (is_key) { want = depth == 1 && s == key; i = n; } else i = k;
            continue; }
        if (c == '{' || c == '[') { depth++; want = false; } else if (c == '}' || c == ']') depth--;
        else if (want && !isspace((unsigned char)c)) { out.clear(); while (i < j.size() && !strchr(",}] \r\n", j[i])) out += j[i++]; return true; }
    }
    return false;
}
static Release ask_release()
{
    Release r; r.state = 4; std::string body; DWORD code = 0, size = sizeof code;
    HINTERNET s = WinHttpOpen(L"Disgaea3Launcher/" D3_PORT_VERSION, WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, nullptr, nullptr, 0);
    if (!s) s = WinHttpOpen(L"Disgaea3Launcher/" D3_PORT_VERSION, WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, nullptr, nullptr, 0);
    if (!s) return r;
    WinHttpSetTimeouts(s, 8000, 8000, 8000, 8000);
    HINTERNET c = WinHttpConnect(s, D3_UPDATE_HOST, D3_UPDATE_PORT, 0), q = c ? WinHttpOpenRequest(c, L"GET", kReleaseApi, nullptr, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, D3_UPDATE_FLAGS) : nullptr;
    if (q && WinHttpSendRequest(q, L"Accept: application/vnd.github+json\r\n", (DWORD)-1, nullptr, 0, 0, 0) && WinHttpReceiveResponse(q, nullptr) &&
        WinHttpQueryHeaders(q, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, nullptr, &code, &size, nullptr)) {
        char b[8192]; DWORD n = 0; bool ok = true;
        while ((ok = WinHttpReadData(q, b, sizeof b, &n)) && n && body.size() <= 262144) body.append(b, n);
        std::string tag, draft, pre;
        if (code == 404) r.state = 3;
        else if (ok && code == 200 && body.size() <= 262144 && json_get(body, "tag_name", tag) && json_get(body, "draft", draft) && draft == "false" &&
                 json_get(body, "prerelease", pre) && pre == "false" && (r.version = version_number(tag)) != 0) {
            r.state = 2; r.tag = widen(tag); json_get(body, "body", r.notes); if (r.notes.size() > 40000) r.notes.clear(); }
    }
    if (q) WinHttpCloseHandle(q); if (c) WinHttpCloseHandle(c); WinHttpCloseHandle(s);
    return r;
}
static bool update_ready() { return release.state == 2 && release.version > kThisVersion; }
static void check_updates()
{
    if (release.state == 1) return;
    release = {}; release.state = 1; repaint();
    std::thread([w = wnd] { auto* r = new Release(ask_release()); if (!PostMessageW(w, WM_APP + 1, 0, (LPARAM)r)) delete r; }).detach();
}

/* Notes: one part for each language, each opened by a "# " title (Portuguese, English, then optional Japanese and Spanish). */
struct NewsLine { bool title; std::wstring text; };
static std::vector<NewsLine> news_lines(const std::string& md, int newer_than)
{
    std::vector<std::vector<std::string>> parts; std::string l; std::vector<std::string> all;
    for (size_t i = 0; i <= md.size(); i++) { if (i < md.size() && md[i] != '\n') { if (md[i] != '\r') l += md[i]; continue; }
        if (l.rfind("# ", 0) == 0) parts.emplace_back(); else if (!parts.empty()) parts.back().push_back(l); all.push_back(l); l.clear(); }
    if (parts.empty()) parts.push_back(all);
    const auto& p = parts[(size_t)lang < parts.size() ? (size_t)lang : parts.size() > 1 ? 1 : 0];
    std::vector<NewsLine> out; bool on = newer_than <= 0;
    for (auto s : p) {
        if (s.rfind("## ", 0) == 0) { s = s.substr(3); size_t a = s.find_first_of("0123456789"); std::string v; while (a != std::string::npos && a < s.size() && (isdigit((unsigned char)s[a]) || s[a] == '.')) v += s[a++];
            on = newer_than <= 0 || version_number(v) > newer_than; if (on) out.push_back({true, widen(s)}); continue; }
        if (!on || s.empty() || s.rfind("![", 0) == 0) continue;
        std::string t; for (size_t i = 0; i < s.size(); i++) { if (s[i] == '*' && i + 1 < s.size() && s[i + 1] == '*') { i++; continue; } if (s[i] != '`') t += s[i]; }
        if (t.rfind("- ", 0) == 0 || t.rfind("* ", 0) == 0) t = "\xE2\x80\xA2  " + t.substr(2); else if (t.rfind("### ", 0) == 0) t = t.substr(4);
        out.push_back({false, widen(t)}); }
    return out;
}
static std::string bundled_news()
{
    HRSRC r = FindResourceW(nullptr, MAKEINTRESOURCEW(2), RT_RCDATA); HGLOBAL g = r ? LoadResource(nullptr, r) : nullptr; const void* p = g ? LockResource(g) : nullptr;
    return p ? std::string((const char*)p, SizeofResource(nullptr, r)) : std::string();
}
