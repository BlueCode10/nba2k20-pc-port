#!/bin/bash
# Gets and builds dynarmic (azahar-emu fork, A64 only) with this port's patch. Needs git, cmake, ninja, llvm-mingw and Boost headers.
# usage: BOOST=<boost folder> LLVM=<llvm-mingw folder> ./deps.sh
set -e
R=$(cd "$(dirname "$0")"; pwd); D=${DEPS:-$R/deps}; mkdir -p "$D"; cd "$D"
[ -n "$LLVM" ] && export PATH="$LLVM/bin:$PATH"
[ -d dynarmic ] || git clone --recursive https://github.com/azahar-emu/dynarmic.git
cd dynarmic; git checkout a46601580d5512d324104f985b5f0209dc980ddc; git submodule update --init --recursive
git apply --check "$R/patches/dynarmic.patch" 2>/dev/null && git apply "$R/patches/dynarmic.patch" || echo "patch already applied"
cd ..; cmake -S dynarmic -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++ \
  -DCMAKE_CXX_FLAGS="-include stdlib.h -include vector -include algorithm -Wno-error" -DBOOST_ROOT="$BOOST" -DBoost_INCLUDE_DIR="$BOOST" \
  -DDYNARMIC_FRONTENDS=A64 -DDYNARMIC_TESTS=OFF -DDYNARMIC_ENABLE_NO_EXECUTE_SUPPORT=ON -DDYNARMIC_USE_BUNDLED_EXTERNALS=ON -DDYNARMIC_WARNINGS_AS_ERRORS=OFF
cmake --build build
