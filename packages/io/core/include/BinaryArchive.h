#pragma once

#include <concepts>
#include <type_traits>

#include "Cursor.h"
#include "cppns/util/conversions/Conversion.h"
#include "cppns/util/text/String.h"

class CBinaryReader {

public:

    template <typename TStream>
    requires std::derived_from<TStream, CSource>
    explicit CBinaryReader(TStream& inStream): cursor(inStream) {}

    virtual ~CBinaryReader() = default;

    friend CBinaryReader& operator<<(CBinaryReader& inArchive, CBinaryReader& (*inManipulator)(CBinaryReader&)) {
        return inManipulator(inArchive);
    }

    template <typename TType>
    requires std::is_arithmetic_v<TType>
    friend CBinaryReader& operator>>(CBinaryReader& inArchive, TType& inValue) {
        inArchive.cursor.read(&inValue, sizeof(inValue));
        return inArchive;
    }

    template <typename TType>
    requires std::is_enum_v<TType>
    friend CBinaryReader& operator>>(CBinaryReader& inArchive, TType& inEnum) {
        using EnumType = std::underlying_type_t<TType>;
        EnumType value;
        inArchive >> value;
        inEnum = static_cast<TType>(value);
        return inArchive;
    }

    template <typename TType>
    friend CBinaryReader& operator>>(CBinaryReader& inArchive, TType*& ptr) {
        size_t value;
        inArchive >> value;
        ptr = reinterpret_cast<TType*>(value);
        return inArchive;
    }

    friend CBinaryReader& operator>>(CBinaryReader& inArchive, CString& inValue) {
        inValue.clear();
        CString::TType c;
        while (inArchive.cursor.read(&c, sizeof(c)) != 0 && c != '\0') {
            inValue += c;
        }
        return inArchive;
    }

private:
    CReadCursor cursor;
};

class CBinaryWriter {

public:

    template <typename TStream>
    requires std::derived_from<TStream, CSink>
    explicit CBinaryWriter(TStream& inStream): cursor(inStream) {}

    virtual ~CBinaryWriter() = default;

    friend CBinaryWriter& operator<<(CBinaryWriter& inArchive, CBinaryWriter& (*inManipulator)(CBinaryWriter&)) {
        return inManipulator(inArchive);
    }

    template <typename TType>
    requires std::is_arithmetic_v<TType>
    friend CBinaryWriter& operator<<(CBinaryWriter& inArchive, const TType& inValue) {
        inArchive.cursor.write(&inValue, sizeof(inValue));
        return inArchive;
    }

    template <typename TType>
    requires std::is_enum_v<TType>
    friend CBinaryWriter& operator<<(CBinaryWriter& inArchive, const TType& inEnum) {
        using EnumType = std::underlying_type_t<TType>;
        inArchive << static_cast<EnumType>(inEnum);
        return inArchive;
    }

    template <typename TType>
    friend CBinaryWriter& operator<<(CBinaryWriter& inArchive, const TType* ptr) {
        inArchive << reinterpret_cast<size_t>(ptr);
        return inArchive;
    }

    friend CBinaryWriter& operator<<(CBinaryWriter& inArchive, const char* inValue) {
        inArchive << CString(inValue);
        return inArchive;
    }

    friend CBinaryWriter& operator<<(CBinaryWriter& inArchive, const CString& inValue) {
        inArchive.cursor.write(inValue.data(), inValue.getSize());
        constexpr static char terminator = '\0';
        inArchive.cursor.write(&terminator, sizeof(terminator));
        return inArchive;
    }

private:
    CWriteCursor cursor;
};

class CBinaryArchive : public CBinaryReader, public CBinaryWriter {
public:
    template <typename TStream>
    requires IsStore<TStream>
    explicit CBinaryArchive(TStream& inStream): CBinaryReader(inStream), CBinaryWriter(inStream) {}
};