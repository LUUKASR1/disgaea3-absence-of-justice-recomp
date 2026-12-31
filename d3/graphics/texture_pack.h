// Texture pack support shared by the DirectX 12 and Vulkan renderers (header only).
//
// Step 1 (this file): TEXTURE DUMP. With "Salvar texturas" on (F1 > SISTEMA, or D2_TEXTURE_DUMP=1) every distinct
// texture the game uploads is written once as a PNG to
//     %LOCALAPPDATA%\Disgaea3Recomp\texture-pack\dump\<hash>_<width>x<height>_f<format>.png
// (D2_TEXTURE_PACK_DIR overrides the folder). The hash is a 64-bit FNV-1a of the texture's raw bytes in guest memory
// plus its size and format, so the same texture has the same name in both renderers and in every run. The PNGs are
// what a player (or an upscaling tool) starts from to make replacements.
//
// Many Disgaea 3 sprites are palette-indexed: an 8-bit index image sampled together with a 256x1 colour palette. Those
// index images are dumped as they are (grey levels), so they look odd until the palette is applied.
#pragma once
#include <windows.h>
#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <mutex>
#include <string>
#include <thread>
#include <unordered_set>
#include <vector>

#define STB_IMAGE_WRITE_STATIC
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"
#define STB_IMAGE_STATIC
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#define STBI_ONLY_JPEG
#include "stb_image.h"
#include <unordered_map>

namespace d2tex {

enum Kind { R8 = 0, RG8 = 1, RGBA8 = 2, BC1 = 3, BC2 = 4, BC3 = 5 }; // same numbering as RSX_TEXFMT_*

inline std::atomic<int>& dump_flag() { static std::atomic<int> f{-1}; return f; } // -1: not read yet

inline std::string settings_dir() {
  const char *e = std::getenv("D2_SETTINGS_DIR");
  if (e && *e) return e;
  const char *l = std::getenv("LOCALAPPDATA");
  return (l && *l) ? std::string(l) + "\\Disgaea3Recomp" : std::string();
}

inline std::string pack_dir() {
  const char *e = std::getenv("D2_TEXTURE_PACK_DIR");
  if (e && *e) return e;
  const std::string base = settings_dir();
  return base.empty() ? std::string() : base + "\\texture-pack";
}

inline bool dump_enabled() {
  int v = dump_flag().load();
  if (v < 0) {
    v = 0;
    if (const char *e = std::getenv("D2_TEXTURE_DUMP"); e && *e) {
      v = e[0] != '0';
    } else {
      const std::string dir = settings_dir();
      if (!dir.empty())
        if (std::FILE *f = std::fopen((dir + "\\settings.ini").c_str(), "rb")) {
          char line[256];
          while (std::fgets(line, sizeof line, f))
            if (std::strncmp(line, "texdump=", 8) == 0) v = std::atoi(line + 8) != 0;
          std::fclose(f);
        }
    }
    dump_flag().store(v);
  }
  return v > 0;
}

inline void set_dump(bool on) { dump_flag().store(on ? 1 : 0); }

inline uint64_t fnv(uint64_t x, const uint8_t *data, size_t n) {
  for (size_t i = 0; i < n; i++) {
    x ^= data[i];
    x *= 1099511628211ull;
  }
  return x;
}
// The key of a texture in the packs: the FNV of its bytes (`raw`) followed by its size and format.
inline uint64_t texture_key(uint64_t raw, uint32_t w, uint32_t h, uint32_t format) {
  const uint32_t extra[3] = {w, h, format};
  return fnv(raw, reinterpret_cast<const uint8_t *>(extra), sizeof extra);
}
inline uint64_t hash_bytes(const uint8_t *data, size_t n, uint32_t w, uint32_t h, uint32_t format) {
  return texture_key(fnv(1469598103934665603ull, data, n), w, h, format);
}

// FNV reads one byte at a time: about 4 ms for a 1024x1024 sheet, and a new map brings dozens. A quick 64-bit tag (32 bytes at a time)
// names the contents, a background thread works out the FNV of a copy, and each content is worked out once per session.
inline uint64_t quick_tag(uint64_t seed, const uint8_t *p, size_t n) {
  constexpr uint64_t A = 0x9E3779B185EBCA87ull, B = 0xC2B2AE3D27D4EB4Full;
  uint64_t v[4] = {seed + A + B, seed + B, seed, seed - A}, w[4];
  const auto turn = [](uint64_t x, int r) { return (x << r) | (x >> (64 - r)); };
  size_t i = 0;
  for (; i + 32 <= n; i += 32) {
    std::memcpy(w, p + i, 32);
    for (int k = 0; k < 4; k++) v[k] = turn(v[k] + w[k] * B, 31) * A;
  }
  uint64_t x = turn(v[0], 1) + turn(v[1], 7) + turn(v[2], 12) + turn(v[3], 18) + n;
  for (; i < n; i++) x = turn(x ^ (p[i] * A), 11) * B;
  x ^= x >> 33; x *= B; x ^= x >> 29; x *= A; x ^= x >> 32;
  return x ? x : 1;
}
// FNV of `rows` rows of `row` bytes, worked out here (`now`) or by the thread. 0 while the thread works on it: ask again later with the same
// *tag (0 the first time). 1: it was known or tiny, 2: read here. The game may write while we read: then nothing is kept and *tag is 0 again.
inline int content_fnv(const uint8_t *p, size_t row, size_t rows, size_t pitch, bool now, uint64_t *tag, uint64_t *raw) {
  constexpr uint64_t START = 1469598103934665603ull;
  if (row * rows <= 16384) {
    uint64_t x = START;
    for (size_t y = 0; y < rows; y++) x = fnv(x, p + y * pitch, row);
    *tag = 1; *raw = x;
    return 1;
  }
  const auto name = [row, rows](const uint8_t *q, size_t step) {
    uint64_t x = row * 31 + rows;
    for (size_t y = 0; y < rows; y++) x = quick_tag(x, q + y * step, row);
    return x;
  };
  if (!*tag) *tag = name(p, pitch);
  struct Job { uint64_t tag; std::vector<uint8_t> bytes; };
  struct Desk { std::mutex m; std::condition_variable cv; std::unordered_map<uint64_t, uint64_t> known; std::deque<Job> queue; bool started = false; };
  static Desk &d = *new Desk;                                                    // never destroyed, like the loader below
  {
    std::lock_guard<std::mutex> g(d.m);
    if (const auto it = d.known.find(*tag); it != d.known.end()) { *raw = it->second; return it->second != 0; }     // 0: in the queue
    if (!now) d.known[*tag] = 0;
    if (!now && !d.started) {
      d.started = true;
      std::thread([] {
        SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);     // the game itself comes first
        for (;;) {
          Job j;
          { std::unique_lock<std::mutex> l(d.m); d.cv.wait(l, [] { return !d.queue.empty(); }); j = std::move(d.queue.front()); d.queue.pop_front(); }
          const uint64_t x = fnv(START, j.bytes.data(), j.bytes.size());
          std::lock_guard<std::mutex> l(d.m); d.known[j.tag] = x ? x : 1;
        }
      }).detach();
    }
  }
  if (now) {
    uint64_t x = START;
    for (size_t y = 0; y < rows; y++) x = fnv(x, p + y * pitch, row);
    if (name(p, pitch) != *tag) { *tag = 0; return 0; }
    *raw = x ? x : 1;
    std::lock_guard<std::mutex> g(d.m); d.known[*tag] = *raw;
    return 2;
  }
  Job j{*tag, std::vector<uint8_t>(row * rows)};
  for (size_t y = 0; y < rows; y++) std::memcpy(j.bytes.data() + y * row, p + y * pitch, row);
  if (name(j.bytes.data(), row) != *tag) { std::lock_guard<std::mutex> g(d.m); d.known.erase(*tag); *tag = 0; return 0; }
  { std::lock_guard<std::mutex> g(d.m); d.queue.push_back(std::move(j)); }
  d.cv.notify_one();
  return 0;
}

inline void make_dirs(const std::string &path) {
  for (size_t i = 3; i < path.size(); i++)
    if (path[i] == '\\' || path[i] == '/') CreateDirectoryA(path.substr(0, i).c_str(), nullptr);
  CreateDirectoryA(path.c_str(), nullptr);
}

inline void rgb565(uint16_t c, uint8_t *o) {
  o[0] = uint8_t(((c >> 11) & 31) * 255 / 31);
  o[1] = uint8_t(((c >> 5) & 63) * 255 / 63);
  o[2] = uint8_t((c & 31) * 255 / 31);
}

// Decodes one 4x4 BC1/BC2/BC3 block into 16 RGBA pixels.
inline void decode_block(const uint8_t *b, int kind, uint8_t out[16][4]) {
  const uint8_t *c = kind == BC1 ? b : b + 8;
  const uint16_t c0 = uint16_t(c[0] | (c[1] << 8)), c1 = uint16_t(c[2] | (c[3] << 8));
  uint8_t col[4][4];
  rgb565(c0, col[0]);
  rgb565(c1, col[1]);
  col[0][3] = col[1][3] = col[2][3] = col[3][3] = 255;
  if (c0 > c1 || kind != BC1) {
    for (int i = 0; i < 3; i++) {
      col[2][i] = uint8_t((2 * col[0][i] + col[1][i]) / 3);
      col[3][i] = uint8_t((col[0][i] + 2 * col[1][i]) / 3);
    }
  } else {
    for (int i = 0; i < 3; i++) {
      col[2][i] = uint8_t((col[0][i] + col[1][i]) / 2);
      col[3][i] = 0;
    }
    col[3][3] = 0;
  }
  const uint32_t bits = uint32_t(c[4]) | (uint32_t(c[5]) << 8) | (uint32_t(c[6]) << 16) | (uint32_t(c[7]) << 24);
  for (int i = 0; i < 16; i++) std::memcpy(out[i], col[(bits >> (2 * i)) & 3], 4);
  if (kind == BC2) {
    for (int i = 0; i < 16; i++) {
      const uint8_t n = (b[i / 2] >> ((i & 1) * 4)) & 15;
      out[i][3] = uint8_t(n * 17);
    }
  } else if (kind == BC3) {
    const uint8_t a0 = b[0], a1 = b[1];
    uint8_t al[8] = {a0, a1};
    if (a0 > a1)
      for (int i = 1; i < 7; i++) al[i + 1] = uint8_t(((7 - i) * a0 + i * a1) / 7);
    else {
      for (int i = 1; i < 5; i++) al[i + 1] = uint8_t(((5 - i) * a0 + i * a1) / 5);
      al[6] = 0;
      al[7] = 255;
    }
    uint64_t ab = 0;
    for (int i = 0; i < 6; i++) ab |= uint64_t(b[2 + i]) << (8 * i);
    for (int i = 0; i < 16; i++) out[i][3] = al[(ab >> (3 * i)) & 7];
  }
}

// Converts a decoded texture (rows of `pitch` bytes) to RGBA8. Returns false for formats that cannot be shown.
inline bool to_rgba(int kind, const uint8_t *data, uint32_t w, uint32_t h, uint32_t pitch, std::vector<uint8_t> &rgba) {
  rgba.assign(size_t(w) * h * 4, 255);
  if (kind == RGBA8) {
    for (uint32_t y = 0; y < h; y++) std::memcpy(&rgba[size_t(y) * w * 4], data + size_t(y) * pitch, size_t(w) * 4);
  } else if (kind == R8) {
    for (uint32_t y = 0; y < h; y++)
      for (uint32_t x = 0; x < w; x++) {
        const uint8_t v = data[size_t(y) * pitch + x];
        uint8_t *o = &rgba[(size_t(y) * w + x) * 4];
        o[0] = o[1] = o[2] = v;
      }
  } else if (kind == RG8) {
    for (uint32_t y = 0; y < h; y++)
      for (uint32_t x = 0; x < w; x++) {
        const uint8_t *s = data + size_t(y) * pitch + size_t(x) * 2;
        uint8_t *o = &rgba[(size_t(y) * w + x) * 4];
        o[0] = s[0];
        o[1] = s[1];
        o[2] = 0;
      }
  } else if (kind >= BC1 && kind <= BC3) {
    const uint32_t block = kind == BC1 ? 8 : 16;
    for (uint32_t by = 0; by < (h + 3) / 4; by++)
      for (uint32_t bx = 0; bx < (w + 3) / 4; bx++) {
        uint8_t px[16][4];
        decode_block(data + size_t(by) * pitch + size_t(bx) * block, kind, px);
        for (uint32_t i = 0; i < 16; i++) {
          const uint32_t x = bx * 4 + (i & 3), y = by * 4 + (i >> 2);
          if (x < w && y < h) std::memcpy(&rgba[(size_t(y) * w + x) * 4], px[i], 4);
        }
      }
  } else {
    return false;
  }
  return true;
}

// Writes the texture as a PNG once. `source` is the guest memory the texture was read from (hash input), `decoded` the
// converted image the renderer uploads (rows of `pitch` bytes; for BC formats rows of blocks).
inline void dump(const uint8_t *source, uint32_t source_bytes, uint32_t w, uint32_t h, uint32_t format, int kind,
                 const void *decoded, uint32_t pitch) {
  if (!dump_enabled() || !source || !decoded || !w || !h || w > 4096 || h > 4096 || w * h < 16 || !source_bytes) return;
  static std::mutex lock;
  static std::unordered_set<uint64_t> seen;
  static unsigned written = 0;
  const uint64_t hash = hash_bytes(source, source_bytes, w, h, format);
  {
    std::lock_guard<std::mutex> g(lock);
    if (!seen.insert(hash).second || written >= 30000) return;
  }
  const std::string base = pack_dir();
  if (base.empty()) return;
  const std::string dir = base + "\\dump";
  make_dirs(dir);
  char name[96];
  std::snprintf(name, sizeof name, "\\%016llx_%ux%u_f%02X.png", static_cast<unsigned long long>(hash), w, h, format & 0xFFu);
  const std::string path = dir + name;
  if (std::FILE *probe = std::fopen(path.c_str(), "rb")) {
    std::fclose(probe);
    return;
  }
  std::vector<uint8_t> rgba;
  if (!to_rgba(kind, static_cast<const uint8_t *>(decoded), w, h, pitch, rgba)) return;
  if (stbi_write_png(path.c_str(), int(w), int(h), 4, rgba.data(), int(w) * 4)) {
    std::lock_guard<std::mutex> g(lock);
    if (++written == 1) std::fprintf(stderr, "[textures] saving textures to %s\n", dir.c_str());
  }
}

// Replacements: loose PNG files named <hash>*.png in the pack folder, and *.d3p packs in the "texturas" folder next to the
// program ("D3P1", count, then count x {hash, offset, size}, little endian, then the PNG/JPEG files). Loose files win.
struct Entry { std::string path; uint32_t offset, size; };             // bit 31 of the size: upside down on the PS3
inline std::atomic<int> &vita_on() { static std::atomic<int> v{1}; return v; }   // the player's Vita3K pack: sprites, scenery and backgrounds

inline std::string program_dir() {
  char p[MAX_PATH * 2] = {};
  GetModuleFileNameA(nullptr, p, sizeof p);
  std::string s = p;
  const size_t cut = s.find_last_of("\\/");
  return cut == std::string::npos ? std::string(".") : s.substr(0, cut);
}

template <class F> inline void each_file(const std::string &dir, const char *mask, F f) {
  WIN32_FIND_DATAA fd;
  HANDLE h = FindFirstFileA((dir + "\\" + mask).c_str(), &fd);
  if (h == INVALID_HANDLE_VALUE) return;
  do f(std::string(fd.cFileName)); while (FindNextFileA(h, &fd));
  FindClose(h);
}

inline bool &sprite_pack() { static bool there = false; return there; }   // a pack made by tools/pack_vita.py was found
inline std::unordered_map<uint64_t, Entry> &vita_index() { static std::unordered_map<uint64_t, Entry> m; return m; }   // filled by pack_index()
inline const std::unordered_map<uint64_t, Entry> &pack_index() {
  static const std::unordered_map<uint64_t, Entry> idx = [] {
    std::unordered_map<uint64_t, Entry> m;
    const std::string packs = program_dir() + "\\texturas", loose = pack_dir();
    each_file(packs, "*.d3p", [&](const std::string &name) {
      if (name == "vita.d3p") sprite_pack() = true;
      const std::string path = packs + "\\" + name;
      std::FILE *f = std::fopen(path.c_str(), "rb");
      if (!f) return;
      char magic[4]; uint32_t n = 0;
      if (std::fread(magic, 1, 4, f) == 4 && !std::memcmp(magic, "D3P1", 4) && std::fread(&n, 4, 1, f) == 1 && n < 100000)
        for (uint32_t i = 0; i < n; i++) {
          uint64_t h; uint32_t v[2];
          if (std::fread(&h, 8, 1, f) != 1 || std::fread(v, 4, 2, f) != 2) break;
          (name == "vita.d3p" ? vita_index() : m)[h] = Entry{path, v[0], v[1]};
        }
      std::fclose(f);
    });
    if (!loose.empty()) each_file(loose, "*.png", [&](const std::string &name) {
      char hex[17] = {}, *end = nullptr;
      if (name.size() < 16) return;
      std::memcpy(hex, name.data(), 16);
      const uint64_t v = std::strtoull(hex, &end, 16);
      if (end == hex + 16) m[v] = Entry{loose + "\\" + name, 0, 0};
    });
    std::fprintf(stderr, "[textures] texture pack: %zu replacement(s)\n", m.size() + vita_index().size());
    return m;
  }();
  return idx;
}

inline const Entry *entry(uint64_t key) {
  const auto &m = pack_index();
  if (vita_on().load()) if (const auto v = vita_index().find(key); v != vita_index().end()) return &v->second;
  const auto it = m.find(key);
  return it == m.end() ? nullptr : &it->second;
}

inline uint8_t *load_replacement(uint64_t key, uint32_t *ow, uint32_t *oh) {
  const Entry *e = entry(key);
  if (!e) return nullptr;
  const bool flip = (e->size >> 31) != 0;
  std::FILE *f = std::fopen(e->path.c_str(), "rb");
  if (!f) return nullptr;
  uint32_t size = e->size & 0x7FFFFFFFu;
  if (!size) { std::fseek(f, 0, SEEK_END); size = uint32_t(std::ftell(f)); }
  std::fseek(f, long(e->offset), SEEK_SET);
  std::vector<uint8_t> data(size < (64u << 20) ? size : 0);
  const bool ok = !data.empty() && std::fread(data.data(), 1, data.size(), f) == data.size();
  std::fclose(f);
  int x = 0, y = 0, n = 0;
  uint8_t *px = ok ? stbi_load_from_memory(data.data(), int(data.size()), &x, &y, &n, 4) : nullptr;
  if (!px || x <= 0 || y <= 0) return nullptr;
  if (flip) for (int a = 0, b = y - 1; a < b; a++, b--) std::swap_ranges(px + size_t(a) * x * 4, px + size_t(a + 1) * x * 4, px + size_t(b) * x * 4);
  *ow = uint32_t(x);
  *oh = uint32_t(y);
  return px;
}

// RGBA8 replacement for a texture, or null. Free with std::free. The files are opened by background threads, so a new menu never
// holds the game: until the picture is ready the answer is null with *ow = 1, and the caller asks again on the next frame.
// later: the picture is not on the screen yet (loading ahead); it waits until nothing the player sees is waiting.
inline uint8_t *replacement(uint64_t key, uint32_t *ow, uint32_t *oh, bool later = false) {
  *ow = *oh = 0;
  if (!entry(key)) return nullptr;
  struct Job { int state = 0; bool ahead = false; uint8_t *px = nullptr; uint32_t w = 0, h = 0; };   // 0 queued, 1 ready, 2 unusable, 3 being opened
  struct Desk { std::mutex m; std::condition_variable cv; std::unordered_map<uint64_t, Job> jobs; std::deque<uint64_t> now, ahead; bool started = false; };
  static Desk &d = *new Desk;                                                    // never destroyed: the threads outlive main's statics
  std::unique_lock<std::mutex> g(d.m);
  if (!d.started) {
    d.started = true;
    const unsigned cores = std::thread::hardware_concurrency(), n = cores >= 12 ? 4 : cores >= 8 ? 3 : cores >= 4 ? 2 : 1;
    for (unsigned i = 0; i < n; i++) std::thread([] {
      SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);       // the game itself comes first
      for (;;) {
        uint64_t k;
        {
          std::unique_lock<std::mutex> l(d.m); d.cv.wait(l, [] { return !d.now.empty() || !d.ahead.empty(); });
          auto &q = d.now.empty() ? d.ahead : d.now; k = q.front(); q.pop_front();
          const auto j = d.jobs.find(k); if (j == d.jobs.end() || j->second.state) continue;      // was in both queues
          j->second.state = 3;
        }
        Job j; j.px = load_replacement(k, &j.w, &j.h); j.state = j.px ? 1 : 2;
        std::lock_guard<std::mutex> l(d.m); d.jobs[k] = j;
      }
    }).detach();
  }
  auto it = d.jobs.find(key);
  if (it == d.jobs.end()) { Job j; j.ahead = later; d.jobs[key] = j; (later ? d.ahead : d.now).push_back(key); d.cv.notify_one(); *ow = 1; return nullptr; }
  if (it->second.state == 0 && it->second.ahead && !later) { it->second.ahead = false; d.now.push_back(key); d.cv.notify_one(); }   // now it is needed
  if (it->second.state == 0 || it->second.state == 3) { *ow = 1; return nullptr; }
  if (it->second.state == 2) return nullptr;
  uint8_t *px = it->second.px; *ow = it->second.w; *oh = it->second.h;
  d.jobs.erase(it);
  return px;
}

} // namespace d2tex
