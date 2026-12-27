#pragma once

#include "Store.h"

class CReadCursor {

public:

    // Overloads, only set proportional if the stream is actually proportional
    explicit CReadCursor(CSource& inStream): m_Source(inStream), m_Positional(nullptr) {}
    explicit CReadCursor(CRandomSource& inStream): m_Source(inStream), m_Positional(&inStream) {}

    size_t read(void* outValue, const size_t inBytes) {
        if (!isPositional())
            return m_Source.read(outValue, inBytes);
        const size_t bytesRead = m_Positional->read(m_Position, outValue, inBytes);
        m_Position += bytesRead;
        return bytesRead;
    }

    [[nodiscard]] bool isPositional() const { return m_Positional != nullptr; }

    // Has no effect on streams that aren't positional
    void setPosition(const size_t inPosition) { m_Position = inPosition; }

    // Always 0 on streams that aren't positional
    [[nodiscard]] size_t getPosition() const { return m_Position; }

private:

    CSource& m_Source;
    CRandomSource* m_Positional;
    size_t m_Position = 0;
};

class CWriteCursor {

public:

    // Overloads, only set proportional if the stream is actually proportional
    explicit CWriteCursor(CSink& inStream): m_Sink(inStream), m_Positional(nullptr) {}
    explicit CWriteCursor(CRandomSink& inStream): m_Sink(inStream), m_Positional(&inStream) {}

    size_t write(const void* inValue, const size_t inBytes) {
        if (!isPositional())
            return m_Sink.write(inValue, inBytes);
        const size_t bytesWritten = m_Positional->write(m_Position, inValue, inBytes);
        m_Position += bytesWritten;
        return bytesWritten;
    }

    [[nodiscard]] bool isPositional() const { return m_Positional != nullptr; }

    // Has no effect on streams that aren't positional
    void setPosition(const size_t inPosition) { m_Position = inPosition; }

    // Always 0 on streams that aren't positional
    [[nodiscard]] size_t getPosition() const { return m_Position; }

private:

    CSink& m_Sink;
    CRandomSink* m_Positional;
    size_t m_Position = 0;
};