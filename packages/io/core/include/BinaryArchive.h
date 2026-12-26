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
    explicit CBinaryReader(TStream& inStream): m_Cursor(inStream) {}

    virtual ~CBinaryReader() = default;

    friend CBinaryReader& operator<<(CBinaryReader& inArchive, CBinaryReader& (*inManipulator)(CBinaryReader&)) {
        return inManipulator(inArchive);
    }

    template <typename TType>
    requires std::is_arithmetic_v<TType>
    friend CBinaryReader& operator>>(CBinaryReader& inArchive, TType& inValue) {
        inArchive.m_Cursor.read(&inValue, sizeof(inValue));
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
    friend CBinaryReader& operator>>(CBinaryReader& inArchive, TType*& inPtr) {
        size_t value;
        inArchive >> value;
        inPtr = reinterpret_cast<TType*>(value);
        return inArchive;
    }

    friend CBinaryReader& operator>>(CBinaryReader& inArchive, CString& inValue) {
        inValue.clear();
        CString::TType c;
        while (inArchive.m_Cursor.read(&c, sizeof(c)) != 0 && c != '\0') {
            inValue += c;
        }
        return inArchive;
    }

private:
    CReadCursor m_Cursor;
};

class CBinaryWriter {

public:

    template <typename TStream>
    requires std::derived_from<TStream, CSink>
    explicit CBinaryWriter(TStream& inStream): m_Cursor(inStream) {}

    virtual ~CBinaryWriter() = default;

    friend CBinaryWriter& operator<<(CBinaryWriter& inArchive, CBinaryWriter& (*inManipulator)(CBinaryWriter&)) {
        return inManipulator(inArchive);
    }

    template <typename TType>
    requires std::is_arithmetic_v<TType>
    friend CBinaryWriter& operator<<(CBinaryWriter& inArchive, const TType& inValue) {
        inArchive.m_Cursor.write(&inValue, sizeof(inValue));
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
    friend CBinaryWriter& operator<<(CBinaryWriter& inArchive, const TType* inPtr) {
        inArchive << reinterpret_cast<size_t>(inPtr);
        return inArchive;
    }

    friend CBinaryWriter& operator<<(CBinaryWriter& inArchive, const char* inValue) {
        inArchive << CString(inValue);
        return inArchive;
    }

    friend CBinaryWriter& operator<<(CBinaryWriter& inArchive, const CString& inValue) {
        inArchive.m_Cursor.write(inValue.data(), inValue.getSize());
        constexpr static char terminator = '\0';
        inArchive.m_Cursor.write(&terminator, sizeof(terminator));
        return inArchive;
    }

private:
    CWriteCursor m_Cursor;
};

class CBinaryArchive : public CBinaryReader, public CBinaryWriter {
public:
    template <typename TStream>
    requires IsStore<TStream>
    explicit CBinaryArchive(TStream& inStream): CBinaryReader(inStream), CBinaryWriter(inStream) {}
};