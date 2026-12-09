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

cppns_main() {

    // Print our working directory
    {
        CPathArchive path(".");
        std::cout << (std::string)path << std::endl;

        // Checks perms
        std::cout << "Working directory permissions: ";
        Path::Permissions perms = path.getPermissions();
        std::cout << (perms & Path::Permissions::READ ? "r" : "_");
        std::cout << (perms & Path::Permissions::WRITE ? "w" : "_");
        std::cout << (perms & Path::Permissions::EXECUTE ? "x" : "_") << std::endl;
    }

    // Print root
    {
        CPathArchive path("/");
        std::cout << (std::string)path << std::endl;

        // Checks perms
        std::cout << "Root directory permissions: ";
        Path::Permissions perms = path.getPermissions();
        std::cout << (perms & Path::Permissions::READ ? "r" : "_");
        std::cout << (perms & Path::Permissions::WRITE ? "w" : "_");
        std::cout << (perms & Path::Permissions::EXECUTE ? "x" : "_") << std::endl;
    }

    CPathArchive path("~");

    // Executable directory should have reliable permissions to test for
    Path::Permissions perms = path.getPermissions();
    assert(perms & Path::Permissions::READ, "Working directory does not have read permissions");
    assert(perms & Path::Permissions::WRITE, "Working directory does not have write permissions");
    assert(perms & Path::Permissions::EXECUTE, "Working directory does not have execute permissions");

    // Test to go up and down a directory
    {
        CString fullPath = path.get();
        CString current0 = path.top();
        path / "..";
        CString current1 = path.top();
        path / "..";
        path / current1;
        path / current0;

        std::cout << (std::string)fullPath << std::endl;
        std::cout << (std::string)path.get() << std::endl;

        assert(fullPath == path.get(), "Failed going up a directory and going back!");
    }

    assert(!path.get().isEmpty(), "Path is empty!");

    std::cout << "File Listing:" << std::endl;
    for (auto files = path.list(); auto& file : files) {
        std::cout << (std::string)file << std::endl;
    }
    std::cout << std::endl;

    path / "input.dat";

    std::cout << (std::string)path.get() << std::endl;
    std::cout << (std::string)path.getFilename() << std::endl;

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

    assert(path.exists(), "Path does not exist!");
    std::cout << (std::string)str << std::endl;

    // Path should be corrected to the real case values
    CPathArchive path2 = str;
    std::cout << (std::string)path2 << std::endl;
    assert(path.get() == path2.get());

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

        std::cout << v << std::endl;
        std::cout << (std::string)s << std::endl;
        std::cout << (std::string)s2 << std::endl;
        std::cout << (b ? "true" : "false") << std::endl;

        assert(v == 5, "Not all read values are correct!");
        assert(s == "test" && s2 == "test200" && b == true, "Not all read values are correct!");
        assert(s2 == "test200", "Not all read values are correct!");
        assert(b == true, "Not all read values are correct!");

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

        std::cout << "Hash1: " << hasher.get() << std::endl;
        std::cout << "Hash2: " << hasher2.get() << std::endl;

        assert(hasher.get() != 0 && hasher2.get() != 0, "Hashes should not be zero!");
        assert(hasher.get() == hasher2.get(), "Hashes should be equal!");
    }

    path.previous();

    path / "input2.dat";

    std::cout << (std::string)path.get() << std::endl;
    std::cout << (std::string)path.getFilename() << std::endl;

    {
        CFileWriter writer(path);

        const size_t v = 5;
        writer << v;
        writer << "test";
        writer << "test200";
        writer << true;
    }

    assert(path.exists(), "Path does not exist!");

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

        std::cout << v << std::endl;
        std::cout << (std::string)s << std::endl;
        std::cout << (std::string)s2 << std::endl;
        std::cout << (b ? "true" : "false") << std::endl;

        assert(v == 5, "Not all read values are correct!");
        assert(s == "test", "Not all read values are correct!");
        assert(s2 == "test200", "Not all read values are correct!");
        assert(b == true, "Not all read values are correct!");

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

        std::cout << "Hash1: " << hasher.get() << std::endl;
        std::cout << "Hash2: " << hasher2.get() << std::endl;

        assert(hasher.get() != 0 && hasher2.get() != 0, "Hashes should not be zero!");
        assert(hasher.get() == hasher2.get(), "Hashes should be equal!");
    }

    path.previous();

    path / "input3.dat";

    std::cout << (std::string)path.get() << std::endl;
    std::cout << (std::string)path.getFilename() << std::endl;

    {
        CFileWriter writer(path, File::Format::UTF16LE);

        const size_t v = 5;
        writer << v;
        writer << "test";
        writer << "test200";
        writer << true;
    }

    assert(path.exists(), "Path does not exist!");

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

        std::cout << v << std::endl;
        std::cout << (std::string)s << std::endl;
        std::cout << (std::string)s2 << std::endl;
        std::cout << (b ? "true" : "false") << std::endl;

        assert(v == 5, "Not all read values are correct!");
        assert(s == "test", "Not all read values are correct!");
        assert(s2 == "test200", "Not all read values are correct!");
        assert(b == true, "Not all read values are correct!");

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

        std::cout << "Hash1: " << hasher.get() << std::endl;
        std::cout << "Hash2: " << hasher2.get() << std::endl;

        assert(hasher.get() != 0 && hasher2.get() != 0, "Hashes should not be zero!");
        assert(hasher.get() == hasher2.get(), "Hashes should be equal!");
    }

    path.previous();

    path / "input4.dat";

    std::cout << (std::string)path.get() << std::endl;
    std::cout << (std::string)path.getFilename() << std::endl;

    {
        CFileWriter writer(path, File::Format::UTF32LE);

        const size_t v = 5;
        writer << v;
        writer << "test";
        writer << "test200";
        writer << true;
    }

    assert(path.exists(), "Path does not exist!");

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

        std::cout << v << std::endl;
        std::cout << (std::string)s << std::endl;
        std::cout << (std::string)s2 << std::endl;
        std::cout << (b ? "true" : "false") << std::endl;

        assert(v == 5, "Not all read values are correct!");
        assert(s == "test", "Not all read values are correct!");
        assert(s2 == "test200", "Not all read values are correct!");
        assert(b == true, "Not all read values are correct!");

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

        std::cout << "Hash1: " << hasher.get() << std::endl;
        std::cout << "Hash2: " << hasher2.get() << std::endl;

        assert(hasher.get() != 0 && hasher2.get() != 0, "Hashes should not be zero!");
        assert(hasher.get() == hasher2.get(), "Hashes should be equal!");
    }

    path.previous();

    path / "input5.dat";

    std::cout << (std::string)path.get() << std::endl;
    std::cout << (std::string)path.getFilename() << std::endl;

    {
        CFileWriter writer(path, File::Format::UTF32BE);

        const size_t v = 5;
        writer << v;
        writer << "test";
        writer << "test200";
        writer << true;
    }

    assert(path.exists(), "Path does not exist!");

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

        std::cout << v << std::endl;
        std::cout << (std::string)s << std::endl;
        std::cout << (std::string)s2 << std::endl;
        std::cout << (b ? "true" : "false") << std::endl;

        assert(v == 5, "Not all read values are correct!");
        assert(s == "test", "Not all read values are correct!");
        assert(s2 == "test200", "Not all read values are correct!");
        assert(b == true, "Not all read values are correct!");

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

        std::cout << "Hash1: " << hasher.get() << std::endl;
        std::cout << "Hash2: " << hasher2.get() << std::endl;

        assert(hasher.get() != 0 && hasher2.get() != 0, "Hashes should not be zero!");
        assert(hasher.get() == hasher2.get(), "Hashes should be equal!");
    }

    path.previous();

    path / "input6.dat";

    std::cout << (std::string)path.get() << std::endl;
    std::cout << (std::string)path.getFilename() << std::endl;

    {
        CFileWriter writer(path, File::Format::UTF32BE);

        const size_t v = 5;
        writer << v;
        writer << "test";
        writer << "test200";
        writer << true;
    }

    assert(path.exists(), "Path does not exist!");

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

        std::cout << v << std::endl;
        std::cout << (std::string)s << std::endl;
        std::cout << (std::string)s2 << std::endl;
        std::cout << (b ? "true" : "false") << std::endl;

        assert(v == 5, "Not all read values are correct!");
        assert(s == "test", "Not all read values are correct!");
        assert(s2 == "test200", "Not all read values are correct!");
        assert(b == true, "Not all read values are correct!");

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

        std::cout << "Hash1: " << hasher.get() << std::endl;
        std::cout << "Hash2: " << hasher2.get() << std::endl;

        assert(hasher.get() != 0 && hasher2.get() != 0, "Hashes should not be zero!");
        assert(hasher.get() == hasher2.get(), "Hashes should be equal!");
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