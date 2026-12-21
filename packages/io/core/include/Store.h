#pragma once

#include <concepts>

// Where bytes come from
class CSource {

public:

    virtual ~CSource() = default;

    virtual size_t read(void* outValue, size_t inBytes) = 0;
};

// Where bytes go
class CSink {

public:

    virtual ~CSink() = default;

    virtual size_t write(const void* inValue, size_t inBytes) = 0;
};

// Can read at any offset without moving the source's own position, so each reader can keep its own
class CRandomSource : public CSource {

public:

    using CSource::read;

    virtual size_t read(size_t inOffset, void* outValue, size_t inBytes) = 0;
};

class CRandomSink : public CSink {

public:

    using CSink::write;

    virtual size_t write(size_t inOffset, const void* inValue, size_t inBytes) = 0;
};

// Both a source and a sink, so what's written can be read back, like a file opened for both
template <typename TStream>
concept IsStore = std::derived_from<TStream, CSource> && std::derived_from<TStream, CSink>;