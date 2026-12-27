#pragma once

#include <cstring>
#include <limits>
#include <type_traits>

#ifdef __cpp_lib_bitops
#include <bit>
#endif

#include "cppns/io/core/Store.h"
#include "cppns/io/core/BinaryArchive.h"
#include "cppns/math/core/Number.h"

namespace Hash {

    class Sink : public CSink {

    public:

        [[nodiscard]] size_t get() const { return m_Hash; }

        void operator+=(const size_t inHash) {
    #ifdef __cpp_lib_bitops
            m_Hash = std::rotl(m_Hash, Limits::digits<size_t> / 3) ^ distribute(inHash);
    #else
            hash = rotl(hash, Limits::digits<size_t> / 3) ^ distribute(inHash);
    #endif
        }

        virtual size_t write(const void* inValue, size_t inBytes) override {
            auto bytes = static_cast<const uint8*>(inValue);

            while (inBytes >= sizeof(size_t)) {
                size_t chunk;
                memcpy(&chunk, bytes, sizeof(size_t));

                *this += chunk;

                bytes += sizeof(size_t);
                inBytes -= sizeof(size_t);
            }

            if (inBytes > 0) {
                size_t remainder = 0;
                memcpy(&remainder, bytes, inBytes);
                *this += remainder;
            }

            // Return the total number of bytes written to hash
            return inBytes;
        }

    private:

        /*
         * Thanks to Wolfgang Brehm on Stack Overflow for this hashing implementation
         */

        template<typename TType>
        constexpr static TType xorshift(const TType& n, unsigned int i) noexcept {
            return n ^ (n >> i);
        }

        // a hash function with another name as to not confuse with std::hash
        constexpr static size_t distribute(const size_t& n) noexcept {
            // Limit to 32 bit if using a 32 bit machine
    #if USING_64_BIT
            return 17316035218449499591ull * xorshift(0x5555555555555555ull * xorshift(n,32),32);
    #else
            return 3423571495ul * xorshift(0x55555555ul * xorshift(n,16),16);
    #endif
        }

    #ifndef __cpp_lib_bitops
        template <typename TType>
        requires std::is_unsigned_v<TType>
        constexpr static TType rotl(const TType& n, const int rotation) noexcept {
            const TType m = (Limits::digits<TType> - 1);
            const TType c = rotation & m;
            return (n << c) | (n >> ((TType(0) - c) & m));
        }
    #endif

        size_t m_Hash = 0;

    };
}

class CHashWriter : Hash::Sink, public CBinaryWriter {
public:

    // Expose get
    using Sink::get;

    explicit CHashWriter() : CBinaryWriter(static_cast<Sink&>(*this)) {}
};