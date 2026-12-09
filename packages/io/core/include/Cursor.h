#pragma once

#include "Store.h"

class CReadCursor {

public:

    // Overloads, only set proportional if the stream is actually proportional
    explicit CReadCursor(CSource& inStream): source(inStream), positional(nullptr) {}
    explicit CReadCursor(CRandomSource& inStream): source(inStream), positional(&inStream) {}

    size_t read(void* outValue, const size_t inBytes) {
        if (!isPositional())
            return source.read(outValue, inBytes);
        const size_t bytesRead = positional->read(position, outValue, inBytes);
        position += bytesRead;
        return bytesRead;
    }

    [[nodiscard]] bool isPositional() const { return positional != nullptr; }

    // Has no effect on streams that aren't positional
    void setPosition(const size_t inPosition) { position = inPosition; }

    // Always 0 on streams that aren't positional
    [[nodiscard]] size_t getPosition() const { return position; }

private:

    CSource& source;
    CRandomSource* positional;
    size_t position = 0;
};

class CWriteCursor {

public:

    // Overloads, only set proportional if the stream is actually proportional
    explicit CWriteCursor(CSink& inStream): sink(inStream), positional(nullptr) {}
    explicit CWriteCursor(CRandomSink& inStream): sink(inStream), positional(&inStream) {}

    size_t write(const void* inValue, const size_t inBytes) {
        if (!isPositional())
            return sink.write(inValue, inBytes);
        const size_t bytesWritten = positional->write(position, inValue, inBytes);
        position += bytesWritten;
        return bytesWritten;
    }

    [[nodiscard]] bool isPositional() const { return positional != nullptr; }

    // Has no effect on streams that aren't positional
    void setPosition(const size_t inPosition) { position = inPosition; }

    // Always 0 on streams that aren't positional
    [[nodiscard]] size_t getPosition() const { return position; }

private:

    CSink& sink;
    CRandomSink* positional;
    size_t position = 0;
};