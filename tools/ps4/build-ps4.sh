#!/usr/bin/env bash
# build-ps4.sh - Cross-compile Takedawn (Burnout 3: Takedown) for PlayStation 4
#                using ps4-kit (Clang + libc++ 21 + Mesa 26.0.8 RADV Vulkan 1.3
#                + native libSceAudioOut) and package into an installable .pkg.

set -euo pipefail

ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
TOOLCHAIN="${OO_PS4_TOOLCHAIN:-/opt/OpenOrbis-PS4-Toolchain}"
PS4_KIT="${PS4_KIT_DIR:-/Users/softwarerat/.gemini/antigravity/scratch/ps4-kit}"
PS4_SYSROOT="${PS4_SYSROOT:-$HOME/ps4kit-build/sysroot}"
REGION="NTSC-U"
STUB="OFF"
CLEAN=0

while [[ $# -gt 0 ]]; do
    case "$1" in
        --region) REGION="${2:?missing region}"; shift 2 ;;
        --stub)   STUB="ON"; shift ;;
        --clean)  CLEAN=1; shift ;;
        *) echo "Unknown option: $1"; exit 1 ;;
    esac
done

case "$(uname -s)" in
    Darwin) HOST_BIN="$TOOLCHAIN/bin/macos" ;;
    Linux)  HOST_BIN="$TOOLCHAIN/bin/linux" ;;
    *) echo "Unsupported host OS: $(uname -s)"; exit 1 ;;
esac

GEN_SUB="gen"
TITLE_ID="TDWN00003"
CONTENT_ID="IV0000-TDWN00003_00-TAKEDAWNBO3PS400"
case "$REGION" in
    NTSC-U)   GEN_SUB="gen" ;;
    PAL)      GEN_SUB="gen.pal";      TITLE_ID="TDWN0003E"; CONTENT_ID="IV0000-TDWN0003E_00-TAKEDAWNBO3PS4EU" ;;
    PAL-ENSV) GEN_SUB="gen.pal-ensv"; TITLE_ID="TDWN0003A"; CONTENT_ID="IV0000-TDWN0003A_00-TAKEDAWNBO3PS4AU" ;;
    *) echo "Invalid region: $REGION"; exit 1 ;;
esac

BUILD_DIR="$ROOT/build-ps4-vk"
STAGE_DIR="$BUILD_DIR/pkg-stage"
OUT_DIR="$ROOT/dist/ps4"

if [[ $CLEAN -eq 1 ]]; then
    rm -rf "$BUILD_DIR"
fi

echo "==> [1/4] Configuring CMake with ps4-kit + Mesa 26.0.8 RADV ($REGION, stub=$STUB)..."
OPENORBIS="$TOOLCHAIN" PS4_SYSROOT="$PS4_SYSROOT" \
cmake -S "$ROOT" -B "$BUILD_DIR" -G Ninja \
    -DCMAKE_TOOLCHAIN_FILE="$PS4_KIT/toolchain/ps4-kit-toolchain.cmake" \
    -DOPENORBIS="$TOOLCHAIN" \
    -DPS4_SYSROOT="$PS4_SYSROOT" \
    -DPS4=ON \
    -DPS4_KIT_NETFS=OFF \
    -DCMAKE_BUILD_TYPE=Release \
    -DBO3_REGION="$REGION" \
    -DBO3_PS4_STUB_XBE="$STUB" \
    -DBO3_BIN_DIR="$BUILD_DIR/bin"

echo "==> [2/4] Building PS4 ELF + eboot.bin (Mesa RADV Vulkan 1.3)..."
ninja -C "$BUILD_DIR" burnout3_eboot

EBOOT_PATH="$BUILD_DIR/src/game/burnout3_eboot/eboot.bin"
if [[ ! -f "$EBOOT_PATH" ]]; then
    echo "ERROR: Expected eboot.bin at $EBOOT_PATH"
    exit 1
fi

echo "==> [3/4] Staging param.sfo, icon0.png, and sce_module PRXs..."
rm -rf "$STAGE_DIR"
mkdir -p "$STAGE_DIR/sce_sys/about" "$STAGE_DIR/sce_module" "$OUT_DIR"
cp "$EBOOT_PATH" "$STAGE_DIR/eboot.bin"
cp "$TOOLCHAIN/samples/piglet/sce_sys/about/right.sprx" "$STAGE_DIR/sce_sys/about/right.sprx"
cp "$TOOLCHAIN/samples/piglet/sce_module/libc.prx"      "$STAGE_DIR/sce_module/libc.prx"
cp "$TOOLCHAIN/samples/piglet/sce_module/libSceFios2.prx" "$STAGE_DIR/sce_module/libSceFios2.prx"

if python3 -c "import resvg_py" 2>/dev/null; then
    python3 - "$ROOT/assets/icon/takedawn.svg" "$STAGE_DIR/sce_sys/icon0.png" <<'PY'
import sys, resvg_py
png = resvg_py.svg_to_bytes(svg_path=sys.argv[1], width=512, height=512)
with open(sys.argv[2], "wb") as f:
    f.write(png)
PY
elif command -v rsvg-convert >/dev/null 2>&1; then
    rsvg-convert -w 512 -h 512 "$ROOT/assets/icon/takedawn.svg" -o "$STAGE_DIR/sce_sys/icon0.png"
else
    cp "$TOOLCHAIN/samples/piglet/sce_sys/icon0.png" "$STAGE_DIR/sce_sys/icon0.png"
fi

SFO="$STAGE_DIR/sce_sys/param.sfo"
"$HOST_BIN/PkgTool.Core" sfo_new "$SFO"
"$HOST_BIN/PkgTool.Core" sfo_setentry "$SFO" APP_TYPE           --type Integer --maxsize 4   --value 1
"$HOST_BIN/PkgTool.Core" sfo_setentry "$SFO" APP_VER            --type Utf8    --maxsize 8   --value "01.00"
"$HOST_BIN/PkgTool.Core" sfo_setentry "$SFO" ATTRIBUTE          --type Integer --maxsize 4   --value 2
"$HOST_BIN/PkgTool.Core" sfo_setentry "$SFO" CATEGORY           --type Utf8    --maxsize 4   --value "gd"
"$HOST_BIN/PkgTool.Core" sfo_setentry "$SFO" FORMAT             --type Utf8    --maxsize 4   --value "obs"
"$HOST_BIN/PkgTool.Core" sfo_setentry "$SFO" CONTENT_ID         --type Utf8    --maxsize 48  --value "$CONTENT_ID"
"$HOST_BIN/PkgTool.Core" sfo_setentry "$SFO" DOWNLOAD_DATA_SIZE --type Integer --maxsize 4   --value 0
"$HOST_BIN/PkgTool.Core" sfo_setentry "$SFO" SYSTEM_VER         --type Integer --maxsize 4   --value 0
"$HOST_BIN/PkgTool.Core" sfo_setentry "$SFO" TITLE              --type Utf8    --maxsize 128 --value "Takedawn (Burnout 3)"
"$HOST_BIN/PkgTool.Core" sfo_setentry "$SFO" TITLE_ID           --type Utf8    --maxsize 12  --value "$TITLE_ID"
"$HOST_BIN/PkgTool.Core" sfo_setentry "$SFO" VERSION            --type Utf8    --maxsize 8   --value "01.00"

echo "==> [4/4] Building PS4 PKG ($CONTENT_ID.pkg)..."
(
    cd "$STAGE_DIR"
    "$HOST_BIN/create-gp4" \
        -out pkg.gp4 \
        --content-id="$CONTENT_ID" \
        --files "eboot.bin sce_sys/about/right.sprx sce_sys/param.sfo sce_sys/icon0.png sce_module/libc.prx sce_module/libSceFios2.prx"
    "$HOST_BIN/PkgTool.Core" pkg_build pkg.gp4 "$OUT_DIR"
)

PKG_PATH="$OUT_DIR/$CONTENT_ID.pkg"
ls -lh "$STAGE_DIR/eboot.bin" "$PKG_PATH"
echo "==> Done! Installable PS4 package: $PKG_PATH"
