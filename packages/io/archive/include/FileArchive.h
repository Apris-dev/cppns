#pragma once

#include <cassert>
#include <cerrno>

#include "cppns/io/archive/PathArchive.h"
#include "cppns/util/core/ErrorHandling.h"

#include "cppns/container/Vector.h"

#include "cppns/io/core/TextArchive.h"
#include "cppns/io/core/Store.h"

namespace Error::File {
        CREATE_ERROR_TYPE(Open, "File Open Exception", "Couldn't open File {}!", Error::Runtime);
        CREATE_ERROR_TYPE(InvalidOpenMode, "Invalid Open Mode Exception", "Invalid Open Mode provided when trying to open file {}!", Error::Runtime);
        CREATE_ERROR_TYPE(InvalidOperation, "Invalid Operation Exception", "Invalid File Operation, Error: {}", Error::Runtime);
        CREATE_ERROR_TYPE(UnsupportedLineEndings, "Unsupported Line Endings Exception", "These line endings are unsupported, switch to LF or CRLF!", Error::Runtime);
}

namespace File {
    // What to do with a file that already exists
    enum class Existing : uint8 {
        CLEAR = 2,
        KEEP = 3
    };
    
    enum class OpenType : uint8 {
        READ = 0,
        WRITE = 1,
        OVERWRITE = 2,
        APPEND = 3
    };

    using Format = UTF::Format;

    // Owns the open file. Source and Sink inherit it virtually, so a Store opens the file only once, in its own mode
    class Handle {

    public:

        // No copies to avoid double closing files
        Handle(const Handle&) = delete;
        Handle& operator=(const Handle&) = delete;

        [[nodiscard]] bool isEnd() const { return feof(mFile); }

        [[nodiscard]] bool isEmpty() const { return getFileSize() == 0; }

        // Every read and write seeks to where it needs to be, so moving the file's position here doesn't matter
        [[nodiscard]] size_t getFileSize() const {
            fseek(mFile, 0, SEEK_END);
            Assert::FileOK(mFile);
            return static_cast<size_t>(ftell(mFile));
        }

    protected:

        // Modes are always binary, since binary acts the same on every platform.
        Handle(const CPathArchive& inFilePath, const OpenType inMethod): filePath(inFilePath) {

            switch (inMethod) {
            default:
            case OpenType::READ:
                mFile = openFile("rb");
                break;
            case OpenType::WRITE:
                mFile = openFile("wb");
                break;
            case OpenType::OVERWRITE:
                mFile = openFile("wb+");
                break;
            case OpenType::APPEND:
                mFile = openFile("rb+");
                if (!mFile && errno == ENOENT)
                    mFile = openFile("wb+");
                break;
            }

            if (!mFile)
                throw Error::File::Open(filePath.get().array());

            Assert::FileOK(mFile);

        }

        virtual ~Handle() {
            if (mFile)
                fclose(mFile);
        }

        size_t readAt(const size_t inOffset, void* outValue, const size_t inBytes) {
            moveTo(Operation::READ, inOffset);
            const size_t bytesRead = fread(outValue, 1, inBytes, mFile);
            Assert::FileOK(mFile);
            return bytesRead;
        }

        size_t writeAt(const size_t inOffset, const void* inValue, const size_t inBytes) {
            moveTo(Operation::WRITE, inOffset);
            const size_t bytesWritten = fwrite(inValue, 1, inBytes, mFile);
            Assert::FileOK(mFile);
            return bytesWritten;
        }

    private:

        enum class Operation : uint8 {
            NONE,
            READ,
            WRITE
        };

        FILE* openFile(const char* inMode) const {
            FILE* file = nullptr;
#if USING_MSVC
            fopen_s(&file, filePath.get().array(), inMode);
#else
            file = fopen(filePath.get().array(), inMode);
#endif
            return file;
        }

        // Seeking flushes the file's buffer, so only seek when needed. C also requires a seek when switching between reading and writing
        void moveTo(const Operation inOperation, const size_t inOffset) {
            if (inOperation != lastOperation || ftell(mFile) != static_cast<long>(inOffset)) {
                fseek(mFile, static_cast<long>(inOffset), SEEK_SET);
                Assert::FileOK(mFile);
            }
            lastOperation = inOperation;
        }

        CPathArchive filePath;
        FILE* mFile = nullptr;
        Operation lastOperation = Operation::NONE;
    };

    class Source : public virtual Handle, public CRandomSource {

    public:

        explicit Source(const CPathArchive& inFilePath): Handle(inFilePath, OpenType::READ) {}

        // Counts with its own reader, so no other reader's position moves
        [[nodiscard]] size_t getLines() {
            CTextReader reader(*this);
            return reader.countLines();
        }

        virtual size_t read(void* outValue, const size_t inBytes) override {
            const size_t bytesRead = readAt(readPosition, outValue, inBytes);
            readPosition += bytesRead;
            return bytesRead;
        }

        virtual size_t read(const size_t inOffset, void* outValue, const size_t inBytes) override {
            return readAt(inOffset, outValue, inBytes);
        }

    private:

        // The source's own position, for anything reading it without a position of its own
        size_t readPosition = 0;
    };

    class Sink : public virtual Handle, public CRandomSink {

    public:

        explicit Sink(const CPathArchive& inFilePath): Handle(inFilePath, OpenType::WRITE) {}

        virtual size_t write(const void* inValue, const size_t inBytes) override {
            const size_t bytesWritten = writeAt(writePosition, inValue, inBytes);
            writePosition += bytesWritten;
            return bytesWritten;
        }

        virtual size_t write(const size_t inOffset, const void* inValue, const size_t inBytes) override {
            return writeAt(inOffset, inValue, inBytes);
        }

    private:

        // The sink's own position, for anything writing it without a position of its own
        size_t writePosition = 0;
    };

    // One open file for both, so whatever is written can be read back
    class Store : public Source, public Sink {

    public:

        // The most derived class constructs a virtual base, so this opens the file and the modes Source and Sink pass are ignored.
        // "rb+" keeps the contents but needs the file to exist, so "wb+" creates it when it doesn't. "wb+" alone empties the file
        explicit Store(const CPathArchive& inFilePath, const Existing inExisting = Existing::CLEAR)
        : Handle(inFilePath, static_cast<OpenType>(inExisting)), Source(inFilePath), Sink(inFilePath) {}
    };
}

class CFileReader : File::Source, public CTextReader {

public:

    explicit CFileReader(const CPathArchive& inFilePath)
    : Handle(inFilePath, File::OpenType::READ), Source(inFilePath), CTextReader(static_cast<Source&>(*this)) {}
};

class CFileWriter : File::Sink, public CTextWriter {

public:

    explicit CFileWriter(const CPathArchive& inFilePath, const File::Format inFormat = File::Format::UTF8, const Text::LineEnding inLineEnding = Text::LineEnding::NATIVE)
    : Handle(inFilePath, File::OpenType::WRITE), Sink(inFilePath), CTextWriter(static_cast<Sink&>(*this), inFormat, inLineEnding) {}
};

class CFileArchive : File::Store, public CTextReader, public CTextWriter {

public:

    explicit CFileArchive(const CPathArchive& inFilePath, const File::Existing inExisting = File::Existing::CLEAR, const File::Format inFormat = File::Format::UTF8, const Text::LineEnding inLineEnding = Text::LineEnding::NATIVE)
    : Handle(inFilePath, static_cast<File::OpenType>(inExisting)), Store(inFilePath, inExisting),
      CTextReader(static_cast<Store&>(*this)),
      CTextWriter(static_cast<Store&>(*this), inFormat, inLineEnding) {}
};

class CBinaryFileReader : File::Source, public CBinaryReader {

public:

    explicit CBinaryFileReader(const CPathArchive& inFilePath)
    : Handle(inFilePath, File::OpenType::READ), Source(inFilePath), CBinaryReader(static_cast<Source&>(*this)) {}
};

class CBinaryFileWriter : File::Sink, public CBinaryWriter {

public:

    explicit CBinaryFileWriter(const CPathArchive& inFilePath)
    : Handle(inFilePath, File::OpenType::WRITE), Sink(inFilePath), CBinaryWriter(static_cast<Sink&>(*this)) {}
};

class CBinaryFileArchive : File::Store, public CBinaryReader, public CBinaryWriter {

public:

    explicit CBinaryFileArchive(const CPathArchive& inFilePath, const File::Existing inExisting = File::Existing::CLEAR)
    : Handle(inFilePath, static_cast<File::OpenType>(inExisting)), Store(inFilePath, inExisting),
      CBinaryReader(static_cast<Store&>(*this)),
      CBinaryWriter(static_cast<Store&>(*this)) {}
};

