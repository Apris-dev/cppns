#include <fstream>

#include "cppns/util/core/ErrorHandling.h"
#include "cppns/util/core/Paths.h"

// The directories of a PORTABLE layout. The others are tested in scripts/cppns/test, with a project for each.

// Code that runs before main already has to know the layout
// NOLINTNEXTLINE(bugprone-throwing-static-initialization)
static const std::filesystem::path gResourcesBeforeMain = Path::get(Path::Location::RESOURCES);

// The first line of the file, or nothing if it doesn't exist
static std::string readResource(const std::filesystem::path& inName) {
    std::string content;
    if (const auto path = Path::find(Path::Location::RESOURCES, inName)) {
        std::ifstream file(*path);
        std::getline(file, content);
    }
    return content;
}

// The first line of the file. The file is closed again when this returns, Windows can't remove a file that is open.
static std::string readFirstLine(const std::filesystem::path& inPath) {
    std::ifstream file(inPath);
    std::string content;
    std::getline(file, content);
    return content;
}

// Writes a file in a directory of the application and reads it back, which a program counts on for these three
static void checkWritable(const Path::Location inLocation) {
    const std::filesystem::path file = Path::get(inLocation) / "nested/guarantee.txt";
    std::filesystem::create_directories(file.parent_path());
    std::ofstream(file) << "written";

    Assert::True(readFirstLine(file) == "written", "A file in the directory should be written and read back");

    // Only tidying up, the next run writes the same file again. Something else (a virus scanner, the indexer) may have
    // it open for a moment, which isn't what this test is about.
    std::error_code ec;
    std::filesystem::remove_all(file.parent_path(), ec);
}

cppns_main() {
    const std::filesystem::path root = Path::getRoot();

    // Everything is inside the root
    Assert::True(Path::get(Path::Location::EXECUTABLE) == root / "bin" / "",
        "The executable should be in the root's bin directory");
    Assert::True(Path::get(Path::Location::RESOURCES) == root / "resources" / "", "Resources should be in the root");
    Assert::True(Path::get(Path::Location::CONFIG) == root / "config" / "", "Config should be in the root");
    Assert::True(Path::get(Path::Location::DATA) == root / "data" / "", "Data should be in the root");
    Assert::True(Path::get(Path::Location::CACHE) == root / "cache" / "", "Cache should be in the root");
    Assert::True(
        Path::getSearchDirectories(Path::Location::CONFIG).size() == 1, "A portable application has no other config");

    // There is no machine to share with, so both scopes are the same
    for (const auto location : {Path::Location::CONFIG, Path::Location::DATA, Path::Location::CACHE}) {
        Assert::True(Path::get(location, Path::Scope::MACHINE) == Path::get(location),
            "A portable application should have the same directory for both scopes");
    }

    Assert::True(
        gResourcesBeforeMain == Path::get(Path::Location::RESOURCES), "The layout should be known before main");

    // The resources directory next to this file is staged by CMake
    Assert::True(
        readResource("greeting.txt") == "Hello from the resources directory!", "The resources were not staged");

    Assert::False(
        Path::find(Path::Location::RESOURCES, "missing.txt").has_value(), "Found a resource that doesn't exist");

    // The root of a build is somewhere a program can write
    checkWritable(Path::Location::CONFIG);
    checkWritable(Path::Location::DATA);
    checkWritable(Path::Location::CACHE);

    return 0;
}
