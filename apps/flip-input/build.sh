#!/usr/bin/env bash
set -euo pipefail
root="$(cd "$(dirname "$0")/../.." && pwd)"
cd "$root"
app=apps/flip-input
core=apps/ecen21/src
image=manawyrm/fxsdk@sha256:292176e823e272b87b74f3e87b0c2ee26d4ada17abec017e98002c207a456227
mkdir -p .phase1/flip-input
work="$(mktemp -d "$root/.phase1/flip-input/build.XXXXXX")"
sources=("$app/CMakeLists.txt" "$app/icons.py" "$app/src/"*.c "$app/src/solver.h"
  "$core/flipflop.c" "$core/flipflop.h" "$app/build.sh")
for source in "${sources[@]}"; do
  mkdir -p "$work/source/$(dirname "$source")"
  cp "$source" "$work/source/$source"
done
(cd "$work/source" && shasum -a 256 "${sources[@]}") > "$work/sources.sha256"

docker run --rm --platform linux/arm64 --network none --cap-drop ALL \
  --security-opt no-new-privileges --read-only --tmpfs /tmp \
  --mount "type=bind,source=$work,target=/work" "$image" sh -ec '
    cp -R /work/source /tmp/source
    cd /tmp/source/apps/flip-input
    fxsdk build-cg
    fxgxa -d FlipIn.g3a > /work/header.log
    sh-elf-size build-cg/FlipIn | tee /work/size.log
    find build-cg -name "*.su" -exec cat {} \; > /work/stack.log
    cp FlipIn.g3a /work/
  ' 2>&1 | tee "$work/build.log"

test "$(awk '/^ *OK / { count++ } END { print count+0 }' "$work/header.log")" -eq 12
(cd "$work" && shasum -a 256 FlipIn.g3a | tee SHA256SUMS)
printf 'Build output: %s\n' "$work"
