/* The settings a new installation starts with: one list for the game and the launcher. Written only when there is no settings.ini yet. */
#pragma once
#include <filesystem>
#include <fstream>
#include <string>
static const char kD3Defaults[] =
    "lang=1\n"            /* the game in English; Portuguese is one click away, in the launcher or in the game's Settings */
    "launcher_lang=1\n"
    "fullscreen=1\nvsync=0\nwidth=1280\nheight=720\nd3_out=2\nd3_scale=100\nd3_fsr=0\nwide=0\nhdr=0\ninterp=1\nshowfps=1\n"
    "hd=2\noutline=0\nsharpen=1\nscanlines=1\ncrtmask=0\nvignette=0\nvivid=0\naa=0\n"
    "icons=0\npause_focus=1\ntrophy_lock=0\ntexdump=0\n";
/* A file is only replaced once the new one is whole on the disk: a power cut or a full disk leaves the old one as it was. */
static inline bool d3_replace_file(const std::filesystem::path& p, const std::string& text)
{
    const std::filesystem::path t = std::filesystem::path(p).concat(L".tmp"); std::error_code ec; bool ok;
    { std::ofstream o(t, std::ios::binary | std::ios::trunc); o << text; o.close(); ok = !o.fail(); }
    if (ok) std::filesystem::rename(t, p, ec);
    if (!ok || ec) { std::error_code e2; std::filesystem::remove(t, e2); return false; }
    return true;
}
static inline void d3_write_defaults(const std::filesystem::path& ini)
{
    std::error_code ec;
    if (ini.empty() || std::filesystem::exists(ini, ec) || ec) return;
    std::filesystem::create_directories(ini.parent_path(), ec);
    d3_replace_file(ini, kD3Defaults);
}
