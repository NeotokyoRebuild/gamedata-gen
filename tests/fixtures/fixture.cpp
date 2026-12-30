// The expected Windows indices in the tests can be checked with:
// clang++ --target=x86_64-pc-windows-msvc -Xclang -fdump-vtable-layouts -c fixture.cpp -o /dev/null
#include <cstddef>

namespace ns
{
struct Type {};
}

struct Overloads
{
    virtual ~Overloads();
    virtual void first();
    virtual void overloaded(int);
    virtual void overloaded(float);
    virtual void overloaded(ns::Type);
    virtual void last();
};

Overloads::~Overloads() {}
void Overloads::first() {}
void Overloads::overloaded(int) {}
void Overloads::overloaded(float) {}
void Overloads::overloaded(ns::Type) {}
void Overloads::last() {}

struct Primary
{
    virtual void primary1();
    virtual void primary2();
};

void Primary::primary1() {}
void Primary::primary2() {}

struct Secondary
{
    virtual void overridden();
    virtual void notOverridden();
};

void Secondary::overridden() {}
void Secondary::notOverridden() {}

struct Derived : Primary, Secondary
{
    virtual void beforeOverride();
    void overridden() override; // MSVC puts it only into the vtable of Secondary
    virtual void afterOverride();
    virtual void last(ns::Type);
};

void Derived::beforeOverride() {}
void Derived::overridden() {}
void Derived::afterOverride() {}
void Derived::last(ns::Type) {}

struct Abstract
{
    virtual void implemented();
    virtual void pure() = 0;
    virtual void last();
};

void Abstract::implemented() {}
void Abstract::last() {}

// Same as MemberOffset and REGISTER_OFFSET in platform.h of the game
struct MemberOffset
{
    const char *class_name;
    const char *member_name;
    size_t offset;
};

struct Fields
{
    char padding[24];
    int field1;
    int field2;
};

__attribute__((section(".member_offsets"), used))
static const MemberOffset offset_Fields_field1 = {"Fields", "field1", offsetof(Fields, field1)};

__attribute__((section(".member_offsets"), used))
static const MemberOffset offset_Fields_field2 = {"Fields", "field2", offsetof(Fields, field2)};
