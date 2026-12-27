#pragma once

#include <concepts>
#include <string>

#include "Cursor.h"
#include "cppns/util/conversions/Conversion.h"
#include "cppns/util/text/String.h"

// Every value is converted to a string and stored as UTF-8 followed by a NUL, the same way CString stores text.
// Only text archives deal with other formats, since the format only matters to whoever opens the output
class CStringReader {

public:

    template <typename TStream>
    requires std::derived_from<TStream, CSource>
    explicit CStringReader(TStream& inStream): m_Cursor(inStream) {}

    virtual ~CStringReader() = default;

    friend CStringReader& operator<<(CStringReader& inArchive, CStringReader& (*inManipulator)(CStringReader&)) {
        return inManipulator(inArchive);
    }

    template <typename TType>
    requires Convert::is_convertible_v<TType, CString>
    friend CStringReader& operator>>(CStringReader& inArchive, TType& outValue) {
        CString str;
        inArchive >> str;
        outValue = Convert::to<TType>(str);
        return inArchive;
    }

    friend CStringReader& operator>>(CStringReader& inArchive, CString& outValue) {
        outValue.clear();
        CString::TType c;
        while (inArchive.m_Cursor.read(&c, sizeof(c)) == sizeof(c) && c != '\0')
            outValue += c;
        return inArchive;
    }

private:

    CReadCursor m_Cursor;
};

class CStringWriter {

public:

    template <typename TStream>
    requires std::derived_from<TStream, CSink>
    explicit CStringWriter(TStream& inStream): m_Cursor(inStream) {}

    virtual ~CStringWriter() = default;

    friend CStringWriter& operator<<(CStringWriter& inArchive, CStringWriter& (*inManipulator)(CStringWriter&)) {
        return inManipulator(inArchive);
    }

    template <typename TType>
    requires Convert::is_convertible_v<CString, TType>
    friend CStringWriter& operator<<(CStringWriter& inArchive, const TType& inValue) {
        inArchive << Convert::to<CString>(inValue);
        return inArchive;
    }

    friend CStringWriter& operator<<(CStringWriter& inArchive, const CString& inValue) {
        inArchive.m_Cursor.write(inValue.data(), inValue.getSize());
        constexpr static char terminator = '\0';
        inArchive.m_Cursor.write(&terminator, sizeof(terminator));
        return inArchive;
    }

private:

    CWriteCursor m_Cursor;
};

class CStringArchive : public CStringReader, public CStringWriter {
public:
    template <typename TStream>
    requires IsStore<TStream>
    explicit CStringArchive(TStream& inStream): CStringReader(inStream), CStringWriter(inStream) {}
};