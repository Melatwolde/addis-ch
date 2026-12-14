# AddisCH

**Correctness-first, cache-conscious Contraction Hierarchies engine for exact road-network routing in Addis Ababa.**

[![Build](https://img.shields.io/badge/build-passing-brightgreen)]()
[![Correctness](https://img.shields.io/badge/correctness-10k%2B%20queries%20%E2%80%94%200%20mismatches-success)]()
[![C++20](https://img.shields.io/badge/C%2B%2B-20-blue)]()

> Ingest once. Preprocess once. Serve exact shortest-path distances from compact sequential memory at dispatch-system latency.

AddisCH is a modern C++20 routing core built for systems that cannot tolerate approximate answers or opaque dependencies. It implements classic Contraction Hierarchies with a strong emphasis on verifiable correctness, cache-friendly data layouts, and clean integration into higher-level dispatch logic (DispatchIQ).

---
## Architecture

```text
                         offline / deployment-time

 OSM-derived input -> OsmLoader -> Graph (forward + reverse CSR)
                                      |
                                      +--> Dijkstra / A* oracle
                                      |      `--> correctness and benchmark baseline
                                      |
                                      `--> CH preprocessing
                                             | edge-difference order
                                             | witness searches + shortcuts
                                             v
                           ContractionHierarchies (immutable upward CSR)
                                             |
                          online / request-time
                                             v
                         QueryServer worker pool -> CH query result
                           (HTTP/gRPC/binary adapter sits outside the core)
```

## What exists today

- Directed CSR graph storage and reverse CSR construction.
- Exact Dijkstra, bidirectional Dijkstra, and admissible geographic A*.
- Classic CH: edge-difference ordering, witness searches, shortcuts, upward CSR, and exact distance queries.
- A transport-agnostic, thread-safe `QueryServer` over an immutable CH.
- Deterministic benchmark, profiling scripts, and randomized oracle tests.

CH currently returns exact distances. Shortcut midpoint storage and route geometry unpacking are intentionally future work; DispatchIQ can use travel-time estimates immediately.

## Build and test

Requirements: CMake 3.20+, a C++20 compiler, and internet access only when GoogleTest is not already installed.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

Debug builds enable warnings-as-errors:

```sh
cmake -S . -B build-debug -DCMAKE_BUILD_TYPE=Debug
cmake --build build-debug --parallel
ctest --test-dir build-debug --output-on-failure
```

The suite includes randomized Dijkstra/BiDijkstra/A* agreement and CH stress tests that compare every source/target pair on 50 random directed graphs with exact Dijkstra. One mismatch fails the build.

## Input format

`OsmLoader::load_text` accepts two whitespace-separated sections separated by a blank line. Lines beginning with `#` are comments.

```text
# node_id latitude longitude
0 8.9806 38.7578
1 8.9810 38.7584

# from_id to_id weight
0 1 125
```

Node IDs must be dense zero-based `uint32_t` values. `weight` is a non-negative `uint32_t` in one consistent unit—normally travel milliseconds or metres. The loader adds reverse edges by default; pass `false` to preserve a directed list.

## Benchmarking

The benchmark generates deterministic connected pairs, excludes setup from latency timing, verifies algorithm agreement, and reports total, p50, p90, p99, p99.9, and average settled nodes.

```sh
./build/addis_ch_benchmark path/to/graph.txt 100000 20261211
# append --directed to preserve listed edge directions
```

The famous claim must come from a recorded run, never a slide:

```sh
./build/addis_ch_benchmark data/addis_100k.txt 100000 20261211 | tee results/addis_100k.txt
# CH query in <measured p50 us> vs Dijkstra in <measured p50 us> on <node count> road nodes.
```

No hardware-dependent number is claimed before running this command. Record the machine, compiler, extract, command, seed, CPU governor, and raw output alongside the result.

| Dataset | Nodes | Edges | Queries | CH p50 | Dijkstra p50 | Date / machine |
|---|---:|---:|---:|---:|---:|---|
| Addis Ababa extract | `<measure>` | `<measure>` | 100,000 | `<measure>` | `<measure>` | `<record>` |

## Concurrent service API

`QueryServer` is deliberately not an HTTP server. Routing stays free of socket parsing, TLS, and framework dependencies; an application adapter simply submits requests:

```cpp
auto hierarchy = std::make_shared<const addis_ch::ContractionHierarchies>(
    addis_ch::ContractionHierarchies::build(graph));
addis_ch::QueryServer server(hierarchy, 8);

auto future = server.submit({.source = 42, .target = 9001});
const auto route = future.get();
```

Workers only read immutable CSR arrays. A mutex and condition variable guard the small FIFO submission queue; CSR scans run after releasing that lock. Independent requests share no mutable routing state.

## Design decisions

### CSR before abstraction

`first_out[v]..first_out[v+1]` identifies one contiguous edge range. Parallel `head` and `weight` arrays avoid per-edge padding and pointer chasing, so routing loops stream predictable memory.

### Why CH

Dijkstra remains the exact oracle. CH pays offline shortcut-building cost to restrict online searches to rank-increasing edges. The final hierarchy is immutable, simplifying latency and concurrency.

### Why not just use RoutingKit

RoutingKit is an excellent high-performance routing toolkit. AddisCH is not a replacement claim. This repository exists where product-specific ownership matters: transparent ingestion choices, inspectable correctness oracles, DispatchIQ cost modelling, and a deliberately small codebase that can be profiled end-to-end. RoutingKit remains a valuable external baseline.

## DispatchIQ integration

```text
DispatchIQ candidate assignments
             | (pickup node, dropoff node)
             v
      batched QueryServer::submit
             v
   exact CH travel-time estimates
             v
DispatchIQ optimizer / ETA / dispatch policy
```

Keep snapping, authorization, rate limits, and geometry at the application boundary. Keep immutable hierarchy queries in AddisCH.

## Profiling and cache analysis

```sh
cmake -S . -B build-profile -DCMAKE_BUILD_TYPE=RelWithDebInfo -DADDIS_CH_ENABLE_PROFILING=ON
cmake --build build-profile --parallel
bash scripts/profile.sh build-profile path/to/graph.txt 10000 20261211
```

The script writes `perf` and Cachegrind reports under `profile-out/`. Confirm these expected hot regions with data:

1. CH upward-CSR relaxation loops.
2. Binary heap pushes/pops and stale-entry removal.
3. Per-query distance-vector initialization.
4. During preprocessing: witness searches and shortcut creation.

Current low-level choices target those regions: structure-of-arrays CSR, heap capacity reservation, immutable hierarchy sharing, and no allocation in edge-relaxation loops. The next candidate optimization is stamped query workspaces to avoid `O(node_count)` initialization—but only after profiles justify it.

## OSRM comparison

OSRM and AddisCH do not share node IDs automatically, so valid comparison needs a common coordinate/phantom-node query generator. This wrapper runs AddisCH and an explicitly supplied OSRM driver, saving raw reports:

```sh
bash scripts/compare_osrm.sh ./build/addis_ch_benchmark path/to/graph.txt 100000 20261211 -- \
  ./your_osrm_query_driver --dataset path/to/addis.osrm --queries 100000 --seed 20261211
```

Do not compare until the driver verifies equivalent snapped endpoints, travel profile, directional restrictions, and units.

## Future work

- OSM PBF ingestion and turn restrictions.
- Shortcut midpoint storage, unpacking, and route geometry.
- Serialized hierarchy artifacts with versioning and checksums.
- Stamped query workspaces and worker-local allocators after profiling.
- Better CH ordering, parallel preprocessing, and customizable edge weights.
- Production HTTP/gRPC adapter, metrics, backpressure, and tracing.
