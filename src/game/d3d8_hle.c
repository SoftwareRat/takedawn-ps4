/*
 * d3d8_hle.c -- Phase 2 D3D8 High-Level Emulation bridge for Burnout 3 (PS4).
 *
 * Hooks the 5 XDK D3D8 draw emitters in recomp_0023.c:
 *   sub_0034FD80  D3DDevice_DrawVerticesUP
 *   sub_0034FF30  D3DDevice_DrawVertices
 *   sub_00350000  D3DDevice_DrawIndexedVertices
 *   sub_00350320  D3DDevice_End
 *   sub_00350950  D3DDevice_DrawIndexedVerticesUP
 *
 * Currently operates in passive shadow-profiling mode (zero behavior change)
 * so we know the exact draw mix before flipping the hot emitter directly onto
 * nv2a_pb_vulkan.c's direct draw entry point.
 */
#include "d3d8_hle.h"

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern ptrdiff_t g_xbox_mem_offset;

#if defined(__ORBIS__) || defined(PS4)
extern void ps4_log(const char *fmt, ...);
#define HLE_LOG(...) ps4_log(__VA_ARGS__)
#else
#define HLE_LOG(...) fprintf(stderr, __VA_ARGS__)
#endif

D3D8HleStats g_d3d8_hle_stats;

static uint64_t s_total_calls;
static uint64_t s_last_report;
static uint64_t s_iv_rej[3];
static int      s_snap_logged;

static inline uint32_t hle_rd32(uint32_t va)
{
    return *(const uint32_t *)((uintptr_t)va + (uintptr_t)g_xbox_mem_offset);
}

int d3d8_hle_read_device(D3D8HleDeviceSnap *out)
{
    if (!out)
        return 0;
    memset(out, 0, sizeof *out);
    uint32_t dev = hle_rd32(XDK5849_G_PDEVICE_VA);
    if (!dev || dev >= 0x04000000u)
        return 0;
    out->dev_va        = dev;
    out->dirty_flags   = hle_rd32(XDK5849_G_DIRTY_FLAGS_VA);
    out->base_vertex   = hle_rd32(dev + XDK5849_CDEV_BASE_VERTEX);
    out->vsh_handle    = hle_rd32(dev + XDK5849_CDEV_VERTEX_SHADER_H);
    out->psh_handle    = hle_rd32(dev + XDK5849_CDEV_PIXEL_SHADER);
    out->index_buffer  = hle_rd32(dev + XDK5849_CDEV_INDEX_BUFFER);
    out->render_target = hle_rd32(dev + XDK5849_CDEV_RENDER_TARGET);
    out->depth         = hle_rd32(dev + XDK5849_CDEV_DEPTH);
    for (int i = 0; i < 4; i++)
        out->textures[i] = hle_rd32(dev + XDK5849_CDEV_TEXTURES + (uint32_t)i * 4u);
    return 1;
}

void d3d8_hle_on_draw_vup(uint32_t prim_type, uint32_t vcount, uint32_t stride)
{
    (void)prim_type; (void)stride;
    g_d3d8_hle_stats.draw_vertices_up++;
    g_d3d8_hle_stats.total_verts += vcount;
    s_total_calls++;
}

void d3d8_hle_on_draw_v(uint32_t prim_type, uint32_t start, uint32_t vcount)
{
    (void)prim_type; (void)start;
    g_d3d8_hle_stats.draw_vertices++;
    g_d3d8_hle_stats.total_verts += vcount;
    s_total_calls++;
}

void d3d8_hle_on_draw_iv(uint32_t prim_type, uint32_t icount)
{
    (void)prim_type;
    g_d3d8_hle_stats.draw_indexed_vertices++;
    g_d3d8_hle_stats.total_verts += icount;
    s_total_calls++;
}

void d3d8_hle_on_draw_end(void)
{
    g_d3d8_hle_stats.draw_end++;
    d3d8_hle_maybe_report();
}

void d3d8_hle_on_draw_iup(void)
{
    g_d3d8_hle_stats.draw_indexed_up++;
    s_total_calls++;
}

int d3d8_hle_bypass_enabled(void)
{
    static int s_on = -1;
    if (s_on < 0) {
        const char *e = getenv("RECOMP_D3D8_HLE");
        /* Enabled by default with lock-free index snapshot ring in nv2a_pb_exec.c;
         * set RECOMP_D3D8_HLE=0 to opt out. */
        s_on = !(e && e[0] == '0');
    }
    return s_on;
}

void d3d8_hle_on_draw_vup_bypass(void)
{
    g_d3d8_hle_stats.bypassed_draws++;
}

void d3d8_hle_on_draw_v_bypass(void)
{
    g_d3d8_hle_stats.bypassed_draws++;
}

void d3d8_hle_on_draw_iv_bypass(void)
{
    g_d3d8_hle_stats.bypassed_draws++;
}

void d3d8_hle_on_draw_iv_reject(int reason)
{
    if (reason >= 0 && reason < 3)
        s_iv_rej[reason]++;
}

void d3d8_hle_maybe_report(void)
{
    if (s_total_calls - s_last_report < 100000ULL)
        return;
    s_last_report = s_total_calls;
    HLE_LOG("[D3D8-HLE] calls=%llu (vup=%llu v=%llu iv=%llu iup=%llu end=%llu) verts=%llu bypass=%llu rej(cnt=%llu va=%llu snap=%llu)\n",
            (unsigned long long)s_total_calls,
            (unsigned long long)g_d3d8_hle_stats.draw_vertices_up,
            (unsigned long long)g_d3d8_hle_stats.draw_vertices,
            (unsigned long long)g_d3d8_hle_stats.draw_indexed_vertices,
            (unsigned long long)g_d3d8_hle_stats.draw_indexed_up,
            (unsigned long long)g_d3d8_hle_stats.draw_end,
            (unsigned long long)g_d3d8_hle_stats.total_verts,
            (unsigned long long)g_d3d8_hle_stats.bypassed_draws,
            (unsigned long long)s_iv_rej[0],
            (unsigned long long)s_iv_rej[1],
            (unsigned long long)s_iv_rej[2]);
    if (!s_snap_logged) {
        D3D8HleDeviceSnap sn;
        if (d3d8_hle_read_device(&sn)) {
            s_snap_logged = 1;
            HLE_LOG("[D3D8-HLE] CDevice@0x%08X dirty=0x%08X bv=%u vsh=0x%08X psh=0x%08X ib=0x%08X rt=0x%08X ds=0x%08X tex=[%08X,%08X,%08X,%08X]\n",
                    sn.dev_va, sn.dirty_flags, sn.base_vertex, sn.vsh_handle,
                    sn.psh_handle, sn.index_buffer, sn.render_target, sn.depth,
                    sn.textures[0], sn.textures[1], sn.textures[2], sn.textures[3]);
        }
    }
}
