#pragma once
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
void d2_display_start(void* hwnd);
uint32_t d2_display_swap_flags(void* factory);
int d2_display_present(void* swapchain,uint32_t interval);
int d2_graphics_configure(uint32_t guest_width, uint32_t guest_height);
uint32_t d2_graphics_render_width(void);
uint32_t d2_graphics_render_height(void);
uint32_t d2_graphics_output_width(void);
uint32_t d2_graphics_output_height(void);
uint32_t d2_graphics_guest_width(void);
uint32_t d2_graphics_guest_height(void);
int d2_graphics_start(void* device, void* queue, void* swapchain);
int d2_graphics_scene(uint32_t frame, void** resource);
int d2_graphics_present(uint32_t frame, void* scene);
void* d2_graphics_output(uint32_t frame);
void d2_graphics_shutdown(void);
void d2_graphics_set_post(const float* values,int enabled);
/* Texture pack: dump (PNG per distinct texture) and toggle. kind = RSX_TEXFMT_* of the decoded image. */
void d2_texture_dump(const uint8_t* source,uint32_t source_bytes,uint32_t w,uint32_t h,uint32_t format,int kind,const void* decoded,uint32_t pitch);
void d2_texture_set_dump(int on);
int d2_texture_dump_enabled(void);
/* Screenshot of the final image (output resolution, after upscaler and filters), lossless PNG. */
int d2_graphics_hdr_enabled(void); /* swap chain is scRGB FP16 (D2_HDR=1) */
void d2_graphics_hdr_disable(void);  /* fall back to an SDR swap chain (HDR swap chain creation failed) */
void d2_graphics_set_hdr(int level); /* 0..3: how far highlights are expanded on an HDR display */
int d2_graphics_hdr_display(void);   /* the display is in HDR mode */
void d2_graphics_set_outline(int level); /* 0 off, 1..3: black outline around the world sprites (characters), DirectX 12 */
int d2_graphics_outline_level(void);
void d2_graphics_set_hd(int mode); /* 0 original, 1 HD sprites and textures, 2 pixel perfect sprites */
int d2_graphics_hd(void);
void d2_graphics_set_interp(int mode); /* extra frames: 0 off, 1 the monitor's rate, else frames per second */
int d2_graphics_interp(void);
void d2_graphics_set_vsync(int on);
int d2_graphics_vsync(void); /* -1 not chosen: D2_PRESENT_INTERVAL decides */
void d2_graphics_request_reconfigure(void); /* the D2_OUTPUT_*, D2_RENDER_*, D2_UPSCALER and D2_HDR variables changed */
int d2_graphics_reconfigure_wanted(void);   /* 1 once for each request */
int d2_graphics_reconfigure(int previous);  /* reads them again, or goes back to the settings before that */
void d2_graphics_release(void);
unsigned long long d3_interp_shown(void); /* frames shown so far */
void d2_game_set_speed(double speed); /* 1 normal .. 4: how fast the console's 60 Hz clock runs */
double d2_game_speed(void);
unsigned long long d2_game_clock(unsigned long long elapsed_ns);
void d2_screenshot_request(void);
void d2_screenshot_save(const void* pixels,uint32_t w,uint32_t h,int bgra); /* tight RGBA/BGRA rows; written to a PNG in the background */
unsigned d2_screenshot_last(char* path,unsigned size); /* returns a counter that grows with every saved shot */
int d2_texture_pack_enabled(void);
/* Draws the button sheet in another style; NULL keeps the game's. A change of style or of the HD option bumps the epoch. */
void d2_texture_set_buttons(uint8_t* (*paint)(const uint8_t* argb,uint32_t w,uint32_t h,uint32_t* out_w,uint32_t* out_h));
uint32_t d2_texture_epoch(void);
uint32_t d2_texture_button_epoch(uint32_t w, uint32_t h);
/* RGBA8 replacement for the texture (malloc'd, free with d2_texture_free) or NULL. */
uint64_t d2_texture_signature(const uint8_t* source,uint32_t source_bytes,uint32_t w,uint32_t h,uint32_t format);
uint8_t* d2_texture_replacement(uint64_t signature,const uint8_t* source,uint32_t w,uint32_t h,uint32_t* out_w,uint32_t* out_h);
void d2_texture_free(void* p);
/* On-disk cache for the shaders and pipelines the game builds on the fly (D2_SHADER_CACHE_DIR; without it these just forward).
 * The first run still compiles; later runs reuse the result instead of stalling a frame on D3DCompile / the driver. */
long d2_cached_compile(const char* hlsl, size_t length, const char* name, const char* target, void** blob, void** errors);
long d2_create_pso_cached(void* device, const void* desc, void** pso);

#ifdef __cplusplus
}
#endif
