#pragma once

#include "cppns/io/core/BinaryArchive.h"
#include "cppns/io/core/StringArchive.h"
#include "cppns/io/core/TextArchive.h"

#include "cppns/io/core/Printer.h"

struct Abstract {
    Abstract() = default;
    Abstract(const size_t id): id(id) {}
    virtual ~Abstract() = default;
    virtual void display() const = 0;

    friend bool operator<(const Abstract& fst, const Abstract& snd) {
        return fst.id < snd.id;
    }

    friend bool operator<(const Abstract& fst, const int& snd) {
        return fst.id < snd;
    }

    friend bool operator==(const Abstract& fst, const Abstract& snd) {
        return fst.id == snd.id;
    }

    friend bool operator==(const Abstract& fst, const int& snd) {
        return fst.id == snd;
    }

    friend CBinaryWriter& operator<<(CBinaryWriter& inArchive, const Abstract& obj) {
        inArchive << obj.id;
        return inArchive;
    }

    friend CStringWriter& operator<<(CStringWriter& inArchive, const Abstract& obj) {
        inArchive << obj.id;
        return inArchive;
    }

    friend CTextWriter& operator<<(CTextWriter& inArchive, const Abstract& obj) {
        inArchive << obj.id;
        return inArchive;
    }

    int id = 0;
};

#ifndef USING_CPPNS_IO_ARCHIVE
template<>
struct std::hash<Abstract> {
    size_t operator()(const Abstract& s) const noexcept {
        return s.id;
    }
};
#endif

struct Parent : Abstract{
    Parent() = default;
    Parent(const size_t id): Abstract(id) {}
    virtual ~Parent() override = default;
    virtual void display() const override {
        print << "ID: " << id << EOL;
    }

    friend bool operator<(const Parent& fst, const Parent& snd) {
        return fst.id < snd.id;
    }

    friend bool operator<(const Parent& fst, const int& snd) {
        return fst.id < snd;
    }

    friend bool operator==(const Parent& fst, const Parent& snd) {
        return fst.id == snd.id;
    }

    friend bool operator==(const Parent& fst, const int& snd) {
        return fst.id == snd;
    }

    friend CBinaryWriter& operator<<(CBinaryWriter& inArchive, const Parent& obj) {
        inArchive << obj.id;
        return inArchive;
    }

    friend CStringWriter& operator<<(CStringWriter& inArchive, const Parent& obj) {
        inArchive << obj.id;
        return inArchive;
    }

    friend CTextWriter& operator<<(CTextWriter& inArchive, const Parent& obj) {
        inArchive << obj.id;
        return inArchive;
    }
};

#ifndef USING_CPPNS_IO_ARCHIVE
template<>
struct std::hash<Parent> {
    size_t operator()(const Parent& s) const noexcept {
        return s.id;
    }
};
#endif

struct SObject : Parent {

    SObject() = default;
    SObject(const size_t id, const std::string inName): Parent(id), name(inName) {}

    std::string name = "None";

    virtual void display() const override {
        print << "ID: " << id << " Name: " << name << EOL;
    }

    friend bool operator<(const SObject& fst, const SObject& snd) {
        return fst.id < snd.id;
    }

    friend bool operator<(const SObject& fst, const int& snd) {
        return fst.id < snd;
    }

    friend bool operator==(const SObject& fst, const SObject& snd) {
        return fst.id == snd.id;
    }

    friend bool operator==(const SObject& fst, const int& snd) {
        return fst.id == snd;
    }

    friend CBinaryWriter& operator<<(CBinaryWriter& inArchive, const SObject& obj) {
        inArchive << obj.id;
        return inArchive;
    }

    friend CStringWriter& operator<<(CStringWriter& inArchive, const SObject& obj) {
        inArchive << obj.id;
        return inArchive;
    }

    friend CTextWriter& operator<<(CTextWriter& inArchive, const SObject& obj) {
        inArchive << obj.id;
        return inArchive;
    }
};

#ifndef USING_CPPNS_IO_ARCHIVE
template<>
struct std::hash<SObject> {
    size_t operator()(const Parent& s) const noexcept {
        return s.id;
    }
};
#endif