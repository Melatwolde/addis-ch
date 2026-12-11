#!/usr/bin/env bash
set -euo pipefail

# Usage: scripts/profile.sh <build-dir> <graph.txt> [query-count] [seed]
# Runs the same reproducible workload under perf and cachegrind. Install perf
# and valgrind through the host package manager; neither is a build dependency.

if [[ $# -lt 2 || $# -gt 4 ]]; then
  echo "usage: $0 <build-dir> <graph.txt> [query-count=1000] [seed=1]" >&2
  exit 2
fi

build_dir=$1
graph=$2
queries=${3:-1000}
seed=${4:-1}
benchmark="${build_dir}/addis_ch_benchmark"

if [[ ! -x "$benchmark" ]]; then
  echo "missing benchmark: $benchmark" >&2
  exit 2
fi

mkdir -p profile-out
perf record --call-graph dwarf -o profile-out/perf.data -- \
  "$benchmark" "$graph" "$queries" "$seed"
perf report --stdio -i profile-out/perf.data | tee profile-out/perf-report.txt

valgrind --tool=cachegrind --cachegrind-out-file=profile-out/cachegrind.out \
  "$benchmark" "$graph" "$queries" "$seed" > profile-out/benchmark.txt
cg_annotate profile-out/cachegrind.out | tee profile-out/cachegrind-report.txt
