/* Aviso perdido no misturador de som (libmixer, ligada ao jogo).
 *
 * A principal numera cada bloco e avisa a thread do canal ("_sys_MixerChStripMain"). Quando um bloco pula (o PC engasgou alguns
 * milissegundos), a do canal responde "pronto" e so depois trava o mutex e dorme em sys_cond_wait, sem conferir se ja ha outro bloco.
 * No PS3 a prioridade fixa garante que ela durma antes do proximo aviso. No PC as duas correm ao mesmo tempo: o aviso chegava antes,
 * perdia-se, e as duas esperavam para sempre. A musica parava, e a cena seguinte, que espera o fim da musica, ficava em tela preta.
 * Aqui o aviso dado sem ninguem esperando fica guardado para a proxima espera. Uma volta a mais e inofensiva: a do canal confere o
 * numero do bloco e dorme de novo. */
#include <stdint.h>
#include <stdio.h>
#include "../../ps3recomp/runtime/syscalls/lv2_syscall_table.h"
#include "../../ps3recomp/runtime/syscalls/sys_cond.h"
extern uint32_t g_cond_id_addr[];
struct sys_cond_waiter { struct sys_cond_waiter* next; int signalled; };      /* as in sys_cond.c */

#define STRIP_COND 0x94u            /* the cond's place inside the channel strip object (r23 in its thread) */
static lv2_syscall_fn wait_original, signal_original;
static volatile uint32_t strip;     /* cond id, known from the thread's first wait on */
static int pending;
static unsigned saved;

static int64_t cond_wait(ppu_context* ctx)
{
    const uint32_t id = (uint32_t)ctx->gpr[3], obj = (uint32_t)ctx->gpr[23];
    if (!strip && id && id <= SYS_COND_MAX && obj && g_cond_id_addr[id] == obj + STRIP_COND) strip = id;
    if (!strip || id != strip || ctx->gpr[4]) return wait_original(ctx);
    int64_t r;
    do {                            /* short waits: a warning that slips in right before the wait is seen at most 10 ms later */
        if (__atomic_exchange_n(&pending, 0, __ATOMIC_ACQ_REL)) { ctx->gpr[4] = 0; return 0; }
        ctx->gpr[3] = id; ctx->gpr[4] = 10000;
        r = wait_original(ctx);
    } while ((int32_t)r == (int32_t)CELL_ETIMEDOUT);
    ctx->gpr[4] = 0;
    return r;
}
static int64_t cond_signal(ppu_context* ctx)
{
    const uint32_t id = (uint32_t)ctx->gpr[3];
    if (strip && id == strip) {
        sys_cond_info* c = &g_sys_conds[id - 1]; int someone = 0;
#ifdef _WIN32
        EnterCriticalSection(&c->signal_lock);
#else
        pthread_mutex_lock(&c->signal_lock);
#endif
        for (struct sys_cond_waiter* w = c->waiters; w && !someone; w = w->next) someone = !w->signalled;
#ifdef _WIN32
        LeaveCriticalSection(&c->signal_lock);
#else
        pthread_mutex_unlock(&c->signal_lock);
#endif
        if (!someone) {
            __atomic_store_n(&pending, 1, __ATOMIC_RELEASE);
            if (++saved == 1) fprintf(stderr, "[som] aviso do misturador guardado\n");
        }
    }
    return signal_original(ctx);
}
void d3_sound_install(void)
{
    static int done = 0;
    if (done || !g_lv2_syscalls.handlers[SYS_COND_WAIT] || !g_lv2_syscalls.handlers[SYS_COND_SIGNAL]) return;
    done = 1;
    wait_original = g_lv2_syscalls.handlers[SYS_COND_WAIT]; signal_original = g_lv2_syscalls.handlers[SYS_COND_SIGNAL];
    g_lv2_syscalls.handlers[SYS_COND_SIGNAL] = cond_signal;      /* signals pass through until the first wrapped wait */
    g_lv2_syscalls.handlers[SYS_COND_WAIT] = cond_wait;
}
