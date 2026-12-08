#include <boil2d/core/File.hpp>
#include <boil2d/core/Logger.hpp>

#include <SFML/System/FileInputStream.hpp>

#include <vector>

namespace boil2d
{

bool readFileToString(const std::string& path, std::string& out)
{
    sf::FileInputStream stream;
    if (!stream.open(path))
    {
        Logger::warn("File not found: " + path);
        return false;
    }

    const sf::Int64 size = stream.getSize();
    if (size < 0) return false;

    std::vector<char> buffer(static_cast<std::size_t>(size) + 1, '\0');
    if (size > 0 && stream.read(buffer.data(), size) != size)
    {
        Logger::warn("Failed reading file: " + path);
        return false;
    }
    out.assign(buffer.data(), static_cast<std::size_t>(size));
    return true;
}

std::string readFileOr(const std::string& path, const std::string& fallback)
{
    std::string out;
    return readFileToString(path, out) ? out : fallback;
}

} // namespace boil2d
