/* Has a texture of the game changed since it was sent to the video card? (included into the adapted rsx_d3d12_backend.c)
 *
 * The SDK compares about 1024 samples at a fixed distance, taken after the copy. In this game that is not enough:
 *  - the distance divides the width, so the samples fall on the same few columns: two 256x256 sheets that differ in 57 thousand bytes
 *    had the same sum, and in a 256x64 palette only colour 0 of each group of 16 (the transparent one) was ever compared. The old
 *    sheet or the old palette stayed on the card, and characters came out in wrong colours and with missing pieces;
 *  - a sheet the game was still writing was copied half done and then marked with the sum of the finished one: it stayed half done.
 * Sheets, palettes and small images are read whole, the others at a distance that walks over the columns, and always before the copy. */
#pragma once
#include <stdint.h>
#include <string.h>

static uint32_t d3_tex_sum(const uint8_t* p, uint32_t n, int sheet)
{
    if (n <= 65536u || (sheet && n <= (1u << 20))) {
        uint64_t v[4] = {0x9E3779B185EBCA87ull ^ n, 0xC2B2AE3D27D4EB4Full, 0x165667B19E3779F9ull, 0x27D4EB2F165667C5ull}, w[4];
        uint32_t i = 0;
        for (; i + 32u <= n; i += 32u) {
            memcpy(w, p + i, 32);
            for (int k = 0; k < 4; k++) { v[k] ^= w[k]; v[k] *= 0x9FB21C651E98DF25ull; v[k] ^= v[k] >> 32; }
        }
        for (; i < n; i++) v[0] = (v[0] ^ p[i]) * 0x100000001B3ull;
        for (int k = 1; k < 4; k++) { v[0] = (v[0] ^ v[k]) * 0x9FB21C651E98DF25ull; v[0] ^= v[0] >> 29; }
        return (uint32_t)(v[0] ^ (v[0] >> 32));
    }
    uint32_t h = 2166136261u; const uint32_t step = (n / 1024u) | 1u;
    for (uint32_t i = 0; i + 4u <= n; i += step) { uint32_t w; memcpy(&w, p + i, 4); h = (h ^ w) * 16777619u; }
    return h;
}
