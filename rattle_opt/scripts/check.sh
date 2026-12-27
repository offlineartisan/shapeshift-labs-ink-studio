#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
RATTLE_DSP="${RATTLE_DSP:-${RATTLE_DSP:-$HOME/rattle}}"
export RATTLE_BAZEL_DISK_CACHE="${RATTLE_BAZEL_DISK_CACHE:-$HOME/.cache/rattle-bazel-disk-cache}"

cd "$ROOT"

echo "=== 1. Zero-axiom check ==="
if grep -rnE '^\s*(axiom|postulate)\b|proved\s*=\s*False|unproved' base/ opt/ src/ proofs/ 2>/dev/null; then
  echo "ERROR: found axiom or proved = False"
  exit 1
fi

echo "=== 2. Rattle proofs & unit tests (base + opt) ==="
bazel test --override_module=rattle="${RATTLE_DSP:-$HOME/rattle}/rattle" --override_module=rattle_dsp_proofs="${RATTLE_DSP:-$HOME/rattle}/proofs" --disk_cache="$RATTLE_BAZEL_DISK_CACHE" --jobs=2 --nocache_test_results //base:all //opt:all

echo "=== 3. C ABI bridge shared library ==="
bazel build --override_module=rattle="${RATTLE_DSP:-$HOME/rattle}/rattle" --override_module=rattle_dsp_proofs="${RATTLE_DSP:-$HOME/rattle}/proofs" --disk_cache="$RATTLE_BAZEL_DISK_CACHE" --jobs=2 \
  //:shapeshift_labs_ink_studio_bridge //:libshapeshift_labs_ink_studio_rattle.so

echo "=== 4. Duplicate check against dsp_core ==="
python3 "$RATTLE_DSP/docs/dsp/tools/dup_scan.py" --min 2 --extra "$ROOT"

echo "=== 5. Direct C FFI parity harness ==="
mkdir -p build
cp -f bazel-bin/libshapeshift_labs_ink_studio_rattle.so build/
cc -O3 -std=c11 -fno-fast-math -ffp-contract=off -Wall -Wextra \
  -Iinclude harness/test_rattle_ffi.c \
  -Lbuild -Wl,-rpath,"$ROOT/build" -lshapeshift_labs_ink_studio_rattle -lm \
  -o build/test_rattle_ffi
./build/test_rattle_ffi

echo "=== PASS ==="
