#!/usr/bin/env bash
# Builds bin/<arch>/delogomod.dll on Linux: clang targeting the MSVC ABI, with the
# MSVC SDK that cargo-xwin (or xwin) unpacks. MinGW cannot be used, because the
# AviSynth C++ interface relies on the MSVC ABI.
#   ./build-linux-cross.sh [x64|x86]     XWIN=<SDK folder> to use another SDK
# The x86 libraries are not in cargo-xwin's default cache. To fetch them:
#   XWIN_ARCH=x86 XWIN_CACHE_DIR=<dir> cargo xwin cache xwin   -> XWIN=<dir>/xwin
set -euo pipefail
cd "$(dirname "$0")"
XWIN="${XWIN:-$HOME/.cache/cargo-xwin/xwin}"
ARCH="${1:-x64}"
case "$ARCH" in
  x64) TARGET=x86_64-pc-windows-msvc LIB=x86_64 FLAGS=() ;;
  x86) TARGET=i686-pc-windows-msvc LIB=x86 FLAGS=(/clang:-msse2 /clang:-mfpmath=sse) ;;
  *) echo "usage: $0 [x64|x86]" >&2; exit 1 ;;
esac
OBJ="$(mktemp -d)"
trap 'rm -rf "$OBJ"' EXIT
mkdir -p "bin/$ARCH"
# The error messages are CP932 bytes, which clang passes through unchanged.
CL=(clang --driver-mode=cl --target=$TARGET
  /nologo /std:c++17 /O2 /MT /EHsc /W4 /DNDEBUG "${FLAGS[@]}"
  -Wno-invalid-source-encoding -Wno-unknown-pragmas -Wno-unused-parameter
  /imsvc "$XWIN/crt/include" /imsvc "$XWIN/sdk/include/ucrt"
  /imsvc "$XWIN/sdk/include/um" /imsvc "$XWIN/sdk/include/shared")
# One kernel for each instruction set, see kernel_simd.inl.
for v in sse41:sse4.1 avx:avx avx2:avx2; do
  "${CL[@]}" "/clang:-m${v#*:}" /clang:-ffp-contract=off /c "delogomod/kernel_${v%:*}.cpp" "/Fo$OBJ/kernel_${v%:*}.obj"
done
"${CL[@]}" -fuse-ld=lld delogomod/delogo.cpp delogomod/kernel.cpp "$OBJ"/kernel_{sse41,avx,avx2}.obj /LD "/Fo$OBJ/" "/Febin/$ARCH/delogomod.dll" \
  /link "/libpath:$XWIN/crt/lib/$LIB" "/libpath:$XWIN/sdk/lib/ucrt/$LIB" \
  "/libpath:$XWIN/sdk/lib/um/$LIB" kernel32.lib /noimplib
