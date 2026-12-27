#pragma once

#include <cstdio>
#include <vector>
#include <string>

#include "cppns/util/conversions/Conversion.h"

inline class CPrinter {

    // Writes to stdout upon destruction to avoid the loss of output
    struct SLineBuffer {
        std::vector<char> mBytes;
        ~SLineBuffer() {
            if (!mBytes.empty())
                fwrite(mBytes.data(), sizeof(char), mBytes.size(), stdout);
        }
    };

    static SLineBuffer& buffer() {
        // Thread local buffer
        thread_local SLineBuffer instance;
        return instance;
    }

public:

    CPrinter() = default;

    template <typename TType>
    requires Convert::is_convertible_v<std::string, TType>
    friend CPrinter& operator<<(CPrinter& inPrinter, const TType& inValue) {
        inPrinter << Convert::to<std::string>(inValue);
        return inPrinter;
    }

    friend CPrinter& operator<<(CPrinter& inPrinter, const std::string& inValue) {
        buffer().mBytes.insert(buffer().mBytes.end(), inValue.data(), inValue.data() + inValue.size() * sizeof(std::string::value_type));
        return inPrinter;
    }

    friend CPrinter& operator<<(CPrinter& inPrinter, CPrinter& (*inManipulator)(CPrinter&)) {
        return inManipulator(inPrinter);
    }

    static size_t flush() {
        auto& [bytes] = buffer();
        const size_t n = fwrite(bytes.data(), sizeof(char), bytes.size(), stdout);
        bytes.clear();
        return n;
    }

} print;

inline CPrinter& EOL(CPrinter& inPrinter) {
    inPrinter << LINE_ENDING;
    inPrinter.flush();
    return inPrinter;
}