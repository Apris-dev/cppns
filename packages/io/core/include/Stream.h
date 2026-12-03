#pragma once

#include <cstring>

class CStream {

public:

    virtual ~CStream() = default;

    virtual size_t read(void* outValue, size_t inElementSize, size_t inCount) = 0;
    virtual size_t write(const void* inValue, size_t inElementSize, size_t inCount) = 0;

    size_t read(void* outValue, const size_t inElementSize) { return read(outValue, inElementSize, 1); }
    size_t write(const void* inValue, const size_t inElementSize) { return write(inValue, inElementSize, 1); }

    class Memory;
    class File;
    class Hash;
};

class CStream::Memory final : public CStream {

public:

    Memory() = default;
    explicit Memory(std::vector<std::byte> inBuffer) : buffer(std::move(inBuffer)) {}

    [[nodiscard]] const std::vector<std::byte>& data() const { return buffer; }

    virtual size_t read(void* outValue, const size_t inElementSize, const size_t inCount) override {
        const size_t requested = inElementSize * inCount;
        const size_t available = buffer.size() - readPos;
        const size_t actual = requested < available ? requested : available;
        std::memcpy(outValue, buffer.data() + readPos, actual);
        readPos += actual;
        return actual;
    }

    virtual size_t write(const void* inValue, const size_t inElementSize, const size_t inCount) override {
        const size_t total = inElementSize * inCount;
        const auto* bytes = static_cast<const std::byte*>(inValue);
        buffer.insert(buffer.end(), bytes, bytes + total);
        return total;
    }

private:

    std::vector<std::byte> buffer;
    size_t readPos = 0;
};

class CStream::File final : public CStream {

public:

	explicit File(const std::string& inPath, const bool inForWriting) {
		handle = std::fopen(inPath.c_str(), inForWriting ? "wb" : "rb");
		if (!handle)
			throw std::runtime_error("Couldn't open file: " + inPath);
	}

	~File() override {
		if (handle)
			std::fclose(handle);
	}

	File(const File&) = delete;
	File& operator=(const File&) = delete;

	size_t read(void* outValue, const size_t inElementSize, const size_t inCount) override {
		return std::fread(outValue, inElementSize, inCount, handle);
	}

	size_t write(const void* inValue, const size_t inElementSize, const size_t inCount) override {
		return std::fwrite(inValue, inElementSize, inCount, handle);
	}

private:

	std::FILE* handle = nullptr;
};

class CStream::Hash final : public CStream {

public:

	[[nodiscard]] size_t get() const { return value; }

	size_t read(void*, size_t, size_t) override { return 0; }

	size_t write(const void* inValue, const size_t inElementSize, const size_t inCount) override {
		auto bytes = static_cast<const unsigned char*>(inValue);
		size_t total = inElementSize * inCount;

		while (total >= sizeof(size_t)) {
			size_t chunk;
			std::memcpy(&chunk, bytes, sizeof(size_t));
			fold(chunk);
			bytes += sizeof(size_t);
			total -= sizeof(size_t);
		}
		if (total > 0) {
			size_t remainder = 0;
			std::memcpy(&remainder, bytes, total);
			fold(remainder);
		}
		return inElementSize * inCount;
	}

private:

	void fold(const size_t inChunk) {
		value = (value * 0x100000001b3ull) ^ inChunk;
	}

	size_t value = 0xcbf29ce484222325ull;
};
