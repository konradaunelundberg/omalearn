// The tiny test courses (tests/fixtures/course, and tests/fixtures/contrast for confusable and
// encompassing topics), read from disk.
#pragma once

#include <omalearn/course.h>

#include <filesystem>
#include <fstream>
#include <sstream>

namespace fixture {

inline std::string read(const std::filesystem::path &path)
{
    std::ifstream in(path, std::ios::binary);
    std::ostringstream s;
    s << in.rdbuf();
    return s.str();
}

inline omalearn::PackageFiles package(const std::filesystem::path &dir = FIXTURE_DIR)
{
    omalearn::PackageFiles files{{"course.yaml", read(dir / "course.yaml")}};
    for (const auto &entry : std::filesystem::directory_iterator(dir / "topics"))
        files["topics/" + entry.path().filename().string()] = read(entry.path());
    if (std::filesystem::exists(dir / "media"))
        for (const auto &entry : std::filesystem::directory_iterator(dir / "media"))
            files["media/" + entry.path().filename().string()] = read(entry.path());
    return files;
}

inline nlohmann::json pack() { return omalearn::buildPack(package()); }

inline nlohmann::json contrastPack()
{
    return omalearn::buildPack(package(std::filesystem::path(FIXTURE_DIR).parent_path() / "contrast"));
}

} // namespace fixture
