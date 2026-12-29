#!/usr/bin/env bash
#
# mayhem/test.sh — RUN upstream's own Catch2 suite (tests/*.cc, built by mayhem/build.sh as /mayhem/vamp_tests).
# The suite asserts values: brute-force oracles for CAPT collision queries, closed-form AABB distances for
# GJK / sphere-polytope, known Halton values, SIMD-vs-scalar agreement. A no-op binary prints no summary,
# which is counted as a failure here.
set -uo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
: "${SRC:=/mayhem}"
cd "$SRC"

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

if [ ! -x "$SRC/vamp_tests" ]; then
  echo "vamp_tests missing: mayhem/build.sh should have built it" >&2
  emit_ctrf catch2 0 1 0
  exit 1
fi

out=$("$SRC/vamp_tests" 2>&1); rc=$?
echo "$out" | tail -n 5
# Catch2 console summary: "All tests passed (A assertions in N test cases)" or
# "test cases: N | P passed | F failed".
if line=$(echo "$out" | grep -E '^All tests passed \(' | tail -1) && [ -n "$line" ]; then
  n=$(echo "$line" | sed -E 's/.* in ([0-9]+) test case.*/\1/')
  emit_ctrf catch2 "$n" 0 0
  exit $?
fi
if line=$(echo "$out" | grep -E '^test cases: ' | tail -1) && [ -n "$line" ]; then
  total=$(echo "$line" | sed -E 's/^test cases: *([0-9]+).*/\1/')
  failed=$(echo "$line" | grep -oE '[0-9]+ failed' | grep -oE '[0-9]+' || echo 0)
  emit_ctrf catch2 $(( total - failed )) "$failed" 0
  exit $?
fi
echo "no Catch2 summary in output" >&2
emit_ctrf catch2 0 1 0
