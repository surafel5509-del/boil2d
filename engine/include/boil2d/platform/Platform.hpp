////////////////////////////////////////////////////////////
// boil2d — Platform
// Thin platform-specific helpers (Android lifecycle & misc).
////////////////////////////////////////////////////////////
#ifndef BOIL2D_PLATFORM_PLATFORM_HPP
#define BOIL2D_PLATFORM_PLATFORM_HPP

#include <string>

namespace boil2d
{
namespace platform
{

/// True when running on Android.
bool isAndroid();

/// Vibrate the device for `milliseconds` (no-op on desktop).
void vibrate(int milliseconds);

/// Keep the screen on while the app is foregrounded (no-op on desktop).
void keepScreenOn(bool enabled);

/// App-private external storage path ("" on desktop).
std::string externalStoragePath();

} // namespace platform
} // namespace boil2d

#endif // BOIL2D_PLATFORM_PLATFORM_HPP
