# Takedawn for PlayStation 4 (OpenOrbis)

Native PlayStation 4 port of **Takedawn** (*Burnout 3: Takedown* Xbox static recompilation), targeting jailbroken PS4 consoles via the OpenOrbis PS4 Toolchain.

## Architecture Highlights

- **CPU & Memory (`xboxrecomp/src/platform/win32_compat.c`, `mmio_decode.h`)**:
  - Runs statically recompiled x86-64 code natively on PS4's AMD Jaguar x86-64 CPU (`--target=x86_64-pc-freebsd12-elf`, `-ffp-contract=off`, `-fshort-wchar`).
  - Xbox 64 MB RAM + 28 mirror views + contiguous/tiled apertures are backed by **PS4 Direct Memory** (`sceKernelAllocateDirectMemory` + `sceKernelMapDirectMemory`), aliasing the exact same physical GDDR5 pages in hardware.
  - MMIO fault trapping (`SIGSEGV` -> `xbox_PosixMmioFault`) uses the exact **FreeBSD/Orbis amd64 `mcontext_t` / `ucontext_t`** register layout (`mc_rip`, `mc_rflags`, `mc_rax..mc_r15`).
- **GPU (`xboxrecomp/src/d3d/d3d8_vsh_gles2.c`, `d3d8_combiners_gles2.c`, `nv2a_pb_gles2.c`)**:
  - Hardware-accelerated **OpenGL ES 2.0 backend on Sony's Piglet (`libScePigletv2VSH.sprx`) + `libSceShaccVSH.sprx`** runtime GLSL ES compiler.
  - Translates NV2A vertex programs and 8-stage register combiners directly into GLSL ES 1.00 on the PS4's AMD GCN GPU.
  - Defaults to 1920x1080 widescreen output with 2x internal render scale (`RECOMP_RENDER_SCALE=2`).
- **DualShock 4 (`xboxrecomp/src/input/ps4_pad.c`)**:
  - Native `libScePad` driver supporting up to **4 DualShock 4 controllers** for multiplayer/split-screen.
  - Analog L2/R2 triggers, native dual-motor vibration (`scePadSetVibration`), PlayStation button prompts enabled by default (`RECOMP_INPUT_GLYPHS=playstation`), and dynamic Burnout 3 lightbar feedback (`scePadSetLightBar`).
- **Audio & Networking**:
  - MCPX APU VP + GP DSP audio via OpenOrbis `libSDL2.a` (`libSceAudioOut`).
  - Takedawn Online (`xnet_hle.c`) initialized via `sceNetInit()`.

## Building the PlayStation 4 PKG

### 1. Lift your Burnout 3 `default.xbe`
Place your legally obtained Burnout 3: Takedown Xbox files in `Burnout 3 Takedown/` and run:
```bash
./regen.sh
```
(For European discs, run `BO3_REGION=PAL ./regen.sh` or `BO3_REGION=PAL-ENSV ./regen.sh`.)

### 2. Cross-compile & Package for PS4
```bash
chmod +x tools/ps4/build-ps4.sh
./tools/ps4/build-ps4.sh --region NTSC-U
```
This outputs the installable PS4 package at:
- `dist/ps4/IV0000-TDWN00003_00-TAKEDAWNBO3PS400.pkg`

*(To test-compile and package the PS4 runtime without a disc image first, pass `--stub`.)*

## Installing & Running on PS4

1. Install `dist/ps4/IV0000-TDWN00003_00-TAKEDAWNBO3PS400.pkg` via GoldHEN Package Installer.
2. Copy your extracted Burnout 3: Takedown game files (`default.xbe` and data folders) via FTP or USB into:
   - `/data/takedawn/Burnout 3 Takedown/`
   *(Saves go in `/data/takedawn/saves/`, mods in `/data/takedawn/mods/`, custom MP3/FLAC music in `/data/takedawn/music/`.)*
3. Launch **Takedawn (Burnout 3)** from the PS4 home screen!
