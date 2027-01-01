#!/usr/bin/env python3
"""Plays the part of the desktop's file window (WINE_FILE_DIALOG): answers Wine with what a person would do. FILE_WINDOW_SAY has the answers."""
import os, sys
log = open(os.environ["FILE_WINDOW_LOG"], "a", encoding="utf-8")
say = lambda *a: (sys.stdout.write("\t".join(a) + "\n"), sys.stdout.flush())
answers = [a.split("|") for a in os.environ["FILE_WINDOW_SAY"].split(";")]
def step():
    while answers:
        a = answers.pop(0)
        say(*a)
        if a[0] not in ("file", "name"):    # the rest waits for "done", or for the end
            return
for line in sys.stdin:
    f = line.rstrip("\n").split("\t")
    print(" ".join(f).strip(), file=log, flush=True)
    if f[0] == "folder":
        say("ready", f[1], "same")
    elif f[0] in ("show", "done", "reject"):
        step()
    elif f[0] == "ask":
        say("answer", "1")
    elif f[0] == "close":
        break
