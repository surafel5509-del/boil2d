////////////////////////////////////////////////////////////
// boil2d — File utilities
// Asset-safe file reads. On Android these go through SFML's
// FileInputStream which transparently reads APK assets, so the
// same relative paths work on desktop and mobile.
////////////////////////////////////////////////////////////
#ifndef BOIL2D_CORE_FILE_HPP
#define BOIL2D_CORE_FILE_HPP

#include <string>

namespace boil2d
{

/// Read an entire file (or APK asset) into `out`. Returns false on failure.
bool readFileToString(const std::string& path, std::string& out);

/// Read a text file; on failure returns `fallback`.
std::string readFileOr(const std::string& path, const std::string& fallback = "");

} // namespace boil2d

#endif // BOIL2D_CORE_FILE_HPP
