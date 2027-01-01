#ifndef TAKEDAWN_D3D8_HLE_H
#define TAKEDAWN_D3D8_HLE_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Verified Xbox XDK 5849 CDevice layout (cross-checked against
 * TGP482/XboxXBERecomp xdk/5849/layout.toml and Burnout 3 recomp_0023.c). */
enum {
    XDK5849_G_PDEVICE_VA           = 0x0035FB48u,
    XDK5849_G_DIRTY_FLAGS_VA       = 0x0035FB50u,
    XDK5849_CDEV_PUSH              = 0x0000u,
    XDK5849_CDEV_PUSH_THRESHOLD    = 0x0004u,
    XDK5849_CDEV_FLAGS             = 0x0008u,
    XDK5849_CDEV_BASE_VERTEX       = 0x001Cu,
    XDK5849_CDEV_PIXEL_SHADER      = 0x0784u,
    XDK5849_CDEV_VERTEX_SHADER     = 0x0794u,
    XDK5849_CDEV_VERTEX_SHADER_H   = 0x0798u,
    XDK5849_CDEV_INDEX_BUFFER      = 0x07A0u,
    XDK5849_CDEV_BB_SCALE_X        = 0x096Cu,
    XDK5849_CDEV_BB_SCALE_Y        = 0x0970u,
    XDK5849_CDEV_TRANSFORMS        = 0x0C60u,
    XDK5849_CDEV_VIEWPORT          = 0x0EE0u,
    XDK5849_CDEV_TEXTURES          = 0x0F88u,
    XDK5849_CDEV_PALETTES          = 0x0F98u,
    XDK5849_CDEV_RENDER_TARGET     = 0x1A04u,
    XDK5849_CDEV_DEPTH             = 0x1A08u,
    XDK5849_CDEV_BACK_BUFFER       = 0x1A14u,
    XDK5849_CDEV_FRONT_BUFFER      = 0x1A18u,
    XDK5849_CDEV_SWAP_COUNT        = 0x2478u,
    XDK5849_STREAM_SIZE            = 12u,
    XDK5849_STREAM_STRIDE          = 0x00u,
    XDK5849_STREAM_BUFFER          = 0x08u,
};

typedef struct {
    uint32_t dev_va;
    uint32_t dirty_flags;
    uint32_t base_vertex;
    uint32_t vsh_handle;
    uint32_t psh_handle;
    uint32_t index_buffer;
    uint32_t render_target;
    uint32_t depth;
    uint32_t textures[4];
} D3D8HleDeviceSnap;

typedef struct {
    uint64_t draw_vertices_up;      /* sub_0034FD80 */
    uint64_t draw_vertices;         /* sub_0034FF30 */
    uint64_t draw_indexed_vertices; /* sub_00350000 */
    uint64_t draw_end;              /* sub_00350320 */
    uint64_t draw_indexed_up;       /* sub_00350950 */
    uint64_t total_verts;
    uint64_t bypassed_draws;
} D3D8HleStats;

extern D3D8HleStats g_d3d8_hle_stats;

/* Lightweight hooks called at entry of the 5 XDK D3D8 draw emitters. */
void d3d8_hle_on_draw_vup(uint32_t prim_type, uint32_t vcount, uint32_t stride);
void d3d8_hle_on_draw_v(uint32_t prim_type, uint32_t start, uint32_t vcount);
void d3d8_hle_on_draw_iv(uint32_t prim_type, uint32_t icount);
void d3d8_hle_on_draw_end(void);
void d3d8_hle_on_draw_iup(void);

/* Phase 3/4 D3D8 HLE pushbuffer-bypass helpers (RECOMP_D3D8_HLE=0 disables). */
int  d3d8_hle_bypass_enabled(void);
void d3d8_hle_on_draw_vup_bypass(void);
void d3d8_hle_on_draw_v_bypass(void);
void d3d8_hle_on_draw_iv_bypass(void);

/* Reads the verified XDK 5849 CDevice fields from guest memory (0 on null). */
int  d3d8_hle_read_device(D3D8HleDeviceSnap *out);

/* Periodic report (no-op unless stats changed). */
void d3d8_hle_maybe_report(void);

#ifdef __cplusplus
}
#endif

#endif /* TAKEDAWN_D3D8_HLE_H */
