#!/usr/bin/env python3
"""Differential test: compares AFRM's floating-point decision at the reserve
boundary with an exact rational-arithmetic oracle.
usage: boundary_oracle.py <driver-exe> [cases] [v1|v2]"""
import random, subprocess, sys
from fractions import Fraction as F
exe = sys.argv[1]; n = int(sys.argv[2]) if len(sys.argv) > 2 else 200000
mode = sys.argv[3] if len(sys.argv) > 3 else "v1"
random.seed(20261104)
cases, expect = [], []
for _ in range(n):
    dist = F(random.randint(1000, 150000), 10)      # 100.0 - 15000.0 km, 1 dp
    burn = F(random.randint(50, 1500), 100)         # 0.50 - 15.00 kg/km, 2 dp
    res = F(random.randint(2000, 100000), 10)       # 200.0 - 10000.0 kg, 1 dp
    req = dist * burn                               # exact, at most 3 dp
    # Exactly on the boundary, or 0.01 kg below it
    below = random.random() < 0.5
    init = req + res - (F(1, 100) if below else 0)
    cases.append(f"{float(init):.3f} {float(dist):.1f} {float(burn):.2f} {float(res):.1f}")
    expect.append("BELOW" if below else "MET")
out = subprocess.run([exe], input="\n".join(cases), capture_output=True, text=True).stdout.split()
assert len(out) == n
false_safe = sum(e == "BELOW" and o == "MET" for e, o in zip(expect, out))
false_warn = sum(e == "MET" and o == "BELOW" for e, o in zip(expect, out))
print(f"cases={n} on_boundary={expect.count('MET')} below={expect.count('BELOW')} "
      f"false_met={false_safe} false_below={false_warn}")
