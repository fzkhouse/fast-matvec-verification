#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
make -C "$ROOT" all >/dev/null

# Check all published binaries and generate coherent fixtures independently
# of the historical private data tree.
for bin in falcon-reference falcon-baseline kyber-reference kyber-baseline \
           dilithium-reference dilithium-baseline dilithium5-gen \
           dilithium2-reference dilithium2-baseline dilithium2-gen kyber-gen \
           rpt-reference rpt-baseline; do
  [[ -x "$ROOT/build/$bin" ]]
done

TMPDIR_TEST="$(mktemp -d)"
trap 'rm -rf "$TMPDIR_TEST"' EXIT
for mode in 2 5; do
  scheme="dilithium${mode}"
  if [[ "$mode" == 5 ]]; then
    ref="$ROOT/build/dilithium-reference"
    base="$ROOT/build/dilithium-baseline"
    gen="$ROOT/build/dilithium5-gen"
  else
    ref="$ROOT/build/dilithium2-reference"
    base="$ROOT/build/dilithium2-baseline"
    gen="$ROOT/build/dilithium2-gen"
  fi
  mkdir -p "$TMPDIR_TEST/$scheme"
  "$gen" 32 19 256 "$TMPDIR_TEST/$scheme" >/dev/null
  suffix=0032
  "$ref" "$TMPDIR_TEST/$scheme/mat_z_${suffix}.txt" \
      "$TMPDIR_TEST/$scheme/mat_u_${suffix}.txt" "$TMPDIR_TEST/$scheme/table_${suffix}.txt" | grep -q 'result=PASS'
  "$base" "$TMPDIR_TEST/$scheme/mat_z_${suffix}.txt" \
      "$TMPDIR_TEST/$scheme/mat_u_${suffix}.txt" "$TMPDIR_TEST/$scheme/mat_A_${suffix}.txt" \
      "$TMPDIR_TEST/$scheme/table_${suffix}.txt" | grep -q 'result=PASS'
done

"$ROOT/run.sh" --help >/dev/null
python3 "$ROOT/tools/check_line_endings.py"
"$ROOT/run.sh" --scheme dilithium5 --impl both --rows 8 --runs 1 \
  --data-root "$ROOT/data/examples/dilithium5" --out "$TMPDIR_TEST/example.csv" >/dev/null
python3 - "$TMPDIR_TEST/example.csv" <<'PY'
import csv
import sys
from pathlib import Path

path = Path(sys.argv[1])
assert b"\r" not in path.read_bytes(), "CSV must use LF"
with path.open(newline="", encoding="utf-8") as f:
    rows = list(csv.DictReader(f))
assert len(rows) == 2
assert {row["implementation"] for row in rows} == {"reference", "baseline"}
assert all(row["rows"] == "8" and row["pass_count"] == "1" for row in rows)
PY
for scheme in falcon512 falcon1024 kyber512 kyber1024 dilithium2 dilithium5 rpt; do
  python3 "$ROOT/tools/generate_fixtures.py" --scheme "$scheme" --rows 8 \
    --out "$TMPDIR_TEST/generated-$scheme" >/dev/null
  "$ROOT/run.sh" --scheme "$scheme" --impl both --rows 8 --runs 1 \
    --data-root "$TMPDIR_TEST/generated-$scheme" --out "$TMPDIR_TEST/$scheme.csv" >/dev/null
  python3 - "$TMPDIR_TEST/$scheme.csv" "$scheme" <<'PY'
import csv
import sys

with open(sys.argv[1], newline="", encoding="utf-8") as f:
    rows = list(csv.DictReader(f))
assert len(rows) == 2
assert {row["implementation"] for row in rows} == {"reference", "baseline"}
assert all(row["scheme"] == sys.argv[2] and row["rows"] == "8"
           and row["pass_count"] == "1" for row in rows)
PY
  echo "$scheme: generated fixtures passed reference and baseline"
done
# RP Test reports computation success even when rejecting: test actual decisions.
for bin in rpt-reference rpt-baseline; do
  data="$TMPDIR_TEST/generated-rpt"
  "$ROOT/build/$bin" "$data/mat_B_8.txt" "$data/vec_zu_8.txt" \
    "$data/mat_C_8.txt" "$data/mat_ro_8.txt" 50 | grep -q 'decision=ACCEPT'
done
python3 - "$TMPDIR_TEST/generated-rpt/vec_zu_8.txt" <<'PY'
from pathlib import Path
import sys
p = Path(sys.argv[1])
lines = p.read_text().splitlines()
u = [int(x) for x in lines[1].split()]
u[0] += 1000
with p.open("w", encoding="utf-8", newline="\n") as f:
    f.write(lines[0] + "\n" + " ".join(map(str, u)) + "\n")
PY
for bin in rpt-reference rpt-baseline; do
  "$ROOT/build/$bin" "$data/mat_B_8.txt" "$data/vec_zu_8.txt" \
    "$data/mat_C_8.txt" "$data/mat_ro_8.txt" 50 | grep -q 'decision=REJECT'
done
if "$ROOT/run.sh" --scheme rpt --impl both --rows 8 --runs 1 \
    --data-root "$data" --out "$TMPDIR_TEST/rpt-rejected.csv" >/dev/null 2>&1; then
  echo "RP Test rejected input must not be counted as a successful benchmark" >&2
  exit 1
fi
echo "RP Test valid/modified-input decisions passed"
echo "published binaries and Dilithium-2/-5 fixtures passed"
