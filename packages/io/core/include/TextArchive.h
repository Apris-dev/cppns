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
    explicit CTextReader(TStream& inStream): m_Cursor(inStream) {}

    virtual ~CTextReader() = default;

    [[nodiscard]] UTF::Format getFormat() {
        detectFormat();
        return m_Format;
    }

    // Only meaningful once a line has been read
    [[nodiscard]] Text::LineEnding getLineEnding() const { return m_LineEnding; }

    [[nodiscard]] bool isPositional() const { return m_Cursor.isPositional(); }

    // Where the next read starts, which is past the BOM. Only meaningful for positional streams
    [[nodiscard]] size_t getPosition() {
        detectFormat();
        return m_Cursor.getPosition();
    }

    // Has no effect on streams that aren't positional
    void setPosition(const size_t inPosition) {
        detectFormat();
        m_Cursor.setPosition(inPosition);
        m_Pending.clear();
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

        if (bytesRead != 0 && !m_LineEndingDetected) {
            m_LineEnding = hasCR ? Text::LineEnding::CRLF : Text::LineEnding::LF;
            m_LineEndingDetected = true;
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
    size_t readUntil(CString& outValue, const String::GenericView inDelim) {
        detectFormat();

        switch (m_Format) {
        case UTF::Format::UTF16LE:
            return readImpl<std::u16string, UTF::Endian::LITTLE>(outValue, inDelim);
        case UTF::Format::UTF16BE:
            return readImpl<std::u16string, UTF::Endian::BIG>(outValue, inDelim);
        case UTF::Format::UTF32LE:
            return readImpl<std::u32string, UTF::Endian::LITTLE>(outValue, inDelim);
        case UTF::Format::UTF32BE:
            return readImpl<std::u32string, UTF::Endian::BIG>(outValue, inDelim);
        default:
            return readImpl<std::string>(outValue, inDelim);
        }
    }

private:

    // Returns true if out now ends with delim, removing the delimiter from out
    template <typename TChar>
    static bool endsWithDelim(std::basic_string<TChar>& outString, const std::basic_string<TChar>& inDelim) {
        if (inDelim.empty() || !outString.ends_with(inDelim))
            return false;
        outString.erase(outString.size() - inDelim.size());
        return true;
    }

    template <UTF::Endian TEndian, typename TChar>
    size_t readUntilDelim(std::basic_string<TChar>& outString, const std::basic_string<TChar>& inDelim) {
        size_t bytesRead = 0;

        // Construct a CharT, swap its bytes, and add to string
        // This is only necessary if pending is populated
        while (!m_Pending.empty()) {
            TChar c;
            auto* bytes = reinterpret_cast<unsigned char*>(&c);
            size_t have = 0;

            // Construct CharT from what pending has
            while (have < sizeof(TChar) && !m_Pending.empty()) {
                bytes[have++] = m_Pending.back();
                m_Pending.pop_back();
            }

            // If CharT is not complete, read the rest from stream.  If the stream ends, return the bytes read
            if (have < sizeof(TChar) && m_Cursor.read(bytes + have, sizeof(TChar) - have) != sizeof(TChar) - have)
                return bytesRead;

            // Add to bytes read and convert to endian
            bytesRead += sizeof(TChar);
            outString.push_back(UTF::toEndian(c, TEndian));

            if (endsWithDelim(outString, inDelim))
                return bytesRead;
        }

        while (true) {
            TChar c;

            if (m_Cursor.read(&c, sizeof(c)) != sizeof(c))
                break;

            bytesRead += sizeof(c);
            outString.push_back(UTF::toEndian(c, TEndian));

            if (endsWithDelim(outString, inDelim))
                break;
        }

        return bytesRead;
    }

    template <typename TStringType, UTF::Endian TEndian = UTF::Endian::NATIVE>
    size_t readImpl(CString& outValue, const String::GenericView inDelim) {
        using CharT = TStringType::value_type;

        // Delimiters are ASCII, so each char is exactly one code unit in every format
        TStringType unitDelim;
        for (const char c : inDelim)
            unitDelim.push_back(static_cast<CharT>(static_cast<unsigned char>(c)));

        TStringType str;
        const size_t bytesRead = readUntilDelim<TEndian>(str, unitDelim);

        outValue = Convert::to<CString>(str);

        return bytesRead;
    }

    // Happens on the first read rather than on construction, since a writer sharing the stream may not have written the BOM yet
    void detectFormat() {
        if (m_FormatDetected)
            return;

        unsigned char b[4] = {0, 0, 0, 0};
        const size_t n = m_Cursor.read(b, sizeof(b));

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
        if (m_Cursor.isPositional())
            m_Cursor.setPosition(bomLength);
        else
            for (size_t i = n; i > bomLength; --i)
                m_Pending.push_back(b[i - 1]);

        m_Format = result;
        m_FormatDetected = true;
    }

    CReadCursor m_Cursor;
    std::vector<unsigned char> m_Pending{};
    UTF::Format m_Format = UTF::Format::NONE;
    bool m_FormatDetected = false;
    Text::LineEnding m_LineEnding = Text::LineEnding::NATIVE;
    bool m_LineEndingDetected = false;
};

class CTextWriter {

public:

    // UTF-16 and UTF-32 start with a BOM, since it's the only way a reader can tell which format was written
    template <typename TStream>
    requires std::derived_from<TStream, CSink>
    explicit CTextWriter(TStream& inStream, const UTF::Format inFormat = UTF::Format::UTF8, const Text::LineEnding inLineEnding = Text::LineEnding::NATIVE)
    : m_Cursor(inStream), m_Format(inFormat), m_LineEnding(inLineEnding) {
        const auto bom = getBOM(m_Format);
        if (!bom.empty())
            m_Cursor.write(bom.data(), bom.size());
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
        return write(inValue, Text::getLineEndingString(m_LineEnding));
    }

    // The terminator is converted with the value, so it gets the same width and endian
    size_t write(const CString& inValue, const String::GenericView inTerminator = {}) {
        switch (m_Format) {
        case UTF::Format::UTF16LE:
            return writeImpl<std::u16string, UTF::Endian::LITTLE>(inValue, inTerminator);
        case UTF::Format::UTF16BE:
            return writeImpl<std::u16string, UTF::Endian::BIG>(inValue, inTerminator);
        case UTF::Format::UTF32LE:
            return writeImpl<std::u32string, UTF::Endian::LITTLE>(inValue, inTerminator);
        case UTF::Format::UTF32BE:
            return writeImpl<std::u32string, UTF::Endian::BIG>(inValue, inTerminator);
        default:
            return writeImpl<std::string>(inValue, inTerminator);
        }
    }

private:

    template <typename TStringType, UTF::Endian TEndian = UTF::Endian::NATIVE>
    requires Convert::is_convertible_v<TStringType, CString>
    size_t writeImpl(const CString& inLine, const String::GenericView inTerminator) {
        using CharT = TStringType::value_type;

        TStringType str = Convert::to<TStringType>(inLine);

        // Terminators are ASCII, so each char is exactly one code unit in every format
        for (const char c : inTerminator)
            str.push_back(static_cast<CharT>(static_cast<unsigned char>(c)));

        for (auto& c : str)
            c = UTF::toEndian(c, TEndian);

        return m_Cursor.write(str.data(), str.size() * sizeof(CharT));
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

    CWriteCursor m_Cursor;
    UTF::Format m_Format;
    Text::LineEnding m_LineEnding;
};

class CTextArchive : public CTextReader, public CTextWriter {

public:

    // The format and line ending are only for writing, since reading detects whatever was written
    template <typename TStream>
    requires IsStore<TStream>
    explicit CTextArchive(TStream& inStream, const UTF::Format inFormat = UTF::Format::UTF8, const Text::LineEnding inLineEnding = Text::LineEnding::NATIVE)
    : CTextReader(inStream), CTextWriter(inStream, inFormat, inLineEnding) {}
};