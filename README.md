# AddisCH

Production-oriented Contraction Hierarchies routing for OpenStreetMap data from Addis Ababa.

The project currently provides a compact, cache-friendly CSR graph and a simple
text loader.  CH preprocessing and query algorithms will be added on top of this
foundation.

## Simple graph input

`OsmLoader::load_text` accepts two whitespace-separated sections, separated by
at least one blank line. The first section is `node_id latitude longitude`; the
second is `from_id to_id weight`. Lines beginning with `#` are comments.

```text
# id latitude longitude
0 8.9806 38.7578
1 8.9810 38.7584

# from to travel_time_ms
0 1 125
```

Node identifiers must be dense zero-based `uint32_t` values. The default loader
adds the reverse direction for each listed edge; pass `false` to load a directed
edge list.
