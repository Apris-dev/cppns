#include <fstream>

#include "cppns/util/core/ErrorHandling.h"
#include "cppns/util/core/Paths.h"

// The directories of a SERVICE layout. Where the machine's directories are is tested by UserDirectoryTest, this is
// about a service using them for everything and never needing a user, whose directories its account might not have.

// Leaves the program without any user directories, and redirects the machine's into the build tree where that is
// possible
static void removeUser([[maybe_unused]] const std::filesystem::path& inMachine) {
#if USING_WINDOWS
    Env::clear("APPDATA");
    Env::clear("LOCALAPPDATA");
    Env::set("ProgramData", inMachine.string().c_str());
#else
    Env::clear("HOME");
    Env::clear("XDG_CONFIG_HOME");
    Env::clear("XDG_DATA_HOME");
    Env::clear("XDG_CACHE_HOME");
#endif
}

static bool canFindUser() {
    try {
        return !Path::get(Path::Location::DATA, Path::Scope::USER).empty();
    } catch (const Error::Path::NoDirectory&) {
        return false;
    }
}

static void checkMachineIsDefault(const Path::Location inLocation) {
    const std::filesystem::path machine = Path::get(inLocation, Path::Scope::MACHINE);
    Assert::True(Path::get(inLocation) == machine, "A service should use the machine's directories by default");

    const auto directories = Path::getSearchDirectories(inLocation);
    Assert::True(
        directories.size() == 1 && directories[0] == machine, "A service should only read the machine's directories");
}

#if !USING_APPLE
// Not on macOS, its directories for the machine can't be redirected
static void checkWritable(const Path::Location inLocation) {
    const std::filesystem::path file = Path::get(inLocation) / "service.txt";
    std::filesystem::create_directories(file.parent_path());
    std::ofstream(file) << "written";

    Assert::True(Path::find(inLocation, "service.txt") == file, "A service should find the file it wrote");
}
#endif

cppns_main() {
    const std::filesystem::path root = Path::getRoot();

    removeUser(root / "machine");
    Assert::False(canFindUser(), "This test needs a program without user directories");

    // What it ships is the same as for any other installed program
    Assert::True(
        Path::get(Path::Location::EXECUTABLE) == root / "bin/", "The executable should be in the root's bin directory");
#if USING_WINDOWS
    Assert::True(Path::get(Path::Location::RESOURCES) == root / "resources/", "Resources should be in the root");
#else
    Assert::True(Path::get(Path::Location::RESOURCES) == root / "share/cppns-test-service/",
        "Resources should be in the root's share directory");
#endif

    for (const auto location : {Path::Location::CONFIG, Path::Location::DATA, Path::Location::CACHE}) {
        checkMachineIsDefault(location);
#if !USING_APPLE
        checkWritable(location);
#endif
    }

    return 0;
}
