#pragma once

// hamr's version: `hamr --version` reports it, CMakeLists.txt reads it, and a
// release tag (vX.Y.Z) must match it.

namespace hamr {

inline constexpr int kVersionMajor = 0;
inline constexpr int kVersionMinor = 2;
inline constexpr int kVersionPatch = 2;
inline constexpr const char* kVersion = "0.2.2";

} // namespace hamr
