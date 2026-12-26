#pragma once
#include <cstdint>

namespace tunnel { namespace alerts {
enum class PatternId : uint8_t {
  None,
#define TUNNEL_CUE(id, label, priority, score) id,
#include "alert_catalog.def"
#undef TUNNEL_CUE
  Count
};
// The gallery begins with the same siren requested by Recon.
constexpr const char* const galleryNames[] = {
#define TUNNEL_CUE(id, label, priority, score) label,
#include "alert_catalog.def"
#undef TUNNEL_CUE
};
constexpr unsigned galleryCount = sizeof(galleryNames) / sizeof(galleryNames[0]);
constexpr PatternId galleryPattern(unsigned index) {
  return index < galleryCount ? PatternId(index + 1) : PatternId::None;
}
} }
