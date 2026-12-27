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

    friend bool operator==(const Abstract& fst, const Abstract& snd) {
        return fst.mId == snd.mId;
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

    friend bool operator==(const Parent& fst, const Parent& snd) {
        return fst.mId == snd.mId;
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

    friend bool operator==(const SObject& fst, const SObject& snd) {
        return fst.mId == snd.mId;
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