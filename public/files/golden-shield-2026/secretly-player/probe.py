#!/usr/bin/env python3
"""Probe the cover-name format string: dump stack slots via %lx."""
import sys
from harness import Target

fmt = sys.argv[1] if len(sys.argv) > 1 else "|%lx" * 12

t = Target(log="run/probe.log")
try:
    pre = t.read_until("cover name> ").decode("latin1")
    for line in pre.splitlines():
        if "sealed directive" in line or "nonce" in line:
            print(line.strip())
    t.sendline(fmt)
    out = t.read_until("dossier hex> ").decode("latin1")
    print("--- fmt: %r" % fmt)
    for line in out.splitlines():
        if "activity log" in line:
            print(line.strip())
finally:
    t.close()
