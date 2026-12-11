#!/usr/bin/env bash
set -euo pipefail

# Usage:
#   scripts/compare_osrm.sh <addis-benchmark> <addis-graph.txt> <queries> <seed> -- <osrm-driver> [args...]
#
# The supplied OSRM driver must consume the same deterministic source/target
# pairs (seed and query count) and print its own latency table. This wrapper
# intentionally does not pretend that AddisCH text-node IDs equal OSRM's
# phantom-node IDs; mapping those IDs is an application-level import concern.

if [[ $# -lt 6 ]]; then
  echo "usage: $0 <addis-benchmark> <addis-graph.txt> <queries> <seed> -- <osrm-driver> [args...]" >&2
  exit 2
fi

benchmark=$1
graph=$2
queries=$3
seed=$4
shift 4
if [[ $1 != "--" ]]; then
  echo "expected -- before OSRM driver command" >&2
  exit 2
fi
shift

mkdir -p comparison-out
"$benchmark" "$graph" "$queries" "$seed" | tee comparison-out/addis_ch.txt
"$@" | tee comparison-out/osrm.txt

echo
echo "=== AddisCH latency rows ==="
awk '/^algorithm/ || /^(Dijkstra|BiDijkstra|A\*|CH)[[:space:]]/' comparison-out/addis_ch.txt
echo "=== OSRM driver report ==="
cat comparison-out/osrm.txt
echo "Saved raw reports to comparison-out/addis_ch.txt and comparison-out/osrm.txt"
