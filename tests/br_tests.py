#!/usr/bin/env python3
"""Pub Dick's BG: the battle royale's own tests. Headless (--sim), no display or sound card needed. About half a minute.

    make && python3 tests/br_tests.py

Each match is the same every run (grng and fixed steps), so these numbers are stable.
"""
import json, os, subprocess, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BIN = os.path.join(ROOT, "pubdicksbg")
fails = 0


def sim(*args):
    out = subprocess.run([BIN, "--sim", "--br", *args], capture_output=True, text=True, timeout=300).stdout.strip().splitlines()
    return json.loads(out[-1])


def check(name, ok, detail=""):
    global fails
    print(("PASS " if ok else "FAIL ") + name + ("" if ok else "   " + detail))
    if not ok:
        fails += 1


# in the plane: everyone aboard, nobody hurt, the zone not moving yet
d = sim("--brtrack", "0", "--seconds", "5")
check("plane: everyone aboard at the start", d["stage"] == 1 and d["jumped"] == 0 and d["alive"] == d["players"] == 25, str(d))
check("plane: crates laid out", d["crates"] >= 150, str(d))

# you, left alone, are thrown out at the far coast and come down on the canopy
d = sim("--brtrack", "0", "--seconds", "75")
check("drop: everyone out of the plane", d["jumped"] == d["players"], str(d))
check("drop: you landed (thrown out at the far coast)", d["myPh"] == 3, str(d))

# a minute and a half in: the bots have landed, opened crates and armed themselves
d = sim("--brtrack", "1", "--seconds", "90")
check("loot: crates opened", d["cratesOpened"] >= 20, str(d))
check("loot: most bots armed", d["armed"] >= max(6, d["alive"] / 2), str(d))   # (0.67: of those standing; fights thin the field sooner since Fog City Fury 4)

# whole matches on each map: the fog closes, a supply drop comes, and it ends with one standing
for t in (0, 1, 5, 4):
    d = sim("--brtrack", str(t), "--footai", "--seconds", "900")
    check(f"match on track {t}: it ends", d["stage"] == 3 and d["state"] == 5, str(d))
    check(f"match on track {t}: one winner", d["winner"] >= 0 and d["alive"] == 1, str(d))
    check(f"match on track {t}: the fog moved and a supply drop came", d["phase"] >= 2 and d["supplies"] >= 1, str(d))
    check(f"match on track {t}: a sensible length", 180 < d["matchT"] < 800, str(d))

# fewer players (the 360's count)
d = sim("--brtrack", "0", "--footai", "--brplayers", "16", "--seconds", "900")
check("16 players: it ends with one standing", d["players"] == 16 and d["winner"] >= 0 and d["alive"] == 1, str(d))

print("\n%d failed" % fails if fails else "\nall passed")
sys.exit(1 if fails else 0)
