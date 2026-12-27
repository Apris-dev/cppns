#pragma once

#include <type_traits>
#include <initializer_list>
#include <string>

#ifdef USING_CPPNS_UTIL_CONVERSIONS
#include "cppns/util/conversions/Conversion.h"
#endif

#ifdef USING_CPPNS_IO_CORE
#include "cppns/io/core/BinaryArchive.h"
#include "cppns/io/core/StringArchive.h"
#include "cppns/io/core/TextArchive.h"
#endif

namespace sstl {
    template <class TType, class... TArgs>
    struct EnforceConvertible {
        static_assert(std::conjunction_v<std::is_convertible<TType, TArgs>...>, "An argument in TArgs is not convertible to TType!");
        using Type = TType;
    };
}

template <class TType>
using TInitializerList = std::initializer_list<TType>;

#ifdef USING_CPPNS_UTIL_CONVERSIONS
namespace Convert {
    template <class TType>
    requires Convert::is_convertible_v<std::string, TType>
    constexpr std::string convert(const TInitializerList<TType>& inList, Tag<std::string>) {
        std::string str;
        for (const auto& obj : inList)
            str.append(Convert::to<std::string>(obj));
        return str;
    }
}
#endif

#ifdef USING_CPPNS_IO_CORE
// Initializer lists cannot be written to, but can be read from
template <typename TType>
CBinaryWriter& operator<<(CBinaryWriter& inArchive, const TInitializerList<TType>& inList) {
    inArchive << inList.size();
    for (const auto& obj : inList)
        inArchive << obj;
    return inArchive;
}

// Initializer lists cannot be written to, but can be read from
template <typename TType>
CStringWriter& operator<<(CStringWriter& inArchive, const TInitializerList<TType>& inList) {
    for (const auto& obj : inList)
        inArchive << obj;
    return inArchive;
}

// Initializer lists cannot be written to, but can be read from
template <typename TType>
CTextWriter& operator<<(CTextWriter& inArchive, const TInitializerList<TType>& inList) {
    for (const auto& obj : inList)
        inArchive << obj;
    return inArchive;
}
#endif