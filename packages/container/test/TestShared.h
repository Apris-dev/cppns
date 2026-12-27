#pragma once

#include "cppns/io/core/BinaryArchive.h"
#include "cppns/io/core/StringArchive.h"
#include "cppns/io/core/TextArchive.h"

#include "cppns/io/core/Printer.h"

struct Abstract {
    Abstract() = default;
    Abstract(const int inId): mId(inId) {}
    virtual ~Abstract() = default;
    virtual void display() const = 0;

    friend bool operator<(const Abstract& fst, const Abstract& snd) {
        return fst.mId < snd.mId;
    }

    friend bool operator<(const Abstract& fst, const int& snd) {
        return fst.mId < snd;
    }

    friend bool operator==(const Abstract& fst, const Abstract& snd) {
        return fst.mId == snd.mId;
    }

    friend bool operator==(const Abstract& fst, const int& snd) {
        return fst.mId == snd;
    }

    friend CBinaryWriter& operator<<(CBinaryWriter& inArchive, const Abstract& inObj) {
        inArchive << inObj.mId;
        return inArchive;
    }

    friend CStringWriter& operator<<(CStringWriter& inArchive, const Abstract& inObj) {
        inArchive << inObj.mId;
        return inArchive;
    }

    friend CTextWriter& operator<<(CTextWriter& inArchive, const Abstract& inObj) {
        inArchive << inObj.mId;
        return inArchive;
    }

    int mId = 0;
};

#ifndef USING_CPPNS_IO_ARCHIVE
template<>
struct std::hash<Abstract> {
    size_t operator()(const Abstract& s) const noexcept {
        return s.mId;
    }
};
#endif

struct Parent : Abstract{
    Parent() = default;
    Parent(const int inId): Abstract(inId) {}
    virtual ~Parent() override = default;
    virtual void display() const override {
        print << "ID: " << mId << EOL;
    }

    friend bool operator<(const Parent& fst, const Parent& snd) {
        return fst.mId < snd.mId;
    }

    friend bool operator<(const Parent& fst, const int& snd) {
        return fst.mId < snd;
    }

    friend bool operator==(const Parent& fst, const Parent& snd) {
        return fst.mId == snd.mId;
    }

    friend bool operator==(const Parent& fst, const int& snd) {
        return fst.mId == snd;
    }

    friend CBinaryWriter& operator<<(CBinaryWriter& inArchive, const Parent& inObj) {
        inArchive << inObj.mId;
        return inArchive;
    }

    friend CStringWriter& operator<<(CStringWriter& inArchive, const Parent& inObj) {
        inArchive << inObj.mId;
        return inArchive;
    }

    friend CTextWriter& operator<<(CTextWriter& inArchive, const Parent& inObj) {
        inArchive << inObj.mId;
        return inArchive;
    }
};

#ifndef USING_CPPNS_IO_ARCHIVE
template<>
struct std::hash<Parent> {
    size_t operator()(const Parent& s) const noexcept {
        return s.mId;
    }
};
#endif

struct SObject : Parent {

    SObject() = default;
    SObject(const int inId, const std::string& inName): Parent(inId), mName(inName) {}

    std::string mName = "None";

    virtual void display() const override {
        print << "ID: " << mId << " Name: " << mName << EOL;
    }

    friend bool operator<(const SObject& fst, const SObject& snd) {
        return fst.mId < snd.mId;
    }

    friend bool operator<(const SObject& fst, const int& snd) {
        return fst.mId < snd;
    }

    friend bool operator==(const SObject& fst, const SObject& snd) {
        return fst.mId == snd.mId;
    }

    friend bool operator==(const SObject& fst, const int& snd) {
        return fst.mId == snd;
    }

    friend CBinaryWriter& operator<<(CBinaryWriter& inArchive, const SObject& inObj) {
        inArchive << inObj.mId;
        return inArchive;
    }

    friend CStringWriter& operator<<(CStringWriter& inArchive, const SObject& inObj) {
        inArchive << inObj.mId;
        return inArchive;
    }

    friend CTextWriter& operator<<(CTextWriter& inArchive, const SObject& inObj) {
        inArchive << inObj.mId;
        return inArchive;
    }
};

#ifndef USING_CPPNS_IO_ARCHIVE
template<>
struct std::hash<SObject> {
    size_t operator()(const Parent& s) const noexcept {
        return s.mId;
    }
};
#endif