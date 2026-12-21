#pragma once

#include <vector>

#include "Cursor.h"
#include "cppns/util/text/String.h"
#include "cppns/util/conversions/Conversion.h"

namespace Text {
    enum class LineEnding : uint8 {
        LF,
        CRLF,
#if USING_CRLF
        NATIVE = CRLF
#else
        NATIVE = LF
#endif
    };

    static const char* getLineEndingString(const LineEnding& inLineEnding) noexcept {
        switch (inLineEnding) {
        case LineEnding::CRLF:
            return "\r\n";
        case LineEnding::LF:
        default:
            return "\n";
        }
    }
}

// Every value is one line, so text written here reads like a normal text file.
// The format comes from the stream's BOM, or UTF-8 if there isn't one
class CTextReader {

public:

    template <typename TStream>
    requires std::derived_from<TStream, CSource>
    explicit CTextReader(TStream& inStream): cursor(inStream) {}

    virtual ~CTextReader() = default;

    [[nodiscard]] UTF::Format getFormat() {
        detectFormat();
        return format;
    }

    // Only meaningful once a line has been read
    [[nodiscard]] Text::LineEnding getLineEnding() const { return lineEnding; }

    [[nodiscard]] bool isPositional() const { return cursor.isPositional(); }

    // Where the next read starts, which is past the BOM. Only meaningful for positional streams
    [[nodiscard]] size_t getPosition() {
        detectFormat();
        return cursor.getPosition();
    }

    // Has no effect on streams that aren't positional
    void setPosition(const size_t inPosition) {
        detectFormat();
        cursor.setPosition(inPosition);
        pending.clear();
    }

    friend CTextReader& operator<<(CTextReader& inArchive, CTextReader& (*inManipulator)(CTextReader&)) {
        return inManipulator(inArchive);
    }

    template <typename TType>
    requires Convert::is_convertible_v<TType, CString>
    friend CTextReader& operator>>(CTextReader& inArchive, TType& outValue) {
        CString str;
        inArchive >> str;
        outValue = Convert::to<TType>(str);
        return inArchive;
    }

    friend CTextReader& operator>>(CTextReader& inArchive, CString& outValue) {
        inArchive.readLine(outValue);
        return inArchive;
    }

    // Detects the line ending from the first line, so it never has to seek back
    template <typename TType>
    requires Convert::is_convertible_v<TType, CString>
    size_t readLine(TType& outValue) {
        CString line;
        const size_t bytesRead = readUntil(line, "\n");
        const bool hasCR = !line.isEmpty() && line.bottom() == '\r';

        if (bytesRead != 0 && !lineEndingDetected) {
            lineEnding = hasCR ? Text::LineEnding::CRLF : Text::LineEnding::LF;
            lineEndingDetected = true;
        }

        if (hasCR)
            line.pop();

        outValue = Convert::to<TType>(line);

        return bytesRead;
    }

    // Consumes the rest of the stream
    [[nodiscard]] size_t countLines() {
        CString line;
        size_t lines = 0;
        while (readLine(line) != 0)
            lines++;
        return lines;
    }

    // An empty delimiter reads to the end of the stream
    size_t readUntil(CString& outValue, const String::GenericView delim) {
        detectFormat();

        switch (format) {
        case UTF::Format::UTF16LE:
            return read_Impl<std::u16string, UTF::Endian::LITTLE>(outValue, delim);
        case UTF::Format::UTF16BE:
            return read_Impl<std::u16string, UTF::Endian::BIG>(outValue, delim);
        case UTF::Format::UTF32LE:
            return read_Impl<std::u32string, UTF::Endian::LITTLE>(outValue, delim);
        case UTF::Format::UTF32BE:
            return read_Impl<std::u32string, UTF::Endian::BIG>(outValue, delim);
        default:
            return read_Impl<std::string>(outValue, delim);
        }
    }

private:

    // Returns true if out now ends with delim, removing the delimiter from out
    template <typename CharT>
    static bool endsWithDelim(std::basic_string<CharT>& out, const std::basic_string<CharT>& delim) {
        if (delim.empty() || !out.ends_with(delim))
            return false;
        out.erase(out.size() - delim.size());
        return true;
    }

    template <UTF::Endian Endian, typename CharT>
    size_t readUntilDelim(std::basic_string<CharT>& out, const std::basic_string<CharT>& delim) {
        size_t bytesRead = 0;

        // Construct a CharT, swap its bytes, and add to string
        // This is only necessary if pending is populated
        while (!pending.empty()) {
            CharT c;
            auto* bytes = reinterpret_cast<unsigned char*>(&c);
            size_t have = 0;

            // Construct CharT from what pending has
            while (have < sizeof(CharT) && !pending.empty()) {
                bytes[have++] = pending.back();
                pending.pop_back();
            }

            // If CharT is not complete, read the rest from stream.  If the stream ends, return the bytes read
            if (have < sizeof(CharT) && cursor.read(bytes + have, sizeof(CharT) - have) != sizeof(CharT) - have)
                return bytesRead;

            // Add to bytes read and convert to endian
            bytesRead += sizeof(CharT);
            out.push_back(UTF::toEndian(c, Endian));

            if (endsWithDelim(out, delim))
                return bytesRead;
        }

        while (true) {
            CharT c;

            if (cursor.read(&c, sizeof(c)) != sizeof(c))
                break;

            bytesRead += sizeof(c);
            out.push_back(UTF::toEndian(c, Endian));

            if (endsWithDelim(out, delim))
                break;
        }

        return bytesRead;
    }

    template <typename TStringType, UTF::Endian Endian = UTF::Endian::NATIVE>
    size_t read_Impl(CString& outValue, const String::GenericView delim) {
        using CharT = TStringType::value_type;

        // Delimiters are ASCII, so each char is exactly one code unit in every format
        TStringType unitDelim;
        for (const char c : delim)
            unitDelim.push_back(static_cast<CharT>(static_cast<unsigned char>(c)));

        TStringType str;
        const size_t bytesRead = readUntilDelim<Endian>(str, unitDelim);

        outValue = Convert::to<CString>(str);

        return bytesRead;
    }

    // Happens on the first read rather than on construction, since a writer sharing the stream may not have written the BOM yet
    void detectFormat() {
        if (formatDetected)
            return;

        unsigned char b[4] = {0, 0, 0, 0};
        const size_t n = cursor.read(b, sizeof(b));

        // Nothing has been written yet, so try again on the next read
        if (n == 0)
            return;

        auto result = UTF::Format::NONE;
        size_t bomLength = 0;

        // Check UTF32 first, since they are similar to UTF16's BOM
        if (n >= 4 && b[0] == 0xFF && b[1] == 0xFE && b[2] == 0x00 && b[3] == 0x00) {
            result = UTF::Format::UTF32LE;
            bomLength = 4;
        } else if (n >= 4 && b[0] == 0x00 && b[1] == 0x00 && b[2] == 0xFE && b[3] == 0xFF) {
            result = UTF::Format::UTF32BE;
            bomLength = 4;
        } else if (n >= 3 && b[0] == 0xEF && b[1] == 0xBB && b[2] == 0xBF) {
            result = UTF::Format::UTF8;
            bomLength = 3;
        } else if (n >= 2 && b[0] == 0xFF && b[1] == 0xFE) {
            result = UTF::Format::UTF16LE;
            bomLength = 2;
        } else if (n >= 2 && b[0] == 0xFE && b[1] == 0xFF) {
            result = UTF::Format::UTF16BE;
            bomLength = 2;
        }

        // Give back the bytes that weren't part of the BOM. A positional stream can just move back to them
        if (cursor.isPositional())
            cursor.setPosition(bomLength);
        else
            for (size_t i = n; i > bomLength; --i)
                pending.push_back(b[i - 1]);

        format = result;
        formatDetected = true;
    }

    CReadCursor cursor;
    std::vector<unsigned char> pending{};
    UTF::Format format = UTF::Format::NONE;
    bool formatDetected = false;
    Text::LineEnding lineEnding = Text::LineEnding::NATIVE;
    bool lineEndingDetected = false;
};

class CTextWriter {

public:

    // UTF-16 and UTF-32 start with a BOM, since it's the only way a reader can tell which format was written
    template <typename TStream>
    requires std::derived_from<TStream, CSink>
    explicit CTextWriter(TStream& inStream, const UTF::Format inFormat = UTF::Format::UTF8, const Text::LineEnding inLineEnding = Text::LineEnding::NATIVE)
    : cursor(inStream), format(inFormat), lineEnding(inLineEnding) {
        const auto bom = getBOM(format);
        if (!bom.empty())
            cursor.write(bom.data(), bom.size());
    }

    virtual ~CTextWriter() = default;

    friend CTextWriter& operator<<(CTextWriter& inArchive, CTextWriter& (*inManipulator)(CTextWriter&)) {
        return inManipulator(inArchive);
    }

    template <typename TType>
    requires Convert::is_convertible_v<CString, TType>
    friend CTextWriter& operator<<(CTextWriter& inArchive, const TType& inValue) {
        inArchive.writeLine(Convert::to<CString>(inValue));
        return inArchive;
    }

    friend CTextWriter& operator<<(CTextWriter& inArchive, const CString& inValue) {
        inArchive.writeLine(inValue);
        return inArchive;
    }

    template <typename TType>
    requires Convert::is_convertible_v<CString, TType>
    size_t writeLine(const TType& inValue) {
        return write(inValue, Text::getLineEndingString(lineEnding));
    }

    // The terminator is converted with the value, so it gets the same width and endian
    size_t write(const CString& inValue, const String::GenericView inTerminator = {}) {
        switch (format) {
        case UTF::Format::UTF16LE:
            return write_Impl<std::u16string, UTF::Endian::LITTLE>(inValue, inTerminator);
        case UTF::Format::UTF16BE:
            return write_Impl<std::u16string, UTF::Endian::BIG>(inValue, inTerminator);
        case UTF::Format::UTF32LE:
            return write_Impl<std::u32string, UTF::Endian::LITTLE>(inValue, inTerminator);
        case UTF::Format::UTF32BE:
            return write_Impl<std::u32string, UTF::Endian::BIG>(inValue, inTerminator);
        default:
            return write_Impl<std::string>(inValue, inTerminator);
        }
    }

private:

    template <typename TStringType, UTF::Endian Endian = UTF::Endian::NATIVE>
    requires Convert::is_convertible_v<TStringType, CString>
    size_t write_Impl(const CString& line, const String::GenericView inTerminator) {
        using CharT = TStringType::value_type;

        TStringType str = Convert::to<TStringType>(line);

        // Terminators are ASCII, so each char is exactly one code unit in every format
        for (const char c : inTerminator)
            str.push_back(static_cast<CharT>(static_cast<unsigned char>(c)));

        for (auto& c : str)
            c = UTF::toEndian(c, Endian);

        return cursor.write(str.data(), str.size() * sizeof(CharT));
    }

    // UTF-8 BOM is option, and often breaks things, so don't write UTF-8 BOMs
    constexpr static std::vector<unsigned char> getBOM(const UTF::Format inFormat) {
        switch (inFormat) {
        case UTF::Format::UTF16LE:
            return std::vector<unsigned char>{ 0xFF, 0xFE };
        case UTF::Format::UTF16BE:
            return std::vector<unsigned char>{ 0xFE, 0xFF };
        case UTF::Format::UTF32LE:
            return std::vector<unsigned char>{ 0xFF, 0xFE, 0x00, 0x00 };
        case UTF::Format::UTF32BE:
            return std::vector<unsigned char>{ 0x00, 0x00, 0xFE, 0xFF };
        default:
            return std::vector<unsigned char>{};
        }
    }

    CWriteCursor cursor;
    UTF::Format format;
    Text::LineEnding lineEnding;
};

class CTextArchive : public CTextReader, public CTextWriter {

public:

    // The format and line ending are only for writing, since reading detects whatever was written
    template <typename TStream>
    requires IsStore<TStream>
    explicit CTextArchive(TStream& inStream, const UTF::Format inFormat = UTF::Format::UTF8, const Text::LineEnding inLineEnding = Text::LineEnding::NATIVE)
    : CTextReader(inStream), CTextWriter(inStream, inFormat, inLineEnding) {}
};