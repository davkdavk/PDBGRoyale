#!/usr/bin/env python3
"""Pub Dick's BG online: pubdicksbg-server and two headless games (--sim --brconnect). About 80 seconds (it runs in real time).

    make pubdicksbg pubdicksbg-server && python3 tests/br_net_tests.py
"""
import json, os, subprocess, sys, tempfile, time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
GAME, SERVER = os.path.join(ROOT, "pubdicksbg"), os.path.join(ROOT, "pubdicksbg-server")
PORT = "27139"
fails = 0


def check(name, ok, detail=""):
    global fails
    print(("PASS " if ok else "FAIL ") + name + ("" if ok else "   " + str(detail)))
    if not ok:
        fails += 1


srv = subprocess.Popen([SERVER, "--port", PORT, "--lobby", "3", "--ready", "1", "--seed", "7"], stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
time.sleep(0.5)
games = []
for name in ("ALICE", "BOB"):
    env = dict(os.environ, HOME=tempfile.mkdtemp())
    games.append(subprocess.Popen([GAME, "--sim", "--brconnect", "127.0.0.1:" + PORT, "--brready", "--footai", "--name", name, "--skip", "4200"],
                                  stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, text=True, env=env))
# (the two games stop a moment apart: counts that change every second are compared with some room)
out = [json.loads(g.communicate(timeout=400)[0].strip().splitlines()[-1]) for g in games]
srv.terminate(); log = srv.communicate(timeout=10)[0]
a, b = out
check("both joined and are in the match", a["connected"] == 1 and b["connected"] == 1 and a["matches"] == 1 and b["matches"] == 1, (a["matches"], b["matches"]))
check("the same match (the server's seed) on both", a["seed"] == b["seed"] != 0, (a["seed"], b["seed"]))
check("a place each, the first two", sorted([a["mySlot"], b["mySlot"]]) == [0, 1], (a["mySlot"], b["mySlot"]))
check("25 places: two people and 23 bots", a["srvPlayers"] == 25 and "2 people and 23 bots" in log, a["srvPlayers"])
check("one game runs the bots", a["hosting"] + b["hosting"] == 1, (a["hosting"], b["hosting"]))
check("everyone out of the plane on both", a["jumped"] == b["jumped"] == 25, (a["jumped"], b["jumped"]))
check("the others move on both screens", a["remoteMoves"] > 500 and b["remoteMoves"] > 500, (a["remoteMoves"], b["remoteMoves"]))
check("the same count standing on both", abs(a["alive"] - b["alive"]) <= 3 and a["alive"] < 25, (a["alive"], b["alive"]))
check("the same crates open on both", abs(a["cratesOpened"] - b["cratesOpened"]) <= 6 and a["cratesOpened"] > 10, (a["cratesOpened"], b["cratesOpened"]))
check("the bots armed themselves from crates the server gave them", max(a["armed"], b["armed"]) >= 5, (a["armed"], b["armed"]))
check("fights across the network: someone downed", "downed by" in log, log[-400:])
print("\n%d failed" % fails if fails else "\nall passed")
sys.exit(1 if fails else 0)
