#include <fstream>

#include "cppns/util/core/ErrorHandling.h"
#include "cppns/util/core/Paths.h"

// The directories of a USER layout. The user's directories are redirected into the build tree, so this never touches
// the real ones, and the machine's are only looked at, since they can't be redirected everywhere.

static void writeFile(const std::filesystem::path& inPath, const std::string& inContent) {
    std::filesystem::create_directories(inPath.parent_path());
    std::ofstream(inPath) << inContent;
}

// The first line of the file that is found, or nothing if there is none
static std::string readFound(const Path::Location inLocation, const std::filesystem::path& inName) {
    std::string content;
    if (const auto path = Path::find(inLocation, inName)) {
        std::ifstream file(*path);
        std::getline(file, content);
    }
    return content;
}

static void redirectUserDirectories(const std::filesystem::path& inHome) {
#if USING_WINDOWS
    Env::set("APPDATA", (inHome / "Roaming").string().c_str());
    Env::set("LOCALAPPDATA", (inHome / "Local").string().c_str());
    Env::set("ProgramData", (inHome / "ProgramData").string().c_str());
#else
    Env::set("HOME", inHome.string().c_str());
    Env::clear("XDG_CONFIG_HOME");
    Env::clear("XDG_DATA_HOME");
    Env::clear("XDG_CACHE_HOME");
#endif
}

static void checkUserDirectories(const std::filesystem::path& inHome) {
#if USING_WINDOWS
    const std::filesystem::path config = inHome / "Roaming/cppns-test/";
    const std::filesystem::path data = inHome / "Local/cppns-test/data/";
    const std::filesystem::path cache = inHome / "Local/cppns-test/cache/";
#elif USING_APPLE
    const std::filesystem::path config = inHome / "Library/Application Support/cppns-test/config/";
    const std::filesystem::path data = inHome / "Library/Application Support/cppns-test/data/";
    const std::filesystem::path cache = inHome / "Library/Caches/cppns-test/";
#else
    const std::filesystem::path config = inHome / ".config/cppns-test/";
    const std::filesystem::path data = inHome / ".local/share/cppns-test/data/";
    const std::filesystem::path cache = inHome / ".cache/cppns-test/";
#endif
    Assert::True(Path::get(Path::Location::CONFIG) == config, "Config should be in the user's directory");
    Assert::True(Path::get(Path::Location::DATA) == data, "Data should be in the user's directory");
    Assert::True(Path::get(Path::Location::CACHE) == cache, "Cache should be in the user's directory");

    // The user is the default scope
    Assert::True(Path::get(Path::Location::DATA, Path::Scope::USER) == data, "USER should be the default scope");
}

#if USING_LINUX
// A program installed for one user (in ~/.local) has its resources in ~/.local/share/cppns-test, which is where Linux
// keeps that user's data. The user's files get a directory of their own, so they never mix with the resources.
static void checkDataIsNotResources(const std::filesystem::path& inHome) {
    const std::filesystem::path perUserResources = inHome / ".local/share/cppns-test/";
    Assert::False(Path::get(Path::Location::DATA) == perUserResources,
        "Data shouldn't be where a program installed for one user has its resources");
    Assert::True(Path::get(Path::Location::DATA) == perUserResources / "data/", "Data should be in its own directory");
}

static void checkXDGOverrides(const std::filesystem::path& inHome) {
    Env::set("XDG_CONFIG_HOME", (inHome / "xdg").string().c_str());
    Assert::True(
        Path::get(Path::Location::CONFIG) == inHome / "xdg/cppns-test/", "XDG_CONFIG_HOME should be used if it is set");

    Env::set("XDG_CONFIG_HOME", "relative");
    Assert::True(Path::get(Path::Location::CONFIG) == inHome / ".config/cppns-test/",
        "A relative XDG_CONFIG_HOME should be ignored");

    Env::clear("XDG_CONFIG_HOME");
}
#endif

// The directories every user of the machine shares
static void checkMachineDirectories(
    [[maybe_unused]] const std::filesystem::path& inRoot, [[maybe_unused]] const std::filesystem::path& inHome) {
#if USING_WINDOWS
    const std::filesystem::path machine = inHome / "ProgramData/cppns-test";
    Assert::True(
        Path::get(Path::Location::CONFIG, Path::Scope::MACHINE) == machine / "config/", "Wrong machine config");
    Assert::True(Path::get(Path::Location::DATA, Path::Scope::MACHINE) == machine / "data/", "Wrong machine data");
    Assert::True(Path::get(Path::Location::CACHE, Path::Scope::MACHINE) == machine / "cache/", "Wrong machine cache");
#elif USING_APPLE
    const std::filesystem::path support = "/Library/Application Support/cppns-test";
    Assert::True(
        Path::get(Path::Location::CONFIG, Path::Scope::MACHINE) == support / "config/", "Wrong machine config");
    Assert::True(Path::get(Path::Location::DATA, Path::Scope::MACHINE) == support / "data/", "Wrong machine data");
    Assert::True(
        Path::get(Path::Location::CACHE, Path::Scope::MACHINE) == "/Library/Caches/cppns-test/", "Wrong machine cache");
#else
    // Relative to the root, which is wherever this was installed
    Assert::True(
        Path::get(Path::Location::CONFIG, Path::Scope::MACHINE) == inRoot / "etc/cppns-test/", "Wrong machine config");
    Assert::True(
        Path::get(Path::Location::DATA, Path::Scope::MACHINE) == inRoot / "var/lib/cppns-test/", "Wrong machine data");
    Assert::True(Path::get(Path::Location::CACHE, Path::Scope::MACHINE) == inRoot / "var/cache/cppns-test/",
        "Wrong machine cache");

    // But programs in /usr use / for these, there is no /usr/etc or /usr/var
    Assert::True(
        Path::getMachineDirectory(Path::Location::CONFIG, "/usr") == "/etc/cppns-test", "/usr should use /etc");
    Assert::True(
        Path::getMachineDirectory(Path::Location::DATA, "/usr") == "/var/lib/cppns-test", "/usr should use /var/lib");
    Assert::True(Path::getMachineDirectory(Path::Location::CACHE, "/usr") == "/var/cache/cppns-test",
        "/usr should use /var/cache");
    Assert::True(Path::getMachineDirectory(Path::Location::CONFIG, "/usr/local") == "/usr/local/etc/cppns-test",
        "/usr/local should not");
#endif

    // What the application ships belongs to neither
    Assert::True(Path::get(Path::Location::EXECUTABLE, Path::Scope::MACHINE) == Path::get(Path::Location::EXECUTABLE),
        "The executable is the same for both");
    Assert::True(Path::get(Path::Location::RESOURCES, Path::Scope::MACHINE) == Path::get(Path::Location::RESOURCES),
        "Resources are the same for both");
}

// The user's settings win over the ones for the whole machine
static void checkConfigOrder() {
    const auto directories = Path::getSearchDirectories(Path::Location::CONFIG);
    Assert::True(directories.size() == 2, "Config should have a directory for the user and one for the machine");
    Assert::True(directories[0] == Path::get(Path::Location::CONFIG), "The user's config should come first");
    Assert::True(directories[1] == Path::get(Path::Location::CONFIG, Path::Scope::MACHINE),
        "The machine's config should come second");

    // Only the directories of the user and of an installed program can be redirected
#if USING_WINDOWS || USING_LINUX
    writeFile(directories[1] / "settings.txt", "machine");
    Assert::True(
        readFound(Path::Location::CONFIG, "settings.txt") == "machine", "The machine's config should be found");
#endif

    writeFile(directories[0] / "settings.txt", "user");
    Assert::True(
        readFound(Path::Location::CONFIG, "settings.txt") == "user", "The user's config should be found first");
}

// What a program can count on in each directory of the user, which the documentation in Paths.h promises
static void checkGuarantees() {
    // Resources and the executable can be read
    Assert::True(readFound(Path::Location::RESOURCES, "greeting.txt") == "Hello from the resources directory!",
        "The resources were not staged");
    Assert::True(std::filesystem::is_directory(Path::get(Path::Location::EXECUTABLE)),
        "The executable's directory should exist");

    // The user's config, data and cache can be made and written to without anything made for them beforehand
    for (const auto location : {Path::Location::CONFIG, Path::Location::DATA, Path::Location::CACHE}) {
        const std::filesystem::path file = Path::get(location) / "nested/guarantee.txt";
        writeFile(file, "written");

        std::ifstream reader(file);
        std::string content;
        std::getline(reader, content);
        Assert::True(content == "written", "A file in the user's directory should be written and read back");
    }
}

cppns_main() {
    const std::filesystem::path root = Path::getRoot();
    const std::filesystem::path home = root / "home";

    // Left over from an earlier run
    std::filesystem::remove_all(home);

    // Shipped files follow the root, wherever it is
    Assert::True(Path::get(Path::Location::EXECUTABLE) == root / "bin" / "",
        "The executable should be in the root's bin directory");
#if USING_WINDOWS
    Assert::True(Path::get(Path::Location::RESOURCES) == root / "resources/", "Resources should be in the root");
#else
    Assert::True(Path::get(Path::Location::RESOURCES) == root / "share/cppns-test/",
        "Resources should be in the root's share directory");
#endif

    redirectUserDirectories(home);
    checkUserDirectories(home);
#if USING_LINUX
    checkDataIsNotResources(home);
    checkXDGOverrides(home);
#endif
    checkMachineDirectories(root, home);
    checkConfigOrder();
    checkGuarantees();

    return 0;
}
