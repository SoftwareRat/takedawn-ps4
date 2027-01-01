// Takedawn (Burnout 3: Takedown) — PS4 runtime configuration for ps4-kit + Mesa 26.0.8 RADV.
#include <cstdlib>
#include <cstring>
#include <sys/stat.h>

#include <ps4_kit.h>
#include <ps4_kit_diag.h>
#include <ps4_vk_wsi.h>
#include "platform/ps4_dbg_menu.h"

extern "C" int ac_ps4_flush_all_draws;

PS4_DIAG_DATA_DIR("/data/takedawn");

static void append_flag(char *buf, size_t cap, const char *flag) {
    size_t len = std::strlen(buf);
    if (len > 0 && len + 1 < cap) {
        buf[len++] = ',';
        buf[len] = '\0';
    }
    std::strncat(buf, flag, cap - len - 1);
}

__attribute__((constructor(101))) static void takedawn_ps4_early_env() {
    mkdir("/data/takedawn", 0777);
    mkdir("/data/takedawn/mesa_cache_v10", 0777);
    setenv("MESA_SHADER_CACHE_DIR", "/data/takedawn/mesa_cache_v10", 1);

    // Load saved RADV/ACO config page from /data/takedawn/radv_cfg.txt.
    ps4_dbg_radv_load();
    char aco[128] = "";
    char radv[256] = "";
    if (g_ps4_radv_cfg[0])  append_flag(aco, sizeof aco, "novn");
    if (g_ps4_radv_cfg[1])  append_flag(aco, sizeof aco, "noopt");
    if (g_ps4_radv_cfg[2])  append_flag(aco, sizeof aco, "nosched");
    if (g_ps4_radv_cfg[3])  append_flag(aco, sizeof aco, "nosched_ilp");
    if (g_ps4_radv_cfg[4])  append_flag(radv, sizeof radv, "nodcc");
    if (g_ps4_radv_cfg[5])  append_flag(radv, sizeof radv, "nofastclears");
    if (g_ps4_radv_cfg[6])  append_flag(radv, sizeof radv, "nohiz");
    if (g_ps4_radv_cfg[7])  append_flag(radv, sizeof radv, "nobinning");
    append_flag(radv, sizeof radv, "noatocdithering"); /* Option 1 test: always on */
    if (g_ps4_radv_cfg[9])  append_flag(radv, sizeof radv, "syncshaders");
    if (g_ps4_radv_cfg[10]) append_flag(radv, sizeof radv, "nofmask");
    if (g_ps4_radv_cfg[12]) append_flag(radv, sizeof radv, "nocache");
    if (aco[0])  setenv("ACO_DEBUG", aco, 1);  else unsetenv("ACO_DEBUG");
    if (radv[0]) setenv("RADV_DEBUG", radv, 1); else unsetenv("RADV_DEBUG");
    setenv("RADV_PS4_RASTER", g_ps4_radv_cfg[11] ? "1" : "0", 1);
    if (g_ps4_radv_cfg[12])
        setenv("MESA_SHADER_CACHE_DISABLE", "1", 1);
    else
        unsetenv("MESA_SHADER_CACHE_DISABLE");
    // Default ac_ps4_flush_all_draws=0 so game runs full speed; toggle live in L3+R3 debug menu.
    ac_ps4_flush_all_draws = 0;
    // Keep safe VideoOut defaults & diagnostics on until the new build is verified.
    ps4kit::set_force_vsync(true);
    ps4kit::set_step_trace(0);
    ps4kit::set_stats_log(false);
    // Allocate thread stacks from our 1 GiB direct-memory heap so Orbis OS
    // never hits EAGAIN (35) when Burnout 3 + Mesa RADV spawn worker threads.
    ps4_kit_set_min_thread_stack(1024u * 1024u);
    ps4_kit_set_thread_stacks_from_heap(1);
    // Keep audio & APU threads well above game/shader threads (400 vs 700, as ConkerLR-PS4).
    ps4_kit_set_thread_priority_by_name("ps4-audio-out", 400);
    ps4_kit_set_thread_priority_by_name("mcpx-apu*", 400);
    // Give hot threads private dlmalloc arenas to eliminate heap-lock contention stalls.
    static const char* const kBigArenas[] = { "nv2a*", "vk*", "guest*", "mcpx-apu*" };
    ps4_kit_set_big_arena_threads(kBigArenas, 4);
}

extern "C" void takedawn_ps4_start_guards(void) {
    /* Audio & APU priorities are set directly via scePthreadSetprio (650/500 vs 700). */
}

extern "C" void takedawn_ps4_dump_threads(void) {
    ps4_dump_thread_stacks("/data/takedawn/threads.log", "present_360");
}

extern "C" int takedawn_ps4_start_race_profile(const char* reason) {
    ps4_dump_thread_stacks("/data/takedawn/threads_race.log", reason ? reason : "race_low_fps");
    return ps4_profile_start(10.0, reason ? reason : "race_low_fps") ? 1 : 0;
}

extern "C" void ps4_kit_configure_heap(ps4_kit_heap_options* options) {
    options->log_tag = "takedawn";
    options->source_order = PS4_KIT_HEAP_DIRECT_FIRST;
}

/* Offline CLI shader-prebuild stubs (PS4 compiles & caches SPIR-V + Mesa ACO to /data/takedawn/mesa_cache) */
extern "C" {
int  bo3_shaderbuild_main(int argc, char **argv, const char *xbe_path) { (void)argc; (void)argv; (void)xbe_path; return 0; }
int  bo3_shaderbuild_scene_env(const char *scene) { (void)scene; return 0; }
void bo3_shaderbuild_scene_start(const char *xbe_path) { (void)xbe_path; }
void bo3_shaderbuild_host_init(int headless) { (void)headless; }
}
