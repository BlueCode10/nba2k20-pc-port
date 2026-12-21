#!/bin/bash
# Builds nba2k20.exe with llvm-mingw (x86_64) and a dynarmic built by deps.sh.
# usage: ./build.sh [output exe]      settings: LLVM=<llvm-mingw folder>  DEPS=<folder deps.sh made> (default ./deps)
set -e
R=$(cd "$(dirname "$0")"; pwd); D=${DEPS:-$R/deps}; OUT=${1:-$R/out/nba2k20.exe}
[ -n "$LLVM" ] && export PATH="$LLVM/bin:$PATH"
command -v clang++ >/dev/null || { echo "clang++ not found: set LLVM to your llvm-mingw folder"; exit 1; }
M() { command -v cygpath >/dev/null && cygpath -m "$1" || echo "$1"; }
B=$(M "${DYN_BUILD:-$D/build}"); S=$(M "${DYN_SRC:-$D/dynarmic/src}"); mkdir -p "$R/out" "$(dirname "$OUT")"; cd "$R/src"
L="$B/src/dynarmic/libdynarmic.a $B/externals/mcl/src/libmcl.a $B/externals/fmt/libfmt.a $B/externals/zydis/libZydis.a $B/externals/zydis/zycore/libZycore.a"
clang++ -std=c++20 -O2 -mcx16 -Wno-deprecated-declarations -ffile-prefix-map="$(M "$R")"=. -ffile-prefix-map="$(M "$D")"=deps -I"$S" -c -o "$R/out/nba.o" nba.cpp
windres nba.rc -O coff -o "$R/out/nba.res"
# the exe must not carry the builder's folder names
if strings "$R/out/nba.o" | grep -qiE "users[/\\]${USERNAME:-$USER}"; then echo "a personal folder name got into the build - stopping"; exit 1; fi
clang++ -static -mwindows -o "$OUT" "$R/out/nba.o" "$R/out/nba.res" $L -lws2_32 -lsynchronization -lwinmm -lxinput1_4 -lhid -lsetupapi -lgdiplus -ldwmapi -lcomdlg32 -lshell32 -lole32 -lmfuuid -luuid -lgdi32 -luser32
echo "built $OUT"
