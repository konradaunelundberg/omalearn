// The tiny test course (tests/fixtures/course), read from disk or as an inline package.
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

inline omalearn::PackageFiles package()
{
    const std::filesystem::path dir = FIXTURE_DIR;
    omalearn::PackageFiles files{{"course.yaml", read(dir / "course.yaml")}};
    for (const auto &entry : std::filesystem::directory_iterator(dir / "topics"))
        files["topics/" + entry.path().filename().string()] = read(entry.path());
    for (const auto &entry : std::filesystem::directory_iterator(dir / "media"))
        files["media/" + entry.path().filename().string()] = read(entry.path());
    return files;
}

inline nlohmann::json pack() { return omalearn::buildPack(package()); }

} // namespace fixture
