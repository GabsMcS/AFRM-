#!/usr/bin/env python3
"""Measures AFRM response time, end-to-end throughput and output determinism.
usage: response_time.py <afrm-exe> <scenarios> [runs]"""
import hashlib, statistics, subprocess, sys, time
exe, scenarios = sys.argv[1], int(sys.argv[2])
runs = int(sys.argv[3]) if len(sys.argv) > 3 else 1000
times, digests = [], set()
for _ in range(runs):
    t0 = time.perf_counter()
    out = subprocess.run([exe], stdout=subprocess.PIPE, check=True).stdout
    times.append(time.perf_counter() - t0)
    digests.add(hashlib.sha256(out).hexdigest())
med = statistics.median(times)
p95 = sorted(times)[int(0.95 * runs)]
print(f"runs={runs} scenarios={scenarios} median_ms={med*1000:.3f} p95_ms={p95*1000:.3f} "
      f"scenarios_per_s={scenarios/med:.0f} distinct_outputs={len(digests)}")
