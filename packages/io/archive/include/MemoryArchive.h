#pragma once

#include <vector>

#include "cppns/io/core/BinaryArchive.h"

namespace Memory {
    class Store : public CSource, public CSink {

    public:

        Store() = default;
        explicit Store(std::vector<std::byte> inBuffer) : buffer(std::move(inBuffer)) {}

        [[nodiscard]] const std::vector<std::byte>& data() const { return buffer; }

        virtual size_t read(void* outValue, const size_t inBytes) override {
            const size_t available = buffer.size() - readPos;
            const size_t actual = inBytes < available ? inBytes : available;
            std::memcpy(outValue, buffer.data() + readPos, actual);
            readPos += actual;
            return actual;
        }

        virtual size_t write(const void* inValue, const size_t inBytes) override {
            const auto* bytes = static_cast<const std::byte*>(inValue);
            buffer.insert(buffer.end(), bytes, bytes + inBytes);
            return inBytes;
        }

    private:

        std::vector<std::byte> buffer;
        size_t readPos = 0;
    };
}

class CMemoryArchive : Memory::Store, public CBinaryReader, public CBinaryWriter {

public:

    using Store::data;

    CMemoryArchive():
      CBinaryReader(static_cast<Store&>(*this)),
      CBinaryWriter(static_cast<Store&>(*this)) {}

    explicit CMemoryArchive(std::vector<std::byte> inBuffer)
    : Store(std::move(inBuffer)),
      CBinaryReader(static_cast<Store&>(*this)),
      CBinaryWriter(static_cast<Store&>(*this)) {}
};