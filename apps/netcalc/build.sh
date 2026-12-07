#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
image=manawyrm/fxsdk@sha256:292176e823e272b87b74f3e87b0c2ee26d4ada17abec017e98002c207a456227
out=../../.phase1/netcalc
mkdir -p "$out"
run=$(mktemp -d "$out/build.XXXXXX")
cp CMakeLists.txt main.c net.c net.h icons.py "$run/"
shasum -a 256 CMakeLists.txt main.c net.c net.h icons.py build.sh > "$run/sources.sha256"
docker run --rm --platform linux/arm64 --network none --cap-drop ALL \
  --security-opt no-new-privileges --read-only --tmpfs /tmp \
  --mount "type=bind,source=$(cd "$run" && pwd),target=/work" "$image" sh -ec '
    cd /tmp
    cp /work/* .
    python3 icons.py
    fxsdk build-cg
    fxgxa -d NetCalc.g3a > /work/header.log
    sh-elf-size build-cg/NetCalc
    cp build-cg/NetCalc /work/NetCalc.elf
    cp NetCalc.g3a /work/
  ' 2>&1 | tee "$run/build.log"
head -30 "$run/header.log"
test "$(grep -c '^  OK ' "$run/header.log")" -ge 12
shasum -a 256 "$run/NetCalc.g3a"
