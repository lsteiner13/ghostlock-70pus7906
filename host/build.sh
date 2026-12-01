#!/usr/bin/env bash
# Build glv8 on Linux/macOS with an ARM cross toolchain.
#   ./build.sh            # default order-1 geometry  -> build/glv8
#   ./build.sh order0     # order-0 (high hit rate)    -> build/glv8_order0
set -euo pipefail
here="$(cd "$(dirname "$0")" && pwd)"
repo="$(dirname "$here")"
cc="${CC:-arm-none-linux-gnueabihf-gcc}"
outdir="${OUTDIR:-$repo/build}"
mkdir -p "$outdir"

flags=(-O2 -g0 -Wall -Wextra -Wno-unused-parameter -Wno-sign-compare
       -static -pthread -fPIE -pie -I"$repo/src")

name="glv8"
if [ "${1:-}" = "order0" ]; then
  flags+=(-DMM_OBJS=8 -DMM_SLAB_SIZE=4096 -DRECLAIM_DATA=3840)
  name="glv8_order0"
fi

out="$outdir/$name"
echo "compiler: $cc"
echo "output  : $out"
"$cc" "${flags[@]}" \
  "$repo/src/gl_root.c" "$repo/src/gl_profile.c" "$repo/src/gl_prop_shim.c" \
  -o "$out"
echo "built $(wc -c < "$out") bytes"
