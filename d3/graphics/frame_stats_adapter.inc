/* Disgaea 3: one line every 10 s with frame rate, longest frame and the high-water marks of the per-frame
 * buffers, so a dropped draw or a slow scene shows in the log. */
static u32 d3_dropped_draws;
static void d3_frame_stats(void)
{
    static double t0, last; static u32 n, md, mv; static double worst;
    double now = perf_now();
    u32 v = s_d3d.vp_vb_offset / 256u;
    if (last > 0.0 && now - last > worst) worst = now - last;
    last = now;
    if (s_d3d.draw_count > md) md = s_d3d.draw_count;
    if (v > mv) mv = v;
    if (t0 <= 0.0) { t0 = now; return; }
    n++;
    if (now - t0 >= 10.0) {
        fprintf(stderr, "[FPS] %.1f fps worst=%.0fms draws=%u/%u verts=%u/%u dropped=%u\n", n / (now - t0),
                worst * 1000.0, md, (unsigned)MAX_DRAWS, mv, (unsigned)MAX_VERTICES, d3_dropped_draws);
        t0 = now; n = md = mv = d3_dropped_draws = 0; worst = 0.0;
    }
}

