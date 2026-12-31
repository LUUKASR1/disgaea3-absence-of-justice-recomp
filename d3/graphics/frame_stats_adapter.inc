/* Disgaea 3: one line every 10 s with frame rate, longest frame and the high-water marks of the per-frame
 * buffers, so a dropped draw or a slow scene shows in the log. [TRAVADA] is one line per long frame, with the time of each task: what
 * is left over was spent by the game itself (reading the disc, a new map). */
extern double d3_time_wait, d3_time_fifo;      /* main.cpp */
extern unsigned d3_lost_game, d3_lost_screen;  /* refreshes without a new frame: the game was late / the picture was (adapt_pacing.py) */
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
    {
        static double wait0, fifo0, ip0; static u32 told;
        const double wait = d3_time_wait - wait0, fifo = d3_time_fifo - fifo0, ip = d3_ip_ms - ip0;
        if (last > 0.0 && now - last > 0.034 && now - last < 20.0 && told < 400u) {
            told++;
            fprintf(stderr, "[TRAVADA] %.0fms: espera=%.0f comandos=%.0f texturas=%.0f pack=%.0f shaders=%.0f placa=%.0f passes=%.0f draws=%u\n", (now - last) * 1000.0, wait * 1000.0, fifo * 1000.0,
                    d3_cost[D3_COST_TEX] * 1000.0, d3_cost[D3_COST_PACK] * 1000.0, d3_cost[D3_COST_PSO] * 1000.0, d3_cost[D3_COST_GPU] * 1000.0, ip, s_d3d.draw_count);
        }
        memset(d3_cost, 0, sizeof d3_cost); wait0 = d3_time_wait; fifo0 = d3_time_fifo; ip0 = d3_ip_ms;
        if (last > 0.0 && t0 > 0.0 && now - t0 >= 10.0) wait0 = fifo0 = ip0 = 0.0;      /* the totals start again below */
    }
    last = now;
    if (s_d3d.draw_count > md) md = s_d3d.draw_count;
    if (v > mv) mv = v;
    if (t0 <= 0.0) { t0 = now; return; }
    n++;
    if (now - t0 >= 10.0) {
        fprintf(stderr, "[FPS] %.1f fps worst=%.0fms draws=%u/%u verts=%u/%u dropped=%u saida=%.1f passes=%.1fms comandos=%.1fms espera=%.1fms\n", n / (now - t0),
                worst * 1000.0, md, (unsigned)MAX_DRAWS, mv, (unsigned)MAX_VERTICES, d3_dropped_draws,
                (double)(d3_ip_out - out0) / (now - t0), n ? d3_ip_ms / n : 0.0, n ? d3_time_fifo * 1000.0 / n : 0.0, n ? d3_time_wait * 1000.0 / n : 0.0);
        fprintf(stderr, "[FPS] perdidos: jogo=%u tela=%u | texturas por quadro=%u/%u sem vaga=%u | sprites por quadro: com imagem=%.1f recolorida=%.1f abrindo=%.1f sem=%.1f, %d imagens na placa\n", d3_lost_game, d3_lost_screen,
                d3_tex_most, (unsigned)VP_TEX_SLOTS, d3_tex_full, (double)s_d3_pack_log.hit / n, (double)s_d3_pack_log.tint / n, (double)s_d3_pack_log.wait / n, (double)s_d3_pack_log.none / n, s_d3_pack_n);
        d3_lost_game = d3_lost_screen = 0; d3_tex_most = d3_tex_full = 0; memset(&s_d3_pack_log, 0, sizeof s_d3_pack_log);
        d3_time_wait = d3_time_fifo = 0; out0 = d3_ip_out; d3_ip_ms = 0;
        t0 = now; n = md = mv = d3_dropped_draws = 0; worst = 0.0;
    }
}

