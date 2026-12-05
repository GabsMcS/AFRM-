#!/usr/bin/env python3
"""Simple mutation testing for afrm.h: applies one small fault at a time, rebuilds
the unit tests and records whether any test fails (mutant killed).
usage: mutation_test.py <afrm.h> <AFRMTests.cpp> <shim-dir>"""
import pathlib, re, shutil, subprocess, sys, tempfile
hdr, tests, shim = map(pathlib.Path, map(lambda p: pathlib.Path(p).resolve(), sys.argv[1:4]))
src = hdr.read_text().splitlines(keepends=True)
RULES = [(r">=", ">"), (r"<=", "<"), (r"(?<![<>=!-])<(?![<=])", "<="), (r"(?<![-<>=])>(?![=>])", ">="),
         (r"\|\|", "&&"), (r"&&", "||"), (r" - ", " + "), (r" \+ ", " - "), (r" \* ", " / "), (r" / ", " * "),
         (r"!std::isfinite", "std::isfinite"), (r"\b0\.0\b", "1.0"), (r"\btrue\b", "false"), (r"\bfalse\b", "true")]
muts = []
in_body = False
for i, line in enumerate(src):
    code = line.split("//")[0]
    if re.match(r"\s*(#|struct|enum)", code) or "template" in code or "#include" in code:
        continue
    if re.match(r"\s*inline\s", code):
        continue   # declarations and function signatures
    for pat, rep in RULES:
        for m in re.finditer(pat, code):
            muts.append((i, m.start(), m.end(), rep))
killed, survived, broken = 0, [], 0
with tempfile.TemporaryDirectory() as d:
    d = pathlib.Path(d); (d/"AFRM").mkdir(); (d/"AFRMTests").mkdir()
    shutil.copy(tests, d/"AFRMTests"/"AFRMTests.cpp")
    for f in ("CppUnitTest.h", "run_tests.cpp"):
        shutil.copy(shim/f, d/"AFRMTests"/f)
    (d/"AFRMTests"/"pch.h").write_text("")
    for i, s, e, rep in muts:
        lines = list(src); lines[i] = lines[i][:s] + rep + lines[i][e:]
        (d/"AFRM"/"afrm.h").write_text("".join(lines))
        r = subprocess.run(["g++", "-std=c++20", "-O0", '-DAFRM_TEST_SOURCE="AFRMTests.cpp"', "run_tests.cpp", "-o", "t"],
                           cwd=d/"AFRMTests", capture_output=True)
        if r.returncode:
            broken += 1; continue
        try:
            r = subprocess.run(["./t"], cwd=d/"AFRMTests", capture_output=True, timeout=20)
            ok = r.returncode == 0
        except subprocess.TimeoutExpired:
            ok = False
        if ok: survived.append(f"line {i+1}: {src[i][s:e]} -> {rep} | {src[i].strip()}")
        else: killed += 1
total = killed + len(survived)
print(f"mutants={total} killed={killed} survived={len(survived)} score={100*killed/total:.1f}% (did not compile: {broken})")
print("\n".join(survived))
