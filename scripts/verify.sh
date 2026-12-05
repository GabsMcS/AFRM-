#!/usr/bin/env bash
# verify.sh - portable verification run on Linux (GCC, Clang, gcovr, Valgrind).
# Compiles the SAME AFRMTests.cpp used by Visual Studio against CppUnitTest.h in
# this folder. Run from the repository root: bash scripts/verify.sh
set -u
ROOT=$(pwd); B=$ROOT/build-verify; rm -rf "$B"; mkdir -p "$B"
WARN="-std=c++20 -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror"
TESTDEF='-DAFRM_TEST_SOURCE="../AFRMTests/AFRMTests.cpp"'
INC="-Iscripts -iquote AFRMTests"
V2=""; grep -q assessFlight AFRM/afrm.h && V2="-DAFRM_V2"
rule() { printf '\n=== %s ===\n' "$1"; }

rule "Toolchain"; g++ --version | head -1; clang++ --version | head -1; valgrind --version; uname -sr
rule "Version under test"; git describe --tags --always --dirty 2>/dev/null

rule "Unit tests: GCC with AddressSanitizer and UndefinedBehaviorSanitizer"
g++ $WARN -g -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer $INC $TESTDEF scripts/run_tests.cpp -o "$B/test_san" && "$B/test_san" | tail -1

rule "Unit tests: Clang"
clang++ -std=c++20 -Wall -Wextra -Wpedantic -Wconversion -Wshadow -g $INC $TESTDEF scripts/run_tests.cpp -o "$B/test_clang" && "$B/test_clang" | tail -1

rule "Structural coverage of AFRM/afrm.h (GCC, gcovr)"
mkdir -p "$B/cov"; g++ -std=c++20 --coverage -O0 -g -fno-inline $INC $TESTDEF scripts/run_tests.cpp -o "$B/cov/test_cov" && "$B/cov/test_cov" >/dev/null
gcovr -r . --object-directory "$B/cov" --filter 'AFRM/afrm.h' --exclude-throw-branches --txt 2>/dev/null | grep -E 'afrm.h'
gcovr -r . --object-directory "$B/cov" --filter 'AFRM/afrm.h' --exclude-throw-branches --txt-metric branch --txt 2>/dev/null | grep -E 'afrm.h'

rule "Mutation test"
python3 scripts/mutation_test.py AFRM/afrm.h AFRMTests/AFRMTests.cpp scripts

rule "Exact-arithmetic boundary oracle"
g++ -std=c++20 -O2 $V2 scripts/boundary_driver.cpp -o "$B/driver" && python3 scripts/boundary_oracle.py "$B/driver" 200000

if [ -n "$V2" ] && git cat-file -e v1.0.0:AFRM/afrm.h 2>/dev/null; then
    rule "Back-to-back comparison with v1.0.0"
    git show v1.0.0:AFRM/afrm.h | sed '/#pragma once/d; /#include/d' > "$B/v1_afrm.h"
    g++ -std=c++20 -O2 -DAFRM_V1_HEADER="\"$B/v1_afrm.h\"" scripts/back_to_back.cpp -o "$B/b2b" && "$B/b2b"
fi

rule "Valgrind memcheck on the application"
g++ -std=c++20 -O1 -g AFRM/AFRM.cpp -o "$B/app" && valgrind --leak-check=full --error-exitcode=9 "$B/app" 2>&1 >/dev/null | grep -E 'ERROR SUMMARY|All heap|in use at exit' | sed 's/==[0-9]*== //'

rule "Static analysis: clang-tidy"
clang-tidy AFRM/AFRM.cpp --quiet --checks='-*,bugprone-*,cert-*,clang-analyzer-*,misc-*,performance-*,-bugprone-easily-swappable-parameters,-misc-include-cleaner,-misc-use-anonymous-namespace,-cert-err58-cpp' -- -std=c++20 2>/dev/null | grep -cE 'warning:|error:' | sed 's/^/findings: /'

rule "Profiling"
g++ -std=c++20 -O2 $V2 scripts/benchmark.cpp -o "$B/bench" && "$B/bench"
g++ -std=c++20 -O2 -g AFRM/AFRM.cpp -o "$B/app_prof"
( cd "$B"; valgrind --tool=callgrind --callgrind-out-file=cg.out ./app_prof >/dev/null 2>cg.log; callgrind_annotate --inclusive=yes cg.out 2>/dev/null | grep -E 'PROGRAM TOTALS|\bmain\b|assessFlight|validateScenario|isFuelSafe|calculate' | head -8
  valgrind --tool=massif --massif-out-file=ms.out ./app_prof >/dev/null 2>&1; ms_print ms.out | grep -E '^ *[0-9]+ +[0-9,]+ +[0-9,]+' | awk '{gsub(",","",$3); if($3+0>m)m=$3+0} END{print "peak heap bytes:", m}' )
rule "Done"
