<p align="center">
  <img src="assets/icon/takedawn.svg" alt="Takedawn PS4 Icon" width="112">
</p>

<h1 align="center">Takedawn PS4</h1>

<p align="center">
  PlayStation 4 (Orbis OS / GoldHEN) port of <i>Burnout 3: Takedown</i> (original Xbox static recompilation),<br>
  built on <a href="https://github.com/xenophobentx/takedawn">Takedawn</a>, <a href="https://github.com/SoftwareRat/xboxrecomp-ps4">xboxrecomp-ps4</a>, and Mesa 26.0.8 RADV Vulkan 1.3.
</p>

> [!IMPORTANT]
> This is an unofficial, non-commercial fan project. No copyrighted game data is included or distributed — no disc images, `default.xbe`, textures, models, audio, music, videos, or shader caches. You need your own legally obtained original Xbox disc of *Burnout 3: Takedown* (NTSC-U or PAL).

---

## Current Status

| Feature / Metric | Status |
|---|---|
| **Resolution & Aspect** | True **1080p** (`1920x1440` → `1920x1080`), **16:9** widescreen (`RECOMP_DISPLAY_WIDESCREEN=1`) |
| **Graphics** | Radial boost **motion blur** (4-tap bilinear reduce), `alphaToCoverageEnable` + `noatocdithering` cutouts, native BC1/BC2/BC3 GPU texture upload, CAS/RCAS sharpening |
| **Audio** | Native `libSceAudioOut` (48 kHz S16 stereo) + MCPX APU on dedicated core |
| **Input** | Native `libScePad` DualShock 4 (dev menu overlay removed in `ef8a48f` / `2a57648`) |
| **Core 1 (`nv2a-ack` + Vulkan)** | **`13.47–15.44 ms`** (`~928–1182 draws/f`, under the `16.67 ms` 60 FPS GPU-thread budget) |
| **Measured FPS (real PS4)** | **`60 FPS`** menus · **`~40 FPS`** pause (`25.07 ms` @ `1182 draws/f`) · **`~28–32 FPS`** active races |
| **Companion Repo** | [`SoftwareRat/xboxrecomp-ps4`](https://github.com/SoftwareRat/xboxrecomp-ps4) @ `2a57648` (local `ef8a48f`, milestone `a15c4f9`) |

### PS4 Core Layout (Jaguar 6 Usable Cores)
- **Core 0:** `guest-main` (game logic, physics, AI, RenderWare, D3D8-HLE)
- **Core 1:** `nv2a-ack` (pushbuffer scan/exec, Vulkan prep/submit)
- **Core 2 & 3:** `vk-worker-0` / `vk-worker-1` (parallel Secondary Command Buffers + `nv2a_prim_to_list` offload)
- **Core 4:** `apu_ps4` (`libSceAudioOut` output thread)
- **Core 5:** `mcpx-apu` (audio DSP processing)

### Key PS4 Optimizations Included
- **Core 2/3 Secondary Command Buffers** + **zero-copy `s_hle_idx_ring` `nv2a_prim_to_list` offload**
- **100% `0x1FF0` D3D8-HLE `DrawIndexedVertices` bypass** (handles `0x80000000–0x84000000` contiguous index buffers)
- **`512 KB` L2-hot index ring** with zero second `memcpy` on Core 1
- **Incremental `DMA_GET` overlap** in `nv2a_pb_scan`
- **`nv2a_pb_exec_batch()`** multi-word batch dispatch (transform constants/programs, vertex arrays, combiner & stage 1–3 texture registers) + cached `contig_end` in `dma_resolve()`
- **VS constant range diet** (`[const_lo..const_hi)` upload to write-combined `RING_UB` instead of full `3072 B`) + **MRU fastpath** in `ubo_place()`
- **SSE4.1 `nv2a_idx_range()`** (`_mm_min_epu16` / `_mm_max_epu16`) + **16-slot `s_vraw_cache`** + **`s_sb_valid` RT-overlap fastpath**
- **Step-1 VB base-offset + binding cache** (cuts redundant `vkCmdBindVertexBuffers` by ~87%)
- **ThinLTO (`-flto=thin`)** on `xbox_kernel`, `xbox_d3d8`, and `xbox_nv2a` linked via `/opt/homebrew/bin/ld.lld`
- **Jaguar compiler tuning:** `-O3 -march=btver2 -DNDEBUG` (`-ftls-model=local-exec` on generated recomp code)

---

## Building the PS4 PKG

### Prerequisites
- [OpenOrbis PS4 Toolchain](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain) (`OO_PS4_TOOLCHAIN`, default `/opt/OpenOrbis-PS4-Toolchain`)
- `ps4-kit` + Mesa 26.0.8 RADV sysroot (`PS4_KIT_DIR`, `PS4_SYSROOT`, default `~/ps4kit-build/sysroot`)
- LLVM/Clang with `/opt/homebrew/bin/ld.lld` (required for `-flto=thin`)
- `cmake`, `ninja`
- Optional: `resvg` or `resvg_py` (converts `assets/icon/takedawn.svg` to `icon0.png`)

### Build Commands
Clone both repositories side by side:
```bash
git clone https://github.com/SoftwareRat/takedawn-ps4.git takedawn
git clone https://github.com/SoftwareRat/xboxrecomp-ps4.git xboxrecomp
cd takedawn

# NTSC-U (default), or pass --region PAL / --region PAL-ENSV
./tools/ps4/build-ps4.sh
```
The installable package is written to:
```text
dist/ps4/IV0000-TDWN00003_00-TAKEDAWNBO3PS400.pkg
```
> **Note:** `src/game/recomp/gen/` is gitignored and must be generated locally from your own legal Xbox `default.xbe` using the upstream Takedawn/xboxrecomp tooling before building.

### Installing Game Data on PS4
Copy your legally obtained original Xbox *Burnout 3: Takedown* files via FTP to:
```text
/data/takedawn/Burnout 3 Takedown/default.xbe
/data/takedawn/Burnout 3 Takedown/<extracted disc assets>
```
Runtime logs are written to `/data/takedawn/ps4_boot.log`.

---

## Known Limits & Architecture Note

- **Do not re-attempt a pushbuffer snapshot queue (`PBQ`):** Both boot-time and post-boot gated (`flip > 100`) 2-slot pushbuffer snapshot rings were tested on real hardware. Although `nv2a_pb_scan_snap()` completes cleanly, the game deadlocks shortly after activation because Burnout 3's D3D8 `sub_00351BD0` (`0x100410` bit 16 / `NV2A_KICK_BIT`) and `MakeSpace` (`0x40110` / `0x40100` notify interrupt) contract requires synchronous progress between `guest-main` and the pushbuffer walker.
- **Why races currently sit at `~28–32 FPS` instead of `60 FPS`:** Core 1 is already under `16.67 ms` in normal race scenes (`13.47–15.44 ms`), and Core 0's own work is `~16–17 ms` (`sub_00359040` = `0.24 ms`, `sub_0034FD80` = `0.4–1.0 ms`). Because `sub_00351BD0` serializes the two cores across `~3` `DMA_PUT` kicks per frame (`~15–19 ms/f` spin-wait), frame time is `busy + idle ≈ 34 ms`.
- **Path to locked 60 FPS:** Requires decoupling Core 0 and Core 1 with a **high-level draw queue starting at `d3d8_hle.c`**, rather than snapshotting the raw NV2A pushbuffer.
- **Graphics quirks:** Trees use `alphaToCoverageEnable` + `noatocdithering` to avoid Liverpool/GFX7 `KILL_ENABLE` 1-pixel dot artifacts and Hall-of-Mirrors trails; `g_ps4_dbg_merge` stays `0` to keep Crash Nav earth lines clean.

---

## Credits

- Upstream [Takedawn](https://github.com/xenophobentx/takedawn) & [xboxrecomp](https://github.com/xenophobentx/xboxrecomp) by `xenophobentx`
- Original Burnout 3 recompilation & toolkit foundations by `sp00nz` and `carlos (apexJCL)`
- `xemu`, Mesa/RADV/ACO contributors, and the OpenOrbis PS4 homebrew community
- Criterion Games for *Burnout 3: Takedown*

## License & Legal Notice

Takedawn's own code is licensed under the MIT License — see [LICENSE](LICENSE). Third-party components retain their respective licenses (see [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md)).

"Burnout" and "Burnout 3: Takedown" are trademarks of Electronic Arts Inc. Xbox is a trademark of Microsoft Corporation. PlayStation and PS4 are trademarks of Sony Interactive Entertainment Inc. All trademarks belong to their respective owners. This software is provided "as is", without warranty of any kind.
