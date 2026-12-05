// CppUnitTest.h - portable stand-in for Microsoft's Native Unit Test Framework.
// Lets the SAME AFRMTests.cpp compile on GCC/Clang, so coverage, sanitizer,
// Valgrind and mutation runs can use it. Not used by the Visual Studio build.
#pragma once
#include <cmath>
#include <cstdio>
#include <functional>
#include <string>
#include <vector>
namespace Microsoft { namespace VisualStudio { namespace CppUnitTestFramework {
struct Failure { std::wstring msg; };
struct Assert {
    static void AreEqual(double e, double a, double tol, const wchar_t* m = L"") { if (!(std::fabs(e - a) <= tol)) throw Failure{m}; }
    template <class T> static void AreEqual(const T& e, const T& a, const wchar_t* m = L"") { if (!(e == a)) throw Failure{m}; }
    static void IsTrue(bool c, const wchar_t* m = L"") { if (!c) throw Failure{m}; }
    static void IsFalse(bool c, const wchar_t* m = L"") { if (c) throw Failure{m}; }
};
struct Entry { std::string name; std::function<void()> fn; };
inline std::vector<Entry>& registry() { static std::vector<Entry> r; return r; }
template <class T> struct ShimBase { using Self = T; };
}}}
#define TEST_CLASS(c) class c : public ::Microsoft::VisualStudio::CppUnitTestFramework::ShimBase<c>
#define TEST_METHOD(n) \
    struct reg_##n { reg_##n() { ::Microsoft::VisualStudio::CppUnitTestFramework::registry().push_back({#n, [] { Self().n(); }}); } }; \
    inline static reg_##n r_##n{}; \
    void n()
