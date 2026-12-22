#!/usr/bin/env bash
# compile-all.sh - compiles every example for every board of the compile matrix.
#
# Usage: scripts/compile-all.sh [fqbn ...]
#   Without arguments all boards of the matrix are built. The esp32 core that is
#   installed in the arduino-cli data directory is used (CI pins the version);
#   set ARDUINO_CLI to use another binary or ARDUINO_CLI_CONFIG for another config file.
# The same board list is used by .github/workflows/ci.yml.
set -u

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
CLI="${ARDUINO_CLI:-arduino-cli}"
CONFIG_ARGS=()
[ -n "${ARDUINO_CLI_CONFIG:-}" ] && CONFIG_ARGS=(--config-file "$ARDUINO_CLI_CONFIG")

# Boards of the compile matrix (task plan 11.2).
BOARDS=(esp32:esp32:esp32 esp32:esp32:esp32s3 esp32:esp32:esp32c3 esp32:esp32:mPython esp32:esp32:bpi-bit)
[ "$#" -gt 0 ] && BOARDS=("$@")

failed=0
total=0
for fqbn in "${BOARDS[@]}"; do
  for ino in "$ROOT"/examples/*/*.ino; do
    total=$((total + 1))
    name="$(basename "$(dirname "$ino")")"
    # --warnings all = -Wall -Wextra. The build path is per board + example.
    out="$("$CLI" "${CONFIG_ARGS[@]}" compile --fqbn "$fqbn" --library "$ROOT" --warnings all \
        --build-path "${TMPDIR:-/tmp}/superbit-build/$fqbn/$name" "$(dirname "$ino")" 2>&1)"
    status=$?
    # A warning in the library sources (not in the core) counts as a failure.
    warnings="$(echo "$out" | grep -F "$ROOT/" | grep -E "warning:" | head -10)"
    if [ "$status" -eq 0 ] && [ -z "$warnings" ]; then
      echo "OK    $fqbn $name"
    else
      echo "FAIL  $fqbn $name"
      echo "$out" | grep -E "error|warning:" | grep -F "$ROOT/" | head -10
      [ "$status" -ne 0 ] && echo "$out" | tail -5
      failed=$((failed + 1))
    fi
  done
done
echo "$((total - failed))/$total compiled"
[ "$failed" -eq 0 ]
