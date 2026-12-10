#pragma once

#include <cstdint>
#include <limits>

namespace addis_ch {

using NodeId = std::uint32_t;
using EdgeId = std::uint32_t;
using Weight = std::uint32_t;  // Travel time in milliseconds or distance in metres.

// Keeping infinity below Weight's maximum leaves headroom for safe additions in
// shortest-path code: `distance + weight` cannot wrap while both are valid.
inline constexpr Weight INF = std::numeric_limits<Weight>::max() / 2;

}  // namespace addis_ch
