#pragma once

#include "Stream.h"

class CIArchive {

protected:

	virtual size_t read(void* inValue, const size_t inElementSize) {
		return read(inValue, inElementSize, 1);
	}

	virtual size_t read(void* inValue, size_t inElementSize, size_t inCount) = 0;

public:

	virtual ~CIArchive() = default;

	template <typename TType>
	requires std::is_arithmetic_v<TType>
	friend CIArchive& operator>>(CIArchive& inArchive, TType& inValue) {
		inArchive.read(&inValue, sizeof(inValue));
		return inArchive;
	}

	template <typename TType>
	requires std::is_enum_v<TType>
	friend CIArchive& operator>>(CIArchive& inArchive, TType& inEnum) {
		using EnumType = std::underlying_type_t<TType>;
		EnumType value;
		inArchive >> value;
		inEnum = static_cast<TType>(value);
		return inArchive;
	}

	template <typename TType>
	friend CIArchive& operator>>(CIArchive& inArchive, TType*& ptr) {
		size_t value;
		inArchive >> value;
		ptr = reinterpret_cast<TType*>(value);
		return inArchive;
	}

	friend CIArchive& operator>>(CIArchive& inArchive, std::string& inValue) {
		inValue.clear();
		std::string::value_type c;
		while (inArchive.read(&c, sizeof(c)) != 0 && c != '\0') {
			inValue += c;
		}
		return inArchive;
	}
};

class COArchive {

protected:

	virtual size_t write(const void* inValue, const size_t inElementSize) {
		return write(inValue, inElementSize, 1);
	}

	virtual size_t write(const void* inValue, size_t inElementSize, size_t inCount) = 0;

public:

	virtual ~COArchive() = default;

	template <typename TType>
	requires std::is_arithmetic_v<TType>
	friend COArchive& operator<<(COArchive& inArchive, const TType& inValue) {
		inArchive.write(&inValue, sizeof(inValue));
		return inArchive;
	}

	template <typename TType>
	requires std::is_enum_v<TType>
	friend COArchive& operator<<(COArchive& inArchive, const TType& inEnum) {
		using EnumType = std::underlying_type_t<TType>;
		inArchive << static_cast<EnumType>(inEnum);
		return inArchive;
	}

	template <typename TType>
	friend COArchive& operator<<(COArchive& inArchive, const TType* ptr) {
		inArchive << reinterpret_cast<size_t>(ptr);
		return inArchive;
	}

	friend COArchive& operator<<(COArchive& inArchive, const char* inValue) {
		inArchive << std::string(inValue);
		return inArchive;
	}

	friend COArchive& operator<<(COArchive& inArchive, const std::string& inValue) {
		inArchive.write(inValue.data(), sizeof(std::string::value_type), inValue.size());
		constexpr static char terminator = '\0';
		inArchive.write(&terminator, sizeof(terminator));
		return inArchive;
	}
};

class CArchive : public CIArchive, public COArchive {};

class CIArchiveNew {

public:

	explicit CIArchiveNew(CStream& inStream): stream(inStream) {}
	virtual ~CIArchiveNew() = default;

	template <typename TType>
	requires std::is_arithmetic_v<TType>
	friend CIArchiveNew& operator>>(CIArchiveNew& inArchive, TType& inValue) {
		inArchive.stream.read(&inValue, sizeof(inValue));
		return inArchive;
	}

	template <typename TType>
	requires std::is_enum_v<TType>
	friend CIArchiveNew& operator>>(CIArchiveNew& inArchive, TType& inEnum) {
		using EnumType = std::underlying_type_t<TType>;
		EnumType value;
		inArchive >> value;
		inEnum = static_cast<TType>(value);
		return inArchive;
	}

	template <typename TType>
	friend CIArchiveNew& operator>>(CIArchiveNew& inArchive, TType*& ptr) {
		size_t value;
		inArchive >> value;
		ptr = reinterpret_cast<TType*>(value);
		return inArchive;
	}

	friend CIArchiveNew& operator>>(CIArchiveNew& inArchive, std::string& inValue) {
		inValue.clear();
		std::string::value_type c;
		while (inArchive.stream.read(&c, sizeof(c)) != 0 && c != '\0') {
			inValue += c;
		}
		return inArchive;
	}

private:
	CStream& stream;
};

class COArchiveNew {

public:

	explicit COArchiveNew(CStream& inStream): stream(inStream) {}
	virtual ~COArchiveNew() = default;

	template <typename TType>
	requires std::is_arithmetic_v<TType>
	friend COArchiveNew& operator<<(COArchiveNew& inArchive, const TType& inValue) {
		inArchive.stream.write(&inValue, sizeof(inValue));
		return inArchive;
	}

	template <typename TType>
	requires std::is_enum_v<TType>
	friend COArchiveNew& operator<<(COArchiveNew& inArchive, const TType& inEnum) {
		using EnumType = std::underlying_type_t<TType>;
		inArchive << static_cast<EnumType>(inEnum);
		return inArchive;
	}

	template <typename TType>
	friend COArchiveNew& operator<<(COArchiveNew& inArchive, const TType* ptr) {
		inArchive << reinterpret_cast<size_t>(ptr);
		return inArchive;
	}

	friend COArchiveNew& operator<<(COArchiveNew& inArchive, const char* inValue) {
		inArchive << std::string(inValue);
		return inArchive;
	}

	friend COArchiveNew& operator<<(COArchiveNew& inArchive, const std::string& inValue) {
		inArchive.stream.write(inValue.data(), sizeof(std::string::value_type), inValue.size());
		constexpr static char terminator = '\0';
		inArchive.stream.write(&terminator, sizeof(terminator));
		return inArchive;
	}

private:
	CStream& stream;
};

class CArchiveNew : public CIArchiveNew, public COArchiveNew {
public:
	explicit CArchiveNew(CStream& inStream): CIArchiveNew(inStream), COArchiveNew(inStream) {}
};
