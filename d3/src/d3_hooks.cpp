/* Disgaea 3 (BLES00452): ganchos do port. Os do D2 com enderecos fixos nao se aplicam aqui. */
#include "ppu_recomp.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <chrono>
#include <thread>

extern "C" int g_ps3_aio_read_async;
extern "C" void ps3_hle_register_ctx(uint32_t, const char*, void (*)(ppu_context*));
extern "C" int32_t cellAudioSetNotifyEventQueue(uint64_t);
extern "C" uint32_t sys_event_find_queue_by_key(uint64_t);
/* SurMixer (libmixer): Start pode rodar antes de a thread dele publicar a fila (chave ainda 0). Mesma corrida do D2. */
static void notify_queue(ppu_context* ctx)
{
    uint64_t key = ctx->gpr[3];
    constexpr uint64_t kSurMixerKey = 0x8000CAFE02460300ULL;
    if (!key) {
        for (int i = 0; i < 2000 && !sys_event_find_queue_by_key(kSurMixerKey); i++)
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        if (sys_event_find_queue_by_key(kSurMixerKey)) key = kSurMixerKey;
    }
    ctx->gpr[3] = (uint32_t)cellAudioSetNotifyEventQueue(key);
}
extern "C" int avc_decoder_available(void);
extern "C" int (*g_ps3_fs_open_hidden)(const char*);
extern "C" int (*g_ps3_fs_open_redirect)(const char*, char*, size_t);
extern "C" int d3_traducao_abrir(const char*, char*, size_t);
extern "C" void (*g_ps3_fs_after_read)(const char*, uint64_t, uint8_t*, size_t);
extern "C" void d3_traducao_imagens(const char*, uint64_t, uint8_t*, size_t);
/* Video de abertura: sem decodificador H.264 (ou com D3_MOVIE_SKIP=1) o jogo ve o arquivo como ausente e segue
 * direto para o titulo, pelo caminho de erro dele mesmo. D3_MOVIE_SKIP=0 obriga a tentar. */
extern "C" void d3_opening_movie(void);
static int hidden_file(const char* path)
{
    static const bool skip = [] {
        const char* v = std::getenv("D3_MOVIE_SKIP");
        return v && *v ? std::strcmp(v, "0") != 0 : !avc_decoder_available();
    }();
    if (!std::strstr(path, "/Data/dis3_0")) return 0;
    if (!skip) { d3_opening_movie(); return 0; }
    std::printf("[d3] video de abertura pulado\n");
    return 1;
}
void d3_cheats_register();   /* d3_cheats.cpp */
void d3_trofeus_register();  /* d3_trofeus.cpp */
void d3_controle_register(); /* d3_controle.cpp */
static void ok(ppu_context* ctx) { ctx->gpr[3] = 0; }   /* sem sensor de movimento no PC */

extern "C" void ps3_load_prx_modules(void) {
    /* func_00012A90 grava "em andamento" depois do cellFsAioRead; o aviso (0x137E0) usa a mesma trava. */
    g_ps3_aio_read_async = 1;
    g_ps3_fs_open_hidden = hidden_file;
    g_ps3_fs_open_redirect = d3_traducao_abrir;
    g_ps3_fs_after_read = d3_traducao_imagens;
    ps3_hle_register_ctx(0x377E0CD9u, "cellAudioSetNotifyEventQueue", notify_queue);
    ps3_hle_register_ctx(0x78200559u, "cellPadInfoSensorMode", ok);
    ps3_hle_register_ctx(0xBE5BE3BAu, "cellPadSetSensorMode", ok);
    ps3_hle_register_ctx(0x3A33C1FDu, "_cellGcmFunc15", ok);

    d3_cheats_register();
    d3_trofeus_register();
    d3_controle_register();
    std::printf("[d3] sem PRX externo\n");
}
extern "C" int ps3_spu_poll_idle_graphics(int image_id)
{
    return image_id == 2;
}

/* FIOS serves foreground I/O; leave rendering and the audio chain interactive. */
extern "C" int ps3_ppu_thread_interactive(const char* name)
{
    const char* policy = std::getenv("PS3_D2_FIOS_QOS");
    bool fios = name && (!std::strncmp(name, "fios mediathread", 16) ||
                         !std::strncmp(name, "fios scheduler", 14));
    int interactive = !fios || (policy && !std::strcmp(policy, "interactive"));
    if (fios && std::getenv("PS3_MULTIWAIT_STATS"))
        std::fprintf(stderr, "[d2-qos] thread=\"%s\" role=%s\n", name,
                     interactive ? "interactive" : "default");
    return interactive;
}
