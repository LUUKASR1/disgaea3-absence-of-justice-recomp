"""Remove only the audited presentation gate in an isolated SDK build copy."""
from pathlib import Path
import hashlib
import re
import sys

EXPECTED = '0b975ccca098ec6ddee738618dfc83354ac5753de7c3478297deacaca58cd038'

def replace(text, old, new):
    if text.count(old) != 1:
        raise RuntimeError('GCM timing anchor changed: '+old[:80])
    return text.replace(old,new)

def generate(source, output):
    source=Path(source).resolve()
    data=source.read_bytes()
    if hashlib.sha256(data).hexdigest()!=EXPECTED:
        raise RuntimeError('Pinned GCM differs; original SDK preserved')
    text=data.decode()
    text=replace(text,'int cellGcm_take_flip_pending(void)', '''static int d2_gcm_unlimited(void)
{
    static int enabled=-1;
    if(enabled<0){
        const char* value=getenv("D2_GCM_UNLIMITED");
        enabled=value && strcmp(value,"1")==0;
        fprintf(stderr,"[D2GCM] unlimited-presentation=%d vblank-clock=60Hz\\n",enabled);
    }
    return enabled;
}

int cellGcm_take_flip_pending(void)''')
    text=replace(text,'''    if (s_flip_pending && !s_flip_queue[slot].waiting_fifo &&
        s_presented_flip_count == completed &&
        (s_flip_mode != CELL_GCM_DISPLAY_VSYNC ||
         (d2_gcm_immediate() && vblank > s_last_present_vblank) ||
         (vblank >= s_flip_queue[slot].earliest_vblank && vblank > s_last_present_vblank))) {''',
        '''    if (d2_flip_eligible(s_flip_pending,s_flip_queue[slot].waiting_fifo,
        s_presented_flip_count,completed,s_flip_mode==CELL_GCM_DISPLAY_VSYNC,
        vblank,s_flip_queue[slot].earliest_vblank,s_last_present_vblank,
        d2_gcm_immediate(),d2_gcm_unlimited())) {''')
    text=replace(text,'if(d2_ready_wake_enabled()) {','if(d2_ready_wake_enabled() || d2_gcm_unlimited()) {')
    text=replace(text,'''int d2_ready=d2_ready_wake_predicate(s_flip_pending,
            s_flip_queue[d2_slot].waiting_fifo,s_presented_flip_count,d2_completed,
            s_flip_mode==CELL_GCM_DISPLAY_VSYNC,gcm_vblank_at(gcm_vblank_elapsed_ns()),
            s_flip_queue[d2_slot].earliest_vblank,s_last_present_vblank,d2_gcm_immediate());''',
        '''int d2_ready=d2_flip_eligible(s_flip_pending,
            s_flip_queue[d2_slot].waiting_fifo,s_presented_flip_count,d2_completed,
            s_flip_mode==CELL_GCM_DISPLAY_VSYNC,gcm_vblank_at(gcm_vblank_elapsed_ns()),
            s_flip_queue[d2_slot].earliest_vblank,s_last_present_vblank,d2_gcm_immediate(),d2_gcm_unlimited());''')
    # Disgaea 3: game speed (F1). The console's 60 Hz clock runs faster; the host clock stays as it is.
    text=replace(text,'    return now >= epoch ? now - epoch : 0;\n','    return d2_game_clock(now >= epoch ? now - epoch : 0);\n')
    text=replace(text,'    return (unsigned)((gcm_vblank_remaining_ns() + 999999) / 1000000);','    return (unsigned)(((u64)((double)gcm_vblank_remaining_ns() / d2_game_speed()) + 999999) / 1000000);')
    text=replace(text,'static u64 gcm_vblank_elapsed_ns(void)\n','unsigned long long d2_game_clock(unsigned long long elapsed_ns);\ndouble d2_game_speed(void);\nstatic u64 gcm_vblank_elapsed_ns(void)\n')
    # Refreshes that passed without a new frame, by who was late: the game had not finished it, or it was waiting to be shown.
    text=replace(text,'        s_last_present_vblank = vblank;\n','''        if (s_last_present_vblank && vblank > s_last_present_vblank + 1 && vblank - s_last_present_vblank < 600) {
            const u64 asked = s_flip_queue[slot].earliest_vblank - 1, lost = vblank - s_last_present_vblank - 1;
            u64 game = asked > s_last_present_vblank + 1 ? asked - s_last_present_vblank - 1 : 0;
            if (game > lost) game = lost;
            d3_lost_game += (unsigned)game; d3_lost_screen += (unsigned)(lost - game);
        }
        s_last_present_vblank = vblank;
''')
    text=replace(text,'static u64 s_last_present_vblank;\n','static u64 s_last_present_vblank;\nunsigned d3_lost_game, d3_lost_screen;      /* frame_stats_adapter.inc */\n')
    # Disgaea 3: ~100 thousand command words per frame. Each one went through a dozen switches for diagnostics; an ordinary packet for the
    # 3D object skips them. The few methods the walker itself acts on (0x50, 0x1A8, 0x1800) keep the long way.
    text=replace(text,'''            for (u32 i = 0; i < count; i++) {
                u32 dea = s_host_enabled ? ea : gcm_io2ea(s_fifo_getoff + 4 + i * 4);
                if (!dea) break;
                const u32 data = gcm_command_read''','''            if (s_host_enabled && subch == 0 && !engine_only && d3_plain_packet(&s_state, method, count, type)) {} else
            for (u32 i = 0; i < count; i++) {
                u32 dea = s_host_enabled ? ea : gcm_io2ea(s_fifo_getoff + 4 + i * 4);
                if (!dea) break;
                const u32 data = gcm_command_read''')
    text=replace(text,'static void gcm_rsx_process_fifo_unlocked_d2_time_impl(void)\n{','''static int d3_plain_packet(rsx_state* state, u32 method, u32 count, u32 type)
{
    static int plain = -1;
    if (plain < 0) {
        static const char* const off[] = {"D3_LENTO", "GCM_SUBCH7", "GCM_OBJDBG", "GCM_SUBCH_GATE", "GCM_VAL_WATCH", "RSX_LIVE_FEED_DBG"};
        plain = !rsx_live_draw_enabled() && !rsx_draw_engine_enabled();
        for (int i = 0; i < 6; i++) if (getenv(off[i])) plain = 0;
    }
    if (!plain || s_host_packet->size < 4u + count * 4u) return 0;
    const u32 step = type == 0 ? 4u : 0u, last = method + step * (count ? count - 1u : 0u);
    if ((method <= 0x50u && last >= 0x50u) || (method <= 0x1A8u && last >= 0x1A8u) || (method <= 0x1800u && last >= 0x1800u)) return 0;
    const u8* p = (const u8*)(s_host_packet + 1) + 4;
    for (u32 i = 0; i < count; i++, method += step, p += 4) { u32 raw; memcpy(&raw, p, 4); rsx_process_method(state, method, ps3_bswap32(raw)); }
    return 1;
}

static void gcm_rsx_process_fifo_unlocked_d2_time_impl(void)
{''')
    # Disgaea 3: every frame the game copies the whole display buffer into a texture. Nothing draws into guest memory here, so the source is
    # empty; it went through a fresh 3.7 MB block each time.
    text=replace(text,'    u8* copy = (u8*)malloc((size_t)total);\n    if (!copy) return;\n',"""    if (in_stride == 1 && out_stride == 1 && s_nv0039.count == 1) {
        const u8* from = vm_base + nv0039_address(s_nv0039.src_dma, s_nv0039.src_offset, in_bytes);
        u8* to = vm_base + nv0039_address(s_nv0039.dst_dma, s_nv0039.dst_offset, out_bytes);
        if (total > (1u << 20) && s_nv0039.src_dma == 0xFEED0000u && cellGcmOffsetIsDisplay(s_nv0039.src_offset)) {
            u64 any = 0, w; for (u64 i = 0; i + 8 <= total; i += 504) { memcpy(&w, from + i, 8); any |= w; memcpy(&w, to + i, 8); any |= w; }
            if (!any) return;
        }
        memmove(to, from, (size_t)total); return;
    }
    u8* copy = (u8*)malloc((size_t)total);
    if (!copy) return;
""")
    text=replace(text,'static void nv0039_copy(void)\n{','int cellGcmOffsetIsDisplay(u32 offset);\nstatic void nv0039_copy(void)\n{')
    # Disgaea 3, Windows: the wait for the next vblank was rounded up to whole milliseconds and then to the scheduler's tick, so the game got its
    # flip up to 2 ms late and some 60 Hz frames took two vblanks. The exact wait the SDK already had for POSIX, on a high resolution timer.
    text=replace(text,'''#ifndef _WIN32
    /* The POSIX waitable timer has a nanosecond deadline.''','''    /* The waitable timer has an exact deadline.''')
    text=replace(text,'''    if (!timer) timer = CreateWaitableTimerA(NULL, FALSE, NULL);
    u64 remaining = gcm_vblank_remaining_ns();''','''    if (!timer) timer = d3_exact_timer();
    u64 remaining = (u64)((double)gcm_vblank_remaining_ns() / d2_game_speed());''')
    text=replace(text,'''            WaitForMultipleObjects(2, events, FALSE, ms);
            return;
        }
    }
#endif
''','''            WaitForMultipleObjects(2, events, FALSE, ms);
            return;
        }
    }
''')
    # The PUT watcher sleeps on a notification under POSIX; on Windows it only yielded, and kept a whole core busy. It is the fallback for
    # stores that do not notify: it stays alert for a moment after each submission and then looks every half millisecond.
    text=replace(text,'static DWORD WINAPI gcm_put_watch(LPVOID unused)\n{','''static HANDLE d3_exact_timer(void)
{
#ifdef _WIN32
    HANDLE timer = getenv("D3_TEMPO_ANTIGO") ? NULL : CreateWaitableTimerExW(NULL, NULL, 2 /* CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, Windows 10 1803 */, TIMER_ALL_ACCESS);
    if (timer) return timer;
#endif
    return CreateWaitableTimerA(NULL, FALSE, NULL);
}
#ifdef _WIN32
static void d3_watch_rest(int active)
{
    static HANDLE timer; static u64 alert;            /* one watcher thread */
    const u64 now = get_timestamp_ns();
    if (active) alert = now + 200000u;
    if (!timer) timer = d3_exact_timer();
    LARGE_INTEGER due; due.QuadPart = -5000;
    if (now < alert || !timer || !SetWaitableTimer(timer, &due, 0, NULL, NULL, FALSE)) { SwitchToThread(); return; }
    WaitForSingleObject(timer, 2);
}
#endif
static DWORD WINAPI gcm_put_watch(LPVOID unused)
{''')
    text=replace(text,'''        if (put != last_put) {
            last_put = put;
            cellGcm_fifo_kick();
        }
        u32 wait_ea''','''        const int d3_active = put != last_put;
        if (put != last_put) {
            last_put = put;
            cellGcm_fifo_kick();
        }
        u32 wait_ea''')
    text=replace(text,'''        if (ps3_poll_enabled) {
            /* Label''','''#ifdef _WIN32
        d3_watch_rest(d3_active); continue;
#endif
        if (ps3_poll_enabled) {
            /* Label''')
    def include(match):
        path=source.parent/match[1]
        return '#include "'+path.resolve().as_posix()+'"' if path.is_file() else match[0]
    text=re.sub(r'#\s*include\s*"([^"\n]+)"',include,text)
    output=Path(output);output.parent.mkdir(parents=True,exist_ok=True)
    output.write_text('#include "flip_policy.h"\n'+text,encoding='utf-8',newline='\n')

if __name__=='__main__':
    generate(sys.argv[1],sys.argv[2])
