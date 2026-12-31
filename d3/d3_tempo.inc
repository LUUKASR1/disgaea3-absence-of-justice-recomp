/* Precise time on Windows (included into main.cpp).
 *
 * A normal wait of Windows ends up to a whole millisecond or two late. The game pauses itself to complete each sixtieth of a second, so every
 * frame came out a little long: 52 to 56 fps in a menu with 42 draws. Here the pauses use the high resolution timer, and what one pause
 * passes of its time is taken from the next, so that on average they last exactly what the game asked. */
typedef int64_t (*lv2_syscall_fn)(ppu_context* ctx);
extern "C" { extern struct D3Syscalls { lv2_syscall_fn handlers[1024]; } g_lv2_syscalls; void ppu_thread_note_block(uint64_t tid); }   /* lv2_syscall_table.h */
#ifndef CREATE_WAITABLE_TIMER_HIGH_RESOLUTION
#define CREATE_WAITABLE_TIMER_HIGH_RESOLUTION 0x00000002
#endif
static lv2_syscall_fn d3_usleep_before;
static int64_t d3_usleep(ppu_context* ctx)
{
    const uint64_t us = ctx->gpr[3];
    if (us < 1000u || us > 1000000u) return d3_usleep_before(ctx);      /* short ones are already exact, long ones do not matter */
    static thread_local HANDLE timer = CreateWaitableTimerExW(NULL, NULL, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS);
    static thread_local double owed = 0.0, last_end = 0.0;              /* microseconds */
    if (!timer) return d3_usleep_before(ctx);                           /* before Windows 10 1803 */
    ppu_thread_note_block(ctx->thread_id);
    const double t0 = d3_clock() * 1e6;
    if (t0 - last_end > 50000.0) owed = 0.0;                            /* another occasion, nothing to make up for */
    const double want = (double)us - (owed < us * 0.5 ? owed : us * 0.5);
    LARGE_INTEGER due; due.QuadPart = -(LONGLONG)(want * 10.0);
    if (!SetWaitableTimer(timer, &due, 0, NULL, NULL, FALSE)) return d3_usleep_before(ctx);
    WaitForSingleObject(timer, INFINITE);
    last_end = d3_clock() * 1e6;
    owed += (last_end - t0) - (double)us;
    if (owed < 0.0) owed = 0.0;
    if (owed > 1500.0) owed = 1500.0;                                   /* a computer that stopped for a moment is not a late timer */
    return 0;
}
static void d3_precise_time(void)
{
    /* Windows 11 slows the timers of a program it thinks is in the background; processors with efficiency cores move it to them. */
    typedef struct { ULONG Version, ControlMask, StateMask; } Throttling;
    typedef BOOL (WINAPI *SetInfo)(HANDLE, int, LPVOID, DWORD);
    if (const SetInfo set = (SetInfo)(void*)GetProcAddress(GetModuleHandleW(L"kernel32.dll"), "SetProcessInformation")) {
        Throttling t = {1, 1 | 4, 0};                                   /* execution speed, ignore timer resolution: both off */
        if (!set(GetCurrentProcess(), 4, &t, sizeof t)) { t.ControlMask = 1; set(GetCurrentProcess(), 4, &t, sizeof t); }
    }
    if (getenv("D3_TEMPO_ANTIGO")) return;                              /* to compare */
    d3_usleep_before = g_lv2_syscalls.handlers[141];
    g_lv2_syscalls.handlers[141] = d3_usleep;
}
