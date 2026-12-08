////////////////////////////////////////////////////////////
// boil2d — Logger
// Lightweight leveled logging to console and optional file.
////////////////////////////////////////////////////////////
#ifndef BOIL2D_CORE_LOGGER_HPP
#define BOIL2D_CORE_LOGGER_HPP

#include <string>

namespace boil2d
{

enum class LogLevel
{
    Debug = 0,
    Info,
    Warn,
    Error,
    Off
};

class Logger
{
public:
    static void setLevel(LogLevel level);
    static LogLevel level();

    /// Mirror log output into a file (append mode). Empty path disables.
    static void setFile(const std::string& path);

    static void log(LogLevel level, const std::string& message);

    static void debug(const std::string& message);
    static void info(const std::string& message);
    static void warn(const std::string& message);
    static void error(const std::string& message);
};

} // namespace boil2d

// Convenience macros keep call sites short.
#define B2D_LOG_DEBUG(msg) ::boil2d::Logger::debug(msg)
#define B2D_LOG_INFO(msg)  ::boil2d::Logger::info(msg)
#define B2D_LOG_WARN(msg)  ::boil2d::Logger::warn(msg)
#define B2D_LOG_ERROR(msg) ::boil2d::Logger::error(msg)

#endif // BOIL2D_CORE_LOGGER_HPP
