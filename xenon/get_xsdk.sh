#!/bin/bash
# Set up xsdk's 360 shader compiler (xsc) on this PC, for the test every_360_shader_compiles_with_the_real_xsc.
# Just the PC library (build/host/libxsc.so), not the 360 toolchain. Into /tmp/xsdk_dl/xsdk unless given a folder.
#   bash xenon/get_xsdk.sh [folder]
set -e
D="${1:-/tmp/xsdk_dl}"; mkdir -p "$D"
[ -d "$D/xsdk/.git" ] || git clone -q --depth 1 https://github.com/xenosworks/xsdk.git "$D/xsdk"
make -C "$D/xsdk" build/host/libxsc.so -j"$(nproc)" >/dev/null
echo "xsdk ready: $D/xsdk (xsdk $(git -C "$D/xsdk" log -1 --format=%h))"
