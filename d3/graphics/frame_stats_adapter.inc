/* Disgaea 3: one line every 10 s with frame rate, longest frame and the high-water marks of the per-frame
 * buffers, so a dropped draw or a slow scene shows in the log. */
extern double d3_time_wait, d3_time_fifo;      /* main.cpp */
extern void d3_fps_tick(double now);           /* d3_fps.inc: the counter on the screen */
extern void d3_opening_tick(u32 draws);         /* d3_abertura.inc: the picture shown while the game opens */
static u32 d3_dropped_draws;
static void d3_frame_stats(void)
{
    static double t0, last; static u32 n, md, mv; static double worst; static unsigned long long out0;
    double now = perf_now();
    d3_fps_tick(now); d3_opening_tick(s_d3d.draw_count);
    u32 v = s_d3d.vp_vb_offset / 256u;
    if (last > 0.0 && now - last > worst) worst = now - last;
    last = now;
    if (s_d3d.draw_count > md) md = s_d3d.draw_count;
    if (v > mv) mv = v;
    if (t0 <= 0.0) { t0 = now; return; }
    n++;
    if (now - t0 >= 10.0) {
        fprintf(stderr, "[FPS] %.1f fps worst=%.0fms draws=%u/%u verts=%u/%u dropped=%u saida=%.1f passes=%.1fms comandos=%.1fms espera=%.1fms\n", n / (now - t0),
                worst * 1000.0, md, (unsigned)MAX_DRAWS, mv, (unsigned)MAX_VERTICES, d3_dropped_draws,
                (double)(d3_ip_out - out0) / (now - t0), n ? d3_ip_ms / n : 0.0, n ? d3_time_fifo * 1000.0 / n : 0.0, n ? d3_time_wait * 1000.0 / n : 0.0);
        d3_time_wait = d3_time_fifo = 0; out0 = d3_ip_out; d3_ip_ms = 0;
        t0 = now; n = md = mv = d3_dropped_draws = 0; worst = 0.0;
    }
}

