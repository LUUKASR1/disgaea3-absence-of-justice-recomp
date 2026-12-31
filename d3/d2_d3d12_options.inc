/* D2_D3D12_OPTIONS_V1: the options menu of the game window.
 *
 * It opens from the game itself: "Settings" in the title and in the main menu (src/d3_mouse.cpp finds that row), Esc, or Start+Select on a
 * controller; F1 still works. The backend (SDK) has no 2D drawing of its own, so the menu is a layered pop-up window owned by the game window
 * and drawn with GDI+ over a blurred copy of the picture. It is played with the mouse, the keyboard or the controller.
 *
 * Settings live in settings.ini, shared with the launcher; other lines are kept as they are. Included by main.cpp, Windows only. */

extern "C" void ps3_pad_set_keyboard_map(const int* vk, int count);
extern "C" void d2_restart_with_api(int api);
extern "C" void d3_mouse_enable(int on);
#include "src/d3_opcoes_nativas.h"
extern "C" void d3_pack_set(int on);
extern "C" int d3_pack_ready(void);
extern "C" void d3_mouse_event(int kind, float x, float y, int v);
extern "C" int d3_mouse_in_menu(void);
extern "C" void d3_mouse_in_use(int on);
extern "C" void d3_mouse_hide_hand(int on);
extern "C" void d3_options_hook(void (*open)());
extern "C" void d3_pad_release(int original);
extern "C" void d3_mouse_pad(unsigned* buttons, unsigned char* lx, unsigned char* ly);
extern "C" void (*ps3_pad_host_hook)(unsigned* buttons, unsigned char* lx, unsigned char* ly);
extern "C" void d2_graphics_set_post(const float* values, int enabled);
extern "C" void d2_texture_set_dump(int on);
extern "C" void d2_graphics_set_outline(int level);
extern "C" void d2_graphics_set_hd(int mode);
extern "C" void d2_graphics_set_interp(int mode);
extern "C" void d2_graphics_set_vsync(int mode);          /* 0 off, 1 on, 2 the screen follows the game (G-Sync, FreeSync) */
extern "C" int d2_display_vrr_ready(void);
extern "C" void d2_graphics_request_reconfigure(void);
extern "C" unsigned long long d3_interp_shown(void);
extern "C" void d2_game_set_speed(double speed);
extern "C" void d2_graphics_set_hdr(int level);
extern "C" void d2_graphics_set_pause_unfocused(int on);
extern "C" void d2_graphics_set_menu_pause(int on);
extern "C" void d2_trophy_test_event(int kind, int trophy);
extern "C" int d2_graphics_hdr_enabled(void);
extern "C" int d2_graphics_hdr_display(void);
extern "C" int d2_texture_dump_enabled(void);
extern "C" void d2_screenshot_request(void);
extern "C" unsigned d2_screenshot_last(char* path, unsigned size); /* port/graphics/graphics.cpp */
#include <memory>
#include <vector>
#include <algorithm>
#include <atomic>
#include <functional>
#include <ctime>
#include "src/d3_trofeus.h"
#include "sys_overlay.h" /* SDK system dialogs (save/load lists, confirmations) */
#include "padroes.h"
#include "d3_vidro.inc"
#include "d3_botoes.inc"
extern "C" void d2_texture_buttons_again(void);
extern "C" void d2_texture_set_buttons(uint8_t* (*paint)(const uint8_t*, uint32_t, uint32_t, uint32_t*, uint32_t*));
#include "src/d2_cheats.h" /* cheats tab: same queued, validated calls the other front ends use */
#include <cstring>
extern "C" void d2_trophy_lock_set(int on);
static std::wstring d2_settings_ini_path(void);

namespace d2opt {

constexpr int kKeys = 16;     /* 14 pad actions + screenshot + hold to speed up */
constexpr int kPadKeys = 14;
constexpr int kShotKey = 14, kTurboKey = 15;
constexpr int kRows = 11;
constexpr int kMaxHits = 64;
constexpr int A_KEY0 = 200;
enum Act { A_NONE = -1, A_MODE, A_WINSIZE, A_VSYNC, A_LANG, A_API, A_RESET, A_CLOSE, A_KEYS_RESET, A_FPS, A_SHARPEN, A_SCAN, A_MASK, A_VIGNETTE, A_VIVID, A_AA, A_OUTRES, A_SCALE, A_UPSCALER, A_RESTART, A_TEXDUMP, A_HD, A_HDR, A_SPEED, A_ICONS, A_WIDE, A_INTERP, A_PAUSE, A_MOUSE, A_CAM, A_CAM_KEEP, A_PACK, A_FPSPOS, A_FINGER, A_MOVIE, A_ORIGINAL, A_QUIT, A_TAB0 = 100 };
enum { P_GAME, P_VIDEO, P_FILTERS, P_CONTROLS, P_KEYS, P_TROPHIES, P_CHEATS, P_CHARS, kTabCount };
constexpr int kTabs = kTabCount;
/* Cheats / characters tab actions (>= 300 so they never clash with the key-listening range 200..214). */
constexpr int A_CH_TOG0 = 300, A_CH_EXP = 304, A_CH_OFF = 305, A_CH_PRESET = 306, A_CH_LOCK = 307, A_CH_UNIT = 308, A_CH_PAGE = 309, A_TR_TEST_OK = 310, A_TR_TEST_BLK = 311,
              A_CH_GEN0 = 320, A_CH_CHR0 = 340, kCells = 16, kCharPerPage = 14;

constexpr int kDefaultKeys[kKeys] = {VK_UP, VK_DOWN, VK_LEFT, VK_RIGHT, 'Z', 'X', 'A', 'S', 'Q', 'W', '1', '2', VK_RETURN, VK_TAB, VK_F12, VK_SPACE};
/* WASD walks, Space confirms, Q and E turn the camera; the arrows go on working (pad_hook). The launcher has the same table. */
constexpr int kWasdKeys[kKeys] = {'W', 'S', 'A', 'D', VK_SPACE, 'X', 'F', 'R', 'Q', 'E', 'C', 'V', VK_RETURN, VK_TAB, VK_F12, VK_CONTROL};
constexpr int kResW[] = {960, 1280, 1600, 1920, 2560};
constexpr int kResH[] = {540, 720, 900, 1080, 1440};
constexpr int kResCount = 5;
// Output (swap chain) sizes and internal resolution percentages: they apply when the game starts (the swap chain and the
// scene textures are created once), so changing them marks a restart as pending.
constexpr int kOutW[] = {1280, 1600, 1920, 2560, 3840};
constexpr int kOutH[] = {720, 900, 1080, 1440, 2160};
constexpr int kOutCount = 5;
constexpr int kScalePct[] = {50, 75, 100, 150, 200};
constexpr int kScaleCount = 5;

struct Config {
    bool fullscreen = true; unsigned vsync = 0;                  /* the same values as padroes.h */
    unsigned width = 1280, height = 720, lang = 1;
    unsigned fps = 1, fpspos = 0;                           /* counter: 0 off, 1 simple, 2 detailed; corner: 1 right, 2 bottom */
    int movie = -1;                                         /* opening movie: -1 whatever the launcher asks for */
    unsigned finger = 1;                                    /* the hand of the game's menus leaves while the mouse is in use */
    bool texdump = false; // save every texture the game loads as PNG (texture pack)
    int out_idx = -1, scale_pct = -1, fsr = -1; // -1: not chosen in the game (the launcher's values stay)
    unsigned menu_page = 0; // last tab open in the menu
    unsigned pause_focus = 1; // pause the game while its window is not in front
    unsigned trophy_lock = 0; // 1: no trophies are recorded once a cheat was used in the session
    unsigned hdr = 0; // 0 off, 1..3 on (highlight expansion); on/off needs a restart (swap chain format)
    unsigned interp = 1; // extra frames: 0 off, 1 the monitor's rate, else frames per second
    unsigned wide = 0; // screen shape: 0 monitor, 1 16:9, 2 21:9, 3 32:9
    unsigned pack = 1; // redrawn sprites of a texture pack, when there is one
    unsigned mouse = 1; // the mouse plays the game
    unsigned cam = 2, camdead = 24; // turning the camera by dragging: 0 off, 1 low, 2 medium, 3 high; counts of the mouse that are still a click
    unsigned cam_keep = 0; // battle camera: 0 game default, 1 keep zoom, 2 zoom and angle
    int cam_dist = 0, cam_incl = 0, cam_giro = 0, cam_nivel = 0;
    unsigned icons = 0; // button icons: 0 follows what is in the hands, 1 PlayStation, 2 Xbox, 3 keyboard
    unsigned hd = 2; // sprites and textures: 0 original, 1 HD, 2 pixel perfect
    unsigned outline = 0; // black outline around the world sprites: 0 off .. 3 thick
    unsigned sharpen = 1, scanlines = 1, crt_mask = 0, vignette = 0, vivid = 0, aa = 0; // 0 off .. 3 strong (aa: 0/1)
    int keys[kKeys] = {VK_UP, VK_DOWN, VK_LEFT, VK_RIGHT, 'Z', 'X', 'A', 'S', 'Q', 'W', '1', '2', VK_RETURN, VK_TAB, VK_F12, VK_SPACE};
};

static Config cfg;
static HWND game = nullptr, panel = nullptr, backdrop = nullptr;
static WNDPROC game_proc = nullptr;
static HCURSOR pointer();
static void set_mouse(bool on);
static void notice_drop();
static bool is_open = false;
static bool nt_dentro = false; static int nt_passo = 0;   /* d3_opcoes_nativas.inc: a choice made in the game's own screen, and the step of the numbers there */
static int page = 0, hover = A_NONE, listening = -1;
static ULONGLONG api_armed_until = 0;
static bool attached = false;

struct Hit { int act; RECT r; };
static Hit hits[kMaxHits];
static int nhits = 0;
static double ui_scale = 1.0;

static const char* L(const char* pt, const char* en) { return cfg.lang ? en : pt; }

static std::wstring W(const std::string& utf8)
{
    if (utf8.empty()) return std::wstring();
    /* The names the game gives to its saves are in Shift-JIS, with full-width signs and digits. */
    int n = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, utf8.c_str(), (int)utf8.size(), nullptr, 0);
    const UINT cp = n > 0 ? CP_UTF8 : 932;
    if (n <= 0) n = MultiByteToWideChar(cp, 0, utf8.c_str(), (int)utf8.size(), nullptr, 0);
    std::wstring out((size_t)(n > 0 ? n : 0), L'\0');
    if (n > 0) MultiByteToWideChar(cp, 0, utf8.c_str(), (int)utf8.size(), &out[0], n);
    if (cp == 932) for (wchar_t& c : out) c = c >= 0xFF01 && c <= 0xFF5E ? (wchar_t)(c - 0xFEE0) : c == 0x3000 ? L' ' : c;
    return out;
}

/* ---- settings.ini ------------------------------------------------------------------------------------------ */

static bool is_known_key(const std::string& key)
{
    if (key == "fullscreen" || key == "vsync" || key == "width" || key == "height" || key == "lang" || key == "showfps" || key == "texdump" || key == "outline" || key == "hd" || key == "icons" || key == "mouse" || key == "camsens" || key == "camdead" || key == "cam_keep" || key == "cam_dist" || key == "cam_incl" || key == "cam_giro" || key == "cam_nivel" || key == "spritepack" || key == "wide" || key == "interp" || key == "hdr" || key == "pause_focus" || key == "trophy_lock" || key == "menu_page" || key == "menu_tab" || key == "fpspos" || key == "menufinger" || key == "movie" || key == "sharpen" ||
        key == "scanlines" || key == "crtmask" || key == "vignette" || key == "vivid" || key == "aa" || key == "d3_out" || key == "d3_scale" ||
        key == "d3_fsr")
        return true;
    if (key.rfind("key", 0) == 0 && key.size() > 3) {
        for (size_t i = 3; i < key.size(); i++)
            if (key[i] < '0' || key[i] > '9') return false;
        return true;
    }
    return false;
}

static void load_config()
{
    cfg.lang = 1u;
    const std::wstring path = d2_settings_ini_path();
    if (!path.empty()) {
        std::ifstream in(std::filesystem::path(path), std::ios::binary);
        std::string line;
        while (std::getline(in, line)) {
            const size_t eq = line.find('=');
            if (eq == std::string::npos) continue;
            const std::string key = line.substr(0, eq);
            const long value = atol(line.c_str() + eq + 1);
            if (key == "fullscreen") cfg.fullscreen = value != 0;
            else if (key == "vsync") cfg.vsync = value >= 0 && value <= 2 ? (unsigned)value : 1;   /* 2: G-Sync and FreeSync */
            else if (key == "lang" && value >= 0 && value <= 1) cfg.lang = (unsigned)value;
            else if (key == "showfps" && value >= 0 && value <= 2) cfg.fps = (unsigned)value;
            else if (key == "fpspos" && value >= 0 && value <= 3) cfg.fpspos = (unsigned)value;
            else if (key == "menufinger" && value >= 0 && value <= 1) cfg.finger = (unsigned)value;
            else if (key == "movie" && value >= 0 && value <= 1) cfg.movie = (int)value;
            else if (key == "texdump") cfg.texdump = value != 0;
            else if (key == "menu_tab" && value >= 0 && value < kTabs) cfg.menu_page = (unsigned)value;
            else if (key == "pause_focus") cfg.pause_focus = value != 0;
            else if (key == "trophy_lock") cfg.trophy_lock = value != 0 ? 1u : 0u;
            else if (key == "hdr" && value >= 0 && value <= 3) cfg.hdr = (unsigned)value;
            else if (key == "interp" && value >= 0 && value <= 480) cfg.interp = (unsigned)value;
            else if (key == "wide" && value >= 0 && value <= 3) cfg.wide = (unsigned)value;
            else if (key == "spritepack" && value >= 0 && value <= 1) cfg.pack = (unsigned)value;
            else if (key == "mouse" && value >= 0 && value <= 1) cfg.mouse = (unsigned)value;
            else if (key == "camsens" && value >= 0 && value <= 3) cfg.cam = (unsigned)value;
            else if (key == "camdead" && value >= 1 && value <= 400) cfg.camdead = (unsigned)value;
            else if (key == "cam_keep" && value >= 0 && value <= 2) cfg.cam_keep = (unsigned)value;
            else if (key == "cam_dist") cfg.cam_dist = (int)value;
            else if (key == "cam_incl") cfg.cam_incl = (int)value;
            else if (key == "cam_giro") cfg.cam_giro = (int)value;
            else if (key == "cam_nivel") cfg.cam_nivel = (int)value;
            else if (key == "icons" && value >= 0 && value <= 3) cfg.icons = (unsigned)value;
            else if (key == "hd" && value >= 0 && value <= 2) cfg.hd = (unsigned)value;
            else if (key == "outline" && value >= 0 && value <= 3) cfg.outline = (unsigned)value;
            else if (key == "d3_out" && value >= 0 && value < kOutCount) cfg.out_idx = (int)value;
            else if (key == "d3_scale" && value >= 25 && value <= 400) cfg.scale_pct = (int)value;
            else if (key == "d3_fsr" && value >= 0 && value <= 1) cfg.fsr = (int)value;
            else if (key == "sharpen" && value >= 0 && value <= 3) cfg.sharpen = (unsigned)value;
            else if (key == "scanlines" && value >= 0 && value <= 3) cfg.scanlines = (unsigned)value;
            else if (key == "crtmask" && value >= 0 && value <= 3) cfg.crt_mask = (unsigned)value;
            else if (key == "vignette" && value >= 0 && value <= 3) cfg.vignette = (unsigned)value;
            else if (key == "vivid" && value >= 0 && value <= 3) cfg.vivid = (unsigned)value;
            else if (key == "aa" && value >= 0 && value <= 1) cfg.aa = (unsigned)value;
            else if (key == "width" && value >= 640 && value <= 16384) cfg.width = (unsigned)value;
            else if (key == "height" && value >= 360 && value <= 16384) cfg.height = (unsigned)value;
            else if (key.rfind("key", 0) == 0 && key.size() > 3 && value >= 1 && value <= 254) {
                const int index = atoi(key.c_str() + 3);
                if (index >= 0 && index < kKeys) cfg.keys[index] = (int)value;
            }
        }
    }
    if (const char* vs = getenv("D2_VSYNC"); vs && *vs) cfg.vsync = vs[0] >= '0' && vs[0] <= '2' ? (unsigned)(vs[0] - '0') : 1u;
}

static void save_config()
{
    const std::wstring path = d2_settings_ini_path();
    if (path.empty()) return;
    std::string text, line;
    {
        std::ifstream in(std::filesystem::path(path), std::ios::binary);
        while (std::getline(in, line)) {
            while (!line.empty() && (line.back() == '\r' || line.back() == '\n')) line.pop_back();
            const size_t eq = line.find('=');
            if (line.empty() || eq == std::string::npos) continue;
            if (!is_known_key(line.substr(0, eq))) text += line + "\n";
        }
    }
    text += "fullscreen=" + std::to_string(cfg.fullscreen ? 1 : 0) + "\n";
    text += "vsync=" + std::to_string(cfg.vsync) + "\n";
    text += "width=" + std::to_string(cfg.width) + "\n";
    text += "height=" + std::to_string(cfg.height) + "\n";
    text += "lang=" + std::to_string(cfg.lang) + "\n";
    text += "showfps=" + std::to_string(cfg.fps) + "\nfpspos=" + std::to_string(cfg.fpspos) + "\nmenufinger=" + std::to_string(cfg.finger) + "\n";
    if (cfg.movie >= 0) text += "movie=" + std::to_string(cfg.movie) + "\n";
    text += "texdump=" + std::to_string(cfg.texdump ? 1 : 0) + "\n";
    text += "spritepack=" + std::to_string(cfg.pack) + "\n";
    text += "mouse=" + std::to_string(cfg.mouse) + "\ncamsens=" + std::to_string(cfg.cam) + "\ncamdead=" + std::to_string(cfg.camdead) + "\n";
    text += "cam_keep=" + std::to_string(cfg.cam_keep) + "\ncam_dist=" + std::to_string(cfg.cam_dist) + "\ncam_incl=" + std::to_string(cfg.cam_incl) + "\ncam_giro=" + std::to_string(cfg.cam_giro) + "\ncam_nivel=" + std::to_string(cfg.cam_nivel) + "\n";
    text += "icons=" + std::to_string(cfg.icons) + "\n";
    text += "hd=" + std::to_string(cfg.hd) + "\n";
    text += "interp=" + std::to_string(cfg.interp) + "\n";
    text += "wide=" + std::to_string(cfg.wide) + "\n";
    text += "outline=" + std::to_string(cfg.outline) + "\n";
    text += "hdr=" + std::to_string(cfg.hdr) + "\n";
    text += "pause_focus=" + std::to_string(cfg.pause_focus) + "\n";
    text += "trophy_lock=" + std::to_string(cfg.trophy_lock) + "\n";
    text += "menu_tab=" + std::to_string(cfg.menu_page) + "\n";
    if (cfg.out_idx >= 0) text += "d3_out=" + std::to_string(cfg.out_idx) + "\n";
    if (cfg.scale_pct >= 0) text += "d3_scale=" + std::to_string(cfg.scale_pct) + "\n";
    if (cfg.fsr >= 0) text += "d3_fsr=" + std::to_string(cfg.fsr) + "\n";
    text += "sharpen=" + std::to_string(cfg.sharpen) + "\nscanlines=" + std::to_string(cfg.scanlines) + "\ncrtmask=" + std::to_string(cfg.crt_mask) +
            "\nvignette=" + std::to_string(cfg.vignette) + "\nvivid=" + std::to_string(cfg.vivid) + "\naa=" + std::to_string(cfg.aa) + "\n";
    for (int i = 0; i < kKeys; i++) text += "key" + std::to_string(i) + "=" + std::to_string(cfg.keys[i]) + "\n";
    d3_replace_file(std::filesystem::path(path), text);
}

/* ---- resolution / upscaler (applied at start) --------------------------------------------------------------------- */

static unsigned env_number(const char* name, unsigned fallback)
{
    const char* e = getenv(name);
    return (e && *e) ? (unsigned)atoi(e) : fallback;
}
/* Screen shape: 0 the monitor's (when wider than 16:9), 1 16:9, 2 21:9, 3 32:9. */
static double aspect()
{
    constexpr double base = 16.0 / 9.0;
    if (cfg.wide == 2) return 64.0 / 27.0;
    if (cfg.wide == 3) return 32.0 / 9.0;
    if (cfg.wide == 0) {
        static const double monitor = [] { DEVMODEW m = {}; m.dmSize = sizeof m; return EnumDisplaySettingsW(nullptr, ENUM_CURRENT_SETTINGS, &m) && m.dmPelsHeight ? (double)m.dmPelsWidth / m.dmPelsHeight : 0.0; }();
        if (monitor > base * 1.01) return std::min(monitor, 32.0 / 9.0);
    }
    return base;
}
static unsigned wide_w(unsigned h) { return ((unsigned)(h * aspect() + 0.5) + 1) & ~1u; }
static unsigned effective_out_w() { return cfg.out_idx >= 0 ? wide_w((unsigned)kOutH[cfg.out_idx]) : env_number("D2_OUTPUT_WIDTH", 1280); }
static unsigned effective_out_h() { return cfg.out_idx >= 0 ? (unsigned)kOutH[cfg.out_idx] : env_number("D2_OUTPUT_HEIGHT", 720); }
static bool effective_fsr()
{
    if (cfg.fsr >= 0) return cfg.fsr != 0;
    const char* e = getenv("D2_UPSCALER");
    return e && strcmp(e, "fsr1") == 0;
}
static int effective_pct()
{
    if (cfg.scale_pct >= 0) return cfg.scale_pct;
    const unsigned rh = env_number("D2_RENDER_HEIGHT", 0);
    return rh ? (int)(rh * 100u / effective_out_h()) : 100;
}
static unsigned render_dim(unsigned out, int pct)
{
    unsigned v = (unsigned)((double)out * pct / 100.0 + 0.5);
    v &= ~1u;
    return v < 320 ? 320 : v > 8192 ? 8192 : v;
}
static bool restart_pending = false;
static ULONGLONG restart_armed_until = 0;

/* The choices made in the panel, as the environment variables the renderer reads. */
static void publish_video()
{
    if (cfg.out_idx >= 0 || cfg.scale_pct >= 0 || cfg.fsr >= 0) {
        const unsigned ow = effective_out_w(), oh = effective_out_h();
        const bool fsr = effective_fsr();
        int pct = effective_pct();
        if (fsr && pct > 100) pct = 100; // FSR 1 needs the render size to be at most the output size
        _putenv_s("D2_OUTPUT_WIDTH", std::to_string(ow).c_str());
        _putenv_s("D2_OUTPUT_HEIGHT", std::to_string(oh).c_str());
        _putenv_s("D2_RENDER_WIDTH", std::to_string(render_dim(ow, pct)).c_str());
        _putenv_s("D2_RENDER_HEIGHT", std::to_string(render_dim(oh, pct)).c_str());
        _putenv_s("D2_UPSCALER", fsr ? "fsr1" : "native");
        fprintf(stderr, "[d3d12][ui] start options: output %ux%u, internal %d%%, upscaler %s\n", ow, oh, pct, fsr ? "FSR1" : "native");
    }
}
/* Closing the menu: a new picture size, shape or HDR is applied between two frames, without leaving the game. */
static bool video_dirty = false, shape_dirty = false;
static void set_fullscreen(bool on);
static void close_panel();
static void apply_window_size(unsigned w, unsigned h);
static void cam_end(bool click);
static void apply_video()
{
    if (!video_dirty) return;
    video_dirty = false;
    publish_video();
    _putenv_s("D2_HDR", cfg.hdr ? "1" : "0");
    d2_graphics_request_reconfigure();
    if (shape_dirty) { shape_dirty = false; if (cfg.fullscreen) { set_fullscreen(false); set_fullscreen(true); } else apply_window_size(wide_w(cfg.height), cfg.height); }
}

/* Called before the DirectX 12 backend starts: turns the choices made in the panel into the environment variables the
 * renderer reads (output size, internal resolution, upscaler), and switches the image filters on. */
static void prepare()
{
    load_config();
    /* Nothing chosen yet: the largest output size that fits the monitor. */
    if (cfg.out_idx < 0 && !getenv("D2_OUTPUT_HEIGHT")) {
        DEVMODEW mode = {};
        mode.dmSize = sizeof mode;
        if (EnumDisplaySettingsW(nullptr, ENUM_CURRENT_SETTINGS, &mode)) {
            cfg.out_idx = 0;
            for (int i = 1; i < kOutCount; i++)
                if (kOutW[i] <= (int)mode.dmPelsWidth && kOutH[i] <= (int)mode.dmPelsHeight) cfg.out_idx = i;
        }
    }
    if (cfg.movie >= 0) _putenv_s("D3_MOVIE_SKIP", cfg.movie ? "0" : "1");
    publish_video();
    d2_trophy_lock_set(cfg.trophy_lock ? 1 : 0);
    if (!getenv("D2_POST_FILTERS")) _putenv_s("D2_POST_FILTERS", "1");
    if (cfg.hdr && !getenv("D2_HDR")) _putenv_s("D2_HDR", "1");
}

/* ---- window handling --------------------------------------------------------------------------------------- */

/* Game speed: chosen in the menu for this session, or the key held (at least 3x). */
constexpr double kSpeed[4] = {1.0, 1.5, 2.0, 3.0};
static int speed_pick = 0;
static bool turbo = false;
static void apply_speed() { d2_game_set_speed(turbo ? std::max(3.0, kSpeed[speed_pick]) : kSpeed[speed_pick]); }

#include "d3_controle_marca.inc"
static bool xinput_pad = false;   /* a controller is plugged in */
static bool sony_pad = false;     /* and it is a PlayStation one, seen through Steam or DS4Windows */
/* What the player has in the hands: the last thing moved or pressed. The mouse takes the hand of the game's menus away and brings the
 * pointer; the keyboard and the controller do the opposite; the button icons follow. */
enum { D_PAD, D_KEYS, D_MOUSE };
static int device = D_KEYS;
static void fill_caps();
static void apply_icons()
{
    const int style = cfg.icons ? (int)cfg.icons : device != D_PAD ? 3 : xinput_pad && !sony_pad ? 2 : 1;
    if (style == 3) fill_caps();
    d2_texture_set_buttons(style == 3 ? d2glass::key_buttons : style == 2 ? d2glass::xbox_buttons : nullptr);
}
static bool pointer_shown();
static bool pointer_over_ours();
static void use_device(int d)
{
    if (d == device) return;
    device = d; d3_mouse_in_use(d == D_MOUSE); apply_icons();
    if (pointer_over_ours()) SetCursor(pointer_shown() ? pointer() : nullptr);
}

static void apply_keymap() { ps3_pad_set_keyboard_map(cfg.keys, kPadKeys); fill_caps(); }

// Image filter strengths for the post pass of the SDK backend (same table as the Vulkan panel).
static void apply_post()
{
    static const float sharpen[4] = {0.f, 0.3f, 0.6f, 1.0f}, scan[4] = {0.f, 0.2f, 0.4f, 0.6f}, mask[4] = {0.f, 0.25f, 0.5f, 0.75f},
                       vig[4] = {0.f, 0.3f, 0.55f, 0.8f}, sat[4] = {1.f, 1.15f, 1.3f, 1.5f}, con[4] = {1.f, 1.05f, 1.1f, 1.15f};
    const float params[8] = {sharpen[cfg.sharpen], scan[cfg.scanlines], mask[cfg.crt_mask], vig[cfg.vignette], sat[cfg.vivid], con[cfg.vivid],
                             cfg.aa ? 1.f : 0.f, 0.f};
    const bool active = cfg.sharpen || cfg.scanlines || cfg.crt_mask || cfg.vignette || cfg.vivid || cfg.aa;
    d2_graphics_set_post(params, active ? 1 : 0);
    d2_graphics_set_outline((int)cfg.outline);
    d2_graphics_set_hd((int)cfg.hd);
    apply_icons();
    d2_graphics_set_interp((int)cfg.interp);
    d2_graphics_set_hdr((int)cfg.hdr);
    d2_graphics_set_pause_unfocused(cfg.pause_focus ? 1 : 0);
}

#include "d3_fps.inc"
#include "d3_abertura.inc"

static void apply_window_size(unsigned w, unsigned h)
{
    cfg.width = w;
    cfg.height = h;
    if (!game || cfg.fullscreen) return;
    RECT r = {0, 0, (LONG)w, (LONG)h};
    AdjustWindowRect(&r, (DWORD)GetWindowLongPtrA(game, GWL_STYLE), FALSE);
    SetWindowPos(game, nullptr, 0, 0, r.right - r.left, r.bottom - r.top, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
}

static LRESULT CALLBACK backdrop_proc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    if (m == WM_ERASEBKGND) {
        RECT r;
        GetClientRect(h, &r);
        FillRect((HDC)w, &r, (HBRUSH)GetStockObject(BLACK_BRUSH));
        return 1;
    }
    if (m == WM_SETCURSOR) { SetCursor(nullptr); return TRUE; }
    return DefWindowProcW(h, m, w, l);
}

/* Borderless fullscreen. The game image keeps its 16:9 shape: when the monitor is wider, the game window is centred
 * and a black window behind it (its owner) fills the rest of the monitor. */
static void set_fullscreen(bool on)
{
    static WINDOWPLACEMENT previous = {sizeof(WINDOWPLACEMENT)};
    static LONG_PTR previous_style = 0;
    if (!game || on == cfg.fullscreen) return;
    if (on) {
        MONITORINFO mi = {sizeof(mi)};
        if (!GetWindowPlacement(game, &previous) || !GetMonitorInfoA(MonitorFromWindow(game, MONITOR_DEFAULTTONEAREST), &mi)) return;
        previous_style = GetWindowLongPtrA(game, GWL_STYLE);
        const int mx = mi.rcMonitor.left, my = mi.rcMonitor.top;
        const int mw = mi.rcMonitor.right - mi.rcMonitor.left, mh = mi.rcMonitor.bottom - mi.rcMonitor.top;
        int gw = mw, gh = mh;
        const double shape = (double)effective_out_w() / effective_out_h();
        if (mw > mh * shape * 1.005) gw = (int)(mh * shape + 0.5); /* wider than the picture */
        else if (mw * 1.005 < mh * shape) gh = (int)(mw / shape + 0.5); /* taller than the picture */
        const bool bars = gw != mw || gh != mh;
        if (bars) {
            if (!backdrop) {
                WNDCLASSEXW wc = {sizeof(wc)};
                wc.lpfnWndProc = backdrop_proc;
                wc.hInstance = GetModuleHandleW(nullptr);
                wc.lpszClassName = L"d2_letterbox";
                RegisterClassExW(&wc);
                backdrop = CreateWindowExW(WS_EX_TOOLWINDOW, L"d2_letterbox", L"", WS_POPUP, mx, my, mw, mh, nullptr, nullptr,
                                           GetModuleHandleW(nullptr), nullptr);
            }
            if (backdrop) {
                SetWindowPos(backdrop, nullptr, mx, my, mw, mh, SWP_NOZORDER | SWP_NOACTIVATE);
                ShowWindow(backdrop, SW_SHOWNOACTIVATE);
                SetWindowLongPtrA(game, GWLP_HWNDPARENT, (LONG_PTR)backdrop); /* owned: always above the black window */
            }
        }
        SetWindowLongPtrA(game, GWL_STYLE, (previous_style & ~(LONG_PTR)WS_OVERLAPPEDWINDOW) | WS_VISIBLE);
        SetWindowPos(game, HWND_TOP, mx + (mw - gw) / 2, my + (mh - gh) / 2, gw, gh, SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
    } else {
        SetWindowLongPtrA(game, GWL_STYLE, previous_style ? previous_style : (LONG_PTR)(WS_OVERLAPPEDWINDOW | WS_VISIBLE));
        SetWindowLongPtrA(game, GWLP_HWNDPARENT, 0);
        if (backdrop) ShowWindow(backdrop, SW_HIDE);
        SetWindowPlacement(game, &previous);
        SetWindowPos(game, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
    }
    cfg.fullscreen = on;
    SetForegroundWindow(game);
}

/* ---- key names --------------------------------------------------------------------------------------------- */

static std::string key_name(int vk)
{
    switch (vk) {
    case VK_UP: return L("Seta cima", "Up");
    case VK_DOWN: return L("Seta baixo", "Down");
    case VK_LEFT: return L("Seta esq.", "Left");
    case VK_RIGHT: return L("Seta dir.", "Right");
    case VK_RETURN: return "Enter";
    case VK_TAB: return "Tab";
    case VK_SPACE: return L("Espaço", "Space");
    case VK_BACK: return "Backspace";
    case VK_SHIFT: return "Shift";
    case VK_CONTROL: return "Ctrl";
    case VK_MENU: return "Alt";
    case VK_CAPITAL: return "Caps";
    case VK_DELETE: return "Del";
    case VK_INSERT: return "Ins";
    case VK_HOME: return "Home";
    case VK_END: return "End";
    case VK_PRIOR: return "PgUp";
    case VK_NEXT: return "PgDn";
    case VK_SNAPSHOT: return "Print Screen";
    default: break;
    }
    if ((vk >= '0' && vk <= '9') || (vk >= 'A' && vk <= 'Z')) return std::string(1, (char)vk);
    if (vk >= VK_NUMPAD0 && vk <= VK_NUMPAD9) return "Num" + std::string(1, (char)('0' + (vk - VK_NUMPAD0)));
    if (vk >= VK_F1 && vk <= VK_F12) return "F" + std::to_string(vk - VK_F1 + 1);
    char name[64] = {};
    if (GetKeyNameTextA((LONG)(MapVirtualKeyA((UINT)vk, MAPVK_VK_TO_VSC) << 16), name, (int)sizeof name) > 0) return name;
    return "VK" + std::to_string(vk);
}

/* The same keys, short enough for the 30x26 cells of the game's sheet of buttons. */
static void fill_caps()
{
    std::vector<std::wstring> caps;
    for (int i = 4; i < kPadKeys; i++) {
        const int vk = cfg.keys[i]; const wchar_t* t = nullptr;
        switch (vk) {
        case VK_UP: t = L"\u2191"; break; case VK_DOWN: t = L"\u2193"; break; case VK_LEFT: t = L"\u2190"; break; case VK_RIGHT: t = L"\u2192"; break;
        case VK_SPACE: t = cfg.lang ? L"Spc" : L"Esp"; break; case VK_BACK: t = L"Bksp"; break; default: break;
        }
        caps.push_back(t ? std::wstring(t) : W(key_name(vk)));
    }
    if (caps == d2glass::caps) return;
    d2glass::caps.swap(caps); d2_texture_buttons_again();
}

static bool key_bindable(int vk)
{
    return vk > 0 && vk < 255 && vk != VK_F1 && vk != VK_F10 && vk != VK_F11 && vk != VK_ESCAPE && vk != VK_LWIN && vk != VK_RWIN && vk != VK_APPS;
}

static bool keys_are(const int (&k)[kKeys]) { return std::equal(k, k + kKeys, cfg.keys); }

static void assign_key(int index, int vk)
{
    if (index < 0 || index >= kKeys) return;
    for (int i = 0; i < kKeys; i++)
        if (i != index && cfg.keys[i] == vk) cfg.keys[i] = cfg.keys[index];
    cfg.keys[index] = vk;
    fprintf(stderr, "[d3d12][keys] action %d -> VK %d\n", index, vk);
    apply_keymap();
}

/* ---- actions ----------------------------------------------------------------------------------------------- */

static void panel_redraw() { if (panel) InvalidateRect(panel, nullptr, FALSE); }
static bool api_armed() { return GetTickCount64() < api_armed_until; }


/* ---- cheats / characters tabs (the engine lives in this process: direct calls, no pipe) ------------------------- */

static D2CheatsSnapshot csnap;
static bool csnap_ok = false;
static const D2CheatsField* gfields = nullptr;
static const D2CheatsField* cfields = nullptr;
static unsigned gcount = 0, ccount = 0;
static int cunit = 0, chpage = 0;

static void cheats_refresh()
{
    gcount = d2_cheats_fields(D2_CHEATS_GENERAL, &gfields);
    ccount = d2_cheats_fields(D2_CHEATS_CHARACTER, &cfields);
    std::memset(&csnap, 0, sizeof csnap);
    csnap_ok = d2_cheats_snapshot(&csnap) != 0;
    csnap.status[sizeof csnap.status - 1] = 0;
}

/* The engine labels are English; show Portuguese when the panel is in Portuguese (stat abbreviations stay as they are). */
static std::string tr_label(const char* english)
{
    if (cfg.lang) return english;
    static const struct { const char *en, *pt; } table[] = {
        {"Bonus Gauge", "Barra de bônus"}, {"Bonus Gauge progress", "Progresso da barra"}, {"Cheat Shop CP", "Loja: CP"},
        {"Cheat Shop EXP %", "Loja: EXP %"}, {"Cheat Shop Mana %", "Loja: Mana %"}, {"Cheat Shop HL %", "Loja: HL %"},
        {"Cheat Shop Weapon mastery %", "Loja: maestria de arma %"}, {"Cheat Shop Skill EXP %", "Loja: EXP de habilidade %"},
        {"Level", "Nível"}, {"Max HP", "HP máx."}, {"Max SP", "SP máx."}, {"Class ID", "ID da classe"},
        {"Movement (base)", "Movimento (base)"}, {"Jump (base)", "Salto (base)"}, {"Counters (base)", "Contra-ataques (base)"},
        {"Throw range (base)", "Alcance de arremesso"}, {"Critical % (base)", "Crítico % (base)"}};
    for (const auto& e : table)
        if (!strcmp(e.en, english)) return e.pt;
    const std::string label = english;
    const std::string apt = " aptitude %";
    if (label.size() > apt.size() && label.compare(label.size() - apt.size(), apt.size(), apt) == 0)
        return "Aptidão " + label.substr(0, label.size() - apt.size()) + " %";
    if (label.rfind("Base ", 0) == 0) return label.substr(5) + " base";
    return label;
}

static unsigned long long edit_value(unsigned long long cur, const D2CheatsField& f, int dir)
{
    const bool shift = (GetKeyState(VK_SHIFT) & 0x8000) != 0, ctrl = (GetKeyState(VK_CONTROL) & 0x8000) != 0;
    if (shift && ctrl && !nt_dentro) return dir > 0 ? f.maximum : f.minimum;
    unsigned long long step = 1; /* follows the size of the number: 26 moves by 1, 40.026 by 1.000 */
    if (f.maximum > 10000ull) for (unsigned long long v = cur; v >= 100; v /= 10) step *= 10;
    if (nt_dentro ? nt_passo == 1 : shift) step *= 10ull;
    else if (nt_dentro ? nt_passo == 2 : ctrl) step *= 100ull;
    if (dir > 0) return (cur + step > f.maximum || cur + step < cur) ? f.maximum : cur + step;
    return cur < f.minimum + step ? f.minimum : cur - step;
}

static unsigned char_pages() { return ccount ? (ccount + kCharPerPage - 1) / kCharPerPage : 1; }

static ULONGLONG tr_test_until = 0;   // shows "pop-up sent" in the hint for a few seconds

static void cheat_activate(int act, int dir)
{
    if (act == A_TR_TEST_OK || act == A_TR_TEST_BLK) {
        d2_trophy_test_event(act == A_TR_TEST_BLK ? 1 : 0, 1);
        tr_test_until = GetTickCount64() + 5000;
        return;
    }
    cheats_refresh();
    if (act == A_CH_LOCK) {
        cfg.trophy_lock = cfg.trophy_lock ? 0u : 1u;
        d2_trophy_lock_set(cfg.trophy_lock ? 1 : 0);
        save_config();
        return;
    }
    if (act == A_CH_UNIT) {
        if (csnap.party_count) cunit = (cunit + dir + (int)csnap.party_count) % (int)csnap.party_count;
        d2_cheats_select_unit(cunit);
        return;
    }
    if (act == A_CH_PAGE) {
        chpage = (chpage + dir + (int)char_pages()) % (int)char_pages();
        return;
    }
    if (!csnap_ok || !csnap.ready) return;   // edits need a loaded save
    if (act >= A_CH_TOG0 && act < A_CH_TOG0 + 4) {
        static const char* names[4] = {"hp_lock", "sp_lock", "one_hit", "free_shop"};
        const int now[4] = {csnap.hp_lock, csnap.sp_lock, csnap.one_hit, csnap.free_shop};
        d2_cheats_set_toggle(names[act - A_CH_TOG0], now[act - A_CH_TOG0] ? 0 : 1);
    } else if (act == A_CH_EXP) {
        unsigned cur = csnap.exp_multiplier ? csnap.exp_multiplier : 1u;
        cur = dir > 0 ? (cur >= 1024u ? 1u : cur * 2u) : (cur <= 1u ? 1024u : cur / 2u);
        d2_cheats_set_exp_multiplier(cur);
    } else if (act == A_CH_OFF) {
        d2_cheats_disable_all();
    } else if (act == A_CH_PRESET) {
        d2_cheats_preset(dir > 0 ? 0 : 1, 0);   // click: load the default preset; right click: save the current ones as default
    } else if (act >= A_CH_GEN0 && act < A_CH_GEN0 + 9) {
        const unsigned i = (unsigned)(act - A_CH_GEN0);
        if (i < gcount) d2_cheats_set_general(gfields[i].key, edit_value(csnap.general[i], gfields[i], dir), D2_CHEATS_ANY_GENERATION);
    } else if (act >= A_CH_CHR0 && act < A_CH_CHR0 + kCharPerPage) {
        const unsigned i = (unsigned)chpage * kCharPerPage + (unsigned)(act - A_CH_CHR0);
        if (i < ccount && csnap.unit == cunit)
            d2_cheats_set_character((unsigned)cunit, cfields[i].key, edit_value(csnap.character[i], cfields[i], dir), csnap.generation);
    }
}

static std::string grouped(unsigned long long v)
{
    std::string t = std::to_string(v);
    for (int i = (int)t.size() - 3; i > 0; i -= 3) t.insert((size_t)i, cfg.lang ? "," : ".");
    return t;
}

struct Cell { int act; std::string label, value; bool enabled; };

static int layout_cells(Cell* cells)
{
    int n = 0;
    auto add = [&](int act, const std::string& label, const std::string& value, bool enabled) {
        if (n < kCells) cells[n++] = Cell{act, label, value, enabled};
    };
    const bool ok = csnap_ok && csnap.ready;
    auto onoff = [&](int v) { return std::string("« ") + (v ? L("Ligado", "On") : L("Desligado", "Off")) + " »"; };
    if (page == P_CHEATS) {
        add(A_CH_TOG0 + 0, L("HP infinito", "Infinite HP"), ok ? onoff(csnap.hp_lock) : "-", ok);
        add(A_CH_TOG0 + 1, L("SP infinito", "Infinite SP"), ok ? onoff(csnap.sp_lock) : "-", ok);
        add(A_CH_TOG0 + 2, L("Derrotar com 1 golpe", "One hit kills"), ok ? onoff(csnap.one_hit) : "-", ok);
        add(A_CH_TOG0 + 3, L("HL nunca diminui", "HL never drops"), ok ? onoff(csnap.free_shop) : "-", ok);
        add(A_CH_EXP, L("Multiplicador de EXP", "EXP multiplier"), ok ? "« x" + std::to_string(csnap.exp_multiplier ? csnap.exp_multiplier : 1u) + " »" : "-", ok);
        for (unsigned i = 0; i < gcount && i < 9; i++)
            add(A_CH_GEN0 + (int)i, tr_label(gfields[i].label), ok ? grouped(csnap.general[i]) : "-", ok);
        add(A_CH_OFF, L("Desligar todos", "Turn all off"), "", ok);
    } else {
        std::string who = "-";
        if (csnap_ok && csnap.party_count) {
            if (cunit >= (int)csnap.party_count) cunit = 0;
            who = std::string("« ") + csnap.party[cunit].name + "  Lv " + std::to_string(csnap.party[cunit].level) + " »";
        }
        add(A_CH_UNIT, L("Personagem", "Character"), who, csnap_ok && csnap.party_count > 0);
        if (char_pages() > 1) add(A_CH_PAGE, L("Campos", "Fields"), "« " + std::to_string(chpage + 1) + "/" + std::to_string(char_pages()) + " »", true);
        const bool have = ok && csnap.unit == cunit;
        for (int k = 0; k < kCharPerPage; k++) {
            const unsigned i = (unsigned)chpage * kCharPerPage + (unsigned)k;
            if (i >= ccount) break;
            add(A_CH_CHR0 + k, tr_label(cfields[i].label), have ? grouped(csnap.character[i]) : "-", have);
        }
    }
    return n;
}

static void place_panel();
static bool movie_on() { const char* e = getenv("D3_MOVIE_SKIP"); return cfg.movie >= 0 ? cfg.movie != 0 : e && *e == '0'; }
/* A value in the game's own settings is one more press of the button there: the menu steps aside and lets it through. */
static bool from_game = false;                          /* opened by the "Settings" row of the game */
static ULONGLONG quit_armed_until = 0;
static bool hover_first = false;                        /* keyboard and controller start on the first row */
static void trofeus_refresh();
static void trofeus_filtrar();
static void trofeus_filtro(int dir);
constexpr int A_TR_CARD = 400, A_TR_FILTER = 398;
static void activate(int act, int dir)
{
    if (act >= A_KEY0 && act < A_KEY0 + kKeys) {
        if (dir == 1) listening = act - A_KEY0;
        else listening = -1;
        panel_redraw();
        return;
    }
    listening = -1;
    if (act != A_API) api_armed_until = 0;
    if (act != A_RESTART) restart_armed_until = 0;
    if (act != A_QUIT) quit_armed_until = 0;
    if (act >= A_TR_CARD) return;
    if (act == A_TR_FILTER) { trofeus_filtro(dir); panel_redraw(); return; }
    if (act >= A_TAB0 && act < A_TAB0 + kTabs) {
        page = act - A_TAB0;
        cfg.menu_page = (unsigned)page;
        if (page == P_CHARS) { cheats_refresh(); d2_cheats_select_unit(cunit); }
        if (page == P_TROPHIES) trofeus_refresh();
        hover_first = device != D_MOUSE;
        save_config();
        panel_redraw();
        return;
    }
    if (act >= A_CH_TOG0) { cheat_activate(act, dir); panel_redraw(); return; }
    switch (act) {
    case A_MODE: set_fullscreen(!cfg.fullscreen); if (is_open) { place_panel(); SetForegroundWindow(panel); SetFocus(panel); } break;
    case A_WINSIZE: {
        if (cfg.fullscreen) return;
        int cur = 0;
        for (int i = 0; i < kResCount; i++)
            if ((unsigned)kResH[i] <= cfg.height) cur = i;
        cur = (cur + dir + kResCount) % kResCount;
        apply_window_size(wide_w((unsigned)kResH[cur]), (unsigned)kResH[cur]);
        if (is_open) place_panel();
        break;
    }
    case A_VSYNC: do cfg.vsync = (cfg.vsync + 3 + (dir < 0 ? -1 : 1)) % 3; while (cfg.vsync == 2 && !d2_display_vrr_ready()); d2_graphics_set_vsync((int)cfg.vsync); break;
    case A_OUTRES: {
        int cur = 1;
        for (int i = 0; i < kOutCount; i++)
            if ((unsigned)kOutH[i] <= effective_out_h()) cur = i;
        cfg.out_idx = (cur + dir + kOutCount) % kOutCount;
        video_dirty = true;
        break;
    }
    case A_SCALE: {
        int cur = 2;
        for (int i = 0; i < kScaleCount; i++)
            if (kScalePct[i] <= effective_pct()) cur = i;
        int next = (cur + dir + kScaleCount) % kScaleCount;
        if (effective_fsr() && kScalePct[next] > 100) next = dir > 0 ? 0 : 2; // FSR 1 cannot render above the output size
        cfg.scale_pct = kScalePct[next];
        video_dirty = true;
        break;
    }
    case A_UPSCALER:
        cfg.fsr = effective_fsr() ? 0 : 1;
        if (cfg.fsr && effective_pct() > 100) cfg.scale_pct = 100;
        video_dirty = true;
        break;
    case A_RESTART:
        if (dir != 1) { restart_armed_until = 0; break; }
        if (GetTickCount64() >= restart_armed_until) { restart_armed_until = GetTickCount64() + 6000; panel_redraw(); return; }
        restart_armed_until = 0;
        save_config();
        fprintf(stderr, "[d3d12] restart requested to apply the new start options\n");
        restart_pending = false;
        close_panel();   /* an open menu holds the game still, and this copy would never finish */
        d2_restart_with_api(-1);
        return;
    case A_FPS: cfg.fps = (cfg.fps + 3 + (unsigned)dir) % 3; ensure_fps_window(); fps_draw(); break;
    case A_FPSPOS: { static const unsigned next[4] = {1, 3, 0, 2}, back[4] = {2, 0, 3, 1}; cfg.fpspos = dir > 0 ? next[cfg.fpspos] : back[cfg.fpspos]; fps_draw(); break; }   /* round the corners */
    case A_FINGER: cfg.finger ^= 1u; d3_mouse_hide_hand((int)cfg.finger); break;
    case A_MOVIE: cfg.movie = movie_on() ? 0 : 1; break;
    case A_ORIGINAL:
        if (!from_game || dir != 1) return;
        close_panel(); d3_pad_release(1);
        return;
    case A_QUIT:
        if (dir != 1) { quit_armed_until = 0; break; }
        if (GetTickCount64() >= quit_armed_until) { quit_armed_until = GetTickCount64() + 6000; panel_redraw(); return; }
        save_config(); close_panel(); PostMessageW(game, WM_CLOSE, 0, 0);
        return;
    case A_SHARPEN: cfg.sharpen = (cfg.sharpen + 4 + (unsigned)dir) % 4; apply_post(); break;
    case A_SCAN: cfg.scanlines = (cfg.scanlines + 4 + (unsigned)dir) % 4; apply_post(); break;
    case A_MASK: cfg.crt_mask = (cfg.crt_mask + 4 + (unsigned)dir) % 4; apply_post(); break;
    case A_VIGNETTE: cfg.vignette = (cfg.vignette + 4 + (unsigned)dir) % 4; apply_post(); break;
    case A_VIVID: cfg.vivid = (cfg.vivid + 4 + (unsigned)dir) % 4; apply_post(); break;
    case A_AA: cfg.aa = cfg.aa ? 0u : 1u; apply_post(); break;
    case A_PAUSE: cfg.pause_focus = cfg.pause_focus ? 0u : 1u; apply_post(); break;
    case A_HDR: {
        const unsigned old = cfg.hdr;
        cfg.hdr = (cfg.hdr + 4 + (unsigned)dir) % 4;
        if ((old == 0) != (cfg.hdr == 0)) video_dirty = true; // the swap chain format changes
        apply_post();
        break;
    }
    case A_INTERP: { static const unsigned rate[6] = {0, 1, 120, 144, 180, 240}; int k = 1; for (int i = 0; i < 6; i++) if (rate[i] == cfg.interp) k = i;
        cfg.interp = rate[(k + 6 + dir) % 6]; d2_graphics_set_interp((int)cfg.interp); break; }
    case A_WIDE: cfg.wide = (cfg.wide + 4 + (unsigned)dir) % 4; video_dirty = shape_dirty = true; break;
    case A_PACK: cfg.pack ^= 1u; d3_pack_set((int)cfg.pack); break;
    case A_MOUSE: set_mouse(!cfg.mouse); break;
    case A_CAM: cfg.cam = (cfg.cam + 4u + (unsigned)dir) % 4u; break;
    case A_CAM_KEEP: cfg.cam_keep = (cfg.cam_keep + 3u + (unsigned)dir) % 3u; break;
    case A_ICONS: cfg.icons = (cfg.icons + 4 + (unsigned)dir) % 4; apply_icons(); break;
    case A_SPEED: speed_pick = (speed_pick + 4 + dir) % 4; apply_speed(); break;
    case A_HD: cfg.hd = (cfg.hd + 3 + (unsigned)dir) % 3; apply_post(); break;
    case A_LANG: cfg.lang = cfg.lang ? 0u : 1u; restart_pending = !restart_pending; break; /* the texts are read when the game starts */
    case A_TEXDUMP: cfg.texdump = !d2_texture_dump_enabled(); d2_texture_set_dump(cfg.texdump ? 1 : 0); break;
    case A_API:
#ifdef D2_VULKAN_GAME_BACKEND
        if (dir != 1) { api_armed_until = 0; break; }
        if (!api_armed()) { api_armed_until = GetTickCount64() + 6000; panel_redraw(); return; }
        api_armed_until = 0;
        save_config();
        fprintf(stderr, "[d3d12] graphics API switch requested: restarting with Vulkan\n");
        d2_restart_with_api(1);
#endif
        break;
    case A_RESET:
        if (page == P_FILTERS) {
            cfg.crt_mask = cfg.vignette = cfg.vivid = cfg.aa = cfg.outline = 0;
            cfg.sharpen = cfg.scanlines = 1;
            cfg.hd = 2;
            if (cfg.hdr) video_dirty = true;
            cfg.hdr = 0;
            apply_post();
        } else {
            cfg.vsync = 0;
            cfg.wide = 0; cfg.interp = 1; d2_graphics_set_interp(1);
            cfg.out_idx = 2; cfg.scale_pct = 100; cfg.fsr = 0;
            video_dirty = shape_dirty = true;
            d2_graphics_set_vsync(0);
            if (!cfg.fullscreen) set_fullscreen(true);
        }
        break;
    case A_KEYS_RESET:
        { const bool wasd = keys_are(kDefaultKeys);
          for (int i = 0; i < kKeys; i++) cfg.keys[i] = wasd ? kWasdKeys[i] : kDefaultKeys[i]; }
        apply_keymap();
        break;
    case A_CLOSE: break; /* handled by the caller */
    default: return;
    }
    save_config();
    panel_redraw();
}

/* ---- drawing ----------------------------------------------------------------------------------------------- */

/* Window/taskbar icon from the exe's icon resource (id 1, see app.rc). */
static void d2_set_window_icon(HWND w)
{
    HINSTANCE hi = GetModuleHandleW(nullptr);
    HICON big = (HICON)LoadImageW(hi, MAKEINTRESOURCEW(1), IMAGE_ICON, GetSystemMetrics(SM_CXICON), GetSystemMetrics(SM_CYICON), LR_DEFAULTCOLOR);
    HICON small_icon = (HICON)LoadImageW(hi, MAKEINTRESOURCEW(1), IMAGE_ICON, GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), LR_DEFAULTCOLOR);
    if (w && big) SendMessageW(w, WM_SETICON, ICON_BIG, (LPARAM)big);
    if (w && small_icon) SendMessageW(w, WM_SETICON, ICON_SMALL, (LPARAM)small_icon);
}

static COLORREF rgb(int r, int g, int b) { return RGB(r, g, b); }
static COLORREF mix(COLORREF a, COLORREF b, double t)
{
    return RGB((int)(GetRValue(a) + (GetRValue(b) - GetRValue(a)) * t), (int)(GetGValue(a) + (GetGValue(b) - GetGValue(a)) * t),
               (int)(GetBValue(a) + (GetBValue(b) - GetBValue(a)) * t));
}

static void gradient(HDC dc, int x, int y, int w, int h, COLORREF top, COLORREF bottom)
{
    if (w <= 0 || h <= 0) return;
    const int steps = h < 48 ? h : 48;
    for (int i = 0; i < steps; i++) {
        const int y0 = y + h * i / steps, y1 = y + h * (i + 1) / steps;
        HBRUSH brush = CreateSolidBrush(mix(top, bottom, steps > 1 ? (double)i / (steps - 1) : 0.0));
        RECT r = {x, y0, x + w, y1};
        FillRect(dc, &r, brush);
        DeleteObject(brush);
    }
}

static void fill(HDC dc, int x, int y, int w, int h, COLORREF c)
{
    HBRUSH brush = CreateSolidBrush(c);
    RECT r = {x, y, x + w, y + h};
    FillRect(dc, &r, brush);
    DeleteObject(brush);
}

static void text_outline(HDC dc, int x, int y, const std::string& utf8, COLORREF color, COLORREF ink, int o)
{
    const std::wstring t = W(utf8);
    if (t.empty()) return;
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, ink);
    for (int dy = -o; dy <= o; dy++)
        for (int dx = -o; dx <= o; dx++)
            if (dx || dy) TextOutW(dc, x + dx, y + dy, t.c_str(), (int)t.size());
    SetTextColor(dc, color);
    TextOutW(dc, x, y, t.c_str(), (int)t.size());
}

static int text_width(HDC dc, const std::string& utf8)
{
    const std::wstring t = W(utf8);
    SIZE size = {0, 0};
    GetTextExtentPoint32W(dc, t.c_str(), (int)t.size(), &size);
    return size.cx;
}

static HFONT make_font(int px) { return CreateFontW(-px, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI"); }

struct Row { int act; std::string label, value; bool enabled, button; };

static void layout_rows(Row* rows, std::string& hint)
{
    const std::string on_off[2] = {std::string("« ") + L("Desligado", "Off") + " »", std::string("« ") + L("Ligado", "On") + " »"};
    char res[48];
    snprintf(res, sizeof res, "« %u × %u »", cfg.width, cfg.height);
    for (int i = 0; i < kRows; i++) rows[i] = Row{A_NONE, "", "", false, false};
    const std::string smooth = cfg.interp == 0 ? on_off[0] : cfg.interp == 1 ? std::string("« ") + L("Do monitor", "Match monitor") + " »" : "« " + std::to_string(cfg.interp) + " fps »";
    if (page == P_GAME) {
        static const char* const speeds[4] = {"« x1 »", "« x1.5 »", "« x2 »", "« x3 »"};
        const std::string fps[3] = {on_off[0], std::string("« ") + L("Simples", "Simple") + " »", std::string("« ") + L("Detalhado", "Detailed") + " »"};
        const std::string pos[4] = {std::string("« ") + L("Acima, à esquerda", "Top left") + " »", std::string("« ") + L("Acima, à direita", "Top right") + " »",
                                    std::string("« ") + L("Abaixo, à esquerda", "Bottom left") + " »", std::string("« ") + L("Abaixo, à direita", "Bottom right") + " »"};
        rows[0] = Row{A_ORIGINAL, L("Opções originais do jogo", "The game's own settings"), from_game ? "" : L("pela linha Opções do menu do jogo", "from Settings in the game's menu"), from_game, from_game};
        rows[1] = Row{A_LANG, L("Idioma", "Language"), cfg.lang ? "« English »" : "« Português »", true, false};
        rows[2] = Row{A_SPEED, L("Velocidade do jogo", "Game speed"), speeds[speed_pick], true, false};
        rows[3] = Row{A_FPS, L("Mostrar FPS", "Show FPS"), fps[cfg.fps], true, false};
        rows[4] = Row{A_FPSPOS, L("Lugar do FPS", "FPS position"), pos[cfg.fpspos], cfg.fps != 0, false};
        rows[5] = Row{A_PAUSE, L("Pausar ao perder o foco", "Pause when unfocused"), on_off[cfg.pause_focus ? 1 : 0], true, false};
        rows[6] = Row{A_MOVIE, L("Vídeo de abertura", "Opening movie"), on_off[movie_on() ? 1 : 0], true, false};
        if (restart_pending)
            rows[8] = Row{A_RESTART, GetTickCount64() < restart_armed_until ? L("De novo para reiniciar o jogo", "Again to restart the game") : L("Reiniciar para trocar o idioma", "Restart to change the language"), "", true, true};
        rows[9] = Row{A_QUIT, GetTickCount64() < quit_armed_until ? L("De novo: sair sem salvar", "Again: quit without saving") : L("Sair para o Windows", "Quit to Windows"), "", true, true};
        hint = std::string(L("O jogo fica parado enquanto este menu está aberto. O idioma e o vídeo de abertura valem na próxima vez que o jogo abrir. Para acelerar só um trecho, segure ",
                             "The game stands still while this menu is open. The language and the opening movie change the next time the game opens. To speed up for a moment, hold ")) + key_name(cfg.keys[kTurboKey]) + ".";
    } else if (page == P_VIDEO) {
        rows[0] = Row{A_MODE, L("Modo de tela", "Display mode"), cfg.fullscreen ? std::string("« ") + L("Tela cheia", "Fullscreen") + " »" : std::string("« ") + L("Janela", "Windowed") + " »", true, false};
        rows[1] = Row{A_WINSIZE, L("Tamanho da janela", "Window size"), cfg.fullscreen ? L("só em modo janela", "windowed mode only") : res, !cfg.fullscreen, false};
        char out_text[48], scale_text[64];
        snprintf(out_text, sizeof out_text, "« %u × %u »", effective_out_w(), effective_out_h());
        snprintf(scale_text, sizeof scale_text, "« %d%%  (%u × %u) »", effective_pct(), render_dim(effective_out_w(), effective_pct()),
                 render_dim(effective_out_h(), effective_pct()));
        rows[2] = Row{A_OUTRES, L("Resolução de saída", "Output resolution"), out_text, true, false};
        rows[3] = Row{A_SCALE, L("Resolução interna", "Internal resolution"), scale_text, true, false};
        rows[4] = Row{A_UPSCALER, "Upscaler", effective_fsr() ? "« AMD FSR 1.0 »" : "« Bilinear »", true, false};
        rows[5] = Row{A_VSYNC, "V-Sync", cfg.vsync == 2 ? "« G-Sync / FreeSync »" : on_off[cfg.vsync], true, false};
        const std::string shapes[4] = {std::string("« ") + L("Do monitor", "Match monitor") + " »", "« 16:9 »", "« 21:9 »", "« 32:9 »"};
        rows[6] = Row{A_WIDE, L("Formato da tela", "Screen shape"), shapes[cfg.wide], true, false};
        rows[7] = Row{A_PACK, L("Pack HD do Vita", "Vita HD pack"), d3_pack_ready() ? on_off[cfg.pack ? 1 : 0] : std::string(L("adicione em Extras, no launcher", "add it in Extras, in the launcher")), d3_pack_ready() != 0, false};
        rows[8] = Row{A_INTERP, L("Quadros extras (fluidez)", "Extra frames (smooth)"), smooth, true, false};
        rows[10] = Row{A_RESET, L("Restaurar padrões", "Restore defaults"), "", true, true};
        hint = L("As mudanças valem ao fechar este menu, sem sair do jogo. O FSR 1.0 funciona com resolução interna até 100%.",
                 "Changes apply when this menu closes, without leaving the game. FSR 1.0 works with an internal resolution up to 100%.");
    } else if (page == P_FILTERS) {
        const std::string levels[4] = {std::string("« ") + L("Desligado", "Off") + " »", std::string("« ") + L("Leve", "Low") + " »",
                                       std::string("« ") + L("Médio", "Medium") + " »", std::string("« ") + L("Forte", "Strong") + " »"};
        rows[0] = Row{A_SHARPEN, L("Nitidez", "Sharpness"), levels[cfg.sharpen], true, false};
        rows[1] = Row{A_SCAN, "Scanlines", levels[cfg.scanlines], true, false};
        rows[2] = Row{A_MASK, L("Máscara CRT", "CRT mask"), levels[cfg.crt_mask], true, false};
        rows[3] = Row{A_VIGNETTE, L("Vinheta", "Vignette"), levels[cfg.vignette], true, false};
        rows[4] = Row{A_VIVID, L("Cores vivas", "Vivid colors"), levels[cfg.vivid], true, false};
        rows[5] = Row{A_AA, L("Suavização (FXAA)", "Anti-aliasing (FXAA)"), on_off[cfg.aa ? 1 : 0], true, false};
        const std::string hd[3] = {"« Original »", "« HD »", std::string("« ") + L("Pixel perfeito", "Pixel perfect") + " »"};
        rows[6] = Row{A_HD, L("Personagens e texturas", "Sprites and textures"), hd[cfg.hd], true, false};
        rows[7] = Row{A_HDR, "HDR", levels[cfg.hdr], true, false};
        rows[9] = Row{A_RESET, L("Restaurar padrões", "Restore defaults"), "", true, true};
        hint = L("Os filtros valem para a imagem inteira, na resolução do jogo. \"Desligado\" volta ao original.",
                 "Filters apply to the whole image at the game's resolution. \"Off\" restores the original.");
        if (cfg.hdr != 0 && d2_graphics_hdr_enabled() && !d2_graphics_hdr_display())
            hint = L("HDR ligado, mas o Windows está sem HDR neste monitor: a imagem fica igual ao SDR.",
                     "HDR is on, but Windows HDR is off for this monitor: the image stays SDR.");
    } else if (page == P_CHEATS || page == P_CHARS) {
        cheats_refresh();
        const std::string status = !csnap_ok ? std::string(L("Aguardando o jogo...", "Waiting for the game...")) :
                                   !csnap.ready ? std::string(L("Carregue um save para usar.", "Load a save to use this.")) : std::string(csnap.status);
        hint = status + (status.empty() ? "" : "\n") + L("Clique: + · botão direito: − · Shift ×10 · Ctrl ×100 · Shift+Ctrl: máx./mín. · roda do mouse também funciona.",
                                 "Click: + · right click: − · Shift ×10 · Ctrl ×100 · Shift+Ctrl: max/min · the mouse wheel works too.");
    } else if (page == P_KEYS) {
        rows[9] = Row{A_KEYS_RESET, keys_are(kDefaultKeys) ? L("Usar WASD + Espaço", "Use WASD + Space") : keys_are(kWasdKeys) ? L("Voltar às teclas padrão", "Back to the default keys") : L("Restaurar teclas", "Restore keys"), "", true, true};
        hint = L("Clique em uma ação e aperte a nova tecla (Esc cancela). Vale quando não há controle conectado ou junto com ele.",
                 "Click an action and press the new key (Esc cancels). Applies with no controller connected or together with one.");
    } else if (page == P_CONTROLS) {
        const std::string icons[4] = {std::string("« ") + L("Automático", "Automatic") + " »", "« PlayStation »", "« Xbox »", std::string("« ") + L("Teclado", "Keyboard") + " »"};
        const char* const v[4] = {L("Desligado", "Off"), L("Baixa", "Low"), L("Média", "Medium"), L("Alta", "High")};
        rows[0] = Row{A_MOUSE, L("Mouse no jogo (F10)", "Mouse in the game (F10)"), on_off[cfg.mouse ? 1 : 0], true, false};
        rows[1] = Row{A_FINGER, L("Mouse esconde o dedo dos menus", "Mouse hides the menu finger"), on_off[cfg.finger ? 1 : 0], cfg.mouse != 0, false};
        rows[2] = Row{A_CAM, L("Arrastar gira a câmera", "Drag turns the camera"), std::string("« ") + v[cfg.cam] + " »", cfg.mouse != 0, false};
        rows[3] = Row{A_ICONS, L("Ícones dos botões", "Button icons"), icons[cfg.icons], true, false};
        const std::string keep[3] = {std::string("« ") + L("Do jogo", "Game default") + " »", std::string("« ") + L("Manter zoom", "Keep zoom") + " »", std::string("« ") + L("Zoom e giro", "Zoom and angle") + " »"};
        rows[4] = Row{A_CAM_KEEP, L("Câmera na batalha", "Battle camera"), keep[cfg.cam_keep], true, false};
        hint = L("Botão esquerdo confirma, direito volta, roda percorre as listas. No mapa, clique para andar; arraste com o botão direito ou do meio para girar a câmera, e para cima ou para baixo para o zoom.\nO automático mostra as teclas com teclado e mouse, e os botões do controle quando ele é usado.",
                 "Left button confirms, right goes back, the wheel runs through lists. On the map, click to walk; drag with the right or middle button to turn the camera, up or down to zoom.\nAutomatic shows keys with the keyboard and mouse, and the controller's buttons when it is used.");
    }
}

constexpr int kPanelW = 940, kPanelH = 610;
static d2glass::Backdrop panel_back, dlg_back;

/* "« value »" -> value with arrows; the On/Off pair becomes a switch. */
static bool split_value(const std::string& v, std::string& out)
{
    static const std::string l = "« ", r = " »";
    if (v.size() < l.size() + r.size() || v.compare(0, l.size(), l) != 0) { out = v; return false; }
    out = v.substr(l.size(), v.size() - l.size() - r.size()); return true;
}

static void add_hit(int act, Gdiplus::RectF r) { if (nhits < kMaxHits) hits[nhits++] = Hit{act, RECT{(LONG)r.X, (LONG)r.Y, (LONG)(r.X + r.Width), (LONG)(r.Y + r.Height)}}; }
#include "d3_trofeus_aba.inc"
static void trofeus_filtro(int dir) { tr_filter = (tr_filter + 3 + dir) % 3; tr_top = 0; trofeus_filtrar(); }

static bool is_tab(int act) { return act >= A_TAB0 && act < A_TAB0 + kTabs; }
static bool is_button(int act) { return act == A_RESET || act == A_KEYS_RESET || act == A_RESTART || act == A_ORIGINAL || act == A_QUIT || act == A_CLOSE || act == A_CH_OFF || (act >= A_KEY0 && act < A_KEY0 + kKeys); }

static void paint(HDC dc, int W_, int H_)
{
    using namespace d2glass;
    if (!start()) return;
    Graphics g(dc);
    const float s = (float)ui_scale;
    RECT wr; GetWindowRect(panel, &wr);
    sheet(g, panel_back, POINT{wr.left, wr.top}, W_, H_, s, 22);
    nhits = 0;
    auto R = [&](float x, float y, float w, float h) { return RectF(x * s, y * s, w * s, h * s); };

    // sidebar
    { SolidBrush side(Color(52, 0, 0, 0)); GraphicsPath p; shape(p, R(12, 12, 196, kPanelH - 24), 16 * s); g.FillPath(&side, &p); }
    text(g, L"DISGAEA 3", R(28, 26, 170, 34), 24 * s, kWhite);
    text(g, W(L("Opções", "Settings")), R(28, 56, 170, 22), 13 * s, kSoft, StringAlignmentNear, false);
    const char* tab_names[kTabs] = {L("Jogo", "Game"), L("Vídeo", "Video"), L("Filtros", "Filters"), L("Controles", "Controls"), L("Teclas", "Keys"), L("Troféus", "Trophies"), "Cheats", L("Personagens", "Characters")};
    for (int t = 0; t < kTabs; t++) {
        const RectF r = R(22, 90 + t * 47.f, 176, 40);
        add_hit(A_TAB0 + t, r);
        if (page == t) active(g, r, s); else if (hover == A_TAB0 + t) highlight(g, r, s);
        text(g, W(tab_names[t]), RectF(r.X + 16 * s, r.Y, r.Width - 20 * s, r.Height), 17 * s, page == t || hover == A_TAB0 + t ? kWhite : kSoft);
    }
    { const RectF r = R(22, kPanelH - 88, 176, 38);
      if (hover == A_CLOSE) highlight(g, r, s); else { round(g, r, 11 * s, Color(44, 255, 255, 255), Color(22, 255, 255, 255)); edge(g, r, 11 * s, Color(80, 255, 255, 255), Color(24, 255, 255, 255), s); }
      text(g, W(L("Voltar ao jogo", "Back to game")), r, 15 * s, kWhite, StringAlignmentCenter); }
    text(g, device == D_PAD ? W(L("B fecha · LB/RB: abas", "B closes · LB/RB: tabs")) : W(L("Esc fecha · Tab: abas", "Esc closes · Tab: tabs")), R(22, kPanelH - 44, 176, 20), 12 * s, kSoft, StringAlignmentCenter, false);

    // content
    const float cx = 228, cw = kPanelW - 228 - 20, top = 70, rowh = 40;
    text(g, W(tab_names[page]), R(cx + 10, 22, cw, 40), 27 * s, kWhite);
    const auto done = [&] {
        add_hit(A_CLOSE, R(22, kPanelH - 88, 176, 38));
        if (hover_first) { hover_first = false; for (int i = 0; i < nhits; i++) if (!is_tab(hits[i].act)) { hover = hits[i].act; panel_redraw(); break; } }
    };
    if (page == P_TROPHIES) { trofeus_paint(g, s, cx, cw); done(); return; }
    Row rows[kRows];
    std::string hint;
    layout_rows(rows, hint);
    const std::string on = L("Ligado", "On"), off = L("Desligado", "Off");
    auto value = [&](const std::string& raw, float right, float cy, float maxw, float px, bool enabled, bool arrows, bool levels = false) {
        std::string v; const bool choice = split_value(raw, v);
        if (choice && !levels && (v == on || v == off)) { toggle(g, right, cy, s, v == on, enabled); return; }
        const Color c = enabled ? kAccent : kDim; const std::wstring t = W(v);
        const float pad = choice && arrows ? 20 * s : 0, w = std::min(maxw - 2 * pad, width(g, t, px) + 6 * s);
        if (choice && arrows) { chevron(g, right - 5 * s, cy, s, 1, c); chevron(g, right - w - 2 * pad + 5 * s, cy, s, -1, c); }
        text(g, t, RectF(right - pad - w, cy - 16 * s, w, 32 * s), px, c, StringAlignmentCenter);
    };
    const float colw = (cw - 14) / 2;
    auto card = [&](int act, int index, const std::string& label, const std::string& val, bool enabled, bool wait) {
        const RectF r = R(cx + (index / 8) * (colw + 14), top + (index % 8) * 44.f + 2, colw, 38);
        add_hit(act, r);
        if (wait) active(g, r, s); else if (hover == act && enabled) highlight(g, r, s); else round(g, r, 11 * s, Color(30, 255, 255, 255), Color(16, 255, 255, 255));
        const float cy = r.Y + r.Height / 2;
        text(g, W(label), RectF(r.X + 14 * s, r.Y, r.Width * 0.62f, r.Height), 15.5f * s, enabled ? kWhite : kDim);
        if (!val.empty()) value(val, r.X + r.Width - 14 * s, cy, r.Width * 0.62f, 15.5f * s, enabled, true);
    };
    if (page == P_KEYS) {
        const char* names[kKeys] = {L("Cima", "Up"), L("Baixo", "Down"), L("Esquerda", "Left"), L("Direita", "Right"), L("Cruz", "Cross"), L("Círculo", "Circle"),
                                    L("Quadrado", "Square"), L("Triângulo", "Triangle"), "L1", "R1", "L2", "R2", "Start", "Select", L("Captura de tela", "Screenshot"), L("Acelerar (segurar)", "Speed up (hold)")};
        for (int i = 0; i < kKeys; i++) card(A_KEY0 + i, i, names[i], listening == i ? std::string(L("Aperte a tecla…", "Press a key…")) : key_name(cfg.keys[i]), true, listening == i);
    } else if (page >= P_CHEATS) {
        Cell cells[kCells];
        const int count = layout_cells(cells);
        for (int i = 0; i < count; i++) card(cells[i].act, i, cells[i].label, cells[i].value, cells[i].enabled, false);
    }
    for (int i = 0; i < kRows; i++) {
        const Row& row = rows[i];
        if (row.act == A_NONE) continue;
        const bool hot = row.act == hover && row.enabled;
        if (row.button) {
            const RectF r = R(cx + cw / 2 - 160, top + i * rowh + 3, 320, rowh - 7);
            add_hit(row.act, r);
            if (hot) active(g, r, s); else { round(g, r, 11 * s, Color(44, 255, 255, 255), Color(22, 255, 255, 255)); edge(g, r, 11 * s, Color(80, 255, 255, 255), Color(24, 255, 255, 255), s); }
            text(g, W(row.label), r, 16 * s, row.enabled ? kWhite : kDim, StringAlignmentCenter);
            continue;
        }
        const RectF r = R(cx, top + i * rowh + 1, cw, rowh - 3);
        add_hit(row.act, r);
        if (hot) highlight(g, r, s);
        else { Pen line(Color(26, 255, 255, 255), s); g.DrawLine(&line, r.X + 14 * s, r.Y + r.Height + s, r.X + r.Width - 14 * s, r.Y + r.Height + s); }
        text(g, W(row.label), RectF(r.X + 14 * s, r.Y, r.Width * 0.55f, r.Height), 17 * s, row.enabled ? kWhite : kDim);
        if (!row.value.empty()) value(row.value, r.X + r.Width - 14 * s, r.Y + r.Height / 2, r.Width * 0.5f, 17 * s, row.enabled, true, (row.act >= A_SHARPEN && row.act <= A_VIVID) || row.act == A_HDR);
    }
    text(g, W(hint), R(cx + 10, top + kRows * rowh + 12, cw - 20, kPanelH - (top + kRows * rowh + 12) - 14), 13 * s, kSoft, StringAlignmentNear, false, true);
    done();
}

/* ---- panel window ------------------------------------------------------------------------------------------ */

static void close_panel();

static bool panel_fresh = false;
static int hit_test(int x, int y)
{
    for (int i = 0; i < nhits; i++)
        if (x >= hits[i].r.left && x < hits[i].r.right && y >= hits[i].r.top && y < hits[i].r.bottom) return hits[i].act;
    return A_NONE;
}

static void change_tab(int step) { activate(A_TAB0 + (page + step + kTabs) % kTabs, 1); }
/* Arrows of the keyboard or of the controller. In pages of cards all four move; in the others left and right change the value. */
static void nav(int dx, int dy)
{
    const Hit* at = nullptr;
    for (int i = 0; i < nhits; i++) if (hits[i].act == hover && !is_tab(hover)) at = &hits[i];
    if (page == P_TROPHIES) { trofeus_nav(dx, dy); panel_redraw(); return; }
    if (!at) { hover_first = true; panel_redraw(); return; }
    if (page != P_KEYS) {
        if (dx) { if (!is_button(hover)) activate(hover, dx); return; }
        int list[kMaxHits], n = 0, k = 0;
        for (int i = 0; i < nhits; i++) if (!is_tab(hits[i].act)) { if (hits[i].act == hover) k = n; list[n++] = hits[i].act; }
        hover = list[(k + dy + n) % n]; panel_redraw(); return;
    }
    const auto mx = [](const Hit& h) { return (h.r.left + h.r.right) / 2; }; const auto my = [](const Hit& h) { return (h.r.top + h.r.bottom) / 2; };
    long best = LONG_MAX; int to = hover;
    for (int i = 0; i < nhits; i++) {
        const long x = mx(hits[i]) - mx(*at), y = my(hits[i]) - my(*at), along = dx ? x * dx : y * dy, aside = std::labs(dx ? y : x);
        if (is_tab(hits[i].act) || (dx && hits[i].act == A_CLOSE) || along <= 4 || along + aside * 3 >= best) continue;
        best = along + aside * 3; to = hits[i].act;
    }
    hover = to; panel_redraw();
}
static void confirm() { if (hover == A_CLOSE) close_panel(); else if (hover != A_NONE) activate(hover, 1); }

static void panel_key(int vk, bool repeat)
{
    use_device(D_KEYS);
    const int* k = cfg.keys;
    if (vk == VK_F1 || vk == VK_ESCAPE || vk == VK_BACK || vk == k[5]) { if (!repeat) close_panel(); }
    else if (vk == VK_UP || vk == k[0]) nav(0, -1);
    else if (vk == VK_DOWN || vk == k[1]) nav(0, 1);
    else if (vk == VK_LEFT || vk == k[2]) nav(-1, 0);
    else if (vk == VK_RIGHT || vk == k[3]) nav(1, 0);
    else if (vk == VK_RETURN || vk == VK_SPACE || vk == k[4]) { if (!repeat) confirm(); }
    else if (page == P_TROPHIES && (vk == VK_PRIOR || vk == VK_NEXT)) { trofeus_rolar(vk == VK_NEXT ? kTrRows : -kTrRows); hover = A_TR_CARD + tr_top * 2; panel_redraw(); }
    else if (vk == VK_TAB) change_tab(GetKeyState(VK_SHIFT) < 0 ? -1 : 1);
    else if (vk == VK_PRIOR || vk == k[8]) change_tab(-1);
    else if (vk == VK_NEXT || vk == k[9]) change_tab(1);
}

static LRESULT CALLBACK panel_proc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    switch (m) {
    case WM_ERASEBKGND: return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(h, &ps);
        RECT cr;
        GetClientRect(h, &cr);
        HDC mem = CreateCompatibleDC(dc);
        HBITMAP bmp = CreateCompatibleBitmap(dc, cr.right, cr.bottom);
        HGDIOBJ old = SelectObject(mem, bmp);
        paint(mem, cr.right, cr.bottom);
        BitBlt(dc, 0, 0, cr.right, cr.bottom, mem, 0, 0, SRCCOPY);
        SelectObject(mem, old);
        DeleteObject(bmp);
        DeleteDC(mem);
        EndPaint(h, &ps);
        return 0;
    }
    case WM_MOUSEMOVE: {
        static POINT last = {}; POINT p; GetCursorPos(&p); static LPARAM last_l = -1;
        if (panel_fresh) { panel_fresh = false; last = p; last_l = l; return 0; }      /* the window opened under a pointer that did not move */
        if (p.x == last.x && p.y == last.y && l == last_l) return 0;
        last = p; last_l = l; use_device(D_MOUSE);
        const int hit = hit_test((short)LOWORD(l), (short)HIWORD(l));
        if (hit != hover) { hover = hit; panel_redraw(); }
        return 0;
    }
    case WM_LBUTTONDOWN: {
        const int hit = hit_test((short)LOWORD(l), (short)HIWORD(l));
        if (hit == A_CLOSE) close_panel();
        else if (hit != A_NONE) activate(hit, 1);
        return 0;
    }
    case WM_RBUTTONDOWN: {
        const int hit = hit_test((short)LOWORD(l), (short)HIWORD(l));
        if (hit != A_NONE && hit != A_CLOSE) activate(hit, -1);
        return 0;
    }
    case WM_MOUSEWHEEL: {
        POINT p = {(short)LOWORD(l), (short)HIWORD(l)};
        ScreenToClient(h, &p);
        if (page == P_TROPHIES) { trofeus_rolar((short)HIWORD(w) > 0 ? -1 : 1); hover = A_NONE; panel_redraw(); return 0; }
        const int hit = hit_test(p.x, p.y);
        if (hit != A_NONE && !is_button(hit) && hit != A_API && (hit < A_KEY0 || hit >= A_CH_TOG0) && !(hit >= A_TAB0 && hit < A_TAB0 + kTabs))
            activate(hit, (short)HIWORD(w) > 0 ? -1 : 1);
        return 0;
    }
    case WM_KEYDOWN:
    case WM_SYSKEYDOWN:
        if (listening >= 0) {
            if (w == VK_ESCAPE) listening = -1;
            else if (key_bindable((int)w)) { assign_key(listening, (int)w); listening = -1; save_config(); }
            panel_redraw();
            return 0;
        }
        panel_key((int)w, (l & (1 << 30)) != 0);
        return 0;
    case WM_TIMER:
        if (is_open && (page >= P_CHEATS || restart_armed_until || quit_armed_until)) panel_redraw();   // keep the cheat values live (the engine publishes ~4 times a second)
        return 0;
    case WM_SETCURSOR:
        SetCursor(pointer_shown() ? pointer() : nullptr);
        return TRUE;
    case WM_MOUSEACTIVATE: return MA_ACTIVATE;
    }
    return DefWindowProcW(h, m, w, l);
}

/* In the middle of the game window; again when a choice in the menu changes the window. */
static void place_panel()
{
    panel_back.place(game);
    RECT client;
    GetClientRect(game, &client);
    ui_scale = client.bottom / 720.0;
    if (ui_scale < 0.8) ui_scale = 0.8;
    if (ui_scale > 2.0) ui_scale = 2.0;
    if (client.right < kPanelW * ui_scale + 20) ui_scale = std::max(0.6, (client.right - 20.0) / kPanelW);
    int pw = (int)(kPanelW * ui_scale), ph = (int)(kPanelH * ui_scale);
    if (pw > client.right - 20) pw = client.right - 20;
    if (ph > client.bottom - 10) ph = client.bottom - 10;
    POINT origin = {0, 0};
    ClientToScreen(game, &origin);
    SetWindowPos(panel, HWND_TOP, origin.x + (client.right - pw) / 2, origin.y + (client.bottom - ph) / 2, pw, ph, SWP_NOACTIVATE);
}

static void open_panel(int tab = -1)
{
    if (!game || is_open) return;
    cam_end(false);
    if (!panel) {
        WNDCLASSEXW wc = {sizeof(wc)};
        wc.lpfnWndProc = panel_proc;
        wc.hInstance = GetModuleHandleW(nullptr);
        wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
        wc.lpszClassName = L"d2_options_panel";
        RegisterClassExW(&wc);
        panel = CreateWindowExW(WS_EX_LAYERED | WS_EX_TOOLWINDOW, L"d2_options_panel", L"Disgaea 3", WS_POPUP, 0, 0, 100, 100, game, nullptr,
                                GetModuleHandleW(nullptr), nullptr);
        if (!panel) return;
        SetLayeredWindowAttributes(panel, 0, 255, LWA_ALPHA);
    }
    panel_back.take(game);
    place_panel();
    from_game = tab >= 0;
    page = tab >= 0 ? tab : (int)(cfg.menu_page < (unsigned)kTabs ? cfg.menu_page : 0u);
    hover = A_NONE; hover_first = device != D_MOUSE; panel_fresh = true;
    listening = -1;
    is_open = true; ticks.last = 0;
    notice_drop();
    d2_graphics_set_menu_pause(1);   // the game stands still while the menu is open
    ShowWindow(panel, SW_SHOW);
    SetForegroundWindow(panel);
    SetFocus(panel);
    SetTimer(panel, 7, 250, nullptr);
    if (page == P_CHARS) { cheats_refresh(); d2_cheats_select_unit(cunit); }
    if (page == P_TROPHIES) trofeus_refresh();
    panel_redraw();
}

static void close_panel()
{
    if (!is_open) return;
    is_open = false; ticks.last = 0;
    d3_pad_release(0);
    d2_graphics_set_menu_pause(0);
    listening = -1;
    api_armed_until = restart_armed_until = quit_armed_until = 0;
    if (panel) { KillTimer(panel, 7); ShowWindow(panel, SW_HIDE); }
    if (game) SetForegroundWindow(game);
    apply_video();   /* with the panel gone: changing the window under it left the screen black */
}

/* ---- system dialogs (save / load slot lists, confirmations) ------------------------------------------------ *
 * The SDK keeps the dialog state (ps3_overlay_*) and the game thread waits inside cellSaveData. Without a renderer
 * the SDK answers every dialog by itself, so ps3_overlay_set_renderer(1) is called once this window exists. The
 * dialog is drawn in a pop-up like the F1 panel (never activated, so the game keeps the keyboard and the pad/keyboard
 * path of the SDK works as usual); mouse clicks are turned into the same results the pad produces. */

constexpr int D_ROW = 1000, D_OK = 1100, D_BACK = 1101, D_YES = 1102, D_NO = 1103, kDlgRows = 8;
static HWND dlg = nullptr;
static std::unique_ptr<SysOverlaySnapshot> dsnap;
static uint64_t dlg_rev = ~0ull, dlg_token = 0;
static int dlg_hover = A_NONE, dlg_top = 0;
static POINT dlg_mouse = {};                              /* where the pointer rested when the dialog came up */
static bool dlg_over = false, dlg_yes = false;            /* the dialog on screen asks to replace a save; its "Yes" was clicked */
static uint64_t dlg_over_token = 0; static int dlg_over_sel = 0;
static void push_notice(const std::string& title, const std::string& text, int kind);
static Hit dhits[kDlgRows + 4];
static int ndhits = 0;
static double dlg_scale = 1.0;

static std::string dlg_tr(const char* text)
{
    struct Tr { const char *raw, *pt, *en; };
    static const Tr exact[] = {
        {"Save saved data", "SALVAR JOGO", "SAVE GAME"}, {"Load saved data", "CARREGAR JOGO", "LOAD GAME"},
        {"Delete saved data", "APAGAR SAVE", "DELETE SAVE"}, {"Overwrite saved data", "SOBRESCREVER SAVE", "OVERWRITE SAVE"},
        {"Choose a save slot.", "Escolha um slot de save.", "Choose a save slot."},
        {"There is no saved data.", "Não há saves.", "There is no saved data."},
        {"The existing saved data will be replaced.", "O save existente será substituído.", "The existing saved data will be replaced."},
        {"Your current progress will be saved to this slot.", "Seu progresso será salvo neste slot.", "Your current progress will be saved to this slot."},
        {"This saved data will be deleted.", "Este save será apagado.", "This saved data will be deleted."}};
    for (const Tr& p : exact)
        if (!strcmp(text, p.raw)) return cfg.lang ? p.en : p.pt;
    static const Tr prefixes[] = {{"New saved data: ", "Novo save: ", "New save: "}, {"Overwrite ", "Sobrescrever ", "Overwrite "},
                                  {"Load ", "Carregar ", "Load "}, {"Save ", "Salvar ", "Save "}, {"Delete ", "Apagar ", "Delete "}};
    for (const Tr& p : prefixes) {
        const size_t n = strlen(p.raw);
        if (!strncmp(text, p.raw, n)) return std::string(cfg.lang ? p.en : p.pt) + (text + n);
    }
    return text;
}

struct DlgLayout {
    bool list = false, yesno = false, progress = false, ok_button = false;
    int pw = 0, ph = 0, head_h = 0, rowh = 0, rows = 0, text_w = 0, msg_h = 0, hint_h = 0, foot_h = 0;
    std::wstring msg, hint;
};

static DlgLayout dlg_layout(HDC dc, const SysOverlaySnapshot& sn, double s)
{
    DlgLayout d;
    d.list = (sn.kind == SYS_OVERLAY_LIST || sn.kind == SYS_OVERLAY_EDITOR) && sn.count > 0;
    d.yesno = sn.kind == SYS_OVERLAY_YESNO;
    d.progress = sn.kind == SYS_OVERLAY_PROGRESS;
    d.ok_button = !d.list && !d.progress && !d.yesno && sn.buttons;
    d.rows = d.list ? std::min(sn.count, kDlgRows) : 0;
    d.rowh = (int)(44 * s);
    d.head_h = (int)(68 * s);
    d.pw = (int)(720 * s);
    d.text_w = d.pw - (int)(70 * s);
    std::string m, cur;
    for (const char* c = sn.message; *c; c++) {
        if (*c == '\n') { m += dlg_tr(cur.c_str()) + "\n"; cur.clear(); }
        else cur += *c;
    }
    if (!cur.empty()) m += dlg_tr(cur.c_str());
    d.msg = W(m);
    std::string hint;
    if (d.progress) hint = L("Aguarde…", "Please wait…");
    else if (sn.cancel_disabled)
        hint = std::string(L("Clique ou ", "Click or ")) + key_name(cfg.keys[4]) + L(": confirmar · Setas: mover", ": confirm · Arrows: move");
    else
        hint = std::string(L("Clique ou ", "Click or ")) + key_name(cfg.keys[4]) + L(": confirmar · ", ": confirm · ") + key_name(cfg.keys[5]) +
               L(" ou botão direito: voltar · Setas: mover", " or right click: back · Arrows: move");
    d.hint = W(hint);
    HFONT f = make_font((int)(25 * s)), fs = make_font((int)(19 * s));
    HGDIOBJ old = SelectObject(dc, f);
    RECT r = {0, 0, d.text_w, 0};
    if (!d.msg.empty()) {
        DrawTextW(dc, d.msg.c_str(), (int)d.msg.size(), &r, DT_WORDBREAK | DT_CALCRECT | DT_NOPREFIX);
        d.msg_h = r.bottom + (int)(10 * s);
    }
    SelectObject(dc, fs);
    r = RECT{0, 0, d.text_w, 0};
    DrawTextW(dc, d.hint.c_str(), (int)d.hint.size(), &r, DT_WORDBREAK | DT_CALCRECT | DT_NOPREFIX);
    d.hint_h = r.bottom;
    SelectObject(dc, old);
    DeleteObject(f);
    DeleteObject(fs);
    d.foot_h = (int)(22 * s) + d.hint_h;
    const int body = (d.list ? d.rowh * d.rows + (int)(22 * s) : 0) + d.msg_h + (d.progress ? (int)(40 * s) * std::max(1, sn.progress_count) : 0) +
                     ((d.yesno || d.ok_button) ? (int)(66 * s) : 0) + (int)(24 * s);
    d.ph = d.head_h + body + d.foot_h;
    return d;
}

static void wrapped_outline(HDC dc, RECT rc, const std::wstring& t, COLORREF col, COLORREF ink, int o)
{
    SetTextColor(dc, ink);
    for (int dy = -o; dy <= o; dy++)
        for (int dx = -o; dx <= o; dx++)
            if (dx || dy) {
                RECT q = rc;
                OffsetRect(&q, dx, dy);
                DrawTextW(dc, t.c_str(), (int)t.size(), &q, DT_WORDBREAK | DT_NOPREFIX);
            }
    SetTextColor(dc, col);
    DrawTextW(dc, t.c_str(), (int)t.size(), &rc, DT_WORDBREAK | DT_NOPREFIX);
}

static std::string fit_text(HDC dc, std::string t, int max_w)
{
    if (text_width(dc, t) <= max_w) return t;
    while (t.size() > 1 && text_width(dc, t + "…") > max_w) {
        size_t n = t.size() - 1;
        while (n > 0 && (t[n] & 0xC0) == 0x80) n--; /* keep UTF-8 intact */
        t.resize(n);
    }
    return t + "…";
}

static void paint_dialog(HDC dc, int W_, int H_)
{
    using namespace d2glass;
    if (!start()) return;
    const SysOverlaySnapshot& sn = *dsnap;
    const float s = (float)dlg_scale;
    const DlgLayout d = dlg_layout(dc, sn, dlg_scale);
    Graphics g(dc);
    RECT wr; GetWindowRect(dlg, &wr);
    sheet(g, dlg_back, POINT{wr.left, wr.top}, W_, H_, s, 22);
    ndhits = 0;
    auto add_hit = [&](int act, RectF r) { if (ndhits < kDlgRows + 4) dhits[ndhits++] = Hit{act, RECT{(LONG)r.X, (LONG)r.Y, (LONG)(r.X + r.Width), (LONG)(r.Y + r.Height)}}; };
    text(g, W(dlg_tr(sn.title)), RectF(35 * s, 0, W_ - 70 * s, (float)d.head_h + 2 * s), 26 * s, kAccent, StringAlignmentCenter);
    { LinearGradientBrush div(PointF(42 * s, 0), PointF((float)W_ - 42 * s, 0), Color(0, 217, 166, 72), Color(0, 200, 50, 70));
      Color cols[4] = {Color(0, 217, 166, 72), Color(225, 240, 195, 94), Color(210, 200, 50, 70), Color(0, 200, 50, 70)};
      REAL pos[4] = {0.f, 0.35f, 0.7f, 1.f}; div.SetInterpolationColors(cols, pos, 4);
      Pen dp(&div, std::max(1.2f, 1.8f * s)); g.DrawLine(&dp, 42 * s, (float)d.head_h - 4 * s, (float)W_ - 42 * s, (float)d.head_h - 4 * s); }
    float y = d.head_h + 14 * s;
    if (!d.msg.empty()) { text(g, d.msg, RectF(35 * s, y, W_ - 60 * s, (float)d.msg_h + 10 * s), 20 * s, kWhite, StringAlignmentNear, false, true); y += d.msg_h; }
    if (d.list) {
        y += 6 * s;
        for (int i = 0; i < d.rows; i++) {
            const int idx = dlg_top + i; const RectF r(18 * s, y + d.rowh * i + 2 * s, W_ - 36 * s, d.rowh - 5 * s);
            add_hit(D_ROW + i, r);
            if (idx == sn.selected) active(g, r, s); else if (dlg_hover == D_ROW + i) highlight(g, r, s); else { round(g, r, 10 * s, Color(90, 22, 26, 38), Color(75, 14, 17, 26)); edge(g, r, 10 * s, Color(75, 62, 69, 84), Color(55, 62, 69, 84), s); }
            text(g, W(dlg_tr(sn.items[idx].label)), RectF(r.X + 16 * s, r.Y, r.Width - 28 * s, r.Height), 18 * s, idx == sn.selected ? kWhite : kSoft);
        }
        if (sn.count > kDlgRows) text(g, std::to_wstring(sn.selected + 1) + L" / " + std::to_wstring(sn.count), RectF(0, y + d.rowh * d.rows, W_ - 28 * s, 18 * s), 13 * s, kSoft, StringAlignmentFar, false);
        y += d.rowh * d.rows + 16 * s;
    }
    if (d.progress) for (int i = 0; i < std::max(1, sn.progress_count); i++) {
        const RectF r(40 * s, y + 8 * s, W_ - 80 * s, 12 * s); round(g, r, 6 * s, Color(140, 20, 24, 34), Color(120, 14, 16, 24));
        edge(g, r, 6 * s, Color(120, 62, 69, 84), Color(90, 62, 69, 84), s);
        const float w = r.Width * std::min(100u, sn.progress[i]) / 100; if (w > 12 * s) round(g, RectF(r.X, r.Y, w, r.Height), 6 * s, Color(255, 217, 166, 72), Color(255, 184, 42, 62));
        y += 40 * s;
    }
    auto button = [&](int act, const char* label, float x, float bw, bool selected) {
        const RectF r(x, y + 6 * s, bw, 44 * s); add_hit(act, r);
        if (selected) active(g, r, s); else if (dlg_hover == act) highlight(g, r, s); else { round(g, r, 11 * s, Color(145, 26, 30, 42), Color(130, 16, 19, 28)); edge(g, r, 11 * s, Color(120, 62, 69, 84), Color(90, 62, 69, 84), s); }
        text(g, W(label), r, 18 * s, selected ? kWhite : kSoft, StringAlignmentCenter);
    };
    if (d.yesno) {
        const float bw = 170 * s, gap = 24 * s, bx = (W_ - bw * 2 - gap) / 2;
        button(D_YES, L("Sim", "Yes"), bx, bw, sn.selected == 0); button(D_NO, L("Não", "No"), bx + bw + gap, bw, sn.selected == 1);
    } else if (d.ok_button) button(D_OK, "OK", (W_ - 190 * s) / 2, 190 * s, true);
    text(g, d.hint, RectF(35 * s, (float)(H_ - d.foot_h) + 10 * s, W_ - 60 * s, (float)d.foot_h), 14 * s, kSoft, StringAlignmentNear, false, true);
}

static void dlg_activate(int act, int dir)
{
    if (act < 0) return;
    auto snap = std::make_unique<SysOverlaySnapshot>();
    ps3_overlay_snapshot(snap.get());
    if (!snap->active) return;
    const uint64_t token = snap->token;
    auto pulse = [](uint16_t b) { ps3_overlay_input(0); ps3_overlay_input(b); };
    if (act >= D_ROW && act < D_ROW + kDlgRows) {
        const int target = dlg_top + (act - D_ROW);
        if (target < 0 || target >= snap->count) return;
        int cur = snap->selected;
        while (cur < target) { pulse(0x40); cur++; }
        while (cur > target) { pulse(0x10); cur--; }
        ps3_overlay_input(0);
        if (dir > 0) ps3_overlay_finish(token, SYS_OVERLAY_OK);
        else if (!snap->cancel_disabled) ps3_overlay_finish(token, SYS_OVERLAY_BACK);
    } else if (act == D_OK || act == D_YES) {
        dlg_yes = act == D_YES;
        ps3_overlay_finish(token, SYS_OVERLAY_OK);
    } else if (act == D_NO) {
        ps3_overlay_finish(token, SYS_OVERLAY_NO);
    } else if (act == D_BACK) {
        if (!snap->cancel_disabled) ps3_overlay_finish(token, SYS_OVERLAY_BACK);
    }
}

static int dlg_hit(int x, int y)
{
    for (int i = 0; i < ndhits; i++)
        if (x >= dhits[i].r.left && x < dhits[i].r.right && y >= dhits[i].r.top && y < dhits[i].r.bottom) return dhits[i].act;
    return A_NONE;
}

static void dlg_tick(HWND h)
{
    if (!dsnap) dsnap = std::make_unique<SysOverlaySnapshot>();
    ps3_overlay_snapshot(dsnap.get());
    const SysOverlaySnapshot& sn = *dsnap;
    if (dlg_over && sn.token == dlg_over_token) dlg_over_sel = sn.selected;
    if (dlg_over && (!sn.active || sn.token != dlg_over_token)) {          /* closed on "No": the player hears that nothing was saved */
        dlg_over = false;
        if (dlg_over_sel == 1 && !dlg_yes) push_notice(L("O jogo não foi salvo", "The game was not saved"), L("O save antigo não mudou", "The old save is unchanged"), 2);
    }
    if (!sn.active || !game || IsIconic(game) || !IsWindowVisible(game)) {
        if (IsWindowVisible(h)) ShowWindow(h, SW_HIDE);
        dlg_rev = ~0ull;
        dlg_hover = A_NONE;
        return;
    }
    if (sn.revision == dlg_rev && sn.token == dlg_token && sn.kind != SYS_OVERLAY_PROGRESS && IsWindowVisible(h)) return;
    dlg_rev = sn.revision;
    if (sn.token != dlg_token || !IsWindowVisible(h)) { GetCursorPos(&dlg_mouse); dlg_yes = false; dlg_hover = A_NONE; }
    dlg_token = sn.token;
    if (sn.kind == SYS_OVERLAY_YESNO && !strcmp(sn.title, "Overwrite saved data")) { dlg_over = true; dlg_over_token = sn.token; dlg_over_sel = sn.selected; }
    if (is_open) close_panel();
    if (!IsWindowVisible(h)) dlg_back.take(game);
    RECT client;
    GetClientRect(game, &client);
    dlg_scale = client.bottom / 720.0;
    if (dlg_scale < 0.8) dlg_scale = 0.8;
    if (dlg_scale > 2.0) dlg_scale = 2.0;
    if (sn.count > kDlgRows) dlg_top = std::clamp(sn.selected - kDlgRows / 2, 0, std::max(0, sn.count - kDlgRows));
    else dlg_top = 0;
    HDC dc = GetDC(h);
    const DlgLayout d = dlg_layout(dc, sn, dlg_scale);
    ReleaseDC(h, dc);
    const int pw = std::min(d.pw, (int)client.right - 20), ph = std::min(d.ph, (int)client.bottom - 10);
    POINT o = {0, 0};
    ClientToScreen(game, &o);
    SetWindowPos(h, HWND_TOP, o.x + (client.right - pw) / 2, o.y + (client.bottom - ph) / 2, pw, ph, SWP_NOACTIVATE | SWP_SHOWWINDOW);
    InvalidateRect(h, nullptr, FALSE);
}

static LRESULT CALLBACK dlg_proc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    switch (m) {
    case WM_ERASEBKGND: return 1;
    case WM_MOUSEACTIVATE: return MA_NOACTIVATE;
    case WM_SETCURSOR: SetCursor(pointer()); return TRUE;
    case WM_TIMER: dlg_tick(h); return 0;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(h, &ps);
        RECT cr;
        GetClientRect(h, &cr);
        if (dsnap && dsnap->active) {
            HDC mem = CreateCompatibleDC(dc);
            HBITMAP bmp = CreateCompatibleBitmap(dc, cr.right, cr.bottom);
            HGDIOBJ old = SelectObject(mem, bmp);
            paint_dialog(mem, cr.right, cr.bottom);
            BitBlt(dc, 0, 0, cr.right, cr.bottom, mem, 0, 0, SRCCOPY);
            SelectObject(mem, old);
            DeleteObject(bmp);
            DeleteDC(mem);
        }
        EndPaint(h, &ps);
        return 0;
    }
    case WM_MOUSEMOVE: {
        POINT now = {(short)LOWORD(l), (short)HIWORD(l)}; ClientToScreen(h, &now);
        if (now.x == dlg_mouse.x && now.y == dlg_mouse.y) return 0;          /* the dialog opened under it: the player did not point at anything */
        const int hit = dlg_hit((short)LOWORD(l), (short)HIWORD(l));
        if (hit != dlg_hover) { dlg_hover = hit; InvalidateRect(h, nullptr, FALSE); }
        /* one lit button only: pointing at Yes or No chooses it, for the controller and the keyboard too */
        if ((hit == D_YES || hit == D_NO) && dsnap && dsnap->active && dsnap->selected != (hit == D_NO)) { ps3_overlay_input(0); ps3_overlay_input(0x20); ps3_overlay_input(0); dlg_tick(h); }
        return 0;
    }
    case WM_LBUTTONDOWN:
        dlg_activate(dlg_hit((short)LOWORD(l), (short)HIWORD(l)), 1);
        return 0;
    case WM_RBUTTONDOWN: {
        const int hit = dlg_hit((short)LOWORD(l), (short)HIWORD(l));
        dlg_activate(hit >= D_ROW && hit < D_ROW + kDlgRows ? hit : D_BACK, -1);
        return 0;
    }
    case WM_MOUSEWHEEL: {
        auto snap = std::make_unique<SysOverlaySnapshot>();
        ps3_overlay_snapshot(snap.get());
        if (snap->active && snap->kind == SYS_OVERLAY_LIST && snap->count) {
            ps3_overlay_input(0);
            ps3_overlay_input((short)HIWORD(w) > 0 ? 0x10 : 0x40);
            ps3_overlay_input(0);
        }
        return 0;
    }
    }
    return DefWindowProcW(h, m, w, l);
}

static void ensure_dialog_window()
{
    if (dlg || !game) return;
    WNDCLASSEXW wc = {sizeof(wc)};
    wc.lpfnWndProc = dlg_proc;
    wc.hInstance = GetModuleHandleW(nullptr);
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.lpszClassName = L"d2_system_dialog";
    RegisterClassExW(&wc);
    dlg = CreateWindowExW(WS_EX_LAYERED | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, L"d2_system_dialog", L"Disgaea 3", WS_POPUP, 0, 0, 100, 100, game, nullptr,
                          GetModuleHandleW(nullptr), nullptr);
    if (!dlg) return;
    SetLayeredWindowAttributes(dlg, 0, 255, LWA_ALPHA);
    dsnap = std::make_unique<SysOverlaySnapshot>();
    SetTimer(dlg, 1, 50, nullptr);
    ps3_overlay_set_renderer(1); /* from now on the dialogs wait for the player */
}

/* ---- screenshot confirmation ---------------------------------------------------------------------------- */

static HWND toast = nullptr;
static unsigned toast_seen = 0;

/* Notices (screenshot saved, controller plugged/unplugged) slide up from the bottom-right corner, Steam style, in the
 * panel's colours. The window is anchored on the game window's bottom edge and grows upwards, so the card appears to rise
 * from below the edge; it holds for a moment and slides back down. */
struct Notice { std::string title, text; int kind, trophy = -1; }; // kind: 0 screenshot, 1 controller connected, 2 controller disconnected, 3 trophy
static std::vector<Notice> toast_queue;
static bool toast_active = false;
static Notice toast_cur;
static ULONGLONG toast_t0 = 0;
constexpr ULONGLONG kToastIn = 320, kToastHold = 3800, kToastOut = 320;

static void push_notice(const std::string& title, const std::string& text, int kind)
{
    if (toast_queue.size() < 6) toast_queue.push_back(Notice{title, text, kind});
}

/* The menu clears what is on the screen; a trophy waits and comes again. */
static void notice_drop()
{
    toast_queue.erase(std::remove_if(toast_queue.begin(), toast_queue.end(), [](const Notice& n) { return n.kind != 3; }), toast_queue.end());
    if (toast_active && toast_cur.kind == 3) toast_queue.insert(toast_queue.begin(), toast_cur);
    toast_active = false; if (toast) ShowWindow(toast, SW_HIDE); }

/* Controller hot-plug notice: XInput is polled from the toast timer (no extra link dependency). */
typedef DWORD(WINAPI* XInputGetStateFn)(DWORD, void*);
static void poll_controllers()
{
    static XInputGetStateFn get = nullptr;
    static bool tried = false, primed = false;
    static unsigned mask = 0;
    static ULONGLONG next = 0;
    if (GetTickCount64() < next) return;
    next = GetTickCount64() + 500;
    if (!tried) {
        tried = true;
        for (const wchar_t* dll : {L"xinput1_4.dll", L"xinput1_3.dll", L"xinput9_1_0.dll"})
            if (HMODULE m = LoadLibraryW(dll)) { get = (XInputGetStateFn)GetProcAddress(m, "XInputGetState"); if (get) break; }
    }
    if (!get) return;
    unsigned now = 0;
    char state[32];
    for (DWORD i = 0; i < 4; i++) if (get(i, state) == ERROR_SUCCESS) now |= 1u << i;
    if (const bool sony = now && d3_sony_pad(); (now != 0) != xinput_pad || sony != sony_pad) { xinput_pad = now != 0; sony_pad = sony; apply_icons(); }
    if (!primed) { primed = true; mask = now; return; }
    if (now == mask) return;
    const unsigned added = now & ~mask, removed = mask & ~now;
    mask = now;
    for (int i = 0; i < 4; i++) {
        const std::string who = std::string(L("Jogador ", "Player ")) + std::to_string(i + 1);
        if (added & (1u << i)) push_notice(L("Controle conectado", "Controller connected"), who, 1);
        else if (removed & (1u << i)) push_notice(L("Controle desconectado", "Controller disconnected"), who, 2);
    }
}

/* Controller access to the menu: Start + Select opens/closes it; with it open the D-pad moves, left/right change a value,
 * A selects, B closes and LB/RB switch tabs. Polled from the toast timer (16 ms); XInput is loaded at run time like above. */
static void pad_menu_poll()
{
    static XInputGetStateFn get = nullptr;
    static bool tried = false;
    static WORD prev = 0;
    static ULONGLONG repeat_at = 0;
    if (!tried) {
        tried = true;
        for (const wchar_t* dll : {L"xinput1_4.dll", L"xinput1_3.dll", L"xinput9_1_0.dll"})
            if (HMODULE m = LoadLibraryW(dll)) { get = (XInputGetStateFn)GetProcAddress(m, "XInputGetState"); if (get) break; }
    }
    if (!get) return;
    WORD buttons = 0; bool stick = false;
    for (DWORD i = 0; i < 4; i++) {
        char state[32] = {};
        WORD b = 0;
        if (get(i, state) == ERROR_SUCCESS) { memcpy(&b, state + 4, sizeof b); buttons |= b; SHORT lx, ly; memcpy(&lx, state + 8, 2); memcpy(&ly, state + 10, 2); stick = stick || std::abs((int)lx) > 14000 || std::abs((int)ly) > 14000; }
    }
    constexpr WORD kUp = 0x0001, kDown = 0x0002, kLeft = 0x0004, kRight = 0x0008, kStart = 0x0010, kBack = 0x0020, kLb = 0x0100, kRb = 0x0200, kA = 0x1000, kB = 0x2000;
    const WORD pressed = (WORD)(buttons & ~prev);
    const bool combo = (buttons & (kStart | kBack)) == (kStart | kBack) && (prev & (kStart | kBack)) != (kStart | kBack);
    prev = buttons;
    if (!game || IsIconic(game)) return;
    { const HWND f = GetForegroundWindow(); if (f != game && f != panel) return; }
    if (buttons || stick) use_device(D_PAD);
    if (combo) {
        if (dlg && IsWindowVisible(dlg)) return;   // a save/load dialog owns the pad
        if (is_open) close_panel(); else if (d3_nativas_aba() >= 0) d3_nativas_voltar(); else if (!d3_nativas_tem()) open_panel();
        return;
    }
    if (!is_open || listening >= 0) return;
    const ULONGLONG now = GetTickCount64();
    const WORD dirs = (WORD)(kUp | kDown | kLeft | kRight);
    WORD moves = (WORD)(pressed & dirs);
    if (moves) repeat_at = now + 400;
    else if ((buttons & dirs) && now >= repeat_at) { moves = (WORD)(buttons & dirs); repeat_at = now + 110; }
    if (moves) nav((moves & kRight) ? 1 : (moves & kLeft) ? -1 : 0, (moves & (kLeft | kRight)) ? 0 : (moves & kDown) ? 1 : -1);
    if (pressed & kA) {
        confirm();
    } else if (pressed & kB) {
        close_panel();
    } else if (pressed & (kLb | kRb)) {
        change_tab((pressed & kRb) ? 1 : -1);
    }
}

/* Keyboard or controller? What the game read, less what the mouse and the arrows added (pad_hook), and no key of ours down for a moment. */
static std::atomic<unsigned> game_buttons{0}, added_buttons{0};
static void input_poll()
{
    static ULONGLONG key_at = 0; const HWND f = GetForegroundWindow(); const ULONGLONG now = GetTickCount64();
    if (f != game) { game_buttons = 0; if (is_open) return; }
    bool key = false;
    if (f == game) {
        for (int i = 0; i < kPadKeys && !key; i++) key = (GetAsyncKeyState(cfg.keys[i]) & 0x8000) != 0;
        for (int vk = VK_LEFT; vk <= VK_DOWN && !key; vk++) key = (GetAsyncKeyState(vk) & 0x8000) != 0;
    }
    if (key) { key_at = now; use_device(D_KEYS); }
    else if (game_buttons && now - key_at > 150) use_device(D_PAD);
    game_buttons = 0;
}

static double ease_out(double t) { t = t < 0 ? 0 : t > 1 ? 1 : t; return 1.0 - (1.0 - t) * (1.0 - t) * (1.0 - t); }

static double toast_scale()
{
    RECT client = {0, 0, 1280, 720};
    if (game) GetClientRect(game, &client);
    double s = client.bottom / 720.0 * 0.7;
    return s < 0.8 ? 0.8 : s > 2.1 ? 2.1 : s;
}

#include "d3_opcoes_nativas.inc"
static LRESULT CALLBACK toast_proc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    switch (m) {
    case WM_ERASEBKGND: return 1;
    case WM_NCHITTEST: return HTTRANSPARENT;
    case WM_TIMER: {
        char path[520] = {};
        poll_controllers();
        pad_menu_poll();
        input_poll();
        nt_tick();
        for (int id; d3_trofeu_novo(&id);)
            for (const D3Trofeu& t : d3_trofeus()) if (t.id == id) toast_queue.push_back(Notice{t.nome, t.grau == 'P' ? L("Platina! Todos os troféus conquistados", "Platinum! Every trophy earned") : t.grau == 'G' ? L("Troféu de ouro conquistado", "Gold trophy earned") : t.grau == 'S' ? L("Troféu de prata conquistado", "Silver trophy earned") : L("Troféu de bronze conquistado", "Bronze trophy earned"), 3, id});
        if (is_open) { if (IsWindowVisible(h)) ShowWindow(h, SW_HIDE); return 0; }
        const unsigned n = d2_screenshot_last(path, sizeof path);
        if (n != toast_seen) {
            toast_seen = n;
            const char* base = strrchr(path, '\\');
            push_notice(L("Captura salva", "Screenshot saved"), base ? base + 1 : path, 0);
        }
        const ULONGLONG now = GetTickCount64();
        if (!toast_active && !toast_queue.empty()) {
            toast_cur = toast_queue.front();
            toast_queue.erase(toast_queue.begin());
            toast_active = true;
            toast_t0 = now;
        }
        if (!toast_active || !game || !IsWindowVisible(game) || IsIconic(game)) {
            if (IsWindowVisible(h)) ShowWindow(h, SW_HIDE);
            if (toast_active && (!game || !IsWindowVisible(game) || IsIconic(game))) toast_active = false;
            return 0;
        }
        const ULONGLONG elapsed = now - toast_t0, total = kToastIn + kToastHold + (toast_cur.kind == 3 ? 2200 : 0) + kToastOut;
        if (elapsed >= total) { toast_active = false; ShowWindow(h, SW_HIDE); return 0; }
        double p = 1.0;
        if (elapsed < kToastIn) p = ease_out((double)elapsed / kToastIn);
        else if (elapsed > total - kToastOut) p = 1.0 - ease_out((double)(elapsed - (total - kToastOut)) / kToastOut);
        const double s = toast_scale();
        RECT client;
        GetClientRect(game, &client);
        const int cw = (int)((toast_cur.kind == 3 ? 330 : 250) * s), ch = (int)((toast_cur.kind == 3 ? 72 : 56) * s), margin = (int)(12 * s);
        const int shown = (int)((ch + margin) * p); // how far the card has risen above the bottom edge
        if (shown <= 0) { ShowWindow(h, SW_HIDE); return 0; }
        POINT o = {0, 0};
        ClientToScreen(game, &o);
        const int width = std::min(cw, (int)client.right - 2 * margin);
        SetWindowPos(h, HWND_TOP, o.x + client.right - width - margin, o.y + client.bottom - shown, width, shown, SWP_NOACTIVATE | SWP_SHOWWINDOW);
        InvalidateRect(h, nullptr, FALSE);
        return 0;
    }
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(h, &ps);
        RECT r;
        GetClientRect(h, &r);
        fill(dc, 0, 0, r.right, r.bottom, RGB(255, 0, 255)); // colour key: the strip below the card stays see-through
        const double s = toast_scale();
        const bool trophy = toast_cur.kind == 3; const int cw = r.right, ch = (int)((trophy ? 72 : 56) * s), bw = ch;
        if (d2glass::start()) {
            using namespace d2glass;
            Bitmap card(cw, ch, PixelFormat32bppRGB); Graphics g(&card); g.SetSmoothingMode(SmoothingModeAntiAlias); g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
            const float z = (float)s; LinearGradientBrush back(PointF(0, 0), PointF((float)cw, (float)ch), Color(255, 20, 24, 34), Color(255, 10, 12, 18)); g.FillRectangle(&back, 0, 0, cw, ch);
            LinearGradientBrush sh(PointF(0, 0), PointF(0, ch * 0.45f), Color(24, 240, 228, 204), Color(0, 240, 228, 204)); g.FillRectangle(&sh, 0.f, 0.f, (float)cw, ch * 0.45f);
            LinearGradientBrush edgeBr(PointF(0, 0), PointF(0, (float)ch), Color(235, 217, 166, 72), Color(165, 200, 50, 70));
            Pen line(&edgeBr, std::max(1.2f, 1.4f * z)); g.DrawRectangle(&line, 0.6f, 0.6f, cw - 1.6f, ch - 1.6f);
            Bitmap* art = trophy ? trofeu_bitmap(toast_cur.trophy, (int)(56 * z)) : nullptr;
            if (art) g.DrawImage(art, (INT)(8 * z), (INT)(8 * z), (INT)art->GetWidth(), (INT)art->GetHeight());
            else {
            const RectF dot(bw * 0.24f, ch * 0.24f, ch * 0.52f, ch * 0.52f);
            LinearGradientBrush ac(PointF(0, dot.Y), PointF(0, dot.Y + dot.Height), toast_cur.kind == 2 ? Color(255, 92, 98, 114) : Color(255, 200, 50, 70), toast_cur.kind == 2 ? Color(255, 58, 62, 74) : Color(255, 124, 24, 40)); g.FillEllipse(&ac, dot);
            Pen dr(toast_cur.kind == 2 ? Color(180, 140, 148, 166) : Color(230, 240, 195, 94), std::max(1.f, 1.2f * z)); g.DrawEllipse(&dr, dot);
            Pen w(kWhite, 2 * z); const float mx = dot.X + dot.Width / 2, my = dot.Y + dot.Height / 2;
            if (toast_cur.kind == 2) { g.DrawLine(&w, mx - 5 * z, my - 5 * z, mx + 5 * z, my + 5 * z); g.DrawLine(&w, mx + 5 * z, my - 5 * z, mx - 5 * z, my + 5 * z); }
            else { PointF c[3] = {{mx - 6 * z, my}, {mx - 1.5f * z, my + 5 * z}, {mx + 6.5f * z, my - 5 * z}}; g.DrawLines(&w, c, 3); }
            }
            const float up = trophy ? 8 * z : 0;
            text(g, W(toast_cur.title), RectF((float)bw, 7 * z + up, cw - bw - 8 * z, 22 * z), 15 * z, kAccent); text(g, W(toast_cur.text), RectF((float)bw, 28 * z + up, cw - bw - 8 * z, 18 * z), 11.5f * z, kSoft, StringAlignmentNear, false);
            Graphics o(dc); o.DrawImage(&card, 0, 0);
        }
        EndPaint(h, &ps);
        return 0;
    }
    }
    return DefWindowProcW(h, m, w, l);
}

static void ensure_toast_window()
{
    if (toast || !game) return;
    WNDCLASSEXW wc = {sizeof(wc)};
    wc.lpfnWndProc = toast_proc;
    wc.hInstance = GetModuleHandleW(nullptr);
    wc.lpszClassName = L"d2_toast";
    RegisterClassExW(&wc);
    toast = CreateWindowExW(WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, L"d2_toast", L"", WS_POPUP, 0, 0, 100, 44, game, nullptr,
                            GetModuleHandleW(nullptr), nullptr);
    if (!toast) return;
    SetLayeredWindowAttributes(toast, RGB(255, 0, 255), 0, LWA_COLORKEY);
    SetTimer(toast, 1, 16, nullptr);
}

/* ---- game window hook -------------------------------------------------------------------------------------- */

/* The mouse plays the game (src/d3_mouse.cpp); in full screen the pointer hides after three seconds still. */
constexpr UINT_PTR kMouseTimer = 0xD3;
static ULONGLONG mouse_seen = 0;

/* The pointer is the hand of the game's own menus, turned so that the finger points up, in the size the game draws it. Its picture comes
 * from the user's disc while the game runs (graphics/mouse_adapter.inc); the arrow of Windows is used until then, and whenever the mouse
 * is off. With the button down the hand goes down on the tip of its finger. */
static std::vector<uint32_t> hand_art;
static int hand_w = 0, hand_h = 0;
static bool hand_down = false;
constexpr float kTipX = 15.5f / 36, kTipY = 3.0f / 38;                      /* the tip of the finger */
static HCURSOR hand_make(int size, bool down)
{
    using namespace Gdiplus;
    if (hand_art.empty() || !d2glass::start()) return nullptr;
    const int w = std::max(1, MulDiv(hand_w, size, hand_h));
    const float tx = std::floor(w * kTipX), ty = std::floor(size * kTipY);
    Bitmap from(hand_w, hand_h, hand_w * 4, PixelFormat32bppARGB, (BYTE*)hand_art.data()), to(w, size, PixelFormat32bppPARGB);
    { Graphics g(&to); g.Clear(Color(0, 0, 0, 0)); g.SetInterpolationMode(w == hand_w && !down ? InterpolationModeNearestNeighbor : InterpolationModeHighQualityBicubic); g.SetPixelOffsetMode(PixelOffsetModeHalf);
      if (down) { g.TranslateTransform(tx, ty); g.RotateTransform(-5); g.ScaleTransform(0.88f, 0.88f); g.TranslateTransform(-tx, -ty); }
      g.DrawImage(&from, Rect(0, 0, w, size), 0, 0, hand_w, hand_h, UnitPixel); }
    HICON icon = nullptr; HCURSOR out = nullptr; ICONINFO ii = {};
    if (to.GetHICON(&icon) != Ok || !icon) return nullptr;
    if (GetIconInfo(icon, &ii)) {
        ii.fIcon = FALSE; ii.xHotspot = (DWORD)tx; ii.yHotspot = (DWORD)ty;
        out = (HCURSOR)CreateIconIndirect(&ii); DeleteObject(ii.hbmColor); DeleteObject(ii.hbmMask);
    }
    DestroyIcon(icon);
    return out;
}
static HCURSOR pointer()
{
    static HCURSOR hand[2] = {}; static int made = 0;
    if (!cfg.mouse || hand_art.empty()) return LoadCursor(nullptr, IDC_ARROW);
    RECT r = {}; if (game) GetClientRect(game, &r);
    const int size = std::clamp(MulDiv(std::min((int)r.bottom, (int)r.right * 9 / 16), 38, 720), 30, 168);
    if (size != made) {
        HCURSOR old[2] = {hand[0], hand[1]}; made = size;
        for (int i = 0; i < 2; i++) { hand[i] = hand_make(size, i != 0); if (old[i]) { if (GetCursor() == old[i]) SetCursor(hand[i]); DestroyCursor(old[i]); } }
    }
    HCURSOR h = hand[hand_down ? 1 : 0];
    return h ? h : LoadCursor(nullptr, IDC_ARROW);
}
static bool pointer_shown() { return !cfg.mouse || device == D_MOUSE; }
static bool pointer_over_ours() { POINT p; if (!game || !GetCursorPos(&p)) return false; const HWND w = WindowFromPoint(p); return w == game || (panel && w == panel); }
static bool pointer_over_game() { POINT p; return game && GetCursorPos(&p) && WindowFromPoint(p) == game; }

/* F10 and the Controls tab: with it off the pad and the keyboard play alone and the pointer leaves the full screen. */
static void set_mouse(bool on)
{
    cfg.mouse = on ? 1u : 0u; mouse_seen = 0; d3_mouse_enable(on ? 1 : 0);
    if (pointer_over_game()) SetCursor(cfg.fullscreen && !on ? nullptr : pointer());
}
/* The camera: with the right or the middle button held, the movement comes from Raw Input, which neither stops at the edge of the screen
 * nor changes with the pointer speed of Windows. Below the dead zone it was a click. The game turns a quarter at a time, so every
 * stretch of the way asks for one turn, and not faster than it can turn. */
static struct { UINT up; int kind; float x, y; long ax, ay; bool moved; POINT from; ULONGLONG next; bool abs_ok; long absx, absy; } cam = {};
static void cam_end(bool click)
{
    if (!cam.up) return;
    const auto c = cam; cam = {};
    ReleaseCapture();
    if (c.moved) { if (c.abs_ok) SetCursorPos(c.from.x, c.from.y); mouse_seen = GetTickCount64(); SetCursor(pointer()); } else if (click) d3_mouse_event(c.kind, c.x, c.y, 0);
}
static void cam_raw(LPARAM l)
{
    if (!cam.up) return;
    RAWINPUT r; UINT n = sizeof r;
    if (GetRawInputData((HRAWINPUT)l, RID_INPUT, &r, &n, sizeof(RAWINPUTHEADER)) == (UINT)-1 || r.header.dwType != RIM_TYPEMOUSE) return;
    long dx = r.data.mouse.lLastX, dy = r.data.mouse.lLastY;
    if (r.data.mouse.usFlags & MOUSE_MOVE_ABSOLUTE) {                       /* remote desktop, virtual machine, tablet */
        const bool all = (r.data.mouse.usFlags & MOUSE_VIRTUAL_DESKTOP) != 0;
        const long x = MulDiv(dx, GetSystemMetrics(all ? SM_CXVIRTUALSCREEN : SM_CXSCREEN), 65535), y = MulDiv(dy, GetSystemMetrics(all ? SM_CYVIRTUALSCREEN : SM_CYSCREEN), 65535);
        dx = cam.abs_ok ? x - cam.absx : 0; dy = cam.abs_ok ? y - cam.absy : 0; cam.absx = x; cam.absy = y; cam.abs_ok = true;
    }
    static const long step[4] = {1, 520, 300, 170};
    const long s = step[cfg.cam], z = (long)cfg.camdead;
    cam.ax += dx; cam.ay += dy;
    if (!cam.moved) {
        if (std::max(std::labs(cam.ax), std::labs(cam.ay)) < z) return;
        cam.moved = true; SetCursor(nullptr);                                /* it comes back where it was */
        if (std::labs(cam.ax) >= std::labs(cam.ay)) { cam.ax = cam.ax > 0 ? s / 2 : -s / 2; cam.ay = 0; } else { cam.ay = cam.ay > 0 ? s / 2 : -s / 2; cam.ax = 0; }
    }
    cam.ax = std::clamp(cam.ax, -s, s); cam.ay = std::clamp(cam.ay, -s, s);
    if (GetTickCount64() < cam.next) return;
    if (std::labs(cam.ax) >= s) { d3_mouse_event(9, cam.x, cam.y, cam.ax > 0 ? 1 : -1); cam.ax = cam.ay = 0; cam.next = GetTickCount64() + 350; }
    else if (std::labs(cam.ay) >= s) { d3_mouse_event(9, cam.x, cam.y, 0); cam.ax = cam.ay = 0; cam.next = GetTickCount64() + 350; }
}

/* With WASD, or any keys that leave the arrows free, the arrows still move. */
static void pad_hook(unsigned* buttons, unsigned char* lx, unsigned char* ly)
{
    static const struct { int vk; unsigned b; } A[4] = {{VK_UP, 0x10}, {VK_RIGHT, 0x20}, {VK_DOWN, 0x40}, {VK_LEFT, 0x80}};
    for (const auto& a : A) if ((GetAsyncKeyState(a.vk) & 0x8000) && std::find(std::begin(cfg.keys), std::end(cfg.keys), a.vk) == std::end(cfg.keys)) {
        *buttons |= a.b; if (a.b & 0x50) *ly = a.b == 0x10 ? 0 : 255; else *lx = a.b == 0x80 ? 0 : 255;
    }
    d3_mouse_pad(buttons, lx, ly);
    added_buttons = *buttons;
}

static void mouse_message(HWND h, UINT m, WPARAM w, LPARAM l)
{
    static LPARAM last = -1;
    if (!cfg.mouse || is_open || (dlg && IsWindowVisible(dlg))) return;
    if (m == WM_MOUSEMOVE) { if (l == last) return; last = l; }          /* Windows repeats it with the mouse still */
    static POINT rest = {}; static ULONGLONG rest_at = 0;
    if (device != D_MOUSE) {                                                /* a nudge on the table does not take the menu from the keyboard */
        const POINT p = {(short)LOWORD(l), (short)HIWORD(l)};
        if (m == WM_MOUSEMOVE) {
            if (GetTickCount64() - rest_at > 700) rest = p;
            rest_at = GetTickCount64();
            if (std::abs(p.x - rest.x) + std::abs(p.y - rest.y) < 8) return;
        }
        use_device(D_MOUSE);
    }
    if (!mouse_seen) { mouse_seen = 1; if (cfg.fullscreen) SetCursor(pointer()); }
    mouse_seen = GetTickCount64();
    RECT r; GetClientRect(h, &r);
    const float x = (float)(short)LOWORD(l) / (float)std::max(1L, r.right), y = (float)(short)HIWORD(l) / (float)std::max(1L, r.bottom);
    if (cam.up) {                                                           /* turning the camera: nothing else is a click, and the pointer waits in its place */
        POINT p; if (m == cam.up) cam_end(true); else if (cam.moved && !cam.abs_ok && GetCursorPos(&p) && (p.x != cam.from.x || p.y != cam.from.y)) SetCursorPos(cam.from.x, cam.from.y);
        return;
    }
    if (cfg.cam && (m == WM_RBUTTONDOWN || m == WM_RBUTTONDBLCLK || m == WM_MBUTTONDOWN) && !(w & MK_LBUTTON) && !d3_mouse_in_menu()) {
        cam = {}; cam.up = m == WM_MBUTTONDOWN ? WM_MBUTTONUP : WM_RBUTTONUP; cam.kind = m == WM_MBUTTONDOWN ? 4 : 3; cam.x = x; cam.y = y; GetCursorPos(&cam.from);
        SetCapture(h); return;
    }
    switch (m) {
    case WM_MOUSEMOVE: d3_mouse_event(0, x, y, 0); break;
    case WM_LBUTTONDOWN: case WM_LBUTTONDBLCLK: SetCapture(h); hand_down = true; SetCursor(pointer()); d3_mouse_event(1, x, y, 0); break;
    case WM_LBUTTONUP: ReleaseCapture(); hand_down = false; SetCursor(pointer()); d3_mouse_event(2, x, y, 0); break;
    case WM_RBUTTONDOWN: case WM_RBUTTONDBLCLK: d3_mouse_event(3, x, y, 0); break;
    case WM_MBUTTONDOWN: d3_mouse_event(4, x, y, 0); break;
    case WM_XBUTTONDOWN: case WM_XBUTTONDBLCLK: d3_mouse_event(HIWORD(w) == XBUTTON1 ? 5 : 6, x, y, 0); break;
    case WM_MOUSEWHEEL: { static int part = 0; part += (short)HIWORD(w); const int n = part / WHEEL_DELTA; part -= n * WHEEL_DELTA; if (n) d3_mouse_event(7, 0, 0, n); break; }
    }
}

constexpr UINT kOpenOptions = WM_APP + 0xD3;                                  /* from the game's thread */
static LRESULT CALLBACK game_hook(HWND h, UINT m, WPARAM w, LPARAM l)
{
    if (nt_tecla(m, w, l)) return 0;
    switch (m) {
    case kOpenOptions: if (!(dlg && IsWindowVisible(dlg))) open_panel(P_GAME); return 0;
    case WM_INPUT: cam_raw(l); break;
    case WM_CAPTURECHANGED: if (cam.up && (HWND)l != h) cam_end(false); break;
    case WM_KEYDOWN:
        if ((int)w == cfg.keys[kShotKey] && w != VK_SNAPSHOT) { if (!(l & (1 << 30))) d2_screenshot_request(); return 0; }
        if ((int)w == cfg.keys[kTurboKey]) { if (!turbo) { turbo = true; apply_speed(); } return 0; }
        if (w == VK_F1 || w == VK_ESCAPE) {              /* the SDK window would close the game with Esc: that is Alt+F4, or Quit in the menu */
            if (l & (1 << 30)) return 0;
            if (dlg && IsWindowVisible(dlg)) { if (w == VK_ESCAPE) dlg_activate(D_BACK, -1); return 0; }
            use_device(D_KEYS); if (is_open) close_panel(); else if (d3_nativas_aba() >= 0) d3_nativas_voltar(); else if (!d3_nativas_tem()) open_panel();
            return 0;
        }
        if (w == VK_F11) { set_fullscreen(!cfg.fullscreen); save_config(); return 0; }
        break;
    case WM_KILLFOCUS:
        if (turbo) { turbo = false; apply_speed(); }
        hand_down = false; cam_end(false); d3_mouse_event(8, 0, 0, 0);
        break;
    case WM_MOUSEACTIVATE:                              /* the click that brings the window to the front is not a click in the game */
        if (GetForegroundWindow() != h && LOWORD(l) == HTCLIENT) return MA_ACTIVATEANDEAT;
        break;
    case WM_MOUSEMOVE: case WM_LBUTTONDOWN: case WM_LBUTTONDBLCLK: case WM_LBUTTONUP: case WM_RBUTTONDOWN: case WM_RBUTTONDBLCLK: case WM_RBUTTONUP: case WM_MBUTTONDOWN: case WM_MBUTTONUP: case WM_XBUTTONDOWN: case WM_XBUTTONDBLCLK: case WM_MOUSEWHEEL:
        mouse_message(h, m, w, l);
        break;
    case WM_TIMER:
        if (w == kMouseTimer) { if (mouse_seen && GetTickCount64() - mouse_seen > 3000 && !hand_down && !cam.up) { mouse_seen = 0; if (cfg.fullscreen && !is_open) SetCursor(nullptr); } return 0; }
        break;
    case WM_KEYUP:
        if ((int)w == cfg.keys[kTurboKey] && turbo) { turbo = false; apply_speed(); return 0; }
        if (w == VK_SNAPSHOT && cfg.keys[kShotKey] == VK_SNAPSHOT) { d2_screenshot_request(); return 0; }
        break;
    case WM_SYSCOMMAND:
        if ((w & 0xFFF0) == SC_KEYMENU) return 0;       /* Alt alone: the same */
        break;
    case WM_SYSKEYUP:
        if (w == VK_F10) return 0;                      /* Windows would open the window's menu and stop the game */
        break;
    case WM_SYSKEYDOWN:
        if (w == VK_F10 && std::find(std::begin(cfg.keys), std::end(cfg.keys), VK_F10) == std::end(cfg.keys)) {
            if (l & (1 << 30)) return 0;
            set_mouse(!cfg.mouse); save_config(); panel_redraw();
            notice_drop();
            if (cfg.mouse) push_notice(L("Mouse ligado", "Mouse on"), L("F10 desliga", "F10 turns it off"), 1);
            else push_notice(L("Mouse desligado", "Mouse off"), L("F10 liga de novo", "F10 turns it back on"), 2);
            return 0;
        }
        if (w == VK_RETURN && (l & (1 << 29))) { set_fullscreen(!cfg.fullscreen); save_config(); return 0; }
        break;
    case WM_SETCURSOR:
        if (LOWORD(l) == HTCLIENT && !is_open) { SetCursor(!pointer_shown() || (cfg.fullscreen && !(cfg.mouse && mouse_seen)) ? nullptr : pointer()); return TRUE; }
        break;
    }
    return CallWindowProcA(game_proc, h, m, w, l);
}

static BOOL CALLBACK find_game_window(HWND h, LPARAM out)
{
    char name[64] = {};
    GetClassNameA(h, name, (int)sizeof name);
    if (strcmp(name, "ps3recomp_d3d12") != 0) return TRUE;
    *(HWND*)out = h;
    return FALSE;
}

/* Called on the render thread, right after the DirectX 12 window exists. */
static void attach()
{
    if (attached) return;
    HWND found = nullptr;
    EnumThreadWindows(GetCurrentThreadId(), find_game_window, (LPARAM)&found);
    if (!found) { fprintf(stderr, "[d3d12][ui] options panel unavailable: window not found\n"); return; }
    game = found;
    d2_set_window_icon(game);
    load_config();
    apply_keymap();
    apply_post();
    ensure_fps_window();
    ensure_dialog_window();
    ensure_toast_window();
    if (const char* e = getenv("D2_VSYNC"); !(e && *e)) d2_graphics_set_vsync((int)cfg.vsync); else d2_graphics_set_vsync(*e == '2' ? 2 : *e != '0');
    game_proc = (WNDPROC)SetWindowLongPtrA(game, GWLP_WNDPROC, (LONG_PTR)game_hook);
    if (!game_proc) { fprintf(stderr, "[d3d12][ui] options panel unavailable: could not hook the window\n"); return; }
    attached = true;
    d3_mouse_enable((int)cfg.mouse);
    d3_mouse_hide_hand((int)cfg.finger);
    if (!d3_nativas_tem()) d3_options_hook([] { PostMessageW(game, kOpenOptions, 0, 0); });
    d3_pack_set((int)cfg.pack);
    ps3_pad_host_hook = pad_hook;
    { RAWINPUTDEVICE d = {1, 2, 0, game}; RegisterRawInputDevices(&d, 1, sizeof d); }
    SetTimer(game, kMouseTimer, 500, nullptr);
    const bool fullscreen = cfg.fullscreen;
    cfg.fullscreen = false;
    if (const char* ow = getenv("D2_OUTPUT_WIDTH"); !(ow && *ow)) apply_window_size(cfg.width, cfg.height);
    if (fullscreen) set_fullscreen(true);
    ab_open();
    fprintf(stderr, "[d3d12][ui] options menu ready, keyboard map applied, vsync=%d\n", (int)cfg.vsync);
}

} // namespace d2opt
extern "C" void d3_fps_tick(double now) { d2opt::fps_tick(now); }
extern "C" void d3_opening_tick(unsigned draws) { d2opt::ab_tick(draws); }
extern "C" void d3_opening_movie(void) { d2opt::ab_video = 1; }
extern "C" void d3_input_seen(unsigned buttons) { if (const unsigned own = buttons & ~d2opt::added_buttons.exchange(0)) d2opt::game_buttons = own; }
extern "C" int d3_mouse_art_wants(void) { return d2opt::hand_art.empty() ? 1 : 0; }
extern "C" void d3_mouse_art(const unsigned char* p, unsigned pitch, int w, int h)
{
    std::vector<uint32_t> art((size_t)w * h); size_t solid = 0;
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
        const unsigned char* c = p + (size_t)y * pitch + x * 4; const uint32_t a = c[0];
        art[(size_t)y * w + x] = a << 24 | (uint32_t)c[1] << 16 | (uint32_t)c[2] << 8 | c[3]; solid += a > 127;
    }
    if (solid < art.size() / 5 || solid > art.size() * 9 / 10) return;       /* not the hand yet */
    std::vector<uint32_t> up(art.size());                                    /* the game's points to the right: a quarter turn */
    for (int y = 0; y < w; y++) for (int x = 0; x < h; x++) up[(size_t)y * h + x] = art[(size_t)x * w + (w - 1 - y)];
    d2opt::hand_w = h; d2opt::hand_h = w; d2opt::hand_art.swap(up);
    if (d2opt::pointer_over_game() && !d2opt::is_open && GetCursor()) SetCursor(d2opt::pointer());
}
int d3_menu_english() { return (int)d2opt::cfg.lang; }
static std::atomic<int> d3_cam_d{0}, d3_cam_i{0}, d3_cam_g{0}, d3_cam_n{0};
static std::atomic<bool> d3_cam_loaded{false};
extern "C" int d3_cam_keep_mode(void) { return (int)d2opt::cfg.cam_keep; }
extern "C" void d3_cam_saved_get(int* dist, int* incl, int* giro, int* nivel)
{
    if (!d3_cam_loaded.exchange(true)) {
        d3_cam_d = d2opt::cfg.cam_dist; d3_cam_i = d2opt::cfg.cam_incl;
        d3_cam_g = d2opt::cfg.cam_giro; d3_cam_n = d2opt::cfg.cam_nivel;
    }
    if (dist) *dist = d3_cam_d.load(); if (incl) *incl = d3_cam_i.load();
    if (giro) *giro = d3_cam_g.load(); if (nivel) *nivel = d3_cam_n.load();
}
extern "C" void d3_cam_saved_set(int dist, int incl, int giro, int nivel)
{
    d3_cam_loaded = true;
    d3_cam_d = dist; d3_cam_i = incl; d3_cam_g = giro; d3_cam_n = nivel;
}
extern "C" void d3_cam_flush(void)
{
    if (!d3_cam_loaded.load() || d2opt::is_open) return;
    d2opt::cfg.cam_dist = d3_cam_d.load(); d2opt::cfg.cam_incl = d3_cam_i.load();
    d2opt::cfg.cam_giro = d3_cam_g.load(); d2opt::cfg.cam_nivel = d3_cam_n.load();
    d2opt::save_config();
}
