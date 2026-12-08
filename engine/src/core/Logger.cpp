#include <boil2d/core/Logger.hpp>

#include <chrono>
#include <cstdio>
#include <ctime>
#include <fstream>
#include <iostream>

namespace boil2d
{

namespace
{
LogLevel g_level = LogLevel::Info;
std::ofstream g_file;
bool g_fileEnabled = false;

const char* levelTag(LogLevel level)
{
    switch (level)
    {
        case LogLevel::Debug: return "DEBUG";
        case LogLevel::Info:  return "INFO ";
        case LogLevel::Warn:  return "WARN ";
        case LogLevel::Error: return "ERROR";
        default:              return "?????";
    }
}

std::string timestamp()
{
    using clock = std::chrono::system_clock;
    const auto now = clock::now();
    const std::time_t t = clock::to_time_t(now);
    const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()) % 1000;

    std::tm tmBuf{};
#if defined(_WIN32)
    localtime_s(&tmBuf, &t);
#else
    localtime_r(&t, &tmBuf);
#endif
    char buf[32];
    std::strftime(buf, sizeof(buf), "%H:%M:%S", &tmBuf);

    char out[48];
    std::snprintf(out, sizeof(out), "%s.%03d", buf, static_cast<int>(ms.count()));
    return out;
}
} // namespace

void Logger::setLevel(LogLevel level) { g_level = level; }
LogLevel Logger::level() { return g_level; }

void Logger::setFile(const std::string& path)
{
    if (g_file.is_open()) g_file.close();
    g_fileEnabled = false;
    if (path.empty()) return;

    g_file.open(path, std::ios::app);
    g_fileEnabled = g_file.is_open();
    if (!g_fileEnabled)
        std::cerr << "[boil2d] could not open log file: " << path << std::endl;
}

void Logger::log(LogLevel level, const std::string& message)
{
    if (level < g_level || g_level == LogLevel::Off) return;

    const std::string line = "[" + timestamp() + "][" + levelTag(level) + "] " + message;

    if (level >= LogLevel::Warn)
        std::cerr << line << std::endl;
    else
        std::cout << line << std::endl;

    if (g_fileEnabled)
        g_file << line << std::endl;
}

void Logger::debug(const std::string& message) { log(LogLevel::Debug, message); }
void Logger::info(const std::string& message)  { log(LogLevel::Info, message); }
void Logger::warn(const std::string& message)  { log(LogLevel::Warn, message); }
void Logger::error(const std::string& message) { log(LogLevel::Error, message); }

} // namespace boil2d
