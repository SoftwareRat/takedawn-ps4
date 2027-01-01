# CMake cross-compilation toolchain for PlayStation 4 (OpenOrbis PS4 Toolchain)
#
# Usage:
#   cmake -B build-ps4 -DCMAKE_TOOLCHAIN_FILE=cmake/openorbis-ps4.cmake \
#         -DBO3_REGION=NTSC-U -G Ninja

set(CMAKE_SYSTEM_NAME FreeBSD)
set(CMAKE_SYSTEM_PROCESSOR x86_64)
set(PS4 TRUE CACHE BOOL "Building for PlayStation 4 (OpenOrbis)" FORCE)
set(ORBIS TRUE CACHE BOOL "Building for PlayStation 4 (Orbis OS)" FORCE)

if(DEFINED ENV{OO_PS4_TOOLCHAIN} AND NOT "$ENV{OO_PS4_TOOLCHAIN}" STREQUAL "")
    set(OO_PS4_TOOLCHAIN "$ENV{OO_PS4_TOOLCHAIN}" CACHE PATH "OpenOrbis PS4 Toolchain root")
else()
    set(OO_PS4_TOOLCHAIN "/opt/OpenOrbis-PS4-Toolchain" CACHE PATH "OpenOrbis PS4 Toolchain root")
endif()

if(NOT EXISTS "${OO_PS4_TOOLCHAIN}/link.x")
    message(FATAL_ERROR "OpenOrbis PS4 Toolchain not found at '${OO_PS4_TOOLCHAIN}'. Set OO_PS4_TOOLCHAIN.")
endif()

# Locate LLVM clang / clang++ / ld.lld / llvm-ar (prefer Homebrew LLVM on macOS)
set(_oo_llvm_hints
    /opt/homebrew/opt/llvm/bin
    /usr/local/opt/llvm/bin
    /opt/homebrew/opt/llvm@18/bin
    /usr/bin
)

find_program(OO_CLANG   NAMES clang   HINTS ${_oo_llvm_hints} REQUIRED)
find_program(OO_CLANGXX NAMES clang++ HINTS ${_oo_llvm_hints} REQUIRED)
find_program(OO_LLD     NAMES ld.lld  HINTS ${_oo_llvm_hints} REQUIRED)
find_program(OO_AR      NAMES llvm-ar ar HINTS ${_oo_llvm_hints} REQUIRED)
find_program(OO_RANLIB  NAMES llvm-ranlib ranlib HINTS ${_oo_llvm_hints} REQUIRED)

set(CMAKE_C_COMPILER   "${OO_CLANG}")
set(CMAKE_CXX_COMPILER "${OO_CLANGXX}")
set(CMAKE_LINKER       "${OO_LLD}")
set(CMAKE_AR           "${OO_AR}" CACHE FILEPATH "Archiver" FORCE)
set(CMAKE_RANLIB       "${OO_RANLIB}" CACHE FILEPATH "Ranlib" FORCE)

# Cross-compiling: don't try to link/run host test executables during configure
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

set(CMAKE_SYSROOT "${OO_PS4_TOOLCHAIN}")
set(CMAKE_FIND_ROOT_PATH "${OO_PS4_TOOLCHAIN}")
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)

# Target triple and OpenOrbis compile flags
# -march=btver2 targets PS4's AMD Jaguar (x86-64 + AVX/BMI/F16C, no FMA3)
set(_oo_common_flags
    "--target=x86_64-pc-freebsd12-elf"
    "-march=btver2"
    "-fPIC"
    "-funwind-tables"
    "-ffp-contract=off"
    "-fshort-wchar"
    "-D__ORBIS__=1"
    "-DPS4=1"
    "-D_GNU_SOURCE=1"
    "-include \"${CMAKE_CURRENT_LIST_DIR}/../../xboxrecomp/src/platform/ps4_compat.h\""
    "-isysroot \"${OO_PS4_TOOLCHAIN}\""
    "-isystem \"${OO_PS4_TOOLCHAIN}/include\""
    "-isystem \"${OO_PS4_TOOLCHAIN}/include/SDL2\""
)
string(JOIN " " _oo_common_str ${_oo_common_flags})

set(CMAKE_C_FLAGS_INIT   "${_oo_common_str}")
set(CMAKE_CXX_FLAGS_INIT "${_oo_common_str} -isystem \"${OO_PS4_TOOLCHAIN}/include/c++/v1\"")

# OpenOrbis links executables directly with ld.lld using link.x and crt1.o.
# --start-group/--end-group resolves mutual static library cycles across xboxrecomp.
set(_oo_sys_libs
    "-L\"${OO_PS4_TOOLCHAIN}/lib\""
    "-lSDL2"
    "-lc"
    "-lm"
    "-lpthread"
    "-lc++"
    "-lc++abi"
    "-lunwind"
    "-lclang_rt.builtins-x86_64"
    "--as-needed"
    "-lkernel"
    "-lSceUserService"
    "-lSceVideoOut"
    "-lSceAudioOut"
    "-lScePad"
    "-lSceSysmodule"
    "-lSceSystemService"
    "-lSceNet"
    "--no-as-needed"
)
string(JOIN " " _oo_sys_libs_str ${_oo_sys_libs})

set(_oo_lld_cmd
    "\"${OO_LLD}\" -m elf_x86_64 -pie -z max-page-size=0x4000 --script \"${CMAKE_CURRENT_LIST_DIR}/ps4-link.x\" --eh-frame-hdr <OBJECTS> -o <TARGET> --start-group <LINK_LIBRARIES> ${_oo_sys_libs_str} --end-group \"${OO_PS4_TOOLCHAIN}/lib/crt1.o\""
)

set(CMAKE_C_LINK_EXECUTABLE   "${_oo_lld_cmd}")
set(CMAKE_CXX_LINK_EXECUTABLE "${_oo_lld_cmd}")

# OpenOrbis has no shared-library runtime dlopen/pthreads discovery needed by CMake
set(CMAKE_THREAD_LIBS_INIT "")
set(CMAKE_HAVE_THREADS_LIBRARY 1)
set(CMAKE_USE_WIN32_THREADS_INIT 0)
set(CMAKE_USE_PTHREADS_INIT 1)
set(THREADS_PREFER_PTHREAD_FLAG OFF)
