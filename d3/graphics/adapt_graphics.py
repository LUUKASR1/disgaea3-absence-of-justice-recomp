"""Adapt the audited Windows SDK renderer in a build copy; preserve the SDK lock."""
from pathlib import Path
import hashlib
import re
import sys

EXPECTED = 'd0bfb342cbd6f7e6d15ab5f7a10c6729620908d83818f83ca2bd9c28792f6531'


def replace(text, old, new):
    if text.count(old) != 1: raise RuntimeError('Renderer anchor changed: ' + old[:70])
    return text.replace(old, new)


def generate(source, output):
    source = Path(source).resolve(); data = source.read_bytes()
    if hashlib.sha256(data).hexdigest() != EXPECTED: raise RuntimeError('Pinned renderer differs; SDK preserved')
    text = data.decode()
    # Persistent shader/pipeline cache: the guest pixel/vertex shaders and PSOs are built on the render thread the first time a
    # scene needs them, which is what the user saw as 100-700 ms hitches. Later runs read them back from D2_SHADER_CACHE_DIR.
    text = replace(text, '    HRESULT hr = D3DCompile(hlsl, strlen(hlsl), "guest_fp", NULL, NULL,\n                            "main", "ps_5_0", 0, 0, &pb, &e);',
        '    HRESULT hr = d2_cached_compile(hlsl, strlen(hlsl), "guest_fp", "ps_5_0", (void**)&pb, (void**)&e);')
    text = replace(text, '    HRESULT hr = D3DCompile(hlsl, strlen(hlsl), "guest_vp2", NULL, NULL,\n                            "main", "vs_5_0", 0, 0, &vb, &e);',
        '    HRESULT hr = d2_cached_compile(hlsl, strlen(hlsl), "guest_vp2", "vs_5_0", (void**)&vb, (void**)&e);')
    text = replace(text, '    ID3D12PipelineState* pso = NULL;\n    hr = s_d3d.device->lpVtbl->CreateGraphicsPipelineState(\n        s_d3d.device, &pd, &IID_ID3D12PipelineState, (void**)&pso);\n    pb->lpVtbl->Release(pb);',
        '    ID3D12PipelineState* pso = NULL;\n    hr = d2_create_pso_cached(s_d3d.device, &pd, (void**)&pso);\n    pb->lpVtbl->Release(pb);')
    text = replace(text, '    s_d3d.width = width;\n    s_d3d.height = height;',
        '    if (d2_graphics_configure(width, height) != 0) return -1;\n'
        '    width = d2_graphics_render_width(); height = d2_graphics_render_height();\n'
        '    s_d3d.width = width;\n    s_d3d.height = height;')
    text = replace(text, 's_d3d.hwnd = create_window(width, height, title);',
        's_d3d.hwnd = create_window(d2_graphics_output_width(), d2_graphics_output_height(), title);')
    text = replace(text, '    sc_desc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;',
        '    sc_desc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;\n'
        '    sc_desc.Flags |= d2_display_swap_flags(factory);')
    text = replace(text, 's_d3d.hwnd = create_window(d2_graphics_output_width(), d2_graphics_output_height(), title);',
        's_d3d.hwnd = create_window(d2_graphics_output_width(), d2_graphics_output_height(), title);\n'
        '    d2_display_start(s_d3d.hwnd);')
    text = replace(text, '    sc_desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;',
        '    sc_desc.Format = d2_graphics_hdr_enabled() ? DXGI_FORMAT_R16G16B16A16_FLOAT : DXGI_FORMAT_R8G8B8A8_UNORM;')
    text = replace(text, '    if (FAILED(hr)) {\n        printf("[D3D12] ERROR: CreateSwapChainForHwnd failed',
        '    if (FAILED(hr) && d2_graphics_hdr_enabled()) {\n'
        '        printf("[D3D12] HDR swap chain failed (0x%08lX); retrying as SDR\\n", hr);\n'
        '        d2_graphics_hdr_disable();\n'
        '        sc_desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;\n'
        '        hr = factory->lpVtbl->CreateSwapChainForHwnd(\n'
        '            factory, (IUnknown*)s_d3d.cmd_queue, s_d3d.hwnd, &sc_desc, NULL, NULL, &swap_chain1);\n'
        '    }\n'
        '    if (FAILED(hr)) {\n        printf("[D3D12] ERROR: CreateSwapChainForHwnd failed')
    text = replace(text, '    sc_desc.Width = width;', '    sc_desc.Width = d2_graphics_output_width();')
    text = replace(text, '    sc_desc.Height = height;', '    sc_desc.Height = d2_graphics_output_height();')
    text = replace(text, '    /* Create RTV descriptor heap */',
        '    if (d2_graphics_start(s_d3d.device, s_d3d.cmd_queue, s_d3d.swap_chain) != 0) return -1;\n'
        '    /* Create RTV descriptor heap */')
    old = '''        hr = s_d3d.swap_chain->lpVtbl->GetBuffer(
            s_d3d.swap_chain, i, &IID_ID3D12Resource, (void**)&s_d3d.render_targets[i]);'''
    text = replace(text, old, '''        int graphics_scene = d2_graphics_scene(i, (void**)&s_d3d.render_targets[i]);
        if (graphics_scene < 0) return -1;
        hr = S_OK;
        if (!graphics_scene) hr = s_d3d.swap_chain->lpVtbl->GetBuffer(
            s_d3d.swap_chain, i, &IID_ID3D12Resource, (void**)&s_d3d.render_targets[i]);''')
    text = replace(text, 'depth_desc.Width              = 2048;',
        'depth_desc.Width              = width > 2048 ? width : 2048;')
    text = replace(text, 'depth_desc.Height             = 2048;',
        'depth_desc.Height             = height > 2048 ? height : 2048;')
    text = replace(text, 'depth_desc.Format             = DXGI_FORMAT_D24_UNORM_S8_UINT;',
        'depth_desc.Format             = d2_posthud_enabled()?DXGI_FORMAT_R24G8_TYPELESS:DXGI_FORMAT_D24_UNORM_S8_UINT;')
    # Classify original guest surfaces using guest dimensions, not host raster sizes.
    for old,new in [
        ('st->surface_clip_w == s_d3d.width && st->surface_clip_h == s_d3d.height',
         'st->surface_clip_w == d2_graphics_guest_width() && st->surface_clip_h == d2_graphics_guest_height()'),
        ('dr->tex[_u].w == s_d3d.width','dr->tex[_u].w == d2_graphics_guest_width()'),
        ('dr->tex[_u].h == s_d3d.height','dr->tex[_u].h == d2_graphics_guest_height()'),
        ('dr->vp_w < s_d3d.width','dr->vp_w < d2_graphics_guest_width()'),
        ('dr->vp_w == s_d3d.width','dr->vp_w == d2_graphics_guest_width()')]:
        if old not in text: raise RuntimeError('Guest surface classification changed')
        text = text.replace(old,new)
    text = replace(text, '''                    if (dr->vp_w >= 2 && dr->vp_h >= 2 &&
                        (float)(dr->vp_x + dr->vp_w) <= tw + 0.5f &&
                        (float)(dr->vp_y + dr->vp_h) <= th + 0.5f) {
                        dvp.TopLeftX = (float)dr->vp_x;
                        dvp.TopLeftY = (float)dr->vp_y;
                        dvp.Width    = (float)dr->vp_w;
                        dvp.Height   = (float)dr->vp_h;
                    }''', '''                    float gw = cur_rt >= 0 ? tw : (float)d2_graphics_guest_width();
                    float gh = cur_rt >= 0 ? th : (float)d2_graphics_guest_height();
                    if (dr->vp_w >= 2 && dr->vp_h >= 2 &&
                        (float)(dr->vp_x + dr->vp_w) <= gw + 0.5f &&
                        (float)(dr->vp_y + dr->vp_h) <= gh + 0.5f) {
                        dvp.TopLeftX = (float)dr->vp_x * tw / gw;
                        dvp.TopLeftY = (float)dr->vp_y * th / gh;
                        dvp.Width    = (float)dr->vp_w * tw / gw;
                        dvp.Height   = (float)dr->vp_h * th / gh;
                    }''')
    text = replace(text, '        s_d3d.swap_chain->lpVtbl->Present(s_d3d.swap_chain, (UINT)d2_interval, 0);',
        '        if (d2_graphics_present(fi, d2_post_snapshotted?d2_posthud_scene(fi):s_d3d.render_targets[fi]) != 0 ||\n'
        '            (d2_post_snapshotted && d2_posthud_present(fi,d2_hud_start,s_dbg_last_draws)!=0)) {\n'
        '            s_d3d.window_closed = 1; return;\n        }\n'
        '        if(d2_capture_requested)d2_capture_output(fi,s_dbg_last_draws,d2_capture_index,d2_post_snapshotted,d2_post_reason);\n'
        '        if(d2_posthud_enabled()){static const char* previous=NULL;\n'
        '            const char* reason=d2_post_snapshotted?"separate":d2_post_reason;\n'
        '            if(!previous || strcmp(previous,reason)!=0){previous=reason;\n'
        '                fprintf(stderr,"[D2POSTHUD] presentation=%s reason=%s\\n",d2_post_snapshotted?"HUD-after-upscale":"fallback",reason);}}\n'
        '        if(d2_display_present(s_d3d.swap_chain,(UINT)d2_interval)!=0){s_d3d.window_closed=1;return;}')
    text = replace(text, '    /* Release D3D12 resources */',
        '    d2_posthud_shutdown();\n    d2_hud_shutdown();\n    d2_draw_release();\n    d2_draw_capture_close();\n    d2_capture_shutdown();\n    d2_graphics_shutdown();\n    /* Release D3D12 resources */')
    text = replace(text, '    u32 d2_diag_valid;',
        '    ID3D12PipelineState* d2_hud_pso;\n    u32 d2_capture_vs_hash;\n    u32 d2_diag_valid;')
    text = replace(text, '        r->d2_diag_valid = enabled ? 1u : 0u;',
        '        r->d2_capture_vs_hash = (enabled || d2_posthud_enabled()) && vs_idx >= 0 && vs_idx < s_d3d.vp_vs_n\n'
        '            ? s_d3d.vp_vs[vs_idx].hash : 0;\n'
        '        r->d2_diag_valid = enabled ? 1u : 0u;')
    # Existing readbacks execute only upon request and restore each resource state.
    # Convert capture-only paths to UTF-8-aware Win32 IO; preserve ordinary SDK IO.
    start = text.index('static void cap_write_bmp(')
    end = text.index('/* Decompile the captured RSX vertex program', start)
    capture = text[start:end].replace('fopen(', 'd2_capture_fopen(')
    capture = replace(capture, 'const char* base = getenv("RSX_CAP_DIR");',
        'const char* base = d2_capture_directory();')
    capture = capture.replace('CreateDirectoryA(base, NULL);', 'd2_capture_mkdir(base);')
    capture = capture.replace('CreateDirectoryA(dir, NULL);', 'd2_capture_mkdir(dir);')
    capture = replace(capture, '                if(r->is_vp) {',
        '                if(r->is_vp) {\n'
        '                    fprintf(mf,"      SHADER vs-record-hash=%08X fp-address=%08X\\n",\n'
        '                        r->d2_capture_vs_hash,r->fp_addr);')
    capture = capture.replace('+ d) * VP_CB_STRIDE', '+ r->cb_slot) * VP_CB_STRIDE')
    text = text[:start] + capture + text[end:]
    text = replace(text, 'static void render_frame(void)\n{',
        '#include "hud_adapter.inc"\n#include "outline_adapter.inc"\n#include "temporal_adapter.inc"\n\nstatic void render_frame(void)\n{')
    text = replace(text, '                s_d3d.cmd_list->lpVtbl->SetPipelineState(s_d3d.cmd_list,\n                                                         dpso ? dpso : vpso);',
        '                s_d3d.cmd_list->lpVtbl->SetPipelineState(s_d3d.cmd_list,\n                                                         dpso ? dpso : vpso);\n                d2_alpha_record_pso(d,dpso);')
    text = replace(text, '    off = _off0; mapped = _map0;\n    t->up->lpVtbl->Unmap(t->up, 0, NULL);',
        '    if (!cube) d2_texture_dump(vm_base + off, tl.face_bytes, w, h, fmt & 0xFFu, (int)tl.fmt, mapped, pitch);\n'
        '    off = _off0; mapped = _map0;\n    t->up->lpVtbl->Unmap(t->up, 0, NULL);')
    text = replace(text, 'static int vp_upload_tex_slot(u32 off, u32 w, u32 h, u32 fmt, int cube, u32 mips, u32 src_pitch)\n{',
        'static int vp_upload_tex_slot_orig(u32 off, u32 w, u32 h, u32 fmt, int cube, u32 mips, u32 src_pitch)\n{')
    text = replace(text, '    int used;           /* referenced this frame */\n} VPTexSlot;',
        '    int used;           /* referenced this frame */\n'
        '    ID3D12Resource *d2_rep, *d2_rep_up, *d2_orig; /* texture pack replacement (see texture_replace_adapter.inc) */\n'
        '    u32 d2_key, d2_w, d2_h, d2_fmt, d2_csum; int d2_valid, d2_swapped, d2_rgba;\n'
        '    uint64_t d3_tag, d3_raw; u32 d3_raw_csum, d3_raw_key, d3_seen; int d3_raw_ok;  /* hash of the contents, last frame that used it (texture_replace_adapter.inc) */\n'
        '} VPTexSlot;')
    text = replace(text, '/* ---------------------------------------------------------------------------\n * Render-to-texture: offscreen RT pool.',
        '#include "texture_replace_adapter.inc"\n#include "sprite_pack_adapter.inc"\n/* ---------------------------------------------------------------------------\n * Render-to-texture: offscreen RT pool.')
    text = replace(text, '                        DXGI_FORMAT sf =\n                            (_bf == 0x85',
        '                        DXGI_FORMAT sf = s_d3d.vp_tex[ts].d2_swapped ? DXGI_FORMAT_R8G8B8A8_UNORM :\n                            (_bf == 0x85')
    text = replace(text, '                s_d3d.cmd_list->lpVtbl->DrawInstanced(s_d3d.cmd_list,\n                    dr->vertex_count, 1, dr->vb_byte_offset / 256, 0);\n                /* VP_SUBMIT',
        '                if (d2_graphics_outline_level() > 0 && dpso && d2_outline_is_character(dr, d)) {\n'
        '                    ID3D12PipelineState* opso = d2_outline_pso(dr);\n'
        '                    if (opso) {\n'
        '                        static const int ooff[8][2] = {{-1,0},{1,0},{0,-1},{0,1},{-1,-1},{1,-1},{-1,1},{1,1}};\n'
        '                        int opx = d2_graphics_outline_level() * (dvp_h >= 1000.0f ? (int)(dvp_h / 720.0f + 0.5f) : 1);\n'
        '                        if (opx < 1) opx = 1;\n'
        '                        s_d3d.cmd_list->lpVtbl->SetPipelineState(s_d3d.cmd_list, opso);\n'
        '                        for (int _o = 0; _o < 8; _o++) {\n'
        '                            D3D12_VIEWPORT ovp = {dvp_x + (float)(ooff[_o][0] * opx), dvp_y + (float)(ooff[_o][1] * opx), dvp_w, dvp_h, 0.0f, 1.0f};\n'
        '                            s_d3d.cmd_list->lpVtbl->RSSetViewports(s_d3d.cmd_list, 1, &ovp);\n'
        '                            s_d3d.cmd_list->lpVtbl->DrawInstanced(s_d3d.cmd_list, dr->vertex_count, 1, dr->vb_byte_offset / 256, 0);\n'
        '                        }\n'
        '                        D3D12_VIEWPORT rvp = {dvp_x, dvp_y, dvp_w, dvp_h, 0.0f, 1.0f};\n'
        '                        s_d3d.cmd_list->lpVtbl->RSSetViewports(s_d3d.cmd_list, 1, &rvp);\n'
        '                        s_d3d.cmd_list->lpVtbl->SetPipelineState(s_d3d.cmd_list, dpso);\n'
        '                    }\n'
        '                }\n'
        '                s_d3d.cmd_list->lpVtbl->DrawInstanced(s_d3d.cmd_list,\n                    dr->vertex_count, 1, dr->vb_byte_offset / 256, 0);\n                /* VP_SUBMIT')
    text = replace(text, '    wait_for_gpu();\n\n    /* Compile the real vertex program once',
        '    wait_for_gpu();\n    d2_posthud_frame(fi);\n\n    /* Compile the real vertex program once')
    text = replace(text, '    /* Transition render target to RENDER_TARGET state */',
        '    u32 d2_capture_index=0,d2_hud_start=s_d3d.draw_count;\n'
        '    int d2_hud_snapshotted=0;\n'
        '    int d2_post_ready=0,d2_post_snapshotted=0;\n'
        '    const char* d2_post_reason=d2_posthud_enabled()?"not-evaluated":"option-disabled";\n'
        '    int d2_capture_requested=s_present_this_frame && s_d3d.draw_count>0 &&\n'
        '        d2_temporal_request(&d2_capture_index,s_d3d.hwnd);\n'
        '    if(d2_capture_requested || (d2_posthud_enabled() && s_present_this_frame)) {\n'
        '        for(u32 d=0;d<s_d3d.draw_count && d<MAX_DRAWS;d++) s_d3d.draws[d].d2_hud_pso=NULL;\n'
        '        d2_hud_start=d2_hud_find_boundary(s_d3d.draw_count);\n'
        '        if(d2_capture_requested && d2_hud_start<s_d3d.draw_count &&\n'
        '           d2_hud_prepare(s_d3d.device,s_d3d.cmd_queue,s_d3d.render_targets[fi],s_d3d.depth_buffer)!=0)\n'
        '            {d2_hud_start=s_d3d.draw_count;d2_hud_boundary_reason="capture-prepare-failed";}\n'
        '        if(d2_posthud_enabled() && d2_posthud_supported(d2_hud_start,s_d3d.draw_count,&d2_post_reason)){\n'
        '            if(d2_posthud_prepare(s_d3d.device,s_d3d.cmd_queue,s_d3d.render_targets[fi],s_d3d.depth_buffer,d2_graphics_output(fi))==0){\n'
        '                d2_post_ready=1;d2_post_reason="snapshot-not-reached";\n'
        '            }else d2_post_reason="resource-prepare-failed";\n'
        '        }\n'
        '    }\n    d2_scenery_prepare();\n    d2_depth_timeline_prepare();\n\n    /* Transition render target to RENDER_TARGET state */')
    text = replace(text, '''            for (u32 d = 0; d < s_d3d.draw_count && d < MAX_DRAWS; d++) {
                const D3D12DrawRecord* dr = &s_d3d.draws[d];
                if (!dr->is_vp) continue;''', '''            for (u32 d = 0; d < s_d3d.draw_count && d < MAX_DRAWS; d++) {
                const D3D12DrawRecord* dr = &s_d3d.draws[d];
                d2_depth_timeline_before_draw(d);
                if(d2_capture_requested && d==d2_hud_start)
                    d2_hud_snapshotted=d2_hud_snapshot(s_d3d.cmd_list,s_d3d.render_targets[fi],s_d3d.depth_buffer)==0;
                if(d2_post_ready && d==d2_hud_start){
                    d2_post_snapshotted=d2_posthud_snapshot(fi,s_d3d.cmd_list,s_d3d.render_targets[fi],s_d3d.depth_buffer)==0;
                    d2_post_reason=d2_post_snapshotted?"separate":"snapshot-failed";
                }
                if (!dr->is_vp) continue;''')
    text = replace(text, '''                s_d3d.cmd_list->lpVtbl->DrawInstanced(s_d3d.cmd_list,
                    dr->vertex_count, 1, dr->vb_byte_offset / 256, 0);''',
        '''                if(d2_capture_requested && d>=d2_hud_start) {
                    s_d3d.draws[d].d2_hud_pso=dpso?dpso:vpso;
                    s_d3d.draws[d].d2_hud_pso->lpVtbl->AddRef(s_d3d.draws[d].d2_hud_pso);
                }
                if(d2_post_ready && d>=d2_hud_start)d2_posthud_keep(fi,d-d2_hud_start,dpso?dpso:vpso);
                s_d3d.cmd_list->lpVtbl->DrawInstanced(s_d3d.cmd_list,
                    dr->vertex_count, 1, dr->vb_byte_offset / 256, 0);
                d2_depth_timeline_after_draw(d);''')
    text = replace(text, '    /* Close and execute */',
        '    d2_depth_timeline_end_commands();\n    /* Close and execute */')
    text = replace(text, '''        u32 index;
        if(s_present_this_frame && s_dbg_last_draws>0 && d2_capture_f8_next(&index))
            rsx_capture_frame(fi,s_dbg_last_draws,index);''',
        '''        if(s_present_this_frame) {
            d2_temporal_observe(s_dbg_last_draws,d2_hud_start);
            d2_temporal_reference(fi);
        }
        if(d2_capture_requested) {
            rsx_capture_frame(fi,s_dbg_last_draws,d2_capture_index);
            d2_temporal_dump(d2_capture_index);
            d2_hud_dump(fi,s_dbg_last_draws,d2_hud_start,d2_capture_index,d2_hud_snapshotted);
        }''')
    text = replace(text, '    s_d3d.device->lpVtbl->CreateShaderResourceView(s_d3d.device, res, &sv, h);',
        '    s_d3d.device->lpVtbl->CreateShaderResourceView(s_d3d.device, res, &sv, h);\n    d2_draw_srv(heap_slot,res,&sv);')
    text = replace(text, '    pb->lpVtbl->Release(pb);\n    if (FAILED(hr)) {',
        '    if(SUCCEEDED(hr) && pso)d2_draw_pipeline(pso,&pd,hlsl);\n    pb->lpVtbl->Release(pb);\n    if (FAILED(hr)) {')
    text = replace(text, '    int slot;\n    if (s_d3d.vp_vs_n < VP_VS_CACHE)',
        '    d2_draw_vertex_source(vb->lpVtbl->GetBufferPointer(vb),vb->lpVtbl->GetBufferSize(vb),hlsl);\n    int slot;\n    if (s_d3d.vp_vs_n < VP_VS_CACHE)')
    text = text.replace('    d2_posthud_frame(fi);', '    d2_posthud_frame(fi);\n    d2_draw_frame_begin();\n    d2_draw_release();')
    text = text.replace('#include "temporal_adapter.inc"', '#include "temporal_adapter.inc"\n#include "draw_capture_adapter.inc"')
    text = text.replace('                d2_alpha_record_pso(d,dpso);',
        '                d2_alpha_record_pso(d,dpso);\n                if(d2_capture_requested)d2_draw_keep(d,dpso);')
    text = text.replace('            rsx_capture_frame(fi,s_dbg_last_draws,d2_capture_index);',
        '            if(d2_draw_capture_enabled()){d2_draw_dump(d2_capture_index,s_dbg_last_draws);}else{\n            rsx_capture_frame(fi,s_dbg_last_draws,d2_capture_index);')
    text = text.replace('            d2_hud_dump(fi,s_dbg_last_draws,d2_hud_start,d2_capture_index,d2_hud_snapshotted);',
        '            d2_hud_dump(fi,s_dbg_last_draws,d2_hud_start,d2_capture_index,d2_hud_snapshotted);}')
    text = text.replace('d2_capture_requested && d2_hud_start<', 'd2_capture_requested && !d2_draw_capture_enabled() && d2_hud_start<')
    # Export only the final, successfully compiled HLSL, on cache misses.
    # Prefix capture.h already declares this opt-in observer for the C backend.
    text = replace(text, '    int slot;\n    if (s_d3d.vp_vs_n < VP_VS_CACHE)',
        '    if(d2_capture_shader_enabled()) d2_capture_shader_program("vp",hlsl,strlen(hlsl),vuc,16u*rsx_vp_program_size_instrs(vuc,vlen),vstart/16u,0,0);\n    int slot;\n    if (s_d3d.vp_vs_n < VP_VS_CACHE)')
    text = replace(text, '    if (e) e->lpVtbl->Release(e);\n\n    D3D12_INPUT_ELEMENT_DESC il[16];',
        '    if (e) e->lpVtbl->Release(e);\n    if(d2_capture_shader_enabled()) d2_capture_shader_program("fp",hlsl,strlen(hlsl),vm_base+off,rsx_fp_program_size(vm_base+off,4096),0,RSX_FP_CTRL_AUTO,cube_mask);\n\n    D3D12_INPUT_ELEMENT_DESC il[16];')
    # Disgaea 3: sample with the filter and wrap mode the game programs. Fixed samplers read a 256x1 palette with linear+wrap,
    # which blends entry 0 (transparent) with entry 255 and draws a box around sprites and icons.
    text = replace(text, 'static double perf_now(void)\n{', 'static void d3_guest_samplers(D3D12_STATIC_SAMPLER_DESC* samp);\nstatic double perf_now(void)\n{')
    text = replace(text, 'D3D12_STATIC_SAMPLER_DESC samp[4] = {0};', 'D3D12_STATIC_SAMPLER_DESC samp[16] = {0};')
    text = replace(text, 'rd.NumStaticSamplers = 4; rd.pStaticSamplers = samp;',
        'd3_guest_samplers(samp);\n        rd.NumStaticSamplers = 16; rd.pStaticSamplers = samp;')
    text = replace(text, 'RSX_FP_CTRL_AUTO, cube_mask, hlsl, sizeof(hlsl), &d2_nconst);', 'RSX_FP_CTRL_AUTO, cube_mask & 0xFu, hlsl, sizeof(hlsl), &d2_nconst);')
    text = replace(text, '    if (cube_mask) {\n', '    if (cube_mask & 0xFu) {\n')
    text = replace(text, 'uhash,d2_nconst,cube_mask);\n', 'uhash,d2_nconst,cube_mask);\n        d3_apply_samplers(hlsl,sizeof hlsl,cube_mask);\n')
    # Disgaea 3: notice every change of a sheet or palette, and never keep one copied while the game was writing it (texture_watch.h).
    text = replace(text, 'static u32 tex_csum(const u8* base, u32 nbytes)\n{', '#include "texture_watch.h"\nstatic int d3_slow(void);\nstatic u32 tex_csum(const u8* base, u32 nbytes)\n{')
    text = replace(text, '    #define TEX_CSUM(base, nbytes) tex_csum((base), (nbytes))\n',
        '    #define TEX_CSUM(base, nbytes) (d3_slow() ? tex_csum((base), (nbytes)) : d3_tex_sum((base), (nbytes), basef == 0x81))\n')
    text = replace(text, '    int swz = tl.swizzled;\n', '    int swz = tl.swizzled;\n    const u32 d3_sum = TEX_CSUM(vm_base + off, tl.face_bytes);      /* before the copy */\n')
    text = replace(text, '    { u32 nb = tl.face_bytes;\n      t->csum = TEX_CSUM(vm_base + off, nb); }\n', '    t->csum = d3_sum;\n')
    # Disgaea 3: redrawn sprites of a texture pack (sprite_pack_adapter.inc).
    text = replace(text, '                    if (ts >= 0) {\n                        DXGI_FORMAT sf =',
        '                    if (ts >= 0) {\n'
        '                        if (_u == 0 && _bf == 0x81 && !_cube) {\n'
        '                            ID3D12Resource* d3_art = d3_pack_sprite(dr, &s_d3d.vp_tex[ts]);\n'
        '                            if (d3_art) { srv_write(wslot, d3_art, DXGI_FORMAT_R8G8B8A8_UNORM, D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING); d3_pack_mode(dr); continue; }\n'
        '                        }\n'
        '                        DXGI_FORMAT sf =')
    text = replace(text, '    u32 d2_capture_vs_hash;\n', '    u32 d2_capture_vs_hash;\n    u32 d3_pal;             /* 1 + where the 16 colours of a sprite start in its palette (sprite_pack_adapter.inc) */\n')
    # Disgaea 3: HD filters for sprites, interface and scenery (hd_filter_adapter.inc). Before the alpha test and the samplers are added.
    text = replace(text, '        char d2_epilogue[1024];\n', '        d3_hd_patch(hlsl,sizeof hlsl,d2_nconst,cube_mask);\n        char d2_epilogue[1024];\n')
    text = replace(text, 'static ID3D12PipelineState* vp_get_fp_pso(int vs_idx, u32 fp_addr, u32 blend, int nrt,\n', '#include "hd_filter_adapter.inc"\nstatic ID3D12PipelineState* vp_get_fp_pso(int vs_idx, u32 fp_addr, u32 blend, int nrt,\n')
    text = replace(text, '        /* Both complete constant banks are uploaded together below. */', '        d2_fp[19] = d3_hd_mode(st, dr, d2_fp + 20);\n        /* Both complete constant banks are uploaded together below. */')
    text = replace(text, '(UINT)d2_interval)', 'd2_game_speed() > 1.0 ? 0u : (UINT)d2_interval)')
    text = text.replace('dr_cube_mask(dr), dr->d2_zs)', 'dr_cube_mask(dr) | dr_sampler_key(dr), dr->d2_zs)')
    text, n = re.subn(r'(dr->tex\[_u\]\.set = s_d3d\.cur_texs\[_u\]\.set;)', r'\1\n                dr->tex[_u].samp = d3_sampler_id(s_d3d.current_rsx_state, (u32)_u);', text)
    if n != 3: raise RuntimeError('Texture record sites changed: %d' % n)
    text = replace(text, '                         * surface come out with black patches and banding. */\n        int set;', '                         * surface come out with black patches and banding. */\n        u32 samp;       /* guest filter/wrap, as a static sampler register (d3_sampler_id) */\n        int set;') if '        int set;' in text else text
    text = replace(text, '/* Which of a draw\'s texture units are cube textures, as a 4-bit mask. */\n', '#include "sampler_adapter.inc"\n/* Which of a draw\'s texture units are cube textures, as a 4-bit mask. */\n')
    # Disgaea 3: 3D maps submit ~2400 draws a frame; the 2048 ceiling silently dropped the last ones (HUD, dialogue).
    text = replace(text, '#define MAX_DRAWS         2048 ', '#define MAX_DRAWS         8192 ')
    text = replace(text, '    wc.lpszClassName = "ps3recomp_d3d12";\n', '    wc.lpszClassName = "ps3recomp_d3d12";\n    wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);   /* the empty window was white until the first frame */\n')
    # Disgaea 3: extra frames between the game's (interp_adapter.inc). Four buffers, so a burst of frames never waits for the screen.
    text = replace(text, '#define FRAME_COUNT         2 ', '#define FRAME_COUNT         4 ')
    text = replace(text, '        D3D12_ROOT_PARAMETER rp[3] = {0};\n', '        D3D12_ROOT_PARAMETER rp[4] = {0};\n        rp[3].ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;   /* b2 = position correction */\n        rp[3].Constants.ShaderRegister = 2; rp[3].Constants.Num32BitValues = 32;\n        rp[3].ShaderVisibility = D3D12_SHADER_VISIBILITY_VERTEX;\n')
    text = replace(text, '        rd.NumParameters = 3; rd.pParameters = rp;', '        rd.NumParameters = 4; rd.pParameters = rp;')
    text = replace(text, '    HRESULT hr = d2_cached_compile(hlsl, strlen(hlsl), "guest_vp2", "vs_5_0", (void**)&vb, (void**)&e);', '    d3_interp_shader(hlsl, sizeof hlsl);\n    HRESULT hr = d2_cached_compile(hlsl, strlen(hlsl), "guest_vp2", "vs_5_0", (void**)&vb, (void**)&e);')
    text = replace(text, 'static double perf_now(void)\n{', 'enum { D3_COST_TEX, D3_COST_PACK, D3_COST_PSO, D3_COST_GPU, D3_COST_N };\nstatic double d3_cost[D3_COST_N];   /* seconds of the current frame by task (frame_stats_adapter.inc) */\nextern void d3_guest_release(void);  /* main.cpp */\nstatic void d3_interp_shader(char* hlsl, size_t cap);\nstatic double perf_now(void)\n{')
    text = replace(text, '            s_d3d.cmd_list->lpVtbl->SetGraphicsRootSignature(s_d3d.cmd_list, s_d3d.vp_root_sig);\n', '            s_d3d.cmd_list->lpVtbl->SetGraphicsRootSignature(s_d3d.cmd_list, s_d3d.vp_root_sig);\n            d3_interp_reset();\n')
    text = replace(text, '                /* Per-draw constants: this draw\'s vp_cb + FP texscale slots. */\n', '                d3_interp_draw(d); d3_matrix_draw(d);\n                /* Per-draw constants: this draw\'s vp_cb + FP texscale slots. */\n')
    text = replace(text, '    /* Transition render target to RENDER_TARGET state */\n', '''    const u32 d3_passes = d3_interp_begin();
    for (u32 d3_pass = 0; d3_pass < d3_passes; d3_pass++) {
    if (d3_pass) {
        fi = s_d3d.frame_index;
        s_d3d.cmd_allocators[fi]->lpVtbl->Reset(s_d3d.cmd_allocators[fi]);
        s_d3d.cmd_list->lpVtbl->Reset(s_d3d.cmd_list, s_d3d.cmd_allocators[fi], NULL);
    }
    d3_interp_pass(d3_pass);
    /* Transition render target to RENDER_TARGET state */
''')
    text = replace(text, '''    s_d3d.vb_offset  = 0; /* reset for next frame */
    s_d3d.vp_vb_offset = 0;
    s_d3d.draw_count = 0;
    s_d3d.vp_parity ^= 1;  /* next frame's records go to the other half */
''', '''    if (d3_pass + 1 == d3_passes) {
    s_d3d.vb_offset  = 0; /* reset for next frame */
    s_d3d.vp_vb_offset = 0;
    s_d3d.draw_count = 0;
    s_d3d.vp_parity ^= 1;  /* next frame's records go to the other half */
    }
''')
    text = replace(text, '''        static int d2_interval = -1;
        if (d2_interval < 0) {''', '''        int d2_interval = d2_graphics_vsync();   /* F1 > Video changes it while playing */
        if (d2_interval < 0) {''')
    text = replace(text, '        if(d2_display_present(s_d3d.swap_chain,', '        d3_interp_pace(d3_pass, d3_passes, d2_interval);\n        if(d2_display_present(s_d3d.swap_chain,')
    text = replace(text, '    move_to_next_frame();\n\n', '    if (!s_ip_later) move_to_next_frame();\n    }\n    d3_ip_ms += (perf_now() - s_ip_start) * 1000.0;\n    d3_live_apply();\n\n')
    text = replace(text, '\nstatic void render_frame(void)\n{', '\n#include "live_adapter.inc"\nstatic void render_frame(void)\n{')
    text = replace(text, '    s_d3d.cmd_queue->lpVtbl->ExecuteCommandLists(s_d3d.cmd_queue, 1, cmd_lists);', '    { static int off = -1; if (off < 0) off = getenv("D3_SEM_GPU") != NULL;   /* tests only: what the processor alone costs */\n      if (!off) s_d3d.cmd_queue->lpVtbl->ExecuteCommandLists(s_d3d.cmd_queue, 1, cmd_lists); }')
    # Disgaea 3: less work per draw (fast_adapter.inc).
    text = replace(text, '            d2_upload_constant_pair_parts(slot,st->vertex_constants,\n                RSX_MAX_VERTEX_CONSTANTS*16u,d2_tail,sizeof d2_tail,d2_fp,sizeof d2_fp);', '            d2_tail[0] *= d3_x;\n            if (!d3_slow()) d3_upload_constants(slot, vs_idx, st, d2_tail, d2_fp);\n            else d2_upload_constant_pair_parts(slot,st->vertex_constants,\n                RSX_MAX_VERTEX_CONSTANTS*16u,d2_tail,sizeof d2_tail,d2_fp,sizeof d2_fp);')
    text = replace(text, '    s_d3d.vp_parity ^= 1;  /* next frame\'s records go to the other half */', '    s_d3d.vp_parity ^= 1;  /* next frame\'s records go to the other half */\n    s_d3_frame++;')
    # The per-draw records and the mouse read the vertices back: in upload memory (write-combined) every read is a trip to the RAM, and a screen
    # full of text fell to 20 fps. Same buffer, in memory the processor caches; the card reads it the same way.
    text = replace(text, '''        if (SUCCEEDED(s_d3d.device->lpVtbl->CreateCommittedResource(s_d3d.device, &hp,
                D3D12_HEAP_FLAG_NONE, &bd, D3D12_RESOURCE_STATE_GENERIC_READ, NULL,
                &IID_ID3D12Resource, (void**)&s_d3d.vp_vb)))''', '''        D3D12_HEAP_PROPERTIES d3_hp = {0}; d3_hp.Type = D3D12_HEAP_TYPE_CUSTOM;
        d3_hp.CPUPageProperty = D3D12_CPU_PAGE_PROPERTY_WRITE_BACK; d3_hp.MemoryPoolPreference = D3D12_MEMORY_POOL_L0;
        if (SUCCEEDED(s_d3d.device->lpVtbl->CreateCommittedResource(s_d3d.device, &d3_hp,
                D3D12_HEAP_FLAG_NONE, &bd, D3D12_RESOURCE_STATE_GENERIC_READ, NULL,
                &IID_ID3D12Resource, (void**)&s_d3d.vp_vb)) ||
            SUCCEEDED(s_d3d.device->lpVtbl->CreateCommittedResource(s_d3d.device, &hp,
                D3D12_HEAP_FLAG_NONE, &bd, D3D12_RESOURCE_STATE_GENERIC_READ, NULL,
                &IID_ID3D12Resource, (void**)&s_d3d.vp_vb)))''')
    if text.count('    d2_vertex_context_prepare(state);\n') != 6: raise RuntimeError('Vertex uploads changed')
    text = text.replace('    d2_vertex_context_prepare(state);\n', '    d2_vertex_context_prepare(state); d3_vertex_prepare(state);\n')
    text = replace(text, '    double start=d2_sample_begin(5);\n    read_vp_vertex_d2_sample_impl(state,vi,out16);', '    if (d3_vertex_read(state, vi, out16)) return;\n    double start=d2_sample_begin(5);\n    read_vp_vertex_d2_sample_impl(state,vi,out16);')
    text = replace(text, '    if(d2_vp_direct_enabled()) {\n', '    if(d2_vp_direct_enabled() || !d3_slow()) {\n')
    if text.count('memcpy(&out[o*16], c[idx[t]], sizeof(c[0]));') != 2: raise RuntimeError('Quad uploads changed')
    text = text.replace('memcpy(&out[o*16], c[idx[t]], sizeof(c[0]));', 'd3_copy_vertex(&out[o*16], c[idx[t]]);')
    # Disgaea 3: screens wider than 16:9 (wide_adapter.inc).
    text = replace(text, '    int uses_c03;\n} VPVSEntry;', '    int uses_c03;\n    int d3_screen;          /* vertices already in screen space: no world matrix */\n    int d3_own;             /* its matrix comes as root constants (fast_adapter.inc) */\n} VPVSEntry;')
    text = replace(text, '    s_d3d.vp_vs[slot].uses_c03 =', '    s_d3d.vp_vs[slot].d3_own = strstr(hlsl, "d3_mat[0]") != NULL;\n    s_d3d.vp_vs[slot].d3_screen = strstr(hlsl, "vp_c[256]") == NULL && !s_d3d.vp_vs[slot].d3_own;\n    s_d3d.vp_vs[slot].uses_c03 =')
    text = replace(text, '    u32 d2_diag_valid;', '    u8 d3_wide, d3_side;    /* D3_CENTER / D3_WORLD / D3_STRETCH; sides an illustration blacks out */\n    u32 d2_diag_valid;')
    text = replace(text, 'static void vp_record_cb_d2_impl(u32 slot, int vs_idx, const D3D12DrawRecord* dr)\n{', 'static int s_present_this_frame;\n#include "fast_adapter.inc"\n#include "wide_adapter.inc"\n#include "interp_adapter.inc"\nstatic void vp_record_cb_d2_impl(u32 slot, int vs_idx, const D3D12DrawRecord* dr)\n{')
    text = replace(text, '    else                { vpx[2] = 1.0f;   vpx[6] = 0.0f;   }\n', '    else                { vpx[2] = 1.0f;   vpx[6] = 0.0f;   }\n    vpx[0] *= d3_x;\n')
    text = replace(text, '    s_d3d.draws[slot].d2_zs = d2_zs_key(st);', '    const float d3_x = d3_wide_record(slot, vs_idx, dr);\n    d3_interp_record(slot, vs_idx, st, dr);\n    s_d3d.draws[slot].d2_zs = d2_zs_key(st);')
    text = replace(text, '                    D3D12_RECT dsc = {(LONG)dvp.TopLeftX, (LONG)dvp.TopLeftY,', '                    if (cur_rt < 0) { d3_wide_viewport(dr, &dvp); d3_wide_sides(dr, rtv_handle); }\n                    D3D12_RECT dsc = {(LONG)dvp.TopLeftX, (LONG)dvp.TopLeftY,')
    # Disgaea 3: the SDK had room for 96 textures per frame, and a draw past that came out WITHOUT texture: a full battle lost characters.
    # Its descriptors (1 + slot) also ran over the ones of the first draws (from 32 on), which then showed the texture of another draw.
    text = replace(text, '#define VP_TEX_SLOTS 96\n', '#define VP_TEX_SLOTS 512\n_Static_assert(DRAW_SRV_BASE > VP_TEX_SLOTS, "texture views overlap the draws");\n')
    text = replace(text, '#define DRAW_SRV_BASE 32\n', '#define DRAW_SRV_BASE 1024     /* above 1 + VP_TEX_SLOTS */\n')
    text = replace(text, '        if (!c->used && freeslot < 0) freeslot = i;\n',
        '        /* an empty slot, or else the one unused for longest: throwing away textures of a moment ago meant creating them again */\n'
        '        if (!c->used && (freeslot < 0 || (s_d3d.vp_tex[freeslot].res && (!c->res || c->d3_seen < s_d3d.vp_tex[freeslot].d3_seen)))) freeslot = i;\n')
    text = replace(text, '    for (int _i = 0; _i < VP_TEX_SLOTS; _i++) s_d3d.vp_tex[_i].used = 0;\n', '    d3_tex_frame();\n')
    # Everything the frame needs from the game's memory has been read by now, so the game may go on (main.cpp). Before, it was let go earlier
    # and could write the next sheet or palette over the one being read: a character with the wrong colours or pieces for a moment.
    text = replace(text, '    const u32 d3_passes = d3_interp_begin();\n', '    d3_pack_ahead();\n    d3_guest_release();\n    const u32 d3_passes = d3_interp_begin();\n')
    # What each task takes, for the line about long frames in the log (frame_stats_adapter.inc).
    text = replace(text, '    wait_for_gpu_impl();\n', '    const double d3_w0 = perf_now(); wait_for_gpu_impl(); d3_cost[D3_COST_GPU] += perf_now() - d3_w0;\n')
    text = replace(text, '    move_to_next_frame_impl();\n', '    const double d3_w0 = perf_now(); move_to_next_frame_impl(); d3_cost[D3_COST_GPU] += perf_now() - d3_w0;\n')
    for name in ('    HRESULT hr = d2_cached_compile(hlsl, strlen(hlsl), "guest_vp2", "vs_5_0", (void**)&vb, (void**)&e);', '    HRESULT hr = d2_cached_compile(hlsl, strlen(hlsl), "guest_fp", "ps_5_0", (void**)&pb, (void**)&e);',
                 '    hr = d2_create_pso_cached(s_d3d.device, &pd, (void**)&pso);'):
        text = replace(text, name, '    const double d3_c%d = perf_now();\n' % len(name) + name + ' d3_cost[D3_COST_PSO] += perf_now() - d3_c%d;' % len(name))
    text = replace(text, '#include "hud_adapter.inc"\n', '#include "frame_stats_adapter.inc"\n#include "mouse_adapter.inc"\n#include "hud_adapter.inc"\n')
    text = replace(text, 'static void render_frame(void)\n{', 'static void render_frame(void)\n{\n    d3_interp_settle(); if (s_d3d.window_closed) return;\n    d3_frame_stats();\n    d3_mouse_scan();')
    text = replace(text, 'static void d3d12_draw_arrays(void* ud, u32 primitive, u32 first, u32 count)\n{\n',
        'static void d3d12_draw_arrays(void* ud, u32 primitive, u32 first, u32 count)\n{\n    if (s_d3d.draw_count >= MAX_DRAWS) d3_dropped_draws++;\n')
    text = replace(text, 'if (s_total < 20 || (s_total % 1000) == 0) {', 'if (s_total < 20) {')
    text = '#include "rsx_vp_decompiler.h"\n' + text
    def includes(match):
        path = source.parent / match[1]
        return '#include "'+path.resolve().as_posix()+'"' if path.is_file() else match[0]
    text = re.sub(r'#\s*include\s*"([^"\n]+)"', includes, text)
    output = Path(output); output.parent.mkdir(parents=True, exist_ok=True)
    output.write_text('#include "draw_capture.h"\n#include "graphics.h"\n#include "capture.h"\n#include "hud_capture.h"\n#include "hud_present.h"\n'+text, encoding='utf-8', newline='\n')


if __name__ == '__main__': generate(sys.argv[1], sys.argv[2])
