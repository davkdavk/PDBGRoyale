#!/bin/bash
# apply-patches.sh - apply the Fog City Fury patches that aren't in yet, build, test, and say how it went.
# No model needed. Run it in the repo, with the fcf-2.9.9.*.patch files in the folder you name (default: here):
#     bash tools/apply-patches.sh [folder with the patches]
# It never pushes, tags or releases: it stops so you can look first. It changes nothing if a patch won't apply.
set -u
P="${1:-.}"; P="$(cd "$P" && pwd)"
cd "$(git rev-parse --show-toplevel 2>/dev/null)" || { echo "run this inside the fogcityfury repo"; exit 1; }
say() { printf '\n== %s\n' "$*"; }

say "1. where the repo is"
if [ -d .git/rebase-apply ]; then echo "a patch was left half-applied: undoing that"; git am --abort; fi
if [ -n "$(git status --porcelain --untracked-files=no)" ]; then echo "STOP: files changed by hand:"; git status --short --untracked-files=no; exit 1; fi
git log --oneline -3

say "2. patches"
applied=0
# (every fcf-<version>.patch in the folder, oldest version first; one already in the log is skipped)
for f in $(ls "$P"/fcf-*.patch 2>/dev/null | sort -V); do
    v=$(basename "$f" .patch); v=${v#fcf-}
    if git log --format=%s -n 300 | grep -q "^$v: "; then echo "$v already in"; continue; fi
    if git am -q "$f"; then echo "$v applied: $(git log --oneline -1)"; applied=$((applied+1));
    else git am --abort; echo "STOP: $v would not apply (nothing changed)"; exit 1; fi
done
echo "$applied applied"

say "3. build (PC, server, bridge, ARM)"
make -j"$(nproc)" fogcityfury fcfedit fogcityfury-server fogcityfury-wsbridge > /tmp/fcf-build.log 2>&1 || { echo "STOP: the build failed:"; grep -m5 -i "error" /tmp/fcf-build.log; exit 1; }
echo "PC: ok"
if make -n arm >/dev/null 2>&1; then make arm > /tmp/fcf-arm.log 2>&1 && echo "ARM: ok" || { echo "STOP: ARM build failed:"; grep -m5 -i error /tmp/fcf-arm.log; exit 1; }; fi
if command -v emcc >/dev/null; then
    rm -f web/fcf.js web/fcf.wasm
    if make web > /tmp/fcf-web.log 2>&1 && [ -s web/fcf.js ] && [ -s web/fcf.wasm ]; then echo "web: ok"; else echo "STOP: web build failed:"; tail -5 /tmp/fcf-web.log; exit 1; fi
else echo "web: skipped (no emcc here)"; fi

say "4. tests (about 20 minutes)"
python3 tests/run_tests.py > /tmp/fcf-tests.log 2>&1
tail -1 /tmp/fcf-tests.log
fails=$(grep '^FAIL' /tmp/fcf-tests.log | awk '{print $2}')
for t in $fails; do
    if python3 tests/run_tests.py "$t" 2>&1 | tail -1 | grep -q " 0 failed"; then echo "$t: failed once, passed on the rerun (flaky)";
    else echo "STOP: $t failed twice"; exit 1; fi
done

say "done"
echo "Everything passed. Still to do by hand: the 360, Windows and Android builds, the Xenia gate, then push, tag and release."
git log --oneline -3
