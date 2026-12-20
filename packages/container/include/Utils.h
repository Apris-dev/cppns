#pragma once

#ifdef USING_CPPNS_IO_ARCHIVE
#include "cppns/io/archive/HashArchive.h"
#endif

template <typename TType>
struct TContainerHasher {
    size_t operator()(const TType& p) const noexcept {
#ifdef USING_CPPNS_IO_ARCHIVE
        CHashWriter writer;
        writer << p;
        return writer.get();
#else
        return std::hash<TType>()(p);
#endif
    }
};
