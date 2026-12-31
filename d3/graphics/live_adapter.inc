/* Trocar resolucao, formato da tela, upscaler e HDR com o jogo aberto (incluido no rsx_d3d12_backend.c adaptado).
 * O menu publica as escolhas nas variaveis de ambiente e pede a troca; ela acontece entre dois quadros, com a placa parada. */
static int d3_live_build(void)
{
    const u32 width = d2_graphics_render_width(), height = d2_graphics_render_height();
    DXGI_SWAP_CHAIN_DESC1 sc; HRESULT hr = s_d3d.swap_chain->lpVtbl->GetDesc1(s_d3d.swap_chain, &sc);
    if (SUCCEEDED(hr)) hr = s_d3d.swap_chain->lpVtbl->ResizeBuffers(s_d3d.swap_chain, FRAME_COUNT, d2_graphics_output_width(), d2_graphics_output_height(),
        d2_graphics_hdr_enabled() ? DXGI_FORMAT_R16G16B16A16_FLOAT : DXGI_FORMAT_R8G8B8A8_UNORM, sc.Flags);
    if (FAILED(hr)) { fprintf(stderr, "[d3d12] resize failed 0x%08lX\n", (unsigned long)hr); return -1; }
    if (d2_graphics_start(s_d3d.device, s_d3d.cmd_queue, s_d3d.swap_chain) != 0) return -1;
    D3D12_CPU_DESCRIPTOR_HANDLE rtv; s_d3d.rtv_heap->lpVtbl->GetCPUDescriptorHandleForHeapStart(s_d3d.rtv_heap, &rtv);
    for (u32 i = 0; i < FRAME_COUNT; i++, rtv.ptr += s_d3d.rtv_descriptor_size) {
        const int scene = d2_graphics_scene(i, (void**)&s_d3d.render_targets[i]); if (scene < 0) return -1;
        if (!scene && FAILED(s_d3d.swap_chain->lpVtbl->GetBuffer(s_d3d.swap_chain, i, &IID_ID3D12Resource, (void**)&s_d3d.render_targets[i]))) return -1;
        s_d3d.device->lpVtbl->CreateRenderTargetView(s_d3d.device, s_d3d.render_targets[i], NULL, rtv);
    }
    D3D12_RESOURCE_DESC dd; s_d3d.depth_buffer->lpVtbl->GetDesc(s_d3d.depth_buffer, &dd);
    const u64 dw = width > 2048 ? width : 2048; const u32 dh = height > 2048 ? height : 2048;
    if (dd.Width != dw || dd.Height != dh) {
        ID3D12Resource* depth = NULL; D3D12_HEAP_PROPERTIES hp = {0}; hp.Type = D3D12_HEAP_TYPE_DEFAULT; dd.Width = dw; dd.Height = dh;
        D3D12_CLEAR_VALUE cv = {0}; cv.Format = DXGI_FORMAT_D24_UNORM_S8_UINT; cv.DepthStencil.Depth = 1.0f;
        if (FAILED(s_d3d.device->lpVtbl->CreateCommittedResource(s_d3d.device, &hp, D3D12_HEAP_FLAG_NONE, &dd, D3D12_RESOURCE_STATE_DEPTH_WRITE, &cv,
                &IID_ID3D12Resource, (void**)&depth))) return -1;
        s_d3d.depth_buffer->lpVtbl->Release(s_d3d.depth_buffer); s_d3d.depth_buffer = depth;
        D3D12_DEPTH_STENCIL_VIEW_DESC vd = {0}; vd.Format = DXGI_FORMAT_D24_UNORM_S8_UINT; vd.ViewDimension = D3D12_DSV_DIMENSION_TEXTURE2D;
        D3D12_CPU_DESCRIPTOR_HANDLE dsv; s_d3d.dsv_heap->lpVtbl->GetCPUDescriptorHandleForHeapStart(s_d3d.dsv_heap, &dsv);
        s_d3d.device->lpVtbl->CreateDepthStencilView(s_d3d.device, depth, &vd, dsv);
    }
    s_d3d.width = width; s_d3d.height = height;
    return 0;
}
static void d3_live_release(void)
{
    for (u32 i = 0; i < FRAME_COUNT; i++) if (s_d3d.render_targets[i]) { s_d3d.render_targets[i]->lpVtbl->Release(s_d3d.render_targets[i]); s_d3d.render_targets[i] = NULL; }
    if (s_screen_copy) { s_screen_copy->lpVtbl->Release(s_screen_copy); s_screen_copy = NULL; }
    if (s_d3d.readback_buf) { s_d3d.readback_buf->lpVtbl->Release(s_d3d.readback_buf); s_d3d.readback_buf = NULL; }
    d2_graphics_release();
}
/* Between two frames. */
static void d3_live_apply(void)
{
    if (!d2_graphics_reconfigure_wanted()) return;
    d3_interp_settle();
    wait_for_gpu(); const u64 last = s_d3d.fence_values[s_d3d.frame_index];
    d3_live_release(); d2_graphics_reconfigure(0);
    if (d3_live_build() != 0) {
        fprintf(stderr, "[d3d12] could not change the picture settings; back to the previous ones\n");
        d3_live_release(); d2_graphics_reconfigure(1);
        if (d3_live_build() != 0) { s_d3d.window_closed = 1; return; }
    }
    for (u32 i = 0; i < FRAME_COUNT; i++) s_d3d.fence_values[i] = last;                 /* all of it has already run */
    s_d3d.frame_index = s_d3d.swap_chain->lpVtbl->GetCurrentBackBufferIndex(s_d3d.swap_chain); s_d3d.fence_values[s_d3d.frame_index] = last + 1;
    s_snap_n[0] = s_snap_n[1] = 0;
    fprintf(stderr, "[d3d12] picture settings changed: render %ux%u output %ux%u\n", s_d3d.width, s_d3d.height, d2_graphics_output_width(), d2_graphics_output_height());
}
