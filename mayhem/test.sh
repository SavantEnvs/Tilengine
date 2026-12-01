#!/usr/bin/env bash
#
# mayhem/test.sh — RUN Tilengine's known-answer selftest (built by mayhem/build.sh with normal flags).
# exit 0 = pass. Upstream ships no automated tests (test/ is an SDL window demo), so the oracle is
# mayhem/selftest.c: it loads upstream's sample assets (TMX tilemaps + TSX tilesets, PNG, json/txt
# sprite atlases, an SQX sequence pack) through the public API, renders frames, and prints measured
# values (dimensions, tile counts, pixel/frame hashes); each expected line in
# mayhem/selftest.expected is one test case. PATCH-grade oracle: after an agent patches the source, the grader
# rebuilds (build.sh) then runs this. DELETE this file if the repo has no meaningful tests.
#
# IMPORTANT:
#  * Must assert BEHAVIOR/OUTPUT, not just exit status. The oracle has to check asserted values /
#    golden-output diffs / known-answer results — so a PATCH that "fixes" a bug by making the program
#    exit(0) (or any no-op) FAILS here. Running inputs and checking only "exit 0 / didn't crash" is
#    NOT a functional test (it's trivially reward-hackable) — use the project's real assertion suite.
#  * Do NOT build here — mayhem/build.sh already compiled the test suite (with the project's normal
#    flags). This script only RUNS the pre-built tests and reports counts. If the test runner is
#    missing, that's a build.sh bug — fail loudly rather than silently rebuilding.
#  * REQUIRED OUTPUT — a CTRF (https://ctrf.io) summary so Mayhem/the PATCH grader reads the counts:
#      - writes a CTRF JSON report to ${CTRF_REPORT:-$SRC/ctrf-report.json}, and
#      - prints a one-line `CTRF {...}` marker to stdout (same JSON, compact).
#    Only `results.summary` (with tests/passed/failed/pending/skipped/other) is required.
#    Use the emit_ctrf helper below; it computes tests = passed+failed+skipped and sets the exit
#    code (0 iff failed==0). Map your framework's output to passed/failed/skipped.
set -uo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
: "${MAYHEM_JOBS:=$(nproc)}"   # build parallelism; env-overridable, falls back to nproc (use -j"$MAYHEM_JOBS")
cd "$SRC"

# emit_ctrf <tool> <passed> <failed> [skipped] [pending] [other]
# Writes a CTRF report (file + stdout `CTRF {...}` marker) and returns non-zero iff failed>0.
emit_ctrf() {
  local tool="$1" passed="$2" failed="$3" skipped="${4:-0}" pending="${5:-0}" other="${6:-0}"
  local tests=$(( passed + failed + skipped + pending + other ))
  cat > "${CTRF_REPORT:-$SRC/ctrf-report.json}" <<JSON
{
  "results": {
    "tool": { "name": "$tool" },
    "summary": {
      "tests": $tests,
      "passed": $passed,
      "failed": $failed,
      "pending": $pending,
      "skipped": $skipped,
      "other": $other
    }
  }
}
JSON
  printf 'CTRF {"results":{"tool":{"name":"%s"},"summary":{"tests":%d,"passed":%d,"failed":%d,"pending":%d,"skipped":%d,"other":%d}}}\n' \
    "$tool" "$tests" "$passed" "$failed" "$pending" "$skipped" "$other"
  [ "$failed" -eq 0 ]
}

RUNNER="$SRC/mayhem/out/tln_selftest"
EXPECTED="$SRC/mayhem/selftest.expected"
if [ ! -x "$RUNNER" ]; then
  echo "test.sh: $RUNNER missing - mayhem/build.sh must build it" >&2
  emit_ctrf "tln-selftest" 0 1 0
  exit 1
fi
actual="$("$RUNNER" "$SRC/samples/assets" 2>&1)"
passed=0 failed=0
while IFS= read -r want; do
  [ -n "$want" ] || continue
  key="${want%% *}"
  got="$(printf '%s\n' "$actual" | awk -v k="$key" '$1 == k { print; exit }')"
  if [ "$got" = "$want" ]; then
    passed=$((passed + 1))
  else
    failed=$((failed + 1))
    echo "FAIL $key: expected '$want', got '${got:-<missing>}'"
  fi
done < "$EXPECTED"
emit_ctrf "tln-selftest" "$passed" "$failed" 0
