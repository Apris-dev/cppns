#pragma once

#include <vector>

#include "cppns/io/core/BinaryArchive.h"

namespace Memory {
    class Store : public CSource, public CSink {

    public:

        Store() = default;
        explicit Store(std::vector<std::byte> inBuffer) : m_Buffer(std::move(inBuffer)) {}

        [[nodiscard]] const std::vector<std::byte>& data() const { return m_Buffer; }

        virtual size_t read(void* outValue, const size_t inBytes) override {
            const size_t available = m_Buffer.size() - m_ReadPos;
            const size_t actual = inBytes < available ? inBytes : available;
            std::memcpy(outValue, m_Buffer.data() + m_ReadPos, actual);
            m_ReadPos += actual;
            return actual;
        }

        virtual size_t write(const void* inValue, const size_t inBytes) override {
            const auto* bytes = static_cast<const std::byte*>(inValue);
            m_Buffer.insert(m_Buffer.end(), bytes, bytes + inBytes);
            return inBytes;
        }

    private:

        std::vector<std::byte> m_Buffer;
        size_t m_ReadPos = 0;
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