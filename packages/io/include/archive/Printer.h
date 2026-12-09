#pragma once

#include <cstdio>
#include <vector>

#include "cppns/io/core/Store.h"
#include "cppns/io/core/TextArchive.h"

inline class CPrinter : CSink, public CTextWriter {

    // Writes to stdout upon destruction to avoid the loss of output
    struct SLineBuffer {
        std::vector<char> bytes;
        ~SLineBuffer() {
            if (!bytes.empty())
                fwrite(bytes.data(), sizeof(char), bytes.size(), stdout);
        }
    };

    static SLineBuffer& buffer() {
        // Thread local buffer
        thread_local SLineBuffer instance;
        return instance;
    }

    virtual size_t write(const void* inValue, const size_t inBytes) override {
        const auto* bytes = static_cast<const char*>(inValue);
        buffer().bytes.insert(buffer().bytes.end(), bytes, bytes + inBytes);
        return inBytes;
    }

public:

    CPrinter(): CTextWriter(static_cast<CSink&>(*this)) {}

    template <typename TType>
    requires Convert::is_convertible_v<CString, TType>
    friend CPrinter& operator<<(CPrinter& inPrinter, const TType& inValue) {
        inPrinter.CTextWriter::write(Convert::to<CString>(inValue));
        return inPrinter;
    }

    friend CPrinter& operator<<(CPrinter& inPrinter, const CString& inValue) {
        inPrinter.CTextWriter::write(inValue);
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
    inPrinter.writeLine(CString{});
    inPrinter.flush();
    return inPrinter;
}