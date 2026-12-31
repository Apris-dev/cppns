#include <iostream>

#include "cppns/io/archive/FileArchive.h"
#include "cppns/io/archive/HashArchive.h"
#include "cppns/io/archive/PathArchive.h"
#include "cppns/io/core/TextArchive.h"

#include "cppns/io/archive/MemoryArchive.h"

// TODO: Streams indicate where input/output goes
// Archives process output and route it to the streams
// CPathArchive path(".");
// path / "file.dat";
// Either:
//  CStream::File fileStream{path};
//  CArchive archive{fileStream}; / archive.open(fileStream);
// Or:
//  TArchive<CStream::File> archive{path};

#include "cppns/io/core/Printer.h"

cppns_main() {

    // Print our working directory
    {
        CPathArchive path(".");
        print << path << EOL;

        // Checks perms
        print << "Working directory permissions: ";
        Path::Permissions perms = path.getPermissions();
        print << (perms & Path::Permissions::READ ? "r" : "_");
        print << (perms & Path::Permissions::WRITE ? "w" : "_");
        print << (perms & Path::Permissions::EXECUTE ? "x" : "_") << EOL;
    }

    // Print root
    {
        CPathArchive path("/");
        print << path << EOL;

        // Checks perms
        print << "Root directory permissions: ";
        Path::Permissions perms = path.getPermissions();
        print << (perms & Path::Permissions::READ ? "r" : "_");
        print << (perms & Path::Permissions::WRITE ? "w" : "_");
        print << (perms & Path::Permissions::EXECUTE ? "x" : "_") << EOL;
    }

    Assert::True(
        CPathArchive("~").get() == CPathArchive(Path::get(Path::Location::RESOURCES)).get(),
        "'~' should be the resources directory"
        );

    CPathArchive path(Path::get(Path::Location::CACHE));

    // Cache directory should have reliable permissions to test for
    Path::Permissions perms = path.getPermissions();
    Assert::True(perms & Path::Permissions::READ, "Working directory does not have read permissions");
    Assert::True(perms & Path::Permissions::WRITE, "Working directory does not have write permissions");
    Assert::True(perms & Path::Permissions::EXECUTE, "Working directory does not have execute permissions");

    // Test to go up and down a directory
    {
        CString fullPath = path.get();
        CString current0 = path.top();
        path / "..";
        CString current1 = path.top();
        path / "..";
        path / current1;
        path / current0;

        print << fullPath << EOL;
        print << path.get() << EOL;

        Assert::True(fullPath == path.get(), "Failed going up a directory and going back!");
    }

    Assert::True(!path.get().isEmpty(), "Path is empty!");

    print << "File Listing:" << EOL;
    for (auto files = path.list(); auto& file : files) {
        print << file << EOL;
    }
    print << EOL;

    path / "input.dat";

    print << path.get() << EOL;
    print << path.getFilename() << EOL;

    {
        CBinaryFileWriter writer(path);

        const size_t v = 5;
        writer << v;
        writer << "test";
        writer << "test200";
        writer << true;
    }

    // If emulated, paths won't resolve the same, so skip this test

    //TODO: List of issues that occur with searching directories:
    // chroot - Changes root directory, directories inside chroot are direct children of root '/'.  This means searching will likely fail unless exec is inside chroot
    // emulation - Normally ran with root mappings, similar to chroot
    // sandbox (container) - Directories that are not in the sandbox cannot be searched, sandboxes can deny permissions to list directories
    // no read perms - cannot list directories, should message
    // no write perms - can list and search, but cannot write, should message

    // Test case sensitivity. By default, we should be case-insensitive
    CString str = path.get();
    str.toUpper();

    Assert::True(path.exists(), "Path does not exist!");
    print << str << EOL;

    // Path should be corrected to the real case values
    CPathArchive path2 = str;
    print << path2 << EOL;
    Assert::True(path.get() == path2.get());

    {
        CBinaryFileReader reader(path);

        size_t v;
        reader >> v;
        CString s;
        reader >> s;
        CString s2;
        reader >> s2;
        bool b;
        reader >> b;

        print << v << EOL;
        print << s << EOL;
        print << s2 << EOL;
        print << (b ? "true" : "false") << EOL;

        Assert::True(v == 5, "Not all read values are correct!");
        Assert::True(s == "test" && s2 == "test200" && b == true, "Not all read values are correct!");
        Assert::True(s2 == "test200", "Not all read values are correct!");
        Assert::True(b == true, "Not all read values are correct!");

        CHashWriter hasher;
        hasher << v;
        hasher << s;
        hasher << s2;
        hasher << b;

        CHashWriter hasher2;
        hasher2 << v;
        hasher2 << s;
        hasher2 << s2;
        hasher2 << b;

        print << "Hash1: " << hasher.get() << EOL;
        print << "Hash2: " << hasher2.get() << EOL;

        Assert::True(hasher.get() != 0 && hasher2.get() != 0, "Hashes should not be zero!");
        Assert::True(hasher.get() == hasher2.get(), "Hashes should be equal!");
    }

    path.previous();

    path / "input2.dat";

    print << path.get() << EOL;
    print << path.getFilename() << EOL;

    {
        CFileWriter writer(path);

        const size_t v = 5;
        writer << v;
        writer << "test";
        writer << "test200";
        writer << true;
    }

    Assert::True(path.exists(), "Path does not exist!");

    {
        CFileReader reader(path);

        size_t v;
        reader >> v;
        CString s;
        reader >> s;
        CString s2;
        reader >> s2;
        bool b;
        reader >> b;

        print << v << EOL;
        print << s << EOL;
        print << s2 << EOL;
        print << (b ? "true" : "false") << EOL;

        Assert::True(v == 5, "Not all read values are correct!");
        Assert::True(s == "test", "Not all read values are correct!");
        Assert::True(s2 == "test200", "Not all read values are correct!");
        Assert::True(b == true, "Not all read values are correct!");

        CHashWriter hasher;
        hasher << v;
        hasher << s;
        hasher << s2;
        hasher << b;

        CHashWriter hasher2;
        hasher2 << v;
        hasher2 << s;
        hasher2 << s2;
        hasher2 << b;

        print << "Hash1: " << hasher.get() << EOL;
        print << "Hash2: " << hasher2.get() << EOL;

        Assert::True(hasher.get() != 0 && hasher2.get() != 0, "Hashes should not be zero!");
        Assert::True(hasher.get() == hasher2.get(), "Hashes should be equal!");
    }

    path.previous();

    path / "input3.dat";

    print << path.get() << EOL;
    print << path.getFilename() << EOL;

    {
        CFileWriter writer(path, File::Format::UTF16LE);

        const size_t v = 5;
        writer << v;
        writer << "test";
        writer << "test200";
        writer << true;
    }

    Assert::True(path.exists(), "Path does not exist!");

    {
        CFileReader reader(path);

        size_t v;
        reader >> v;
        CString s;
        reader >> s;
        CString s2;
        reader >> s2;
        bool b;
        reader >> b;

        print << v << EOL;
        print << s << EOL;
        print << s2 << EOL;
        print << (b ? "true" : "false") << EOL;

        Assert::True(v == 5, "Not all read values are correct!");
        Assert::True(s == "test", "Not all read values are correct!");
        Assert::True(s2 == "test200", "Not all read values are correct!");
        Assert::True(b == true, "Not all read values are correct!");

        CHashWriter hasher;
        hasher << v;
        hasher << s;
        hasher << s2;
        hasher << b;

        CHashWriter hasher2;
        hasher2 << v;
        hasher2 << s;
        hasher2 << s2;
        hasher2 << b;

        print << "Hash1: " << hasher.get() << EOL;
        print << "Hash2: " << hasher2.get() << EOL;

        Assert::True(hasher.get() != 0 && hasher2.get() != 0, "Hashes should not be zero!");
        Assert::True(hasher.get() == hasher2.get(), "Hashes should be equal!");
    }

    path.previous();

    path / "input4.dat";

    print << path.get() << EOL;
    print << path.getFilename() << EOL;

    {
        CFileWriter writer(path, File::Format::UTF32LE);

        const size_t v = 5;
        writer << v;
        writer << "test";
        writer << "test200";
        writer << true;
    }

    Assert::True(path.exists(), "Path does not exist!");

    {
        CFileReader reader(path);

        size_t v;
        reader >> v;
        CString s;
        reader >> s;
        CString s2;
        reader >> s2;
        bool b;
        reader >> b;

        print << v << EOL;
        print << s << EOL;
        print << s2 << EOL;
        print << (b ? "true" : "false") << EOL;

        Assert::True(v == 5, "Not all read values are correct!");
        Assert::True(s == "test", "Not all read values are correct!");
        Assert::True(s2 == "test200", "Not all read values are correct!");
        Assert::True(b == true, "Not all read values are correct!");

        CHashWriter hasher;
        hasher << v;
        hasher << s;
        hasher << s2;
        hasher << b;

        CHashWriter hasher2;
        hasher2 << v;
        hasher2 << s;
        hasher2 << s2;
        hasher2 << b;

        print << "Hash1: " << hasher.get() << EOL;
        print << "Hash2: " << hasher2.get() << EOL;

        Assert::True(hasher.get() != 0 && hasher2.get() != 0, "Hashes should not be zero!");
        Assert::True(hasher.get() == hasher2.get(), "Hashes should be equal!");
    }

    path.previous();

    path / "input5.dat";

    print << path.get() << EOL;
    print << path.getFilename() << EOL;

    {
        CFileWriter writer(path, File::Format::UTF32BE);

        const size_t v = 5;
        writer << v;
        writer << "test";
        writer << "test200";
        writer << true;
    }

    Assert::True(path.exists(), "Path does not exist!");

    {
        CFileReader reader(path);

        size_t v;
        reader >> v;
        CString s;
        reader >> s;
        CString s2;
        reader >> s2;
        bool b;
        reader >> b;

        print << v << EOL;
        print << s << EOL;
        print << s2 << EOL;
        print << (b ? "true" : "false") << EOL;

        Assert::True(v == 5, "Not all read values are correct!");
        Assert::True(s == "test", "Not all read values are correct!");
        Assert::True(s2 == "test200", "Not all read values are correct!");
        Assert::True(b == true, "Not all read values are correct!");

        CHashWriter hasher;
        hasher << v;
        hasher << s;
        hasher << s2;
        hasher << b;

        CHashWriter hasher2;
        hasher2 << v;
        hasher2 << s;
        hasher2 << s2;
        hasher2 << b;

        print << "Hash1: " << hasher.get() << EOL;
        print << "Hash2: " << hasher2.get() << EOL;

        Assert::True(hasher.get() != 0 && hasher2.get() != 0, "Hashes should not be zero!");
        Assert::True(hasher.get() == hasher2.get(), "Hashes should be equal!");
    }

    path.previous();

    path / "input6.dat";

    print << path.get() << EOL;
    print << path.getFilename() << EOL;

    {
        CFileWriter writer(path, File::Format::UTF32BE);

        const size_t v = 5;
        writer << v;
        writer << "test";
        writer << "test200";
        writer << true;
    }

    Assert::True(path.exists(), "Path does not exist!");

    {
        CFileReader reader(path);

        size_t v;
        reader >> v;
        CString s;
        reader >> s;
        CString s2;
        reader >> s2;
        bool b;
        reader >> b;

        print << v << EOL;
        print << s << EOL;
        print << s2 << EOL;
        print << (b ? "true" : "false") << EOL;

        Assert::True(v == 5, "Not all read values are correct!");
        Assert::True(s == "test", "Not all read values are correct!");
        Assert::True(s2 == "test200", "Not all read values are correct!");
        Assert::True(b == true, "Not all read values are correct!");

        CHashWriter hasher;
        hasher << v;
        hasher << s;
        hasher << s2;
        hasher << b;

        CHashWriter hasher2;
        hasher2 << v;
        hasher2 << s;
        hasher2 << s2;
        hasher2 << b;

        print << "Hash1: " << hasher.get() << EOL;
        print << "Hash2: " << hasher2.get() << EOL;

        Assert::True(hasher.get() != 0 && hasher2.get() != 0, "Hashes should not be zero!");
        Assert::True(hasher.get() == hasher2.get(), "Hashes should be equal!");
    }

    TVector<size_t> vector{
      5, 50, 10
    };

    CMemoryArchive memory;

    memory << vector;

    TVector<size_t> returnvec;

    memory >> returnvec;

    while (!vector.isEmpty()) {
        assert(vector.top() == returnvec.top());
        vector.pop();
        returnvec.pop();
    }

    return 0;
}